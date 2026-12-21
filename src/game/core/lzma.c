/* lzma.c - LZMA_*: wrappers around the LZMA SDK decoder. */
#include "game/core/lzma.h"

#include <LzmaDec.h>

#include "game/core/core_extern.h"
#include "game/core/mem.h"

#define LZMA_PROPS_OFFSET 1
#define LZMA_SIZE_OFFSET  6
#define LZMA_MAX_PROPS_BYTE (9 * 5 * 5 - 1) /* lc < 9, lp < 5, pb < 5 */

/* The LZMA_* decoders took their probability tables from the MEM pool,
 * LZMA_Compression_* from CS_knlAlloc; the SDK's allocator hooks keep that. */
static void *LZMA_AllocFromPool(ISzAllocPtr p, size_t nSize) { (void)p; return MEM_Malloc(nSize); }
static void LZMA_FreeToPool(ISzAllocPtr p, void *pAddress) { (void)p; MEM_Free(pAddress); }
static const ISzAlloc LZMA_allocPool = { LZMA_AllocFromPool, LZMA_FreeToPool };

static void *LZMA_AllocFromKernel(ISzAllocPtr p, size_t nSize)
{
    (void)p;
    return CS_GETDPTR(CS_knlAlloc(nSize));
}
static void LZMA_FreeToKernel(ISzAllocPtr p, void *pAddress)
{
    (void)p;
    if (pAddress != NULL)
        CS_knlFree((intptr_t)pAddress);
}
static const ISzAlloc LZMA_allocKernel = { LZMA_AllocFromKernel, LZMA_FreeToKernel };

/* The old SDK's LzmaDecodeProperties + LzmaDecode pair, one call. */
static int LZMA_DecodeStream(const uint8_t *pBlob, int nBlobSize, uint8_t *pOut, int nOutSize,
                             const ISzAlloc *pAlloc)
{
    SizeT nDst = (SizeT)nOutSize;
    SizeT nSrc;
    ELzmaStatus status;

    if (nBlobSize < LZMA_BLOB_HEADER_SIZE)
        return 0;
    nSrc = (SizeT)(nBlobSize - LZMA_BLOB_HEADER_SIZE);
    return LzmaDecode(pOut, &nDst, pBlob + LZMA_BLOB_HEADER_SIZE, &nSrc, pBlob + LZMA_PROPS_OFFSET,
                      LZMA_PROPS_SIZE, LZMA_FINISH_ANY, &status, pAlloc) == SZ_OK;
}

/* 0x001492e0 size 8 */
int LZMA_GetDecodeSize(const uint8_t *pBlob)
{
    return (int)MEM_ReadUint32(pBlob + LZMA_SIZE_OFFSET);
}

/* 0x001492e8 size 268 */
int LZMA_Decode(const uint8_t *pBlob, int nBlobSize, uint8_t **ppOut, int *pnOutSize)
{
    int nSize = LZMA_GetDecodeSize(pBlob);
    uint8_t *pOut = (uint8_t *)MEM_Malloc((size_t)nSize);

    if (pOut == NULL)
        return 0;
    if (LZMA_DecodeStream(pBlob, nBlobSize, pOut, nSize, &LZMA_allocPool) && nSize >= 0) {
        *ppOut = pOut;
        if (pnOutSize != NULL)
            *pnOutSize = nSize;
        return 1;
    }
    MEM_Free(pOut);
    return 0;
}

/* 0x001493f4 size 216 */
int LZMA_DecodeEx(const uint8_t *pBlob, int nBlobSize, uint8_t *pOut, int nOutSize)
{
    if (!LZMA_DecodeStream(pBlob, nBlobSize, pOut, nOutSize, &LZMA_allocPool))
        return -1;
    return nOutSize;
}

/* 0x001494cc size 276 */
int LZMA_DecodeToHeap(const uint8_t *pBlob, int nBlobSize, intptr_t *phOut, int *pnOutSize)
{
    int nSize = LZMA_GetDecodeSize(pBlob);
    intptr_t hOut = CS_knlCalloc((size_t)nSize);

    if (hOut == 0)
        return 0;
    if (LZMA_DecodeStream(pBlob, nBlobSize, (uint8_t *)CS_GETDPTR(hOut), nSize, &LZMA_allocPool)
        && nSize >= 0) {
        *phOut = hOut;
        if (pnOutSize != NULL)
            *pnOutSize = nSize;
        return 1;
    }
    CS_knlFree(hOut);
    return 0;
}

/* 0x00267240 size 8 */
int LZMA_Compression_Encode(void)
{
    return LZMA_COMPRESSION_UNSUPPORTED;
}

/* 0x00267248 size 364 */
int LZMA_Compression_Decode(const uint8_t *pBlob, int nBlobSize, intptr_t *phOut,
                            uint32_t *pnOutSize)
{
    if (nBlobSize < LZMA_BLOB_HEADER_SIZE + 1 || pBlob[LZMA_PROPS_OFFSET] > LZMA_MAX_PROPS_BYTE)
        return LZMA_COMPRESSION_BAD_HEADER;
    *pnOutSize = MEM_ReadUint32(pBlob + LZMA_SIZE_OFFSET);
    *phOut = CS_knlAlloc(*pnOutSize);
    if (*phOut == 0)
        return LZMA_COMPRESSION_NO_MEMORY;
    if (!LZMA_DecodeStream(pBlob, nBlobSize, (uint8_t *)CS_GETDPTR(*phOut), (int)*pnOutSize,
                           &LZMA_allocKernel)) {
        CS_knlFree(*phOut);
        return LZMA_COMPRESSION_BAD_DATA;
    }
    return LZMA_COMPRESSION_OK;
}

/* 0x00267f28 size 8 */
int LZMA_Compression_EncodeHeap(void)
{
    return LZMA_COMPRESSION_UNSUPPORTED;
}

/* 0x00267f30 size 404 */
int LZMA_Compression_DecodeHeap(intptr_t hBlob, int nOffset, int nBlobSize, intptr_t *phOut,
                                uint32_t *pnOutSize)
{
    const uint8_t *pBlob = (const uint8_t *)CS_GETDPTR(hBlob) + nOffset;

    if (nBlobSize < LZMA_BLOB_HEADER_SIZE + 1 || pBlob[LZMA_PROPS_OFFSET] > LZMA_MAX_PROPS_BYTE)
        return LZMA_COMPRESSION_BAD_HEADER;
    *pnOutSize = MEM_ReadUint32(pBlob + LZMA_SIZE_OFFSET);
    *phOut = CS_knlAlloc(*pnOutSize);
    if (*phOut == 0)
        return LZMA_COMPRESSION_NO_MEMORY;
    if (!LZMA_DecodeStream(pBlob, nBlobSize, (uint8_t *)CS_GETDPTR(*phOut), (int)*pnOutSize,
                           &LZMA_allocKernel)) {
        CS_knlFree(*phOut);
        return LZMA_COMPRESSION_BAD_DATA;
    }
    return LZMA_COMPRESSION_OK;
}
