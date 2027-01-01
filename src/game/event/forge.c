/* forge.c - see forge.h. */
#include "game/event/forge.h"

#include <stddef.h>
#include <string.h>

#include "game/core/snasys.h"
#include "game/event/forgeart.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/math.h"

#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define MARGIN       2   /* of the next one, so that no gap is seen */
#define TILE         (TEXTURE_SIZE - 2 * MARGIN)
#define TILES_X      ((2 * FORGEART_W + TILE - 1) / TILE)
#define TILES_Y      ((2 * FORGEART_H + TILE - 1) / TILE)

/* The smith in the pack of the persons (i_npc.dat): resting with the hammer up, the swing, the hammer down. The anvil
 * with the glowing iron is a part of him */
#define PACK_NPC     10
#define FRAME_FIRST  168
#define FRAMES       4
#define FRAME_SWING  3
#define CELL         128 /* of one frame in the texture, twice as large as the sprites */
#define CELL_X       64  /* his place in it */
#define CELL_Y       104
_Static_assert(FRAMES * CELL * CELL <= TEXTURE_SIZE * TEXTURE_SIZE, "smith");

/* Places in the picture, in pixels of the screen */
#define SMITH_X 268
#define SMITH_Y 204
#define HIT_X   (SMITH_X - 24) /* where the hammer comes down */
#define HIT_Y   (SMITH_Y - 26)
#define FIRE_X  80
#define FIRE_Y  146 /* the lower edge of the flames */
#define CUT_X   22  /* at most so much goes at the left before something goes at the right as well */

#define SPARKS 64

typedef struct FORGESPARK {
    int nX, nY, nStepX, nStepY; /* quarters of a pixel */
    int nLife, nSize;
} FORGESPARK;

/* The textures take their pixels from here again after a pause */
static uint8_t s_aaTile[TILES_X * TILES_Y][TEXTURE_SIZE][TEXTURE_SIZE][4];
static uint8_t s_aaSmith[TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTile[TILES_X * TILES_Y], *s_pSmith;
static FORGESPARK s_aSpark[SPARKS];
static int s_nFrame, s_nWork = -1, s_nFlash = -1, s_bHard;

/* As the original plays it, a number a frame; and quicker when he works for the player */
static const uint8_t s_aRest[] = {0, 1, 1, 1, 1, 1, 3, 2, 2, 2, 2, 2};
static const uint8_t s_aWork[] = {1, 1, 1, 0, 3, 2, 2, 2};
#define WORK_FRAMES ((int)sizeof s_aWork)
#define WORK_BLOW   5 /* the hammer is down */
#define REST_BLOW   7
#define BLOWS       3

/* ---- textures ------------------------------------------------------------------------------------- */

static void forge_PaintRoom(void)
{
    uint8_t aIndex[256] = {0};

    for (int i = 0; FORGEART_szKey[i] != '\0'; i++) {
        aIndex[(uint8_t)FORGEART_szKey[i]] = (uint8_t)i;
    }
    for (int i = 0; i < TILES_X * TILES_Y; i++) {
        for (int k = 0; k < TEXTURE_SIZE * TEXTURE_SIZE; k++) {
            const int x = i % TILES_X * TILE + k % TEXTURE_SIZE - MARGIN, y = i / TILES_X * TILE + k / TEXTURE_SIZE - MARGIN;
            uint8_t *pTo = s_aaTile[i][k / TEXTURE_SIZE][k % TEXTURE_SIZE];
            int nColor;

            if (x < 0 || y < 0 || x >= 2 * FORGEART_W || y >= 2 * FORGEART_H) {
                continue;
            }
            nColor = aIndex[(uint8_t)FORGEART_aPixel[y / 2][x / 2]];
            if (nColor > 0) {
                memcpy(pTo, FORGEART_aColor[nColor - 1], 3);
                pTo[3] = 255;
            }
        }
        s_apTile[i] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aaTile[i]);
    }
}

static void forge_PaintSprite(int nFrame, const SPR *pSpr, int nLeft, int nTop)
{
    for (int i = 0; i < pSpr->nWidth * pSpr->nHeight; i++) {
        const int x = CELL_X + 2 * (nLeft + i % pSpr->nWidth), y = CELL_Y + 2 * (nTop + i / pSpr->nWidth);
        SPR Index = *pSpr;
        int r, g, b;

        Index.pPalette = NULL; /* so the number of the colour comes */
        if (x < 0 || y < 0 || x + 1 >= CELL || y + 1 >= CELL ||
            ((pSpr->nFlags & SPR_FLAG_TRANSPARENT) && SPR_GetPixel(&Index, i % pSpr->nWidth, i / pSpr->nWidth) == pSpr->nTransparent)) {
            continue;
        }
        GRP_procGetRGBFromPixel((unsigned)SPR_GetPixel(pSpr, i % pSpr->nWidth, i / pSpr->nWidth), &r, &g, &b);
        for (int k = 0; k < 4; k++) {
            uint8_t *pTo = s_aaSmith[nFrame / 2 * CELL + y + k / 2][nFrame % 2 * CELL + x + k % 2];

            pTo[0] = (uint8_t)r;
            pTo[1] = (uint8_t)g;
            pTo[2] = (uint8_t)b;
            pTo[3] = 255;
        }
    }
}

