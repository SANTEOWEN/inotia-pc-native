/*
 * assetx -- extract and decode Inotia 4 (Com2uS, Android) game assets.
 *
 *   assetx [options] <input> <outdir>
 *
 * <input> is an .apk, an .xapk (zip of apks) or a directory (e.g. an extracted
 * assets/common/game_res). Every file under assets/common/game_res/ is written
 * to <outdir> under its original name with the ".jpg" disguise suffix removed;
 * *.dat files have their resource wrapper/LZMA layer removed.
 * With --split, known payloads are additionally exploded into <outdir>/split/.
 * With --raw, only the ".jpg" suffix is stripped: *.dat files keep their
 * original wrapper/LZMA form, which is what the game's own loaders read.
 * See docs/formats.md for the formats.
 */
#include <stdlib.h>
#include <string.h>

#include "container.h"
#include "formats.h"
#include "miniz.h"
#include "util.h"

#define GAME_RES "assets/common/game_res/"

typedef struct {
    const char *outdir;
    int split;
    int raw; /* --raw: keep *.dat files wrapped */
    int files, errors;
} Ctx;

static int is_map_name(const char *n)
{
    /* m<digits>.dat */
    if (n[0] != 'm' || !(n[1] >= '0' && n[1] <= '9')) return 0;
    n++;
    while (*n >= '0' && *n <= '9') n++;
    return strcmp(n, ".dat") == 0;
}

static void do_split(Ctx *c, const char *rel, const Buf *b)
{
    const char *name = base_name(rel);
    char stem[512];
    char *path = NULL;
    int rc = 0, handled = 1;
    size_t n = strlen(name);
    if (n >= sizeof stem) return;
    memcpy(stem, name, n + 1);
    if (ends_with(stem, ".dat")) stem[n - 4] = '\0';

    if (starts_with(name, "i_") && ends_with(name, ".dat")) {
        path = str_printf("%s/split/%s", c->outdir, stem);
        rc = path ? pack_split(b->data, b->size, path, name) : -1;
    } else if (starts_with(name, "memorytext") && ends_with(name, ".dat")) {
        path = str_printf("%s/split/%s.txt", c->outdir, stem);
        rc = path ? memorytext_dump(b->data, b->size, path) : -1;
    } else if (strcmp(name, "game.dat") == 0) {
        path = str_printf("%s/split/game", c->outdir);
        rc = path ? gamedata_split(b->data, b->size, path) : -1;
    } else if (strcmp(name, "eventdata.dat") == 0) {
        path = str_printf("%s/split/eventdata.txt", c->outdir);
        rc = path ? eventdata_dump(b->data, b->size, path) : -1;
    } else if (is_map_name(name)) {
        path = str_printf("%s/split/maps/%s.txt", c->outdir, stem);
        rc = path ? map_dump(b->data, b->size, path) : -1;
    } else {
        handled = 0;
    }
    if (handled && rc != 0) {
        fprintf(stderr, "assetx: split failed for %s\n", rel);
        c->errors++;
    }
    free(path);
}

/* rel: path relative to game_res, still carrying the .jpg suffix. */
static void process(Ctx *c, const char *rel_in, const uint8_t *data, size_t size)
{
    char rel[1024];
    char *out;
    Buf b = { 0 };
    size_t n = strlen(rel_in);
    if (n + 5 >= sizeof rel) return;
    memcpy(rel, rel_in, n + 1);
    if (ends_with(rel, ".jpg")) rel[n - 4] = '\0';
    /* SOUND/... files lose their extension entirely; they are Ogg Vorbis. */
    if (!strchr(base_name(rel), '.') && size >= 4 && memcmp(data, "OggS", 4) == 0) strcat(rel, ".ogg");

    if (ends_with(rel, ".dat") && !c->raw) {
        WrapKind k;
        if (wrapper_decode(data, size, &b, &k) != 0) {
            fprintf(stderr, "assetx: %s: decode failed\n", rel);
            c->errors++;
            return;
        }
        LOGV("%-28s %s %lu -> %lu\n", rel, k == WRAP_LZMA ? "lzma  " : k == WRAP_STORED ? "stored" : "none  ",
             (unsigned long)size, (unsigned long)b.size);
    } else {
        b.data = (uint8_t *)malloc(size ? size : 1);
        if (!b.data) { c->errors++; return; }
        memcpy(b.data, data, size);
        b.size = size;
        LOGV("%-28s copy   %lu\n", rel, (unsigned long)size);
    }
    out = str_printf("%s/%s", c->outdir, rel);
    if (!out || write_file(out, b.data, b.size) != 0) c->errors++;
    else c->files++;
    free(out);
    if (c->split && !c->raw) do_split(c, rel, &b);
    buf_free(&b);
}

/* Returns the part of name below game_res/, or NULL if not a game asset. */
static const char *game_res_rel(const char *name)
{
    const char *p = strstr(name, GAME_RES);
    if (!p) return NULL;
    p += strlen(GAME_RES);
    return *p ? p : NULL;
}

/* res/xml/ holds the interface strings the game asks Java for: kept as is. */
static int is_res_xml(const char *name)
{
    return strncmp(name, "res/xml/", 8) == 0 && ends_with(name, ".xml") && !strstr(name, "..");
}

