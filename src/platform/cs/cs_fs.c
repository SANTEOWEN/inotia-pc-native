/* cs_fs.c - CS_fs*: the game's writable file system (user dir + package
 * name), plain descriptor I/O as in the original (open/read/write/lseek/
 * fsync/stat/unlink/rename/mkdir/opendir). Relative names resolve to
 * "<user dir><package>/<name>" ("%s%s/%s"), absolute names are used as is.
 * Access type 1 (user storage) is the only one accepted, as in the original. */
#include "cs_internal.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#define fs_open(p, f, m)   _open((p), (f) | _O_BINARY, (m))
#define fs_read(fd, b, n)  _read((fd), (b), (unsigned)(n))
#define fs_write(fd, b, n) _write((fd), (b), (unsigned)(n))
#define fs_lseek(fd, o, w) _lseeki64((fd), (o), (w))
#define fs_close(fd)       _close(fd)
#define fs_fsync(fd)       _commit(fd)
#define fs_unlink(p)       _unlink(p)
#define fs_mkdir(p)        _mkdir(p)
#define fs_rmdir(p)        _rmdir(p)
typedef struct _stat64 fs_stat_t;
#define FS_S_IWRITE _S_IWRITE
#define fs_stat(p, st)     _stat64((p), (st))
#define fs_lstat(p, st)    _stat64((p), (st))
#else
#include <dirent.h>
#include <sys/statvfs.h>
#include <unistd.h>
#define fs_open(p, f, m)   open((p), (f), (m))
#define fs_read(fd, b, n)  read((fd), (b), (n))
#define fs_write(fd, b, n) write((fd), (b), (n))
#define fs_lseek(fd, o, w) lseek((fd), (off_t)(o), (w))
#define fs_close(fd)       close(fd)
#define fs_fsync(fd)       fsync(fd)
#define fs_unlink(p)       unlink(p)
#define fs_mkdir(p)        mkdir((p), 0770)
#define fs_rmdir(p)        rmdir(p)
typedef struct stat fs_stat_t;
#define FS_S_IWRITE S_IWUSR
#define fs_stat(p, st)     stat((p), (st))
#define fs_lstat(p, st)    lstat((p), (st))
#endif

/* Path buffers are 256 bytes in the original (__strcpy_chk(..., 0x100)). */
#define FS_NAME_MAX 0x100

int CS_fsResolvePath(const char *name, char *out, size_t out_size)
{
    int n;
    if (name[0] == '/'
#ifdef _WIN32
        || (name[0] && name[1] == ':')
#endif
       )
        n = snprintf(out, out_size, "%s", name);
    else
        n = snprintf(out, out_size, "%s%s/%s", jGetUserDir(), jGetPackageName(), name);
    return (n < 0 || (size_t)n >= out_size) ? -1 : 0;
}

/* errno -> CS error, the mapping shared by open/stat/attribute. */
static intptr_t fs_error(int err)
{
    switch (err) {
    case ENOENT: return CS_E_NOENT;
    case EBADF: return CS_E_BADFD;
    case EACCES: return CS_E_ACCESS;
    case EISDIR: return CS_E_BADPARAM;
    case ENAMETOOLONG: return CS_E_NAMETOOLONG;
    default: return CS_E_ERROR;
    }
}

/* 0x0022c54c size 468
 * mode 1 = read, 2 = append (create), 4 = write/truncate (create),
 * 8 = read/write (create). Any other mode returns 0 (no file). */
intptr_t CS_fsOpen(const char *name, intptr_t mode, intptr_t access)
{
    char path[CS_PATH_MAX];
    int fd;

    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    switch (mode) {
    case CS_FS_READ:
        fd = fs_open(path, O_RDONLY, 0);
        break;
    case CS_FS_APPEND:
        fd = fs_open(path, O_WRONLY | O_CREAT, 0600);
        if (fd != -1) {
            fs_lseek(fd, 0, SEEK_END);
            return fd;
        }
        break;
    case CS_FS_TRUNC:
        fd = fs_open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        break;
    case CS_FS_RDWR_CREATE:
        fd = fs_open(path, O_RDWR | O_CREAT, 0600);
        break;
    default:
        return 0;
    }
    if (fd == -1) return fs_error(errno);
    return fd;
}

