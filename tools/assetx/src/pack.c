/* pack.c -- "SNA" sprite/animation packs (i_*.dat). See docs/formats.md. */
#include "formats.h"
#include "container.h"

#include <stdlib.h>
#include <string.h>

#include "miniz.h"

enum { CAT_SPR, CAT_COS, CAT_FRM, CAT_ANI, CAT_MANI, CAT_LIST, CAT_PAL, CAT_COUNT };
static const char *const k_cat_name[CAT_COUNT] = { "spr", "cos", "frm", "ani", "mani", "list", "pal" };

/* Colour key used by every palette we have seen (RGB565). */
#define COLOR_KEY_565 0x2484u

typedef struct {
    int ok;
    int fig;          /* flags & 4: solid "figure", no pixels */
    int hdr_ver;      /* 2 = 10-byte header (u16 w/h), 1 = 8-byte header (u8 w/h) */
    unsigned flags;
    unsigned w, h;
    int ox, oy;
    unsigned ncolors; /* palette entries (1..256) */
    unsigned bpp;
    int ext_pal;      /* flags & 2: palette supplied at draw time */
    const uint8_t *pal;  /* embedded RGB565 palette or NULL */
    const uint8_t *pix;
    size_t stride;
    int raw565;
} Sprite;

static unsigned bpp_for(unsigned n)
{
    return n <= 2 ? 1 : n <= 4 ? 2 : n <= 16 ? 4 : 8;
}

static int sprite_try(const uint8_t *d, size_t n, int ver, Sprite *s)
{
    size_t hl = ver == 2 ? 10 : 8, need;
    memset(s, 0, sizeof *s);
    if (n < hl) return 0;
    s->flags = d[0];
    s->hdr_ver = ver;
    if (ver == 2) {
        s->w = rd16(d + 1); s->h = rd16(d + 3);
        s->ox = rds16(d + 5); s->oy = rds16(d + 7);
        s->ncolors = (unsigned)d[9] + 1;
    } else {
        s->w = d[1]; s->h = d[2];
        s->ox = rds16(d + 3); s->oy = rds16(d + 5);
        s->ncolors = (unsigned)d[7] + 1;
    }
    if (!(s->flags & 1)) {
        /* direct-colour sprite: RGB565 pixels follow the header */
        if (n - hl != (size_t)s->w * s->h * 2) return 0;
        s->raw565 = 1;
        s->pix = d + hl;
        s->stride = (size_t)s->w * 2;
        s->ok = 1;
        return 1;
    }
    s->ext_pal = (s->flags & 2) != 0;
    s->bpp = bpp_for(s->ncolors);
    s->stride = ((size_t)s->w * s->bpp + 7) / 8;
    need = hl + (s->ext_pal ? 0 : 2 * (size_t)s->ncolors) + s->stride * s->h;
    if (need != n) return 0;
    s->pal = s->ext_pal ? NULL : d + hl;
    s->pix = d + hl + (s->ext_pal ? 0 : 2 * (size_t)s->ncolors);
    s->ok = 1;
    return 1;
}

static void sprite_parse(const uint8_t *d, size_t n, Sprite *s)
{
    if (n >= 1 && (d[0] & 4)) {
        memset(s, 0, sizeof *s);
        s->flags = d[0];
        s->fig = 1;
        if (n >= 17) {
            s->ok = 1;
            s->w = rd16(d + 2); s->h = rd16(d + 4);
            s->ox = rds16(d + 6); s->oy = rds16(d + 8);
        }
        return;
    }
    if (sprite_try(d, n, 2, s)) return;
    if (sprite_try(d, n, 1, s)) return;
    memset(s, 0, sizeof *s);
    if (n) s->flags = d[0];
}

static void c565(unsigned c, uint8_t *rgb)
{
    unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    rgb[0] = (uint8_t)((r << 3) | (r >> 2));
    rgb[1] = (uint8_t)((g << 2) | (g >> 4));
    rgb[2] = (uint8_t)((b << 3) | (b >> 2));
}

