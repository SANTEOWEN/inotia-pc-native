/* gobj.c - GOBJ: splashes on water. */
#include "game/draw/gobj.h"

#include <stddef.h>

#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/draw/spr_draw.h"
#include "game/sgl/grp.h"

GOBJ *GOBJPOOL_pPool;
GOBJ *GOBJPOOL_pListPool;
GOBJ *GOBJPOOL_pListUsed;

/* 0x001b3be8 size 12 */
void GOBJ_Initialize(GOBJ *pObj)
{
    pObj->nFrame = 0;
    pObj->pNext = NULL;
}

/* 0x001b3bf4 size 4 */
void GOBJ_Destroy(GOBJ *pObj)
{
    (void)pObj;
}

/* 0x001b3bf8 size 124 */
void GOBJ_Draw(const GOBJ *pObj, int x, int y, int bFront)
{
    int nImage = pObj->nFrame / 4;

    if (pObj->nType != 0 || pObj->nFrame >= GOBJ_FRAMES) {
        return;
    }
    GRP_AddAlpha(75 - nImage * 25);
    SPR_DrawFlip(SNASYS_GetSprite(8, 0xf7 + nImage), x, y, bFront ? 2 : 0);
    GRP_RemoveFilter();
}

/* 0x001b3c74 size 20 */
void GOBJLIST_AddHead(GOBJ **ppList, GOBJ *pObj)
{
    if (pObj != NULL) {
        pObj->pNext = *ppList;
        *ppList = pObj;
    }
}

/* 0x001b3c88 size 28 */
GOBJ *GOBJLIST_PopHead(GOBJ **ppList)
{
    GOBJ *pObj = *ppList;

    if (pObj != NULL) {
        *ppList = pObj->pNext;
        pObj->pNext = NULL;
    }
    return pObj;
}

/* 0x001b3ca4 size 64 */
GOBJ *GOBJLIST_RemoveNode(GOBJ **ppList, GOBJ *pPrev, GOBJ *pObj)
{
    GOBJ *pNext;

    if (pObj == NULL || *ppList == NULL) {
        return NULL;
    }
    pNext = pObj->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    } else {
        *ppList = pNext;
    }
    GOBJPOOL_Free(pObj);
    return pNext;
}

/* 0x001b3ce4 size 28 */
void GOBJPOOL_Free(GOBJ *pObj)
{
    GOBJLIST_AddHead(&GOBJPOOL_pListPool, pObj);
}

/* 0x001b3d00 size 84 */
void GOBJPOOL_Initialize(void)
{
    int i;

    GOBJPOOL_pListUsed = NULL;
    GOBJPOOL_pListPool = NULL;
    for (i = 0; i < GOBJPOOL_COUNT; i++) {
        GOBJ_Initialize(&GOBJPOOL_pPool[i]);
        GOBJPOOL_Free(&GOBJPOOL_pPool[i]);
    }
}

/* 0x001b3d54 size 120 */
void GOBJPOOL_Create(void)
{
    GOBJPOOL_pListPool = NULL;
    GOBJPOOL_pPool = MEM_Malloc(GOBJPOOL_COUNT * sizeof(GOBJ));
    if (GOBJPOOL_pPool != NULL) {
        GOBJPOOL_Initialize();
    }
}

/* 0x001b3dcc size 60 */
void GOBJPOOL_Destroy(void)
{
    GOBJPOOL_pListPool = NULL;
    if (GOBJPOOL_pPool != NULL) {
        MEM_Free(GOBJPOOL_pPool);
        GOBJPOOL_pPool = NULL;
    }
}

/* 0x001b3e08 size 36 */
GOBJ *GOBJPOOL_Allocate(void)
{
    GOBJ *pObj = GOBJLIST_PopHead(&GOBJPOOL_pListPool);

    if (pObj != NULL) {
        GOBJ_Initialize(pObj);
    }
    return pObj;
}

/* 0x001b3e2c size 44 */
void GOBJPOOL_FreeList(GOBJ *pList)
{
    while (pList != NULL) {
        GOBJPOOL_Free(GOBJLIST_PopHead(&pList));
    }
}

/* 0x001b3e58 size 120 */
void GOBJSYSTEM_Create(void)
{
    GOBJPOOL_Create();
}

/* 0x001b3ed0 size 60 */
void GOBJSYSTEM_Destroy(void)
{
    GOBJPOOL_Destroy();
}

/* 0x001b3f0c size 124 */
void GOBJSYSTEM_Process(void)
{
    GOBJ *pPrev = NULL;
    GOBJ *pObj = GOBJPOOL_pListUsed;

    while (pObj != NULL) {
        if (++pObj->nFrame > GOBJ_FRAMES) {
            pObj = GOBJLIST_RemoveNode(&GOBJPOOL_pListUsed, pPrev, pObj);
        } else {
            pPrev = pObj;
            pObj = pObj->pNext;
        }
    }
}

/* 0x001b3f88 size 60 */
void GOBJSYSTEM_RemoveAll(void)
{
    GOBJPOOL_FreeList(GOBJPOOL_pListUsed);
    GOBJPOOL_pListUsed = NULL;
}