/* 0x0022d600 size 8 */
intptr_t CS_fsOpenEx(const char *name, intptr_t mode, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsOpen(name, mode, access);
}

/* 0x0022c720 size 4 */
intptr_t CS_fsSeek(intptr_t fd, intptr_t offset, int whence)
{
    return (intptr_t)fs_lseek((int)fd, offset, whence);
}

/* 0x0022c724 size 36 */
intptr_t CS_fsRead(intptr_t fd, void *buf, size_t n)
{
    int r = (int)fs_read((int)fd, buf, n);
    return r == -1 ? CS_E_ERROR : r;
}

/* 0x0022c748 size 32 */
intptr_t CS_fsWrite(intptr_t fd, const void *buf, size_t n)
{
    int r = (int)fs_write((int)fd, buf, n);
    return r == -1 ? CS_E_ERROR : r;
}

/* 0x0022c768 size 100
 * fsync first; an EIO/ENOSPC/EDQUOT sync failure is reported as -1 even when
 * close succeeds (the save code checks this to detect a lost write). */
intptr_t CS_fsClose(intptr_t fd)
{
    int sync = fs_fsync((int)fd);
    int err = errno;
    int r = fs_close((int)fd);
    if (sync != 0 && (err == EIO || err == ENOSPC
#ifdef EDQUOT
                      || err == EDQUOT
#endif
                      ))
        return CS_E_ERROR;
    return r;
}

/* 0x0022d5dc size 12 */
intptr_t CS_fsTell(intptr_t fd)
{
    return (intptr_t)fs_lseek((int)fd, 0, SEEK_CUR);
}

/* 0x0022c7cc size 420
 * attr: 0x30 = readable+writable file, 0x10 if the owner-write bit is clear,
 * | 1 for a directory; ctime and size as stat reports them. */
intptr_t CS_fsFileAttribute(const char *name, CS_FileAttribute *attr, intptr_t access)
{
    char path[CS_PATH_MAX];
    fs_stat_t st;

    if (!name) return CS_E_BADPARAM;
    if (!attr) return CS_E_ERROR;
    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    memset(attr, 0, sizeof *attr);
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (fs_lstat(path, &st) == -1) return fs_error(errno);
    attr->attr = ((st.st_mode & FS_S_IWRITE) ? 0x30u : 0x10u) | ((st.st_mode & S_IFDIR) ? 1u : 0u);
    attr->ctime = (int64_t)st.st_ctime;
    attr->size = (int64_t)st.st_size;
    return 0;
}

/* 0x0022d608 size 8 */
intptr_t CS_fsFileAttributeEx(const char *name, CS_FileAttribute *attr, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsFileAttribute(name, attr, access);
}

/* 0x0022ca80 size 340: 0 if the path exists. */
intptr_t CS_fsIsExist(const char *name, intptr_t access)
{
    char path[CS_PATH_MAX];
    fs_stat_t st;

    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (fs_stat(path, &st) == -1) return fs_error(errno);
    return 0;
}

/* 0x0022d640 size 8 */
intptr_t CS_fsIsExistEx(const char *name, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsIsExist(name, access);
}

/* 0x0022c970 size 272 */
intptr_t CS_fsRemove(const char *name, intptr_t access)
{
    char path[CS_PATH_MAX];

    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (CS_fsIsExist(name, CS_FS_ACCESS_USER) != 0) return CS_E_NOENT;
    return fs_unlink(path);
}

/* 0x0022d610 size 8 */
intptr_t CS_fsRemoveEx(const char *name, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsRemove(name, access);
}

