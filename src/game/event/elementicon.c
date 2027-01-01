/* elementicon.c - see elementart.h: textures of the signs, and of the trees that the talents of an element hang on. */
#include <stddef.h>
#include <string.h>

#include "game/char/element.h"
#include "game/char/weaponfxart.h"
#include "game/event/elementart.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"

#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define MARGIN       1
#define ALL_CELLS    (ELEMENT_TALENTS + 1) /* the element itself is the last one */
_Static_assert(ELEMENT_COUNT == ELEMENTSIGN_TALENTS && ELEMENTKIND_COUNT == ELEMENTSIGN_TALK - ELEMENTSIGN_TALENTS, "signs");
_Static_assert(2 * TALENTART_SIZE == TEXTURE_SIZE, "parts");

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
    SHEET_PARTS = SHEET_LARGE_DIM + SHEETS(ALL_CELLS, ELEMENTART_SIZE),
    SHEET_TURNED,
    SHEET_COUNT
};

/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[SHEET_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[SHEET_COUNT];
static int s_nElement = -1; /* whose colours all but the list have */

const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel)
{
    static const uint8_t s_aLine[3] = {12, 8, 12};
    static const uint8_t s_aGround[2][3] = {{22, 19, 26}, {34, 31, 40}};

    return nPixel < ELEMENTART_LINE     ? WEAPONFXART_aColor[nElement + 1][nPixel - 1]
           : nPixel == ELEMENTART_LINE  ? s_aLine
           : nPixel >= TALENTART_GROUND ? s_aGround[nPixel - TALENTART_GROUND]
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

/* ---- the parts of a tree -------------------------------------------------------------------------- */

/* In the sheet of those that are turned: the whole circle, and beside it the brackets */
#define CIRCLE       204
#define CIRCLE_ALPHA 84
#define BRACKET      24
_Static_assert(CIRCLE + 2 + BRACKET <= TEXTURE_SIZE, "turned");

/* nTurn: bit 0 from left to right, bit 1 from top to bottom */
static void elementicon_PaintTurned(int nElement, int nPart, int nLeft, int nTop, int nTurn, int nAlpha)
{
    const TALENTART_PART *pPart = &TALENTART_aPart[nPart];

    for (int i = 0; i < pPart->w * pPart->h; i++) {
        const int x = i % pPart->w, y = i / pPart->w, nPixel = TALENTART_aPixel[pPart->y + y][pPart->x + x];

        if (nPixel != 0) {
            elementicon_Put(SHEET_TURNED, nLeft + 2 * (nTurn & 1 ? pPart->w - 1 - x : x), nTop + 2 * (nTurn & 2 ? pPart->h - 1 - y : y),
                            ELEMENTART_GetColor(nElement, nPixel), nAlpha);
        }
    }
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
    for (int i = 0; i < TALENTART_SIZE * TALENTART_SIZE; i++) {
        const int x = i % TALENTART_SIZE, y = i / TALENTART_SIZE, nPixel = TALENTART_aPixel[y][x];

        if (nPixel != 0) {
            elementicon_Put(SHEET_PARTS, 2 * x, 2 * y, ELEMENTART_GetColor(nElement, nPixel), 255);
        }
    }
    for (int i = 0; i < 4; i++) {
        elementicon_PaintTurned(nElement, TALENTART_CIRCLE, (i & 1) * CIRCLE / 2, (i >> 1) * CIRCLE / 2, i, CIRCLE_ALPHA);
        elementicon_PaintTurned(nElement, TALENTART_BRACKET, CIRCLE + 2, i * (BRACKET + 2), i, 255);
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

void ELEMENTICON_DrawPart(int nElement, int nPart, int nMidX, int nMidY)
{
    const TALENTART_PART *pPart = &TALENTART_aPart[nPart];

    elementicon_SetElement(nElement);
    elementicon_Draw(SHEET_PARTS, nMidX - pPart->w, nMidY - pPart->h, 2 * pPart->x, 2 * pPart->y, 2 * pPart->w, 2 * pPart->h);
}

void ELEMENTICON_DrawBrackets(int nElement, int x, int y, int w, int h)
{
    elementicon_SetElement(nElement);
    for (int i = 0; i < 4; i++) {
        elementicon_Draw(SHEET_TURNED, i & 1 ? x + w - BRACKET : x, i & 2 ? y + h - BRACKET : y, CIRCLE + 2, i * (BRACKET + 2), BRACKET,
                         BRACKET);
    }
}

void ELEMENTICON_DrawCircle(int nElement, int nMidX, int nMidY)
{
    elementicon_SetElement(nElement);
    elementicon_Draw(SHEET_TURNED, nMidX - CIRCLE / 2, nMidY - CIRCLE / 2, 0, 0, CIRCLE, CIRCLE);
}
