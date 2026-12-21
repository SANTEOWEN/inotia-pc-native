/* log.h - logging; replaces Android's __android_log_print. */
#ifndef INOTIA_PLAT_LOG_H
#define INOTIA_PLAT_LOG_H

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Same numeric values as android/log.h's android_LogPriority. */
typedef enum {
    PLAT_LOG_VERBOSE = 2,
    PLAT_LOG_DEBUG   = 3,
    PLAT_LOG_INFO    = 4,
    PLAT_LOG_WARN    = 5,
    PLAT_LOG_ERROR   = 6,
    PLAT_LOG_FATAL   = 7
} plat_log_level;

void plat_log_set_level(plat_log_level min_level);
/* Also append to a file (NULL closes it). */
void plat_log_set_file(const char *path);
void plat_log_shutdown(void);

void plat_logv(plat_log_level lvl, const char *tag, const char *fmt, va_list ap);
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
void plat_log(plat_log_level lvl, const char *tag, const char *fmt, ...);

#define plat_log_debug(tag, ...) plat_log(PLAT_LOG_DEBUG, tag, __VA_ARGS__)
#define plat_log_info(tag, ...)  plat_log(PLAT_LOG_INFO, tag, __VA_ARGS__)
#define plat_log_warn(tag, ...)  plat_log(PLAT_LOG_WARN, tag, __VA_ARGS__)
#define plat_log_error(tag, ...) plat_log(PLAT_LOG_ERROR, tag, __VA_ARGS__)

/* Android NDK compatible entry points (decompiled code calls these). */
int __android_log_print(int prio, const char *tag, const char *fmt, ...);
int __android_log_vprint(int prio, const char *tag, const char *fmt, va_list ap);
int __android_log_write(int prio, const char *tag, const char *text);

#ifdef __cplusplus
}
#endif
#endif
