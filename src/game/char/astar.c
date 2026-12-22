/* astar.c - the A* search of the characters (see astar.h). */
#include "game/char/astar.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/sys/math.h"

ASNODE  *ASPOOL_pPool;
ASNODE  *ASPOOL_pListPool;
ASSTACK *ASSTACKPOOL_pPool;
ASSTACK *ASSTACKPOOL_pListPool;

/* 0x00183d90 size 28 */
void ASNODE_Initialize(ASNODE *pNode)
{
    pNode->nChildCount = 0;
    pNode->nID = 0;
    pNode->pParent = NULL;
    pNode->pNext = NULL;
    memset(pNode->apChild, 0, sizeof pNode->apChild);
}

/* 0x00183dac size 4 */
void ASNODE_Destroy(ASNODE *pNode)
{
    (void)pNode;
}

/* 0x00183db0 size 20 */
void ASLIST_AddHead(ASNODE **ppList, ASNODE *pNode)
{
    if (pNode != NULL) {
        pNode->pNext = *ppList;
        *ppList = pNode;
    }
}

/* 0x00183dc4 size 92 */
void ASLIST_AddOrder(ASNODE **ppList, ASNODE *pNode)
{
    if (pNode == NULL) {
        return;
    }
    while (*ppList != NULL && (*ppList)->nF < (uint16_t)pNode->nF) {
        ppList = &(*ppList)->pNext;
    }
    pNode->pNext = *ppList;
    *ppList = pNode;
}

/* 0x00183e20 size 28 */
ASNODE *ASLIST_PopHead(ASNODE **ppList)
{
    ASNODE *pNode = *ppList;

    if (pNode != NULL) {
        *ppList = pNode->pNext;
        pNode->pNext = NULL;
    }
    return pNode;
}

/* 0x00183e3c size 64 */
ASNODE *ASLIST_RemoveNode(ASNODE **ppList, ASNODE *pPrev, ASNODE *pNode)
{
    ASNODE *pNext;

    if (pNode == NULL || *ppList == NULL) {
        return NULL;
    }
    pNext = pNode->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    } else {
        *ppList = pNext;
    }
    ASPOOL_Free(pNode);
    return pNext;
}

/* 0x00183e7c size 28 */
void ASPOOL_Free(ASNODE *pNode)
{
    ASLIST_AddHead(&ASPOOL_pListPool, pNode);
}

/* 0x00183e98 size 80 */
void ASPOOL_Initialize(void)
{
    ASPOOL_pListPool = NULL;
    for (int i = 0; i < ASPOOL_COUNT; i++) {
        ASNODE_Initialize(&ASPOOL_pPool[i]);
        ASPOOL_Free(&ASPOOL_pPool[i]);
    }
}

/* 0x00183ee8 size 116 */
void ASPOOL_Create(void)
{
    ASPOOL_pListPool = NULL;
    ASPOOL_pPool = MEM_Malloc(ASPOOL_COUNT * sizeof(ASNODE));
    if (ASPOOL_pPool != NULL) {
        ASPOOL_Initialize();
    }
}

/* 0x00183f5c size 60 */
void ASPOOL_Destroy(void)
{
    ASPOOL_pListPool = NULL;
    if (ASPOOL_pPool != NULL) {
        MEM_Free(ASPOOL_pPool);
        ASPOOL_pPool = NULL;
    }
}

/* 0x00183f98 size 52 */
ASNODE *ASPOOL_Allocate(void)
{
    ASNODE *pNode = ASLIST_PopHead(&ASPOOL_pListPool);

    if (pNode != NULL) {
        ASNODE_Initialize(pNode);
    }
    return pNode;
}