/* Renders to RGBA8. ext: optional external palette (count, RGB565 data). */
static uint8_t *sprite_render(const Sprite *s, const uint8_t *ext, unsigned ext_n)
{
    uint8_t *img;
    unsigned x, y, i, trans = 0xFFFFFFFFu;
    uint8_t lut[256][4];
    if (!s->ok || s->fig || !s->w || !s->h) return NULL;
    img = (uint8_t *)malloc((size_t)s->w * s->h * 4);
    if (!img) return NULL;
    if (s->raw565) {
        for (y = 0; y < s->h; y++)
            for (x = 0; x < s->w; x++) {
                uint8_t *o = img + ((size_t)y * s->w + x) * 4;
                c565(rd16(s->pix + y * s->stride + x * 2), o);
                o[3] = 255;
            }
        return img;
    }
    for (i = 0; i < 256; i++) {
        unsigned c;
        if (s->pal && i < s->ncolors) c = rd16(s->pal + 2 * i);
        else if (!s->pal && ext && i < ext_n) c = rd16(ext + 2 * i);
        else { /* no palette available: grey ramp */
            unsigned v = s->ncolors > 1 ? (i * 255u) / (s->ncolors - 1) : 255u;
            if (v > 255) v = 255;
            c = ((v >> 3) << 11) | ((v >> 2) << 5) | (v >> 3);
        }
        c565(c, lut[i]);
        lut[i][3] = 255;
        if ((s->flags & 0x80) && trans == 0xFFFFFFFFu) {
            if (s->ext_pal) trans = 0; /* SPR_Create: external palette => index 0 */
            else if (s->pal && i < s->ncolors && c == COLOR_KEY_565) trans = i;
        }
    }
    if (trans < 256) lut[trans][3] = 0;
    for (y = 0; y < s->h; y++) {
        const uint8_t *row = s->pix + y * s->stride;
        for (x = 0; x < s->w; x++) {
            size_t bit = (size_t)x * s->bpp;
            unsigned shift = 8 - s->bpp - (unsigned)(bit & 7); /* MSB-first */
            unsigned idx = (row[bit >> 3] >> shift) & ((1u << s->bpp) - 1);
            memcpy(img + ((size_t)y * s->w + x) * 4, lut[idx], 4);
        }
    }
    return img;
}

static int write_png(const char *path, const uint8_t *rgba, unsigned w, unsigned h)
{
    size_t len = 0;
    void *png = tdefl_write_image_to_png_file_in_memory(rgba, (int)w, (int)h, 4, &len);
    int rc;
    if (!png) return -1;
    rc = write_file(path, png, len);
    mz_free(png);
    return rc;
}

/* ---- non-sprite entries: describe into the manifest ---- */

static void describe_costume(Text *t, const uint8_t *d, size_t n)
{
    size_t p = 1;
    unsigned parts, i, j;
    if (n < 1) { text_printf(t, " <empty>"); return; }
    parts = d[0];
    text_printf(t, " parts=%u", parts);
    for (i = 0; i < parts; i++) {
        unsigned cnt;
        if (p >= n) { text_printf(t, " <truncated>"); return; }
        cnt = d[p++];
        text_printf(t, " [");
        for (j = 0; j < cnt; j++) {
            if (p + 2 > n) { text_printf(t, " <truncated>]"); return; }
            text_printf(t, j ? " %u" : "%u", rd16(d + p));
            p += 2;
        }
        text_printf(t, "]");
    }
    if (p != n) text_printf(t, " <trailing %lu bytes>", (unsigned long)(n - p));
}

static void describe_frame(Text *t, const uint8_t *d, size_t n)
{
    unsigned cnt, i;
    if (n < 1) { text_printf(t, " <empty>"); return; }
    cnt = d[0];
    text_printf(t, " parts=%u", cnt);
    if (n != 1 + (size_t)cnt * 11) { text_printf(t, " <len mismatch>"); return; }
    for (i = 0; i < cnt; i++) {
        const uint8_t *e = d + 1 + i * 11;
        /* flags, b*10, c*10, d, sprite, x, y, extra (see formats.md) */
        text_printf(t, " {f=%u b=%u c=%u d=%u spr=%u x=%d y=%d e=%u}", e[0], e[1], e[2], e[3],
                    rd16(e + 4), rds16(e + 6), rds16(e + 8), e[10]);
    }
}

