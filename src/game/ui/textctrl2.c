/* textctrl2.c - TEXTCTRL2_*, TEXTCTRLSYSTEM2_* (see textctrl.h). */
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/textctrl.h"
#include "game/ui/ui_extern.h"

#define TEXTCTRL2_LINE_MAX 256

int        TEXTCTRL2_nProcessLine;
TEXTCTRL2 *TEXTCTRLSYSTEM2_pPool;
uint8_t    TEXTCTRLSYSTEM2_nUsedInfo;

static int s_nSpaceWidth; /* 0x30311c of the font of the last TEXTCTRL2_Set */

/* COLOR_nValue index for the codes 'A'..'Y' (pointer table at 0x2c1530). */
static const uint8_t s_aCodeColor[25] = {
    27, 1, 2, 1, 1, 1, 11, 1, 1, 1, 1, 12, 28, 1, 7, 10, 29, 9, 3, 6, 1, 5, 0, 1, 8
};

/* Colour IDs of the game data: COLOR_nValue index (0x2c15f8) and code (0xad710). */
static const uint8_t s_aIDColor[16] = {27, 1, 9, 3, 8, 5, 7, 10, 0, 11, 1, 2, 6, 28, 12, 29};
static const char    s_aIDCode[] = "ABRSYVOPWGDCTMLQ";

/* 0x001f32b8 size 76 */
void TEXTCTRL2_Initialize(TEXTCTRL2 *pCtrl)
{
    if (pCtrl == NULL)
        return;
    pCtrl->szText = NULL;
    if (pCtrl->pLine != NULL) {
        MEM_Free(pCtrl->pLine);
        pCtrl->pLine = NULL;
    }
    if (pCtrl->pPage != NULL) {
        MEM_Free(pCtrl->pPage);
        pCtrl->pPage = NULL;
    }
    fvector_clear(&pCtrl->units);
}

/* 0x001f3304 size 244 */
void TEXTCTRL2_Set(TEXTCTRL2 *pCtrl, const char *szText, int nWidth, int nHeight, int nSpacing,
                   int bInstant, int nType, int64_t nColor, int nFont)
{
    int nLineHeight;

    if (pCtrl == NULL)
        return;
    if (nType == TEXTCTRL2_UNLIMITED)
        nHeight = 0xa00;
    memset(pCtrl, 0, sizeof(*pCtrl));
    pCtrl->szText = szText;
    pCtrl->nWidth = (uint16_t)nWidth;
    pCtrl->nHeight = (uint16_t)nHeight;
    pCtrl->nSpacing = (uint8_t)nSpacing;
    pCtrl->bInstant = (uint8_t)bInstant;
    pCtrl->bDone = bInstant != 0;
    pCtrl->nType = (uint8_t)nType;
    pCtrl->nColor = nColor;
    nLineHeight = (int)GRPX_GetFontHeight(nFont) + nSpacing;
    if (nLineHeight != 0)
        pCtrl->nVisibleLines = (uint16_t)((nHeight + nSpacing) / nLineHeight);
    pCtrl->nBoxColor = TEXTCTRL2_COLOR_NONE;
    pCtrl->nCaret = TEXTCTRL2_CARET_NONE;
    pCtrl->nFont = nFont;
    s_nSpaceWidth = GRPX_GetTextWidthWithFont(" ", 1, nFont);
    fvector_createex(&pCtrl->units, sizeof(TEXTUNIT), 16, 4);
    TEXTCTRL2_Process(pCtrl);
}

static void SetLine(TEXTLINE *pLine, const TEXTCTRL2 *pCtrl, int nPos, int64_t nColor)
{
    pLine->nStart = (uint16_t)nPos;
    pLine->nColor = nColor;
    pLine->nSavedColor = pCtrl->nSavedColor;
    pLine->bBox = pCtrl->bBox;
    pLine->nFirstUnit = (uint16_t)pCtrl->units.nCount;
}

