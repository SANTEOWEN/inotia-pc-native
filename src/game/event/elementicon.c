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
#define MARGIN       1
#define ALL_CELLS    (ELEMENT_TALENTS + 1) /* the element itself is the last one */
_Static_assert(ELEMENT_COUNT == ELEMENTSIGN_TALENTS && ELEMENTKIND_COUNT == ELEMENTSIGN_TALK - ELEMENTSIGN_TALENTS, "signs");

/* Of signs that are nSize wide in the art so many lie side by side, and in one sheet */
#define PITCH(nSize)   (2 * (nSize) + 2)
#define COLUMNS(nSize) ((TEXTURE_SIZE - MARGIN) / PITCH(nSize))
#define CELLS(nSize)   (COLUMNS(nSize) * COLUMNS(nSize))
#define SHEETS(nCount, nSize) (((nCount) + CELLS(nSize) - 1) / CELLS(nSize))

enum {
    SHEET_LIST,
    SHEET_ELEMENT = SHEET_LIST + SHEETS(ELEMENT_COUNT + 1, ELEMENTART_SIZE), /* from here on in the colours of one */
    SHEET_SMALL = SHEET_ELEMENT,
    SHEET_SMALL_DIM = SHEET_SMALL + SHEETS(ELEMENT_TALENTS, ELEMENTART_SMALL),
    SHEET_LARGE = SHEET_SMALL_DIM + SHEETS(ELEMENT_TALENTS, ELEMENTART_SMALL),
    SHEET_LARGE_DIM = SHEET_LARGE + SHEETS(ALL_CELLS, ELEMENTART_SIZE),
    SHEET_COUNT = SHEET_LARGE_DIM + SHEETS(ALL_CELLS, ELEMENTART_SIZE)
};

/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[SHEET_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[SHEET_COUNT];
static int s_nElement = -1; /* whose colours all but the list have */

const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel)
{
    static const uint8_t s_aLine[3] = {12, 8, 12};

    return nPixel < ELEMENTART_LINE     ? WEAPONFXART_aColor[nElement + 1][nPixel - 1]
           : nPixel == ELEMENTART_LINE  ? s_aLine
           : nPixel >= WHEELART_BRONZE  ? WHEELART_aBronze[nPixel - WHEELART_BRONZE]
                                        : ELEMENTART_aMetal[nPixel - ELEMENTART_METAL];
}

/* Two by two pixels for each one of the art */
static void elementicon_Put(int nSheet, int x, int y, const uint8_t *pRGB, int nAlpha)
{
    for (int i = 0; i < 4; i++) {
        uint8_t *pTo = s_aPixel[nSheet][y + i / 2][x + i % 2];

        memcpy(pTo, pRGB, 3);
        pTo[3] = (uint8_t)nAlpha;
    }
}

/* pRows: nSize rows of letters. bDim: of something that is still closed, only a shade of its colours */
static void elementicon_PaintSign(int nSheet, int nCell, int nElement, const char *pRows, int nSize, int bDim)
{
    const int nPlace = nCell % CELLS(nSize);
    const int nLeft = MARGIN + nPlace % COLUMNS(nSize) * PITCH(nSize), nTop = MARGIN + nPlace / COLUMNS(nSize) * PITCH(nSize);
    static const uint8_t s_aNone[3];

    for (int i = 0; i < nSize * nSize; i++) {
        const int x = i % nSize, y = i / nSize, nPixel = pRows[y * (nSize + 1) + x] - 'a';
        uint8_t aRGB[3];

        memcpy(aRGB, nPixel != 0 ? ELEMENTART_GetColor(nElement, nPixel) : s_aNone, 3);
        if (bDim && nPixel != 0) {
            const int nGrey = (aRGB[0] + aRGB[1] + aRGB[2]) / 3;

            for (int k = 0; k < 3; k++) {
                aRGB[k] = (uint8_t)(aRGB[k] * 22 / 100 + nGrey * 20 / 100 + 6);
            }
        }
        elementicon_Put(nSheet + nCell / CELLS(nSize), nLeft + 2 * x, nTop + 2 * y, aRGB, nPixel != 0 ? 255 : 0);
    }
}

