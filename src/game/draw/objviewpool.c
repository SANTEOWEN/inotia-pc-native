/* objviewpool.c - back-to-front list for MAP_DrawLayer, see objviewpool.h. */
#include "game/draw/objviewpool.h"

#include <stddef.h>

#include "game/core/mem.h"

OBJVIEW *OBJVIEWPOOL_pPool;        /* 0x301650 */
OBJVIEW *OBJVIEWPOOL_pListUsed[2]; /* 0x301658 */
OBJVIEW *OBJVIEWPOOL_pListPool;    /* 0x301668 */

/* 0x001d389c size 20 */
void OBJVIEWPOOL_AddHead(OBJVIEW **ppList, OBJVIEW *pView)
{
    if (pView != NULL) {
        pView->pNext = *ppList;
        *ppList = pView;
    }
}

/* 0x001d38b0 size 92
 * Ascending nOrder; a new node goes before those of the same order. */
void OBJVIEWPOOL_AddOrder(OBJVIEW **ppList, OBJVIEW *pView)
{
    if (pView == NULL)
        return;
    while (*ppList != NULL && (*ppList)->nOrder < pView->nOrder)
        ppList = &(*ppList)->pNext;
    pView->pNext = *ppList;
    *ppList = pView;
}

/* 0x001d390c size 28 */
OBJVIEW *OBJVIEWPOOL_PopHead(OBJVIEW **ppList)
{
    OBJVIEW *pView = *ppList;

    if (pView != NULL) {
        *ppList = pView->pNext;
        pView->pNext = NULL;
    }
    return pView;
}

/* 0x001d3928 size 104 */
void OBJVIEWPOOL_Create(void)
{
    int i;

    OBJVIEWPOOL_pPool = (OBJVIEW *)MEM_Malloc(OBJVIEWPOOL_SIZE * sizeof(OBJVIEW));
    if (OBJVIEWPOOL_pPool == NULL)
        return;
    OBJVIEWPOOL_pListUsed[0] = NULL;
    OBJVIEWPOOL_pListUsed[1] = NULL;
    OBJVIEWPOOL_pListPool = NULL;
    for (i = 0; i < OBJVIEWPOOL_SIZE; i++)
        OBJVIEWPOOL_AddHead(&OBJVIEWPOOL_pListPool, &OBJVIEWPOOL_pPool[i]);
}

/* 0x001d3990 size 68 */
void OBJVIEWPOOL_Destroy(void)
{
    MEM_Free(OBJVIEWPOOL_pPool);
    OBJVIEWPOOL_pPool = NULL;
    OBJVIEWPOOL_pListUsed[0] = NULL;
    OBJVIEWPOOL_pListUsed[1] = NULL;
    OBJVIEWPOOL_pListPool = NULL;
}

/* 0x001d39d4 size 32 */
OBJVIEW *OBJVIEWPOOL_Allocate(void)
{
    return OBJVIEWPOOL_PopHead(&OBJVIEWPOOL_pListPool);
}

/* 0x001d39f4 size 96 */
void OBJVIEWPOOL_FreeAll(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        while (OBJVIEWPOOL_pListUsed[i] != NULL)
            OBJVIEWPOOL_AddHead(&OBJVIEWPOOL_pListPool,
                                OBJVIEWPOOL_PopHead(&OBJVIEWPOOL_pListUsed[i]));
    }
}
