/* controllayout.c - see controllayout.h. */
#include "game/hud/controllayout.h"

#include <stdio.h>
#include <string.h>

#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/sgl/sgl.h"
#include "game/core/core_extern.h"

/* The file: "I4CL", version, number of controls, six bytes for each (edge, percent, x, y; low
 * bytes first), a check sum of all that */
#define FILE_VERSION 1
#define HEADER_SIZE  6
#define PLACE_SIZE   6
#define FILE_SIZE    (HEADER_SIZE + CONTROLLAYOUT_COUNT * PLACE_SIZE + 4)

static const struct {
    int16_t      nWidth, nHeight;
    CONTROLPLACE place;
} s_aDefault[CONTROLLAYOUT_COUNT] = { /* the places of UIPlay_Create in the original */
    {0xfc, 0xfc, {CONTROLPLACE_BOTTOM, 100, 10, 0}},
    {0x9f, 0xa0, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 3, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 385, 7}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 285, 7}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 185, 7}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 172, 97}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 104, 160}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 10, 163}},
    {0x4b, 0x4b, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 3, 252}},
    {0x4b, 0x4b, {0, 100, 1, 0x9b}},
    {0x4b, 0x4b, {0, 100, 1, 0xe8}},
};

static CONTROLPLACE s_aPlace[CONTROLLAYOUT_COUNT];
static int          s_bLoaded;

/* ---- places ------------------------------------------------------------------------ */

static int controllayout_Clamp(int n, int nMin, int nMax)
{
    return n > nMax ? (nMax < nMin ? nMin : nMax) : n < nMin ? nMin : n;
}

CONTROLPLACE CONTROLLAYOUT_GetDefault(int nControl)
{
    return s_aDefault[nControl].place;
}

void CONTROLLAYOUT_Reset(void)
{
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        s_aPlace[i] = s_aDefault[i].place;
    }
    s_bLoaded = 1;
}

CONTROLPLACE CONTROLLAYOUT_Get(int nControl)
{
    if (!s_bLoaded) {
        CONTROLLAYOUT_Load();
    }
    return s_aPlace[nControl];
}

void CONTROLLAYOUT_Set(int nControl, CONTROLPLACE place)
{
    if (!s_bLoaded) {
        CONTROLLAYOUT_Load();
    }
    place.nPercent = (uint8_t)controllayout_Clamp(place.nPercent, CONTROLPLACE_PERCENT_MIN, CONTROLPLACE_PERCENT_MAX);
    s_aPlace[nControl] = place;
}

int CONTROLLAYOUT_IsDefault(int nControl)
{
    const CONTROLPLACE place = CONTROLLAYOUT_Get(nControl), usual = s_aDefault[nControl].place;

    return place.nEdge == usual.nEdge && place.nPercent == usual.nPercent && place.nX == usual.nX &&
           place.nY == usual.nY;
}

void CONTROLLAYOUT_GetSize(int nControl, int *pnWidth, int *pnHeight)
{
    *pnWidth = s_aDefault[nControl].nWidth;
    *pnHeight = s_aDefault[nControl].nHeight;
}

int64_t CONTROLLAYOUT_GetAnchor(CONTROLPLACE place)
{
    return CONTROL_ANCHOR(place.nEdge & CONTROLPLACE_RIGHT ? CONTROL_ANCHOR_FAR : CONTROL_ANCHOR_NEAR,
                          place.nEdge & CONTROLPLACE_BOTTOM ? CONTROL_ANCHOR_FAR : CONTROL_ANCHOR_NEAR);
}

UIRECT CONTROLLAYOUT_GetRect(int nControl, CONTROLPLACE place, int bInset)
{
    const int nScreenW = SGL_GetScreenWidth(), nScreenH = SGL_GetScreenHeight();
    const int nLeft = SGL_GetSafeInsetLogical(0), nTop = SGL_GetSafeInsetLogical(1);
    const int nRight = SGL_GetSafeInsetLogical(2), nBottom = SGL_GetSafeInsetLogical(3);
    const int w = s_aDefault[nControl].nWidth * place.nPercent / 100;
    const int h = s_aDefault[nControl].nHeight * place.nPercent / 100;
    const int nX = controllayout_Clamp(place.nX, 0, nScreenW - nLeft - nRight - w);
    const int nY = controllayout_Clamp(place.nY, 0, nScreenH - nTop - nBottom - h);
    UIRECT    rect;

    rect.nX = place.nEdge & CONTROLPLACE_RIGHT ? nScreenW - nX - w - (bInset ? nRight : 0) : nX + (bInset ? nLeft : 0);
    rect.nY = place.nEdge & CONTROLPLACE_BOTTOM ? nScreenH - nY - h - (bInset ? nBottom : 0) : nY + (bInset ? nTop : 0);
    rect.nW = w;
    rect.nH = h;
    return rect;
}

