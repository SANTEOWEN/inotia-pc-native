/* file.c - FILE_*: helpers over CS_fs*. */
#include "game/core/file.h"

#include <stdio.h>

#include "game/core/core_extern.h"

#define FILE_DEFAULT_FREE_SPACE 0xa00000 /* reported when CS_fsAvailable fails */

/* 0x00144b90 size 28 */
int FILE_Open(const char *szName, int nMode, int nType)
{
    return (int)CS_fsOpen(szName, nMode, nType);
}

/* 0x00144bac size 28 */
int FILE_Read(int hFile, void *pBuffer, int nSize)
{
    return (int)CS_fsRead(hFile, pBuffer, nSize);
}

/* 0x00144bc8 size 96 */
int FILE_ReadAll(int hFile, void *pBuffer, int nSize)
{
    uint8_t *p = (uint8_t *)pBuffer;
    int nRead;
    int nLeft;

    do {
        nRead = (int)CS_fsRead(hFile, p, nSize);
        if (nRead < 1)
            return 0;
        nLeft = nSize - nRead;
        p += nRead;
        if (nRead > nSize)
            break;
        nSize = nLeft;
    } while (nLeft != 0);
    return 1;
}

/* 0x00144c28 size 84 */
int32_t FILE_ReadInt32(int hFile)
{
    int32_t v = 0;
    CS_fsRead(hFile, &v, 4);
    return v;
}

/* 0x00144c7c size 88 */
int32_t FILE_ReadInt24(int hFile)
{
    int32_t v = 0;
    CS_fsRead(hFile, &v, 3);
    return v;
}

/* 0x00144cd4 size 84 */
int16_t FILE_ReadInt16(int hFile)
{
    int16_t v = 0;
    CS_fsRead(hFile, &v, 2);
    return v;
}

/* 0x00144d28 size 84 */
int8_t FILE_ReadInt8(int hFile)
{
    int8_t v = 0;
    CS_fsRead(hFile, &v, 1);
    return v;
}

/* 0x00144d7c size 84 */
uint32_t FILE_ReadUint32(int hFile)
{
    uint32_t v = 0;
    CS_fsRead(hFile, &v, 4);
    return v;
}

/* 0x00144dd0 size 88 */
uint32_t FILE_ReadUint24(int hFile)
{
    uint32_t v = 0;
    CS_fsRead(hFile, &v, 3);
    return v;
}

/* 0x00144e28 size 84 */
uint16_t FILE_ReadUint16(int hFile)
{
    uint16_t v = 0;
    CS_fsRead(hFile, &v, 2);
    return v;
}

/* 0x00144e7c size 84 */
uint8_t FILE_ReadUint8(int hFile)
{
    uint8_t v = 0;
    CS_fsRead(hFile, &v, 1);
    return v;
}

/* 0x00144ed0 size 28 */
int FILE_Write(int hFile, const void *pBuffer, int nSize)
{
    return (int)CS_fsWrite(hFile, pBuffer, nSize);
}

/* 0x00144eec size 96 */
int FILE_WriteAll(int hFile, const void *pBuffer, int nSize)
{
    const uint8_t *p = (const uint8_t *)pBuffer;
    int nWritten;
    int nLeft;

    do {
        nWritten = (int)CS_fsWrite(hFile, p, nSize);
        if (nWritten < 1)
            return 0;
        nLeft = nSize - nWritten;
        p += nWritten;
        if (nWritten > nSize)
            break;
        nSize = nLeft;
    } while (nLeft != 0);
    return 1;
}

/* 0x00144f4c size 24 */
int FILE_Close(int hFile)
{
    return (int)CS_fsClose(hFile);
}

/* 0x00144f64 size 32 */
int FILE_Seek(int hFile, int nOffset, int nWhence)
{
    return (int)CS_fsSeek(hFile, nOffset, nWhence);
}

/* 0x00144f84 size 168 */
int FILE_GetSize(const char *szName)
{
    int hFile;
    int nCur;
    int nBegin;
    int nEnd;
    int nSize = 0;

    hFile = FILE_Open(szName, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return 0;
    nCur = (int)CS_fsSeek(hFile, 0, SEEK_CUR);
    nBegin = (int)CS_fsSeek(hFile, 0, SEEK_SET);
    if (nBegin >= 0) {
        nEnd = (int)CS_fsSeek(hFile, 0, SEEK_END);
        if (nEnd >= 0) {
            CS_fsSeek(hFile, nCur, SEEK_SET);
            nSize = nEnd - nBegin;
        }
    }
    CS_fsClose(hFile);
    return nSize;
}

/* 0x0014502c size 132 */
int FILE_GetSizeFromHandle(int hFile)
{
    int nCur;
    int nBegin;
    int nEnd;

    nCur = (int)CS_fsSeek(hFile, 0, SEEK_CUR);
    nBegin = (int)CS_fsSeek(hFile, 0, SEEK_SET);
    if (nBegin >= 0) {
        nEnd = (int)CS_fsSeek(hFile, 0, SEEK_END);
        if (nEnd >= 0) {
            CS_fsSeek(hFile, nCur, SEEK_SET);
            return nEnd - nBegin;
        }
    }
    return 0;
}

/* 0x001450b0 size 32 */
int FILE_GetFreeSpace(void)
{
    int nFree = (int)CS_fsAvailable();
    return nFree < 0 ? FILE_DEFAULT_FREE_SPACE : nFree;
}

/* 0x001450d0 size 56 */
int FILE_IsExist(const char *szName)
{
    int hFile = FILE_Open(szName, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return 0;
    CS_fsClose(hFile);
    return 1;
}
