/* spool.c - SPOOL_* and SGRP_*. */
#include "game/core/spool.h"

#include <string.h>

#include "game/core/mem.h"

#define SPOOL_IS_USED(pPool, n) ((pPool)->pUsed[(n) >> 3] & (1 << ((n) & 7)))

/* 0x001e212c size 20 */
void *SPOOL_AccessNode(SPOOL *pPool, int nIndex)
{
    return pPool->pNodes + (intptr_t)pPool->nNodeSize * nIndex;
}

/* 0x001e2140 size 20 */
void SPOOL_DestroyNode(SPOOL *pPool, void *pNode)
{
    if (pPool->procDestroy != NULL)
        pPool->procDestroy(pNode);
}

/* 0x001e2154 size 20 */
void SPOOL_InitializeNode(SPOOL *pPool, void *pNode)
{
    if (pPool->procInitialize != NULL)
        pPool->procInitialize(pNode);
}

/* 0x001e2168 size 16 */
void SPOOL_Initialize(SPOOL *pPool)
{
    pPool->procDestroy = NULL;
    pPool->pNodes = NULL;
    pPool->pUsed = NULL;
    pPool->nCount = 0;
    pPool->nNodeSize = 0;
}

/* 0x001e2178 size 208 */
int SPOOL_Create(SPOOL *pPool, int nCount, int nNodeSize)
{
    size_t nUsedSize;
    uint8_t *pNodes;
    uint8_t *pUsed;

    if (nCount < 1)
        return 0;
    nUsedSize = (size_t)(nCount + 7) >> 3;
    pNodes = (uint8_t *)MEM_Malloc((size_t)(nNodeSize * nCount));
    pUsed = (uint8_t *)MEM_Malloc(nUsedSize);
    if (pNodes == NULL || pUsed == NULL) {
        if (pNodes != NULL)
            MEM_Free(pNodes);
        if (pUsed != NULL)
            MEM_Free(pUsed);
        return 0;
    }
    memset(pNodes, 0, (size_t)(nNodeSize * nCount));
    memset(pUsed, 0, nUsedSize);
    pPool->pNodes = pNodes;
    pPool->pUsed = pUsed;
    pPool->nNodeSize = (uint16_t)nNodeSize;
    pPool->nCount = (uint16_t)nCount;
    pPool->nFreeCount = (uint16_t)nCount;
    return 1;
}

/* 0x001e2248 size 220 */
void SPOOL_Destroy(SPOOL *pPool)
{
    if (pPool->pNodes != NULL) {
        SPOOL_FreeAll(pPool);
        MEM_Free(pPool->pNodes);
        pPool->pNodes = NULL;
    }
    if (pPool->pUsed != NULL)
        MEM_Free(pPool->pUsed);
    SPOOL_Initialize(pPool);
}

/* 0x001e2324 size 132 */
void SPOOL_FreeIndex(SPOOL *pPool, int nIndex)
{
    if (!SPOOL_IS_USED(pPool, nIndex))
        return;
    SPOOL_DestroyNode(pPool, SPOOL_AccessNode(pPool, nIndex));
    SPOOL_SetUsedOff(pPool, nIndex);
}

/* 0x001e23a8 size 272 */
int SPOOL_AllocateIndex(SPOOL *pPool)
{
    int nBytes = (pPool->nCount + 7) >> 3;
    int i;
    int nBit;
    int nIndex;

    if (pPool->nFreeCount == 0 || pPool->nCount == 0)
        return SPOOL_INVALID_INDEX;
    for (i = 0; i < nBytes; i++) {
        if (pPool->pUsed[i] == 0xff)
            continue;
        for (nBit = 0; pPool->pUsed[i] & (1 << nBit); nBit++)
            ;
        nIndex = i * 8 + nBit;
        SPOOL_SetUsedOn(pPool, nIndex);
        SPOOL_InitializeNode(pPool, SPOOL_AccessNode(pPool, nIndex));
        return nIndex;
    }
    return SPOOL_INVALID_INDEX;
}

/* 0x001e24b8 size 60 */
void SPOOL_SetUsedOn(SPOOL *pPool, int nIndex)
{
    if (SPOOL_IS_USED(pPool, nIndex))
        return;
    pPool->pUsed[nIndex >> 3] |= (uint8_t)(1 << (nIndex & 7));
    pPool->nFreeCount--;
}

/* 0x001e24f4 size 56 */
void SPOOL_SetUsedOff(SPOOL *pPool, int nIndex)
{
    if (!SPOOL_IS_USED(pPool, nIndex))
        return;
    pPool->pUsed[nIndex >> 3] &= (uint8_t)~(1 << (nIndex & 7));
    pPool->nFreeCount++;
}

/* 0x001e252c size 176 */
void SPOOL_FreeAll(SPOOL *pPool)
{
    int i;

    for (i = 0; i < pPool->nCount; i++)
        SPOOL_FreeIndex(pPool, i);
}

/* 0x001e1ce8 size 36 */
int SGRP_GetPoolIndex(const SGRP *pGroup, int nEntry)
{
    if (nEntry < 0 || nEntry >= pGroup->nCount)
        return -1;
    return pGroup->pIndex[nEntry];
}

/* 0x001e1d0c size 16 */
void SGRP_Initialize(SGRP *pGroup)
{
    if (pGroup != NULL) {
        pGroup->nCount = 0;
        pGroup->pIndex = NULL;
    }
}

/* 0x001e1d1c size 84 */
int SGRP_Create(SGRP *pGroup)
{
    size_t nSize;

    if (pGroup == NULL || pGroup->nCount == 0)
        return 0;
    nSize = (size_t)pGroup->nCount * sizeof(int16_t);
    pGroup->pIndex = (int16_t *)MEM_Malloc(nSize);
    if (pGroup->pIndex == NULL)
        return 0;
    memset(pGroup->pIndex, 0xff, nSize);
    return 1;
}

/* 0x001e1d70 size 48 */
void SGRP_Destroy(SGRP *pGroup)
{
    if (pGroup == NULL)
        return;
    if (pGroup->pIndex != NULL)
        MEM_Free(pGroup->pIndex);
    pGroup->pIndex = NULL;
}

/* 0x001e1da0 size 28 */
void SGRP_SetEmptyAll(SGRP *pGroup)
{
    /* PORT: the original only tests nCount; a group of an absent pack has
     * nCount 0 and pIndex NULL, so the extra test changes nothing there. */
    if (pGroup->nCount == 0 || pGroup->pIndex == NULL)
        return;
    memset(pGroup->pIndex, 0xff, (size_t)pGroup->nCount * sizeof(int16_t));
}

/* 0x001e1dbc size 104 */
int SGRP_SetEmptyByValue(SGRP *pGroup, int nPoolIndex)
{
    int i;

    if (pGroup->pIndex == NULL)
        return 0;
    for (i = 0; i < pGroup->nCount; i++)
        if (pGroup->pIndex[i] == nPoolIndex)
            pGroup->pIndex[i] = -1;
    return 1;
}
