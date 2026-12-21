/* util.c -- portable file system helpers for assetx. */
#include "util.h"

#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define MKDIR(p) _mkdir(p)
#else
#include <dirent.h>
#include <sys/types.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

int g_verbose = 0;

void buf_free(Buf *b)
{
    free(b->data);
    b->data = NULL;
    b->size = 0;
}

int read_file(const char *path, Buf *out)
{
    FILE *f = fopen(path, "rb");
    long n;
    out->data = NULL;
    out->size = 0;
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return -1;
    }
    out->data = (uint8_t *)malloc(n ? (size_t)n : 1);
    if (!out->data) { fclose(f); return -1; }
    if (n && fread(out->data, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        buf_free(out);
        return -1;
    }
    out->size = (size_t)n;
    fclose(f);
    return 0;
}

int is_directory(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return 0;
#ifdef _WIN32
    return (st.st_mode & _S_IFDIR) != 0;
#else
    return S_ISDIR(st.st_mode);
#endif
}

int mkdirs(const char *dir)
{
    char tmp[4096];
    size_t i, n = strlen(dir);
    if (n == 0 || n >= sizeof tmp) return n == 0 ? 0 : -1;
    memcpy(tmp, dir, n + 1);
    for (i = 1; i <= n; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\' || tmp[i] == '\0') {
            char c = tmp[i];
            tmp[i] = '\0';
            /* skip "C:" drive prefixes */
            if (!(i == 2 && tmp[1] == ':')) {
                if (MKDIR(tmp) != 0 && errno != EEXIST && !is_directory(tmp)) return -1;
            }
            tmp[i] = c;
        }
    }
    return 0;
}

int write_file(const char *path, const void *data, size_t size)
{
    FILE *f;
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *bs = strrchr(path, '\\');
    if (bs && (!slash || bs > slash)) slash = bs;
#endif
    if (slash) {
        char dir[4096];
        size_t n = (size_t)(slash - path);
        if (n >= sizeof dir) return -1;
        memcpy(dir, path, n);
        dir[n] = '\0';
        if (mkdirs(dir) != 0) {
            fprintf(stderr, "assetx: cannot create directory %s\n", dir);
            return -1;
        }
    }
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "assetx: cannot write %s\n", path);
        return -1;
    }
    if (size && fwrite(data, 1, size, f) != size) {
        fclose(f);
        fprintf(stderr, "assetx: short write %s\n", path);
        return -1;
    }
    fclose(f);
    return 0;
}

static int walk_rec(const char *root, const char *rel, walk_cb cb, void *user)
{
    char full[4096];
    int rc = 0;
    if (rel[0])
        snprintf(full, sizeof full, "%s/%s", root, rel);
    else
        snprintf(full, sizeof full, "%s", root);
#ifdef _WIN32
    {
        char pat[4096];
        WIN32_FIND_DATAA fd;
        HANDLE h;
        snprintf(pat, sizeof pat, "%s\\*", full);
        h = FindFirstFileA(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) return -1;
        do {
            char sub[4096];
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
            if (rel[0]) snprintf(sub, sizeof sub, "%s/%s", rel, fd.cFileName);
            else snprintf(sub, sizeof sub, "%s", fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) rc |= walk_rec(root, sub, cb, user);
            else {
                char f2[4096];
                snprintf(f2, sizeof f2, "%s/%s", root, sub);
                rc |= cb(f2, sub, user);
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    {
        DIR *d = opendir(full);
        struct dirent *e;
        if (!d) return -1;
        while ((e = readdir(d)) != NULL) {
            char sub[4096], f2[4096];
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            if (rel[0]) snprintf(sub, sizeof sub, "%s/%s", rel, e->d_name);
            else snprintf(sub, sizeof sub, "%s", e->d_name);
            snprintf(f2, sizeof f2, "%s/%s", root, sub);
            if (is_directory(f2)) rc |= walk_rec(root, sub, cb, user);
            else rc |= cb(f2, sub, user);
        }
        closedir(d);
    }
#endif
    return rc;
}

int walk_dir(const char *root, walk_cb cb, void *user)
{
    return walk_rec(root, "", cb, user);
}

int ends_with(const char *s, const char *suffix)
{
    size_t a = strlen(s), b = strlen(suffix);
    return a >= b && memcmp(s + a - b, suffix, b) == 0;
}

int starts_with(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

const char *base_name(const char *path)
{
    const char *a = strrchr(path, '/');
    const char *b = strrchr(path, '\\');
    if (b > a) a = b;
    return a ? a + 1 : path;
}

char *str_printf(const char *fmt, ...)
{
    va_list ap;
    int n;
    char *s;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) return NULL;
    s = (char *)malloc((size_t)n + 1);
    if (!s) return NULL;
    va_start(ap, fmt);
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return s;
}

void text_printf(Text *t, const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (t->len + (size_t)n + 1 > t->cap) {
        size_t nc = t->cap ? t->cap : 4096;
        char *ns;
        while (nc < t->len + (size_t)n + 1) nc *= 2;
        ns = (char *)realloc(t->s, nc);
        if (!ns) return;
        t->s = ns;
        t->cap = nc;
    }
    va_start(ap, fmt);
    vsnprintf(t->s + t->len, (size_t)n + 1, fmt, ap);
    va_end(ap);
    t->len += (size_t)n;
}

void text_free(Text *t)
{
    free(t->s);
    t->s = NULL;
    t->len = t->cap = 0;
}
