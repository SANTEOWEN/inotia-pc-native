/* map_draw.c - the scrolling map view, see map_draw.h. */
#include "game/draw/map_draw.h"

#include <stddef.h>

#include "game/char/teleport.h"
#include "game/core/appinfo.h"
#include "game/core/core_extern.h"
#include "game/draw/draw_extern.h"
#include "game/draw/gobj.h"
#include "game/draw/mapfeature.h"
#include "game/draw/objviewpool.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/quest.h"
#include "game/event/trial.h"
#include "game/event/tutorial.h"
#include "game/sgl/grp.h"

#define MAP_CELL_PX       16
#define MAP_TILE_INDEX    0x7ff /* bits of a cell in the layer, shadow and top arrays */
#define MAP_TILE_MIRROR   0x800
#define MAP_INFO_MIRROR   0x04  /* MAP_nBaseInfo: the base tile is mirrored */
#define MAP_BOTTOM_BAR_H  50    /* always painted black first */

#define CHAR_SHADOW_PACK   8
#define CHAR_SHADOW_SPRITE 0xf0

static int s_bPlain; /* PORT: shadows keep their colours */

static void map_SetColorBlack(void)
{
    GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
}

/* PORT: in the colours of a trial (trial.h), in *pCopy; or as it is */
static const SPR *map_Tint(const SPR *pSpr, SPR *pCopy)
{
    static uint16_t s_aColor[256];
    const uint16_t *pTint = s_bPlain ? NULL : TRIAL_GetGroundTint();

    if (pTint == NULL || pSpr == NULL || pSpr->pPalette == NULL || GRP_nBPP != 2)
        return pSpr;
    for (int i = 0; i < SPR_COLOR_COUNT(pSpr); i++)
        s_aColor[i] = pTint[((const uint16_t *)pSpr->pPalette)[i]];
    if (pSpr->nTransparent != SPR_NO_TRANSPARENT)
        s_aColor[pSpr->nTransparent] = ((const uint16_t *)pSpr->pPalette)[pSpr->nTransparent];
    *pCopy = *pSpr;
    pCopy->pPalette = s_aColor;
    return pCopy;
}

static void map_DrawTile(int nIndex, int bMirror, int x, int y)
{
    SPR copy; /* PORT */
    const SPR *pTile = map_Tint(&MAP_pTileSprite[nIndex], &copy);

    if (bMirror)
        SPR_DrawFlip(pTile, x + MAP_CELL_PX - 1, y, SPR_FLIP_X);
    else
        SPR_Draw(pTile, x, y);
}

static void map_DrawCell(int16_t nTile, int x, int y)
{
    if (nTile != MAP_NO_TILE)
        map_DrawTile(nTile & MAP_TILE_INDEX, nTile & MAP_TILE_MIRROR, x, y);
}

/* Cells of one of the tile arrays with one tile per cell. */
static void map_DrawTiles(int16_t aTile[MAP_MAX_H][MAP_MAX_W], int x, int y, int nBTX, int nBTY,
                          int nETX, int nETY)
{
    int tx, ty;

    for (ty = nBTY; ty <= nETY; ty++) {
        for (tx = nBTX; tx <= nETX; tx++)
            map_DrawCell(aTile[ty][tx], x + (tx - nBTX) * MAP_CELL_PX,
                         y + (ty - nBTY) * MAP_CELL_PX);
    }
}

/* Slots nFirst..nLast of MAP_nLayerTile, cell by cell. */
static void map_DrawStack(int nFirst, int nLast, int x, int y, int nBTX, int nBTY, int nETX,
                          int nETY)
{
    int tx, ty, i;

    for (ty = nBTY; ty <= nETY; ty++) {
        for (tx = nBTX; tx <= nETX; tx++) {
            for (i = nFirst; i <= nLast; i++)
                map_DrawCell(MAP_nLayerTile[ty][tx][i], x + (tx - nBTX) * MAP_CELL_PX,
                             y + (ty - nBTY) * MAP_CELL_PX);
        }
    }
}

static void map_DrawFeature(const MAPFEATURE *pFeature)
{
    int x = MAP_SCREEN_X(pFeature->nX);
    int y = MAP_SCREEN_Y(pFeature->nY);
    int nFilters = MAPFEATURE_ApplyFIlter(pFeature);
    SPR copy; /* PORT */
    const SPR *pSpr = map_Tint(MAPFEATURE_GetSprite(pFeature), &copy);

    if (pFeature->bMirror)
        SPR_DrawFlip(pSpr, x, y, SPR_FLIP_X);
    else
        SPR_Draw(pSpr, x, y);
    MAPFEATURE_RemoveFilter(pFeature, nFilters);
}

