/* util.c - UTIL_* helpers. Source: /tmp/work/decomp_raw/src/UTIL.c. */
#include "game/core/util.h"

#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"

uint8_t UTIL_bLoadeadUDID;
char    UTIL_pUDID[64];
char    UTIL_pPhoneNumber[16];

/* frame of the 4-direction walk animations: down, left, up, left (mirrored) */
static const int s_aDirectionFrame[4] = { 0, 1, 2, 1 };
/* frame of the 3-direction animations */
static const int s_aDirection3Frame[3] = { 0, 0, 1 };

/* 0x001c4978 size 12 */
void UTIL_SetRect(UTILRECT *pRect, int nX, int nY, int nW, int nH)
{
    pRect->nX = nX;
    pRect->nY = nY;
    pRect->nW = nW;
    pRect->nH = nH;
}

/* 0x001c4984 size 132: grows pRect to the bounding box of both. */
void UTIL_AddRect(UTILRECT *pRect, const UTILRECT *pAdd)
{
    int nX0 = pRect->nX < pAdd->nX ? pRect->nX : pAdd->nX;
    int nY0 = pRect->nY < pAdd->nY ? pRect->nY : pAdd->nY;
    int nX1 = pRect->nX + pRect->nW;
    int nY1 = pRect->nY + pRect->nH;

    if (pAdd->nX + pAdd->nW > nX1)
        nX1 = pAdd->nX + pAdd->nW;
    if (pAdd->nY + pAdd->nH > nY1)
        nY1 = pAdd->nY + pAdd->nH;
    pRect->nX = nX0;
    pRect->nY = nY0;
    pRect->nW = nX1 - nX0;
    pRect->nH = nY1 - nY0;
}

/* 0x001f60f4 size 248
 * Target priority: 0 when out of nRange, otherwise nRange - distance, plus 8
 * (target mostly straight ahead) or 4 (mostly sideways) when the target lies
 * in nDirection. */
int UTIL_GetTargetScore(int nX, int nY, int nTX, int nTY, int nDirection, int nRange)
{
    int nDistance = MATH_GetDistance(nX, nY, nTX, nTY);
    int nScore;
    int nDX, nDY;
    int nAhead, nSide;

    if (nDistance > nRange)
        return 0;
    nScore = nRange - nDistance;
    nDX = nTX - nX;
    nDY = nTY - nY;
    switch (nDirection) {
    case DIR_DOWN:  if (nDY < 1) return nScore;  nAhead = nDY; nSide = nDX; break;
    case DIR_LEFT:  if (nDX >= 0) return nScore; nAhead = nDX; nSide = nDY; break;
    case DIR_UP:    if (nDY >= 0) return nScore; nAhead = nDY; nSide = nDX; break;
    case DIR_RIGHT: if (nDX < 1) return nScore;  nAhead = nDX; nSide = nDY; break;
    default:        return nScore;
    }
    return nScore + (MATH_Abs(nAhead) > MATH_Abs(nSide) ? 8 : 4);
}

/* 0x001f61ec size 324
 * Applies an operator from the data tables: 1 set, 2 add, 3 subtract,
 * 4 multiply, 5 divide, 6 per mille of it, 7 add per mille, 8 subtract per mille, 9 power. */
int UTIL_Calculate(int nOp, int nValue, int nOperand)
{
    unsigned nResult;
    int i;

    switch (nOp) {
    case 1: return nOperand;
    case 2: return (int)((unsigned)nOperand + (unsigned)nValue);
    case 3: return (int)((unsigned)nValue - (unsigned)nOperand);
    case 4: return (int)((unsigned)nOperand * (unsigned)nValue);
    case 5: return nOperand != 0 ? nValue / nOperand : 0;
    case 6: return (int)((unsigned)nOperand * (unsigned)nValue) / 1000;
    case 7: return (int)((unsigned)(nOperand + 1000) * (unsigned)nValue) / 1000;
    case 8: return (int)((unsigned)(1000 - nOperand) * (unsigned)nValue) / 1000;
    case 9:
        if (nOperand < 1)
            return 1;
        nResult = 1;
        for (i = 0; i < nOperand; i++)
            nResult *= (unsigned)nValue;
        return (int)nResult;
    default:
        return nValue;
    }
}

/* 0x001f6330 size 80: 4-way direction from (nX,nY) towards (nTX,nTY). */
int UTIL_GetDirection(int nX, int nY, int nTX, int nTY)
{
    int nDirection = nTX - nX > 0 ? DIR_RIGHT : DIR_LEFT;

    if (MATH_Abs(nTX - nX) <= MATH_Abs(nTY - nY))
        nDirection = nTY - nY > 0 ? DIR_DOWN : DIR_UP;
    return nDirection;
}