/* 0x00183fcc size 44 */
void ASPOOL_FreeList(ASNODE *pList)
{
    while (pList != NULL) {
        ASNODE *pNext = pList->pNext;

        ASPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x00184028 size 8 */
void ASSTACK_Initialize(ASSTACK *pStack)
{
    pStack->pNode = NULL;
    pStack->pNext = NULL;
}

/* 0x00184030 size 4 */
void ASSTACK_Destroy(ASSTACK *pStack)
{
    (void)pStack;
}

/* 0x00183ff8 size 20 */
void ASSTACKLIST_AddHead(ASSTACK **ppList, ASSTACK *pStack)
{
    if (pStack != NULL) {
        pStack->pNext = *ppList;
        *ppList = pStack;
    }
}

/* 0x0018400c size 28 */
ASSTACK *ASSTACKLIST_PopHead(ASSTACK **ppList)
{
    ASSTACK *pStack = *ppList;

    if (pStack != NULL) {
        *ppList = pStack->pNext;
        pStack->pNext = NULL;
    }
    return pStack;
}

/* 0x00184034 size 68 */
void ASSTACKPOOL_Initialize(void)
{
    ASSTACKPOOL_pListPool = NULL;
    for (int i = 0; i < ASSTACKPOOL_COUNT; i++) {
        ASSTACK_Initialize(&ASSTACKPOOL_pPool[i]);
        ASSTACKPOOL_Free(&ASSTACKPOOL_pPool[i]);
    }
}

/* 0x00184078 size 104 */
void ASSTACKPOOL_Create(void)
{
    ASSTACKPOOL_pListPool = NULL;
    ASSTACKPOOL_pPool = MEM_Malloc(ASSTACKPOOL_COUNT * sizeof(ASSTACK));
    if (ASSTACKPOOL_pPool != NULL) {
        ASSTACKPOOL_Initialize();
    }
}

/* 0x001840e0 size 60 */
void ASSTACKPOOL_Destroy(void)
{
    ASSTACKPOOL_pListPool = NULL;
    if (ASSTACKPOOL_pPool != NULL) {
        MEM_Free(ASSTACKPOOL_pPool);
        ASSTACKPOOL_pPool = NULL;
    }
}

/* 0x0018411c size 32 */
ASSTACK *ASSTACKPOOL_Allocate(void)
{
    ASSTACK *pStack = ASSTACKLIST_PopHead(&ASSTACKPOOL_pListPool);

    if (pStack != NULL) {
        ASSTACK_Initialize(pStack);
    }
    return pStack;
}

/* 0x0018413c size 28 */
void ASSTACKPOOL_Free(ASSTACK *pStack)
{
    ASSTACKLIST_AddHead(&ASSTACKPOOL_pListPool, pStack);
}

/* 0x00184158 size 44 */
void ASSTACKPOOL_FreeList(ASSTACK *pList)
{
    while (pList != NULL) {
        ASSTACK *pNext = pList->pNext;

        ASSTACKPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x00184b38 size 144 */
void ASSYSTEM_Initialize(void)
{
    ASPOOL_Initialize();
    ASSTACKPOOL_Initialize();
}

/* 0x00184bc8 size 196 */
void ASSYSTEM_Create(void)
{
    ASPOOL_Create();
    ASSTACKPOOL_Create();
}

/* 0x00184c8c size 96 */
void ASSYSTEM_Destroy(void)
{
    ASPOOL_Destroy();
    ASSTACKPOOL_Destroy();
}

/* 0x00184184 size 20 */
void ASTAR_ASTAR(ASTAR *pStar)
{
    pStar->pOpen = NULL;
    pStar->pClosed = NULL;
    pStar->pBest = NULL;
    pStar->pStack = NULL;
    pStar->pfnValid = NULL;
}

/* 0x00184198 size 140 */
void ASTAR__ASTAR(ASTAR *pStar)
{
    ASTAR_ClearNodes(pStar);
}

/* 0x00184224 size 140 */
void ASTAR_ClearNodes(ASTAR *pStar)
{
    ASPOOL_FreeList(pStar->pOpen);
    pStar->pOpen = NULL;
    ASPOOL_FreeList(pStar->pClosed);
    pStar->pClosed = NULL;
    ASSTACKPOOL_FreeList(pStar->pStack);
    pStar->pStack = NULL;
}

/* 0x001842b0 size 396 : gives up after 101 steps */
int ASTAR_GeneratePath(ASTAR *pStar, int nX, int nY, int nTX, int nTY, int nRange, int nParam)
{
    ASNODE *pNode;
    int nResult = 0;

    ASTAR_ClearNodes(pStar);
    pStar->nX = (uint8_t)nX;
    pStar->nY = (uint8_t)nY;
    pStar->nTX = (uint8_t)nTX;
    pStar->nTY = (uint8_t)nTY;
    pStar->nRange = nRange;
    pStar->unk_40 = nParam;
    pStar->nTID = (uint16_t)(nTY + pStar->nRows * nTX);

    pNode = ASPOOL_Allocate();
    if (pNode == NULL) {
        return 0;
    }
    pNode->nX = (uint8_t)nX;
    pNode->nY = (uint8_t)nY;
    pNode->nG = 0;
    pNode->nH = MATH_Abs(nTX - nX) + MATH_Abs(nTY - nY);
    pNode->nF = pNode->nG + pNode->nH;
    pNode->nID = (int16_t)(nY + pStar->nRows * nX);
    pStar->pOpen = pNode;

    for (int i = 0; i < 101 && nResult == 0; i++) {
        nResult = ASTAR_Step(pStar);
    }
    if (nResult == 0) {
        return 0;
    }
    if (nResult == -1 || pStar->pBest == NULL) {
        pStar->pBest = NULL;
        return 0;
    }
    return 1;
}

/* 0x0018443c size 192 */
int ASTAR_Step(ASTAR *pStar)
{
    pStar->pBest = ASTAR_GetBest(pStar);
    if (pStar->pBest == NULL) {
        return -1;
    }
    if (pStar->nRange == 0) {
        if (pStar->pBest->nID == pStar->nTID) {
            return 1;
        }
    } else if (MATH_Abs(pStar->pBest->nX - pStar->nTX) + MATH_Abs(pStar->pBest->nY - pStar->nTY) <=
               pStar->nRange) {
        return 1;
    }
    return ASTAR_CreateChildren(pStar, pStar->pBest) ? 0 : -1;
}

/* 0x001844fc size 40 */
ASNODE *ASTAR_GetBest(ASTAR *pStar)
{
    ASNODE *pNode = ASLIST_PopHead(&pStar->pOpen);

    ASLIST_AddHead(&pStar->pClosed, pNode);
    return pNode;
}

/* 0x00184524 size 380 */
int ASTAR_CreateChildren(ASTAR *pStar, ASNODE *pNode)
{
    static const int8_t anStep[4][2] = { { -1, 0 }, { 0, -1 }, { 0, 1 }, { 1, 0 } };

    for (int i = 0; i < 4; i++) {
        int nX = pNode->nX + anStep[i][0];
        int nY = pNode->nY + anStep[i][1];

        if (pStar->pfnValid(pNode->nX, pNode->nY, nX, nY)) {
            ASNODE sChild;

            ASNODE_Initialize(&sChild);
            sChild.nX = (uint8_t)nX;
            sChild.nY = (uint8_t)nY;
            if (!ASTAR_LinkChild(pStar, pNode, &sChild)) {
                return 0;
            }
        }
    }
    return 1;
}

/* 0x001846a0 size 512 : 0 = out of nodes */
int ASTAR_LinkChild(ASTAR *pStar, ASNODE *pNode, const ASNODE *pChild)
{
    int nG = pNode->nG + pStar->pfnCost(pNode, pChild);
    int nID = pChild->nY + pStar->nRows * pChild->nX;
    ASNODE *pFound = ASTAR_CheckList(pStar, pStar->pOpen, nID);

    if (pFound != NULL) {
        pNode->apChild[pNode->nChildCount++] = pFound;
        if (nG < pFound->nG) {
            pFound->pParent = pNode;
            pFound->nG = nG;
            pFound->nF = pFound->nH + nG;
        }
        return 1;
    }
    pFound = ASTAR_CheckList(pStar, pStar->pClosed, nID);
    if (pFound != NULL) {
        pNode->apChild[pNode->nChildCount++] = pFound;
        if (nG < pFound->nG) {
            pFound->pParent = pNode;
            pFound->nG = nG;
            pFound->nF = pFound->nH + nG;
            return ASTAR_UpdateParents(pStar, pFound);
        }
        return 1;
    }
    pFound = ASPOOL_Allocate();
    if (pFound == NULL) {
        return 0;
    }
    pFound->nX = pChild->nX;
    pFound->nY = pChild->nY;
    pFound->pParent = pNode;
    pFound->nG = nG;
    pFound->nH = MATH_Abs(pFound->nX - pStar->nTX) + MATH_Abs(pFound->nY - pStar->nTY);
    pFound->nF = pFound->nG + pFound->nH;
    pFound->nID = (int16_t)nID;
    ASTAR_AddToOpen(pStar, pFound);
    pNode->apChild[pNode->nChildCount++] = pFound;
    return 1;
}

/* 0x001848a0 size 32 */
ASNODE *ASTAR_CheckList(ASTAR *pStar, ASNODE *pList, int nID)
{
    (void)pStar;
    while (pList != NULL && pList->nID != nID) {
        pList = pList->pNext;
    }
    return pList;
}

/* 0x001848c0 size 412 : hands a better way to pNode on to its children */
int ASTAR_UpdateParents(ASTAR *pStar, ASNODE *pNode)
{
    for (int i = 0; i < pNode->nChildCount; i++) {
        ASNODE *pChild = pNode->apChild[i];

        if (pNode->nG + 1 < pChild->nG) {
            pChild->nG = pNode->nG + 1;
            pChild->pParent = pNode;
            pChild->nF = pChild->nH + pChild->nG;
            if (!ASTAR_Push(pStar, pChild)) {
                return 0;
            }
        }
    }
    while (pStar->pStack != NULL) {
        ASNODE *pParent = ASTAR_Pop(pStar);

        for (int i = 0; i < pParent->nChildCount; i++) {
            ASNODE *pChild = pParent->apChild[i];

            if (pParent->nG + 1 < pChild->nG) {
                pChild->nG = pParent->nG + pStar->pfnCost(pParent, pChild);
                pChild->pParent = pParent;
                pChild->nF = pChild->nH + pChild->nG;
                if (!ASTAR_Push(pStar, pChild)) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* 0x00184a5c size 96 */
void ASTAR_AddToOpen(ASTAR *pStar, ASNODE *pNode)
{
    ASLIST_AddOrder(&pStar->pOpen, pNode);
}

/* 0x00184abc size 84 : the original leaves pStack NULL after the first push,
 * so the node was lost and its entry never came back to the pool; that is an
 * oversight and not repeated here. */
int ASTAR_Push(ASTAR *pStar, ASNODE *pNode)
{
    ASSTACK *pStack = ASSTACKPOOL_Allocate();

    if (pStack == NULL) {
        return 0;
    }
    pStack->pNode = pNode;
    ASSTACKLIST_AddHead(&pStar->pStack, pStack);
    return 1;
}

/* 0x00184b10 size 40 */
ASNODE *ASTAR_Pop(ASTAR *pStar)
{
    ASSTACK *pStack = ASSTACKLIST_PopHead(&pStar->pStack);
    ASNODE *pNode = pStack->pNode;

    ASSTACKPOOL_Free(pStack);
    return pNode;
}
