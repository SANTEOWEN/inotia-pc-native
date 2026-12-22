/* core_os.c - see core_os.h */
#include "core_os.h"

#include <SDL.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

#include <fcntl.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <unistd.h>
#endif

/* ---------------------------------------------------------------------- */
/* files                                                                    */
/* ---------------------------------------------------------------------- */

static int host_flags(int linux_flags)
{
    int f = 0;
    switch (linux_flags & CORE_OS_O_ACCMODE) {
    case CORE_OS_O_WRONLY: f = O_WRONLY; break;
    case CORE_OS_O_RDWR:   f = O_RDWR; break;
    default:               f = O_RDONLY; break;
    }
    if (linux_flags & CORE_OS_O_CREAT)  f |= O_CREAT;
    if (linux_flags & CORE_OS_O_EXCL)   f |= O_EXCL;
    if (linux_flags & CORE_OS_O_TRUNC)  f |= O_TRUNC;
    if (linux_flags & CORE_OS_O_APPEND) f |= O_APPEND;
#ifdef _WIN32
    f |= O_BINARY;
#endif
    return f;
}

int core_os_open(const char *path, int linux_flags, int mode)
{
    if (!path) { errno = EINVAL; return -1; }
#ifdef _WIN32
    (void)mode;
    return _open(path, host_flags(linux_flags), _S_IREAD | _S_IWRITE);
#else
    return open(path, host_flags(linux_flags), (mode_t)(mode ? mode : 0600));
#endif
}

int core_os_close(int fd)
{
#ifdef _WIN32
    return _close(fd);
#else
    return close(fd);
#endif
}

int core_os_fsync(int fd)
{
#ifdef _WIN32
    return _commit(fd);
#else
    return fsync(fd);
#endif
}

int64_t core_os_read(int fd, void *buf, size_t n)
{
#ifdef _WIN32
    return _read(fd, buf, (unsigned)n);
#else
    return (int64_t)read(fd, buf, n);
#endif
}

int64_t core_os_write(int fd, const void *buf, size_t n)
{
#ifdef _WIN32
    return _write(fd, buf, (unsigned)n);
#else
    return (int64_t)write(fd, buf, n);
#endif
}

int64_t core_os_lseek(int fd, int64_t off, int whence)
{
#ifdef _WIN32
    return _lseeki64(fd, off, whence);
#else
    return (int64_t)lseek(fd, (off_t)off, whence);
#endif
}

int64_t core_os_fsize(int fd)
{
#ifdef _WIN32
    struct _stat64 st;
    if (_fstat64(fd, &st) != 0) return -1;
#else
    struct stat st;
    if (fstat(fd, &st) != 0) return -1;
#endif
    return (int64_t)st.st_size;
}

int core_os_errno(void)
{
#ifdef _WIN32
    if (errno == ENAMETOOLONG) return CORE_OS_ENAMETOOLONG;
#endif
    return errno;
}

void core_os_set_errno(int linux_errno) { errno = linux_errno; }

int core_os_stat(const char *path, CoreOsStat *out)
{
#ifdef _WIN32
    struct _stat64 st;
    if (!path || _stat64(path, &st) != 0) return -1;
    if (out) {
        out->size = st.st_size;
        out->is_dir = (st.st_mode & _S_IFDIR) != 0;
        out->mtime = st.st_mtime;
    }
#else
    struct stat st;
    if (!path || stat(path, &st) != 0) return -1;
    if (out) {
        out->size = st.st_size;
        out->is_dir = S_ISDIR(st.st_mode);
        out->mtime = st.st_mtime;
    }
#endif
    return 0;
}

int core_os_mkdir(const char *path)
{
#ifdef _WIN32
    int r = _mkdir(path);
#else
    int r = mkdir(path, 0700);
#endif
    return (r == 0 || errno == EEXIST) ? 0 : -1;
}

int core_os_remove(const char *path) { return remove(path); }

int core_os_rmdir(const char *path)
{
#ifdef _WIN32
    return _rmdir(path);
#else
    return rmdir(path);
#endif
}

int core_os_rename(const char *from, const char *to)
{
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
#else
    return rename(from, to);
#endif
}

int64_t core_os_free_space(const char *path)
{
#ifdef _WIN32
    ULARGE_INTEGER avail;
    if (!GetDiskFreeSpaceExA(path, &avail, NULL, NULL)) return -1;
    return (int64_t)avail.QuadPart;
#else
    struct statvfs sv;
    if (statvfs(path, &sv) != 0) return -1;
    return (int64_t)sv.f_bavail * (int64_t)sv.f_frsize;
#endif
}

/* Windows has no fd-based mmap; a private read-into-memory copy gives the
 * same semantics for the read-only views the game uses. */
void *core_os_map(int fd, int64_t offset_aligned, size_t len, int writable)
{
    if (len == 0) return NULL;
#ifdef _WIN32
    (void)writable;
    unsigned char *p = (unsigned char *)malloc(len);
    if (!p) return NULL;
    if (_lseeki64(fd, offset_aligned, SEEK_SET) < 0) { free(p); return NULL; }
    size_t got = 0;
    while (got < len) {
        int r = _read(fd, p + got, (unsigned)(len - got));
        if (r <= 0) break;
        got += (size_t)r;
    }
    if (got < len) memset(p + got, 0, len - got);
    return p;
#else
    void *p = mmap(NULL, len, writable ? (PROT_READ | PROT_WRITE) : PROT_READ, MAP_PRIVATE, fd,
                   (off_t)offset_aligned);
    return p == MAP_FAILED ? NULL : p;
#endif
}

