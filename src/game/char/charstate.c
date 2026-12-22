/* charstate.c - CHARSTATE (stun, poison, ...): pool and lists. */
#include "game/char/charsystem.h"
#include "game/core/mem.h"

CHARSTATE *CHARSTATEPOOL_pPool;
CHARSTATE *CHARSTATEPOOL_pListPool;

/* 0x001a7ad0 size 16 */
void CHARSTATE_Initialize(CHARSTATE *pState)
{
    pState->pCaster = NULL;
    pState->pNext = NULL;
    pState->nBuffID = -1;
}

/* 0x001a7ae0 size 16 */
void CHARSTATE_Destroy(CHARSTATE *pState)
{
    CHARSTATE_Initialize(pState);
}

/* 0x001a7af0 size 20 */
void CHARSTATELIST_AddHead(CHARSTATE **ppList, CHARSTATE *pState)
{
    if (pState != NULL) {
        pState->pNext = *ppList;
        *ppList = pState;
    }
}

/* 0x001a7b04 size 28 */
CHARSTATE *CHARSTATELIST_PopHead(CHARSTATE **ppList)
{
    CHARSTATE *pState = *ppList;

    if (pState != NULL) {
        *ppList = pState->pNext;
        pState->pNext = NULL;
    }
    return pState;
}

/* 0x001a7b20 size 72 */
CHARSTATE *CHARSTATELIST_RemoveNode(CHARSTATE **ppList, CHARSTATE *pPrev, CHARSTATE *pState)
{
    CHARSTATE *pNext;

    if (pState == NULL || *ppList == NULL) {
        return NULL;
    }
    pNext = pState->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    } else {
        *ppList = pNext;
    }
    CHARSTATEPOOL_Free(pState);
    return pNext;
}

/* 0x001a7b68 size 32 */
void CHARSTATEPOOL_Free(CHARSTATE *pState)
{
    CHARSTATE_Destroy(pState);
    CHARSTATELIST_AddHead(&CHARSTATEPOOL_pListPool, pState);
}

/* 0x001a7b88 size 76 */
void CHARSTATEPOOL_Initialize(void)
{
    CHARSTATEPOOL_pListPool = NULL;
    for (int i = 0; i < CHARSTATEPOOL_COUNT; i++) {
        CHARSTATEPOOL_Free(&CHARSTATEPOOL_pPool[i]);
    }
}

/* 0x001a7bd4 size 112 */
void CHARSTATEPOOL_Create(void)
{
    CHARSTATEPOOL_pListPool = NULL;
    CHARSTATEPOOL_pPool = MEM_Malloc(CHARSTATEPOOL_COUNT * sizeof(CHARSTATE));
    if (CHARSTATEPOOL_pPool != NULL) {
        CHARSTATEPOOL_Initialize();
    }
}

/* 0x001a7c44 size 60 */
void CHARSTATEPOOL_Destroy(void)
{
    CHARSTATEPOOL_pListPool = NULL;
    if (CHARSTATEPOOL_pPool != NULL) {
        MEM_Free(CHARSTATEPOOL_pPool);
        CHARSTATEPOOL_pPool = NULL;
    }
}

/* 0x001a7c80 size 40 */
CHARSTATE *CHARSTATEPOOL_Allocate(void)
{
    CHARSTATE *pState = CHARSTATELIST_PopHead(&CHARSTATEPOOL_pListPool);

    if (pState != NULL) {
        CHARSTATE_Initialize(pState);
    }
    return pState;
}

/* 0x001a7ca8 size 52 */
void CHARSTATEPOOL_FreeList(CHARSTATE *pList)
{
    while (pList != NULL) {
        CHARSTATE *pNext = pList->pNext;

        CHARSTATEPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x001a7cdc size 8 */
int CHARSTATESYSTEM_IsNoActive(int nStateMask)
{
    return nStateMask >> 3 & 1;
}