/* 0x0022cbd4 size 400 */
intptr_t CS_fsRename(const char *from, const char *to, intptr_t access)
{
    char src[CS_PATH_MAX], dst[CS_PATH_MAX];

    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(from, src, sizeof src) != 0 || CS_fsResolvePath(to, dst, sizeof dst) != 0)
        return CS_E_NAMETOOLONG;
#ifdef _WIN32
    /* POSIX rename replaces an existing target; MoveFileEx does the same. */
    return MoveFileExA(src, dst, MOVEFILE_REPLACE_EXISTING) ? 0 : CS_E_ERROR;
#else
    return rename(src, dst);
#endif
}

/* 0x0022d618 size 8 */
intptr_t CS_fsRenameEx(const char *from, const char *to, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsRename(from, to, access);
}

/* 0x0022cd64 size 340 */
intptr_t CS_fsMkDir(const char *name, intptr_t access)
{
    char path[CS_PATH_MAX];

    if (!name) return CS_E_BADPARAM;
    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (fs_mkdir(path) == 0) return 0;
    switch (errno) {
    case EEXIST: return CS_E_EXIST;
    case ENOENT: return CS_E_NOENT;
    case EROFS: case ENOTDIR: return CS_E_BADPARAM;
    case EACCES: return CS_E_ACCESS;
    case ENAMETOOLONG: return CS_E_NAMETOOLONG;
    default: return CS_E_ERROR;
    }
}

/* 0x0022d620 size 8 */
intptr_t CS_fsMkDirEx(const char *name, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsMkDir(name, access);
}

