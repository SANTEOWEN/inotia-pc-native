/* vfs.h - read-only virtual file system over the decoded asset dir, plus a
 * writable save dir. Replaces AAssetManager / APK asset access.
 *
 * Game paths are the paths as they appear inside the APK's assets/ folder
 * ("data/map01.dat", "img\\ui.png" ...). They are normalised (backslashes,
 * leading "./" or "/", "assets/" prefix) and resolved under the data dir.
 * If an exact match fails, a case-insensitive lookup is tried so that Linux
 * behaves like the Windows file system. */
#ifndef INOTIA_PLAT_VFS_H
#define INOTIA_PLAT_VFS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VfsFile VfsFile;

/* data_dir: decoded asset root (default "./data"); save_dir NULL => SDL_GetPrefPath. */
int  vfs_init(const char *data_dir, const char *save_dir);
void vfs_shutdown(void);
const char *vfs_data_dir(void);
const char *vfs_save_dir(void);

/* --- read-only assets --- */
VfsFile *vfs_open(const char *path);
size_t   vfs_read(VfsFile *f, void *buf, size_t n);
int      vfs_seek(VfsFile *f, int64_t off, int whence); /* SEEK_SET/CUR/END, 0 on success */
int64_t  vfs_tell(VfsFile *f);
int64_t  vfs_size(VfsFile *f);
void     vfs_close(VfsFile *f);
int      vfs_exists(const char *path);
/* Host path of an existing asset (same lookup as vfs_open, including the
 * case-insensitive fallback). Returns 0 on success. Used by the decompiled
 * File::GetFullPathName, which opens files by host path. */
int      vfs_resolve(const char *path, char *out, size_t out_size);
/* Whole file, NUL-terminated (extra byte not counted in *size). free() it. */
void    *vfs_read_all(const char *path, size_t *size);

/* --- save data (SharedPreferences / internal storage replacement) --- */
/* Resolve `name` inside the save dir into `out`. Returns 0 on success. */
int   vfs_save_path(const char *name, char *out, size_t out_size);
void *vfs_save_read_all(const char *name, size_t *size);
int   vfs_save_write_all(const char *name, const void *data, size_t size); /* atomic-ish */

#ifdef __cplusplus
}
#endif
#endif
