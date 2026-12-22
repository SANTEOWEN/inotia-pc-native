/* x_textctrl.c - X_TEXTCTRL_* (see textctrl.h). */
#include <string.h>

#include "game/ui/textctrl.h"
#include "game/ui/ui_extern.h"

#define X_TEXT_MAX 4096

/* Colours of the codes 'A'..'Y' (0xb3188). */
static const uint32_t s_aCodeColor[25] = {
    0xff0000bf, 0xff000000, 0xff00ff00, 0xff000000, 0xff000000, 0xff000000, 0xff808080,
    0xff000000, 0xff000000, 0xff000000, 0xff000000, 0xffc81200, 0xff00ff4e, 0xff000000,
    0xff006cff, 0xffc000ff, 0xff6b9ebd, 0xff0000ff, 0xffffb400, 0xffff7878, 0xff000000,
    0xffff009c, 0xffffffff, 0xff000000, 0xff00fffc
};

/* SGL_Texture_Text is an SGL_Texture (C++ single inheritance). */
static SGL_Texture *X_TEXTCTRL_GetTexture(const X_TEXTCTRL *pCtrl)
{
    return (SGL_Texture *)pCtrl->pImage;
}

/* 0x001524d4 size 68 */
void X_TEXTCTRL_InitTextControl(X_TEXTCTRL *pCtrl)
{
    if (pCtrl == NULL)
        return;
    memset(pCtrl, 0, sizeof(*pCtrl));
    pCtrl->nFont = 1;
    pCtrl->nColor = 0xff000000;
}

/* 0x00152518 size 348 */
void X_TEXTCTRL_SetTextControl(X_TEXTCTRL *pCtrl, const char *szText, int nWidth, int nAlign,
                               int nFont, unsigned nColor)
{
    int i;

    X_TEXTCTRL_DestroyTextControl(pCtrl);
    if (szText == NULL || nWidth < 1)
        return;
    pCtrl->nWidth = nWidth;
    pCtrl->bUsed = 1;
    pCtrl->nAlign = nAlign;
    pCtrl->nFont = nFont;
    pCtrl->nColor = nColor;
    X_TEXTCTRL_CreateImgString(pCtrl, szText);
    if (pCtrl->pImage == NULL) {
        pCtrl->nHeight = 0;
        return;
    }
    pCtrl->nHeight = GRPX_GetStringImageHeight(X_TEXTCTRL_GetTexture(pCtrl));
    if (pCtrl->nHeight < 1 || pCtrl->nLineCount < 1)
        return;
    /* line numbers to pixels, spreading the remainder over the lines */
    for (i = 0; i < pCtrl->nSpanCount; i++) {
        int nLine = pCtrl->aSpan[i].nY;

        pCtrl->aSpan[i].nY = nLine * (pCtrl->nHeight / pCtrl->nLineCount) +
                             nLine * (pCtrl->nHeight % pCtrl->nLineCount) / pCtrl->nLineCount;
    }
}

/* 0x00152674 size 228 */
void X_TEXTCTRL_DrawTextControl(X_TEXTCTRL *pCtrl, int x, int y)
{
    int nImageWidth;
    int i;

    if (!pCtrl->bUsed || pCtrl->pImage == NULL)
        return;
    nImageWidth = GRPX_GetStringImageWidth(X_TEXTCTRL_GetTexture(pCtrl));
    if (pCtrl->nAlign == GRPX_ALIGN_CENTER)
        x -= nImageWidth / 2;
    else if (pCtrl->nAlign == GRPX_ALIGN_RIGHT)
        x -= nImageWidth;
    GRPX_SetFontColor(pCtrl->nColor);
    GRPX_DrawStringImageEx(X_TEXTCTRL_GetTexture(pCtrl), x, y, 0, 0, pCtrl->nWidth,
                           pCtrl->nHeight, GRPX_ALIGN_LEFT);
    for (i = 0; i < pCtrl->nSpanCount; i++) {
        const X_TEXTSPAN *pSpan = &pCtrl->aSpan[i];

        GRPX_SetFontColor(pSpan->nColor);
        GRPX_DrawStringImageEx(X_TEXTCTRL_GetTexture(pCtrl), x + pSpan->nX, y + pSpan->nY, pSpan->nX,
                               pSpan->nY, pSpan->nW, pSpan->nH, GRPX_ALIGN_LEFT);
    }
}

/* 0x00152758 size 64 */
void X_TEXTCTRL_DestroyTextControl(X_TEXTCTRL *pCtrl)
{
    if (pCtrl != NULL && pCtrl->bUsed == 1)
        X_TEXTCTRL_DestroyImgString(pCtrl);
}