/* 0x001f6380 size 76 */
void UTIL_GetCoordFromDirection(int nX, int nY, int nDirection, int nDistance, int *pnX, int *pnY)
{
    switch (nDirection) {
    case DIR_DOWN:  nY += nDistance; break;
    case DIR_LEFT:  nX -= nDistance; break;
    case DIR_UP:    nY -= nDistance; break;
    case DIR_RIGHT: nX += nDistance; break;
    default: break;
    }
    *pnX = nX;
    *pnY = nY;
}

/* 0x001f63cc size 32 */
int UTIL_GetDirectionFrame(unsigned nDirection)
{
    if (nDirection < 4)
        return s_aDirectionFrame[nDirection];
    return 2;
}

/* 0x001f63ec size 40: ids 0x7e..0x84 except 0x80 are type 2, so is
 * everything above 0x83; the rest type 1. Meaning of nID not known yet. */
int UTIL_GetDirectionType(int nID)
{
    if (nID == 0x80)
        return 1;
    if ((unsigned)(nID - 0x7e) <= 4)
        return 2;
    return nID > 0x83 ? 2 : 1;
}

/* 0x001f6414 size 148
 * Returns the 4-way direction; *pnSub gets a second value whose meaning is
 * not known yet (computed exactly as the original, including comparing nTY
 * with nTX). */
int UTIL_GetDirectionEx(int nX, int nY, int nTX, int nTY, int *pnSub)
{
    int nDirection;

    if (MATH_Abs(nTX - nX) > MATH_Abs(nTY - nY)) {
        *pnSub = nX < nTX;
        nDirection = nTX <= nX ? DIR_LEFT : DIR_RIGHT;
    } else if (nY < nTY) {
        *pnSub = nTY < nTX;
        nDirection = DIR_DOWN;
    } else {
        *pnSub = nTY < nTX ? 3 : 2;
        nDirection = DIR_UP;
    }
    return nDirection;
}

/* 0x001f64a8 size 140
 * Animation frame for a direction and whether it is drawn mirrored. nType 0:
 * left mirrors right; nType 1: right mirrors left; other: 3 directions. */
int UTIL_GetDirectionFrameEx(int nType, unsigned nDirection, unsigned nDirection3, uint8_t *pbFlip)
{
    if (nType == 0 || nType == 1) {
        if (nDirection > 3) {
            *pbFlip = 0;
            return 2;
        }
        *pbFlip = (uint8_t)(nDirection == (nType == 0 ? (unsigned)DIR_LEFT : (unsigned)DIR_RIGHT));
        return s_aDirectionFrame[nDirection];
    }
    if (nDirection3 > 2) {
        *pbFlip = 1;
        return 1;
    }
    *pbFlip = (uint8_t)(nDirection3 == 1);
    return s_aDirection3Frame[nDirection3];
}

/* 0x001f6534 size 92: index of nValue in pArray, appended if missing; -1 if full. */
int UTIL_AddUniqueToArray(int16_t *pArray, int *pnCount, int nMax, int16_t nValue)
{
    int nCount = *pnCount;
    int i;

    for (i = 0; i < nCount; i++)
        if (pArray[i] == nValue)
            return i;
    if (nCount < nMax) {
        pArray[nCount] = nValue;
        *pnCount = nCount + 1;
        return nCount;
    }
    return -1;
}

/* 0x001f6590 size 140: reads a private file whole into MEM. */
int UTIL_ReadFile(const char *szName, uint8_t **ppData, int *pnSize)
{
    int hFile = FILE_Open(szName, 1, 1);
    int nSize;

    if (hFile < 0)
        return 0;
    nSize = FILE_GetSizeFromHandle(hFile);
    if (nSize > 0) {
        *ppData = (uint8_t *)MEM_Malloc((size_t)nSize);
        if (*ppData == NULL) {
            FILE_Close(hFile);
            return 0;
        }
        FILE_Read(hFile, *ppData, nSize);
    }
    FILE_Close(hFile);
    *pnSize = nSize;
    return 1;
}

/* 0x001f661c size 420
 * Whether the block at (nBX,nBY) (radius nRadius) blocks the move from
 * (nX1,nY1) to (nX2,nY2): it must lie ahead of the start and within nRadius
 * of either end point. For diagonal moves the original compares nX1 with
 * nBY (not nBX); kept as is. */
