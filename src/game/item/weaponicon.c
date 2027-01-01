/* weaponicon.c - see weaponicon.h.
 *
 * The sheets of the icons have the same pictures as the small sprites of the phone version, twice as
 * large. So the effect is drawn around such a sprite, and the whole goes into a texture of its own. */
#include "game/item/weaponicon.h"

#include <string.h>

#include "game/char/weaponfx.h"
#include "game/core/snasys.h"
#include "game/core/spr.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/math.h"
#include "platform/platform.h"

#define SNA_ITEM 1

/* In pixels of the sprites */
#define AREA 56 /* what is drawn: the icon with all around it that an effect can reach */
#define ICON 32
#define LEFT ((AREA - ICON) / 2)
#define TOP  ((AREA - ICON) / 2)
/* What is shown of it: a little more than the icon, as much as a place in the bags has room for */
#define CELL_W  36
#define CELL_H  38
#define MARGIN  2 /* at the left, the right and below */
#define ABOVE   (CELL_H - ICON - MARGIN)
#define TEXTURE 256 /* SGL_grpResume makes all of them this large */
#define COLUMNS 3
#define CELLS   (COLUMNS * COLUMNS)
#define SHEETS  4
_Static_assert(COLUMNS * 2 * CELL_W <= TEXTURE && COLUMNS * 2 * CELL_H <= TEXTURE, "sheet");

typedef struct WEAPONICON {
    int nIcon, nPalette, nEffect; /* nEffect 0: free */
    int nTick;                    /* when it was drawn */
} WEAPONICON;

static WEAPONICON s_aIcon[SHEETS * CELLS];
/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[SHEETS][TEXTURE][TEXTURE][4];
static SGL_Texture *s_apTexture[SHEETS];

/* The sprite on a ground of one colour, with the effect or (pCover NULL) without */
static void weaponicon_Compose(uint16_t *pTo, unsigned nGround, const SPR *pSpr, const uint16_t *pPalette,
                               const uint8_t *pCover, int nEffect, int nTick)
{
    SPR plain = *pSpr;
    const WEAPONFX_VIEW view = {pTo, AREA, AREA, AREA, pCover};
    const int nX = LEFT + ICON / 2 - pSpr->nOriginX, nY = TOP + ICON / 2 - pSpr->nOriginY;

    plain.pPalette = NULL; /* SPR_GetPixel tells the index then */
    for (int i = 0; i < AREA * AREA; i++) {
        pTo[i] = (uint16_t)nGround;
    }
    if (pCover != NULL) {
        WEAPONFX_DrawUnder(&view, nEffect, nTick, WEAPONFX_POWER);
    }
    for (int i = 0; i < pSpr->nWidth * pSpr->nHeight; i++) {
        const int x = nX + i % pSpr->nWidth, y = nY + i / pSpr->nWidth;
        const int nIndex = SPR_GetPixel(&plain, i % pSpr->nWidth, i / pSpr->nWidth);

        if (nIndex != pSpr->nTransparent && x >= 0 && y >= 0 && x < AREA && y < AREA) {
            pTo[y * AREA + x] = pPalette[nIndex];
        }
    }
    if (pCover != NULL) {
        WEAPONFX_DrawOver(&view, nEffect, nTick, WEAPONFX_POWER);
    }
}

