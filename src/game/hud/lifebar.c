/* lifebar.c - see lifebar.h. */
#include "game/hud/lifebar.h"

#include <inttypes.h>
#include <stdio.h>

#include "game/hud/fightinfo.h"
#include "game/hud/lifebarart.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/ui/ui.h"

#define ZOOM         4   /* pixels of the texture for one of the picture, so that they stay sharp */
#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define BLINK        6   /* frames */
#define FROM_RIGHT   96  /* for the portraits */
#define TOP          6
#define LEAST        2   /* seen of what is almost gone */
#define NARROW       1040 /* a screen this wide or less has no place for the larger ones beside the target */

/* The frame is wider than the texture: its right part lies below the left one. They share a column,
 * or the filter of the texture would show a line between them. */
#define LEFT_W  42
#define RIGHT_X (LEFT_W - 1)
#define RIGHT_W (LIFEBARART_BARS_W - RIGHT_X)

/* Places in the texture, in pixels of the picture */
#define AT_RIGHT_Y LIFEBARART_BARS_H
#define AT_LIFE_Y  (2 * LIFEBARART_BARS_H)
#define AT_MANA_Y  (AT_LIFE_Y + LIFEBARART_LIFE_H + 1)
#define AT_HEART_X (LEFT_W + 2)

/* The texture takes its pixels from here again after a pause */
static uint8_t      s_aPixel[TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_pTexture;

static void lifebar_Paint(const char *const *apRow, int nFromX, int w, int h, int nToX, int nToY)
{
    for (int y = 0; y < h * ZOOM; y++) {
        for (int x = 0; x < w * ZOOM; x++) {
            const char c = apRow[y / ZOOM][nFromX + x / ZOOM];
            uint8_t   *pPixel = s_aPixel[nToY * ZOOM + y][nToX * ZOOM + x];
            unsigned   nRGB;

            if (c == '.')
                continue;
            nRGB = LIFEBARART_aColor[c <= '9' ? c - '0' : c - 'a' + 10];
            pPixel[0] = (uint8_t)(nRGB >> 16);
            pPixel[1] = (uint8_t)(nRGB >> 8);
            pPixel[2] = (uint8_t)nRGB;
            pPixel[3] = 0xff;
        }
    }
}

static void lifebar_CreateTexture(void)
{
    lifebar_Paint(LIFEBARART_apBars, 0, LEFT_W, LIFEBARART_BARS_H, 0, 0);
    lifebar_Paint(LIFEBARART_apBars, RIGHT_X, RIGHT_W, LIFEBARART_BARS_H, 0, AT_RIGHT_Y);
    lifebar_Paint(LIFEBARART_apLife, 0, LIFEBARART_LIFE_W, LIFEBARART_LIFE_H, 0, AT_LIFE_Y);
    lifebar_Paint(LIFEBARART_apMana, 0, LIFEBARART_MANA_W, LIFEBARART_MANA_H, 0, AT_MANA_Y);
    lifebar_Paint(LIFEBARART_apHeart, 0, LIFEBARART_HEART_W, LIFEBARART_HEART_H, AT_HEART_X, 0);
    s_pTexture = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel);
}

/* Pixels of the screen for one of the picture */
static int lifebar_GetPixel(void)
{
    return SGL_GetScreenWidth() > NARROW ? 3 : 2;
}

static int lifebar_GetLeft(void)
{
    return SGL_GetScreenWidth() - FROM_RIGHT - LIFEBARART_BARS_W * lifebar_GetPixel();
}

void LIFEBAR_GetFreePlace(int *pnX, int *pnY)
{
    const int nPixel = lifebar_GetPixel();

    *pnX = lifebar_GetLeft() + (LIFEBARART_MANA_X - 3) * nPixel / 2;
    *pnY = TOP + (LIFEBARART_BARS_H + LIFEBARART_MANA_Y - 3) * nPixel / 2;
}

int LIFEBAR_GetBottom(void)
{
    return TOP + LIFEBARART_BARS_H * lifebar_GetPixel();
}

/* x, y, w: on the screen; the rest: in the picture */
static void lifebar_DrawPart(int x, int y, int w, int nFromX, int nFromY, int h)
{
    const intptr_t nOld = GRPX_Scale;
    const int      nPixel = lifebar_GetPixel();

    if (w <= 0)
        return;
    GRPX_Scale = 100 * nPixel / ZOOM;
    GRPX_DrawPartEx(s_pTexture, x, y, nFromX * ZOOM, nFromY * ZOOM, w * ZOOM / nPixel, h * ZOOM, 0, 0, GRPX_ALIGN_LEFT, 1,
                    0); /* not see-through */
    GRPX_Scale = nOld;
}

