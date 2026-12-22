/* itempool.c - ITEMPOOL_*, ITEMOPTPOOL_*: where items and their options live. */
#include <stddef.h>

#include "game/core/mem.h"
#include "game/item/item.h"

#define ITEMFLAG_USED 1 /* ITEM.nPoolFlags */

ITEMOPT *ITEMOPTPOOL_pListPool; /* 0x2eb938 */
ITEMOPT *ITEMOPTPOOL_pPool;     /* 0x2eb940 */
ITEM    *ITEMPOOL_pPool;

/* 0x1b7738 size 12 */
void ITEMOPT_Initialize(ITEMOPT *pOption)
{
    if (pOption != NULL)
        pOption->pNext = NULL;
}

/* 0x1b7744 size 20 */
void ITEMOPTPOOL_AddHead(ITEMOPT **ppList, ITEMOPT *pOption)
{
    if (pOption != NULL) {
        pOption->pNext = *ppList;
        *ppList = pOption;
    }
}

/* 0x1b7758 size 40 */
void ITEMOPTPOOL_AddTail(ITEMOPT **ppList, ITEMOPT *pOption)
{
    if (pOption == NULL)
        return;
    while (*ppList != NULL)
        ppList = &(*ppList)->pNext;
    *ppList = pOption;
    pOption->pNext = NULL;
}

/* 0x1b7780 size 28 */
ITEMOPT *ITEMOPTPOOL_PopHead(ITEMOPT **ppList)
{
    ITEMOPT *pOption = *ppList;

    if (pOption != NULL) {
        *ppList = pOption->pNext;
        pOption->pNext = NULL;
    }
    return pOption;
}

/* 0x1b779c size 80 */
void ITEMOPTPOOL_Initialize(void)
{
    int i;

    ITEMOPTPOOL_pListPool = NULL;
    for (i = 0; i < ITEMOPTPOOL_SIZE; i++)
        ITEMOPTPOOL_AddHead(&ITEMOPTPOOL_pListPool, &ITEMOPTPOOL_pPool[i]);
}

/* 0x1b77ec size 104 */
void ITEMOPTPOOL_Create(void)
{
    ITEMOPTPOOL_pListPool = NULL;
    ITEMOPTPOOL_pPool = MEM_Malloc(ITEMOPTPOOL_SIZE * sizeof(ITEMOPT));
    if (ITEMOPTPOOL_pPool != NULL)
        ITEMOPTPOOL_Initialize();
}

/* 0x1b7854 size 60 */
void ITEMOPTPOOL_Destroy(void)
{
    ITEMOPTPOOL_pListPool = NULL;
    if (ITEMOPTPOOL_pPool != NULL) {
        MEM_Free(ITEMOPTPOOL_pPool);
        ITEMOPTPOOL_pPool = NULL;
    }
}

/* 0x1b7890 size 32 */
ITEMOPT *ITEMOPTPOOL_Allocate(void)
{
    return ITEMOPTPOOL_PopHead(&ITEMOPTPOOL_pListPool);
}

/* 0x1b78b0 size 28 */
void ITEMOPTPOOL_Free(ITEMOPT *pOption)
{
    ITEMOPTPOOL_AddHead(&ITEMOPTPOOL_pListPool, pOption);
}

/* 0x1b78cc size 44 */
void ITEMOPTPOOL_FreeList(ITEMOPT *pList)
{
    while (pList != NULL) {
        ITEMOPT *pNext = pList->pNext;

        ITEMOPTPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x1b9d10 size 128 */
void ITEMPOOL_Initialize(void)
{
    int i;

    for (i = 0; i < ITEMPOOL_SIZE; i++) {
        ITEM_Initialize(&ITEMPOOL_pPool[i]);
        ITEMPOOL_pPool[i].nPoolFlags &= (uint8_t)~ITEMFLAG_USED;
    }
}

/* 0x1b9d90 size 144 */
void ITEMPOOL_Create(void)
{
    ITEMPOOL_pPool = MEM_Malloc(ITEMPOOL_SIZE * sizeof(ITEM));
    if (ITEMPOOL_pPool != NULL)
        ITEMPOOL_Initialize();
}

/* 0x1b9e20 size 48 */
void ITEMPOOL_Destroy(void)
{
    if (ITEMPOOL_pPool != NULL) {
        MEM_Free(ITEMPOOL_pPool);
        ITEMPOOL_pPool = NULL;
    }
}

/* 0x1b9e50 size 128 */
ITEM *ITEMPOOL_Allocate(void)
{
    int i;

    for (i = 0; i < ITEMPOOL_SIZE; i++) {
        ITEM *pItem = &ITEMPOOL_pPool[i];

        if (!(pItem->nPoolFlags & ITEMFLAG_USED)) {
            pItem->nPoolFlags |= ITEMFLAG_USED;
            ITEM_Initialize(pItem);
            return pItem;
        }
    }
    return NULL;
}

/* 0x1b9ed0 size 64 */
void ITEMPOOL_Free(ITEM *pItem)
{
    ITEMOPTPOOL_FreeList(pItem->pOption);
    pItem->pOption = NULL;
    pItem->nPoolFlags &= (uint8_t)~ITEMFLAG_USED;
}