static void forge_PaintSmith(void)
{
    for (int i = 0; i < FRAMES; i++) {
        const SNAFRAME *pFrame = SNASYS_GetFrame(PACK_NPC, FRAME_FIRST + i);

        for (int k = 0; pFrame != NULL && k < pFrame->nLayers; k++) {
            const SNAFRAMELAYER Layer = pFrame->pLayers[k];
            const SPR *pSpr = Layer.nFlags & SNAFRAMELAYER_COSTUME ? NULL : SNASYS_GetSprite(PACK_NPC, Layer.nSpriteID);

            if (pSpr != NULL && pSpr->pPixels != NULL && (pSpr->nFlags & SPR_FLAG_PALETTED) && pSpr->pPalette != NULL) {
                forge_PaintSprite(i, pSpr, Layer.nX - pSpr->nOriginX, Layer.nY - pSpr->nOriginY);
            }
        }
    }
    s_pSmith = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aaSmith);
}

/* ---- at work -------------------------------------------------------------------------------------- */

void FORGE_Reset(void)
{
    s_nFrame = 0;
    s_nWork = s_nFlash = -1;
    memset(s_aSpark, 0, sizeof s_aSpark);
}

void FORGE_Work(void)
{
    s_nWork = 0;
}

int FORGE_IsWorking(void)
{
    return s_nWork >= 0;
}

static void forge_Strike(int nSparks)
{
    s_nFlash = 0;
    s_bHard = nSparks > SPARKS / 6;
    for (int i = 0; i < SPARKS && nSparks > 0; i++) {
        if (s_aSpark[i].nLife <= 0) {
            const int nFast = s_bHard ? 46 : 26;

            s_aSpark[i] = (FORGESPARK){HIT_X * 4, HIT_Y * 4, MATH_GetRandom(-nFast, nFast), MATH_GetRandom(-nFast - 10, -8),
                                       MATH_GetRandom(6, s_bHard ? 16 : 9), MATH_GetRandom(0, 2) == 0 ? 4 : 2};
            nSparks--;
        }
    }
}

int FORGE_Process(void)
{
    int nEvent = FORGE_NOTHING;

    for (int i = 0; i < SPARKS; i++) {
        FORGESPARK *p = &s_aSpark[i];

        if (p->nLife-- > 0) {
            p->nX += p->nStepX;
            p->nY += p->nStepY;
            p->nStepY += 6;
            if (p->nY > (SMITH_Y + 16) * 4 && p->nStepY > 0) { /* once more from the floor */
                p->nStepY = -p->nStepY / 3;
                p->nStepX /= 2;
            }
        }
    }
    s_nFlash = s_nFlash >= 0 && s_nFlash < FORGEART_FLASHES ? s_nFlash + 1 : -1;
    s_nFrame++;
    if (s_nWork >= 0) {
        if (s_nWork % WORK_FRAMES == WORK_BLOW) {
            const int bLast = s_nWork / WORK_FRAMES == BLOWS - 1;

            forge_Strike(bLast ? 40 : 18);
            nEvent = bLast ? FORGE_LAST_BLOW : FORGE_BLOW;
        }
        if (++s_nWork >= BLOWS * WORK_FRAMES) {
            s_nWork = -1;
            s_nFrame = 0;
        }
    } else if (s_nFrame % (int)sizeof s_aRest == REST_BLOW) {
        forge_Strike(5);
    }
    return nEvent;
}

/* ---- drawing -------------------------------------------------------------------------------------- */

typedef struct FORGEVIEW {
    int x, y, w, h;   /* on the screen */
    int nLeft, nTop;  /* what of the picture is there */
} FORGEVIEW;

