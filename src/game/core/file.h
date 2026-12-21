/* file.h - FILE_*: thin helpers over the CS_fs* file API.
 *
 * Every FILE_* call goes to CS_fsOpen and friends, which resolve names in the
 * app's private (writable) directory: jGetUserDir()+package+"/"+name on
 * Android, the save dir (vfs_save_dir) on PC. Read-only APK assets are not
 * reached from here; they go through the resource manager (RES_*). */
#ifndef INOTIA_GAME_CORE_FILE_H
#define INOTIA_GAME_CORE_FILE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CS_fsOpen access modes, as used by the game. */
enum {
    FILE_MODE_READ   = 1, /* O_RDONLY */
    FILE_MODE_APPEND = 2, /* O_WRONLY|O_CREAT, then seek to the end */
    FILE_MODE_CREATE = 4, /* O_WRONLY|O_CREAT|O_TRUNC */
    FILE_MODE_RDWR   = 8  /* O_RDWR|O_CREAT */
};

/* CS_fsOpen location type: 1 = the app's private directory. */
#define FILE_TYPE_PRIVATE 1

int      FILE_Open(const char *szName, int nMode, int nType);
int      FILE_Read(int hFile, void *pBuffer, int nSize);
int      FILE_ReadAll(int hFile, void *pBuffer, int nSize);
int32_t  FILE_ReadInt32(int hFile);
int32_t  FILE_ReadInt24(int hFile);
int16_t  FILE_ReadInt16(int hFile);
int8_t   FILE_ReadInt8(int hFile);
uint32_t FILE_ReadUint32(int hFile);
uint32_t FILE_ReadUint24(int hFile);
uint16_t FILE_ReadUint16(int hFile);
uint8_t  FILE_ReadUint8(int hFile);
int      FILE_Write(int hFile, const void *pBuffer, int nSize);
int      FILE_WriteAll(int hFile, const void *pBuffer, int nSize);
int      FILE_Close(int hFile);
int      FILE_Seek(int hFile, int nOffset, int nWhence);
int      FILE_GetSize(const char *szName);
int      FILE_GetSizeFromHandle(int hFile);
int      FILE_GetFreeSpace(void);
int      FILE_IsExist(const char *szName);

#ifdef __cplusplus
}
#endif
#endif