/* 0x001527b8 size 44 */
void X_TEXTCTRL_DestroyImgString(X_TEXTCTRL *pCtrl)
{
    if (pCtrl->pImage != NULL) {
        GRPX_DestroyStringImage(pCtrl->pImage);
        pCtrl->pImage = NULL;
    }
}

/* ---- layout for X_TEXTCTRL_CreateImgString -------------------------------- */

/* The renderer wraps the string image by itself; this follows its line breaks
 * to know where the coloured spans end up. */
typedef struct X_LAYOUT {
    X_TEXTCTRL *pCtrl;
    char  aText[X_TEXT_MAX]; /* the text without codes, "\r\n" for &N */
    char *szLine;            /* start of the current line in aText */
    char *pBreak;            /* where the line breaks when it gets too wide */
    int   nLine;
    int   nSpan;             /* the open or next span */
    int   bOpen;             /* a span is open */
    int   bBreakInSpan;      /* a break position was seen since it was opened */
    int   nLineWidth;
} X_LAYOUT;

static int Layout_GetLineWidth(const X_LAYOUT *pLayout)
{
    size_t nLength = strlen(pLayout->szLine);

    if (nLength == 0)
        return 0;
    return GRPX_GetTextWidthWithFont(pLayout->szLine, (int)nLength, pLayout->pCtrl->nFont);
}

/* Width of the current line, up to one character more than fits. */
static int Layout_GetWrappedWidth(const X_LAYOUT *pLayout)
{
    const X_TEXTCTRL *pCtrl = pLayout->pCtrl;

    return GRPX_GetTextWidthInRectWithFont(
        pLayout->szLine, (int)strlen(pLayout->szLine),
        pCtrl->nWidth + 1 + (int)GRPX_GetFontSize((unsigned)pCtrl->nFont), pCtrl->nFont);
}

static void Layout_NextSpan(X_LAYOUT *pLayout, int nWidth)
{
    X_TEXTSPAN *pSpan = &pLayout->pCtrl->aSpan[pLayout->nSpan];

    pSpan->nW = nWidth;
    pSpan->nH = (int)GRPX_GetFontHeight(pLayout->pCtrl->nFont);
    /* PORT: the original does not check the limit */
    if (pLayout->nSpan < X_TEXTCTRL_SPAN_MAX - 1)
        pLayout->nSpan++;
}

static void Layout_OpenSpan(X_LAYOUT *pLayout, char cColor)
{
    X_TEXTSPAN *pSpan = &pLayout->pCtrl->aSpan[pLayout->nSpan];

    pSpan->nX = Layout_GetLineWidth(pLayout);
    pSpan->nY = pLayout->nLine;
    pSpan->nColor = X_TEXTCTRL_GetColorFromCode(cColor);
    pLayout->bOpen = 1;
}

static void Layout_CloseSpan(X_LAYOUT *pLayout)
{
    int nWidth = 0;

    if (pLayout->szLine[0] != '\0')
        nWidth = Layout_GetLineWidth(pLayout) - pLayout->pCtrl->aSpan[pLayout->nSpan].nX;
    Layout_NextSpan(pLayout, nWidth);
    pLayout->bOpen = 0;
    pLayout->bBreakInSpan = 0;
}

/* An open span goes on at the start of the next line. When no break was seen
 * inside it, it moves there completely. */
static void Layout_WrapSpan(X_LAYOUT *pLayout, int nLineWidth)
{
    X_TEXTSPAN *aSpan = pLayout->pCtrl->aSpan;

    if (!pLayout->bOpen)
        return;
    if (pLayout->bBreakInSpan) {
        uint32_t nColor = aSpan[pLayout->nSpan].nColor;

        Layout_NextSpan(pLayout, nLineWidth - aSpan[pLayout->nSpan].nX);
        aSpan[pLayout->nSpan].nColor = nColor;
    }
    aSpan[pLayout->nSpan].nX = 0;
    aSpan[pLayout->nSpan].nY = pLayout->nLine + 1;
}

static void Layout_SetBreak(X_LAYOUT *pLayout, int nBytesBack)
{
    pLayout->pBreak = pLayout->aText + strlen(pLayout->aText) - nBytesBack;
    if (pLayout->bOpen)
        pLayout->bBreakInSpan = 1;
}