/* Ground features drawn even with shadows switched off; the others of that
 * layer are shadows. */
static int map_IsSolidGroundFeature(int nID)
{
    return nID == 55 || nID == 56 || nID == 63 || nID == 125 || nID == 146 || nID == 147 ||
           nID == 148;
}

/* The features of a layer that can reach into the given cells. */
static void map_DrawFeatures(int nLayer, int bSolidOnly, int nBTX, int nBTY, int nETX, int nETY)
{
    int nLeft = MATH_Max(0, nBTX - 3) * MAP_CELL_PX;
    int nTop = MATH_Max(0, nBTY - 2) * MAP_CELL_PX;
    int nRight = MATH_Min(MAP_nW - 1, nETX + 4) * MAP_CELL_PX + MAP_CELL_PX;
    int nBottom = MATH_Min(MAP_nH - 1, nETY + 5) * MAP_CELL_PX + MAP_CELL_PX;
    const MAPFEATURE *pFeature = MAPFEATURESYSTEM_GetBeginMapfeature(nLayer);
    const MAPFEATURE *pEnd = MAPFEATURESYSTEM_GetEndMapfeature(nLayer);

    for (; pFeature < pEnd; pFeature++) {
        if (pFeature->nX <= nLeft || pFeature->nX >= nRight || pFeature->nY <= nTop ||
            pFeature->nY >= nBottom)
            continue;
        if (bSolidOnly && !map_IsSolidGroundFeature(pFeature->nID))
            continue;
        map_DrawFeature(pFeature);
    }
}

/* 0x001c1b7c size 308 */
void MAP_DrawBase(void)
{
    switch (MAP_nPaintType) {
    case MAP_PAINT_ALL:
        map_SetColorBlack();
        GRP_FillRect(0, MAP_nDisplayH, GRP_nDisplayW, GRP_nDisplayH - MAP_nDisplayH);
        MAP_DrawPartial(MAP_nDisplayBX, MAP_nDisplayBY, MAP_nDisplayBTX, MAP_nDisplayBTY,
                        MAP_nDisplayETX, MAP_nDisplayETY);
        break;
    case MAP_PAINT_SCROLL:
        GRP_RestoreLCD();
        GRP_ScrollLCD(MAP_nScrollDX, MAP_nScrollDY);
        MAP_DrawScroll(MAP_nScrollDX, MAP_nScrollDY);
        break;
    case MAP_PAINT_SAVED:
        GRP_RestoreLCD();
        return;
    default:
        return;
    }
    GRP_SaveLCD();
    MAP_nPaintType = MAP_PAINT_SAVED;
}

/* The strip that scrolling by nDelta uncovers along one axis: display pixels
 * nBegin..nEnd-1, first cell nCell at nPos, last cell nLastCell. */
typedef struct MAPSTRIP {
    int nBegin, nEnd;
    int nPos;
    int nCell, nLastCell;
} MAPSTRIP;

static MAPSTRIP map_GetStrip(int nDelta, int nSize, int nDisplayB, int nDisplayBT)
{
    MAPSTRIP s;

    s.nPos = nDisplayB;
    s.nCell = nDisplayBT;
    if (nDelta < 0) {
        int nCells;

        s.nBegin = nSize + nDelta;
        s.nEnd = nSize;
        nCells = (MATH_Max(nDisplayB + MAP_CELL_PX, s.nBegin + 1) - 1 - nDisplayB) / MAP_CELL_PX;
        s.nPos += nCells * MAP_CELL_PX;
        s.nCell += nCells;
    } else {
        s.nBegin = 0;
        s.nEnd = nDelta;
    }
    s.nLastCell = s.nCell + (MATH_Max(s.nPos + MAP_CELL_PX, s.nEnd) - 1 - s.nPos) / MAP_CELL_PX;
    return s;
}

/* 0x001c1cb0 size 524
 * Paints the columns and rows that came into view. */
void MAP_DrawScroll(int dx, int dy)
{
    MAPSTRIP s;

    if (dx != 0) {
        s = map_GetStrip(dx, GRP_nDisplayW, MAP_nDisplayBX, MAP_nDisplayBTX);
        GRP_SetClip(s.nBegin, 0, s.nEnd - 1, MAP_nDisplayH - 1);
        MAP_DrawPartial(s.nPos, MAP_nDisplayBY, s.nCell, MAP_nDisplayBTY, s.nLastCell,
                        MAP_nDisplayETY);
        GRP_ResetClip();
    }
    if (dy != 0) {
        s = map_GetStrip(dy, MAP_nDisplayH, MAP_nDisplayBY, MAP_nDisplayBTY);
        GRP_SetClip(0, s.nBegin, GRP_nDisplayW - 1, s.nEnd - 1);
        MAP_DrawPartial(MAP_nDisplayBX, s.nPos, MAP_nDisplayBTX, s.nCell, MAP_nDisplayETX,
                        s.nLastCell);
        GRP_ResetClip();
    }
}

