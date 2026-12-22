/* snasys_draw.c - SNASYS_Draw*: see snasys_draw.h. The original inlines
 * SNASYS_GetFrame/GetSprite/GetAnimation/GetPalette/GetMani everywhere. */
#include "game/draw/snasys_draw.h"

#include <stddef.h>

#include "game/draw/spr_draw.h"
#include "game/sgl/grp.h"

/* 0x001eb51c size 156
 * Adds the GRP filters a layer asks for; returns nFilters plus their number,
 * for GRP_RemoveFilterEx. */
int SNASYS_ApplyFrameFilter(const SNAFRAMELAYER *pLayer, int nFilters)
{
    static const struct {
        uint8_t nBit;
        uint8_t nType;
    } aFilter[] = {
        { SNAFRAMELAYER_FILTER_MULTIPLY,   GRP_FILTER_MULTIPLY },
        { SNAFRAMELAYER_FILTER_ADD,        GRP_FILTER_ADD },
        { SNAFRAMELAYER_FILTER_SCREEN,     GRP_FILTER_SCREEN },
        { SNAFRAMELAYER_FILTER_HARDLIGHT,  GRP_FILTER_HARDLIGHT },
        { SNAFRAMELAYER_FILTER_COLORDODGE, GRP_FILTER_COLORDODGE },
        { SNAFRAMELAYER_FILTER_OVERLAY,    GRP_FILTER_OVERLAY }
    };
    unsigned i;

    for (i = 0; i < sizeof(aFilter) / sizeof(aFilter[0]); i++) {
        if (pLayer->nFilter & aFilter[i].nBit) {
            GRP_AddFilter(aFilter[i].nType);
            nFilters++;
        }
    }
    return nFilters;
}

/* All filters for one layer drawn at nAlpha percent. */
static int SNASYS_AddLayerFilters(const SNAFRAMELAYER *pLayer, int nAlpha)
{
    int nFilters = SNASYS_ApplyFrameFilter(pLayer, 0);

    if (pLayer->nAlpha < 100) {
        GRP_AddAlpha(pLayer->nAlpha);
        nFilters++;
    }
    if (nAlpha < 100) {
        GRP_AddAlpha(nAlpha);
        nFilters++;
    }
    return nFilters;
}

/* 0x001eb5b8 size 544
 * pPal replaces the palette of the sprites that have as many colours. */
void SNASYS_DrawFrameAsPalette(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha,
                               const SNAPAL *pPal)
{
    const SNAFRAME *pFrame = SNASYS_GetFrame(nPack, nFrame);
    int i;

    if (pFrame == NULL)
        return;
    for (i = 0; i < pFrame->nLayers; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SPR *pSpr;
        int bPalette;
        int nFilters;

        if (pLayer->nFlags & SNAFRAMELAYER_COSTUME)
            continue;
        pSpr = SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        if (pSpr == NULL)
            continue;
        nFilters = SNASYS_AddLayerFilters(pLayer, nAlpha);
        bPalette = pPal != NULL && pPal->nColors == SPR_COLOR_COUNT(pSpr);
        if (bPalette)
            SPR_SetPalette(pSpr, pPal->pColors);
        FRAMELAYER_DrawEx(pLayer, pSpr, x, y, bMirror);
        if (bPalette)
            SPR_ResetPalette(pSpr);
        GRP_RemoveFilterEx(nFilters);
    }
}

/* 0x001eb7d8 size 496 */
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha)
{
    const SNAFRAME *pFrame = SNASYS_GetFrame(nPack, nFrame);
    int i;

    if (pFrame == NULL)
        return;
    for (i = 0; i < pFrame->nLayers; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        int nFilters = SNASYS_AddLayerFilters(pLayer, nAlpha);

        if (!(pLayer->nFlags & SNAFRAMELAYER_COSTUME))
            FRAMELAYER_DrawEx(pLayer, SNASYS_GetSprite(nPack, pLayer->nSpriteID), x, y, bMirror);
        GRP_RemoveFilterEx(nFilters);
    }
}

/* 0x001eb9c8 size 544
 * Turns every layer by a further nRotate degrees (about its own origin).
 * pPal, when given, replaces the palette of all sprites.
 * QUIRK: the angle is added to the cached frame and is not taken back when
 * the layer is not drawn (a costume layer or a sprite that fails to load). */
void SNASYS_DrawFrameTransmit(int nPack, int nFrame, int x, int y, int16_t nRotate, int nAlpha,
                              const SNAPAL *pPal)
{
    const SNAFRAME *pFrame = SNASYS_GetFrame(nPack, nFrame);
    int i;

    if (pFrame == NULL)
        return;
    for (i = 0; i < pFrame->nLayers; i++) {
        SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SPR *pSpr;
        int nFilters;

        pLayer->nRotate = (uint16_t)(pLayer->nRotate + nRotate);
        if (pLayer->nFlags & SNAFRAMELAYER_COSTUME)
            continue;
        pSpr = SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        if (pSpr == NULL)
            continue;
        nFilters = SNASYS_AddLayerFilters(pLayer, nAlpha);
        if (pPal != NULL && pPal->pColors != NULL) {
            SPR_SetPalette(pSpr, pPal->pColors);
            FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 0);
            SPR_ResetPalette(pSpr);
        } else {
            FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 0);
        }
        GRP_RemoveFilterEx(nFilters);
        pLayer->nRotate = (uint16_t)(pLayer->nRotate - nRotate);
    }
}

