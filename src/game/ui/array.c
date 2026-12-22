/* array.c - Array_*, ArrayStack_*, fvector_*, Rect_*, Point_* (container.h). */
#include <stdlib.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/sgl/sgl.h"
#include "game/ui/container.h"

/* 0x0013d258 size 20 */
void Array_Init(ARRAY *pArray)
{
    memset(pArray, 0, sizeof(*pArray));
    pArray->nState = ARRAY_STATE_INIT;
}

/* 0x0013d26c size 20 */
int Array_IsValid(const ARRAY *pArray)
{
    return pArray->nState == ARRAY_STATE_OWNED || pArray->nState == ARRAY_STATE_EXTERNAL;
}

/* 0x0013d280 size 172 */
int Array_Create(ARRAY *pArray, int nElemSize, int nMax, void *pBuffer)
{
    if (Array_IsValid(pArray))
        return 0;
    if (pArray->nState != ARRAY_STATE_INIT)
        Array_Init(pArray);
    if (pBuffer == NULL) {
        pArray->pData = MEM_Malloc((size_t)(nMax * nElemSize));
        if (pArray->pData == NULL)
            return 0;
        pArray->nState = ARRAY_STATE_OWNED;
    } else {
        pArray->pData = pBuffer;
        pArray->nState = ARRAY_STATE_EXTERNAL;
    }
    pArray->nCount = 0;
    pArray->nMax = (uint32_t)nMax;
    pArray->nBytes = (uint32_t)(nMax * nElemSize);
    pArray->nElemSize = (uint32_t)nElemSize;
    return 1;
}

/* 0x0013d32c size 84 */
void Array_Destroy(ARRAY *pArray)
{
    if (pArray->nState == ARRAY_STATE_INIT)
        return;
    if (pArray->nState == ARRAY_STATE_OWNED && pArray->pData != NULL)
        MEM_Free(pArray->pData);
    Array_Init(pArray);
}

/* 0x0013d380 size 240 */
void *Array_Add(ARRAY *pArray, const void *pElem)
{
    uint8_t *pSlot;

    if (!Array_IsValid(pArray))
        return NULL;
    if (pArray->nCount >= pArray->nMax) {
        intptr_t nCapacity;
        void *pData = pArray->pData;

        if (pArray->nState == ARRAY_STATE_EXTERNAL)
            return NULL;
        /* The original leaves this unset; ReallocDouble doubles it. */
        nCapacity = (intptr_t)pArray->nMax;
        if (MEM_ReallocDouble((intptr_t)pArray->nCount, &nCapacity, &pData,
                              (intptr_t)pArray->nElemSize, 1) == NULL)
            return NULL;
        pArray->pData = pData;
        pArray->nMax = (uint32_t)nCapacity;
        pArray->nBytes = pArray->nElemSize * (uint32_t)nCapacity;
    }
    pSlot = pArray->pData + pArray->nCount * pArray->nElemSize;
    if (pElem != NULL)
        memcpy(pSlot, pElem, pArray->nElemSize);
    pArray->nCount++;
    return pSlot;
}

/* 0x0013d470 size 152 */
void *Array_Delete(ARRAY *pArray, unsigned nIndex, int nCount)
{
    uint32_t nDelete;
    uint32_t nTail;

    if (!Array_IsValid(pArray) || nCount == 0 || nIndex >= pArray->nCount)
        return NULL;
    nDelete = pArray->nCount - nIndex;
    if ((uint32_t)nCount + nIndex <= pArray->nCount)
        nDelete = (uint32_t)nCount;
    nTail = pArray->nCount - (nDelete + nIndex);
    if (nTail != 0)
        memmove(pArray->pData + pArray->nElemSize * nIndex,
                pArray->pData + pArray->nElemSize * (nDelete + nIndex),
                pArray->nElemSize * nTail);
    pArray->nCount -= nDelete;
    return pArray->pData;
}