/* 0x001c1ebc size 3260 */
void MAP_DrawPartial(int x, int y, int nBTX, int nBTY, int nETX, int nETY)
{
    int bShadow = APPINFO_GetShadow() != 0;
    int tx, ty;

    if (MAP_pTileSprite == NULL)
        return;

    map_SetColorBlack();
    if (!MAP_bDisplayWOver || !MAP_bDisplayHOver)
        GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_FillRect(0, GRP_nDisplayH - MAP_BOTTOM_BAR_H, GRP_nDisplayW, MAP_BOTTOM_BAR_H);

    for (ty = nBTY; ty <= nETY; ty++) {
        for (tx = nBTX; tx <= nETX; tx++) {
            /* PORT: black for a cell without a tile; in the original the last picture stays there */
            if ((int16_t)MAP_nBaseTile[ty][tx] == MAP_NO_TILE)
                GRP_FillRect(x + (tx - nBTX) * MAP_CELL_PX, y + (ty - nBTY) * MAP_CELL_PX,
                             MAP_CELL_PX, MAP_CELL_PX);
            else
                map_DrawTile(MAP_nBaseTile[ty][tx] & MAP_TILE_INDEX,
                             MAP_nBaseInfo[ty][tx] & MAP_INFO_MIRROR,
                             x + (tx - nBTX) * MAP_CELL_PX, y + (ty - nBTY) * MAP_CELL_PX);
        }
    }

    s_bPlain = 1; /* PORT */
    if (bShadow && MAP_bShadowTile1) {
        GRP_AddFilter(GRP_FILTER_MULTIPLY);
        map_DrawTiles(MAP_nShadowTile1, x, y, nBTX, nBTY, nETX, nETY);
        GRP_RemoveFilter();
        map_DrawFeatures(MAPFEATURE_LAYER_SHADOW, 0, nBTX, nBTY, nETX, nETY);
    }
    s_bPlain = 0;

    if (bShadow && MAP_bShadowTile2) {
        map_DrawStack(0, 0, x, y, nBTX, nBTY, nETX, nETY);
        GRP_AddFilter(GRP_FILTER_MULTIPLY);
        s_bPlain = 1; /* PORT */
        map_DrawTiles(MAP_nShadowTile2, x, y, nBTX, nBTY, nETX, nETY);
        s_bPlain = 0;
        GRP_RemoveFilter();
        map_DrawStack(1, MAP_LAYER_DEPTH - 1, x, y, nBTX, nBTY, nETX, nETY);
    } else {
        map_DrawStack(0, MAP_LAYER_DEPTH - 1, x, y, nBTX, nBTY, nETX, nETY);
    }

    map_DrawFeatures(MAPFEATURE_LAYER_GROUND, !bShadow, nBTX, nBTY, nETX, nETY);
}

/* Queues something to draw; returns 0 when all nodes are in use. */
static int map_AddObjView(int nType, void *pObj, uint64_t nOrder)
{
    OBJVIEW *pView = OBJVIEWPOOL_Allocate();

    if (pView == NULL)
        return 0;
    pView->nType = (uint8_t)nType;
    pView->pObj = pObj;
    pView->nOrder = nOrder;
    OBJVIEWPOOL_AddOrder(&OBJVIEWPOOL_pListUsed[0], pView);
    return 1;
}

static uint64_t map_GetOrder(int y, int nRank)
{
    return (uint64_t)((int64_t)y * 256 | nRank);
}

static void map_DrawChar(CHAR *pChar)
{
    int x = MAP_SCREEN_X(pChar->nX);
    int y = MAP_SCREEN_Y(pChar->nY);

    if (pChar->bOnWater != 0)
        y += 3;
    switch (pChar->nState) {
    case 1:
        CHAR_Draw(pChar, x, y);
        break;
    case 2:
        CHAR_DrawDying(pChar, x, y, pChar->nStateFrame);
        break;
    case 4: /* fades in */
        GRP_AddAlpha(pChar->nStateFrame * 10);
        CHAR_Draw(pChar, x, y);
        GRP_RemoveFilter();
        break;
    case 5: /* fades out */
    case 7:
        GRP_AddAlpha(100 - pChar->nStateFrame * 10);
        CHAR_Draw(pChar, x, y);
        GRP_RemoveFilter();
        break;
    case 9:
        CHAR_DrawRevive(pChar, x, y, pChar->nStateFrame);
        break;
    default:
        break;
    }
}

