/* controllayout.c - see controllayout.h. */
#include "game/hud/controllayout.h"

#include <stdio.h>
#include <string.h>

#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/sgl/sgl.h"
#include "game/core/core_extern.h"

/* The file: "I4CL", version, number of controls, eight bytes for each (edge, percent, x, y; low
 * bytes first; opacity, hidden), a check sum of all that. Version 1, up to 1.17.1, had six bytes
 * for each, without the last two, and the first eleven controls. */
#define FILE_VERSION 2
#define HEADER_SIZE  6
#define PLACE_SIZE   8
#define PLACE_SIZE_1 6
#define SUM_SIZE     4
#define FILE_SIZE    (HEADER_SIZE + CONTROLLAYOUT_COUNT * PLACE_SIZE + SUM_SIZE)

static const struct {
    int16_t      nWidth, nHeight;
    CONTROLPLACE place;
} s_aDefault[CONTROLLAYOUT_COUNT] = { /* the first eleven and the map: UIPlay_Create in the original */
    {0xfc, 0xfc, {CONTROLPLACE_BOTTOM, 100, 10, 0, 100, 0}},
    {0x9f, 0xa0, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 3, 0, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 385, 7, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 285, 7, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 185, 7, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 172, 97, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 104, 160, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 10, 163, 100, 0}},
    {0x4b, 0x4b, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 3, 252, 100, 0}},
    {0x4b, 0x4b, {0, 100, 1, 0x9b, 100, 0}},
    {0x4b, 0x4b, {0, 100, 1, 0xe8, 100, 0}},
    /* around the first six */
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 272, 97, 100, 1}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 372, 97, 100, 1}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 194, 187, 100, 1}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 94, 250, 100, 1}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 294, 187, 100, 1}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 194, 277, 100, 1}},
    {190, 140, {0, 100, 7, 7, 100, 0}},
    {0x50, 0x50, {CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM, 100, 272, 97, 100, 0}}, /* parry */
};

/* Android's key codes of the skill buttons that were added; no other key has them */
static const struct {
    uint8_t nCode;
    char    szName[2];
} s_aExtraKey[CONTROLLAYOUT_EXTRA_COUNT] = {{11, "4"}, {13, "6"}, {7, "0"}, {45, "Q"}, {33, "E"}, {46, "R"}};

static CONTROLPLACE s_aPlace[CONTROLLAYOUT_COUNT];
static int          s_bLoaded;
static int          s_nMapW = 190, s_nMapH = 140;

/* ---- places ------------------------------------------------------------------------ */

static int controllayout_Clamp(int n, int nMin, int nMax)
{
    return n > nMax ? (nMax < nMin ? nMin : nMax) : n < nMin ? nMin : n;
}

/* What is out of range is put right */
static CONTROLPLACE controllayout_Check(int nControl, CONTROLPLACE place)
{
    place.nPercent = (uint8_t)controllayout_Clamp(place.nPercent, CONTROLPLACE_PERCENT_MIN,
                                                  CONTROLLAYOUT_GetPercentMax(nControl));
    place.nOpacity = (uint8_t)controllayout_Clamp(place.nOpacity, CONTROLPLACE_OPACITY_MIN, 100);
    place.bHidden = place.bHidden && CONTROLLAYOUT_CanHide(nControl);
    return place;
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
    s_aPlace[nControl] = controllayout_Check(nControl, place);
}

int CONTROLLAYOUT_IsDefault(int nControl)
{
    const CONTROLPLACE place = CONTROLLAYOUT_Get(nControl), usual = s_aDefault[nControl].place;

    return place.nEdge == usual.nEdge && place.nPercent == usual.nPercent && place.nX == usual.nX &&
           place.nY == usual.nY;
}

static int controllayout_Overlaps(const CONTROLPLACE *pPlace, CONTROLPLACE place)
{
    const UIRECT a = CONTROLLAYOUT_GetRect(CONTROLLAYOUT_PARRY, place, 0);

    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const UIRECT b = CONTROLLAYOUT_GetRect(i, pPlace[i], 0);

        if (i != CONTROLLAYOUT_PARRY && i != CONTROLLAYOUT_PAD && !pPlace[i].bHidden && a.nX < b.nX + b.nW &&
            b.nX < a.nX + a.nW && a.nY < b.nY + b.nH && b.nY < a.nY + a.nH) {
            return 1;
        }
    }
    return 0;
}

void CONTROLLAYOUT_ClearParry(CONTROLPLACE *pPlace)
{
    /* from the lower right corner; the first one is where Skill 7 comes when it is added */
    static const int16_t s_aFree[][2] = {{272, 97}, {376, 187}, {472, 97}, {485, 7}, {94, 340}};
    CONTROLPLACE place = pPlace[CONTROLLAYOUT_PARRY];

    if (place.nEdge != (CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM) || place.nX != s_aFree[0][0] ||
        place.nY != s_aFree[0][1]) {
        return; /* the player has put it there */
    }
    for (size_t i = 0; i < sizeof s_aFree / sizeof s_aFree[0]; i++) {
        place.nX = s_aFree[i][0];
        place.nY = s_aFree[i][1];
        if (!controllayout_Overlaps(pPlace, place)) {
            pPlace[CONTROLLAYOUT_PARRY] = place;
            return;
        }
    }
}

