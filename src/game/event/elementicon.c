/* elementicon.c - see elementart.h: textures of the signs, and of the wheel that the talents of an element lie on. */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "game/char/element.h"
#include "game/char/weaponfxart.h"
#include "game/event/elementart.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/math.h"

#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define PITCH        (ELEMENTICON_SIZE + 3)
#define MARGIN       1
#define COLUMNS      5
_Static_assert(ELEMENT_COUNT == ELEMENTSIGN_TALENTS && ELEMENTKIND_COUNT == ELEMENTSIGN_TALK - ELEMENTSIGN_TALENTS, "signs");
_Static_assert(ELEMENT_TALENTS <= COLUMNS * COLUMNS && MARGIN + COLUMNS * PITCH <= TEXTURE_SIZE, "sheet");

enum { SHEET_ELEMENTS, SHEET_TALENTS, SHEET_GREY, SHEET_SIGNS, SHEET_COUNT };

/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[SHEET_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[SHEET_COUNT];
static int s_nTalentsOf = -1;

const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel)
{
    static const uint8_t s_aLine[3] = {12, 8, 12};

    return nPixel < ELEMENTART_LINE    ? WEAPONFXART_aColor[nElement + 1][nPixel - 1]
           : nPixel == ELEMENTART_LINE ? s_aLine
                                       : ELEMENTART_aMetal[nPixel - ELEMENTART_METAL];
}

static void elementicon_Put(uint8_t *pTo, int r, int g, int b)
{
    pTo[0] = (uint8_t)MATH_Min(MATH_Max(r, 0), 255);
    pTo[1] = (uint8_t)MATH_Min(MATH_Max(g, 0), 255);
    pTo[2] = (uint8_t)MATH_Min(MATH_Max(b, 0), 255);
    pTo[3] = 255;
}

/* A sign on a dark ground with rays in the colours of the element, as the skills of the original have it */
static void elementicon_Paint(int nSheet, int nCell, int nElement, int nSign)
{
    const int nLeft = MARGIN + nCell % COLUMNS * PITCH, nTop = MARGIN + nCell / COLUMNS * PITCH;
    const uint8_t *pGround = WEAPONFXART_aColor[nElement + 1][1];

    for (int i = 0; i < ELEMENTICON_SIZE * ELEMENTICON_SIZE; i++) {
        const int x = i % ELEMENTICON_SIZE / 2, y = i / ELEMENTICON_SIZE / 2;
        const int nPixel = ELEMENTART_aSign[nSign][y][x];
        uint8_t *pTo = s_aPixel[nSheet][nTop + i / ELEMENTICON_SIZE][nLeft + i % ELEMENTICON_SIZE];
        uint8_t aColor[3];

        if (nPixel != 0) {
            memcpy(aColor, ELEMENTART_GetColor(nElement, nPixel), 3);
        } else {
            const float dx = (float)x - 11.5f, dy = (float)y - 11.5f, fNear = 1.0f - sqrtf(dx * dx + dy * dy) / 17.0f;
            const float fLight = fNear * (0.62f + 0.08f * (1.0f + cosf(atan2f(dy, dx) * 10.0f)));

            for (int k = 0; k < 3; k++) {
                aColor[k] = (uint8_t)(8.0f + (float)pGround[k] * 0.85f * fLight);
            }
        }
        if (nSheet == SHEET_GREY) {
            const int nGrey = (aColor[0] * 3 + aColor[1] * 5 + aColor[2] * 2) * 5 / 80 + 14;

            elementicon_Put(pTo, nGrey, nGrey, nGrey);
        } else {
            elementicon_Put(pTo, aColor[0], aColor[1], aColor[2]);
        }
    }
}

static void elementicon_Draw(int nSheet, int nCell, int x, int y, int nAlpha)
{
    if (s_apTexture[nSheet] != NULL) {
        GRPX_DrawPartEx(s_apTexture[nSheet], x, y, MARGIN + nCell % COLUMNS * PITCH, MARGIN + nCell / COLUMNS * PITCH,
                        ELEMENTICON_SIZE, ELEMENTICON_SIZE, 0, 0, GRPX_ALIGN_LEFT, 1, nAlpha);
    }
}

void ELEMENTICON_DrawElement(int nElement, int x, int y, int nAlpha)
{
    static int s_bTried;

    if (!s_bTried) {
        s_bTried = 1;
        for (int i = 0; i < ELEMENT_COUNT; i++) {
            elementicon_Paint(SHEET_ELEMENTS, i, i, i);
        }
        s_apTexture[SHEET_ELEMENTS] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[SHEET_ELEMENTS]);
    }
    elementicon_Draw(SHEET_ELEMENTS, nElement, x, y, nAlpha);
}

