/* teleportart.c - see teleportart.h. A bright circle with turning rune marks lies on the ground, a thin
 * ring floats around the hero, and at the end a pillar of light goes up.
 *
 * Drawn first with Codixel (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel); teleportart_Band
 * and teleportart_Random are from its core. */
#include "game/char/teleportart.h"

#include <math.h>
#include <string.h>

#define W    TELEPORTART_W
#define H    TELEPORTART_H
#define MID  TELEPORTART_MID_X
#define FEET TELEPORTART_MID_Y
#define FULL_TURN 6.283185307179586

#define FLAT         0.6 /* height of a circle on the ground / its width */
#define DISC_RADIUS  36
#define RING_RADIUS  43
#define RING_LIFT    28
#define RUNE_COUNT   15
#define RUNE_KINDS   3
#define RUNE_W       5
#define RUNE_H       6
#define MOTE_COUNT   16
#define STREAK_COUNT 9
#define DITHER_STRIP 0.45 /* two steps mix only in a thin strip */

typedef struct LIGHT {
    float v[H][W];
} LIGHT;

/* What one frame looks like. Sizes and strengths: 1 is full */
typedef struct LOOK {
    double dDisc;
    int    nRunes; /* that are lit */
    double dRing, dRingLight, dRingLift;
    double dGlow;
    int    bMotes;
    double dBeam, dBeamWidth; /* the width in pixels */
    double dFade;
} LOOK;

static const char *const s_apRune[RUNE_KINDS][RUNE_H] = {
    {"..#..", ".###.", "#.#.#", "..#..", ".#.#.", "#...#"},
    {"#..#.", "#.#..", "##..#", "#..#.", "#.#..", "#...."},
    {"..#..", ".#.#.", "#...#", ".#.#.", "..#..", "..#.."},
};

/* ---- light ----------------------------------------------------------------------------- */

static double teleportart_Clamp(double v)
{
    return v < 0 ? 0 : v > 1 ? 1 : v;
}

static double teleportart_EaseOut(double v)
{
    return 1 - pow(1 - teleportart_Clamp(v), 3);
}

/* Numbers from 0 to 1, always the same for a seed */
static double teleportart_Random(uint32_t *pnState)
{
    uint32_t t = *pnState += 0x6d2b79f5u;

    t = (t ^ t >> 15) * (t | 1);
    t ^= t + (t ^ t >> 7) * (t | 61);
    return (t ^ t >> 14) / 4294967296.0;
}

static int teleportart_IsInside(int x, int y)
{
    return x >= 0 && y >= 0 && x < W && y < H;
}

static void teleportart_Add(LIGHT *pLight, int x, int y, double v)
{
    if (teleportart_IsInside(x, y)) {
        pLight->v[y][x] = (float)(1 - (1 - (double)pLight->v[y][x]) * (1 - teleportart_Clamp(v)));
    }
}

static void teleportart_Max(LIGHT *pLight, int x, int y, double v)
{
    if (teleportart_IsInside(x, y) && v > (double)pLight->v[y][x]) {
        pLight->v[y][x] = (float)v;
    }
}

/* Pixels from a circle that lies on the ground, below 0 inside */
static double teleportart_Distance(double dx, double dy, double dRadius)
{
    const double a = dx / dRadius, b = dy / (dRadius * FLAT);
    const double q = hypot(a, b);

    return q < 1e-4 ? -dRadius * FLAT : (q - 1) * q / hypot(a / dRadius, b / (dRadius * FLAT));
}

static int teleportart_Band(double v, int x, int y)
{
    static const uint8_t s_aBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    const double f = v * (TELEPORTART_STEPS - 1);
    const int nStep = (int)f;
    const double dMore = teleportart_Clamp((f - nStep - 0.5) / DITHER_STRIP + 0.5);

    return nStep + ((s_aBayer[(y & 3) << 2 | (x & 3)] + 0.5) / 16 < dMore);
}

/* The pattern is the same on both sides */
static int teleportart_MirrorX(int x)
{
    return x < W / 2 ? x : W - 1 - x;
}

/* ---- the parts --------------------------------------------------------------------------- */