/* 0x0022ceb8 size 388 */
intptr_t CS_fsRmDir(const char *name, intptr_t access)
{
    char path[CS_PATH_MAX];

    if (!name) return CS_E_BADPARAM;
    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(name, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (fs_rmdir(path) == 0) return 0;
    switch (errno) {
    case ENOTEMPTY: case EEXIST: return CS_E_EXIST;
    case EBUSY: return CS_E_BUSY;
    case ENOENT: return CS_E_NOENT;
    case EROFS: case ENOTDIR: return CS_E_BADPARAM;
    case EACCES: return CS_E_ACCESS;
    case ENAMETOOLONG: return CS_E_NAMETOOLONG;
    default: return CS_E_ERROR;
    }
}

/* 0x0022d628 size 8 */
intptr_t CS_fsRmDirEx(const char *name, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsRmDir(name, access);
}

/* Directory walk shared by CS_fsList/CS_fsGetCounts: calls fn for every entry
 * except ".", ".." and "lib" (the Android app dir's native-lib link).
 * Returns 0, or -1 if the directory cannot be opened. */
typedef int (*fs_dir_fn)(const char *entry, void *ctx);
static int fs_walk(const char *path, fs_dir_fn fn, void *ctx)
{
#ifdef _WIN32
    char pattern[CS_PATH_MAX + 4];
    WIN32_FIND_DATAA fd;
    snprintf(pattern, sizeof pattern, "%s\\*", path);
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return -1;
    do {
        const char *e = fd.cFileName;
        if (!strcmp(e, "lib") || !strcmp(e, ".") || !strcmp(e, "..")) continue;
        if (fn(e, ctx) != 0) break;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(path);
    struct dirent *de;
    if (!d) return -1;
    while ((de = readdir(d)) != NULL) {
        const char *e = de->d_name;
        if (!strcmp(e, "lib") || !strcmp(e, ".") || !strcmp(e, "..")) continue;
        if (fn(e, ctx) != 0) break;
    }
    closedir(d);
#endif
    return 0;
}

typedef struct { char *buf; size_t size; int used; int overflow; } fs_list_ctx;
static int fs_list_add(const char *entry, void *ctx)
{
    fs_list_ctx *c = (fs_list_ctx *)ctx;
    int len = (int)strlen(entry);
    if ((intptr_t)c->size <= c->used + len + 1) { c->overflow = 1; return 1; }
    memcpy(c->buf + c->used, entry, (size_t)len);
    c->buf[c->used + len] = 0;
    c->used += len + 1;
    return 0;
}

/* 0x0022d03c size 612
 * Fills `out` with NUL-separated entry names; returns the bytes used, or
 * CS_E_SHORTBUF if they do not fit. */
intptr_t CS_fsList(const char *dir, void *out, size_t out_size, intptr_t access)
{
    char path[CS_PATH_MAX];
    fs_list_ctx c;

    if (!dir) return CS_E_BADPARAM;
    if (!out || (intptr_t)out_size < 1) return CS_E_SHORTBUF;
    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(dir, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    c.buf = (char *)CS_GETDPTR(CS_knlAlloc(out_size));
    if (!c.buf) return CS_E_ERROR;
    memset(c.buf, 0, out_size);
    c.size = out_size;
    c.used = 0;
    c.overflow = 0;
    if (fs_walk(path, fs_list_add, &c) != 0) {
        CS_knlFree(c.buf);
        return CS_E_ERROR;
    }
    intptr_t r = c.overflow ? CS_E_SHORTBUF : c.used;
    if (!c.overflow) memcpy(out, c.buf, out_size);
    CS_knlFree(c.buf);
    return r;
}

/* 0x0022d630 size 8 */
intptr_t CS_fsListEx(const char *dir, void *out, size_t out_size, intptr_t access)
{
    return CS_fsList(dir, out, out_size, access);
}

static int fs_count_add(const char *entry, void *ctx)
{
    (void)entry;
    ++*(intptr_t *)ctx;
    return 0;
}

/* 0x0022d440 size 412: number of entries in the directory. */
intptr_t CS_fsGetCounts(const char *dir, intptr_t access)
{
    char path[CS_PATH_MAX];
    intptr_t n = 0;

    if (!dir) return CS_E_BADPARAM;
    if (access != CS_FS_ACCESS_USER) return CS_E_ACCESS;
    if (CS_fsResolvePath(dir, path, sizeof path) != 0) return CS_E_NAMETOOLONG;
    if (fs_walk(path, fs_count_add, &n) != 0) return CS_E_ERROR;
    return n;
}

/* 0x0022d638 size 8 */
intptr_t CS_fsGetCountsEx(const char *dir, intptr_t unused, intptr_t access)
{
    (void)unused;
    return CS_fsGetCounts(dir, access);
}

/* statfs on the user dir: f_blocks * f_bsize (total) / f_bavail * f_bsize. */
static int64_t fs_space(int available)
{
#ifdef _WIN32
    ULARGE_INTEGER avail, total, freeb;
    if (!GetDiskFreeSpaceExA(jGetUserDir(), &avail, &total, &freeb)) return CS_E_ERROR;
    return (int64_t)(available ? avail.QuadPart : total.QuadPart);
#else
    struct statvfs sv;
    if (statvfs(jGetUserDir(), &sv) != 0) return CS_E_ERROR;
    return (int64_t)(available ? sv.f_bavail : sv.f_blocks) * (int64_t)sv.f_frsize;
#endif
}

/* The game compares these against small save-file sizes; the 32-bit variants
 * (TotalSpace/Available) clamp so a big disk never reads as negative. */
static intptr_t clamp31(int64_t v) { return v > 0x7fffffff ? 0x7fffffff : (intptr_t)v; }
/* 0x0022d2a0 size 108 */
intptr_t CS_fsTotalSpace(void) { return clamp31(fs_space(0)); }
/* 0x0022d30c size 96 */
intptr_t CS_fsTotalSpace2(void) { return (intptr_t)fs_space(0); }
/* 0x0022d36c size 112 */
intptr_t CS_fsAvailable(void) { return clamp31(fs_space(1)); }
/* 0x0022d3dc size 100 */
intptr_t CS_fsAvailable2(void) { return (intptr_t)fs_space(1); }

/* 0x0022d5e8 size 24 */
intptr_t CS_fsGetFileDescriptor(const char *name, int32_t out_offset_length[2], int close_after)
{
    return jGetFileDescriptorFromAsset(name, out_offset_length, close_after);
}