/* 0x001f33f8 size 568 */
void TEXTCTRL2_Process(TEXTCTRL2 *pCtrl)
{
    TEXTLINE aLine[TEXTCTRL2_LINE_MAX];
    uint8_t aPage[TEXTCTRL2_LINE_MAX]; /* PORT: 128 in the original, unchecked */
    int nPages = 0;
    int nLines = 0;

    if (pCtrl->pLine != NULL) {
        MEM_Free(pCtrl->pLine);
        pCtrl->pLine = NULL;
    }
    if (pCtrl->pPage != NULL) {
        MEM_Free(pCtrl->pPage);
        pCtrl->pPage = NULL;
    }
    pCtrl->nLength = (uint16_t)strlen(pCtrl->szText);
    if (pCtrl->nLength != 0) {
        int nPos = 0;
        int64_t nColor = pCtrl->nColor;
        int nOnPage = 1; /* lines on the current page */

        memset(aLine, 0, sizeof(aLine));
        SetLine(&aLine[0], pCtrl, 0, nColor);
        nLines = 1;
        aPage[nPages++] = 0;
        while (nLines < TEXTCTRL2_LINE_MAX) {
            int nEnd;

            TEXTCTRL2_nProcessLine = nLines - 1;
            nEnd = TEXTCTRL2_LineProcess(pCtrl, &nPos, &nColor);
            if (nEnd == TEXTCTRL2_END_TEXT)
                break;
            SetLine(&aLine[nLines], pCtrl, nPos, nColor);
            if (nEnd == TEXTCTRL2_END_PAGE ||
                (pCtrl->nVisibleLines != 0 && nOnPage % pCtrl->nVisibleLines == 0)) {
                nOnPage = 0;
                aPage[nPages++] = (uint8_t)nLines;
            }
            nLines++;
            nOnPage++;
        }
        pCtrl->pLine = MEM_Malloc((size_t)nLines * sizeof(TEXTLINE));
        memcpy(pCtrl->pLine, aLine, (size_t)nLines * sizeof(TEXTLINE));
        pCtrl->pPage = MEM_Malloc((size_t)nPages);
        memcpy(pCtrl->pPage, aPage, (size_t)nPages);
    }
    pCtrl->nLineCount = (uint16_t)nLines;
    pCtrl->nPageCount = (uint16_t)nPages;
}

/* 0x001f3630 size 1784
 * Lays out one line from *pnPos and adds its display units. Returns
 * TEXTCTRL2_END_* (-1 for an unknown & code, which ends the line too) and
 * leaves *pnPos and *pnColor at the start of the next line. A word wider than
 * the control never fits: the line ends in front of it, again and again.
 *
 * The original has six more parameters for drawing the line while it is laid
 * out; its only caller passes zeros, so that mode is left out. */
