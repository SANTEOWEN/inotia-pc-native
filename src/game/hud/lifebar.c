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
#define FROM_RIGHT   92  /* for the portraits */
#define TOP          2
#define MANA_DOWN    16  /* from the life bar to that of the mana, in pixels of the picture */
#define MANA_LEFT    3   /* out of the way of the round portrait */
#define LEAST        3   /* seen of what is almost gone */
#define NARROW       1040 /* a screen this wide or less has no place for the larger ones beside the target */

/* Percent: the size of a bar */
#define SCALE        50
#define SCALE_NARROW 36
#define SCALE_ENEMY  50
/* Pixels of the screen for n of the picture */
#define ON_SCREEN(n, scale) (((n) * ZOOM * (scale) + 50) / 100)

/* The pictures are wider than the texture: the right half of each lies below the left one. They
 * share a column, or the filter of the texture would show a line between them. */
#define HALF(w) ((w) / 2 + 1)
/* Places in the texture, in pixels of the picture */
#define AT_RIGHT_Y      (LIFEBARART_LIFE_FRAME_H + 1)
#define AT_FILL_Y       (2 * AT_RIGHT_Y)
#define AT_FILL_RIGHT_Y (AT_FILL_Y + LIFEBARART_LIFE_FILL_H + 1)
#define AT_HEART_X      (HALF(LIFEBARART_LIFE_FILL_W) + 2)

typedef struct BARPICTURE {
    const char *const *apFrame, *const *apFill;
    int nFrameW, nFrameH;
    int nFillX, nFillY, nFillW, nFillH;
    unsigned nTip; /* 0xRRGGBB: where what is left ends */
} BARPICTURE;

enum { BAR_LIFE, BAR_MANA, BAR_ENEMY, BAR_COUNT };

static const BARPICTURE s_aBar[BAR_COUNT] = {
    [BAR_LIFE] = { LIFEBARART_apLifeFrame, LIFEBARART_apLifeFill, LIFEBARART_LIFE_FRAME_W, LIFEBARART_LIFE_FRAME_H,
                   LIFEBARART_LIFE_X, LIFEBARART_LIFE_Y, LIFEBARART_LIFE_FILL_W, LIFEBARART_LIFE_FILL_H, 0xffb49a },
    [BAR_MANA] = { LIFEBARART_apManaFrame, LIFEBARART_apManaFill, LIFEBARART_MANA_FRAME_W, LIFEBARART_MANA_FRAME_H,
                   LIFEBARART_MANA_X, LIFEBARART_MANA_Y, LIFEBARART_MANA_FILL_W, LIFEBARART_MANA_FILL_H, 0xc4ecff },
    [BAR_ENEMY] = { LIFEBARART_apFoeFrame, LIFEBARART_apFoeFill, LIFEBARART_FOE_FRAME_W, LIFEBARART_FOE_FRAME_H,
                    LIFEBARART_FOE_X, LIFEBARART_FOE_Y, LIFEBARART_FOE_FILL_W, LIFEBARART_FOE_FILL_H, 0xffb49a },
};

