/* mem.c - MEM_*: pool allocator and buffer readers/writers. */
#include "game/core/mem.h"

#include <string.h>

#include "game/core/core_extern.h"

int64_t   MEM_nChainsCount;
intptr_t  MEM_nChainsMemID;
int64_t   MEM_nCurChainCnt;
int       MEM_nGapMemory;
intptr_t  MEM_nPoolMemID;
size_t    MEM_nTotalPoolSize;
size_t    MEM_nUsedPoolSize;
uint8_t  *MEM_pBasePtr;
MEMCHAIN *MEM_pChainPool;
uint8_t  *MEM_pCurrentPool;
int       MEM_nChainEmpty = -1;
int       MEM_nChainUsed = -1;

#define MEM_POOL_MIN   0x600000
#define MEM_POOL_MAX   0x800000
#define MEM_POOL_GUARD 0x64000

/* PORT: the original rounds block ends up to 4 bytes. Blocks here can hold
 * pointers, which x86-64 wants 8-aligned (UBSan), so the port rounds to 8. */
#define MEM_ALIGN(n) (((n) + 7) & ~(size_t)7)

/* 0x00142b84 size 144 */
void *MEM_ReallocDouble(intptr_t nNeed, intptr_t *pnCapacity, void **ppData, intptr_t nElemSize,
                        intptr_t nReserve)
{
    intptr_t nOld = *pnCapacity;
    intptr_t nNew = nOld;
    void *pNew;

    while (nNew - nReserve < nNeed)
        nNew <<= 1;
    if (nNew <= nOld)
        return *ppData;
    pNew = MEM_Malloc((size_t)(nNew * nElemSize));
    if (pNew != NULL) {
        memcpy(pNew, *ppData, (size_t)(nOld * nElemSize));
        MEM_Free(*ppData);
        *ppData = pNew;
        *pnCapacity = nNew;
    }
    return pNew;
}

/* 0x00149840 size 312 */
void MEM_Create(void)
{
    size_t nPool;
    MEMCHAIN *pChain;
    int64_t i;

    CS_knlGetFreeMemory();
    MEM_nChainsCount = MEM_CHAIN_COUNT;
    MEM_nChainsMemID = CS_knlAlloc(MEM_CHAIN_COUNT * sizeof(MEMCHAIN));

    nPool = (size_t)(CS_knlGetFreeMemory() - MEM_POOL_GUARD);
    if (nPool <= MEM_POOL_MIN)
        nPool = MEM_POOL_MIN;
    if (nPool >= MEM_POOL_MAX)
        nPool = MEM_POOL_MAX;
    MEM_nTotalPoolSize = (nPool + 0x3ff) & 0x1fffc00;
    MEM_nPoolMemID = CS_knlAlloc(MEM_nTotalPoolSize);
    CS_knlGetFreeMemory();
    MEM_pCurrentPool = (uint8_t *)CS_GETDPTR(MEM_nPoolMemID);
    MEM_pBasePtr = MEM_pCurrentPool;

    pChain = (MEMCHAIN *)CS_GETDPTR(MEM_nChainsMemID);
    for (i = 0; i < MEM_nChainsCount; i++)
        pChain[i].nNext = (int)(i + 1);
    pChain[MEM_nChainsCount - 1].nNext = -1;
    MEM_nChainEmpty = 0;
}

/* 0x00149978 size 64 */
void MEM_Destroy(void)
{
    CS_knlFree(MEM_nPoolMemID);
    MEM_nPoolMemID = 0;
    CS_knlFree(MEM_nChainsMemID);
    MEM_nChainsMemID = 0;
}

/* 0x001499b8 size 380 */
void *MEM_Malloc(size_t nSize)
{
    uint8_t *pAddress = MEM_pBasePtr;
    MEMCHAIN *pChain;
    MEMCHAIN *pNew;
    MEMCHAIN *pPrev;
    int nIndex;
    int nNext;

    if (nSize == 0)
        return NULL;
    if (MEM_nTotalPoolSize - MEM_nUsedPoolSize < nSize)
        return NULL;
    pChain = (MEMCHAIN *)CS_GETDPTR(MEM_nChainsMemID);
    nIndex = MEM_nChainEmpty;
    if (nIndex == -1)
        return NULL;

    pNew = &pChain[nIndex];
    MEM_nChainEmpty = pNew->nNext;
    pNew->nNext = -1;

    if (MEM_nChainUsed == -1) {
        MEM_nChainUsed = nIndex;
    } else if ((size_t)(pChain[MEM_nChainUsed].pAddress - pAddress) >= nSize) {
        /* fits in front of the first used block */
        pNew->nNext = MEM_nChainUsed;
        MEM_nChainUsed = nIndex;
    } else {
        /* first fit: the gap after each used block, in address order */
        nNext = MEM_nChainUsed;
        do {
            pPrev = &pChain[nNext];
            pAddress = pPrev->pAddress + MEM_ALIGN(pPrev->nSize);
            if ((size_t)(pAddress - MEM_pBasePtr) + nSize > MEM_nTotalPoolSize)
                return NULL; /* the taken chain entry is not given back (original) */
            nNext = pPrev->nNext;
            if (nNext == -1)
                break;
        } while ((size_t)(pChain[nNext].pAddress - pAddress) < nSize);
        pNew->nNext = nNext;
        pPrev->nNext = nIndex;
    }
    pNew->pAddress = pAddress;
    pNew->nSize = nSize;
    MEM_nUsedPoolSize += nSize;
    MEM_nCurChainCnt++;
    return pAddress;
}