int core_os_unmap(void *base, size_t len)
{
    if (!base) return 0;
#ifdef _WIN32
    (void)len;
    free(base);
    return 0;
#else
    return munmap(base, len);
#endif
}

int core_os_page_size(void)
{
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (int)si.dwAllocationGranularity;
#else
    return (int)sysconf(_SC_PAGESIZE);
#endif
}

/* ---------------------------------------------------------------------- */
/* time                                                                     */
/* ---------------------------------------------------------------------- */

void core_os_gettimeofday(int64_t *sec, int64_t *usec)
{
#ifdef _WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    uint64_t t = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    t = t / 10 - 11644473600000000ULL; /* 100ns since 1601 -> us since 1970 */
    if (sec) *sec = (int64_t)(t / 1000000);
    if (usec) *usec = (int64_t)(t % 1000000);
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (sec) *sec = tv.tv_sec;
    if (usec) *usec = tv.tv_usec;
#endif
}

void core_os_sleep_ms(uint32_t ms) { SDL_Delay(ms); }

int64_t core_os_time(void) { return (int64_t)time(NULL); }

/* ---------------------------------------------------------------------- */
/* threads                                                                  */
/* ---------------------------------------------------------------------- */

struct CoreOsMutex { SDL_mutex *m; };
struct CoreOsCond  { SDL_cond *c; };
struct CoreOsThread {
    SDL_Thread *t;
    CoreOsThreadFn fn;
    void *arg;
};

CoreOsMutex *core_os_mutex_create(void)
{
    CoreOsMutex *m = (CoreOsMutex *)calloc(1, sizeof *m);
    if (!m) return NULL;
    m->m = SDL_CreateMutex(); /* SDL mutexes are recursive */
    if (!m->m) { free(m); return NULL; }
    return m;
}

void core_os_mutex_destroy(CoreOsMutex *m)
{
    if (!m) return;
    SDL_DestroyMutex(m->m);
    free(m);
}

int core_os_mutex_lock(CoreOsMutex *m) { return m && SDL_LockMutex(m->m) == 0 ? 0 : -1; }

int core_os_mutex_trylock(CoreOsMutex *m)
{
    if (!m) return -1;
    int r = SDL_TryLockMutex(m->m);
    if (r == 0) return 0;
    return r == SDL_MUTEX_TIMEDOUT ? CORE_OS_EBUSY : -1;
}

int core_os_mutex_unlock(CoreOsMutex *m) { return m && SDL_UnlockMutex(m->m) == 0 ? 0 : -1; }

CoreOsCond *core_os_cond_create(void)
{
    CoreOsCond *c = (CoreOsCond *)calloc(1, sizeof *c);
    if (!c) return NULL;
    c->c = SDL_CreateCond();
    if (!c->c) { free(c); return NULL; }
    return c;
}

void core_os_cond_destroy(CoreOsCond *c)
{
    if (!c) return;
    SDL_DestroyCond(c->c);
    free(c);
}

int core_os_cond_signal(CoreOsCond *c) { return c && SDL_CondSignal(c->c) == 0 ? 0 : -1; }

int core_os_cond_wait(CoreOsCond *c, CoreOsMutex *m)
{
    return c && m && SDL_CondWait(c->c, m->m) == 0 ? 0 : -1;
}

int core_os_cond_timedwait(CoreOsCond *c, CoreOsMutex *m, int64_t sec, int64_t nsec)
{
    if (!c || !m) return -1;
    int64_t now_s, now_us;
    core_os_gettimeofday(&now_s, &now_us);
    int64_t ms = (sec - now_s) * 1000 + (nsec / 1000000 - now_us / 1000);
    if (ms < 0) ms = 0;
    int r = SDL_CondWaitTimeout(c->c, m->m, (Uint32)ms);
    if (r == 0) return 0;
    return r == SDL_MUTEX_TIMEDOUT ? CORE_OS_ETIMEDOUT : -1;
}

static int SDLCALL thread_trampoline(void *p)
{
    CoreOsThread *t = (CoreOsThread *)p;
    t->fn(t->arg);
    return 0;
}

CoreOsThread *core_os_thread_create(CoreOsThreadFn fn, void *arg)
{
    CoreOsThread *t = (CoreOsThread *)calloc(1, sizeof *t);
    if (!t) return NULL;
    t->fn = fn;
    t->arg = arg;
    t->t = SDL_CreateThread(thread_trampoline, "inotia", t);
    if (!t->t) { free(t); return NULL; }
    return t;
}

int core_os_thread_join(CoreOsThread *t)
{
    if (!t) return -1;
    SDL_WaitThread(t->t, NULL);
    free(t);
    return 0;
}

uint64_t core_os_thread_id(const CoreOsThread *t) { return t ? (uint64_t)SDL_GetThreadID(t->t) : 0; }
uint64_t core_os_thread_self_id(void) { return (uint64_t)SDL_ThreadID(); }