int UTIL_IsBlockedAsBlock(int nX1, int nY1, int nX2, int nY2, int nBX, int nBY, int nRadius)
{
    int bAhead;

    if (nX1 == nX2) {
        if (nY1 == nY2)
            return 0;
        bAhead = nY1 < nY2 ? nBY > nY1 : nBY < nY1;
    } else if (nY1 == nY2) {
        bAhead = nX1 < nX2 ? nBX > nX1 : nBX < nX1;
    } else {
        int bAheadX = nX1 < nX2 ? nX1 < nBY : nBY < nX1;
        int bAheadY = nY1 < nY2 ? nBY > nY1 : nBY < nY1;
        bAhead = bAheadX || bAheadY;
    }
    if (!bAhead)
        return 0;
    return MATH_GetDistance(nX1, nY1, nBX, nBY) < nRadius ||
           MATH_GetDistance(nX2, nY2, nBX, nBY) < nRadius;
}

static void util_Reverse(char *s, int nLength)
{
    int i, j;

    for (i = 0, j = nLength - 1; i < j; i++, j--) {
        char c = s[i];
        s[i] = s[j];
        s[j] = c;
    }
}

/* 0x001f67c0 size 128: decimal; a negative value yields one character, as in the original. */
void UTIL_Itoa(int nValue, char *szOut)
{
    int n = 0;
    int bMore;

    do {
        szOut[n++] = (char)('0' + nValue % 10);
        bMore = nValue > 9;
        nValue = (int)((unsigned)nValue / 10);
    } while (bMore);
    szOut[n] = '\0';
    util_Reverse(szOut, n);
}

/* 0x001f6840 size 224: decimal with a ',' every three digits. */
void UTIL_ItoaAsCurrency(int nValue, char *szOut)
{
    int n = 0;
    int nDigits = 0;
    int bMore;

    do {
        szOut[n++] = (char)('0' + nValue % 10);
        nDigits++;
        bMore = nValue > 9;
        if (bMore && nDigits % 3 == 0)
            szOut[n++] = ',';
        nValue = (int)((unsigned)nValue / 10);
    } while (bMore);
    szOut[n] = '\0';
    util_Reverse(szOut, n);
}

/* 0x001f6920 size 96: sum of nCount rolls in [min,max]. */
int UTIL_PlayDiceEx(int nMin, int nMax, int nCount)
{
    int nLow = nMin < nMax ? nMin : nMax;
    int nHigh = nMin < nMax ? nMax : nMin;
    int nSum = 0;

    for (; nCount > 0; nCount--)
        nSum += MATH_GetRandom(nLow, nHigh);
    return nSum;
}

/* 0x001f6980 size 120: average of nCount rolls in [min,max]. */
int UTIL_PlayDice(int nMin, int nMax, int nCount)
{
    if (nCount == 0)
        return 0;
    return UTIL_PlayDiceEx(nMin, nMax, nCount) / nCount;
}

/* 0x001f69f8 size 44: bits nLowBit..nHighBit of nValue (arithmetic shift). */
int UTIL_GetBitValue(int nValue, int nHighBit, int nLowBit)
{
    unsigned nMask;

    if (nHighBit == 31 && nLowBit == 0)
        return nValue;
    nMask = ~(~0u << ((nHighBit - nLowBit + 1) & 31));
    return (int)((unsigned)(nValue >> (nLowBit & 31)) & nMask);
}

/* 0x001f6a24 size 68 */
int UTIL_SetBitValue(int nValue, int nHighBit, int nLowBit, int nField)
{
    unsigned nMask;
    unsigned nShift = (unsigned)nLowBit & 31;

    if (nHighBit == 31 && nLowBit == 0)
        return nField;
    nMask = ~(~0u << ((nHighBit - nLowBit + 1) & 31));
    return (int)(((unsigned)nValue & ~(nMask << nShift)) | ((unsigned)nField & nMask) << nShift);
}

/* 0x001f6a68 size 20 */
int UTIL_GetNextNumber(int n, int nModulo)
{
    if (nModulo == 0)
        return n;
    return (n + 1) % nModulo;
}

/* 0x001f6a7c size 24 */
int UTIL_GetPreviousNumber(int n, int nModulo)
{
    if (nModulo == 0)
        return n;
    return (n + nModulo - 1) % nModulo;
}

/* 0x001f6a94 size 76 */
int UTIL_IsOverlappedRectangle(const UTILBOX *a, const UTILBOX *b)
{
    return a->nX1 < b->nX2 && b->nX1 < a->nX2 && a->nY1 < b->nY2 && b->nY1 < a->nY2;
}