/* nX, nY: in the picture; sx, sy, w, h: in the sheet, all in pixels of the screen */
static void forge_DrawArt(const FORGEVIEW *pView, int nX, int nY, int sx, int sy, int w, int h)
{
    const int nLeft = MATH_Max(nX, pView->nLeft), nTop = MATH_Max(nY, pView->nTop);
    const int nRight = MATH_Min(nX + w, pView->nLeft + pView->w), nBottom = MATH_Min(nY + h, pView->nTop + pView->h);

    for (int y = nTop; y < nBottom;) {
        const int v = sy + y - nY, nRows = MATH_Min(nBottom - y, TILE - v % TILE);

        for (int x = nLeft; x < nRight;) {
            const int u = sx + x - nX, nColumns = MATH_Min(nRight - x, TILE - u % TILE);
            SGL_Texture *pTexture = s_apTile[v / TILE * TILES_X + u / TILE];

            if (pTexture != NULL) {
                GRPX_DrawPartEx(pTexture, pView->x + x - pView->nLeft, pView->y + y - pView->nTop, MARGIN + u % TILE, MARGIN + v % TILE,
                                nColumns, nRows, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
            }
            x += nColumns;
        }
        y += nRows;
    }
}

static void forge_Fill(const FORGEVIEW *pView, int x, int y, int w, int h, unsigned nRGB, int nAlpha)
{
    const int nLeft = MATH_Max(x, pView->nLeft), nTop = MATH_Max(y, pView->nTop);
    const int nRight = MATH_Min(x + w, pView->nLeft + pView->w), nBottom = MATH_Min(y + h, pView->nTop + pView->h);

    if (nRight > nLeft && nBottom > nTop) {
        GRPX_FillRectRGBAlpha(pView->x + nLeft - pView->nLeft, pView->y + nTop - pView->nTop, nRight - nLeft, nBottom - nTop, nRGB >> 16,
                              nRGB >> 8 & 255, nRGB & 255, (unsigned)nAlpha);
    }
}

static void forge_DrawSmith(const FORGEVIEW *pView, int nShake)
{
    static const uint8_t s_aShadow[] = {30, 44, 52, 56, 56, 52, 44, 30}; /* half the width of each row */
    const int nFrame = s_nWork >= 0 ? s_aWork[s_nWork % WORK_FRAMES] : s_aRest[s_nFrame % (int)sizeof s_aRest];

    for (int i = 0; i < (int)sizeof s_aShadow; i++) {
        forge_Fill(pView, SMITH_X - 2 - s_aShadow[i], SMITH_Y - 14 + 4 * i, 2 * s_aShadow[i], 4, 0x0a0608, 42);
    }
    if (s_pSmith != NULL) {
        GRPX_DrawPartEx(s_pSmith, pView->x + SMITH_X - pView->nLeft - CELL_X, pView->y + SMITH_Y - pView->nTop - CELL_Y + nShake,
                        nFrame % 2 * CELL, nFrame / 2 * CELL, CELL, CELL, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    }
}

static void forge_DrawSparks(const FORGEVIEW *pView)
{
    static const unsigned s_aHot[] = {0xb0300e, 0xde5412, 0xf6821e, 0xffb23a, 0xffdc76, 0xfff6cc};

    if (s_nFlash >= 0 && s_nFlash < FORGEART_FLASHES) {
        if (s_bHard) { /* its light on everything */
            forge_Fill(pView, 0, 0, FORGE_W, FORGE_H, 0xffb050, 16 - 5 * s_nFlash);
        }
        if (s_bHard || s_nFlash == 0) {
            forge_DrawArt(pView, HIT_X - FORGEART_FLASH_W, HIT_Y - 40, 2 * FORGEART_FLASH_X(s_nFlash), 2 * FORGEART_FLASH_Y,
                          2 * FORGEART_FLASH_W, 2 * FORGEART_FLASH_H);
        }
    }
    for (int i = 0; i < SPARKS; i++) {
        const FORGESPARK *p = &s_aSpark[i];

        if (p->nLife > 0) {
            const int x = (p->nX >> 3) * 2, y = (p->nY >> 3) * 2;

            forge_Fill(pView, x - p->nStepX / 8, y - p->nStepY / 8, 2, 2, s_aHot[MATH_Min(p->nLife / 3, 3)], 80); /* its tail */
            forge_Fill(pView, x, y, p->nSize, p->nSize, s_aHot[MATH_Min(p->nLife / 2, 5)], 100);
        }
    }
}

void FORGE_Draw(int x, int y, int w, int h, int *pnX, int *pnY)
{
    static int s_bTried;
    const int nCut = MATH_Max(FORGE_W - w, 0), nLeft = MATH_Min(nCut, CUT_X) + MATH_Max(nCut - 2 * CUT_X - 130, 0) / 2;
    const FORGEVIEW View = {x, y, MATH_Min(w, FORGE_W), MATH_Min(h, FORGE_H), nLeft, MATH_Max(FORGE_H - h, 0) / 2};
    const int nShake = s_bHard && s_nFlash == 0 ? 2 : 0;

    if (!s_bTried) {
        s_bTried = 1;
        forge_PaintRoom();
        forge_PaintSmith();
    }
    forge_DrawArt(&View, 0, 0, 0, 0, FORGE_W, FORGE_H);
    forge_DrawArt(&View, FIRE_X - FORGEART_FLAME, FIRE_Y - 2 * FORGEART_FLAME, 2 * FORGEART_FLAME_X(s_nFrame / 2 % FORGEART_FLAMES),
                  2 * FORGEART_FLAME_Y, 2 * FORGEART_FLAME, 2 * FORGEART_FLAME);
    forge_DrawSmith(&View, nShake);
    forge_DrawSparks(&View);
    if (pnX != NULL) {
        *pnX = x + HIT_X - View.nLeft;
        *pnY = y + HIT_Y - View.nTop;
    }
}
