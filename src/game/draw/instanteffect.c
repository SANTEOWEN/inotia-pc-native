/* instanteffect.c - see instanteffect.h. */
#include "game/draw/instanteffect.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/item/acttrans.h"

#define POOL_GROW 16

INSTANTEFFECT *g_pInstantEffectPool;
int            g_nInstantEffectPoolSize;
int            g_nInstantEffectPoolMaxSize;
int            g_nInstantEffectPoolIndex;

/* 0x001b4908 size 340. PORT: gives up when there is no memory; the original
 * tries for ever. */
void INSTANTEFFECT_CheckCapacity(int nCount)
{
    while (g_nInstantEffectPoolMaxSize - nCount < g_nInstantEffectPoolSize) {
        const int nMax = g_nInstantEffectPoolMaxSize + POOL_GROW;
        INSTANTEFFECT *pPool = MEM_Malloc((size_t)nMax * sizeof(INSTANTEFFECT));

        if (pPool == NULL) {
            return;
        }
        memset(pPool, 0, (size_t)nMax * sizeof(INSTANTEFFECT));
        if (g_pInstantEffectPool != NULL) {
            memcpy(pPool, g_pInstantEffectPool, (size_t)g_nInstantEffectPoolMaxSize * sizeof(INSTANTEFFECT));
            MEM_Free(g_pInstantEffectPool);
        }
        for (int i = g_nInstantEffectPoolMaxSize; i < nMax; i++) {
            pPool[i].nPack = -1;
            pPool[i].bHidden = 1;
        }
        g_pInstantEffectPool = pPool;
        g_nInstantEffectPoolMaxSize = nMax;
    }
}

/* 0x001b4a5c size 56 */
INSTANTEFFECT *INSTANTEFFECT_GetSlot(int nIndex)
{
    return (int16_t)nIndex >= 0 && (nIndex & 0xffff) < g_nInstantEffectPoolMaxSize
               ? &g_pInstantEffectPool[nIndex & 0xffff] : NULL;
}

static int instanteffect_NextIndex(int nIndex)
{
    return nIndex + 1 < g_nInstantEffectPoolMaxSize ? nIndex + 1 : 0;
}

/* 0x001b4a94 size 196 : looks on from where the last one was found */
INSTANTEFFECT *INSTANTEFFECT_GetNewSlot(void)
{
    INSTANTEFFECT_CheckCapacity(1);
    for (int i = 0; i < g_nInstantEffectPoolMaxSize; i++) {
        INSTANTEFFECT *pEffect = &g_pInstantEffectPool[g_nInstantEffectPoolIndex];

        g_nInstantEffectPoolIndex = instanteffect_NextIndex(g_nInstantEffectPoolIndex);
        if (pEffect->nPack < 0) {
            g_nInstantEffectPoolSize++;
            return pEffect;
        }
    }
    return NULL;
}

/* 0x001b4b58 size 16 */
int INSTANTEFFECT_AddTail(INSTANTEFFECT *pEffect)
{
    if (pEffect != NULL) {
        pEffect->bHidden = 0;
    }
    return pEffect != NULL;
}

/* 0x001b4b68 size 44 */
void INSTANTEFFECT_Remove(INSTANTEFFECT *pEffect)
{
    if (pEffect != NULL) {
        pEffect->nPack = -1;
        pEffect->bHidden = 1;
        g_nInstantEffectPoolSize--;
    }
}

/* 0x001b4b94 size 24 */
int INSTANTEFFECT_IsEmpty(void)
{
    return g_nInstantEffectPoolSize == 0;
}

/* 0x001b4bac size 244 */
int INSTANTEFFECT_ProcessAndDraw(void)
{
    int nCount = 0;

    for (int i = 0; i < g_nInstantEffectPoolMaxSize; i++) {
        INSTANTEFFECT *pEffect = &g_pInstantEffectPool[i];

        if (pEffect->bHidden || pEffect->nPack < 0) {
            continue;
        }
        if (pEffect->nFrame < pEffect->nFrameCount) {
            if (pEffect->pfnDraw != NULL) {
                pEffect->pfnDraw(pEffect);
            }
            pEffect->nFrame++;
        } else {
            INSTANTEFFECT_Remove(pEffect);
        }
        nCount++;
    }
    return nCount;
}

/* 0x001b4ca0 size 228 : a sprite that has shrunk to nothing is over */
void INSTANTEFFECT_DrawSprite(INSTANTEFFECT *pEffect)
{
    const SPR *pSpr = SNASYS_GetSprite(pEffect->nPack, pEffect->nEntry);
    const int nScale = pEffect->nScale + pEffect->nScaleStep * pEffect->nFrame;

    if (pSpr == NULL) {
        return;
    }
    if (nScale < 1) {
        pEffect->nFrame = pEffect->nFrameCount;
        return;
    }
    SPR_DrawEx(pSpr, MAP_SCREEN_X((int)pEffect->nX), MAP_SCREEN_Y((int)pEffect->nY),
               (pEffect->bFlipX ? SPR_FLIP_X : 0) | (pEffect->bFlipY ? SPR_FLIP_Y : 0),
               pEffect->nAngle + pEffect->nAngleStep * pEffect->nFrame, nScale);
}