/* The textures take their pixels from here again after a pause */
static uint8_t      s_aPixel[BAR_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[BAR_COUNT];

static int lifebar_GetColor(char c)
{
    if (c <= '9')
        return c - '0';
    return c >= 'a' ? c - 'a' + 10 : c - 'A' + 36;
}

static void lifebar_Paint(int nBar, const char *const *apRow, int nFromX, int w, int h, int nToX, int nToY)
{
    for (int y = 0; y < h * ZOOM; y++) {
        for (int x = 0; x < w * ZOOM; x++) {
            const char c = apRow[y / ZOOM][nFromX + x / ZOOM];
            uint8_t   *pPixel = s_aPixel[nBar][nToY * ZOOM + y][nToX * ZOOM + x];
            unsigned   nRGB;

            if (c == '.')
                continue;
            nRGB = LIFEBARART_aColor[lifebar_GetColor(c)];
            pPixel[0] = (uint8_t)(nRGB >> 16);
            pPixel[1] = (uint8_t)(nRGB >> 8);
            pPixel[2] = (uint8_t)nRGB;
            pPixel[3] = 0xff;
        }
    }
}

/* Both halves, the right one below the left one */
static void lifebar_PaintHalves(int nBar, const char *const *apRow, int w, int h, int nToY, int nToRightY)
{
    lifebar_Paint(nBar, apRow, 0, HALF(w), h, 0, nToY);
    lifebar_Paint(nBar, apRow, HALF(w) - 1, w - HALF(w) + 1, h, 0, nToRightY);
}

static void lifebar_CreateTextures(void)
{
    if (s_apTexture[0] != NULL)
        return;
    for (int i = 0; i < BAR_COUNT; i++) {
        const BARPICTURE *p = &s_aBar[i];

        lifebar_PaintHalves(i, p->apFrame, p->nFrameW, p->nFrameH, 0, AT_RIGHT_Y);
        lifebar_PaintHalves(i, p->apFill, p->nFillW, p->nFillH, AT_FILL_Y, AT_FILL_RIGHT_Y);
    }
    lifebar_Paint(BAR_LIFE, LIFEBARART_apHeart, 0, LIFEBARART_HEART_W, LIFEBARART_HEART_H, AT_HEART_X, AT_FILL_Y);
    for (int i = 0; i < BAR_COUNT; i++)
        s_apTexture[i] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[i]);
}

static int lifebar_GetScale(void)
{
    return SGL_GetScreenWidth() > NARROW ? SCALE : SCALE_NARROW;
}

/* The right ends of both bars, and the left one of the mana */
static int lifebar_GetRight(void)
{
    return SGL_GetScreenWidth() - FROM_RIGHT;
}

static int lifebar_GetManaLeft(void)
{
    return lifebar_GetRight() - ON_SCREEN(LIFEBARART_MANA_FRAME_W + MANA_LEFT, lifebar_GetScale());
}

void LIFEBAR_GetFreePlace(int *pnX, int *pnY)
{
    const int nScale = lifebar_GetScale();

    *pnX = lifebar_GetManaLeft() - ON_SCREEN(20, nScale);
    *pnY = TOP + ON_SCREEN(MANA_DOWN + LIFEBARART_MANA_FRAME_H / 2 + 1, nScale);
}

int LIFEBAR_GetBottom(void)
{
    return TOP + ON_SCREEN(MANA_DOWN + LIFEBARART_MANA_FRAME_H, lifebar_GetScale());
}

/* x, y: on the screen; the rest: in the picture, nFromW in pixels of the texture */
static void lifebar_DrawPart(int nBar, int nScale, int x, int y, int nFromX, int nFromY, int nFromW, int h)
{
    const intptr_t nOld = GRPX_Scale;

    if (nFromW <= 0)
        return;
    GRPX_Scale = nScale;
    GRPX_DrawPartEx(s_apTexture[nBar], x, y, nFromX * ZOOM, nFromY * ZOOM, nFromW, h * ZOOM, 0, 0, GRPX_ALIGN_LEFT, 1,
                    0); /* not see-through */
    GRPX_Scale = nOld;
}

/* nFromW pixels of the texture, from the left, of a picture that lies there in halves */
static void lifebar_DrawHalves(int nBar, int nScale, int x, int y, int w, int h, int nFromY, int nFromRightY, int nFromW)
{
    const int nRightX = HALF(w) - 1;

    lifebar_DrawPart(nBar, nScale, x, y, 0, nFromY, nFromW < HALF(w) * ZOOM ? nFromW : HALF(w) * ZOOM, h);
    lifebar_DrawPart(nBar, nScale, x + ON_SCREEN(nRightX, nScale), y, 0, nFromRightY, nFromW - nRightX * ZOOM, h);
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

static void lifebar_FillRect(int x, int y, int w, int h, unsigned nRGB)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16, nRGB >> 8 & 0xff, nRGB & 0xff, 100);
}