static void describe_anim(Text *t, const uint8_t *d, size_t n)
{
    unsigned cnt, i;
    if (n < 1) { text_printf(t, " <empty>"); return; }
    cnt = d[0];
    text_printf(t, " keys=%u", cnt);
    if (n != 1 + (size_t)cnt * 8) { text_printf(t, " <len mismatch>"); return; }
    for (i = 0; i < cnt; i++) {
        const uint8_t *e = d + 1 + i * 8;
        text_printf(t, " {f=%u t=%u frm=%u x=%d y=%d}", e[0], e[1], rd16(e + 2), rds16(e + 4), rds16(e + 6));
    }
}

static void describe_mani(Text *t, const uint8_t *d, size_t n)
{
    size_t p = 1;
    unsigned tracks, i, j;
    if (n < 1) { text_printf(t, " <empty>"); return; }
    tracks = d[0];
    text_printf(t, " tracks=%u", tracks);
    for (i = 0; i < tracks; i++) {
        unsigned keys;
        if (p >= n) { text_printf(t, " <truncated>"); return; }
        keys = d[p++];
        text_printf(t, " [");
        for (j = 0; j < keys; j++) {
            const uint8_t *e = d + p;
            if (p + 11 > n) { text_printf(t, " <truncated>]"); return; }
            text_printf(t, "%s{%u %u %u %u %u %d %d}", j ? " " : "", e[0], rd16(e + 1), e[3], e[4],
                        rd16(e + 5), rds16(e + 7), rds16(e + 9));
            p += 11;
        }
        text_printf(t, "]");
    }
    if (p != n) text_printf(t, " <trailing %lu bytes>", (unsigned long)(n - p));
}

static void describe_list(Text *t, const uint8_t *d, size_t n)
{
    unsigned cnt, i;
    if (n < 2) { text_printf(t, " <empty>"); return; }
    cnt = rd16(d);
    text_printf(t, " n=%u", cnt);
    if (n != 2 + (size_t)cnt * 2) { text_printf(t, " <len mismatch>"); return; }
    text_printf(t, " [");
    for (i = 0; i < cnt; i++) text_printf(t, i ? " %u" : "%u", rd16(d + 2 + 2 * i));
    text_printf(t, "]");
}

typedef struct {
    Buf data;
    int compressed;
} Entry;