static void copy_res_xml(Ctx *c, const char *name, const void *data, size_t size)
{
    char *out = str_printf("%s/%s", c->outdir, name);
    if (!out || write_file(out, data, size) != 0) c->errors++;
    else c->files++;
    free(out);
}

static int process_zip(Ctx *c, mz_zip_archive *z, int depth)
{
    mz_uint i, n = mz_zip_reader_get_num_files(z);
    int found = 0;
    for (i = 0; i < n; i++) {
        char name[1024];
        const char *rel;
        if (mz_zip_reader_is_file_a_directory(z, i)) continue;
        mz_zip_reader_get_filename(z, i, name, sizeof name);
        rel = game_res_rel(name);
        if (rel) {
            size_t sz = 0;
            void *p = mz_zip_reader_extract_to_heap(z, i, &sz, 0);
            if (!p) {
                fprintf(stderr, "assetx: cannot extract %s\n", name);
                c->errors++;
                continue;
            }
            process(c, rel, (const uint8_t *)p, sz);
            mz_free(p);
            found++;
        } else if (is_res_xml(name)) {
            size_t sz = 0;
            void *p = mz_zip_reader_extract_to_heap(z, i, &sz, 0);
            if (!p) {
                fprintf(stderr, "assetx: cannot extract %s\n", name);
                c->errors++;
                continue;
            }
            copy_res_xml(c, name, p, sz);
            mz_free(p);
        } else if (depth == 0 && ends_with(name, ".apk")) {
            /* XAPK: nested split apks */
            size_t sz = 0;
            void *p = mz_zip_reader_extract_to_heap(z, i, &sz, 0);
            mz_zip_archive inner;
            if (!p) continue;
            memset(&inner, 0, sizeof inner);
            if (mz_zip_reader_init_mem(&inner, p, sz, 0)) {
                int k = process_zip(c, &inner, depth + 1);
                LOGV("%s: %d assets\n", name, k);
                found += k;
                mz_zip_reader_end(&inner);
            }
            mz_free(p);
        }
    }
    return found;
}

typedef struct {
    Ctx *c;
    int found;
} WalkCtx;

static int walk_one(const char *full, const char *rel, void *user)
{
    WalkCtx *w = (WalkCtx *)user;
    const char *r;
    Buf b;
    char fixed[1024];
    size_t i;
    /* Normalise Windows separators for matching / output names. */
    for (i = 0; rel[i] && i + 1 < sizeof fixed; i++) fixed[i] = rel[i] == '\\' ? '/' : rel[i];
    fixed[i] = '\0';
    r = game_res_rel(fixed);
    if (!r) r = fixed;
    if (read_file(full, &b) != 0) {
        fprintf(stderr, "assetx: cannot read %s\n", full);
        w->c->errors++;
        return 0;
    }
    process(w->c, r, b.data, b.size);
    buf_free(&b);
    w->found++;
    return 0;
}

static void usage(void)
{
    fprintf(stderr,
            "usage: assetx [-v] [--split | --raw] <input.apk|input.xapk|dir> <outdir>\n"
            "  Extracts assets/common/game_res from an APK/XAPK (or walks a directory),\n"
            "  drops the '.jpg' disguise suffix, unwraps/decompresses *.dat files.\n"
            "  Copies res/xml/*.xml (interface strings) unchanged.\n"
            "  --split  also explode known formats into <outdir>/split/:\n"
            "           i_*.dat -> sprite PNGs + manifest, memorytext*.dat -> .txt,\n"
            "           game.dat -> tables, eventdata.dat -> .txt, m*.dat -> map dumps\n"
            "  --raw    only drop the '.jpg' suffix; *.dat files stay wrapped/LZMA\n"
            "           (the form the game itself loads)\n"
            "  -v       verbose\n");
}

int main(int argc, char **argv)
{
    Ctx c;
    const char *in = NULL;
    int i, found = 0;
    memset(&c, 0, sizeof c);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "--split")) c.split = 1;
        else if (!strcmp(argv[i], "--raw")) c.raw = 1;
        else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) { usage(); return 0; }
        else if (!in) in = argv[i];
        else if (!c.outdir) c.outdir = argv[i];
        else { usage(); return 2; }
    }
    if (!in || !c.outdir) { usage(); return 2; }
    if (mkdirs(c.outdir) != 0) {
        fprintf(stderr, "assetx: cannot create %s\n", c.outdir);
        return 1;
    }

    if (is_directory(in)) {
        WalkCtx w;
        w.c = &c;
        w.found = 0;
        walk_dir(in, walk_one, &w);
        found = w.found;
    } else {
        mz_zip_archive z;
        memset(&z, 0, sizeof z);
        if (!mz_zip_reader_init_file(&z, in, 0)) {
            fprintf(stderr, "assetx: %s is neither a directory nor a zip/apk/xapk\n", in);
            return 1;
        }
        found = process_zip(&c, &z, 0);
        mz_zip_reader_end(&z);
    }
    if (!found) {
        fprintf(stderr, "assetx: no %s entries found in %s\n", GAME_RES, in);
        return 1;
    }
    fprintf(stderr, "assetx: wrote %d files to %s (%d errors)\n", c.files, c.outdir, c.errors);
    return c.errors ? 1 : 0;
}