/* A bar with its numbers; x, y: the upper left corner of the frame */
static void lifebar_DrawBar(int nBar, int nScale, int64_t nValue, int64_t nMax, int x, int y)
{
    const BARPICTURE *p = &s_aBar[nBar];
    const int nFillX = x + ON_SCREEN(p->nFillX, nScale), nFillY = y + ON_SCREEN(p->nFillY, nScale);
    const int nFill = LIFEBAR_GetFill(nValue, nMax, p->nFillW * ZOOM);

    lifebar_CreateTextures();
    lifebar_DrawHalves(nBar, nScale, x, y, p->nFrameW, p->nFrameH, 0, AT_RIGHT_Y, p->nFrameW * ZOOM);
    lifebar_DrawHalves(nBar, nScale, nFillX, nFillY, p->nFillW, p->nFillH, AT_FILL_Y, AT_FILL_RIGHT_Y, nFill);
    if (nFill > 0 && nFill < p->nFillW * ZOOM)
        lifebar_FillRect(nFillX + nFill * nScale / 100, nFillY, ON_SCREEN(1, nScale), ON_SCREEN(p->nFillH, nScale),
                         p->nTip);
    lifebar_DrawNumbers(nValue, nMax, nFillX + ON_SCREEN(p->nFillW, nScale) / 2, nFillY + ON_SCREEN(p->nFillH, nScale) / 2);
}

void LIFEBAR_Draw(CHAR *pChar)
{
    const int     nScale = lifebar_GetScale();
    const int     x = lifebar_GetRight() - ON_SCREEN(LIFEBARART_LIFE_FRAME_W, nScale);
    const int64_t nLife = pChar->nLife, nMaxLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);

    lifebar_DrawBar(BAR_MANA, nScale, pChar->nMana, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP), lifebar_GetManaLeft(),
                    TOP + ON_SCREEN(MANA_DOWN, nScale));
    lifebar_DrawBar(BAR_LIFE, nScale, nLife, nMaxLife, x, TOP);
    /* a quarter or less, as the red glow of the portrait: the heart beats */
    if (nLife > 0 && nMaxLife / nLife > 3 && g_nGlobalFrame % (2 * BLINK) < BLINK)
        lifebar_DrawPart(BAR_LIFE, nScale, x + ON_SCREEN(LIFEBARART_HEART_X, nScale),
                         TOP + ON_SCREEN(LIFEBARART_HEART_Y, nScale), AT_HEART_X, AT_FILL_Y, LIFEBARART_HEART_W * ZOOM,
                         LIFEBARART_HEART_H);
}

void LIFEBAR_DrawEnemy(int64_t nLife, int64_t nMax, int nMidX, int y)
{
    if (nMax <= 0)
        return;
    /* the middle of the bar, not that of the frame: the crown is below the name */
    lifebar_DrawBar(BAR_ENEMY, SCALE_ENEMY, nLife, nMax,
                    nMidX - ON_SCREEN(2 * LIFEBARART_FOE_X + LIFEBARART_FOE_FILL_W, SCALE_ENEMY) / 2, y);
}

void LIFEBAR_DrawSmall(LIFEBARCOLOR nColor, int64_t nValue, int64_t nMax, int x, int y, int w, int h)
{
    static const struct {
        unsigned nLight, nMiddle, nDark, nEmpty;
    } s_aColor[LIFEBAR_COLORS] = {{0xee7a5e, 0xc42c38, 0x86122c, 0x241019},
                                  {0x8ccdf4, 0x2f7cdc, 0x1b49a8, 0x101a2c},
                                  {0xffe48a, 0xe0a030, 0x9a5c1c, 0x221a14}};
    const int nFill = LIFEBAR_GetFill(nValue, nMax, w);
    const int nEdge = h >= 8 ? 2 : 1;

    lifebar_FillRect(x, y, w, h, s_aColor[nColor].nEmpty);
    if (nFill == 0)
        return;
    lifebar_FillRect(x, y, nFill, h, s_aColor[nColor].nMiddle);
    lifebar_FillRect(x, y, nFill, nEdge, s_aColor[nColor].nLight);
    lifebar_FillRect(x, y + h - nEdge, nFill, nEdge, s_aColor[nColor].nDark);
}