static void teleportart_DrawDisc(LIGHT *pBack, const LOOK *pLook, double dRadius, double dTurn)
{
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const double dx = x + 0.5 - MID, dy = y + 0.5 - FEET;
            const double d = teleportart_Distance(dx, dy, dRadius);
            const double dDown = dy / (dRadius * FLAT);
            const double q = hypot(dx / dRadius, dDown);
            double v;

            if (d > 7) {
                continue;
            }
            if (d > 0) { /* light on the ground around it */
                v = 0.42 * exp(-d / 2.4);
            } else {
                const double dRim = 1.6 + 2.6 * teleportart_Clamp(dDown * 0.5 + 0.5); /* thicker in front */
                const double dInner = fabs(teleportart_Distance(dx, dy, dRadius * 0.4));

                v = d > -dRim ? 1 : 0.8 * exp((d + dRim) / 3.4);
                v = fmax(v, 0.4 + 0.09 * sin(q * 9 - dTurn * FULL_TURN));
                v = fmax(v, dInner < 0.8 ? 0.86 : 0.62 * exp(-dInner / 3)); /* the small ring at the feet */
                v = fmax(v, 0.78 * pLook->dGlow * teleportart_Clamp(1.12 - q * 1.5));
            }
            teleportart_Add(pBack, x, y, v * pLook->dFade);
        }
    }
}

static int teleportart_IsRune(const char *const *ppRune, int x, int y)
{
    return x >= 0 && y >= 0 && x < RUNE_W && y < RUNE_H && ppRune[y][x] == '#';
}

static void teleportart_DrawRunes(LIGHT *pBack, const LOOK *pLook, double dRadius, double dTurn)
{
    for (int i = 0; i < pLook->nRunes; i++) {
        const double a = (i + dTurn * RUNE_KINDS) / RUNE_COUNT * FULL_TURN - FULL_TURN / 4;
        const int nLeft = (int)floor(MID + cos(a) * dRadius * 0.69 - 2.5 + 0.5);
        const int nTop = (int)floor(FEET + sin(a) * dRadius * 0.69 * FLAT - 3.5 + 0.5);
        const char *const *ppRune = s_apRune[i % RUNE_KINDS];

        for (int y = -1; y <= RUNE_H; y++) {
            for (int x = -1; x <= RUNE_W; x++) {
                if (teleportart_IsRune(ppRune, x, y)) {
                    teleportart_Max(pBack, nLeft + x, nTop + y, pLook->dFade * (y < 4 ? 1 : 0.86));
                } else if (teleportart_IsRune(ppRune, x, y - 1) || teleportart_IsRune(ppRune, x, y + 1) ||
                           teleportart_IsRune(ppRune, x - 1, y) || teleportart_IsRune(ppRune, x + 1, y)) {
                    teleportart_Add(pBack, nLeft + x, nTop + y, 0.16 * pLook->dFade);
                }
            }
        }
    }
}

/* Small lights that go up, each once in a loop */
static void teleportart_DrawMotes(LIGHT *pBack, LIGHT *pFront, const LOOK *pLook, double dRadius, double dTurn)
{
    for (int i = 0; i < MOTE_COUNT; i++) {
        uint32_t nState = (uint32_t)(i * 71 + 5);
        const double a = teleportart_Random(&nState) * FULL_TURN;
        const double r = dRadius * (0.45 + teleportart_Random(&nState) * 0.5);
        const double dPhase = fmod(dTurn + teleportart_Random(&nState), 1);
        const double dHeight = 22 + teleportart_Random(&nState) * 22;
        LIGHT *pLight = sin(a) > 0 ? pFront : pBack;
        const int x = (int)floor(MID + cos(a) * r);
        const int y = (int)floor(FEET + sin(a) * r * FLAT - dPhase * dHeight + 0.5);

        if (dPhase > 0.9) {
            continue;
        }
        teleportart_Max(pLight, x, y, (dPhase < 0.5 ? 0.97 : 0.97 - (dPhase - 0.5) * 1.4) * pLook->dFade);
        if (dPhase < 0.6) {
            teleportart_Max(pLight, x, y + 1, 0.5 * pLook->dFade);
        }
    }
}