/* 0x00149b34 size 264 */
void MEM_Free(void *p)
{
    MEMCHAIN *pChain;
    MEMCHAIN *pEntry;
    int nPrev = 0;
    int nIndex;

    if (MEM_nChainsMemID == 0)
        return;
    pChain = (MEMCHAIN *)CS_GETDPTR(MEM_nChainsMemID);
    if (pChain == NULL || MEM_nChainUsed == -1)
        return;

    nIndex = MEM_nChainUsed;
    pEntry = &pChain[nIndex];
    while (pEntry->pAddress != (uint8_t *)p) {
        nPrev = nIndex;
        nIndex = pEntry->nNext;
        if (nIndex == -1)
            return;
        pEntry = &pChain[nIndex];
    }

    MEM_nUsedPoolSize -= pEntry->nSize;
    MEM_nCurChainCnt--;
    if (nIndex == MEM_nChainUsed)
        MEM_nChainUsed = pEntry->nNext;
    else
        pChain[nPrev].nNext = pEntry->nNext;
    pEntry->pAddress = NULL;
    pEntry->nSize = 0;
    pEntry->nNext = MEM_nChainEmpty;
    MEM_nChainEmpty = nIndex;
}

/* 0x00149c3c size 36 */
size_t MEM_GetFreeMemory(void)
{
    if (MEM_nUsedPoolSize > MEM_nTotalPoolSize)
        return 0;
    return MEM_nTotalPoolSize - MEM_nUsedPoolSize;
}

/* 0x00149c60 size 16 */
size_t MEM_GetTotalPoolSize(void) { return MEM_nTotalPoolSize; }

/* 0x00149c70 size 16 */
size_t MEM_GetUsedPoolSize(void) { return MEM_nUsedPoolSize; }

/* 0x00149c80 size 16 */
int MEM_GetChainCount(void) { return (int)MEM_nChainsCount; }

/* 0x00149c90 size 16 */
int MEM_GetChainEmpty(void) { return MEM_nChainEmpty; }

/* 0x00149ca0 size 16 */
int MEM_GetChainUsed(void) { return MEM_nChainUsed; }

/* 0x00149cb0 size 16 */
int MEM_GetCurChainCnt(void) { return (int)MEM_nCurChainCnt; }

/* The data files are little-endian and so were both original targets
 * (arm64) and the PC ones (x86-64); memcpy keeps unaligned reads defined. */

/* 0x00149cc0 size 8 */
int64_t MEM_ReadInt64(const void *p) { int64_t v; memcpy(&v, p, 8); return v; }
/* 0x00149cc8 size 8 */
int32_t MEM_ReadInt32(const void *p) { int32_t v; memcpy(&v, p, 4); return v; }

/* 0x00149cd0 size 16 */
int32_t MEM_ReadInt24(const void *p)
{
    const uint8_t *b = (const uint8_t *)p;
    return (int32_t)(b[0] | b[1] << 8 | b[2] << 16); /* zero-extended, as in the original */
}

/* 0x00149ce0 size 8 */
int16_t MEM_ReadInt16(const void *p) { int16_t v; memcpy(&v, p, 2); return v; }
/* 0x00149ce8 size 8 */
int8_t MEM_ReadInt8(const void *p) { return *(const int8_t *)p; }
/* 0x00149cf0 size 8 */
uint64_t MEM_ReadUint64(const void *p) { uint64_t v; memcpy(&v, p, 8); return v; }
/* 0x00149cf8 size 8 */
uint32_t MEM_ReadUint32(const void *p) { uint32_t v; memcpy(&v, p, 4); return v; }

/* 0x00149d00 size 16 */
uint32_t MEM_ReadUint24(const void *p)
{
    const uint8_t *b = (const uint8_t *)p;
    return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16;
}

/* 0x00149d10 size 8 */
uint16_t MEM_ReadUint16(const void *p) { uint16_t v; memcpy(&v, p, 2); return v; }
/* 0x00149d18 size 8 */
uint8_t MEM_ReadUint8(const void *p) { return *(const uint8_t *)p; }