/* Makes the texture, or puts its changed pixels into it */
static void elementicon_Upload(int nSheet)
{
    if (s_apTexture[nSheet] == NULL) {
        s_apTexture[nSheet] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[nSheet]);
    } else {
        SGL_UpdateTextureRows(s_apTexture[nSheet], 0, TEXTURE_SIZE);
    }
}

static void elementicon_Draw(int nSheet, int x, int y, int sx, int sy, int w, int h)
{
    if (s_apTexture[nSheet] != NULL) {
        GRPX_DrawPartEx(s_apTexture[nSheet], x, y, sx, sy, w, h, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    }
}

static void elementicon_DrawCell(int nSheet, int nCell, int nSize, int nMidX, int nMidY)
{
    const int nPlace = nCell % CELLS(nSize);

    elementicon_Draw(nSheet + nCell / CELLS(nSize), nMidX - nSize, nMidY - nSize, MARGIN + nPlace % COLUMNS(nSize) * PITCH(nSize),
                     MARGIN + nPlace / COLUMNS(nSize) * PITCH(nSize), 2 * nSize, 2 * nSize);
}

void ELEMENTICON_DrawSign(int nSign, int nMidX, int nMidY)
{
    static int s_bTried;

    if (!s_bTried) {
        s_bTried = 1;
        for (int i = 0; i <= ELEMENT_COUNT; i++) {
            elementicon_PaintSign(SHEET_LIST, i, i % ELEMENT_COUNT, ELEMENTART_aList[i][0], ELEMENTART_SIZE, 0);
        }
        for (int i = SHEET_LIST; i < SHEET_ELEMENT; i++) {
            elementicon_Upload(i);
        }
    }
    elementicon_DrawCell(SHEET_LIST, nSign, ELEMENTART_SIZE, nMidX, nMidY);
}

static void elementicon_SetElement(int nElement)
{
    if (s_nElement == nElement) {
        return;
    }
    s_nElement = nElement;
    for (int i = 0; i < 2 * ALL_CELLS; i++) { /* bright, and dim */
        const int nCell = i / 2, bDim = i % 2, bTalent = nCell < ELEMENT_TALENTS;
        const int nKind = bTalent ? ELEMENT_GetInfo(nElement)->aTalent[nCell].nKind : 0;

        elementicon_PaintSign(bDim ? SHEET_LARGE_DIM : SHEET_LARGE, nCell, nElement,
                              ELEMENTART_aLarge[bTalent ? ELEMENTSIGN_TALENTS + nKind : nElement][0], ELEMENTART_SIZE, bDim);
        if (bTalent) {
            elementicon_PaintSign(bDim ? SHEET_SMALL_DIM : SHEET_SMALL, nCell, nElement, ELEMENTART_aSmall[nKind][0], ELEMENTART_SMALL, bDim);
        }
    }
    for (int i = SHEET_ELEMENT; i < SHEET_COUNT; i++) {
        elementicon_Upload(i);
    }
}

void ELEMENTICON_DrawTalent(int nElement, int nTalent, int nMidX, int nMidY, int bLarge, int bDim)
{
    elementicon_SetElement(nElement);
    if (bLarge) {
        elementicon_DrawCell(bDim ? SHEET_LARGE_DIM : SHEET_LARGE, nTalent, ELEMENTART_SIZE, nMidX, nMidY);
    } else {
        elementicon_DrawCell(bDim ? SHEET_SMALL_DIM : SHEET_SMALL, nTalent, ELEMENTART_SMALL, nMidX, nMidY);
    }
}

/* ---- the wheel ---------------------------------------------------------------------------------- */

#define SIDE     (2 * ELEMENTWHEEL_RADIUS)
#define TILE     252 /* of a texture; the rest repeats the edge of the next one */
#define TILES    ((SIDE + TILE - 1) / TILE)
#define RADIUS   ((float)ELEMENTWHEEL_RADIUS)
#define RIM      ((float)ELEMENTWHEEL_RIM)
#define HUB      ((float)ELEMENTWHEEL_HUB)
#define LETTER   2.1f /* pixels of the screen for one of a letter */
#define PI       3.14159265f
#define BRANCH   (2.0f * PI / ELEMENT_BRANCHES)
#define ALPHA    232 /* the game shines through a little, as through the panels of the original */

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
    static const float s_aaTone[ELEMENT_BRANCHES][3] = {{186, 66, 46}, {104, 78, 176}, {70, 138, 80}};
    const float fStep = fLight * 3.0f;
    const int nStep = MATH_Min((int)fStep, 2);

    for (int k = 0; k < 3; k++) {
        const float a = WEAPONFXART_aColor[nElement + 1][nStep][k], b = WEAPONFXART_aColor[nElement + 1][nStep + 1][k];

        pRGB[k] = (a + (b - a) * (fStep - (float)nStep)) * 0.42f + s_aaTone[nBranch][k] * fLight * 0.5f;
    }
}