int pack_split(const uint8_t *data, size_t size, const char *outdir, const char *name)
{
    uint32_t total, sum = 0, i;
    unsigned counts[CAT_COUNT], c;
    Entry *ents;
    Text man = { 0 };
    int rc = 0, png_ok = 0, png_fail = 0;
    unsigned first_pal = 0;

    if (size < 18) return -1;
    total = rd32(data);
    for (c = 0; c < CAT_COUNT; c++) {
        counts[c] = rd16(data + 4 + 2 * c);
        sum += counts[c];
    }
    if (sum != total || 18 + (size_t)(total + 1) * 3 > size) {
        fprintf(stderr, "assetx: %s: not an SNA pack (total=%u sum=%u)\n", name, total, sum);
        return -1;
    }
    ents = (Entry *)calloc(total ? total : 1, sizeof *ents);
    if (!ents) return -1;

    text_printf(&man, "# %s -- SNA pack, %u entries\n", name, total);
    text_printf(&man, "# counts: spr=%u cos=%u frm=%u ani=%u mani=%u list=%u pal=%u\n", counts[0], counts[1],
                counts[2], counts[3], counts[4], counts[5], counts[6]);
    text_printf(&man, "# ids are global entry indices (frames reference sprite ids, animations frame ids)\n");

    for (i = 0; i < total; i++) {
        uint32_t o = rd24(data + 18 + 3 * i), e = rd24(data + 18 + 3 * (i + 1));
        uint32_t off = o & 0x7FFFFF, end = e & 0x7FFFFF;
        if (off > end || end > size) {
            fprintf(stderr, "assetx: %s: entry %u out of range\n", name, i);
            rc = -1;
            continue;
        }
        ents[i].compressed = (o >> 23) & 1;
        if (ents[i].compressed) {
            if (lzma_blob_decode(data + off, end - off, &ents[i].data) != 0) {
                fprintf(stderr, "assetx: %s: entry %u: LZMA decode failed\n", name, i);
                rc = -1;
            }
        } else {
            ents[i].data.size = end - off;
            ents[i].data.data = (uint8_t *)malloc(end - off ? end - off : 1);
            if (ents[i].data.data) memcpy(ents[i].data.data, data + off, end - off);
        }
    }

    first_pal = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    i = 0;
    for (c = 0; c < CAT_COUNT; c++) {
        unsigned k;
        for (k = 0; k < counts[c]; k++, i++) {
            const uint8_t *d = ents[i].data.data;
            size_t n = ents[i].data.size;
            char *path;
            if (!d) continue;
            path = str_printf("%s/bin/%04u_%s.bin", outdir, i, k_cat_name[c]);
            if (path) { if (write_file(path, d, n) != 0) rc = -1; free(path); }
            text_printf(&man, "%04u %-4s %s len=%lu", i, k_cat_name[c], ents[i].compressed ? "z" : "-",
                        (unsigned long)n);
            switch (c) {
            case CAT_SPR: {
                Sprite s;
                sprite_parse(d, n, &s);
                if (!s.ok) { text_printf(&man, " flags=0x%02x <unparsed>\n", s.flags); break; }
                if (s.fig) {
                    text_printf(&man, " flags=0x%02x FIG type=%u w=%u h=%u ox=%d oy=%d col1=#%02x%02x%02x col2=#%02x%02x%02x\n",
                                s.flags, d[1], s.w, s.h, s.ox, s.oy, d[13], d[12], d[11], d[16], d[15], d[14]);
                    break;
                }
                text_printf(&man, " flags=0x%02x hdr=v%d w=%u h=%u ox=%d oy=%d colors=%u bpp=%u pal=%s", s.flags,
                            s.hdr_ver, s.w, s.h, s.ox, s.oy, s.raw565 ? 0 : s.ncolors, s.raw565 ? 16 : s.bpp,
                            s.raw565 ? "none" : s.ext_pal ? "external" : "embedded");
                {
                    const uint8_t *ext = NULL;
                    unsigned ext_n = 0, pi;
                    uint8_t *img;
                    if (s.ext_pal) {
                        /* Preview only: the real palette is chosen at draw time. */
                        for (pi = first_pal; pi < first_pal + counts[CAT_PAL]; pi++) {
                            const Buf *pb = &ents[pi].data;
                            if (pb->data && pb->size >= 1 && (unsigned)pb->data[0] + 1 >= s.ncolors &&
                                pb->size >= 1 + 2 * ((size_t)pb->data[0] + 1)) {
                                ext = pb->data + 1;
                                ext_n = (unsigned)pb->data[0] + 1;
                                text_printf(&man, " preview_pal=%04u", pi);
                                break;
                            }
                        }
                        if (!ext) text_printf(&man, " preview_pal=grey");
                    }
                    img = sprite_render(&s, ext, ext_n);
                    if (img) {
                        char *pp = str_printf("%s/%04u.png", outdir, i);
                        if (pp && write_png(pp, img, s.w, s.h) == 0) png_ok++;
                        else png_fail++;
                        free(pp);
                        free(img);
                    }
                }
                text_printf(&man, "\n");
                break;
            }
            case CAT_COS: describe_costume(&man, d, n); text_printf(&man, "\n"); break;
            case CAT_FRM: describe_frame(&man, d, n); text_printf(&man, "\n"); break;
            case CAT_ANI: describe_anim(&man, d, n); text_printf(&man, "\n"); break;
            case CAT_MANI: describe_mani(&man, d, n); text_printf(&man, "\n"); break;
            case CAT_LIST: describe_list(&man, d, n); text_printf(&man, "\n"); break;
            case CAT_PAL:
                if (n >= 1) {
                    unsigned pc = (unsigned)d[0] + 1;
                    text_printf(&man, " colors=%u%s\n", pc, n == 1 + 2 * (size_t)pc ? "" : " <len mismatch>");
                } else text_printf(&man, " <empty>\n");
                break;
            }
        }
    }
    {
        char *mp = str_printf("%s/manifest.txt", outdir);
        if (!mp || write_file(mp, man.s ? man.s : "", man.len) != 0) rc = -1;
        free(mp);
    }
    LOGV("%s: %u entries, %d png (%d failed)\n", name, total, png_ok, png_fail);
    if (png_fail) rc = -1;
    for (i = 0; i < total; i++) buf_free(&ents[i].data);
    free(ents);
    text_free(&man);
    return rc;
}