int TEXTCTRL2_LineProcess(TEXTCTRL2 *pCtrl, int *pnPos, int64_t *pnColor)
{
    const char *szText = pCtrl->szText;
    int nPos = *pnPos;
    int nStart = nPos;
    int64_t nColor = *pnColor;
    int nLineWidth = 0;
    int nWidth = 0; /* of the next piece; stale for a lone & or $, as in the original */
    int bWholeWords = GetConfigLanguage() == 0;
    int nEnd = TEXTCTRL2_END_TEXT;

    while (szText[nPos] != '\0') {
        const char *p = szText + nPos;
        int nBytes = X_TEXTCTRL_GetCharByte((unsigned char)*p);

        if (*p == '&' && p[1] >= 'A' && p[1] <= 'Z') {
            if (p[1] != 'C') {
                if (p[1] == 'N')
                    nEnd = TEXTCTRL2_END_LINE;
                else if (p[1] == 'P')
                    nEnd = pCtrl->nType != TEXTCTRL2_SCROLL ? TEXTCTRL2_END_PAGE
                                                            : TEXTCTRL2_END_LINE;
                else
                    nEnd = -1;
                TEXTCTRL2_AddDisplayUnit(pCtrl, nStart, nPos - nStart, nColor, nEnd);
                nPos += 2;
                break;
            }
            TEXTCTRL2_AddDisplayUnit(pCtrl, nStart, nPos - nStart, nColor, TEXTCTRL2_END_CONTINUE);
            nPos += 2;
            nStart = nPos;
            if (!pCtrl->bBox) {
                pCtrl->nSavedColor = nColor;
                pCtrl->bBox = 1;
            } else {
                nColor = pCtrl->nSavedColor;
                pCtrl->bBox = 0;
                pCtrl->nBoxColor = TEXTCTRL2_COLOR_NONE;
            }
            continue;
        }
        if (*p == '$' && p[1] >= 'A' && p[1] <= 'Z') {
            TEXTCTRL2_AddDisplayUnit(pCtrl, nStart, nPos - nStart, nColor, TEXTCTRL2_END_CONTINUE);
            nPos += 2;
            nStart = nPos;
            nColor = p[1] == 'B' ? pCtrl->nColor : TEXTCTRL2_GetColorFromCode(p[1]);
            if (pCtrl->bBox) {
                if (pCtrl->nBoxColor == TEXTCTRL2_COLOR_NONE)
                    pCtrl->nBoxColor = nColor;
                else
                    nColor = pCtrl->nBoxColor;
            }
            continue;
        }
        if ((*p == '&' || *p == '$') && p[1] == *p) {
            nPos += 2;
            continue;
        }

        if (*p == ' ') {
            nWidth = nLineWidth != 0 ? s_nSpaceWidth : 0;
        } else if (*p != '&' && *p != '$') {
            if (bWholeWords && nBytes < 2) {
                while (p[nBytes] != '\0' && p[nBytes] != ' ' && p[nBytes] != '$' &&
                       p[nBytes] != '&')
                    nBytes++;
            }
            nWidth = GRPX_GetTextWidthWithFont(p, nBytes, pCtrl->nFont);
        }
        if (nLineWidth + nWidth > pCtrl->nWidth) {
            nEnd = TEXTCTRL2_END_LINE;
            TEXTCTRL2_AddDisplayUnit(pCtrl, nStart, nPos - nStart, nColor, nEnd);
            if (bWholeWords && *p == ' ' && p[1] != '\0') /* PORT: not at the start of the next line */
                nPos += nBytes;
            break;
        }
        nPos += nBytes;
        nLineWidth += nWidth;
    }
    if (nEnd == TEXTCTRL2_END_TEXT)
        TEXTCTRL2_AddDisplayUnit(pCtrl, nStart, nPos - nStart, nColor, nEnd);
    *pnPos = nPos;
    *pnColor = nColor;
    return nEnd;
}

/* 0x001f3d28 size 172 */
void TEXTCTRL2_AddDisplayUnit(TEXTCTRL2 *pCtrl, int nStart, int nLength, int64_t nColor,
                              int64_t nEnd)
{
    TEXTUNIT unit;

    if (nLength < 1)
        return;
    memset(&unit, 0, sizeof(unit));
    unit.nStart = (uint16_t)nStart;
    unit.nLength = (uint16_t)nLength;
    unit.nColor = nColor;
    unit.nWidth =
        (uint16_t)GRPX_GetTextWidthWithFont(pCtrl->szText + nStart, nLength, pCtrl->nFont);
    unit.nLine = (uint16_t)TEXTCTRL2_nProcessLine;
    unit.nEnd = nEnd;
    fvector_push_back(&pCtrl->units, &unit);
}

/* 0x001f3dd4 size 56 */
int TEXTCTRL2_GetColorFromCode(char cCode)
{
    if (cCode >= 'A' && cCode <= 'Y')
        return COLOR_nValue[s_aCodeColor[cCode - 'A']];
    return COLOR_nValue[1];
}

/* 0x001f3e0c size 176: draws szText up to and including the first visible
 * character at or after nFrom. Returns where to go on, -1 at the end. */
int TEXTCTRL2_DrawAsStep(const char *szText, int nFrom, int nTo, int x, int y, int nAlign,
                         int nFont)
{
    for (; nFrom < nTo && szText[nFrom] != '\0'; nFrom++) {
        if (szText[nFrom] != ' ') {
            int nLength = nFrom + X_TEXTCTRL_GetCharByte((unsigned char)szText[nFrom]);

            GRPX_DrawSubStringWithFont2(szText, nLength, x, y, nAlign, nFont);
            return nLength;
        }
    }
    return -1;
}