int CONTROLLAYOUT_CanHide(int nControl)
{
    return nControl == CONTROLLAYOUT_MAP ||
           (nControl >= CONTROLLAYOUT_EXTRA && nControl < CONTROLLAYOUT_EXTRA + CONTROLLAYOUT_EXTRA_COUNT);
}

int CONTROLLAYOUT_GetPercentMax(int nControl)
{
    return nControl == CONTROLLAYOUT_MAP ? CONTROLPLACE_PERCENT_MAX_MAP : CONTROLPLACE_PERCENT_MAX;
}

int CONTROLLAYOUT_FindExtraKey(int nCode)
{
    for (int i = 0; i < CONTROLLAYOUT_EXTRA_COUNT; i++) {
        if (s_aExtraKey[i].nCode == nCode) {
            return CONTROLLAYOUT_Get(CONTROLLAYOUT_EXTRA + i).bHidden ? -1 : i;
        }
    }
    return -1;
}

int CONTROLLAYOUT_GetExtraKey(int nExtra)
{
    return s_aExtraKey[nExtra].nCode;
}

const char *CONTROLLAYOUT_GetExtraKeyName(int nExtra)
{
    return s_aExtraKey[nExtra].szName;
}

void CONTROLLAYOUT_SetMapSize(int nWidth, int nHeight)
{
    s_nMapW = nWidth;
    s_nMapH = nHeight;
}

void CONTROLLAYOUT_GetSize(int nControl, int *pnWidth, int *pnHeight)
{
    *pnWidth = nControl == CONTROLLAYOUT_MAP ? s_nMapW : s_aDefault[nControl].nWidth;
    *pnHeight = nControl == CONTROLLAYOUT_MAP ? s_nMapH : s_aDefault[nControl].nHeight;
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
    int    w, h, nX, nY;
    UIRECT rect;

    CONTROLLAYOUT_GetSize(nControl, &w, &h);
    w = w * place.nPercent / 100;
    h = h * place.nPercent / 100;
    nX = controllayout_Clamp(place.nX, 0, nScreenW - nLeft - nRight - w);
    nY = controllayout_Clamp(place.nY, 0, nScreenH - nTop - nBottom - h);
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

    place.nPercent = (uint8_t)controllayout_Clamp(nPercent, CONTROLPLACE_PERCENT_MIN,
                                                  CONTROLLAYOUT_GetPercentMax(nControl));
    place.nOpacity = 100;
    place.bHidden = 0;
    CONTROLLAYOUT_GetSize(nControl, &w, &h);
    w = w * place.nPercent / 100;
    h = h * place.nPercent / 100;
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

/* The check sum at the end of the file; bWrite: puts it there. Result: it is the right one */
static int controllayout_Sum(uint8_t *pData, int nSize, int bWrite)
{
    const uint32_t nSum = controllayout_GetSum(pData, nSize - SUM_SIZE);
    int bSame = 1;

    for (int i = 0; i < SUM_SIZE; i++) {
        uint8_t *p = pData + nSize - SUM_SIZE + i;

        if (bWrite) {
            *p = (uint8_t)(nSum >> 8 * i);
        }
        bSame &= *p == (uint8_t)(nSum >> 8 * i);
    }
    return bSame;
}

/* Controls that the file does not have stay at their usual places */
static int controllayout_Parse(uint8_t *pData, int nSize)
{
    int nCount, nPlaceSize;

    if (nSize < HEADER_SIZE + SUM_SIZE || memcmp(pData, "I4CL", 4) != 0 || pData[4] < 1 || pData[4] > FILE_VERSION) {
        return 0;
    }
    nCount = pData[5];
    nPlaceSize = pData[4] == 1 ? PLACE_SIZE_1 : PLACE_SIZE;
    if (nCount > CONTROLLAYOUT_COUNT || nSize != HEADER_SIZE + nCount * nPlaceSize + SUM_SIZE ||
        !controllayout_Sum(pData, nSize, 0)) {
        return 0;
    }
    for (int i = 0; i < nCount; i++) {
        const uint8_t *p = pData + HEADER_SIZE + i * nPlaceSize;
        const int nX = p[2] | p[3] << 8, nY = p[4] | p[5] << 8;
        CONTROLPLACE place = s_aDefault[i].place;

        place.nEdge = p[0] & (CONTROLPLACE_RIGHT | CONTROLPLACE_BOTTOM);
        place.nPercent = p[1];
        place.nX = (int16_t)controllayout_Clamp(nX, 0, INT16_MAX);
        place.nY = (int16_t)controllayout_Clamp(nY, 0, INT16_MAX);
        if (nPlaceSize == PLACE_SIZE) {
            place.nOpacity = p[6];
            place.bHidden = p[7];
        }
        s_aPlace[i] = controllayout_Check(i, place);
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
    CONTROLLAYOUT_ClearParry(s_aPlace);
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
        p[6] = place.nOpacity;
        p[7] = place.bHidden;
    }
    memcpy(aData, "I4CL", 4);
    aData[4] = FILE_VERSION;
    aData[5] = CONTROLLAYOUT_COUNT;
    controllayout_Sum(aData, FILE_SIZE, 1);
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
