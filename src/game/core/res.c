/* res.c - RES_*: resource loading. */
#include "game/core/res.h"

#include <stdio.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/lzma.h"
#include "game/core/mem.h"

#define RES_WRAP_LZMA 1 /* first byte of a wrapped resource: LZMA blob follows */

/* 0x0014a6e8 size 172 */
intptr_t RES_LoadToHeap(const char *szName, int *pnSize)
{
    uintptr_t nSize;
    intptr_t nID;
    uint8_t *pData;

    nID = CS_knlGetResourceID(szName, &nSize);
    if ((uintptr_t)nID >= (uintptr_t)-3)
        return RES_ERROR_NOT_FOUND;
    pData = (uint8_t *)CS_knlCalloc(nSize);
    if (pData == NULL)
        return RES_ERROR_NO_MEMORY;
    if (CS_knlGetResource(nID, pData, (intptr_t)nSize) != 0)
        return RES_ERROR_READ; /* the buffer leaks, as in the original */
    if (pnSize != NULL)
        *pnSize = (int)nSize;
    return (intptr_t)pData;
}

/* 0x0014a794 size 264 */
int RES_LoadToPool(const char *szName, uint8_t **ppData, int *pnSize)
{
    int nSize;
    intptr_t hData;
    uint8_t *pData;

    hData = RES_LoadToHeap(szName, &nSize);
    /* PORT: the original went on with an unset size and an error code as the
     * source handle when the resource is missing; fail cleanly instead. */
    if (RES_IsError(hData))
        return RES_ERROR_NO_MEMORY;
    pData = (uint8_t *)MEM_Malloc((size_t)nSize);
    if (pData == NULL) {
        CS_knlFree((void *)hData);
        return RES_ERROR_NO_MEMORY;
    }
    memcpy(pData, (const void *)hData, (size_t)nSize);
    CS_knlFree((void *)hData);
    if (pnSize != NULL)
        *pnSize = nSize;
    *ppData = pData;
    return 0;
}

/* 0x0014a89c size 392 */
int RES_MoveToFilePack(int hFile, const char *szName, int bUnwrap)
{
    int nSize = 0;
    intptr_t hData;
    const uint8_t *pRes;
    uint8_t *pDecoded = NULL;
    const uint8_t *pWrite;
    int nWrite;
    int bOk;

    hData = RES_LoadToHeap(szName, &nSize);
    if (RES_IsError(hData))
        return 0; /* PORT: see RES_LoadToPool */
    pRes = (const uint8_t *)hData;
    if (!bUnwrap) {
        pWrite = pRes;
        nWrite = nSize;
    } else if (pRes[0] == RES_WRAP_LZMA) {
        int bDecoded = LZMA_Decode(pRes + 1, nSize - 1, &pDecoded, &nWrite);
        CS_knlFree((void *)hData);
        if (!bDecoded)
            return 0;
        hData = 0;
        pWrite = pDecoded;
    } else {
        pWrite = pRes + 1;
        nWrite = nSize - 1;
    }
    FILE_Seek(hFile, 0, SEEK_END);
    bOk = FILE_WriteAll(hFile, pWrite, nWrite);
    if (hData != 0)
        CS_knlFree((void *)hData);
    if (pDecoded != NULL)
        MEM_Free(pDecoded);
    return bOk ? 1 : 0;
}

/* 0x0014aa24 size 96 */
int RES_MoveToFileEx(const char *szName, int bUnwrap)
{
    int hFile;
    int bOk;

    hFile = FILE_Open(szName, FILE_MODE_CREATE, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return 0;
    bOk = RES_MoveToFilePack(hFile, szName, bUnwrap);
    FILE_Close(hFile);
    return bOk;
}