CONTROLPLACE CONTROLLAYOUT_MakePlace(int nControl, int nMidX, int nMidY, int nPercent)
{
    const int nLeft = SGL_GetSafeInsetLogical(0), nTop = SGL_GetSafeInsetLogical(1);
    const int nWidth = SGL_GetScreenWidth() - nLeft - SGL_GetSafeInsetLogical(2);
    const int nHeight = SGL_GetScreenHeight() - nTop - SGL_GetSafeInsetLogical(3);
    CONTROLPLACE place;
    int w, h, x, y;

    place.nPercent = (uint8_t)controllayout_Clamp(nPercent, CONTROLPLACE_PERCENT_MIN, CONTROLPLACE_PERCENT_MAX);
    w = s_aDefault[nControl].nWidth * place.nPercent / 100;
    h = s_aDefault[nControl].nHeight * place.nPercent / 100;
    x = controllayout_Clamp(nMidX - w / 2 - nLeft, 0, nWidth - w);
    y = controllayout_Clamp(nMidY - h / 2 - nTop, 0, nHeight - h);
    place.nEdge = 0;
    if (x > nWidth - w - x) { /* on a wider screen it stays at the edge it is nearer to */
        place.nEdge |= CONTROLPLACE_RIGHT;
        x = controllayout_Clamp(nWidth - w - x, 0, nWidth);
    }
    if (y > nHeight - h - y) {
        place.nEdge |= CONTROLPLACE_BOTTOM;
        y = controllayout_Clamp(nHeight - h - y, 0, nHeight);
    }
    place.nX = (int16_t)x;
    place.nY = (int16_t)y;
    return place;
}

/* ---- the file ------------------------------------------------------------------------ */

/* FNV-1a */
static uint32_t controllayout_GetSum(const uint8_t *pData, int nSize)
{
    uint32_t nSum = 2166136261u;

    for (int i = 0; i < nSize; i++) {
        nSum = (nSum ^ pData[i]) * 16777619u;
    }
    return nSum;
}

/* What surrounds the places in the file */
static void controllayout_Frame(uint8_t aData[FILE_SIZE])
{
    uint32_t nSum;

    memcpy(aData, "I4CL", 4);
    aData[4] = FILE_VERSION;
    aData[5] = CONTROLLAYOUT_COUNT;
    nSum = controllayout_GetSum(aData, FILE_SIZE - 4);
    for (int i = 0; i < 4; i++) {
        aData[FILE_SIZE - 4 + i] = (uint8_t)(nSum >> 8 * i);
    }
}

static int controllayout_Parse(const uint8_t *pData, int nSize)
{
    uint8_t aCheck[FILE_SIZE];

    if (nSize != FILE_SIZE) {
        return 0;
    }
    memcpy(aCheck, pData, FILE_SIZE);
    controllayout_Frame(aCheck);
    if (memcmp(aCheck, pData, FILE_SIZE) != 0) {
        return 0;
    }
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const uint8_t *p = pData + HEADER_SIZE + i * PLACE_SIZE;
        const int nX = p[2] | p[3] << 8, nY = p[4] | p[5] << 8;

        s_aPlace[i].nEdge = p[0] & (CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM);
        s_aPlace[i].nPercent = (uint8_t)controllayout_Clamp(p[1], CONTROLPLACE_PERCENT_MIN, CONTROLPLACE_PERCENT_MAX);
        s_aPlace[i].nX = (int16_t)controllayout_Clamp(nX, 0, INT16_MAX);
        s_aPlace[i].nY = (int16_t)controllayout_Clamp(nY, 0, INT16_MAX);
    }
    return 1;
}

int CONTROLLAYOUT_Load(void)
{
    uint8_t *pData = NULL;
    int nSize = 0;
    int bRead;

    CONTROLLAYOUT_Reset();
    if (!FILE_IsExist(CONTROLLAYOUT_FILE) || !UTIL_ReadFile(CONTROLLAYOUT_FILE, &pData, &nSize) || pData == NULL) {
        return 0;
    }
    bRead = controllayout_Parse(pData, nSize);
    MEM_Free(pData);
    return bRead;
}

int CONTROLLAYOUT_Save(void)
{
    static const char szTemp[] = CONTROLLAYOUT_FILE ".tmp";
    uint8_t aData[FILE_SIZE];
    int hFile, nWritten;

    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const CONTROLPLACE place = CONTROLLAYOUT_Get(i);
        uint8_t *p = aData + HEADER_SIZE + i * PLACE_SIZE;

        p[0] = place.nEdge;
        p[1] = place.nPercent;
        p[2] = (uint8_t)(place.nX & 0xff);
        p[3] = (uint8_t)(place.nX >> 8 & 0xff);
        p[4] = (uint8_t)(place.nY & 0xff);
        p[5] = (uint8_t)(place.nY >> 8 & 0xff);
    }
    controllayout_Frame(aData);
    hFile = FILE_Open(szTemp, 4, 1); /* as APPINFO_SaveEnv */
    if (hFile < 0) {
        return 0;
    }
    nWritten = FILE_Write(hFile, aData, FILE_SIZE);
    if (FILE_Close(hFile) >= 0 && nWritten == FILE_SIZE && CS_fsRename(szTemp, CONTROLLAYOUT_FILE, 1) == 0) {
        return 1;
    }
    CS_fsRemove(szTemp, 1);
    return 0;
}