/* 0x0013d508 size 32 */
void *Array_GetData(const ARRAY *pArray)
{
    return Array_IsValid(pArray) ? pArray->pData : NULL;
}

/* 0x0013d528 size 32 */
int Array_GetMaxSize(const ARRAY *pArray)
{
    return Array_IsValid(pArray) ? (int)pArray->nMax : 0;
}

/* 0x0013d548 size 32 */
int Array_GetCount(const ARRAY *pArray)
{
    return Array_IsValid(pArray) ? (int)pArray->nCount : 0;
}

/* 0x0013d568 size 60 */
int Array_ResetData(ARRAY *pArray)
{
    int nCount = (int)pArray->nCount;

    memset(pArray->pData, 0, pArray->nElemSize * pArray->nCount);
    pArray->nCount = 0;
    return nCount;
}

/* 0x001430c4 size 76 */
int ArrayStack_Create(ARRAY *pArray, int nElemSize, int nMax)
{
    Array_Destroy(pArray);
    return Array_Create(pArray, nElemSize, nMax, NULL) != 0;
}

/* 0x00143110 size 4 */
void *ArrayStack_Push(ARRAY *pArray, const void *pElem)
{
    return Array_Add(pArray, pElem);
}

/* 0x00143114 size 100 */
void *ArrayStack_Pop(ARRAY *pArray)
{
    int nCount = Array_GetCount(pArray);

    if (nCount == 0)
        return NULL;
    Array_Delete(pArray, (unsigned)(nCount - 1), 1);
    return pArray->pData + pArray->nElemSize * (uint32_t)(nCount - 1);
}

/* 0x00143178 size 80 */
void *ArrayStack_GetTop(const ARRAY *pArray)
{
    int nCount = Array_GetCount(pArray);

    if (nCount == 0)
        return NULL;
    return pArray->pData + pArray->nElemSize * (uint32_t)(nCount - 1);
}

/* 0x001431c8 size 4 */
void ArrayStack_Destroy(ARRAY *pArray)
{
    Array_Destroy(pArray);
}

/* ---- fvector -------------------------------------------------------------- */

/* 0x0014aa84 size 24 */
void fvector_init_elementaddr(void **ppElem, int nCount)
{
    if (nCount > 0)
        memset(ppElem, 0, (size_t)nCount * sizeof(void *));
}

/* 0x0014ab14 size 120 */
int fvector_createex(FVECTOR *pVector, int nElemSize, int nCapacity, int nGrowBy)
{
    void **ppElem = malloc((size_t)nCapacity * sizeof(void *));

    if (ppElem == NULL)
        return 0;
    fvector_init_elementaddr(ppElem, nCapacity);
    pVector->ppElem = ppElem;
    pVector->nElemSize = nElemSize;
    pVector->nCapacity = nCapacity;
    pVector->nCount = 0;
    pVector->nGrowBy = nGrowBy;
    return 1;
}

/* 0x0014ab8c size 64 */
int fvector_create(FVECTOR *pVector)
{
    return fvector_createex(pVector, 4, 4, 4);
}

/* 0x0014abcc size 240 */
int fvector_grow(FVECTOR *pVector)
{
    int nCapacity = pVector->nCapacity + pVector->nGrowBy;
    void **ppNew = malloc((size_t)nCapacity * sizeof(void *));

    if (ppNew == NULL)
        return 0;
    if (pVector->nCapacity > 0)
        memcpy(ppNew, pVector->ppElem, (size_t)pVector->nCapacity * sizeof(void *));
    fvector_init_elementaddr(ppNew + pVector->nCapacity, pVector->nGrowBy);
    pVector->nCapacity = nCapacity;
    free(pVector->ppElem);
    pVector->ppElem = ppNew;
    return 1;
}

