/* effect.c - one effect, one damage digit, one falling item, and the effect
 * pool and lists; see effect.h. */
#include "game/draw/effect.h"

#include <stddef.h>

#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"

EFFECT *EFFECTPOOL_pListPool; /* 0x2eb1b8 */
EFFECT *EFFECTPOOL_pPool;     /* 0x2eb1c0 */

/* 0x001a8d6c size 228 */
void EFFECT_Draw(const EFFECT *pEffect)
{
    int nPalette = -1;

    if (pEffect == NULL)
        return;
    if (pEffect->nEffectID >= 0)
        nPalette = EFFECTINFOBASE_GET(pEffect->nEffectID)->nPalette;
    if (pEffect->nAnimation >= 0)
        SNASYS_DrawAnimationAsPaletteID(pEffect->nPack, pEffect->nAnimation, pEffect->nFrame,
                                        MAP_SCREEN_X(pEffect->nX), MAP_SCREEN_Y(pEffect->nY),
                                        pEffect->nFlags & 1, nPalette);
}

/* 0x001a8e50 size 24 */
void EFFECT_Initialize(EFFECT *pEffect)
{
    if (pEffect != NULL) {
        pEffect->nFlags = 0;
        pEffect->nEffectID = -1;
        pEffect->nFrame = 0;
        pEffect->nFrameCount = 0;
    }
}

/* 0x001a8e68 size 20 */
void EFFECTLIST_AddHead(EFFECT **ppList, EFFECT *pEffect)
{
    if (pEffect != NULL) {
        pEffect->pNext = *ppList;
        *ppList = pEffect;
    }
}

/* 0x001a8e7c size 28 */
EFFECT *EFFECTLIST_PopHead(EFFECT **ppList)
{
    EFFECT *pEffect = *ppList;

    if (pEffect != NULL) {
        *ppList = pEffect->pNext;
        pEffect->pNext = NULL;
    }
    return pEffect;
}

/* 0x001a8e98 size 64
 * Gives pEffect back to the pool; pPrev is the node before it, NULL for the
 * head. Returns the node after it. */
EFFECT *EFFECTLIST_RemoveNode(EFFECT **ppList, EFFECT *pPrev, EFFECT *pEffect)
{
    EFFECT *pNext;

    if (pEffect == NULL || *ppList == NULL)
        return NULL;
    pNext = pEffect->pNext;
    if (pPrev != NULL)
        pPrev->pNext = pNext;
    else
        *ppList = pNext;
    EFFECTPOOL_Free(pEffect);
    return pNext;
}

/* 0x001a8ed8 size 28 */
void EFFECTPOOL_Free(EFFECT *pEffect)
{
    EFFECTLIST_AddHead(&EFFECTPOOL_pListPool, pEffect);
}

/* 0x001a8ef4 size 88 */
void EFFECTPOOL_Initialize(void)
{
    int i;

    EFFECTPOOL_pListPool = NULL;
    if (EFFECTPOOL_pPool == NULL) /* PORT: the original tests every element's address */
        return;
    for (i = 0; i < EFFECTPOOL_SIZE; i++) {
        EFFECT_Initialize(&EFFECTPOOL_pPool[i]);
        EFFECTPOOL_Free(&EFFECTPOOL_pPool[i]);
    }
}

/* 0x001a8f4c size 116 */
void EFFECTPOOL_Create(void)
{
    EFFECTPOOL_pPool = (EFFECT *)MEM_Malloc(EFFECTPOOL_SIZE * sizeof(EFFECT));
    EFFECTPOOL_Initialize();
}

/* 0x001a8fc0 size 60 */
void EFFECTPOOL_Destroy(void)
{
    EFFECTPOOL_pListPool = NULL;
    if (EFFECTPOOL_pPool != NULL) {
        MEM_Free(EFFECTPOOL_pPool);
        EFFECTPOOL_pPool = NULL;
    }
}

/* 0x001a8ffc size 48 */
EFFECT *EFFECTPOOL_Allocate(void)
{
    EFFECT *pEffect = EFFECTLIST_PopHead(&EFFECTPOOL_pListPool);

    EFFECT_Initialize(pEffect);
    return pEffect;
}

/* 0x001a902c size 44 */
void EFFECTPOOL_FreeList(EFFECT *pList)
{
    while (pList != NULL) {
        EFFECT *pNext = pList->pNext;

        EFFECTPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x001a9058 size 12 */
void EFFECTDAMAGE_Initialize(EFFECTDAMAGE *pDamage)
{
    if (pDamage != NULL) {
        pDamage->nType = EFFECTDAMAGE_FREE;
        pDamage->nHold = 0;
        pDamage->nFrame = 0;
        pDamage->nFrameCount = 0;
    }
}

/* 0x001a9064 size 48 */
void EFFECTDAMAGE_Process(EFFECTDAMAGE *pDamage)
{
    if (pDamage == NULL)
        return;
    if (pDamage->nHold > 0 && pDamage->nFrame == 4)
        pDamage->nHold--;
    else
        pDamage->nFrame++;
}

/* 0x001a9094 size 144 */
void EFFECTDAMAGE_Draw(const EFFECTDAMAGE *pDamage)
{
    if (pDamage != NULL && pDamage->nFrame >= 0 && pDamage->nFrame < pDamage->nFrameCount)
        SNASYS_DrawAnimationAsSpriteID(9, pDamage->nAnimation, pDamage->nFrame,
                                       MAP_SCREEN_X(pDamage->nX), MAP_SCREEN_Y(pDamage->nY),
                                       pDamage->nPalette, pDamage->nSprite);
}

/* 0x001aa308 size 32 */
void EFFECTDROPITEM_Initialize(EFFECTDROPITEM *pDrop)
{
    if (pDrop != NULL) {
        pDrop->nType = 0;
        pDrop->nFrame = 0;
        pDrop->nFrameCount = 0;
        pDrop->pItem = NULL;
        pDrop->pCallback = NULL;
        pDrop->nSprite = -1;
    }
}

/* 0x001aa328 size 20 */
void EFFECTDROPITEM_Process(EFFECTDROPITEM *pDrop)
{
    if (pDrop != NULL)
        pDrop->nFrame++;
}

/* 0x001aa33c size 216 */
void EFFECTDROPITEM_Draw(const EFFECTDROPITEM *pDrop)
{
    if (pDrop != NULL && pDrop->nFrame >= 0 && pDrop->nFrame < pDrop->nFrameCount)
        SNASYS_DrawAnimationAsSprite(0, pDrop->nAnimation, pDrop->nFrame,
                                     MAP_SCREEN_X(pDrop->nX), MAP_SCREEN_Y(pDrop->nY), NULL,
                                     SNASYS_GetSprite(1, pDrop->nSprite));
}
