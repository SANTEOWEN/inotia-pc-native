/* fairyart.c - see fairyart.h. A small ball of light with a pale middle, four white
 * wings, a glow and a few sparks below. The upper wings are uneven: the long one is on the right. */
#include "game/char/fairyart.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "game/char/fairy.h"

#define MID     FAIRYART_MID_X
#define LEFT    (MID - 10) /* of the wings */
#define TOP     (FAIRYART_MID_Y - 11)
#define WING_W  21
#define WING_H  19
#define BODY    7
#define SPARKS  5
#define WING_ALPHA 245

/* u shadow, w feathers, v edge */
static const char *const s_apWing[3][WING_H] = {
    {".....................", "........v............", "........wv...........", "........ww.......vv..",
     "........wwv.....vwwv.", "........wwv....vwwwu.", "........vwwv..vwwwu..", ".........wwv.vwwwu...",
     ".........uwvvwwwu....", "............wwuu.....", ".....................", ".....................",
     "......v..............", "....vwww.............", "....wwuu....wv.......", "....uu......wwv......",
     "............uwv......", ".............uu......", "....................."},
    {".....................", "......v..............", "......wv.............", "......wwv............",
     "......wwv............", "......vwwv...........", ".......wwv...........", ".......uwwv......vww.",
     "........uwv...vwwwwv.", ".........v..vwwwwwu..", "...........vwwwwuu...", "............wuu......",
     ".....................", "....vwww.............", "....wwwu.............", "....vuu.....wv.......",
     "............wwv......", "............uwv......", ".............u......."},
    {".....................", ".....................", ".....................", ".....................",
     ".....................", ".....................", "...vv................", "...wwwv..............",
     "...uwwwwv............", "....uwwwwv...........", "......uuwww..........", "............vvvwwwv..",
     "............vwwwwwwwv", "............uuwwwwwu.", "......vw.......uuu...", ".....vwww............",
     ".....wwu...vw........", ".....uu....www.......", "...........uww......."},
};
static const uint8_t s_aWing[FAIRYART_FRAMES] = {0, 1, 2, 1};

/* R rim, between dark and middle; M middle, L light, W white */
static const char *const s_apBody[BODY] = {"..RRR..", ".RMMMR.", "RMLLLMR", "RMLWLMR", "RMLLLMR", ".RMMMR.", "..RRR.."};

static const uint8_t s_aColor[FAIRY_COUNT][3][3] = { /* dark, middle, light */
    [FAIRY_BLUE] = {{24, 84, 176}, {64, 164, 240}, {176, 236, 255}},
    [FAIRY_GREEN] = {{28, 116, 52}, {88, 208, 88}, {214, 255, 184}},
    [FAIRY_GOLD] = {{176, 96, 16}, {248, 184, 48}, {255, 244, 176}},
    [FAIRY_PINK] = {{168, 36, 104}, {244, 104, 164}, {255, 206, 226}},
    [FAIRY_VIOLET] = {{88, 44, 168}, {160, 108, 244}, {226, 204, 255}},
    [FAIRY_RED] = {{156, 28, 24}, {244, 92, 60}, {255, 204, 164}},
};
static const uint8_t s_aWingColor[3][3] = {{150, 156, 172}, {255, 255, 255}, {214, 218, 226}};
static const uint8_t s_aWhite[3] = {255, 255, 255};

static FAIRYPICTURE s_aPicture[FAIRY_COUNT][FAIRYART_FRAMES];
static uint8_t s_abPainted[FAIRY_COUNT][FAIRYART_FRAMES];

static void fairyart_Set(uint8_t *pPixel, const uint8_t *pColor, int nAlpha)
{
    memcpy(pPixel, pColor, 3);
    pPixel[3] = (uint8_t)nAlpha;
}

/* Over what is there */
static void fairyart_Blend(uint8_t *pPixel, const uint8_t *pColor, int nAlpha)
{
    const int nUnder = pPixel[3] * (255 - nAlpha) / 255;

    if (nAlpha == 255 || pPixel[3] == 0) {
        fairyart_Set(pPixel, pColor, nAlpha);
        return;
    }
    for (int i = 0; i < 3; i++) {
        pPixel[i] = (uint8_t)((pColor[i] * nAlpha + pPixel[i] * nUnder) / (nAlpha + nUnder));
    }
    pPixel[3] = (uint8_t)(nAlpha + nUnder);
}

static void fairyart_PaintGlow(FAIRYPICTURE *p, const uint8_t *pColor, int nFrame)
{
    const double dRadius = 9.5 + nFrame % 2 * 0.6;

    for (int y = 0; y < FAIRYART_SIZE; y++) {
        for (int x = 0; x < FAIRYART_SIZE; x++) {
            const double d = 1 - sqrt((x - MID) * (x - MID) + (y - FAIRYART_MID_Y) * (y - FAIRYART_MID_Y)) / dRadius;

            if (d > 0) {
                fairyart_Set((*p)[y][x], pColor, (int)(170 * pow(d, 1.25)));
            }
        }
    }
}

static void fairyart_Paint(FAIRYPICTURE *p, int nFairy, int nFrame)
{
    /* x, y from the middle; color; alpha. The first two make one larger spark. */
    static const struct {
        int8_t nX, nY;
        uint8_t nColor, nAlpha;
    } s_aSpark[SPARKS] = {{-4, 6, 2, 235}, {-3, 6, 1, 215}, {-2, 8, 1, 170}, {2, 7, 2, 220}, {3, 9, 1, 150}};
    const uint8_t (*aColor)[3] = s_aColor[nFairy];
    uint8_t aRim[3];

    for (int i = 0; i < 3; i++) {
        aRim[i] = (uint8_t)((aColor[0][i] * 3 + aColor[1][i] * 2) / 5);
    }
    memset(*p, 0, sizeof *p);
    fairyart_PaintGlow(p, aColor[1], nFrame);
    for (int y = 0; y < WING_H; y++) {
        for (int x = 0; x < WING_W; x++) {
            const char c = s_apWing[s_aWing[nFrame]][y][x];

            if (c != '.') {
                const uint8_t *pColor = s_aWingColor[c == 'u' ? 0 : c == 'w' ? 1 : 2];

                fairyart_Blend((*p)[TOP + y][LEFT + x], pColor, WING_ALPHA);
            }
        }
    }
    for (int y = 0; y < BODY; y++) {
        for (int x = 0; x < BODY; x++) {
            const char c = s_apBody[y][x];

            if (c != '.') {
                fairyart_Set((*p)[FAIRYART_MID_Y - BODY / 2 + y][MID - BODY / 2 + x],
                             c == 'R' ? aRim : c == 'M' ? aColor[1] : c == 'L' ? aColor[2] : s_aWhite, 255);
            }
        }
    }
    for (int i = 0; i < SPARKS; i++) {
        const int nAlpha = (i + nFrame) % 4 == 3 ? s_aSpark[i].nAlpha / 2 : s_aSpark[i].nAlpha; /* they twinkle */

        fairyart_Set((*p)[FAIRYART_MID_Y + s_aSpark[i].nY + nFrame % 2][MID + s_aSpark[i].nX],
                     aColor[s_aSpark[i].nColor], nAlpha);
    }
}

const FAIRYPICTURE *FAIRYART_Get(int nFairy, int nFrame)
{
    FAIRYPICTURE *p = &s_aPicture[nFairy][nFrame];

    if (!s_abPainted[nFairy][nFrame]) {
        fairyart_Paint(p, nFairy, nFrame);
        s_abPainted[nFairy][nFrame] = 1;
    }
    return p;
}