/* Appends one character; returns how far the line is over the width. */
static int Layout_AddChar(X_LAYOUT *pLayout, const char *pChar, int nBytes, int bWholeWords)
{
    int nMax = pLayout->pCtrl->nWidth;
    int nOver;

    strncat(pLayout->aText, pChar, (size_t)nBytes);
    pLayout->nLineWidth = Layout_GetWrappedWidth(pLayout);
    if (bWholeWords) {
        if (*pChar == '-' || *pChar == ' ')
            Layout_SetBreak(pLayout, 0);
        else if (pLayout->nLineWidth > nMax && pLayout->pBreak <= pLayout->szLine)
            Layout_SetBreak(pLayout, nBytes);
    } else if (pLayout->nLineWidth < 2 || pLayout->nLineWidth > nMax) {
        if (pLayout->nLineWidth > nMax && *pChar == ' ')
            Layout_SetBreak(pLayout, 1);
    } else if (pChar[1] != ' ') {
        Layout_SetBreak(pLayout, 0);
    }
    nOver = pLayout->nLineWidth - nMax;
    if (nOver <= 0)
        return 0;
    Layout_WrapSpan(pLayout, pLayout->nLineWidth);
    pLayout->nLine++;
    pLayout->nLineWidth = 0;
    pLayout->szLine = pLayout->pBreak;
    return nOver;
}

/* 0x001527e4 size 1744 */
void X_TEXTCTRL_CreateImgString(X_TEXTCTRL *pCtrl, const char *szText)
{
    X_LAYOUT layout;
    int nLanguage = GetConfigLanguage();
    /* English, French and German break lines at spaces and hyphens only */
    int bWholeWords = nLanguage == 0 || nLanguage == 5 || nLanguage == 6;
    int bBox = 0; /* between &C$X and &C */
    int nOver = 0;
    const char *p = szText;

    if (szText == NULL)
        return;
    memset(&layout, 0, sizeof(layout));
    layout.pCtrl = pCtrl;
    layout.szLine = layout.aText;
    layout.pBreak = layout.aText;

    while (*p != '\0') {
        int nBytes;

        if (*p == '$' && p[1] != '$') {
            if (p[1] == '\0') /* PORT: the original reads on past the end */
                break;
            if (!bBox) {
                if (p[1] != 'B')
                    Layout_OpenSpan(&layout, p[1]);
                else if (layout.bOpen)
                    Layout_CloseSpan(&layout);
            }
            p += 2;
            continue;
        }
        if (*p == '&' && p[1] == 'C') {
            if (bBox) {
                Layout_CloseSpan(&layout);
                bBox = 0;
                p += 2;
            } else {
                if (p[2] == '\0' || p[3] == '\0') /* PORT: as above */
                    break;
                Layout_OpenSpan(&layout, p[3]);
                bBox = 1;
                p += 4;
            }
            continue;
        }
        if (*p == '&' && p[1] == 'N') {
            size_t nLength = strlen(layout.aText);
            int    nWidth;

            if (nLength + 3 > sizeof(layout.aText)) /* PORT: __strncat_chk aborts */
                break;
            nWidth = layout.nLineWidth;
            if (nWidth == 0 && layout.bOpen && layout.bBreakInSpan)
                nWidth = Layout_GetWrappedWidth(&layout);
            Layout_WrapSpan(&layout, nWidth);
            layout.nLine++;
            layout.nLineWidth = 0;
            memcpy(layout.aText + nLength, "\r\n", 3);
            layout.szLine = layout.aText + nLength + 2;
            p += 2;
            continue;
        }
        if (*p == '$' || *p == '&') {
            /* $$ and && give one character; any other & is dropped */
            p++;
            if (*p == '\0')
                break;
        }
        nBytes = X_TEXTCTRL_GetCharByte((unsigned char)*p);
        if (strlen(layout.aText) + (size_t)nBytes + 1 > sizeof(layout.aText))
            break; /* PORT: as above */
        nOver = Layout_AddChar(&layout, p, nBytes, bWholeWords);
        while (nBytes > 0 && *p != '\0') { /* PORT: do not run past a cut-off character */
            p++;
            nBytes--;
        }
    }

    if (layout.nLineWidth > 0)
        layout.nLine++;
    if (layout.nLine > 1 && nOver > 0)
        layout.nLine++;
    pCtrl->nLineCount = layout.nLine;
    pCtrl->nSpanCount = layout.nSpan;
    pCtrl->pImage = NULL;
    if (layout.aText[0] != '\0')
        pCtrl->pImage = GRPX_CreateStringImage(layout.aText, pCtrl->nWidth, 0, pCtrl->nFont);
}

/* 0x00152eb4 size 44 */
uint32_t X_TEXTCTRL_GetColorFromCode(char cCode)
{
    if (cCode >= 'A' && cCode <= 'Y')
        return s_aCodeColor[cCode - 'A'];
    return 0xff000000;
}

/* 0x00152ee0 size 96 */
int X_TEXTCTRL_GetCharByte(unsigned c)
{
    if ((c & 0x80) == 0)
        return 1;
    if ((c & 0xe0) == 0xc0)
        return 2;
    if ((c & 0xf0) == 0xe0)
        return 3;
    if ((c & 0xf8) == 0xf0)
        return 4;
    return (c & 0xfc) == 0xf8 ? 5 : 6;
}