#define RING     72
#define RING_TOP (TEXTURE_SIZE - RING - 1) /* in the sheet of the signs */
_Static_assert(MARGIN + (ELEMENT_COUNT + COLUMNS) / COLUMNS * PITCH <= RING_TOP, "ring");

/* Dark, with the gold of the wheel around it */
static void elementicon_PaintRing(void)
{
    for (int i = 0; i < RING * RING; i++) {
        const int nX = i % RING, nY = i / RING;
        const float dx = (float)(nX / 2) + 0.5f - RING / 4.0f, dy = (float)(nY / 2) + 0.5f - RING / 4.0f;
        const float r = sqrtf(dx * dx + dy * dy), f = 0.9f - (dx + dy) / (float)RING;
        uint8_t *pTo = s_aPixel[SHEET_SIGNS][RING_TOP + nY][MARGIN + nX];

        if (r < RING / 4.0f - 1.2f) {
            elementicon_Put(pTo, 58 - (int)r * 2, 44 - (int)r * 2, 38 - (int)r);
        } else if (r < RING / 4.0f) {
            elementicon_Put(pTo, (int)(226.0f * f), (int)(178.0f * f), (int)(104.0f * f));
        }
    }
}

static void elementicon_PrepareSigns(void)
{
    static int s_bTried;

    if (s_bTried) {
        return;
    }
    s_bTried = 1;
    for (int i = 0; i <= ELEMENT_COUNT; i++) {
        const int nLeft = MARGIN + i % COLUMNS * PITCH, nTop = MARGIN + i / COLUMNS * PITCH;
        const int nSign = i < ELEMENT_COUNT ? i : ELEMENTSIGN_TALK;

        for (int k = 0; k < ELEMENTICON_SIZE * ELEMENTICON_SIZE; k++) {
            const int x = k % ELEMENTICON_SIZE, y = k / ELEMENTICON_SIZE, nPixel = ELEMENTART_aSign[nSign][y / 2][x / 2];
            const uint8_t *pRGB = nPixel != 0 ? ELEMENTART_GetColor(i % ELEMENT_COUNT, nPixel) : NULL;

            if (pRGB != NULL) {
                elementicon_Put(s_aPixel[SHEET_SIGNS][nTop + y][nLeft + x], pRGB[0], pRGB[1], pRGB[2]);
            }
        }
    }
    elementicon_PaintRing();
    s_apTexture[SHEET_SIGNS] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[SHEET_SIGNS]);
}

void ELEMENTICON_DrawSign(int nSign, int nMidX, int nMidY)
{
    elementicon_PrepareSigns();
    elementicon_Draw(SHEET_SIGNS, nSign, nMidX - ELEMENTICON_SIZE / 2, nMidY - ELEMENTICON_SIZE / 2, 0);
}

void ELEMENTICON_DrawRing(int nMidX, int nMidY)
{
    elementicon_PrepareSigns();
    if (s_apTexture[SHEET_SIGNS] != NULL) {
        GRPX_DrawPartEx(s_apTexture[SHEET_SIGNS], nMidX - RING / 2, nMidY - RING / 2, MARGIN, RING_TOP, RING, RING, 0, 0,
                        GRPX_ALIGN_LEFT, 1, 0);
    }
}

/* Makes the texture, or puts its changed pixels into it */
static void elementicon_Upload(SGL_Texture **ppTexture, void *pPixels)
{
    if (*ppTexture == NULL) {
        *ppTexture = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, pPixels);
    } else {
        SGL_UpdateTextureRows(*ppTexture, 0, TEXTURE_SIZE);
    }
}

void ELEMENTICON_DrawTalent(int nElement, int nTalent, int x, int y, int bGrey)
{
    if (s_nTalentsOf != nElement) {
        s_nTalentsOf = nElement;
        for (int i = 0; i < ELEMENT_TALENTS; i++) {
            const int nSign = ELEMENTSIGN_TALENTS + ELEMENT_GetInfo(nElement)->aTalent[i].nKind;

            elementicon_Paint(SHEET_TALENTS, i, nElement, nSign);
            elementicon_Paint(SHEET_GREY, i, nElement, nSign);
        }
        elementicon_Upload(&s_apTexture[SHEET_TALENTS], s_aPixel[SHEET_TALENTS]);
        elementicon_Upload(&s_apTexture[SHEET_GREY], s_aPixel[SHEET_GREY]);
    }
    elementicon_Draw(bGrey ? SHEET_GREY : SHEET_TALENTS, nTalent, x, y, 0);
}

