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
#define LEAST        3   /* seen of what is almost gone */
#define NARROW       1040 /* a screen this wide or less has no place for the larger ones beside the target */

/* The frame is wider than the texture: its right part lies below the left one. They share a column,
 * or the filter of the texture would show a line between them. */
#define LEFT_W  42
#define RIGHT_X (LEFT_W - 1)
#define RIGHT_W (LIFEBARART_BARS_W - RIGHT_X)

/* Percent: the size of a bar */
#define SCALE        65
#define SCALE_NARROW 45
#define SCALE_ENEMY  60
/* Pixels of the screen for n of the picture */
#define ON_SCREEN(n, scale) (((n) * ZOOM * (scale) + 50) / 100)

/* Places in the texture, in pixels of the picture */
#define AT_RIGHT_Y LIFEBARART_BARS_H
#define AT_LIFE_Y  (2 * LIFEBARART_BARS_H)
#define AT_MANA_Y  (AT_LIFE_Y + LIFEBARART_LIFE_H + 1)
#define AT_HEART_X (LEFT_W + 2)
/* and in that of the enemy's */
#define FOE_LEFT_W  60
#define FOE_RIGHT_X (FOE_LEFT_W - 1)
#define FOE_RIGHT_W (LIFEBARART_FOE_W - FOE_RIGHT_X)
#define AT_FOE_RIGHT_Y (LIFEBARART_FOE_H + 1)
#define AT_WOUND_Y  (2 * AT_FOE_RIGHT_Y)

enum { TEXTURE_HERO, TEXTURE_ENEMY, TEXTURE_COUNT };