/* 0x0014acbc size 496 */
int fvector_insert(FVECTOR *pVector, int nIndex, const void *pElem)
{
    void *pCopy;
    int i;

    if (nIndex < 0 || pVector->nCount < nIndex)
        return 0;
    while (pVector->nCapacity <= pVector->nCount) {
        if (!fvector_grow(pVector))
            return 0;
    }
    pCopy = malloc((size_t)pVector->nElemSize);
    if (pCopy == NULL)
        return 0;
    for (i = pVector->nCount; i > nIndex; i--)
        pVector->ppElem[i] = pVector->ppElem[i - 1];
    memcpy(pCopy, pElem, (size_t)pVector->nElemSize);
    pVector->nCount++;
    pVector->ppElem[nIndex] = pCopy;
    return 1;
}

/* 0x0014aeac size 16 */
void fvector_push_back(FVECTOR *pVector, const void *pElem)
{
    fvector_insert(pVector, pVector->nCount, pElem);
}

/* 0x0014aebc size 84 */
void fvector_pop_back(FVECTOR *pVector)
{
    if (pVector->nCount <= 0)
        return;
    pVector->nCount--;
    free(pVector->ppElem[pVector->nCount]);
    pVector->ppElem[pVector->nCount] = NULL;
}

/* 0x0014af10 size 116 */
void fvector_clear(FVECTOR *pVector)
{
    int i;

    if (pVector->ppElem == NULL)
        return;
    for (i = 0; i < pVector->nCapacity; i++)
        free(pVector->ppElem[i]);
    free(pVector->ppElem);
    memset(pVector, 0, sizeof(*pVector));
}

/* 0x0014af84 size 12 */
void *fvector_begin(const FVECTOR *pVector)
{
    return pVector->ppElem[0];
}

/* 0x0014af90 size 20 */
void *fvector_end(const FVECTOR *pVector)
{
    return pVector->ppElem[pVector->nCount - 1];
}

/* 0x0014afa4 size 12 */
void *fvector_getelement(const FVECTOR *pVector, int nIndex)
{
    return pVector->ppElem[nIndex];
}

/* 0x0014afb0 size 36 */
void *fvector_at(const FVECTOR *pVector, int nIndex)
{
    if (nIndex < 0 || pVector->nCount <= nIndex)
        return NULL;
    return pVector->ppElem[nIndex];
}

/* 0x0014afd4 size 400 */
void fvector_erase(FVECTOR *pVector, int nIndex, int nCount)
{
    int i;

    if (nCount < 1 || pVector->ppElem == NULL || pVector->nCount < nIndex)
        return;
    if (nIndex < 0)
        nIndex = 0;
    if (nIndex + nCount > pVector->nCount)
        nCount = pVector->nCount - nIndex;
    for (i = nIndex; i < nIndex + nCount; i++) {
        free(pVector->ppElem[i]);
        pVector->ppElem[i] = NULL;
    }
    if (nCount > 0) {
        for (i = nIndex + nCount; i < pVector->nCount; i++) {
            pVector->ppElem[i - nCount] = pVector->ppElem[i];
            pVector->ppElem[i] = NULL;
        }
    }
    pVector->nCount -= nCount;
}

/* ---- Rect ----------------------------------------------------------------- */

/* 0x00142c88 size 132 */
void Rect_MergeRelative(UIRECT *pDst, const UIRECT *pSrc)
{
    int64_t nRight = pDst->nX + pDst->nW;
    int64_t nBottom = pDst->nY + pDst->nH;

    if (pSrc->nX < pDst->nX)
        pDst->nX = pSrc->nX;
    if (pSrc->nY < pDst->nY)
        pDst->nY = pSrc->nY;
    if (pSrc->nX + pSrc->nW > nRight)
        nRight = pSrc->nX + pSrc->nW;
    if (pSrc->nY + pSrc->nH > nBottom)
        nBottom = pSrc->nY + pSrc->nH;
    pDst->nW = nRight - pDst->nX;
    pDst->nH = nBottom - pDst->nY;
}