/* Where the tutorial's arrow points: the dealer on map 20 and the barricade on
 * map 31, as long as their tutorials are not done. */
static void map_FindTutorialTarget(const CHAR *pChar)
{
    if (!t_dealersaveinfo && pChar->nID == 2 && pChar->nType == 2 && MAP_nID == 20) {
        tutorial_tempX = pChar->nX;
        tutorial_tempY = pChar->nY;
        t_dealercheck = 1;
    }
    if (!t_barricadesaveinfo && pChar->nID == 0x78 && pChar->nType == 2 && MAP_nID == 31) {
        tutorial_tempX = pChar->nX;
        tutorial_tempY = pChar->nY;
        t_barricadecheck = 1;
    }
}

/* 0x001c2b78 size 1964 */
void MAP_DrawLayer(void)
{
    int nLeft = MATH_Max(0, MAP_nDisplayBTX - 4) * MAP_CELL_PX;
    int nTop = MATH_Max(0, MAP_nDisplayBTY - 2) * MAP_CELL_PX;
    int nRight = MATH_Min(MAP_nW, MAP_nDisplayETX + 4) * MAP_CELL_PX;
    int nBottom = MATH_Min(MAP_nH, MAP_nDisplayETY + 6) * MAP_CELL_PX;
    GOBJ *pGObj;
    MAPFEATURE *pFeature, *pEnd;
    const OBJVIEW *pView;
    int i;

#define IS_IN_VIEW(p) \
    ((p)->nX > nLeft && (p)->nX < nRight && (p)->nY > nTop && (p)->nY < nBottom)

    if (MAPITEMSYSTEM_nCount > 0)
        MAPITEMSYSTEM_Draw();

    for (pGObj = GOBJPOOL_pListUsed; pGObj != NULL; pGObj = pGObj->pNext) {
        if (IS_IN_VIEW(pGObj) && pGObj->nType == 0) {
            map_AddObjView(OBJVIEW_GOBJ, pGObj, map_GetOrder(pGObj->nY, 0));
            map_AddObjView(OBJVIEW_GOBJ_FRONT, pGObj, map_GetOrder(pGObj->nY, 0xff));
        }
    }

    /* characters, and right away the shadows below them */
    GRP_AddFilter(GRP_FILTER_MULTIPLY);
    if (!t_dealersaveinfo)
        t_dealercheck = 0;
    if (!t_barricadesaveinfo)
        t_barricadecheck = 0;
    /* PORT: the original does not test the pool pointer */
    for (i = 0; CHARSYSTEM_pPool != NULL && i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = (CHAR *)CHARSYSTEM_pPool + i;

        if (pChar->nState == 0 || TELEPORT_IsHidden(pChar)) /* PORT: second check */
            continue;
        map_FindTutorialTarget(pChar);
        if (!IS_IN_VIEW(pChar) ||
            !map_AddObjView(OBJVIEW_CHAR, pChar,
                            pChar->nState == 3 ? 0 : map_GetOrder(pChar->nY, 2)))
            continue;
        if (CHAR_IsDrawShadow(pChar) && pChar->nState == 1 && pChar->bOnWater == 0)
            SPR_Draw(SNASYS_GetSprite(CHAR_SHADOW_PACK, CHAR_SHADOW_SPRITE),
                     MAP_SCREEN_X(pChar->nX), MAP_SCREEN_Y(pChar->nY));
    }
    GRP_RemoveFilter();

    if (GAMESTATE_nState != 1) {
        GAMEPLAY_DrawFocus();
        if (tutorialdraw) {
            if (tutorialstate == 14 && MAP_nID == 20)
                TutorialDrawFocusing(1);
            else if (tutorialstate == 13 && MAP_nID == 31)
                TutorialDrawFocusing(0);
        }
    }

    pFeature = MAPFEATURESYSTEM_GetBeginMapfeature(MAPFEATURE_LAYER_OBJECT);
    pEnd = MAPFEATURESYSTEM_GetEndMapfeature(MAPFEATURE_LAYER_OBJECT);
    if (pFeature != NULL) {
        for (; pFeature < pEnd; pFeature++) {
            if (IS_IN_VIEW(pFeature))
                map_AddObjView(OBJVIEW_MAPFEATURE, pFeature, (uint64_t)pFeature->nOrder);
        }
    }
#undef IS_IN_VIEW

    for (pView = OBJVIEWPOOL_pListUsed[0]; pView != NULL; pView = pView->pNext) {
        switch (pView->nType) {
        case OBJVIEW_GOBJ:
        case OBJVIEW_GOBJ_FRONT: {
            int bFront = pView->nType == OBJVIEW_GOBJ_FRONT;

            pGObj = (GOBJ *)pView->pObj;
            GOBJ_Draw(pGObj, MAP_SCREEN_X(pGObj->nX), MAP_SCREEN_Y(pGObj->nY) + (bFront ? 2 : 0),
                      bFront);
            break;
        }
        case OBJVIEW_MAPFEATURE:
            map_DrawFeature((const MAPFEATURE *)pView->pObj);
            break;
        case OBJVIEW_CHAR:
            map_DrawChar((CHAR *)pView->pObj);
            break;
        default:
            break;
        }
    }
    OBJVIEWPOOL_FreeAll();
    if (GAMESTATE_nState != 1)
        MAPSYSTEM_DrawQuestLink();
}

