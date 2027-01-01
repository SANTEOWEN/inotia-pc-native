/* elementfx.c - PORT: what is seen of the elements in a fight (element.h): the sign of the element rises out of
 * the enemy, a ring of sparks runs outwards, and who has its mark glitters. */
#include <stddef.h>
#include <string.h>

#include "game/char/element.h"
#include "game/char/weaponfxart.h"
#include "game/core/map.h"
#include "game/core/spr.h"
#include "game/draw/draw_extern.h"
#include "game/draw/map_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/elementart.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

#define STRIKES    24
#define MARKS      48
#define FRAMES     16
#define FADE       5  /* the last ones */
#define SPARKS     14
#define SIGN_Y     46 /* above the feet */

typedef struct STRIKE {
    int nElement, nX, nY, nReach, bSign;
    int nFrame; /* FRAMES: over */
} STRIKE;

static STRIKE s_aStrike[STRIKES];
static int s_nNextStrike;
static struct {
    int nElement, nX, nY;
} s_aMark[MARKS];
static int s_nMarks;
static int s_nTick;

void ELEMENTFX_Add(int nElement, int nX, int nY, int nReach, int bSign)
{
    s_aStrike[s_nNextStrike] = (STRIKE){nElement, nX, nY, nReach, bSign, 0};
    s_nNextStrike = (s_nNextStrike + 1) % STRIKES;
}

void ELEMENTFX_AddMark(int nElement, const CHAR *pTarget)
{
    if (s_nMarks < MARKS) {
        s_aMark[s_nMarks].nElement = nElement;
        s_aMark[s_nMarks].nX = pTarget->nX;
        s_aMark[s_nMarks++].nY = pTarget->nY;
    }
}

void ELEMENTFX_Clear(void)
{
    for (int i = 0; i < STRIKES; i++) {
        s_aStrike[i].nFrame = FRAMES;
    }
    s_nMarks = 0;
}

void ELEMENTFX_Process(void)
{
    s_nTick++;
    for (int i = 0; i < STRIKES; i++) {
        s_aStrike[i].nFrame = MATH_Min(s_aStrike[i].nFrame + 1, FRAMES);
    }
}

static uint16_t elementfx_GetColor(const uint8_t *pRGB)
{
    return (uint16_t)GRP_procGetPixelFromRGB(pRGB[0], pRGB[1], pRGB[2]);
}

static const SPR *elementfx_GetSign(int nElement)
{
    static uint16_t s_aaPalette[ELEMENT_COUNT][16];
    static uint8_t s_aaPixel[ELEMENT_COUNT][ELEMENTART_BATTLE * ELEMENTART_BATTLE];
    static SPR s_aSpr[ELEMENT_COUNT];
    SPR *pSpr = &s_aSpr[nElement];

    if (pSpr->pPixels == NULL) {
        for (int i = 1; i < 16; i++) {
            s_aaPalette[nElement][i] = elementfx_GetColor(ELEMENTART_GetColor(nElement, i));
        }
        for (int i = 0; i < ELEMENTART_BATTLE * ELEMENTART_BATTLE; i++) {
            s_aaPixel[nElement][i] = (uint8_t)(ELEMENTART_aBattle[nElement][i / ELEMENTART_BATTLE][i % ELEMENTART_BATTLE] - 'a');
        }
        *pSpr = (SPR){ELEMENTART_BATTLE, ELEMENTART_BATTLE, ELEMENTART_BATTLE / 2, ELEMENTART_BATTLE / 2,
                      SPR_FLAG_PALETTED | SPR_FLAG_TRANSPARENT, 0, 0, 0, s_aaPalette[nElement], s_aaPalette[nElement],
                      s_aaPixel[nElement]};
    }
    return pSpr;
}

static void elementfx_DrawSpark(int nElement, int nStep, int x, int y, int nSize)
{
    GRP_nColor = elementfx_GetColor(WEAPONFXART_aColor[nElement + 1][nStep]);
    GRP_FillRect(x, y, nSize, nSize);
}

static void elementfx_DrawStrike(const STRIKE *p)
{
    /* Around a circle, 1024 long */
    static const int16_t s_aaWay[SPARKS][2] = {{1024, 0}, {923, 444}, {638, 801}, {228, 998}, {-228, 998}, {-638, 801}, {-923, 444},
                                               {-1024, 0}, {-923, -444}, {-638, -801}, {-228, -998}, {228, -998}, {638, -801}, {923, -444}};
    const int x = MAP_SCREEN_X(p->nX), y = MAP_SCREEN_Y(p->nY) - 10;
    const int nFar = 6 + (p->nReach * 16 + 8) * p->nFrame / (FRAMES - FADE);

    for (int i = 0; i < SPARKS && p->nFrame < FRAMES - FADE; i++) {
        const int nStep = MATH_Max(6 - p->nFrame / 2 - i % 2, 1);
        const int dx = s_aaWay[i][0] * nFar / 1024, dy = s_aaWay[i][1] * nFar * 3 / 4096;

        elementfx_DrawSpark(p->nElement, nStep, x + dx, y + dy, 3);
        elementfx_DrawSpark(p->nElement, MATH_Max(nStep - 2, 0), x + dx * 4 / 5, y + dy * 4 / 5, 2);
    }
    if (p->bSign) {
        const int nLeft = FRAMES - p->nFrame;

        if (nLeft < FADE) {
            GRP_AddAlpha(100 * nLeft / FADE);
        }
        SPR_Draw(elementfx_GetSign(p->nElement), x, y + 10 - SIGN_Y - p->nFrame);
        if (nLeft < FADE) {
            GRP_RemoveFilter();
        }
    }
}

void ELEMENTFX_Draw(void)
{
    if (GRP_nBPP != 2) {
        return;
    }
    for (int i = 0; i < s_nMarks; i++) { /* three sparks that rise one after the other */
        for (int k = 0; k < 3; k++) {
            const int nTime = (s_nTick + k * 5 + i * 3) % 15;
            const int nAside = (int)(((unsigned)(s_nTick + k * 5 + i * 3) / 15 * 7 + (unsigned)k * 11) % 23) - 11;

            elementfx_DrawSpark(s_aMark[i].nElement, 6 - nTime / 4, MAP_SCREEN_X(s_aMark[i].nX) + nAside,
                                MAP_SCREEN_Y(s_aMark[i].nY) - 4 - nTime * 2, nTime < 9 ? 2 : 1);
        }
    }
    s_nMarks = 0;
    for (int i = 0; i < STRIKES; i++) {
        if (s_aStrike[i].nFrame < FRAMES) {
            elementfx_DrawStrike(&s_aStrike[i]);
        }
    }
}