/* 0x001f6b2c size 120 */
int UTIL_GetIntersectionArea(const UTILBOX *a, const UTILBOX *b)
{
    int nX1, nX2, nY1, nY2;

    if (b->nX1 > a->nX2 || a->nX1 > b->nX2 || b->nY1 > a->nY2 || a->nY1 > b->nY2)
        return 0;
    nX1 = a->nX1 > b->nX1 ? a->nX1 : b->nX1;
    nX2 = a->nX2 < b->nX2 ? a->nX2 : b->nX2;
    nY1 = a->nY1 > b->nY1 ? a->nY1 : b->nY1;
    nY2 = a->nY2 < b->nY2 ? a->nY2 : b->nY2;
    return (nY2 - nY1) * (nX2 - nX1);
}

/* 0x001f6ba4 size 384
 * Direction from box a to box b. Separated boxes: the axis with a gap wins;
 * with gaps on both axes the x direction wins when its gap is the smaller
 * one (as in the original). Overlapping or touching boxes: centre to centre. */
int UTIL_GetRectDirection(const UTILBOX *a, const UTILBOX *b)
{
    int nGapX = 0, nGapY = 0;
    int nDirX = DIR_LEFT, nDirY = DIR_UP;

    if (!UTIL_IsOverlappedRectangle(a, b)) {
        if (a->nX1 > b->nX2) {
            nGapX = a->nX1 - b->nX2;
            nDirX = DIR_LEFT;
        } else if (a->nX2 < b->nX1) {
            nGapX = b->nX1 - a->nX2;
            nDirX = DIR_RIGHT;
        }
        if (a->nY1 > b->nY2) {
            nGapY = a->nY1 - b->nY2;
            nDirY = DIR_UP;
        } else if (a->nY2 < b->nY1) {
            nGapY = b->nY1 - a->nY2;
            nDirY = DIR_DOWN;
        }
        if (nGapX != 0 || nGapY != 0) {
            if (nGapX == 0)
                return nDirY;
            if (nGapY == 0)
                return nDirX;
            return nGapX <= nGapY ? nDirX : nDirY;
        }
    }
    return UTIL_GetDirection(a->nX1 + ((a->nX2 - a->nX1) >> 1), a->nY1 + ((a->nY2 - a->nY1) >> 1),
                             b->nX1 + ((b->nX2 - b->nX1) >> 1), b->nY1 + ((b->nY2 - b->nY1) >> 1));
}

/* 0x001f6d24 size 72: a fixed dummy id on Android. */
char *UTIL_GetUDID(void)
{
    if (!UTIL_bLoadeadUDID) {
        memcpy(UTIL_pUDID, "01000000000", 12);
        UTIL_bLoadeadUDID = 1;
    }
    return UTIL_pUDID;
}

/* 0x001f6d6c size 32 */
int UTIL_LoadPhoneNumber(char *szOut)
{
    memcpy(szOut, "00000000000", 12);
    return 0;
}

/* 0x001f6d8c size 12 */
char *UTIL_GetPhoneNumber(void)
{
    return UTIL_pPhoneNumber;
}

/* 0x001f6d98 size 156: gap between two boxes in 8-pixel units. */
int UTIL_GetRectDistance(const UTILBOX *a, const UTILBOX *b)
{
    int nGapX = 0, nGapY = 0;

    if (UTIL_IsOverlappedRectangle(a, b))
        return 0;
    if (a->nX1 > b->nX2)
        nGapX = a->nX1 - b->nX2;
    else if (a->nX2 < b->nX1)
        nGapX = b->nX1 - a->nX2;
    if (a->nY1 > b->nY2)
        nGapY = a->nY1 - b->nY2;
    else if (a->nY2 < b->nY1)
        nGapY = b->nY1 - a->nY2;
    return (nGapY >> 3) + (nGapX >> 3);
}

/* 0x001f6e34 size 24: a byte >= 0x80 starts a 2-byte character. */
int UTIL_GetNextTextIndex(const char *szText, int nIndex)
{
    return nIndex + ((signed char)szText[nIndex] < 0 ? 2 : 1);
}

/* 0x001f6e4c size 196: copies szText, cut to nMaxWidth pixels with "...". */
void UTIL_GetDisplayText(const char *szText, char *szOut, int nMaxWidth)
{
    int nEllipsis;
    int n;

    if (FONT_GetStringWidth(szText) <= nMaxWidth) {
        strcpy(szOut, szText);
        return;
    }
    nEllipsis = FONT_GetStringWidth("...");
    n = UTIL_GetNextTextIndex(szText, 0);
    while (FONT_GetSubStringWidth(szText, 0, n) < nMaxWidth - nEllipsis)
        n = UTIL_GetNextTextIndex(szText, n);
    memcpy(szOut, szText, (size_t)n);
    memcpy(szOut + n, "...", 4);
}