/* 0x00149d20 size 20 */
int64_t MEM_ReadInt64_S(const uint8_t **pp) { int64_t v = MEM_ReadInt64(*pp); *pp += 8; return v; }
/* 0x00149d34 size 20 */
int32_t MEM_ReadInt32_S(const uint8_t **pp) { int32_t v = MEM_ReadInt32(*pp); *pp += 4; return v; }
/* 0x00149d48 size 28 */
int32_t MEM_Readint24_S(const uint8_t **pp) { int32_t v = MEM_ReadInt24(*pp); *pp += 3; return v; }
/* 0x00149d64 size 20 */
int16_t MEM_ReadInt16_S(const uint8_t **pp) { int16_t v = MEM_ReadInt16(*pp); *pp += 2; return v; }
/* 0x00149d78 size 20 */
int8_t MEM_ReadInt8_S(const uint8_t **pp) { int8_t v = MEM_ReadInt8(*pp); *pp += 1; return v; }
/* 0x00149d8c size 20 */
uint64_t MEM_ReadUint64_S(const uint8_t **pp) { uint64_t v = MEM_ReadUint64(*pp); *pp += 8; return v; }
/* 0x00149da0 size 20 */
uint32_t MEM_ReadUint32_S(const uint8_t **pp) { uint32_t v = MEM_ReadUint32(*pp); *pp += 4; return v; }
/* 0x00149db4 size 28 */
uint32_t MEM_ReadUint24_S(const uint8_t **pp) { uint32_t v = MEM_ReadUint24(*pp); *pp += 3; return v; }
/* 0x00149dd0 size 20 */
uint16_t MEM_ReadUint16_S(const uint8_t **pp) { uint16_t v = MEM_ReadUint16(*pp); *pp += 2; return v; }
/* 0x00149de4 size 20 */
uint8_t MEM_ReadUint8_S(const uint8_t **pp) { uint8_t v = **pp; *pp += 1; return v; }

/* 0x00149df8 size 56 */
void MEM_Read_S(void *pDst, const uint8_t **pp, int nSize)
{
    memcpy(pDst, *pp, (size_t)nSize);
    *pp += nSize;
}

/* 0x00149e30 size 16 */
void MEM_Skip_S(const uint8_t **pp, int nSize) { *pp += nSize; }

/* 0x00149e40 size 8 */
void MEM_WriteInt64(void *p, int64_t v) { memcpy(p, &v, 8); }
/* 0x00149e48 size 8 */
void MEM_WriteInt32(void *p, int32_t v) { memcpy(p, &v, 4); }
/* 0x00149e50 size 8 */
void MEM_WriteInt16(void *p, int16_t v) { memcpy(p, &v, 2); }
/* 0x00149e58 size 8 */
void MEM_WriteInt8(void *p, int8_t v) { *(int8_t *)p = v; }
/* 0x00149e60 size 8 */
void MEM_WriteUint64(void *p, uint64_t v) { memcpy(p, &v, 8); }
/* 0x00149e68 size 8 */
void MEM_WriteUint32(void *p, uint32_t v) { memcpy(p, &v, 4); }
/* 0x00149e70 size 8 */
void MEM_WriteUint16(void *p, uint16_t v) { memcpy(p, &v, 2); }
/* 0x00149e78 size 8 */
void MEM_WriteUint8(void *p, uint8_t v) { *(uint8_t *)p = v; }

/* 0x00149e80 size 24 */
void MEM_WriteInt64_S(uint8_t **pp, int64_t v)
{
    MEM_WriteInt64(*pp, v);
    *pp += 4; /* QUIRK: the original advances by 4, not 8 (R36, kept) */
}

/* 0x00149e98 size 24 */
void MEM_WriteInt32_S(uint8_t **pp, int32_t v) { MEM_WriteInt32(*pp, v); *pp += 4; }
/* 0x00149eb0 size 24 */
void MEM_WriteInt16_S(uint8_t **pp, int16_t v) { MEM_WriteInt16(*pp, v); *pp += 2; }
/* 0x00149ec8 size 24 */
void MEM_WriteInt8_S(uint8_t **pp, int8_t v) { MEM_WriteInt8(*pp, v); *pp += 1; }
/* 0x00149ee0 size 24 */
void MEM_WriteUint64_S(uint8_t **pp, uint64_t v) { MEM_WriteUint64(*pp, v); *pp += 8; }
/* 0x00149ef8 size 24 */
void MEM_WriteUint32_S(uint8_t **pp, uint32_t v) { MEM_WriteUint32(*pp, v); *pp += 4; }
/* 0x00149f10 size 24 */
void MEM_WriteUint16_S(uint8_t **pp, uint16_t v) { MEM_WriteUint16(*pp, v); *pp += 2; }
/* 0x00149f28 size 24 */
void MEM_WriteUint8_S(uint8_t **pp, uint8_t v) { MEM_WriteUint8(*pp, v); *pp += 1; }

/* 0x00149f40 size 56 */
void MEM_Write_S(uint8_t **pp, const void *pSrc, int nSize)
{
    memcpy(*pp, pSrc, (size_t)nSize);
    *pp += nSize;
}