/* 0x001f3ebc size 580 */
void TEXTCTRL2_Draw(TEXTCTRL2 *pCtrl, int x, int y)
{
    int nLineHeight;
    int nBottom;
    int nLine;
    int nUnit;
    int nX = x;
    int bTyping;
    int bAtStep = 0;

    if (pCtrl->pLine == NULL)
        return;
    nLineHeight = (int)GRPX_GetFontHeight(pCtrl->nFont) + pCtrl->nSpacing;
    nLine = pCtrl->nCurrentLine;
    GRPX_SetClip(x, y, (int16_t)pCtrl->nWidth, pCtrl->nHeight);
    bTyping = !pCtrl->bInstant && !pCtrl->bDone;
    nBottom = y + pCtrl->nHeight;
    for (nUnit = pCtrl->pLine[nLine].nFirstUnit; nUnit < pCtrl->units.nCount; nUnit++) {
        const TEXTUNIT *pUnit = fvector_getelement(&pCtrl->units, nUnit);
        const char *szUnit = pCtrl->szText + pUnit->nStart;

        if (bTyping && pCtrl->nStepUnit == nUnit)
            bAtStep = 1;
        if (nLine < pUnit->nLine) {
            y += nLineHeight;
            if (y > nBottom)
                break;
            nLine++;
            nX = x;
        }
        GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)pUnit->nColor));
        if (bAtStep) {
            int nNext = TEXTCTRL2_DrawAsStep(szUnit, pCtrl->nStepChar, pUnit->nLength, nX, y,
                                             GRPX_ALIGN_LEFT, pCtrl->nFont);

            if (nNext != -1) {
                pCtrl->nStepChar = nNext;
                GRPX_ReSetClip();
                return;
            }
            pCtrl->nStepUnit = nUnit + 1;
            pCtrl->nStepChar = 0;
        }
        GRPX_DrawSubStringWithFont2(szUnit, pUnit->nLength, nX, y, GRPX_ALIGN_LEFT, pCtrl->nFont);
        nX += pUnit->nWidth;
        if (pUnit->nEnd == TEXTCTRL2_END_PAGE)
            break;
    }
    GRPX_ReSetClip();
    if (!pCtrl->bDone)
        pCtrl->bDone = 1;
}

/* 0x001f4100 size 4 */
void TEXTCTRL2_DrawScrollBar(void)
{
}

/* 0x001f4104 size 448 */
int TEXTCTRL2_KeyPressed(TEXTCTRL2 *pCtrl, int nKeyCode)
{
    int bOK = KEYSET_HasCodeImpl(nKeyCode, UIKEY_OK);
    int bUp = KEYSET_HasCodeImpl(nKeyCode, UIKEY_UP);
    int bDown = KEYSET_HasCodeImpl(nKeyCode, UIKEY_DOWN);

    if (!pCtrl->bInstant && !pCtrl->bDone && (bOK || bUp || bDown)) {
        pCtrl->bDone = 1;
        return 1;
    }
    if (pCtrl->nType == TEXTCTRL2_PAGE) {
        if (bDown) {
            TEXTCTRL2_MoveNextPage(pCtrl);
            return 1;
        }
        if (bUp) {
            TEXTCTRL2_MovePrevPage(pCtrl);
            return 1;
        }
        if (bOK && pCtrl->nCurrentPage < pCtrl->nPageCount - 1) {
            TEXTCTRL2_MoveNextPage(pCtrl);
            return 1;
        }
        return 0;
    }
    if (pCtrl->nType != TEXTCTRL2_SCROLL)
        return 0;
    if (bDown) {
        TEXTCTRL2_MoveNextLine(pCtrl);
        return 1;
    }
    if (bUp) {
        TEXTCTRL2_MovePrevLine(pCtrl);
        return 1;
    }
    return 0;
}

/* 0x001f42c4 size 36 */
void TEXTCTRL2_MoveNextLine(TEXTCTRL2 *pCtrl)
{
    if (pCtrl->nVisibleLines + pCtrl->nCurrentLine < pCtrl->nLineCount)
        pCtrl->nCurrentLine++;
}

/* 0x001f42e8 size 20 */
void TEXTCTRL2_MovePrevLine(TEXTCTRL2 *pCtrl)
{
    if (pCtrl->nCurrentLine != 0)
        pCtrl->nCurrentLine--;
}

/* Shows a page and starts typing it (inlined in the original). */
static void SetPage(TEXTCTRL2 *pCtrl, int nPage)
{
    pCtrl->nCurrentPage = (uint16_t)nPage;
    pCtrl->nCurrentLine = pCtrl->pPage[nPage];
    if (!pCtrl->bInstant) {
        pCtrl->nTypeLine = pCtrl->nCurrentLine;
        pCtrl->bDone = 0;
        pCtrl->nTypeCount = 0;
        pCtrl->nStepUnit = pCtrl->pLine[pCtrl->nCurrentLine].nFirstUnit;
        pCtrl->nStepChar = 0;
    }
}