static void teleportart_DrawBeam(LIGHT *pFront, const LOOK *pLook)
{
    const double w = pLook->dBeamWidth;

    for (int y = 0; y < H; y++) {
        const double dTop = teleportart_Clamp((y + 0.5) / 40);

        for (int x = 0; x < W; x++) {
            const double dx = x + 0.5 - MID;
            const double dSide = dx / (w + 5);
            const double d = fabs(dx) - w * (0.55 + 0.45 * sqrt(dTop)); /* narrower at the top */
            double v;

            if (y + 0.5 - FEET > sqrt(fmax(0, 1 - dSide * dSide)) * (w + 5) * FLAT) {
                continue;
            }
            v = d < 0 ? 0.76 + 0.24 * exp(-(dx * dx) / (w * 0.75 * (w * 0.75))) : 0.62 * exp(-d / 2.6);
            teleportart_Add(pFront, x, y, v * pLook->dBeam * pow(dTop, 0.8));
        }
    }
}

static void teleportart_DrawStreaks(LIGHT *pFront, const LOOK *pLook, double dTurn)
{
    for (int i = 0; i < STREAK_COUNT; i++) {
        uint32_t nState = (uint32_t)(i * 37 + 3);
        const int nSide = i % 2 ? 1 : -1;
        const int x = (int)floor(MID + nSide * (pLook->dBeamWidth + 2 + teleportart_Random(&nState) * 9));
        const double y = FEET + 6 - fmod(dTurn * 5 + teleportart_Random(&nState), 1) * 78;
        const double dLength = 5 + teleportart_Random(&nState) * 8;

        for (int k = 0; k < dLength; k++) {
            teleportart_Max(pFront, x, (int)floor(y + k + 0.5), (0.97 - k / dLength * 0.6) * pLook->dBeam);
        }
    }
}

/* The far half is behind the hero, the near one in front */
static void teleportart_DrawRing(LIGHT *pBack, LIGHT *pFront, const LOOK *pLook)
{
    const double k = pLook->dRingLight * pLook->dFade;

    for (int y = 0; y < H; y++) {
        const double dy = y + 0.5 - FEET + pLook->dRingLift;
        LIGHT *pLight = dy > 0 ? pFront : pBack;

        for (int x = 0; x < W; x++) {
            const double d = teleportart_Distance(x + 0.5 - MID, dy, RING_RADIUS * pLook->dRing);

            if (d > 6 || d < -7) {
                continue;
            }
            if (d >= -1 && d < 1) {
                teleportart_Max(pLight, x, y, ((teleportart_MirrorX(x) + y) & 1 ? 0.97 : 0.76) * k);
            } else {
                teleportart_Add(pLight, x, y, 0.36 * exp(d > 0 ? -d / 2 : (d + 1) / 2) * k);
            }
        }
    }
}

/* ---- the frames -------------------------------------------------------------------------- */

/* Returns where in the loop the frame is */
static int teleportart_GetLook(int nFrame, LOOK *pLook)
{
    /* the ring falls, the light grows, is full, and gets thin */
    static const float s_aBeam[TELEPORTART_END] = {0, .35f, .7f, 1, 1, 1, .95f, .85f, .7f, .5f, .25f, 0};
    static const float s_aWidth[TELEPORTART_END] = {0, 3, 8, 14, 17, 16, 13, 9, 6, 3, 1.5f, 0};
    static const float s_aRing[TELEPORTART_END] = {1, 1, .97f, .92f, .86f, .78f, .66f, .5f, .32f, .15f, 0, 0};
    static const float s_aDisc[TELEPORTART_END] = {1, 1, 1, 1.03f, 1.05f, 1.03f, 1, .97f, .92f, .86f, .8f, .7f};
    static const float s_aFade[TELEPORTART_END] = {1, 1, 1, 1, 1, 1, .92f, .8f, .64f, .46f, .28f, .12f};
    int i = nFrame;

    *pLook = (LOOK){.dDisc = 1, .nRunes = RUNE_COUNT, .dRing = 1, .dRingLight = 1, .dRingLift = RING_LIFT,
                    .dGlow = 1, .bMotes = 1, .dFade = 1};
    if (i < TELEPORTART_OPEN) {
        const double u = (i + 1) / (double)TELEPORTART_OPEN;
        const double dRise = teleportart_EaseOut((u - 0.4) / 0.6);

        pLook->dDisc = teleportart_EaseOut(u * 1.5);
        pLook->nRunes = (int)floor(teleportart_Clamp((u - 0.35) / 0.6) * RUNE_COUNT + 0.5);
        pLook->dRing = u < 0.45 ? 0 : 0.84 + 0.16 * dRise;
        pLook->dRingLight = teleportart_Clamp((u - 0.3) * 2.2);
        pLook->dRingLift = RING_LIFT * dRise;
        pLook->dGlow = u;
        pLook->bMotes = u > 0.7;
        pLook->dFade = teleportart_Clamp(0.35 + u);
        return i - TELEPORTART_OPEN + TELEPORTART_LOOP;
    }
    i -= TELEPORTART_OPEN;
    if (i < TELEPORTART_LOOP) {
        pLook->dRingLift += 1.5 * sin(i / (double)TELEPORTART_LOOP * FULL_TURN);
        return i;
    }
    i -= TELEPORTART_LOOP;
    pLook->dDisc = s_aDisc[i];
    pLook->dRing = s_aRing[i];
    pLook->dRingLift += i * 2.2;
    pLook->dBeam = s_aBeam[i];
    pLook->dBeamWidth = s_aWidth[i];
    pLook->dFade = s_aFade[i];
    return i;
}