/* ---- the wheel ---------------------------------------------------------------------------------- */

#define SIDE     (2 * ELEMENTWHEEL_RADIUS)
#define TILE     252 /* of a texture; the rest repeats the edge of the next one */
#define TILES    ((SIDE + TILE - 1) / TILE)
#define RIM      286.0f /* where the band with the names begins */
#define LETTER   2.3f   /* pixels of the screen for one of a letter */
#define PI       3.14159265f
#define BRANCH   (2.0f * PI / ELEMENT_BRANCHES)

static uint8_t s_aaTile[TILES * TILES][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTile[TILES * TILES];
static int s_nWheelOf = -1;

/* The first branch is above, the next ones follow clockwise. fAngle: 0 right, and down from there */
static int wheel_GetBranch(float fAngle, float *pfAside)
{
    float f = fAngle + PI / 2.0f + BRANCH / 2.0f;
    int nBranch;

    while (f < 0.0f) {
        f += 2.0f * PI;
    }
    nBranch = (int)(f / BRANCH) % ELEMENT_BRANCHES;
    *pfAside = fmodf(f, BRANCH) - BRANCH / 2.0f;
    return nBranch;
}

/* The colours of a branch: those of the element with some red, violet or green */
static void wheel_GetColor(int nElement, int nBranch, float fLight, float *pRGB)
{
    static const float s_aaTone[ELEMENT_BRANCHES][3] = {{190, 62, 48}, {98, 78, 196}, {58, 146, 84}};
    const float fStep = fLight * 3.0f;
    const int nStep = MATH_Min((int)fStep, 2);

    for (int k = 0; k < 3; k++) {
        const float a = WEAPONFXART_aColor[nElement + 1][nStep][k], b = WEAPONFXART_aColor[nElement + 1][nStep + 1][k];

        pRGB[k] = (a + (b - a) * (fStep - (float)nStep)) * 0.5f + s_aaTone[nBranch][k] * fLight * 0.62f;
    }
}

/* 1 where a letter of the name is. Below the middle the letters stand on the outside, so nobody has to turn the head */
static int wheel_IsLetter(const char *szName, int nBranch, float fAside, float r)
{
    const int nLetters = (int)strlen(szName);
    const float fMiddle = (RIM + (float)ELEMENTWHEEL_RADIUS) / 2.0f;
    const float u = (nBranch == 0 ? fAside : -fAside) * fMiddle / LETTER + (float)(nLetters * 6 - 1) / 2.0f;
    const float v = (nBranch == 0 ? fMiddle - r : r - fMiddle) / LETTER + 3.5f;
    const int nLetter = (int)floorf(u / 6.0f), nColumn = (int)floorf(u) - nLetter * 6, nRow = (int)floorf(v);
    int c;

    if (nLetter < 0 || nLetter >= nLetters || nColumn > 4 || nRow < 0 || nRow > 6) {
        return 0;
    }
    c = (szName[nLetter] & ~0x20) - 'A';
    return c >= 0 && c < 26 && ELEMENTART_aLetter[c][nRow] >> (4 - nColumn) & 1;
}

static void wheel_GetHubColor(int nElement, float dx, float dy, float r, float *pRGB)
{
    const int x = (int)floorf(dx / 3.0f) + ELEMENTART_SIZE / 2, y = (int)floorf(dy / 3.0f) + ELEMENTART_SIZE / 2;
    const int nPixel = x >= 0 && y >= 0 && x < ELEMENTART_SIZE && y < ELEMENTART_SIZE ? ELEMENTART_aSign[nElement][y][x] : 0;

    for (int k = 0; k < 3; k++) {
        pRGB[k] = nPixel != 0 ? ELEMENTART_GetColor(nElement, nPixel)[k]
                              : 8.0f + (float)WEAPONFXART_aColor[nElement + 1][1][k] * (1.0f - r / 62.0f);
    }
}

/* A point of the wheel; nX, nY in pixels from its middle */
static void wheel_PaintPixel(int nElement, int nX, int nY, uint8_t *pTo)
{
    static const float s_aRing[ELEMENT_RINGS - 1] = {114, 170, 224};
    static const uint8_t s_aMix[4] = {0, 2, 3, 1}; /* two colours in turn where they meet */
    const float dx = (float)(nX >> 1) * 2.0f + 1.0f, dy = (float)(nY >> 1) * 2.0f + 1.0f; /* as large as those of the signs */
    const float r = sqrtf(dx * dx + dy * dy), fSharp = sqrtf((float)nX * (float)nX + (float)nY * (float)nY);
    const float fAngle = atan2f(dy, dx);
    float fAside, aRGB[3], fSide, fLight;
    const int nBranch = wheel_GetBranch(fAngle, &fAside);

    if (fSharp > (float)ELEMENTWHEEL_RADIUS - 0.5f) {
        memset(pTo, 0, 4);
        return;
    }
    fSide = (BRANCH / 2.0f - fabsf(fAside)) * r; /* from the edge of the branch */
    if (r < ELEMENTWHEEL_HUB) {
        wheel_GetHubColor(nElement, dx, dy, r, aRGB);
    } else if (r < RIM) {
        fLight = 0.62f - 0.42f * r / RIM + 0.07f * cosf(fAngle * 24.0f) * (1.0f - r / RIM);
        fLight = (floorf(fLight * 26.0f + (float)s_aMix[((nX >> 1) & 1) | (((nY >> 1) & 1) << 1)] * 0.25f)) / 26.0f;
        wheel_GetColor(nElement, nBranch, fLight < 0.04f ? 0.04f : fLight, aRGB);
    } else {
        wheel_GetColor(nElement, nBranch, 0.16f, aRGB);
    }
    for (int i = 0; i < ELEMENT_RINGS - 1; i++) {
        if (fabsf(r - s_aRing[i]) < 1.1f && fSide > 5.0f) {
            for (int k = 0; k < 3; k++) {
                aRGB[k] = aRGB[k] * 0.6f + 52.0f;
            }
        }
    }
    /* Gold: the edge of the middle, of the band and of the wheel, and between the branches */
    if (fabsf(r - ELEMENTWHEEL_HUB) < 2.2f || fabsf(r - RIM) < 1.4f || r > (float)ELEMENTWHEEL_RADIUS - 3.4f ||
        (r > ELEMENTWHEEL_HUB && fSide < 2.0f)) {
        const float f = 0.72f - (dx + dy) / (4.0f * (float)ELEMENTWHEEL_RADIUS);

        aRGB[0] = 226.0f * f;
        aRGB[1] = 178.0f * f;
        aRGB[2] = 104.0f * f;
    } else if (fabsf(r - ELEMENTWHEEL_HUB) < 4.4f || (r > ELEMENTWHEEL_HUB && fSide < 4.0f)) {
        aRGB[0] = aRGB[1] = aRGB[2] = 10.0f;
    } else if (r > RIM) {
        int nHits = 0;

        for (int i = 0; i < 4; i++) { /* smooth, for they do not lie in the rows of the pixels */
            const float x = (float)nX + 0.25f + 0.5f * (float)(i & 1), y = (float)nY + 0.25f + 0.5f * (float)(i >> 1);

            wheel_GetBranch(atan2f(y, x), &fAside);
            nHits += wheel_IsLetter(ELEMENT_GetInfo(nElement)->aszBranch[nBranch], nBranch, fAside, sqrtf(x * x + y * y));
        }
        aRGB[0] += (246.0f - aRGB[0]) * (float)nHits / 4.0f;
        aRGB[1] += (224.0f - aRGB[1]) * (float)nHits / 4.0f;
        aRGB[2] += (170.0f - aRGB[2]) * (float)nHits / 4.0f;
    }
    elementicon_Put(pTo, (int)aRGB[0], (int)aRGB[1], (int)aRGB[2]);
}

static void wheel_Paint(int nElement)
{
    for (int i = 0; i < TILES * TILES; i++) {
        for (int y = 0; y < TEXTURE_SIZE; y++) {
            for (int x = 0; x < TEXTURE_SIZE; x++) {
                wheel_PaintPixel(nElement, i % TILES * TILE + x - 2 - ELEMENTWHEEL_RADIUS,
                                i / TILES * TILE + y - 2 - ELEMENTWHEEL_RADIUS, s_aaTile[i][y][x]);
            }
        }
        elementicon_Upload(&s_apTile[i], s_aaTile[i]);
    }
}

void ELEMENTICON_DrawWheel(int nElement, int nMidX, int nMidY)
{
    if (s_nWheelOf != nElement) {
        s_nWheelOf = nElement;
        wheel_Paint(nElement);
    }
    for (int i = 0; i < TILES * TILES; i++) {
        const int x = i % TILES * TILE, y = i / TILES * TILE;

        if (s_apTile[i] != NULL) {
            GRPX_DrawPartEx(s_apTile[i], nMidX - ELEMENTWHEEL_RADIUS + x, nMidY - ELEMENTWHEEL_RADIUS + y, 2, 2,
                            MATH_Min(TILE, SIDE - x), MATH_Min(TILE, SIDE - y), 0, 0, GRPX_ALIGN_LEFT, 1, 0);
        }
    }
}