int LIFEBAR_GetFill(int64_t nValue, int64_t nMax, int w)
{
    int nFill;

    if (nMax <= 0 || nValue <= 0)
        return 0;
    if (nValue >= nMax)
        return w;
    nFill = (int)(w * nValue / nMax);
    return nFill < LEAST ? LEAST : nFill;
}

static void lifebar_DrawNumbers(int64_t nValue, int64_t nMax, int nMidX, int nMidY)
{
    char szText[48];

    snprintf(szText, sizeof szText, "%" PRId64 "/%" PRId64, nValue < 0 ? 0 : nValue, nMax);
    FIGHTINFO_DrawNumbers(szText, nMidX, nMidY);
}

void LIFEBAR_Draw(CHAR *pChar)
{
    const int     nPixel = lifebar_GetPixel(), x = lifebar_GetLeft(), y = TOP;
    const int64_t nLife = pChar->nLife, nMaxLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    const int64_t nMana = pChar->nMana, nMaxMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    const int nLifeW = LIFEBARART_LIFE_W * nPixel, nManaW = LIFEBARART_MANA_W * nPixel;
    const int nLifeX = x + LIFEBARART_LIFE_X * nPixel, nLifeY = y + LIFEBARART_LIFE_Y * nPixel;
    const int nManaX = x + LIFEBARART_MANA_X * nPixel, nManaY = y + LIFEBARART_MANA_Y * nPixel;

    if (s_pTexture == NULL)
        lifebar_CreateTexture();
    lifebar_DrawPart(x, y, LEFT_W * nPixel, 0, 0, LIFEBARART_BARS_H);
    lifebar_DrawPart(x + RIGHT_X * nPixel, y, RIGHT_W * nPixel, 0, AT_RIGHT_Y, LIFEBARART_BARS_H);
    lifebar_DrawPart(nLifeX, nLifeY, LIFEBAR_GetFill(nLife, nMaxLife, nLifeW), 0, AT_LIFE_Y, LIFEBARART_LIFE_H);
    lifebar_DrawPart(nManaX, nManaY, LIFEBAR_GetFill(nMana, nMaxMana, nManaW), 0, AT_MANA_Y, LIFEBARART_MANA_H);
    /* a quarter or less, as the red glow of the portrait: the heart beats */
    if (nLife > 0 && nMaxLife / nLife > 3 && g_nGlobalFrame % (2 * BLINK) < BLINK)
        lifebar_DrawPart(x + LIFEBARART_HEART_X * nPixel, y + LIFEBARART_HEART_Y * nPixel, LIFEBARART_HEART_W * nPixel,
                         AT_HEART_X, 0, LIFEBARART_HEART_H);
    lifebar_DrawNumbers(nLife, nMaxLife, nLifeX + nLifeW / 2, nLifeY + LIFEBARART_LIFE_H * nPixel / 2);
    lifebar_DrawNumbers(nMana, nMaxMana, nManaX + nManaW / 2, nManaY + LIFEBARART_MANA_H * nPixel / 2);
}

static void lifebar_FillRect(int x, int y, int w, int h, unsigned nRGB)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16, nRGB >> 8 & 0xff, nRGB & 0xff, 100);
}

void LIFEBAR_DrawSmall(LIFEBARCOLOR nColor, int64_t nValue, int64_t nMax, int x, int y, int w, int h)
{
    static const struct {
        unsigned nLight, nMiddle, nDark, nEmpty;
    } s_aColor[LIFEBAR_COLORS] = {{0xe59a77, 0xe94335, 0x8f1b43, 0x2c1c1a},
                                  {0x7fcdea, 0x439fee, 0x1c5cd6, 0x1a2234},
                                  {0xffe48a, 0xf0ac2c, 0xa8641a, 0x2c2418}};
    const int nFill = LIFEBAR_GetFill(nValue, nMax, w);
    const int nEdge = h >= 8 ? 2 : 1;

    lifebar_FillRect(x, y, w, h, s_aColor[nColor].nEmpty);
    if (nFill == 0)
        return;
    lifebar_FillRect(x, y, nFill, h, s_aColor[nColor].nMiddle);
    lifebar_FillRect(x, y, nFill, nEdge, s_aColor[nColor].nLight);
    lifebar_FillRect(x, y + h - nEdge, nFill, nEdge, s_aColor[nColor].nDark);
}