/* 0x001c345c size 596 */
void MAP_DrawTopLayer(void)
{
    int nLeft, nRight;
    int nAlpha;

    if (!MAP_bTopTile || MAP_pTileSprite == NULL)
        return;
    map_DrawTiles(MAP_nTopTile, MAP_nDisplayBX, MAP_nDisplayBY, MAP_nDisplayBTX, MAP_nDisplayBTY,
                  MAP_nDisplayETX, MAP_nDisplayETY);
    if (MAP_bDisplayWOver)
        return;

    /* a map narrower than the display: black beside it, fading in at its edges */
    nLeft = MAP_nDisplayBX;
    nRight = MAP_nDisplayBX + MAP_nW * MAP_CELL_PX;
    map_SetColorBlack();
    GRP_FillRect(0, 0, nLeft, GRP_nDisplayH);
    GRP_FillRect(nRight, 0, GRP_nDisplayW - nRight, GRP_nDisplayH);
    for (nAlpha = 100; nAlpha != 4; nAlpha -= 8) {
        nRight--;
        GRP_AddAlpha(nAlpha);
        GRP_DrawVLine(nLeft, 0, GRP_nDisplayH - 1);
        GRP_DrawVLine(nRight, 0, GRP_nDisplayH - 1);
        GRP_RemoveFilter();
        nLeft++;
    }
}

/* 0x001c4520 size 560
 * Centres the view on map pixel (x, y), as far as the map's edges allow. */
void MAP_SetFocus(int x, int y)
{
    if (x == MAP_nFocusX && y == MAP_nFocusY)
        return;
    x = x < MAP_nFocusBX ? MAP_nFocusBX : MATH_Min(x, MAP_nFocusEX);
    y = y < MAP_nFocusBY ? MAP_nFocusBY : MATH_Min(y, MAP_nFocusEY);
    if (x == MAP_nFocusX && y == MAP_nFocusY)
        return;

    /* a scroll that was not drawn yet: measure from the saved picture */
    if (MAP_nPaintType == MAP_PAINT_SCROLL) {
        MAP_nFocusX += MAP_nScrollDX;
        MAP_nFocusY += MAP_nScrollDY;
    }
    MAP_nScrollDX = MAP_nFocusX - x;
    MAP_nScrollDY = MAP_nFocusY - y;
    if (MATH_Abs(MAP_nScrollDX) >= GRP_nDisplayW || MATH_Abs(MAP_nScrollDY) >= MAP_nDisplayH)
        MAP_nPaintType = MAP_PAINT_ALL;

    if (MAP_bDisplayWOver) {
        int nLeft = x - (GRP_nDisplayW >> 1);

        MAP_nDisplayBTX = nLeft >> 4;
        MAP_nDisplayETX = MATH_Min((nLeft + GRP_nDisplayW - 1) >> 4, MAP_nW - 1);
        MAP_nDisplayBX = -(nLeft & 15);
    }
    if (MAP_bDisplayHOver) {
        int nTop = y - (MAP_nDisplayH >> 1);

        MAP_nDisplayBTY = nTop >> 4;
        MAP_nDisplayETY = MATH_Min((nTop + MAP_nDisplayH - 1) >> 4, MAP_nH - 1);
        MAP_nDisplayBY = -(nTop & 15);
    }
    MAP_nFocusX = x;
    MAP_nFocusY = y;
    if (MAP_nPaintType != MAP_PAINT_ALL)
        MAP_nPaintType = MAP_PAINT_SCROLL;
}