/* 0x001f42fc size 84 */
void TEXTCTRL2_MoveNextPage(TEXTCTRL2 *pCtrl)
{
    if (pCtrl->nCurrentPage + 1 < pCtrl->nPageCount)
        SetPage(pCtrl, pCtrl->nCurrentPage + 1);
}

/* 0x001f4350 size 76 */
void TEXTCTRL2_MovePrevPage(TEXTCTRL2 *pCtrl)
{
    if (pCtrl->nCurrentPage != 0)
        SetPage(pCtrl, pCtrl->nCurrentPage - 1);
}

/* 0x001f439c size 28 */
void TEXTCTRL2_ResetPageIndex(TEXTCTRL2 *pCtrl)
{
    if (pCtrl->nCurrentPage != 0) {
        pCtrl->nCurrentPage = 0;
        pCtrl->nCurrentLine = pCtrl->pPage[0];
    }
}

/* 0x001f4654 size 32 */
int TEXTCTRL2_GetCodeFromColorID(unsigned nColorID)
{
    return nColorID < 16 ? s_aIDCode[nColorID] : 'D';
}

/* 0x001f4674 size 44 */
int TEXTCTRL2_GetColorFromColorID(unsigned nColorID)
{
    return COLOR_nValue[nColorID < 16 ? s_aIDColor[nColorID] : 1];
}

/* ---- TEXTCTRLSYSTEM2 ------------------------------------------------------ */

/* 0x001f43b8 size 48 */
int TEXTCTRLSYSTEM2_Create(void)
{
    TEXTCTRLSYSTEM2_pPool = MEM_Malloc(TEXTCTRLSYSTEM2_COUNT * sizeof(TEXTCTRL2));
    if (TEXTCTRLSYSTEM2_pPool == NULL)
        return 0;
    /* PORT: the original hands the garbage in the new block to MEM_Free */
    memset(TEXTCTRLSYSTEM2_pPool, 0, TEXTCTRLSYSTEM2_COUNT * sizeof(TEXTCTRL2));
    TEXTCTRLSYSTEM2_Initialize();
    return 1;
}

/* 0x001f43e8 size 160 */
void TEXTCTRLSYSTEM2_Initialize(void)
{
    int i;

    for (i = 0; i < TEXTCTRLSYSTEM2_COUNT; i++) {
        memset(&TEXTCTRLSYSTEM2_pPool[i].units, 0, sizeof(FVECTOR));
        TEXTCTRL2_Initialize(&TEXTCTRLSYSTEM2_pPool[i]);
    }
    TEXTCTRLSYSTEM2_nUsedInfo = 0;
}

/* 0x001f4488 size 160 */
void TEXTCTRLSYSTEM2_Destroy(void)
{
    int i;

    if (TEXTCTRLSYSTEM2_pPool != NULL) {
        for (i = 0; i < TEXTCTRLSYSTEM2_COUNT; i++)
            TEXTCTRL2_Initialize(&TEXTCTRLSYSTEM2_pPool[i]);
        MEM_Free(TEXTCTRLSYSTEM2_pPool);
        TEXTCTRLSYSTEM2_pPool = NULL;
    }
    TEXTCTRLSYSTEM2_nUsedInfo = 0;
}

/* 0x001f4528 size 164 */
int TEXTCTRLSYSTEM2_Allocate(void)
{
    int i;

    for (i = 0; i < TEXTCTRLSYSTEM2_COUNT; i++) {
        if (!(TEXTCTRLSYSTEM2_nUsedInfo & (1 << i))) {
            TEXTCTRLSYSTEM2_nUsedInfo |= (uint8_t)(1 << i);
            return i;
        }
    }
    return -1;
}

/* 0x001f45cc size 136 */
void TEXTCTRLSYSTEM2_Free(unsigned nIndex)
{
    if (nIndex >= TEXTCTRLSYSTEM2_COUNT)
        return;
    if (TEXTCTRLSYSTEM2_pPool != NULL)
        TEXTCTRL2_Initialize(&TEXTCTRLSYSTEM2_pPool[nIndex]);
    TEXTCTRLSYSTEM2_nUsedInfo &= (uint8_t)~(1 << nIndex);
}