/* 0x001f6f10 size 84 */
int UTIL_CopyText(char **pszOut, char *szText, unsigned nFlags)
{
    if (pszOut == NULL)
        return 0;
    if (nFlags & UTIL_TEXT_COPY) {
        char *szCopy = (char *)MEM_Malloc(strlen(szText) + 1);

        if (szCopy == NULL)
            return 0;
        szText = strcpy(szCopy, szText);
    }
    *pszOut = szText;
    return 1;
}

/* 0x001f6f64 size 52 */
void UTIL_ReleaseText(char **pszText, unsigned nFlags)
{
    if (pszText == NULL)
        return;
    if (nFlags & UTIL_TEXT_OWNED)
        MEM_Free(*pszText);
    *pszText = NULL;
}

/* 0x001f6f98 size 76: whether the text contains a space. */
int UTIL_IsSpaceText(const char *szText)
{
    int n = (int)strlen(szText);
    int i;

    for (i = 0; i < n; i++)
        if (szText[i] == ' ')
            return 1;
    return 0;
}

/* 0x001f6fe4 size 92 */
int UTIL_LoadSpriteListFromResource(const char *szName, SPR **ppList, int nFirst, int nCount)
{
    intptr_t hRes = RES_LoadToHeap(szName, NULL);
    int bOk;

    if (RES_IsError(hRes))
        return 0; /* the original passes the error code on to CS_GETDPTR */
    bOk = SNASYS_LoadSpriteListFromMemory((const uint8_t *)hRes, ppList, nFirst, nCount);
    CS_knlFree((void *)hRes);
    return bOk;
}

/* "1" -> 1, other -> 0, property missing -> -1 */
static int util_GetFlagProperty(const char *szName)
{
    char szValue[128];

    if (CS_knlGetSystemProperty(szName, szValue, sizeof szValue) != 0)
        return -1;
    return szValue[0] == '1';
}

/* 0x001f715c size 108 */
int UTIL_CheckDSLock(void)
{
    return util_GetFlagProperty("DS_LOCK");
}

/* 0x001f71c8 size 128: like the others, plus "2" -> 2. */
int UTIL_CheckRoamig(void)
{
    char szValue[128];

    if (CS_knlGetSystemProperty("ROAMING_AREA", szValue, sizeof szValue) != 0)
        return -1;
    if (szValue[0] == '2')
        return 2;
    return szValue[0] == '1';
}

/* 0x001f7248 size 108 */
int UTIL_CheckAirplane(void)
{
    return util_GetFlagProperty("AIRPLANE_MODE");
}

/* 0x001f72b4 size 8 */
int UTIL_CheckNetworkDisable(void)
{
    return 0;
}

/* 0x001f74c0 size 12 */
void UTIL_StopWatch_Reset(UTILSTOPWATCH *pWatch)
{
    pWatch->nStart = 0;
    pWatch->nElapsed = 0;
    pWatch->nCount = 0;
}

/* 0x001f74cc size 48 */
void UTIL_StopWatch_Start(UTILSTOPWATCH *pWatch)
{
    pWatch->nCount++;
    pWatch->nStart = CS_knlCurrentTime();
}

/* 0x001f74fc size 44 */
void UTIL_StopWatch_Stop(UTILSTOPWATCH *pWatch)
{
    int64_t nNow = CS_knlCurrentTime();

    pWatch->nElapsed = nNow - pWatch->nStart;
    pWatch->nStart = nNow;
}

/* 0x001f7528 size 244 */
void UTIL_StopWatch_Draw(UTILSTOPWATCH *pWatch, int bOnScreen, int nX, int nY)
{
    char szText[64];

    CS_knlSprintk(szText, "[%d] %u ms", pWatch->nCount, (unsigned)pWatch->nElapsed);
    CS_knlPrintk("%s", szText);
    if (bOnScreen) {
        GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
        GRP_FillRect(nX, nY, 0x30, 0x10);
        GRP_nColor = GRP_procGetPixelFromRGB(0xff, 0xff, 0);
        GRP_DrawString(szText, nX, nY, 0);
        GRP_Flush();
    }
}

/* 0x001f761c size 4 */
void UTIL_Sleep(void)
{
}