/* 1 where a letter of the name is. Below the middle the letters stand on the outside, so nobody has to turn the head */
static int wheel_IsLetter(const char *szName, int nBranch, float fAside, float r)
{
    const int nLetters = (int)strlen(szName);
    const float fMiddle = (RIM + RADIUS - 4.0f) / 2.0f;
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

/* A bar as in the frames of the original: bright, brown, and black on both sides. f: pixels from its middle, outwards.
 * Returns 0 beside it */
static int wheel_GetBar(float f, float *pRGB)
{
    const float a = fabsf(f);

    if (a > 4.0f) {
        return 0;
    }
    for (int k = 0; k < 3; k++) {
        pRGB[k] = a > 2.0f ? pRGB[k] * 0.25f : WHEELART_aBronze[f > 0.0f ? 4 : 2][k];
    }
    return 1;
}

/* Where the ornaments are: one in the middle, and one at each end of the bars between the branches */
#define ORNAMENTS (1 + 2 * ELEMENT_BRANCHES)
static int s_aOrnament[ORNAMENTS][2];

static void wheel_PlaceOrnaments(void)
{
    for (int i = 1; i < ORNAMENTS; i++) {
        const float fAngle = BRANCH * (float)(i / 2) - PI / 6.0f, fFar = i % 2 != 0 ? HUB + 2.0f : RIM + 10.0f;

        s_aOrnament[i][0] = (int)lroundf(cosf(fAngle) * fFar / 2.0f) * 2;
        s_aOrnament[i][1] = (int)lroundf(sinf(fAngle) * fFar / 2.0f) * 2;
    }
}

/* The pixel of one that is there, or 0 */
static int wheel_GetOrnament(int nX, int nY)
{
    for (int i = ORNAMENTS - 1; i >= 0; i--) {
        const WHEELART_PART *pPart = &WHEELART_aPart[i > 0 ? WHEELART_STUD : WHEELART_HUB];
        const int x = ((nX - s_aOrnament[i][0]) >> 1) + pPart->w / 2, y = ((nY - s_aOrnament[i][1]) >> 1) + pPart->h / 2;

        if (x >= 0 && y >= 0 && x < pPart->w && y < pPart->h && WHEELART_aPixel[pPart->y + y][pPart->x + x] != 0) {
            return WHEELART_aPixel[pPart->y + y][pPart->x + x];
        }
    }
    return 0;
}

/* A point of the wheel; nX, nY in pixels from its middle */
static void wheel_PaintPixel(int nElement, int nX, int nY, uint8_t *pTo)
{
    static const float s_aRing[ELEMENT_RINGS - 1] = {118, 173, 226};
    static const uint8_t s_aMix[4] = {0, 2, 3, 1}; /* two colours in turn where they meet */
    const float dx = (float)(nX >> 1) * 2.0f + 1.0f, dy = (float)(nY >> 1) * 2.0f + 1.0f; /* as large as those of the signs */
    const float r = sqrtf(dx * dx + dy * dy), fAngle = atan2f(dy, dx);
    float fAside, aRGB[3], fSide, fLight;
    const int nBranch = wheel_GetBranch(fAngle, &fAside), nPixel = wheel_GetOrnament(nX, nY);
    int nAlpha = ALPHA;

    if (nPixel != 0 && r < RADIUS) {
        memcpy(pTo, ELEMENTART_GetColor(nElement, nPixel), 3);
        pTo[3] = 255;
        return;
    }
    if (r > RADIUS) {
        memset(pTo, 0, 4);
        return;
    }
    fSide = (BRANCH / 2.0f - fabsf(fAside)) * r; /* from the edge of the branch */
    if (r < HUB) {
        wheel_GetColor(nElement, 0, 0.34f * (1.0f - r / HUB), aRGB);
    } else if (r < RIM) {
        /* lighter towards the middle, rays, and a shadow along the bars */
        fLight = 0.56f - 0.40f * r / RIM + 0.06f * cosf(fAngle * 24.0f) * (1.0f - r / RIM);
        fLight *= 1.0f - 0.45f * fmaxf(1.0f - fminf(fSide, RIM - r) / 18.0f, 0.0f);
        fLight = floorf(fLight * 26.0f + (float)s_aMix[((nX >> 1) & 1) | (((nY >> 1) & 1) << 1)] * 0.25f) / 26.0f;
        wheel_GetColor(nElement, nBranch, fmaxf(fLight, 0.03f), aRGB);
    } else {
        wheel_GetColor(nElement, nBranch, 0.10f, aRGB);
    }
    for (int i = 0; i < ELEMENT_RINGS - 1; i++) {
        if (fabsf(r - s_aRing[i]) < 1.1f && fSide > 5.0f) {
            for (int k = 0; k < 3; k++) {
                aRGB[k] = aRGB[k] * 0.72f + (float)WHEELART_aBronze[4][k] * 0.2f;
            }
        }
    }
    if (wheel_GetBar(r - RADIUS + 4.0f, aRGB) || wheel_GetBar(r - RIM, aRGB) ||
        (r > HUB && r < RIM && wheel_GetBar(fAside < 0.0f ? fSide : -fSide, aRGB))) {
        nAlpha = 255;
    } else if (r > RIM) {
        static const float s_aText[3] = {226, 203, 158};
        int nHits = 0;

        for (int i = 0; i < 4; i++) { /* smooth, for they do not lie in the rows of the pixels */
            const float x = (float)nX + 0.25f + 0.5f * (float)(i & 1), y = (float)nY + 0.25f + 0.5f * (float)(i >> 1);

            wheel_GetBranch(atan2f(y, x), &fAside);
            nHits += wheel_IsLetter(ELEMENT_GetInfo(nElement)->aszBranch[nBranch], nBranch, fAside, sqrtf(x * x + y * y));
        }
        for (int k = 0; k < 3; k++) {
            aRGB[k] += (s_aText[k] - aRGB[k]) * (float)nHits / 4.0f;
        }
    }
    for (int k = 0; k < 3; k++) {
        pTo[k] = (uint8_t)MATH_Min(MATH_Max((int)aRGB[k], 0), 255);
    }
    pTo[3] = (uint8_t)nAlpha;
}

static void wheel_Paint(int nElement)
{
    wheel_PlaceOrnaments();
    for (int i = 0; i < TILES * TILES; i++) {
        for (int y = 0; y < TEXTURE_SIZE; y++) {
            for (int x = 0; x < TEXTURE_SIZE; x++) {
                wheel_PaintPixel(nElement, i % TILES * TILE + x - 2 - ELEMENTWHEEL_RADIUS,
                                 i / TILES * TILE + y - 2 - ELEMENTWHEEL_RADIUS, s_aaTile[i][y][x]);
            }
        }
        if (s_apTile[i] == NULL) {
            s_apTile[i] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aaTile[i]);
        } else {
            SGL_UpdateTextureRows(s_apTile[i], 0, TEXTURE_SIZE);
        }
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
