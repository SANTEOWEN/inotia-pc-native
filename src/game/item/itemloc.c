/* itemloc.c - ITEMLOC_*, ITEMLOCSYSTEM_*: items left lying on a map, kept while
 * the player is on another one. */
#include <stddef.h>

#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/item/item.h"

#define MAPID_NONE 0xffff

ITEMLOC *ITEMLOCSYSTEM_pPool;
int16_t  ITEMLOCSYSTEM_nCount;

/* 0x1bfc54 size 24 */
void ITEMLOC_Initialize(ITEMLOC *pLoc)
{
    if (pLoc != NULL) {
        pLoc->nMapID = MAPID_NONE;
        pLoc->pItem = NULL;
        pLoc->nX = 0;
        pLoc->nY = 0;
    }
}

/* 0x1bfc6c size 28 */
void ITEMLOC_Copy(const ITEMLOC *pSrc, ITEMLOC *pDst)
{
    if (pSrc != NULL && pDst != NULL)
        *pDst = *pSrc;
}

/* 0x1bfc88 size 80 */
void ITEMLOCSYSTEM_Initialize(void)
{
    int i;

    for (i = 0; ITEMLOCSYSTEM_pPool != NULL && i < ITEMLOCSYSTEM_POOL_SIZE; i++)
        ITEMLOC_Initialize(&ITEMLOCSYSTEM_pPool[i]);
    ITEMLOCSYSTEM_nCount = 0;
}

/* 0x1bfcd8 size 116 */
void ITEMLOCSYSTEM_Create(void)
{
    ITEMLOCSYSTEM_nCount = 0;
    ITEMLOCSYSTEM_pPool = MEM_Malloc(ITEMLOCSYSTEM_POOL_SIZE * sizeof(ITEMLOC));
    if (ITEMLOCSYSTEM_pPool != NULL)
        ITEMLOCSYSTEM_Initialize();
}

/* 0x1bfd4c size 160 */
void ITEMLOCSYSTEM_Destroy(void)
{
    ITEMLOCSYSTEM_RemoveAll();
    if (ITEMLOCSYSTEM_pPool != NULL) {
        MEM_Free(ITEMLOCSYSTEM_pPool);
        ITEMLOCSYSTEM_pPool = NULL;
    }
}

/* 0x1bfdec size 24 */
int ITEMLOCSYSTEM_AllocateSlot(void)
{
    return ITEMLOCSYSTEM_nCount < ITEMLOCSYSTEM_POOL_SIZE ? ITEMLOCSYSTEM_nCount : -1;
}

/* 0x1bfe04 size 48 */
void ITEMLOCSYSTEM_CopySlot(int nSrc, int nDst)
{
    if (ITEMLOCSYSTEM_pPool != NULL)
        ITEMLOC_Copy(&ITEMLOCSYSTEM_pPool[nSrc], &ITEMLOCSYSTEM_pPool[nDst]);
}

/* 0x1bfe34 size 156 */
int ITEMLOCSYSTEM_RemoveAll(void)
{
    int i;

    if (ITEMLOCSYSTEM_nCount < 1)
        return 0;
    for (i = 0; i < ITEMLOCSYSTEM_nCount; i++) {
        if (ITEMLOCSYSTEM_pPool[i].pItem != NULL)
            ITEMPOOL_Free(ITEMLOCSYSTEM_pPool[i].pItem);
        ITEMLOC_Initialize(&ITEMLOCSYSTEM_pPool[i]);
    }
    ITEMLOCSYSTEM_nCount = 0;
    return 1;
}

/* 0x1bfed0 size 92 */
int ITEMLOCSYSTEM_Find(const MAPITEM *pMapItem)
{
    int i;

    for (i = 0; i < ITEMLOCSYSTEM_nCount; i++) {
        /* PORT: the original does not expect an empty entry */
        if (ITEMLOCSYSTEM_pPool[i].pItem != NULL &&
            ITEMLOCSYSTEM_pPool[i].pItem->nUID == pMapItem->pItem->nUID)
            return i;
    }
    return -1;
}

/* 0x1bff2c size 196 */
int ITEMLOCSYSTEM_Add(const MAPITEM *pMapItem, int nMapID)
{
    int      nSlot = ITEMLOCSYSTEM_Find(pMapItem);
    ITEMLOC *pLoc;

    if (nSlot < 0) {
        nSlot = ITEMLOCSYSTEM_AllocateSlot();
        if (nSlot < 0)
            return 0;
        ITEMLOCSYSTEM_nCount++;
    } else if (ITEMLOCSYSTEM_pPool[nSlot].pItem != NULL) {
        /* PORT: the original loses the earlier copy (300 of them and no item
         * can be made any more) */
        ITEMPOOL_Free(ITEMLOCSYSTEM_pPool[nSlot].pItem);
    }
    pLoc = &ITEMLOCSYSTEM_pPool[nSlot];
    pLoc->nMapID = (uint16_t)nMapID;
    pLoc->nX = pMapItem->nX;
    pLoc->nY = pMapItem->nY;
    pLoc->pItem = ITEMSYSTEM_Copy(pMapItem->pItem);
    return 1;
}

/* 0x1bfff0 size 300 */
void ITEMLOCSYSTEM_Save(void)
{
    int i;

    for (i = 0; i < MAPITEMSYSTEM_nCount; i++)
        ITEMLOCSYSTEM_Add(&MAPITEMSYSTEM_pPool[i], MAP_nID);
}

/* 0x1c011c size 240 */
void ITEMLOCSYSTEM_Load(int nMapID)
{
    int i;

    for (i = 0; i < ITEMLOCSYSTEM_nCount; i++) {
        ITEMLOC *pLoc = &ITEMLOCSYSTEM_pPool[i];

        if (pLoc->nMapID == nMapID) {
            MAPITEMSYSTEM_Add(pLoc->pItem, pLoc->nX, pLoc->nY);
            pLoc->pItem = NULL;
        }
    }
    ITEMLOCSYSTEM_RemoveAll();
}
