/* vfs.c - see vfs.h */
#include "vfs.h"
#include "log.h"

#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32


#else
#include <dirent.h>
#endif

#define TAG "vfs"
#define VFS_PATH_MAX 1024

struct VfsFile {
    SDL_RWops *rw;
};

static char g_data_dir[VFS_PATH_MAX] = "data";
static char g_save_dir[VFS_PATH_MAX] = "";

static void strip_trailing_sep(char *s)
{
    size_t n = strlen(s);
    while (n > 1 && (s[n - 1] == '/' || s[n - 1] == '\\')) s[--n] = 0;
}

int vfs_init(const char *data_dir, const char *save_dir)
{
    snprintf(g_data_dir, sizeof g_data_dir, "%s", data_dir && *data_dir ? data_dir : "data");
    strip_trailing_sep(g_data_dir);

    if (save_dir && *save_dir) {
        snprintf(g_save_dir, sizeof g_save_dir, "%s", save_dir);
        strip_trailing_sep(g_save_dir);
    } else {
        char *pref = SDL_GetPrefPath("inotia-pc-native", "Inotia4");
        if (pref) {
            snprintf(g_save_dir, sizeof g_save_dir, "%s", pref);
            strip_trailing_sep(g_save_dir);
            SDL_free(pref);
        } else {
            plat_log_warn(TAG, "SDL_GetPrefPath failed (%s); saving to ./save", SDL_GetError());
            snprintf(g_save_dir, sizeof g_save_dir, "save");
        }
    }
    plat_log_info(TAG, "data dir: %s", g_data_dir);
    plat_log_info(TAG, "save dir: %s", g_save_dir);
    return 0;
}

void vfs_shutdown(void) {}
const char *vfs_data_dir(void) { return g_data_dir; }
const char *vfs_save_dir(void) { return g_save_dir; }

/* Normalise a game path; rejects ".." components. Returns 0 on success. */
static int normalise(const char *in, char *out, size_t out_size)
{
    size_t o = 0;
    while (*in == '/' || *in == '\\') in++;
    while (in[0] == '.' && (in[1] == '/' || in[1] == '\\')) in += 2;
    if (strncmp(in, "assets/", 7) == 0 || strncmp(in, "assets\\", 7) == 0) in += 7;
    for (const char *p = in; *p; p++) {
        char c = *p == '\\' ? '/' : *p;
        if (c == '/' && o > 0 && out[o - 1] == '/') continue;
        if (o + 1 >= out_size) return -1;
        out[o++] = c;
    }
    out[o] = 0;
    if (strstr(out, "../") || strcmp(out, "..") == 0 ||
        (o >= 3 && strcmp(out + o - 3, "/..") == 0)) {
        plat_log_warn(TAG, "rejecting path with '..': %s", in);
        return -1;
    }
    return 0;
}

#ifndef _WIN32
/* Case-insensitive resolution of `rel` under `root`, component by component. */
static int resolve_nocase(const char *root, const char *rel, char *out, size_t out_size)
{
    char cur[VFS_PATH_MAX], comp[256];
    snprintf(cur, sizeof cur, "%s", root);
    const char *p = rel;
    while (*p) {
        size_t n = 0;
        while (*p && *p != '/') { if (n + 1 < sizeof comp) comp[n++] = *p; p++; }
        comp[n] = 0;
        if (*p == '/') p++;
        if (!n) continue;
        DIR *d = opendir(cur);
        if (!d) return -1;
        struct dirent *e;
        int found = 0;
        while ((e = readdir(d)) != NULL) {
            if (strcasecmp(e->d_name, comp) == 0) {
                size_t l = strlen(cur);
                snprintf(cur + l, sizeof cur - l, "/%s", e->d_name);
                found = 1;
                break;
            }
        }
        closedir(d);
        if (!found) return -1;
    }
    snprintf(out, out_size, "%s", cur);
    return 0;
}
#endif

int vfs_resolve(const char *path, char *out, size_t out_size)
{
    char rel[VFS_PATH_MAX], full[VFS_PATH_MAX * 2];
    if (!path || !out || out_size == 0) return -1;
    if (normalise(path, rel, sizeof rel) != 0) return -1;
    snprintf(full, sizeof full, "%s/%s", g_data_dir, rel);
    SDL_RWops *rw = SDL_RWFromFile(full, "rb");
    if (rw) {
        SDL_RWclose(rw);
    } else {
#ifndef _WIN32
        if (resolve_nocase(g_data_dir, rel, full, sizeof full) != 0) return -1;
#else
        return -1;
#endif
    }
    if (strlen(full) >= out_size) return -1;
    memcpy(out, full, strlen(full) + 1);
    return 0;
}

