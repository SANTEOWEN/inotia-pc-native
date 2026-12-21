/* core_os.h - host OS services for the decompiled core layer (src/game/core).
 *
 * The original libgame.so called POSIX directly (open/read/lseek/mmap/stat,
 * pthread mutexes and condition variables, gettimeofday, nanosleep). Game code
 * may not call the OS or SDL, so the core classes (File, MMappedFile, Mutex,
 * Event, Thread) call this API instead. It is implemented with POSIX/Win32
 * file calls and SDL threads, so it works on Linux and Windows.
 *
 * Open flags use the Linux/bionic values, because the game passes those
 * literal numbers (File::Open(name, 0) is O_RDONLY, CS_fsOpen uses 0x241 for
 * O_WRONLY|O_CREAT|O_TRUNC, ...). core_os_open translates them. */
#ifndef INOTIA_PLAT_CORE_OS_H
#define INOTIA_PLAT_CORE_OS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Linux open(2) flag values, as compiled into the original. */
#define CORE_OS_O_RDONLY 0x0000
#define CORE_OS_O_WRONLY 0x0001
#define CORE_OS_O_RDWR   0x0002
#define CORE_OS_O_ACCMODE 0x0003
#define CORE_OS_O_CREAT  0x0040
#define CORE_OS_O_EXCL   0x0080
#define CORE_OS_O_TRUNC  0x0200
#define CORE_OS_O_APPEND 0x0400

/* errno values the game tests for (Linux numbering). */
#define CORE_OS_ENOENT 2
#define CORE_OS_EIO    5
#define CORE_OS_EACCES 13
#define CORE_OS_EBUSY  16
#define CORE_OS_EISDIR 21
#define CORE_OS_EINVAL 22
#define CORE_OS_ENOSPC 28
#define CORE_OS_ENAMETOOLONG 36
#define CORE_OS_ETIMEDOUT 110
#define CORE_OS_EDQUOT 122

/* --- files (descriptor based, like POSIX) ------------------------------ */
int     core_os_open(const char *path, int linux_flags, int mode);  /* -1 on error */
int     core_os_close(int fd);                                      /* 0 on success */
int     core_os_fsync(int fd);                                      /* 0 on success */
int64_t core_os_read(int fd, void *buf, size_t n);                  /* -1 on error */
int64_t core_os_write(int fd, const void *buf, size_t n);           /* -1 on error */
int64_t core_os_lseek(int fd, int64_t off, int whence);             /* SEEK_* values 0/1/2 */
int64_t core_os_fsize(int fd);                                      /* fstat st_size, -1 on error */
int     core_os_errno(void);                                        /* last error, Linux numbering */
void    core_os_set_errno(int linux_errno);

typedef struct CoreOsStat {
    int64_t size;
    int     is_dir;
    int64_t mtime;
} CoreOsStat;
int core_os_stat(const char *path, CoreOsStat *st);                 /* 0 on success */
int core_os_mkdir(const char *path);                                /* 0 on success or exists */
int core_os_remove(const char *path);                               /* 0 on success */
int core_os_rmdir(const char *path);
int core_os_rename(const char *from, const char *to);               /* replaces `to` */
int64_t core_os_free_space(const char *path);                       /* bytes, -1 on error */

/* Whole-file mapping (read-only view, private copy semantics). Returns the
 * base pointer of [offset_aligned, offset_aligned+len) or NULL. */
void *core_os_map(int fd, int64_t offset_aligned, size_t len, int writable);
int   core_os_unmap(void *base, size_t len);
int   core_os_page_size(void);

/* --- time ---------------------------------------------------------------- */
void    core_os_gettimeofday(int64_t *sec, int64_t *usec);
void    core_os_sleep_ms(uint32_t ms);
int64_t core_os_time(void);                                         /* time(NULL) */

/* --- threads (SDL backed; mutexes are recursive like the original's) ---- */
typedef struct CoreOsMutex CoreOsMutex;
typedef struct CoreOsCond  CoreOsCond;
typedef struct CoreOsThread CoreOsThread;

CoreOsMutex *core_os_mutex_create(void);
void         core_os_mutex_destroy(CoreOsMutex *m);
int          core_os_mutex_lock(CoreOsMutex *m);                   /* 0 on success */
int          core_os_mutex_trylock(CoreOsMutex *m);                /* 0, CORE_OS_EBUSY or -1 */
int          core_os_mutex_unlock(CoreOsMutex *m);

CoreOsCond  *core_os_cond_create(void);
void         core_os_cond_destroy(CoreOsCond *c);
int          core_os_cond_signal(CoreOsCond *c);
int          core_os_cond_wait(CoreOsCond *c, CoreOsMutex *m);
/* Waits until the absolute wall-clock time (sec, nsec); returns 0, or
 * CORE_OS_ETIMEDOUT, or -1. */
int          core_os_cond_timedwait(CoreOsCond *c, CoreOsMutex *m, int64_t sec, int64_t nsec);

typedef void (*CoreOsThreadFn)(void *arg);
CoreOsThread *core_os_thread_create(CoreOsThreadFn fn, void *arg);  /* NULL on error */
int           core_os_thread_join(CoreOsThread *t);                 /* frees t */
uint64_t      core_os_thread_id(const CoreOsThread *t);
uint64_t      core_os_thread_self_id(void);

#ifdef __cplusplus
}
#endif
#endif