static void teleportart_Finish(TELEPORTPICTURE *pPicture, const LIGHT *pLight)
{
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            (*pPicture)[y][x] = (uint8_t)teleportart_Band(fmin((double)pLight->v[y][x], 0.999), teleportart_MirrorX(x), y);
        }
    }
}

static void teleportart_Paint(TELEPORTPICTURE *pBackPicture, TELEPORTPICTURE *pFrontPicture, int nFrame)
{
    static LIGHT s_Back, s_Front;
    LOOK look;
    const double dTurn = teleportart_GetLook(nFrame, &look) / (double)TELEPORTART_LOOP;
    const double dRadius = DISC_RADIUS * look.dDisc;

    memset(&s_Back, 0, sizeof s_Back);
    memset(&s_Front, 0, sizeof s_Front);
    teleportart_DrawDisc(&s_Back, &look, dRadius, dTurn);
    teleportart_DrawRunes(&s_Back, &look, dRadius, dTurn);
    if (look.bMotes) {
        teleportart_DrawMotes(&s_Back, &s_Front, &look, dRadius, dTurn);
    }
    if (look.dBeam > 0) {
        teleportart_DrawBeam(&s_Front, &look);
    }
    if (look.dBeam > 0.2) {
        teleportart_DrawStreaks(&s_Front, &look, dTurn);
    }
    if (look.dRing > 0.05) {
        teleportart_DrawRing(&s_Back, &s_Front, &look);
    }
    teleportart_Finish(pBackPicture, &s_Back);
    teleportart_Finish(pFrontPicture, &s_Front);
}

const TELEPORTPICTURE *TELEPORTART_Get(int nFrame, int bFront)
{
    static TELEPORTPICTURE s_aPicture[TELEPORTART_FRAMES][2];
    static uint8_t s_abPainted[TELEPORTART_FRAMES];

    if (!s_abPainted[nFrame]) {
        s_abPainted[nFrame] = 1;
        teleportart_Paint(&s_aPicture[nFrame][0], &s_aPicture[nFrame][1], nFrame);
    }
    return &s_aPicture[nFrame][bFront != 0];
}

const uint8_t *TELEPORTART_GetColor(int nColor, int nStep)
{
    static const uint8_t s_aColor[TELEPORTART_COLOR_COUNT][TELEPORTART_STEPS][4] = {
        [TELEPORTART_BLUE] = {{0, 0, 0, 0}, {22, 48, 150, 36}, {22, 48, 150, 66}, {32, 84, 210, 102},
                              {56, 132, 246, 143}, {112, 188, 255, 189}, {186, 230, 255, 235}, {244, 253, 255, 255}},
        [TELEPORTART_YELLOW] = {{0, 0, 0, 0}, {152, 92, 12, 36}, {152, 92, 12, 66}, {204, 136, 20, 102},
                                {236, 164, 34, 143}, {255, 206, 76, 189}, {255, 236, 150, 235}, {255, 253, 226, 255}},
    };

    return s_aColor[nColor][nStep];
}