static void weaponicon_Paint(int nPlace, const SPR *pSpr, const uint16_t *pPalette, int bBow)
{
    static uint16_t s_aBlack[AREA * AREA], s_aWhite[AREA * AREA];
    static uint8_t s_aCover[AREA * AREA];
    const WEAPONICON *pIcon = &s_aIcon[nPlace];
    const int nLeft = nPlace % COLUMNS * 2 * CELL_W, nTop = nPlace % CELLS / COLUMNS * 2 * CELL_H;

    weaponicon_Compose(s_aBlack, 0, pSpr, pPalette, NULL, 0, 0);
    weaponicon_Compose(s_aWhite, 0xffff, pSpr, pPalette, NULL, 0, 0);
    for (int i = 0; i < AREA * AREA; i++) {
        s_aCover[i] = s_aBlack[i] != s_aWhite[i] ? 0 : s_aBlack[i] == 0xffff ? 2 : 1;
    }
    WEAPONFX_Mark(s_aCover, AREA * AREA, bBow);
    /* The difference of the two grounds tells how much of them can be seen through the effect */
    weaponicon_Compose(s_aBlack, 0, pSpr, pPalette, s_aCover, pIcon->nEffect, pIcon->nTick);
    weaponicon_Compose(s_aWhite, 0xffff, pSpr, pPalette, s_aCover, pIcon->nEffect, pIcon->nTick);
    for (int y = 0; y < 2 * CELL_H; y++) {
        for (int x = 0; x < 2 * CELL_W; x++) {
            const int i = (TOP - ABOVE + y / 2) * AREA + LEFT - MARGIN + x / 2;
            const int nColor = s_aBlack[i];
            const int nAlpha = 255 - (s_aWhite[i] >> 5 & 63) * 255 / 63 + (nColor >> 5 & 63) * 255 / 63;
            uint8_t *pTo = s_aPixel[nPlace / CELLS][nTop + y][nLeft + x];

            if (nAlpha < 12) {
                memset(pTo, 0, 4);
                continue;
            }
            pTo[0] = (uint8_t)MATH_Min((nColor >> 11) * 255 / 31 * 255 / nAlpha, 255);
            pTo[1] = (uint8_t)MATH_Min((nColor >> 5 & 63) * 255 / 63 * 255 / nAlpha, 255);
            pTo[2] = (uint8_t)MATH_Min((nColor & 31) * 255 / 31 * 255 / nAlpha, 255);
            pTo[3] = (uint8_t)MATH_Min(nAlpha, 255);
        }
    }
    if (s_apTexture[nPlace / CELLS] == NULL) {
        s_apTexture[nPlace / CELLS] = SGL_CreateTextureFromMem(TEXTURE, TEXTURE, s_aPixel[nPlace / CELLS]);
    } else {
        SGL_UpdateTextureRows(s_apTexture[nPlace / CELLS], nTop, 2 * CELL_H);
    }
}

/* Its place, or the one that was not needed for the longest time. *pbOld: what is there is of this tick */
static int weaponicon_FindPlace(const WEAPONICON *pIcon, int *pbOld)
{
    int nBest = 0;

    for (int i = 0; i < SHEETS * CELLS; i++) {
        if (s_aIcon[i].nIcon == pIcon->nIcon && s_aIcon[i].nPalette == pIcon->nPalette &&
            s_aIcon[i].nEffect == pIcon->nEffect) {
            *pbOld = s_aIcon[i].nTick == pIcon->nTick;
            return i;
        }
        if (s_aIcon[i].nEffect == 0 ? s_aIcon[nBest].nEffect != 0
                                    : s_aIcon[nBest].nEffect != 0 && s_aIcon[i].nTick < s_aIcon[nBest].nTick) {
            nBest = i;
        }
    }
    *pbOld = 0;
    return nBest;
}

int WEAPONICON_Draw(const ITEMDATABASE_Record *pData, int nEffect, int x, int y, int nAlpha)
{
    const WEAPONICON icon = {pData->nIcon, pData->nIconPalette, nEffect, (int)(plat_time() * 1000 / WEAPONFX_TICK_MS)};
    const SPR *pSpr = nEffect != WEAPONFX_NONE && pData->nItemClass <= WEAPONFX_CLASS_LAST && GRP_nBPP == 2
                          ? SNASYS_GetSprite(SNA_ITEM, pData->nIcon)
                          : NULL;
    const SNAPAL *pPalette = pData->nIconPalette >= 0 ? SNASYS_GetPalette(SNA_ITEM, pData->nIconPalette) : NULL;
    const uint16_t *pColors;
    int nPlace, bOld;

    if (pSpr == NULL || !(pSpr->nFlags & SPR_FLAG_PALETTED) || pSpr->nWidth > ICON || pSpr->nHeight > ICON) {
        return 0;
    }
    pColors = pPalette != NULL && pPalette->nColors == SPR_COLOR_COUNT(pSpr) ? pPalette->pColors : pSpr->pPalette;
    if (pColors == NULL) {
        return 0;
    }
    nPlace = weaponicon_FindPlace(&icon, &bOld);
    if (!bOld) {
        s_aIcon[nPlace] = icon;
        weaponicon_Paint(nPlace, pSpr, pColors, pData->nItemClass == WEAPONFX_CLASS_BOW);
    }
    if (s_apTexture[nPlace / CELLS] == NULL) {
        return 0;
    }
    GRPX_DrawPartEx(s_apTexture[nPlace / CELLS], x - 2 * MARGIN, y - 2 * ABOVE, nPlace % COLUMNS * 2 * CELL_W,
                    nPlace % CELLS / COLUMNS * 2 * CELL_H, 2 * CELL_W, 2 * CELL_H, 0, 0, GRPX_ALIGN_LEFT, 1, nAlpha);
    return 1;
}