/* 0x001ebbe8 size 244 */
void SNASYS_DrawAnimationTransmit(int nPack, int nAnimation, int nKey, int x, int y, int nRotate,
                                  const SNAPAL *pPal)
{
    const SNAANIFRAME *pKey = SNAANI_GetAniFrame(SNASYS_GetAnimation(nPack, nAnimation), nKey);

    if (pKey != NULL)
        SNASYS_DrawFrameTransmit(nPack, pKey->nFrameID, x + pKey->nX, y + pKey->nY,
                                 (int16_t)nRotate, pKey->nAlpha, pPal);
}

/* 0x001ebcdc size 352 */
void SNASYS_DrawAnimationAsPaletteID(int nPack, int nAnimation, int nKey, int x, int y,
                                     int bMirror, int nPalette)
{
    const SNAANIFRAME *pKey = SNAANI_GetAniFrame(SNASYS_GetAnimation(nPack, nAnimation), nKey);
    const SNAPAL *pPal;

    if (pKey == NULL)
        return;
    pPal = nPalette < 0 ? NULL : SNASYS_GetPalette(nPack, nPalette);
    x += (uint8_t)bMirror ? -pKey->nX : pKey->nX;
    SNASYS_DrawFrameAsPalette(nPack, pKey->nFrameID, x, y + pKey->nY, bMirror, pKey->nAlpha, pPal);
}

/* 0x001ebec4 size 300 */
void SNASYS_DrawAnimationAsSpriteID(int nPack, int nAnimation, int nKey, int x, int y,
                                    int nPalette, int nSprite)
{
    const SNAPAL *pPal = nPalette < 0 ? NULL : SNASYS_GetPalette(nPack, nPalette);

    SNASYS_DrawAnimationAsSprite(nPack, nAnimation, nKey, x, y, pPal,
                                 SNASYS_GetSprite(nPack, nSprite));
}

/* 0x001ebff0 size 244 */
void SNASYS_DrawAnimationAsSprite(int nPack, int nAnimation, int nKey, int x, int y,
                                  const SNAPAL *pPal, SPR *pSprite)
{
    const SNAANIFRAME *pKey = SNAANI_GetAniFrame(SNASYS_GetAnimation(nPack, nAnimation), nKey);

    if (pKey != NULL)
        SNASYS_DrawFrameAsSprite(nPack, pKey->nFrameID, x + pKey->nX, y + pKey->nY, pKey->nAlpha,
                                 pPal, pSprite);
}

/* 0x001ec0e4 size 552
 * The costume layers show pSprite. pPal, when given, replaces the palette of
 * all sprites. */
void SNASYS_DrawFrameAsSprite(int nPack, int nFrame, int x, int y, int nAlpha, const SNAPAL *pPal,
                              SPR *pSprite)
{
    const SNAFRAME *pFrame = SNASYS_GetFrame(nPack, nFrame);
    int i;

    if (pFrame == NULL)
        return;
    for (i = 0; i < pFrame->nLayers; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SPR *pSpr = pSprite;
        int nFilters;

        if (!(pLayer->nFlags & SNAFRAMELAYER_COSTUME))
            pSpr = SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        if (pSpr == NULL)
            continue;
        nFilters = SNASYS_AddLayerFilters(pLayer, nAlpha);
        if (pPal != NULL && pPal->pColors != NULL) {
            SPR_SetPalette(pSpr, pPal->pColors);
            FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 0);
            SPR_ResetPalette(pSpr);
        } else {
            FRAMELAYER_DrawEx(pLayer, pSpr, x, y, 0);
        }
        GRP_RemoveFilterEx(nFilters);
    }
}

/* 0x001ec9e0 size 400 */
void SNASYS_DrawMani(int nPack, int nMani, int nScene, int x, int y)
{
    const MANISCENE *pScene = MANI_GetScene(SNASYS_GetMani(nPack, nMani), nScene);
    int i;

    if (pScene == NULL)
        return;
    for (i = 0; i < pScene->nLayers; i++) {
        const MANILAYER *pLayer = MANISCENE_GetLayer(pScene, i);

        if (pLayer->nID < SNASYS_groupSprite[nPack].nCount) {
            const SPR *pSpr = SNASYS_GetSprite(nPack, pLayer->nID);

            if (pSpr == NULL)
                continue;
            if (pSpr->nFlags & SPR_FLAG_FIG)
                FIG_Draw(pSpr, x + pLayer->nX, y + pLayer->nY);
            else
                SPR_Draw(pSpr, x + pLayer->nX, y + pLayer->nY);
        } else {
            SNASYS_DrawFrame(nPack, pLayer->nID, x + pLayer->nX, y + pLayer->nY, 0,
                             pLayer->nAlpha);
        }
    }
}
