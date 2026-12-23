/* log.c - stderr (+ optional file) logger. */
#include "log.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>
#ifdef __ANDROID__
#include <dlfcn.h>
#endif

static plat_log_level g_min = PLAT_LOG_DEBUG;
static FILE *g_file;
static SDL_mutex *g_lock;

static const char *lvl_char(plat_log_level l)
{
    switch (l) {
    case PLAT_LOG_VERBOSE: return "V";
    case PLAT_LOG_DEBUG: return "D";
    case PLAT_LOG_INFO: return "I";
    case PLAT_LOG_WARN: return "W";
    case PLAT_LOG_ERROR: return "E";
    case PLAT_LOG_FATAL: return "F";
    default: return "?";
    }
}

void plat_log_set_level(plat_log_level min_level) { g_min = min_level; }

void plat_log_set_file(const char *path)
{
    if (g_file) { fclose(g_file); g_file = NULL; }
    if (path) g_file = fopen(path, "w");
}

void plat_log_shutdown(void)
{
    plat_log_set_file(NULL);
    if (g_lock) { SDL_DestroyMutex(g_lock); g_lock = NULL; }
}

void plat_logv(plat_log_level lvl, const char *tag, const char *fmt, va_list ap)
{
    if (lvl < g_min) return;
    char msg[2048];
    vsnprintf(msg, sizeof msg, fmt, ap);
    size_t n = strlen(msg);
    while (n > 0 && (msg[n - 1] == '\n' || msg[n - 1] == '\r')) msg[--n] = 0;

    if (!g_lock) g_lock = SDL_CreateMutex(); /* first call happens on the main thread */
    if (g_lock) SDL_LockMutex(g_lock);
    const double t = (double)SDL_GetTicks() / 1000.0;
    fprintf(stderr, "[%8.3f] %s/%s: %s\n", t, lvl_char(lvl), tag ? tag : "-", msg);
#ifdef __ANDROID__
    {
        /* Not by name: __android_log_write below is the game's own way into this file. */
        static int (*fpWrite)(int, const char *, const char *);
        static int s_bLooked;
        if (!s_bLooked) {
            void *p = dlopen("liblog.so", RTLD_NOW);
            s_bLooked = 1;
            if (p) fpWrite = (int (*)(int, const char *, const char *))dlsym(p, "__android_log_write");
        }
        if (fpWrite) fpWrite((int)lvl, tag ? tag : "-", msg);
    }
#endif
    if (g_file) {
        fprintf(g_file, "[%8.3f] %s/%s: %s\n", t, lvl_char(lvl), tag ? tag : "-", msg);
        fflush(g_file);
    }
    if (g_lock) SDL_UnlockMutex(g_lock);
}

void plat_log(plat_log_level lvl, const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    plat_logv(lvl, tag, fmt, ap);
    va_end(ap);
}

int __android_log_vprint(int prio, const char *tag, const char *fmt, va_list ap)
{
    plat_logv((plat_log_level)prio, tag, fmt, ap);
    return 1;
}

int __android_log_print(int prio, const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    plat_logv((plat_log_level)prio, tag, fmt, ap);
    va_end(ap);
    return 1;
}

int __android_log_write(int prio, const char *tag, const char *text)
{
    plat_log((plat_log_level)prio, tag, "%s", text ? text : "");
    return 1;
}
