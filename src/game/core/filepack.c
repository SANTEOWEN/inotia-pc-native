/* filepack.c - FILEPACK_*. */
#include "game/core/filepack.h"

#include <stdio.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/res.h"

#define INSTALL_FLAG_WRAPPED 0x01 /* INSTALLBASE.nFlags: file has the resource wrapper */

uint8_t   FILEPACK_bInstalled;
int       FILEPACK_hFile = -1;
uint16_t  FILEPACK_nCount;
uint32_t *FILEPACK_pOffset;

/* Closes the pack file and drops the offset table. */
static void FILEPACK_Close(void)
{
    if (FILEPACK_hFile >= 0) {
        FILE_Close(FILEPACK_hFile);
        FILEPACK_hFile = -1;
    }
    if (FILEPACK_pOffset != NULL) {
        MEM_Free(FILEPACK_pOffset);
        FILEPACK_pOffset = NULL;
    }
}

/* 0x001b0610 size 224
 * Opens an installed i_pack.dat; fails if it is missing or incomplete. */
int FILEPACK_Load(void)
{
    uint8_t bInstalled;
    uint16_t nCount;
    uint32_t *pOffset;
    int hFile;
    int i;

    hFile = FILE_Open(FILEPACK_FILE_NAME, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return 0;
    bInstalled = FILE_ReadUint8(hFile);
    if (bInstalled) {
        nCount = FILE_ReadUint16(hFile);
        /* PORT: the original allocated 8 bytes per entry for 4-byte offsets */
        pOffset = (uint32_t *)MEM_Malloc((size_t)nCount * sizeof(uint32_t));
        if (pOffset != NULL) {
            for (i = 0; i < nCount; i++)
                pOffset[i] = FILE_ReadUint32(hFile);
            FILEPACK_hFile = hFile;
            FILEPACK_pOffset = pOffset;
            FILEPACK_bInstalled = bInstalled;
            FILEPACK_nCount = nCount;
            return 1;
        }
    }
    FILE_Close(hFile);
    return 0;
}

/* 0x001b06f0 size 384
 * Starts a new i_pack.dat: writes a not-installed header with zero offsets. */
int FILEPACK_Create(void)
{
    uint8_t bInstalled = 0;
    int nCount = IMAGEFILEBASE_nRecordCount - 1;
    uint16_t nCount16 = (uint16_t)nCount;
    uint32_t *pOffset;
    int hFile;
    int i;

    pOffset = (uint32_t *)MEM_Malloc((size_t)nCount * sizeof(uint32_t));
    if (pOffset == NULL)
        return 0;
    for (i = 0; i < nCount; i++)
        pOffset[i] = 0;
    hFile = FILE_Open(FILEPACK_FILE_NAME, FILE_MODE_CREATE, FILE_TYPE_PRIVATE);
    if (hFile < 0) {
        MEM_Free(pOffset);
        return 0;
    }
    FILE_Write(hFile, &bInstalled, 1);
    FILE_Write(hFile, &nCount16, 2);
    for (i = 0; i < nCount; i++)
        FILE_Write(hFile, &pOffset[i], 4);
    FILEPACK_bInstalled = bInstalled;
    FILEPACK_nCount = nCount16;
    FILEPACK_hFile = hFile;
    FILEPACK_pOffset = pOffset;
    return 1;
}

/* 0x001b0870 size 296
 * Appends pack nPack (IMAGEFILEBASE row) to i_pack.dat. */
int FILEPACK_Install(int nPack)
{
    const INSTALLBASE_Record *pInstall;
    const char *szName;
    int nOffset;

    if (nPack < 0 || nPack >= FILEPACK_nCount)
        return 0;
    /* IMAGEFILEBASE.nFlags is the pack's INSTALLBASE row */
    pInstall = INSTALLBASE_GET(IMAGEFILEBASE_GET(nPack)->nFlags);
    nOffset = FILE_GetSizeFromHandle(FILEPACK_hFile);
    szName = MEMORYTEXT_GetText_E(pInstall->nFileNameExpr);
    if (!RES_MoveToFilePack(FILEPACK_hFile, szName, pInstall->nFlags & INSTALL_FLAG_WRAPPED))
        return 0;
    FILEPACK_pOffset[nPack] = (uint32_t)nOffset;
    return 1;
}

/* 0x001b0998 size 220
 * Rewrites the header with the final offsets and the installed flag. */
void FILEPACK_CreateComplete(void)
{
    int i;

    FILEPACK_bInstalled = 1;
    FILE_Seek(FILEPACK_hFile, 0, SEEK_SET);
    FILE_Write(FILEPACK_hFile, &FILEPACK_bInstalled, 1);
    FILE_Write(FILEPACK_hFile, &FILEPACK_nCount, 2);
    for (i = 0; i < FILEPACK_nCount; i++)
        FILE_Write(FILEPACK_hFile, &FILEPACK_pOffset[i], 4);
    FILEPACK_Close();
}

/* 0x001b0a74 size 76 */
void FILEPACK_Destroy(void)
{
    FILEPACK_Close();
}

/* 0x001b0ac0 size 40
 * SEEK_SET offsets are relative to the start of pack nPack. */
void FILEPACK_Seek(int nPack, int nOffset, int nWhence)
{
    if (nWhence == SEEK_SET)
        nOffset += (int)FILEPACK_pOffset[nPack];
    FILE_Seek(FILEPACK_hFile, nOffset, nWhence);
}

/* 0x001b0ae8 size 88 */
void FILEPACK_Remove(void)
{
    FILEPACK_Close();
    CS_fsRemove(FILEPACK_FILE_NAME, FILE_TYPE_PRIVATE);
}

/* 0x001b0b40 size 76 */
void FILEPACK_Reset(void)
{
    if (FILEPACK_hFile >= 0) {
        FILE_Close(FILEPACK_hFile);
        FILEPACK_hFile = -1;
    }
    FILEPACK_hFile = FILE_Open(FILEPACK_FILE_NAME, FILE_MODE_READ, FILE_TYPE_PRIVATE);
}
