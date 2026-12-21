/* util.h -- small portable helpers for assetx (C99). */
#ifndef ASSETX_UTIL_H
#define ASSETX_UTIL_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t *data;
    size_t size;
} Buf;

extern int g_verbose;

void buf_free(Buf *b);

/* Little-endian readers; caller must bounds-check. */
static inline uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static inline int16_t rds16(const uint8_t *p) { return (int16_t)rd16(p); }
static inline uint32_t rd24(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16); }
static inline uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int read_file(const char *path, Buf *out);
/* Creates parent directories of `path` as needed. */
int write_file(const char *path, const void *data, size_t size);
int mkdirs(const char *dir);
int is_directory(const char *path);

/* Calls cb(fullpath, relpath, user) for every regular file below root. */
typedef int (*walk_cb)(const char *full, const char *rel, void *user);
int walk_dir(const char *root, walk_cb cb, void *user);

int ends_with(const char *s, const char *suffix);
int starts_with(const char *s, const char *prefix);
const char *base_name(const char *path);
/* snprintf into a freshly malloc'd string. */
char *str_printf(const char *fmt, ...);

/* Simple growable text buffer used for manifests. */
typedef struct {
    char *s;
    size_t len, cap;
} Text;
void text_printf(Text *t, const char *fmt, ...);
void text_free(Text *t);

#define LOGV(...) do { if (g_verbose) fprintf(stderr, __VA_ARGS__); } while (0)

#endif