static SDL_RWops *open_asset(const char *path)
{
    char rel[VFS_PATH_MAX], full[VFS_PATH_MAX * 2];
    if (normalise(path, rel, sizeof rel) != 0) return NULL;
    snprintf(full, sizeof full, "%s/%s", g_data_dir, rel);
    SDL_RWops *rw = SDL_RWFromFile(full, "rb");
#ifndef _WIN32
    if (!rw) {
        char alt[VFS_PATH_MAX * 2];
        if (resolve_nocase(g_data_dir, rel, alt, sizeof alt) == 0) rw = SDL_RWFromFile(alt, "rb");
    }
#endif
    return rw;
}

VfsFile *vfs_open(const char *path)
{
    SDL_RWops *rw = open_asset(path);
    if (!rw) {
        plat_log_debug(TAG, "not found: %s", path);
        return NULL;
    }
    VfsFile *f = (VfsFile *)calloc(1, sizeof *f);
    if (!f) { SDL_RWclose(rw); return NULL; }
    f->rw = rw;
    return f;
}

size_t vfs_read(VfsFile *f, void *buf, size_t n) { return f ? SDL_RWread(f->rw, buf, 1, n) : 0; }

int vfs_seek(VfsFile *f, int64_t off, int whence)
{
    int w = whence == SEEK_CUR ? RW_SEEK_CUR : whence == SEEK_END ? RW_SEEK_END : RW_SEEK_SET;
    return f && SDL_RWseek(f->rw, off, w) >= 0 ? 0 : -1;
}
int64_t vfs_tell(VfsFile *f) { return f ? SDL_RWtell(f->rw) : -1; }
int64_t vfs_size(VfsFile *f) { return f ? SDL_RWsize(f->rw) : -1; }
void vfs_close(VfsFile *f)
{
    if (!f) return;
    SDL_RWclose(f->rw);
    free(f);
}

int vfs_exists(const char *path)
{
    SDL_RWops *rw = open_asset(path);
    if (!rw) return 0;
    SDL_RWclose(rw);
    return 1;
}

static void *read_all_rw(SDL_RWops *rw, size_t *size)
{
    Sint64 sz = SDL_RWsize(rw);
    if (sz < 0) { SDL_RWclose(rw); return NULL; }
    unsigned char *buf = (unsigned char *)malloc((size_t)sz + 1);
    if (!buf) { SDL_RWclose(rw); return NULL; }
    size_t got = SDL_RWread(rw, buf, 1, (size_t)sz);
    SDL_RWclose(rw);
    buf[got] = 0;
    if (size) *size = got;
    return buf;
}

void *vfs_read_all(const char *path, size_t *size)
{
    SDL_RWops *rw = open_asset(path);
    if (!rw) { plat_log_debug(TAG, "not found: %s", path); return NULL; }
    return read_all_rw(rw, size);
}

int vfs_save_path(const char *name, char *out, size_t out_size)
{
    char rel[VFS_PATH_MAX];
    if (normalise(name, rel, sizeof rel) != 0) return -1;
    int n = snprintf(out, out_size, "%s/%s", g_save_dir, rel);
    return (n < 0 || (size_t)n >= out_size) ? -1 : 0;
}

void *vfs_save_read_all(const char *name, size_t *size)
{
    char full[VFS_PATH_MAX * 2];
    if (vfs_save_path(name, full, sizeof full) != 0) return NULL;
    SDL_RWops *rw = SDL_RWFromFile(full, "rb");
    return rw ? read_all_rw(rw, size) : NULL;
}

int vfs_save_write_all(const char *name, const void *data, size_t size)
{
    char full[VFS_PATH_MAX * 2], tmp[VFS_PATH_MAX * 2 + 8];
    if (vfs_save_path(name, full, sizeof full) != 0) return -1;
    snprintf(tmp, sizeof tmp, "%s.tmp", full);
    FILE *f = fopen(tmp, "wb");
    if (!f) { plat_log_error(TAG, "cannot write %s", tmp); return -1; }
    size_t w = fwrite(data, 1, size, f);
    int err = fclose(f) != 0 || w != size;
    if (err) { remove(tmp); return -1; }
    remove(full); /* Windows rename() does not overwrite */
    if (rename(tmp, full) != 0) { plat_log_error(TAG, "rename %s failed", tmp); return -1; }
    return 0;
}