/* The textures take their pixels from here again after a pause */
static uint8_t      s_aPixel[TEXTURE_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[TEXTURE_COUNT];

static void lifebar_Paint(int nTexture, const char *const *apRow, int nFromX, int w, int h, int nToX, int nToY)
{
    for (int y = 0; y < h * ZOOM; y++) {
        for (int x = 0; x < w * ZOOM; x++) {
            const char c = apRow[y / ZOOM][nFromX + x / ZOOM];
            uint8_t   *pPixel = s_aPixel[nTexture][nToY * ZOOM + y][nToX * ZOOM + x];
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

static void lifebar_CreateTextures(void)
{
    if (s_apTexture[0] != NULL)
        return;
    lifebar_Paint(TEXTURE_HERO, LIFEBARART_apBars, 0, LEFT_W, LIFEBARART_BARS_H, 0, 0);
    lifebar_Paint(TEXTURE_HERO, LIFEBARART_apBars, RIGHT_X, RIGHT_W, LIFEBARART_BARS_H, 0, AT_RIGHT_Y);
    lifebar_Paint(TEXTURE_HERO, LIFEBARART_apLife, 0, LIFEBARART_LIFE_W, LIFEBARART_LIFE_H, 0, AT_LIFE_Y);
    lifebar_Paint(TEXTURE_HERO, LIFEBARART_apMana, 0, LIFEBARART_MANA_W, LIFEBARART_MANA_H, 0, AT_MANA_Y);
    lifebar_Paint(TEXTURE_HERO, LIFEBARART_apHeart, 0, LIFEBARART_HEART_W, LIFEBARART_HEART_H, AT_HEART_X, 0);
    lifebar_Paint(TEXTURE_ENEMY, LIFEBARART_apFoe, 0, FOE_LEFT_W, LIFEBARART_FOE_H, 0, 0);
    lifebar_Paint(TEXTURE_ENEMY, LIFEBARART_apFoe, FOE_RIGHT_X, FOE_RIGHT_W, LIFEBARART_FOE_H, 0, AT_FOE_RIGHT_Y);
    lifebar_Paint(TEXTURE_ENEMY, LIFEBARART_apWound, 0, LIFEBARART_WOUND_W, LIFEBARART_WOUND_H, 0, AT_WOUND_Y);
    for (int i = 0; i < TEXTURE_COUNT; i++)
        s_apTexture[i] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[i]);
}

static int lifebar_GetScale(void)
{
    return SGL_GetScreenWidth() > NARROW ? SCALE : SCALE_NARROW;
}

static int lifebar_GetLeft(void)
{
    return SGL_GetScreenWidth() - FROM_RIGHT - ON_SCREEN(LIFEBARART_BARS_W, lifebar_GetScale());
}

void LIFEBAR_GetFreePlace(int *pnX, int *pnY)
{
    const int nScale = lifebar_GetScale();

    *pnX = lifebar_GetLeft() + ON_SCREEN(LIFEBARART_MANA_X - 3, nScale) / 2;
    *pnY = TOP + ON_SCREEN(LIFEBARART_BARS_H + LIFEBARART_MANA_Y - 3, nScale) / 2;
}

int LIFEBAR_GetBottom(void)
{
    return TOP + ON_SCREEN(LIFEBARART_BARS_H, lifebar_GetScale());
}

/* x, y: on the screen; the rest: in the picture, nFromW in pixels of the texture */
static void lifebar_DrawPart(int nTexture, int nScale, int x, int y, int nFromX, int nFromY, int nFromW, int h)
{
    const intptr_t nOld = GRPX_Scale;

    if (nFromW <= 0)
        return;
    GRPX_Scale = nScale;
    GRPX_DrawPartEx(s_apTexture[nTexture], x, y, nFromX * ZOOM, nFromY * ZOOM, nFromW, h * ZOOM, 0, 0, GRPX_ALIGN_LEFT, 1,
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
    const int     nScale = lifebar_GetScale(), x = lifebar_GetLeft(), y = TOP;
    const int64_t nLife = pChar->nLife, nMaxLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    const int64_t nMana = pChar->nMana, nMaxMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    const int nLifeX = x + ON_SCREEN(LIFEBARART_LIFE_X, nScale), nLifeY = y + ON_SCREEN(LIFEBARART_LIFE_Y, nScale);
    const int nManaX = x + ON_SCREEN(LIFEBARART_MANA_X, nScale), nManaY = y + ON_SCREEN(LIFEBARART_MANA_Y, nScale);

    lifebar_CreateTextures();
    lifebar_DrawPart(TEXTURE_HERO, nScale, x, y, 0, 0, LEFT_W * ZOOM, LIFEBARART_BARS_H);
    lifebar_DrawPart(TEXTURE_HERO, nScale, x + ON_SCREEN(RIGHT_X, nScale), y, 0, AT_RIGHT_Y, RIGHT_W * ZOOM,
                     LIFEBARART_BARS_H);
    lifebar_DrawPart(TEXTURE_HERO, nScale, nLifeX, nLifeY, 0, AT_LIFE_Y,
                     LIFEBAR_GetFill(nLife, nMaxLife, LIFEBARART_LIFE_W * ZOOM), LIFEBARART_LIFE_H);
    lifebar_DrawPart(TEXTURE_HERO, nScale, nManaX, nManaY, 0, AT_MANA_Y,
                     LIFEBAR_GetFill(nMana, nMaxMana, LIFEBARART_MANA_W * ZOOM), LIFEBARART_MANA_H);
    /* a quarter or less, as the red glow of the portrait: the heart beats */
    if (nLife > 0 && nMaxLife / nLife > 3 && g_nGlobalFrame % (2 * BLINK) < BLINK)
        lifebar_DrawPart(TEXTURE_HERO, nScale, x + ON_SCREEN(LIFEBARART_HEART_X, nScale),
                         y + ON_SCREEN(LIFEBARART_HEART_Y, nScale), AT_HEART_X, 0, LIFEBARART_HEART_W * ZOOM,
                         LIFEBARART_HEART_H);
    lifebar_DrawNumbers(nLife, nMaxLife, nLifeX + ON_SCREEN(LIFEBARART_LIFE_W, nScale) / 2,
                        nLifeY + ON_SCREEN(LIFEBARART_LIFE_H, nScale) / 2);
    lifebar_DrawNumbers(nMana, nMaxMana, nManaX + ON_SCREEN(LIFEBARART_MANA_W, nScale) / 2,
                        nManaY + ON_SCREEN(LIFEBARART_MANA_H, nScale) / 2);
}

void LIFEBAR_DrawEnemy(int64_t nLife, int64_t nMax, int nMidX, int y)
{
    const int x = nMidX - ON_SCREEN(LIFEBARART_FOE_W, SCALE_ENEMY) / 2;
    const int nFillX = x + ON_SCREEN(LIFEBARART_WOUND_X, SCALE_ENEMY), nFillY = y + ON_SCREEN(LIFEBARART_WOUND_Y, SCALE_ENEMY);
    const int nFill = LIFEBAR_GetFill(nLife, nMax, LIFEBARART_WOUND_ALL * ZOOM), nOnce = LIFEBARART_WOUND_W * ZOOM;

    if (nMax <= 0)
        return;
    lifebar_CreateTextures();
    lifebar_DrawPart(TEXTURE_ENEMY, SCALE_ENEMY, x, y, 0, 0, FOE_LEFT_W * ZOOM, LIFEBARART_FOE_H);
    lifebar_DrawPart(TEXTURE_ENEMY, SCALE_ENEMY, x + ON_SCREEN(FOE_RIGHT_X, SCALE_ENEMY), y, 0, AT_FOE_RIGHT_Y,
                     FOE_RIGHT_W * ZOOM, LIFEBARART_FOE_H);
    lifebar_DrawPart(TEXTURE_ENEMY, SCALE_ENEMY, nFillX, nFillY, 0, AT_WOUND_Y, nFill < nOnce ? nFill : nOnce,
                     LIFEBARART_WOUND_H);
    lifebar_DrawPart(TEXTURE_ENEMY, SCALE_ENEMY, nFillX + ON_SCREEN(LIFEBARART_WOUND_W, SCALE_ENEMY), nFillY, 0, AT_WOUND_Y,
                     nFill - nOnce, LIFEBARART_WOUND_H);
    lifebar_DrawNumbers(nLife, nMax, nFillX + ON_SCREEN(LIFEBARART_WOUND_ALL, SCALE_ENEMY) / 2,
                        nFillY + ON_SCREEN(LIFEBARART_WOUND_H, SCALE_ENEMY) / 2);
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