/* 0x00142d0c size 84 */
void Rect_MergeAbsolute(UIBOX *pDst, const UIBOX *pSrc)
{
    if (pSrc->nX1 < pDst->nX1)
        pDst->nX1 = pSrc->nX1;
    if (pDst->nX2 < pSrc->nX2)
        pDst->nX2 = pSrc->nX2;
    if (pSrc->nY1 < pDst->nY1)
        pDst->nY1 = pSrc->nY1;
    if (pDst->nY2 < pSrc->nY2)
        pDst->nY2 = pSrc->nY2;
}

/* 0x00142d60 size 92 */
int Rect_IsIntersect(const UIBOX *pA, const UIBOX *pB)
{
    return pB->nX2 >= pA->nX1 && pA->nX2 >= pB->nX1 && pB->nY2 >= pA->nY1 && pB->nY1 <= pA->nY2;
}

/* 0x00142dbc size 120 */
int64_t Rect_Distance(const UIBOX *pA, const UIBOX *pB)
{
    int64_t nGapX = 0;
    int64_t nGapY = 0;

    if (pA->nX1 > pB->nX2)
        nGapX = pA->nX1 - pB->nX2;
    else if (pB->nX1 > pA->nX2)
        nGapX = pB->nX1 - pA->nX2;
    if (pA->nY1 > pB->nY2)
        nGapY = pA->nY1 - pB->nY2;
    else if (pB->nY1 > pA->nY2)
        nGapY = pB->nY1 - pA->nY2;
    return nGapX + nGapY;
}

/* 0x00142e34 size 28 */
int Rect_RToA(const UIRECT *pSrc, UIBOX *pDst)
{
    UIRECT r = *pSrc;

    pDst->nX1 = r.nX;
    pDst->nY1 = r.nY;
    pDst->nX2 = r.nX + r.nW;
    pDst->nY2 = r.nY + r.nH;
    return 1;
}

/* 0x00142e50 size 144 */
int64_t Rect_GetIntersectionArea(const UIBOX *pA, const UIBOX *pB)
{
    int64_t nLeft, nTop, nRight, nBottom;

    if (!Rect_IsIntersect(pA, pB))
        return 0;
    nLeft = pA->nX1 > pB->nX1 ? pA->nX1 : pB->nX1;
    nTop = pA->nY1 > pB->nY1 ? pA->nY1 : pB->nY1;
    nRight = pA->nX2 < pB->nX2 ? pA->nX2 : pB->nX2;
    nBottom = pA->nY2 < pB->nY2 ? pA->nY2 : pB->nY2;
    return (nBottom - nTop) * (nRight - nLeft);
}

/* 0x00142ee0 size 72 */
int Rect_IncludePointRelative(const UIRECT *pRect, int64_t nX, int64_t nY)
{
    return nX >= pRect->nX && nX <= pRect->nX + pRect->nW && nY >= pRect->nY &&
           nY <= pRect->nY + pRect->nH;
}

/* 0x00142f28 size 64 */
int Rect_IncludePointAbsolute(const UIBOX *pBox, int64_t nX, int64_t nY)
{
    return nX >= pBox->nX1 && nX <= pBox->nX2 && nY >= pBox->nY1 && nY <= pBox->nY2;
}

/* 0x00142c14 size 60: the two cells share an edge */
int Point_IsAdjacent(int64_t nX1, int64_t nY1, int64_t nX2, int64_t nY2)
{
    if (nX1 == nX2)
        return nY2 + 1 == nY1 || nY2 - 1 == nY1;
    return nY1 == nY2 && (nX2 + 1 == nX1 || nX2 - 1 == nX1);
}

/* 0x00142c50 size 56 */
void Point_ChangeGameBufferPosToUIBufferPos(int *pnX, int *pnY)
{
    *pnX = SGL_WorldToUiPosX(*pnX);
    *pnY = SGL_WorldToUiPosY(*pnY);
}