/* 0x001b4d84 size 224 */
void INSTANTEFFECT_DrawAnimation(INSTANTEFFECT *pEffect)
{
    const int nFrameCount = SNASYS_GetFrameSize(pEffect->nPack, pEffect->nEntry);

    if (nFrameCount == 0) { /* PORT: arm64 divides by 0 without a trap and draws key nFrame */
        return;
    }
    SNASYS_DrawAnimationTransmit(pEffect->nPack, pEffect->nEntry, pEffect->nFrame % nFrameCount,
                                 MAP_SCREEN_X((int)pEffect->nX), MAP_SCREEN_Y((int)pEffect->nY),
                                 pEffect->nAngle + pEffect->nAngleStep * pEffect->nFrame,
                                 SNASYS_GetPalette(pEffect->nPack, pEffect->nPalette));
}

/* 0x001b4e64 size 416 : not shown before INSTANTEFFECT_AddTail. Original bug:
 * nScaleStep is ignored, a sprite grows by nScale each frame. */
INSTANTEFFECT *INSTANTEFFECT_Create(int nKind, int nPack, int nEntry, int nPalette, int nScale,
                                    int nScaleStep, int nAngle, int nAngleStep, int bFlipX, int bFlipY,
                                    int nTime, int x, int y)
{
    static const INSTANTEFFECT_DRAWPROC s_apfnDraw[] = { /* 0x2c1468 */
        INSTANTEFFECT_DrawSprite, INSTANTEFFECT_DrawAnimation
    };
    INSTANTEFFECT *pEffect = INSTANTEFFECT_GetNewSlot();

    (void)nScaleStep;
    if (pEffect == NULL || !pEffect->bHidden) {
        return NULL;
    }
    pEffect->nKind = (uint8_t)nKind;
    pEffect->nPack = (int16_t)nPack;
    pEffect->nEntry = nEntry;
    pEffect->nPalette = (int16_t)nPalette;
    pEffect->nScale = (int16_t)nScale;
    pEffect->nScaleStep = (int16_t)nScale;
    pEffect->nAngle = (int16_t)nAngle;
    pEffect->nAngleStep = (int16_t)nAngleStep;
    pEffect->nFrameCount = (int16_t)((int16_t)nTime * 15 / 10);
    pEffect->nX = x;
    pEffect->nY = y;
    pEffect->bFlipX = (uint8_t)bFlipX;
    pEffect->bFlipY = (uint8_t)bFlipY;
    pEffect->nFrame = 0;
    pEffect->pfnDraw = pEffect->nKind <= INSTANTEFFECT_KIND_ANIMATION ? s_apfnDraw[pEffect->nKind] : NULL;
    return pEffect;
}

/* 0x001b5004 size 492 */
INSTANTEFFECT *INSTANTEFFECT_AddTransmit(const ACTTRANS *pTrans, int x, int y, int nAngle, int nAngleStep,
                                         int nTime)
{
    const EFFECTINFOBASE_Record *pInfo = EFFECTINFOBASE_GET(pTrans->nEffectID);
    INSTANTEFFECT *pEffect =
        INSTANTEFFECT_Create(INSTANTEFFECT_KIND_ANIMATION, pInfo->nSprite, pInfo->nAnimation, pInfo->nPalette,
                             100, 100, nAngle, nAngleStep, 0, 0, nTime, x, y); /* inlined in the original */

    INSTANTEFFECT_AddTail(pEffect);
    return pEffect;
}

/* 0x001b51f0 size 388 */
INSTANTEFFECT *INSTANTEFFECT_AddSprite(int nPack, int nEntry, int nPalette, int x, int y, int nScale,
                                       int nScaleStep, int nAngle, int nAngleStep, int bFlipX, int bFlipY,
                                       int nTime)
{
    INSTANTEFFECT *pEffect =
        INSTANTEFFECT_Create(INSTANTEFFECT_KIND_SPRITE, nPack, nEntry, nPalette, nScale, nScaleStep, nAngle,
                             nAngleStep, bFlipX, bFlipY, nTime, x, y); /* inlined in the original */

    INSTANTEFFECT_AddTail(pEffect);
    return pEffect;
}

/* 0x001b5374 size 12 */
void INSTANTEFFECT_SetFunc(INSTANTEFFECT *pEffect, INSTANTEFFECT_DRAWPROC pfnDraw)
{
    if (pEffect != NULL) {
        pEffect->pfnDraw = pfnDraw;
    }
}

/* 0x001b5380 size 100. PORT: the original takes 1 from the count for every
 * slot, used or not, and so leaves it negative. */
void INSTANTEFFECT_RemoveAll(void)
{
    for (int i = 0; i < g_nInstantEffectPoolMaxSize; i++) {
        g_pInstantEffectPool[i].nPack = -1;
        g_pInstantEffectPool[i].bHidden = 1;
    }
    g_nInstantEffectPoolSize = 0;
}

/* 0x001b53e4 size 84 */
void INSTANTEFFECT_Destroy(void)
{
    if (g_pInstantEffectPool != NULL) {
        MEM_Free(g_pInstantEffectPool);
        g_pInstantEffectPool = NULL;
    }
    g_nInstantEffectPoolSize = 0;
    g_nInstantEffectPoolMaxSize = 0;
    g_nInstantEffectPoolIndex = 0;
}
