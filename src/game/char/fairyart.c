/* fairyart.c - see fairyart.h. A round body, two white wings, a glow and a few sparks behind. */
#include "game/char/fairyart.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "game/char/fairy.h"

#define MID     FAIRYART_MID_X
#define TOP     7 /* of the wings */
#define WING_W  10
#define WING_H  13
#define BODY    9
#define WING_ALPHA 245

/* u edge, w feathers, v veins; the right wing, the left one is its mirror */
static const char *const s_apWing[3][WING_H] = {
    {"......uu..", ".....uwwu.", "....uwwvu.", "....uwvwu.", "...uwwvu..", "...uwvu...", "....uu....",
     "....uuu...", "....uwwu..", ".....uvu..", ".....uu...", "..........", ".........."},
    {"..........", "..........", "..........", ".....uuuu.", "...uuwwwwu", "...uwwvvwu", "....uwwwu.",
     "....uuuu..", "....uwwu..", ".....uvwu.", "......uu..", "..........", ".........."},
    {"..........", "..........", "..........", "..........", "..........", "...uuu....", "....uwwuu.",
     "....uwvwwu", "....uuwvwu", ".....uuwwu", ".....uwuu.", ".....uwu..", "......u..."},
};
static const uint8_t s_aWing[FAIRYART_FRAMES] = {0, 1, 2, 1};

/* D dark, M middle, L light, W white */
static const char *const s_apBody[BODY] = {"..MMMMM..", ".MLLLLMM.", "MLWWLLLMM", "MLWWLLLMM", "MLLLLLMMD",
                                           "MLLLLLMMD", "MMLLLMMMD", ".DMMMMDD.", "..DDDDD.."};

static const uint8_t s_aColor[FAIRY_COUNT][3][3] = { /* dark, middle, light */
    [FAIRY_BLUE] = {{24, 84, 176}, {64, 164, 240}, {176, 236, 255}},
    [FAIRY_GREEN] = {{28, 116, 52}, {88, 208, 88}, {214, 255, 184}},
    [FAIRY_GOLD] = {{176, 96, 16}, {248, 184, 48}, {255, 244, 176}},
    [FAIRY_PINK] = {{168, 36, 104}, {244, 104, 164}, {255, 206, 226}},
    [FAIRY_VIOLET] = {{88, 44, 168}, {160, 108, 244}, {226, 204, 255}},
    [FAIRY_RED] = {{156, 28, 24}, {244, 92, 60}, {255, 204, 164}},
};
static const uint8_t s_aWingColor[3][3] = {{168, 172, 182}, {255, 255, 255}, {214, 218, 226}};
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
    const double dRadius = 11 + nFrame % 2 * 0.6;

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
    static const uint8_t s_aSpark[3][3] = {{0, 15, 230}, {(uint8_t)-1, 18, 170}, {1, 20, 110}}; /* x, y, alpha */
    const uint8_t (*aColor)[3] = s_aColor[nFairy];

    memset(*p, 0, sizeof *p);
    fairyart_PaintGlow(p, aColor[1], nFrame);
    for (int y = 0; y < WING_H; y++) {
        for (int x = 0; x < WING_W; x++) {
            const char c = s_apWing[s_aWing[nFrame]][y][x];

            if (c != '.') {
                const uint8_t *pColor = s_aWingColor[c == 'u' ? 0 : c == 'w' ? 1 : 2];

                fairyart_Blend((*p)[TOP + y][MID + x], pColor, WING_ALPHA);
                fairyart_Blend((*p)[TOP + y][MID - x], pColor, WING_ALPHA);
            }
        }
    }
    for (int y = 0; y < BODY; y++) {
        for (int x = 0; x < BODY; x++) {
            const char c = s_apBody[y][x];

            if (c != '.') {
                fairyart_Set((*p)[FAIRYART_MID_Y - BODY / 2 + y][MID - BODY / 2 + x],
                             c == 'D' ? aColor[0] : c == 'M' ? aColor[1] : c == 'L' ? aColor[2] : s_aWhite, 255);
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        const int y = TOP + s_aSpark[i][1] + nFrame % 2;

        if ((i + nFrame) % 4 != 3) {
            fairyart_Set((*p)[y < FAIRYART_SIZE ? y : FAIRYART_SIZE - 1][MID + (int8_t)s_aSpark[i][0] + (i ? nFrame / 2 : 0)],
                         aColor[i < 2 ? 2 : 1], s_aSpark[i][2]);
        }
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
