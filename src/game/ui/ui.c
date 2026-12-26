/* UI_*: drawing helpers and small services shared by all screens. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game/core/util.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"

#define UI_BUTTONIMG_COUNT 5
#define IMAGE_FRAME        15 /* IMGSYS: window frames, round corners */

/* UI_DrawProcessing: SNASYS pack 8 */
#define PACK_LOADING       8
#define FRAME_LOADING      0x261
#define SPRITE_DOT_ON      0x19b
#define SPRITE_DOT_OFF     0x19c
#define SPRITE_LOGO        0xfb

typedef struct POPUPPROCESSINFO {
    int64_t nCommand; /* UIPOPUPPROCESS_* */
    int64_t nID;
} POPUPPROCESSINFO;

uint16_t   UI_nNetBoxFrameW;
uint16_t   UI_nNetBoxFrameH;
int16_t    UI_nNetBoxFrameX;
int16_t    UI_nNetBoxFrameY;
SCROLLTEXT UI_NetBoxScrollText;
int        UI_nNetTimer;

static uint8_t g_bRefreshLCD;                       /* 0x2e082c */
static ARRAY   g_arrPopupProcess;                   /* 0x2e0830 POPUPPROCESSINFO */
static int64_t g_anButtonImg[UI_BUTTONIMG_COUNT];   /* 0x2e0850 */

static void UI_SetColorRGB(int r, int g, int b)
{
    GRP_nColor = GRP_procGetPixelFromRGB(r, g, b);
}

static void UI_SetColorPixel(int nColor)
{
    GRP_nColor = (uint64_t)(int64_t)nColor;
}

/* 0x14ff2c size 12 */
void UI_SetRefreshLCDFlag(int bRefresh)
{
    g_bRefreshLCD = (uint8_t)bRefresh;
}

/* 0x14ff38 size 12 */
int UI_GetRefreshLCDFlag(void)
{
    return g_bRefreshLCD;
}

/* 0x14ff44 size 208 */
ControlObject *UI_CreateGroupBaseControl(ControlObject *pParent, int64_t x, int64_t y, int64_t w,
                                         int64_t h)
{
    ControlObject *pGroup;

    if (pParent == NULL)
        return NULL;
    pGroup = ControlObject_AddControlObject(pParent, 0, 0, 0, 0);
    ControlObject_SetRect(pGroup, x, y, w, h);
    TouchHandle_UnuseControlEventSelect(pGroup);
    TouchHandle_UnuseControlEventDrop(pGroup);
    TouchHandle_UnuseControlEventMove(pGroup);
    TouchHandle_UnuseControlEventOn(pGroup);
    TouchHandle_UnuseControlEventFocus(pGroup);
    TouchHandle_UnuseControlEventMovePointer(pGroup);
    return pGroup;
}

/* 0x150014 size 44 */
int UI_IsCursor(const ControlObject *pControl)
{
    return ControlObject_GetCursor(ControlObject_GetParent(pControl)) == pControl;
}

/* 0x150040 size 116 */
int64_t UI_GetChildIndex(const ControlObject *pControl, ControlObject *pParent)
{
    LINKEDLISTITEM *pItem;
    int64_t         nIndex = 0;

    if (ControlObject_GetParent(pControl) != pParent)
        return -1;
    for (pItem = LINKEDLIST_getHead(ControlObject_GetChildList(pParent)); pItem != NULL;
         pItem = pItem->pNext) {
        if (LINKEDLISTITEM_getData(pItem) == pControl)
            return nIndex;
        nIndex++;
    }
    return -1;
}

/* 0x1500b4 size 24 */
void UI_PopupProcessCreate(void)
{
    Array_Create(&g_arrPopupProcess, sizeof(POPUPPROCESSINFO), 5, NULL);
}

/* 0x1500cc size 12 */
void UI_PopupProcessDestroy(void)
{
    Array_Destroy(&g_arrPopupProcess);
}

/* 0x1500d8 size 224 */
int UI_PopupProcess(void)
{
    if (Array_GetCount(&g_arrPopupProcess) == 0)
        return 0;
    while (Array_GetCount(&g_arrPopupProcess) != 0) {
        /* a copy: an Init proc may add to the queue, which can move it */
        POPUPPROCESSINFO info = *(const POPUPPROCESSINFO *)Array_GetData(&g_arrPopupProcess);
        POPUPSTATE      *pState;

        switch (info.nCommand) {
        case UIPOPUPPROCESS_PUSH:
            POPUPSTATE_SetClearDrawFlag(POPUPSTATE_Push(info.nID), 0);
            break;
        case UIPOPUPPROCESS_PUSH_DRAW:
            pState = POPUPSTATE_Push(info.nID);
            if (pState != NULL && pState->fpProcess != NULL) /* PORT: NULL check of pState */
                pState->fpProcess();
            break;
        case UIPOPUPPROCESS_POP:
            POPUPSTATE_Pop();
            break;
        case UIPOPUPPROCESS_CLEAR:
            POPUPSTATE_Clear();
            break;
        default:
            break;
        }
        Array_Delete(&g_arrPopupProcess, 0, 1);
    }
    return 1;
}

/* 0x1501b8 size 164: opening the popup that is first in the queue again is
 * ignored */
void UI_SetPopupProcessInfo(int64_t nCommand, int64_t nID)
{
    POPUPPROCESSINFO info = { nCommand, nID };

    if ((nCommand == UIPOPUPPROCESS_PUSH || nCommand == UIPOPUPPROCESS_PUSH_DRAW) &&
        Array_GetCount(&g_arrPopupProcess) != 0) {
        const POPUPPROCESSINFO *pFirst = Array_GetData(&g_arrPopupProcess);

        if (pFirst->nCommand == nCommand && pFirst->nID == nID)
            return;
    }
    Array_Add(&g_arrPopupProcess, &info);
}

/* 0x15025c size 72 */
int64_t UI_GetTextHeight(int64_t nLines, int64_t nSpacing, int nFont)
{
    if (nLines < 1)
        return 0;
    return (nLines - 1) * nSpacing + GRPX_GetFontHeight(nFont) * nLines;
}

/* 0x1502a4 size 388 */
void UI_DrawScrollBar(int x, int64_t y, int64_t nLength, int64_t nPos, int64_t nContent,
                      int64_t nView, int64_t nType, int64_t nArg)
{
    int64_t nRange = nContent - nView;
    int64_t nKnob;
    int64_t nRate;
    int64_t nKnobY;

    (void)nArg;
    if (nRange <= 0)
        return;
    if (nType == 0) {
        GRPX_FillRect(x, (int)y, 2, (int)nLength, (int)0xff1e3140);
        nKnob = 40;
    } else {
        if (nType == 3) {
            UI_SetColorRGB(0x5b, 0x5b, 0x5b);
            GRP_FillRect(x, (int)y, 3, (int)nLength);
        }
        return; /* the original works out a knob it does not draw */
    }
    nRate = (nLength - nKnob) * 100 / nRange;
    if (nPos * 2 > nRange) /* from the nearer end, to end exactly there */
        nKnobY = y + nLength - nKnob - nRate * (nRange - nPos) / 100;
    else
        nKnobY = y + nRate * nPos / 100;
    GRPX_FillRect(x, (int)nKnobY, 2, (int)nKnob, (int)0xff4398e6);
}

/* 0x14293c size 44: nAlignV 2 the middle, 3 the lower edge, else the top is at y */
void MW_Graphic_DrawString(int64_t x, int64_t y, const char *szText, int64_t nAlignH,
                           int64_t nAlignV)
{
    if (nAlignV == 2)
        y -= 6;
    else if (nAlignV == 3)
        y -= 12;
    GRP_DrawString(szText, (int)x, (int)y, (int)nAlignH);
}

/* 0x150428 size 44 */
void UI_DrawString(const char *szText, int64_t x, int64_t y, int64_t nColor)
{
    UI_DrawStringHAlign(szText, x, y, nColor, GRP_ALIGN_LEFT);
}

/* 0x150454 size 148 */
void UI_DrawNo(int64_t nNumber, int64_t x, int64_t y, int64_t nColor)
{
    UI_DrawNoHAlign(nNumber, x, y, nColor, GRP_ALIGN_LEFT);
}

/* 0x1504e8 size 44 */
void UI_DrawStringHAlign(const char *szText, int64_t x, int64_t y, int64_t nColor, int64_t nAlign)
{
    GRP_nColor = (uint64_t)nColor;
    MW_Graphic_DrawString(x, y, szText, nAlign, 4);
}

/* 0x150514 size 160 */
void UI_DrawNoHAlign(int64_t nNumber, int64_t x, int64_t y, int64_t nColor, int64_t nAlign)
{
    char szNumber[32];

    snprintf(szNumber, sizeof(szNumber), "%d", (int)nNumber);
    UI_DrawStringHAlign(szNumber, x, y, nColor, nAlign);
}

/* 0x1505b4 size 184 */
void UI_DrawNoPercent(int64_t nPermille, int64_t x, int64_t y, int64_t nColor, int64_t nAlign)
{
    char szNumber[32];

    snprintf(szNumber, sizeof(szNumber), "%d.%d%%", (int)(nPermille / 10), (int)(nPermille % 10));
    UI_DrawStringHAlign(szNumber, x, y, nColor, nAlign);
}

/* 0x15066c size 100 */
void UI_DrawRect(const ControlObject *pControl, int nColor)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GRPX_DrawRect((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, nColor);
}

/* 0x1506d0 size 100 */
void UI_FillRect(const ControlObject *pControl, int nColor)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GRPX_FillRect((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, nColor);
}

/* A one-pixel frame around a control. */
static void UI_DrawControlOutline(const ControlObject *pControl, int64_t nColor)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GRP_nColor = (uint64_t)nColor;
    GRP_DrawRect((int)rect.nX - 1, (int)rect.nY - 1, (int)rect.nW + 2, (int)rect.nH + 2);
}

/* 0x150734 size 128 */
void UI_DrawSelectedControl(int64_t nColor)
{
    UI_DrawControlOutline(TouchHandle_GetSelectedControl(), nColor);
}

/* 0x1507b4 size 128 */
void UI_DrawCursorControl(const ControlObject *pParent, int64_t nColor)
{
    UI_DrawControlOutline(ControlObject_GetCursor(pParent), nColor);
}

/* 0x150834 size 92 */
void UI_DrawHDotLineIno3(int64_t x, int y, int64_t w, int64_t nColor)
{
    int64_t nEnd = x + w;

    GRP_nColor = (uint64_t)nColor;
    for (; x < nEnd; x += 3)
        GRP_DrawHLine((int)x, y, (int)x + 1);
}

/* 0x150890 size 96 */
void UI_DrawHDotLineIno3Quest(int64_t x, int y)
{
    int i;

    UI_SetColorPixel(COLOR_nValue[UICOLOR_QUEST_LINE]);
    for (i = 0; i <= 20; i++)
        GRP_DrawHLine((int)x + i * 7, y, (int)x + i * 7 + 5);
}

typedef struct UIBARCOLORS { /* 0xRRGGBB */
    unsigned nEmpty;
    unsigned nRow[3];
} UIBARCOLORS;

static uint64_t UI_GetPixel(unsigned nRGB)
{
    return GRP_procGetPixelFromRGB((int)(nRGB >> 16 & 0xff), (int)(nRGB >> 8 & 0xff),
                                   (int)(nRGB & 0xff));
}

/* The bar of UI_DrawHP and UI_DrawMP: 1 or 2 pixels high without a frame, 3 to
 * 5 with a black one. */
static void UI_DrawBar(const UIBARCOLORS *pColors, int x, int y, int64_t w, int64_t h,
                       int64_t nValue, int64_t nMax)
{
    int64_t nFilled;
    int     nSplit; /* where the filled part ends */
    int     i;

    if (w < 3 || h < 1 || h > 5)
        return;
    nFilled = nValue * w / nMax;
    nSplit = x + (int)(nFilled < 2 ? 0 : nFilled - 1);

    if (h == 1) {
        GRP_nColor = UI_GetPixel(pColors->nRow[0]);
        GRP_DrawHLine(x, y, nSplit);
        GRP_nColor = UI_GetPixel(pColors->nEmpty);
        GRP_DrawHLine(nSplit, y, x + (int)w);
        return;
    }
    if (h == 2) {
        GRP_nColor = UI_GetPixel(pColors->nRow[0]);
        GRP_FillRect(x, y, nSplit - x, 2);
        GRP_nColor = UI_GetPixel(pColors->nEmpty);
        GRP_FillRect(nSplit, y, x + (int)w - nSplit, 2);
        return;
    }
    for (i = 0; i < h - 2; i++) {
        GRP_nColor = UI_GetPixel(pColors->nRow[i]);
        GRP_DrawHLine(x, y + 1 + i, nSplit);
    }
    GRP_nColor = UI_GetPixel(pColors->nEmpty);
    if (h == 3)
        GRP_DrawHLine(nSplit, y + 1, x + (int)w);
    else
        GRP_FillRect(nSplit, y + 1, x + (int)w - nSplit, (int)h - 2);
    GRP_nColor = 0;
    UI_DrawCrossRect(x, y, (int)w, (int)h);
}

/* 0x1508f0 size 840 */
void UI_DrawHP(int x, int y, int64_t w, int64_t h, int64_t nValue, int64_t nMax)
{
    static const UIBARCOLORS sColors = { 0x345f00, { 0x7cfa00, 0x46e400, 0x38b200 } };

    if (nMax == 0) {
        Massert_Check(0, 393, "Ino3_UI.c", "DrawHP");
        return;
    }
    UI_DrawBar(&sColors, x, y, w, h, nValue, nMax);
}

/* 0x150c38 size 840 */
void UI_DrawMP(int x, int y, int64_t w, int64_t h, int64_t nValue, int64_t nMax)
{
    static const UIBARCOLORS sColors = { 0x023c7a, { 0x00a5fc, 0x0071fc, 0x035cc3 } };

    if (nMax == 0) {
        Massert_Check(0, 468, "Ino3_UI.c", "DrawMP");
        return;
    }
    UI_DrawBar(&sColors, x, y, w, h, nValue, nMax);
}

/* 0x150f80 size 212 */
void UI_DrawExp(int x, int y, int64_t w, int64_t nValue, int64_t nMax)
{
    int64_t nFilled;

    if (nMax == 0) {
        Massert_Check(0, 540, "Ino3_UI.c", "DrawExp");
        return;
    }
    if (w < 1)
        return;
    nFilled = nValue * w / nMax;
    if (nFilled < 2)
        nFilled = 1;
    UI_SetColorRGB(0xdf, 0x44, 0);
    GRP_DrawHLine(x, y, x + (int)nFilled - 1);
}

static void UI_DrawFramePart(int x, int y, int nLoc, int nAlpha)
{
    GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), x, y, IMGSYS_GetLoc(IMAGE_FRAME, nLoc),
                  GRPX_ALIGN_LEFT, 1, nAlpha);
}

static void UI_DrawFrameStrip(int x, int y, int sx, int sy, int w, int h)
{
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_FRAME), x, y, sx, sy, w, h, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
}

/* bVertical: upside down with y the bottom row, else mirrored with x the right
 * column */
static void UI_DrawFrameStripFlip(int x, int y, int sx, int sy, int w, int h, int bVertical)
{
    GRPX_DrawPartFlipEx(IMGSYS_GetGroup(IMAGE_FRAME), x, y, sx, sy, w, h, 0, 0, GRPX_ALIGN_LEFT, 1,
                        0, bVertical);
}

/* 0x151054 size 876: strips longer than their picture (508 wide, 383 high)
 * are drawn in two pieces */
void UI_DrawBorderRect(int x, int y, int64_t w, int64_t h)
{
    UI_DrawBorderFrame(x, y, w, h);
    GRPX_FillRectAlpha(x + 24, y + 24, (int)w - 48, (int)h - 48, 0xff000000, 60);
}

/* PORT: the part of UI_DrawBorderRect that does not cover what the frame is around */
void UI_DrawBorderFrame(int x, int y, int64_t w, int64_t h)
{
    int nWidth = (int)w;
    int nHeight = (int)h;
    int nRight = x + nWidth - 1;
    int nBottom = y + nHeight - 1;
    int nSide = nHeight < 432 ? nHeight - 48 : 383;

    UI_DrawFrameStrip(x + 24, y, 2, 2, nWidth < 557 ? nWidth - 48 : 508, 24);
    UI_DrawFrameStripFlip(x + 24, nBottom, 2, 2, nWidth - 48, 24, 1);
    if (nWidth > 556) {
        UI_DrawFrameStrip(x + 532, y, 2, 2, nWidth - 556, 24);
        UI_DrawFrameStripFlip(x + 532, nBottom, 2, 2, nWidth - 556, 24, 1);
    }
    UI_DrawFrameStrip(x, y + 24, 2, 29, 24, nSide);
    UI_DrawFrameStripFlip(nRight, y + 24, 2, 29, 24, nSide, 0);
    if (nHeight > 431) {
        UI_DrawFrameStrip(x, y + 407, 2, 29, 24, nHeight - 431);
        UI_DrawFrameStripFlip(nRight, y + 407, 2, 29, 24, nHeight - 431, 0);
    }
    UI_DrawFramePart(x, y, 15, 0);
    UI_DrawFramePart(x + nWidth - 24, y, 16, 0);
    UI_DrawFramePart(x, y + nHeight - 24, 17, 0);
    UI_DrawFramePart(x + nWidth - 24, y + nHeight - 24, 18, 0);
}

/* A rectangle with round corners of 15 pixels; aLoc: top left, top right,
 * bottom left, bottom right. */
static void UI_FillRound(int x, int y, int w, int h, int nAlpha, const int aLoc[4], unsigned nRGB)
{
    unsigned r = nRGB >> 16 & 0xff;
    unsigned g = nRGB >> 8 & 0xff;
    unsigned b = nRGB & 0xff;
    int      nRight = x + w - 15;
    int      nBottom = y + h - 15;

    UI_DrawFramePart(x, y, aLoc[0], 100 - nAlpha);
    UI_DrawFramePart(nRight, y, aLoc[1], 100 - nAlpha);
    UI_DrawFramePart(x, nBottom, aLoc[2], 100 - nAlpha);
    UI_DrawFramePart(nRight, nBottom, aLoc[3], 100 - nAlpha);
    GRPX_FillRectRGBAlpha(x + 15, y, w - 30, 15, r, g, b, (unsigned)nAlpha);
    GRPX_FillRectRGBAlpha(x + 15, nBottom, w - 30, 15, r, g, b, (unsigned)nAlpha);
    GRPX_FillRectRGBAlpha(x, y + 15, 15, h - 30, r, g, b, (unsigned)nAlpha);
    GRPX_FillRectRGBAlpha(nRight, y + 15, 15, h - 30, r, g, b, (unsigned)nAlpha);
    GRPX_FillRectRGBAlpha(x + 15, y + 15, w - 30, h - 30, r, g, b, (unsigned)nAlpha);
}

/* 0x1513c0 size 508 */
void UI_FillRoundRect(int x, int y, int w, int h, int nAlpha)
{
    static const int aLoc[4] = { 0x44, 0x45, 0x49, 0x4a };

    UI_FillRound(x, y, w, h, nAlpha, aLoc, 0x6f6f6f);
}

/* 0x1515bc size 508 */
void UI_FillRoundRect2(int x, int y, int w, int h, int nAlpha)
{
    static const int aLoc[4] = { 0x42, 0x43, 0x47, 0x48 };

    UI_FillRound(x, y, w, h, nAlpha, aLoc, 0x695031);
}

/* A row of pixels from x to xEnd, which may lie between two pixels (name invented) */
static void UI_FillSmoothRow(float x, float xEnd, int y, int h, unsigned nRGB, int nAlpha)
{
    const unsigned r = nRGB >> 16 & 0xff, g = nRGB >> 8 & 0xff, b = nRGB & 0xff;
    const int nLeft = (int)ceilf(x), nRight = (int)floorf(xEnd);
    const int nLeftAlpha = (int)(((float)nLeft - x) * (float)nAlpha);
    const int nRightAlpha = (int)((xEnd - (float)nRight) * (float)nAlpha);

    if (nLeft > nRight)
        return;
    if (nLeftAlpha > 0)
        GRPX_FillRectRGBAlpha(nLeft - 1, y, 1, h, r, g, b, (unsigned)nLeftAlpha);
    if (nRight > nLeft)
        GRPX_FillRectRGBAlpha(nLeft, y, nRight - nLeft, h, r, g, b, (unsigned)nAlpha);
    if (nRightAlpha > 0)
        GRPX_FillRectRGBAlpha(nRight, y, 1, h, r, g, b, (unsigned)nRightAlpha);
}

/* PORT: new */
void UI_FillSmoothRect(int x, int y, int w, int h, int nRadius, int nCut, unsigned nTop, unsigned nBottom,
                       int nAlpha)
{
    const int nMost = (w < h ? w : h) / 2;
    const int nRound = nRadius < nMost ? nRadius : nMost;

    if (w <= 0 || h <= 0 || nCut <= 0)
        return;
    for (int i = 0; i < h;) {
        const int nEdge = i < nRound ? nRound - i : i >= h - nRound ? i - (h - nRound) + 1 : 0;
        const float fEdge = (float)nEdge - 0.5f;
        const float fInset = nEdge > 0 ? (float)nRound - sqrtf((float)(nRound * nRound) - fEdge * fEdge) : 0.0f;
        const float fEnd = (float)w - fInset < (float)nCut ? (float)w - fInset : (float)nCut;
        const int nRows = nEdge == 0 && nTop == nBottom ? h - 2 * nRound : 1; /* the middle at once */
        unsigned nRGB = 0;

        for (int nShift = 0; nShift < 24; nShift += 8) {
            const int a = (int)(nTop >> nShift & 0xff), b = (int)(nBottom >> nShift & 0xff);

            nRGB |= (unsigned)(h > 1 ? a + (b - a) * i / (h - 1) : a) << nShift;
        }
        if (fEnd > fInset)
            UI_FillSmoothRow((float)x + fInset, (float)x + fEnd, y + i, nRows, nRGB, nAlpha);
        i += nRows;
    }
}

/* PORT: new */
void UI_DrawChevron(int x, int y, int nHeight, int nThick, int bRight, unsigned nRGB, int nAlpha)
{
    const float fSlope = 0.6f;

    for (int i = 0; i < nHeight; i++) {
        const float fMiddle = fabsf((float)i + 0.5f - (float)nHeight / 2.0f);
        const float fIn = ((float)nHeight / 4.0f - fMiddle) * fSlope; /* to the tip */
        const float fLeft = (float)x + (bRight ? fIn : -fIn) - (float)nThick / 2.0f;

        UI_FillSmoothRow(fLeft, fLeft + (float)nThick, y - nHeight / 2 + i, 1, nRGB, nAlpha);
    }
}

/* 0x1517b8 size 588 */
void UI_FillBorderRect(int x, int y, int w, int h)
{
    UI_DrawFramePart(x, y, 27, 0);
    UI_DrawFramePart(x + w - 24, y, 28, 0);
    UI_DrawFramePart(x, y + h - 26, 32, 0);
    UI_DrawFramePart(x + w - 24, y + h - 26, 33, 0);
    UI_DrawFrameStrip(x + 24, y, 2, 483, w - 48, 24);
    UI_DrawFrameStripFlip(x + 24, y + h - 1, 2, 483, w - 48, 24, 1);
    UI_DrawFrameStrip(x, y + 24, 289, 231, 24, h - 53);
    UI_DrawFrameStripFlip(x + w - 1, y + 24, 289, 231, 24, h - 53, 0);
    GRPX_FillRect(x + 24, y + 24, w - 48, h - 48, (int)0xff315069);
}

/* 0x151a04 size 204 */
void UI_DrawTextBackground(int x, int y, int w)
{
    UI_DrawFramePart(x, y, 7, 20);
    UI_DrawFramePart(x + w - 9, y, 8, 20);
    GRPX_FillRectRGBAlpha(x + 9, y, w - 18, 34, 0x69, 0x50, 0x31, 80);
}

/* 0x151d48 size 88 */
void UI_DrawHDotLine(int64_t x, int y, int64_t w, int nColor)
{
    int64_t nEnd = x + w;

    for (; x < nEnd; x += 8)
        GRPX_DrawHLine((int)x, y, (int)x + 5, nColor);
}

/* 0x152358 size 380 */
void UI_DrawStringInWidthWithFont(const char *szText, int64_t x, int y, int64_t nWidth, int nFont,
                                  int nTextFont, int64_t nAlign, unsigned nColor)
{
    int64_t    nTextW = GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), nFont);
    int64_t    nFontH = GRPX_GetFontHeight(nFont);
    X_TEXTCTRL ctrl;

    if (nTextW <= nWidth) {
        if (nAlign == 2)
            x += (nWidth - nTextW) / 2;
        GRPX_SetFontColor(nColor);
        GRPX_DrawStringWithFont(szText, (int)x, y, GRPX_ALIGN_LEFT, nFont);
        return;
    }
    memset(&ctrl, 0, sizeof(ctrl));
    X_TEXTCTRL_InitTextControl(&ctrl);
    X_TEXTCTRL_SetTextControl(&ctrl, szText, (int)nWidth, GRPX_ALIGN_LEFT, nTextFont, nColor);
    X_TEXTCTRL_DrawTextControl(&ctrl, (int)x, y - (int)((ctrl.nHeight - nFontH) / 2));
    X_TEXTCTRL_DestroyTextControl(&ctrl);
}

/* 0x152798 size 16 */
int64_t UI_GetButtonImgGroup(int64_t nIndex)
{
    return nIndex >= 0 && nIndex < UI_BUTTONIMG_COUNT ? g_anButtonImg[nIndex] : 0;
}

/* 0x1527a8 size 16 */
void UI_SetButtonImgGroup(int64_t nIndex, int64_t nImage)
{
    if (nIndex >= 0 && nIndex < UI_BUTTONIMG_COUNT) /* PORT: range checks */
        g_anButtonImg[nIndex] = nImage;
}

/* 0x16d02c size 80 */
void UI_IDDeletePopup(void)
{
    /* PORT: the original hands the text over to be freed; here it can be static */
    UIPopupMsg_CreateYesNo(GetCharStringFromPlist("config", "DELETE_USER_ACCOUNT",
                                                  (unsigned)GetConfigLanguage()),
                           UTIL_TEXT_COPY, 0, UIPOPUPMSG_BANNER, UIWithdrawal_ButtonOKBeginPopup,
                           NULL, 0);
    SOUNDSYSTEM_Play(3);
}

/* How many of nWidth pixels nValue of nMax takes; big values lose digits so that
 * the product fits. */
static int UI_ScaleGauge(int nWidth, int nValue, int nMax)
{
    if (nValue == nMax)
        return nWidth;
    if (nValue > 0xffffff) {
        nValue /= 1000;
        nMax /= 1000;
    }
    return nMax == 0 ? 0 : (int)((unsigned)nValue * (unsigned)nWidth) / nMax;
}

/* 0x1ee2d0 size 92: the same as UI_DrawLeftGauge, in spite of the name */
void UI_DrawLeftGaugeV(int x, int y, int w, int h, int nValue, int nMax, int nColor)
{
    UI_DrawLeftGauge(x, y, w, h, nValue, nMax, nColor);
}

/* 0x1ee32c size 92: the filled part of a gauge */
void UI_DrawLeftGauge(int x, int y, int w, int h, int nValue, int nMax, int nColor)
{
    if (nValue == 0 || nMax == 0)
        return;
    UI_SetColorPixel(nColor);
    GRP_FillRect(x, y, UI_ScaleGauge(w, nValue, nMax), h);
}

/* 0x1ee388 size 120: the other part */
void UI_DrawEmptyGauge(int x, int y, int w, int h, int nValue, int nMax, int nColor)
{
    int nFilled;

    if (nValue == nMax || nMax == 0)
        return;
    nFilled = nValue == 0 ? 0 : UI_ScaleGauge(w, nValue, nMax);
    UI_SetColorPixel(nColor);
    GRP_FillRect(x + nFilled, y, w - nFilled, h);
}

/* 0x1ee400 size 304 */
void UI_DrawNumber(int nNumber, int x, int y, int nAlign, const SPR aDigit[10])
{
    uint8_t aNumber[12];
    int     nCount = 0;
    int     nWidth = 0;

    if (nNumber < 0) /* PORT: the original reads before the digit sprites */
        nNumber = 0;
    do {
        aNumber[nCount] = (uint8_t)(nNumber % 10);
        nWidth += aDigit[aNumber[nCount]].nWidth + (nCount > 0);
        nCount++;
        nNumber /= 10;
    } while (nNumber != 0);

    if (nAlign == GRP_ALIGN_CENTER)
        x -= nWidth >> 1;
    else if (nAlign == GRP_ALIGN_RIGHT)
        x -= nWidth;
    while (nCount-- > 0) {
        SPR_Draw(&aDigit[aNumber[nCount]], x, y);
        x += aDigit[aNumber[nCount]].nWidth + 1;
    }
}

/* 0x1ee530 size 212 */
int UI_DrawTextOnCenter(const char *szText, int nWidth, int nExtraH)
{
    TEXTCTRL2 ctrl;
    int       nHeight;

    memset(&ctrl, 0, sizeof(ctrl));
    TEXTCTRL2_Set(&ctrl, szText, nWidth, GRP_nDisplayH, 2, 1, TEXTCTRL2_SCROLL, (int64_t)GRP_nColor,
                  1);
    nHeight = ctrl.nLineCount * 12 + 22;
    TEXTCTRL2_Draw(&ctrl, (GRP_nDisplayW - nWidth) >> 1, (GRP_nDisplayH - nExtraH - nHeight) >> 1);
    TEXTCTRL2_Initialize(&ctrl);
    return nHeight;
}

/* 0x1ee604 size 168: text centred on x, y */
void UI_DrawBorderText(int x, int y, const char *szText, int64_t nColor, int64_t nBorderColor,
                       int nBorder)
{
    int dx, dy;

    GRP_nColor = (uint64_t)nBorderColor;
    for (dy = nBorder; dy >= -nBorder; dy--) {
        for (dx = nBorder; dx >= -nBorder; dx--)
            GRP_DrawString(szText, x + dx, y + dy - 6, GRP_ALIGN_CENTER);
    }
    GRP_nColor = (uint64_t)nColor;
    GRP_DrawString(szText, x, y - 6, GRP_ALIGN_CENTER);
}

/* 0x1ee6ac size 124: a frame without its corner pixels */
void UI_DrawCrossRect(int x, int y, int w, int h)
{
    GRP_DrawHLine(x + 1, y, x + w - 2);
    GRP_DrawHLine(x + 1, y + h - 1, x + w - 2);
    GRP_DrawVLine(x, y + 1, y + h - 2);
    GRP_DrawVLine(x + w - 1, y + 1, y + h - 2);
}

/* 0x1ee728 size 156 */
void UI_FillCrossRect(int x, int y, int w, int h)
{
    UI_DrawCrossRect(x, y, w, h);
    GRP_FillRect(x + 1, y + 1, w - 2, h - 2);
}

/* 0x1ee7c4 size 180: rounded by one more pixel */
void UI_DrawBalloonRect(int x, int y, int w, int h)
{
    GRP_DrawHLine(x + 2, y, x + w - 3);
    GRP_DrawHLine(x + 2, y + h - 1, x + w - 3);
    GRP_DrawVLine(x, y + 2, y + h - 3);
    GRP_DrawVLine(x + w - 1, y + 2, y + h - 3);
    UI_DrawRectPoint(x + 1, y + 1, w - 2, h - 2);
}

/* 0x1ee878 size 100: the four corner pixels */
void UI_DrawRectPoint(int x, int y, int w, int h)
{
    GRP_DrawPixel(x, y);
    GRP_DrawPixel(x + w - 1, y);
    GRP_DrawPixel(x, y + h - 1);
    GRP_DrawPixel(x + w - 1, y + h - 1);
}

/* 0x1ee8dc size 172: thickened at the inner corners */
void UI_DrawSolidCrossRect(int x, int y, int w, int h)
{
    UI_DrawCrossRect(x, y, w, h);
    UI_DrawRectPoint(x + 1, y + 1, w - 2, h - 2);
}

/* 0x1ee988 size 4 */
void UI_DrawPaperBox(void)
{
}

/* 0x1ee98c size 4 */
void UI_DrawGameMenuContentBox(void)
{
}

/* Moves x from the anchor to the left edge. */
static int UI_AlignX(int x, int nWidth, int nAlign)
{
    if (nAlign == GRP_ALIGN_RIGHT)
        return x - nWidth;
    if (nAlign == GRP_ALIGN_CENTER)
        return x - (nWidth >> 1);
    return x;
}

/* 0x1ee990 size 252 */
void UI_DrawTextButton(const char *szText, int x, int y, int nAlign, int bFocus, unsigned nTextColor,
                       unsigned nBackColor)
{
    int nWidth = FONT_GetStringWidth(szText) + 8;

    x = UI_AlignX(x, nWidth, nAlign);
    if (bFocus) {
        UI_SetColorRGB(0xff, 0xf6, 0);
        GRP_FillRect(x - 2, y - 2, nWidth + 4, 21);
    }
    UI_SetColorPixel((int)nBackColor);
    GRP_FillRect(x, y, nWidth, 17);
    UI_SetColorPixel((int)nTextColor);
    GRP_DrawString(szText, x + 4, y + 2, GRP_ALIGN_LEFT);
}

/* 0x1eea8c size 404: a sprite of pack 0, centred, on a plain (0) or a
 * selectable (1) button */
void UI_DrawTextImgButton(int nType, int nSprite, int x, int y, int bFocus)
{
    const SPR *pSprite;
    int        nColor;
    int        nMargin;
    int        nHeight;

    if (nType == 1) {
        nColor = COLOR_nValue[bFocus ? UICOLOR_BUTTON_ON : UICOLOR_BUTTON];
        nMargin = 2;
    } else if (nType == 0) {
        nColor = (int)GRP_procGetPixelFromRGB(0x8a, 0x79, 0x66);
        nMargin = 1;
    } else {
        return;
    }
    pSprite = SNASYS_GetSprite(0, nSprite);
    x -= pSprite->nWidth >> 1;
    y -= pSprite->nHeight >> 1;
    nHeight = pSprite->nHeight + nMargin * 2;
    UI_SetColorPixel(nColor);
    GRP_FillRect(x - 2, y - nMargin, pSprite->nWidth + 4, nHeight);
    if (nType == 1 && bFocus) {
        UI_SetColorRGB(0xff, 0xff, 0);
        GRP_DrawRect(x - 3, y - nMargin - 1, pSprite->nWidth + 6, nHeight + 2);
        UI_SetColorRGB(0xce, 0xc5, 8);
        GRP_DrawRect(x - 4, y - nMargin - 2, pSprite->nWidth + 8, nHeight + 4);
    }
    SPR_Draw(pSprite, x, y);
}

/* 0x1eec20 size 4 */
void UI_DrawButtonEx(void)
{
}

/* 0x1eec24 size 444: three frames around the item */
void UI_DrawItemFocus(int x, int y, int w, int h)
{
    UI_SetColorRGB(0xaf, 0xc5, 0);
    UI_DrawBalloonRect(x - 3, y - 3, w + 6, h + 6);
    UI_SetColorRGB(0xff, 0xf4, 7);
    UI_DrawSolidCrossRect(x - 2, y - 2, w + 4, h + 4);
    UI_SetColorRGB(0x57, 0x57, 0x57);
    UI_DrawSolidCrossRect(x - 1, y - 1, w + 2, h + 2);
}

/* 0x1eede0 size 272 */
void UI_DrawNormalSlotFocus(int x, int y, int w, int h)
{
    UI_SetColorRGB(0xcc, 0xc5, 0);
    UI_DrawBalloonRect(x - 1, y - 1, w + 2, h + 2);
    UI_SetColorRGB(0xff, 0xf4, 7);
    UI_DrawSolidCrossRect(x, y, w, h);
}

/* 0x1eeef0 size 8 */
int UI_GetInfoStateSpriteID(void)
{
    return -1;
}

/* 0x1eeef8 size 360: "STR 12" with a small gauge below */
void UI_DrawAttributeGauage(int x, int y, int nSymbol, int nNumber, int nValue, int nMax,
                            unsigned nColor)
{
    IMGFONT_DrawString(MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText), 1, x, y, 0,
                       COLOR_nValue[UICOLOR_LABEL]);
    IMGFONT_DrawNumber(nNumber, 1, x + 13, y, 0, COLOR_nValue[UICOLOR_TEXT]);
    UI_SetColorRGB(0x1e, 0x54, 0x22);
    GRP_FillRect(x, y + 6, 32, 3);
    UI_DrawLeftGauge(x, y + 6, 32, 3, nValue, nMax, (int)nColor);
}

/* 0x1ef060 size 156: fills all of the screen but this rectangle */
void UI_FillScreenOutline(int x, int y, int w, int h)
{
    GRP_FillRect(0, 0, GRP_nDisplayW, y);
    GRP_FillRect(0, y + h, GRP_nDisplayW, GRP_nDisplayH - (y + h));
    GRP_FillRect(0, y, x, h);
    GRP_FillRect(x + w, y, GRP_nDisplayW - (x + w), h);
}

/* 0x1ef0fc size 4 */
void UI_DrawDirectionButton(void)
{
}

/* 0x1ef100 size 168: nBackColor -1 = none */
void UI_DrawStringBackground(const char *szText, int x, int y, int nAlign, int nColor,
                             int nBackColor)
{
    int nWidth = FONT_GetStringWidth(szText);

    x = UI_AlignX(x, nWidth, nAlign);
    if (nBackColor != -1) {
        UI_SetColorPixel(nBackColor);
        GRP_FillRect(x - 2, y - 2, nWidth + 4, 16);
    }
    UI_SetColorPixel(nColor);
    GRP_DrawString(szText, x, y, GRP_ALIGN_LEFT);
}

/* 0x1ef1a8 size 292 */
void UI_DrawOptionText(const char *szText, int x, int y, int bSelected, int bFocus)
{
    int nWidth = FONT_GetStringWidth(szText);

    if (bSelected) {
        UI_SetColorRGB(0xa1, 0x3f, 0xe7);
        GRP_FillRect(x - 2, y - 1, nWidth + 4, 14);
        if (bFocus) {
            UI_SetColorRGB(0xcc, 0xc5, 0);
            GRP_DrawRect(x - 4, y - 3, nWidth + 8, 18);
            UI_SetColorRGB(0xff, 0xf6, 0);
            GRP_DrawRect(x - 3, y - 2, nWidth + 6, 16);
        }
    }
    UI_SetColorPixel(COLOR_nValue[UICOLOR_BACKGROUND]);
    GRP_DrawString(szText, x, y, GRP_ALIGN_LEFT);
}

/* 0x1ef2cc size 4 */
void UI_DrawCenterPaperBox(void)
{
}

/* 0x1ef2d0 size 228: nSprite: the filling, then top, left, right and
 * bottom edge */
void UI_DrawMainPaperBox(int nSprite, int x, int y, int w, int h)
{
    const SPR *pSprite;

    SPR_DrawPattern(SNASYS_GetSprite(0, nSprite), x + 1, y + 1, w - 2, h - 2);
    pSprite = SNASYS_GetSprite(0, nSprite + 1);
    SPR_DrawPattern(pSprite, x, y, w, pSprite->nHeight);
    pSprite = SNASYS_GetSprite(0, nSprite + 2);
    SPR_DrawPattern(pSprite, x, y, pSprite->nWidth, h - 1);
    pSprite = SNASYS_GetSprite(0, nSprite + 3);
    SPR_DrawPattern(pSprite, x + w - pSprite->nWidth, y, pSprite->nWidth, h - 1);
    pSprite = SNASYS_GetSprite(0, nSprite + 4);
    SPR_DrawPattern(pSprite, x, y + h - pSprite->nHeight, w, pSprite->nHeight);
}

/* 0x1ef3b4 size 4 */
void UI_DrawPaperStripDecoration(void)
{
}

/* 0x1ef3b8 size 4 */
void UI_DrawPaperNameTag(void)
{
}

/* 0x1ef3bc size 100 */
void UI_SetNetBoxFrame(int nHeight)
{
    UI_nNetBoxFrameW = 176;
    UI_nNetBoxFrameH = (uint16_t)nHeight;
    UI_nNetBoxFrameX = (int16_t)((GRP_nDisplayW - UI_nNetBoxFrameW) >> 1);
    UI_nNetBoxFrameY = (int16_t)((GRP_nDisplayH - UI_nNetBoxFrameH) >> 1);
}

/* 0x1ef420 size 132 */
void UI_SetNetBoxTitle(const char *szTitle)
{
    SCROLLTEXT_Initialize(&UI_NetBoxScrollText);
    UI_NetBoxScrollText.nColor = GRP_procGetPixelFromRGB(0x8a, 0x72, 0x56);
    UI_NetBoxScrollText.nStep = 5;
    UI_NetBoxScrollText.nWait = 10;
    snprintf(UI_NetBoxScrollText.szText, sizeof(UI_NetBoxScrollText.szText), "%s", szTitle);
    UI_NetBoxScrollText.nTextWidth = (uint16_t)FONT_GetStringWidth(szTitle);
    UI_NetBoxScrollText.nWidth = 60;
}

/* 0x1ef4a4 size 4 */
void UI_DrawNetBox(void)
{
}

/* 0x1ef4a8 size 208: "2/5" */
void UI_DrawPageDirection(int nPage, int nPageCount, int x, int y)
{
    char szPage[32];
    int  nWidth;

    if (nPageCount == 0)
        return;
    snprintf(szPage, sizeof(szPage), "%d/%d", nPage + 1, nPageCount);
    nWidth = FONT_GetStringWidth(szPage) + 2;
    UI_SetColorPixel(COLOR_nValue[UICOLOR_BACKGROUND]);
    GRP_FillRect(x - (nWidth >> 1), y, nWidth, 10);
    UI_SetColorPixel(COLOR_nValue[UICOLOR_TEXT]);
    GRP_DrawString(szPage, x, y, GRP_ALIGN_CENTER);
}

/* 0x1ef578 size 876: the "please wait" box; its ten dots fill up in eleven
 * frames */
void UI_DrawProcessing(int bLogo)
{
    /* The bytes of the original: EUC-KR Korean that was converted from the Mac
     * character set by mistake. */
    static const char szWait[] = "\xe2\x88\x9a\xe2\x89\xa5\xe2\x88\x8f\xc3\x86 \xc2\xa1\xef\xac\x82";
    uint64_t nWhite = GRP_procGetPixelFromRGB(0xff, 0xff, 0xff);
    uint64_t nBrown = GRP_procGetPixelFromRGB(0xa7, 0x91, 0x86);
    int      x = (GRP_nDisplayW - 186) / 2;
    int      y = (GRP_nDisplayH - 126) / 2;
    int      nPhase;
    int      nStep;
    int      i;

    SNASYS_DrawFrame(PACK_LOADING, FRAME_LOADING, x, y, 0, 100);
    UI_DrawBorderText(x + 93, y + 45, szWait, (int64_t)nWhite, (int64_t)nBrown, 1);

    nStep = SNASYS_GetSprite(PACK_LOADING, SPRITE_DOT_ON)->nWidth + 2;
    nPhase = UI_nNetTimer++ % 11;
    x += (186 - nStep * 10) >> 1;
    for (i = 0; i < 10; i++)
        SPR_Draw(SNASYS_GetSprite(PACK_LOADING, nPhase > i ? SPRITE_DOT_OFF : SPRITE_DOT_ON),
                 x + i * nStep, y + 75);
    if (bLogo)
        SPR_Draw(SNASYS_GetSprite(PACK_LOADING, SPRITE_LOGO), GRP_nDisplayW >> 1, 6);
}

/* 0x1ef8e4 size 188 */
void UI_DrawOutlineString(const char *szText, int x, int y, int nAlign, int nColor,
                          int nOutlineColor)
{
    int64_t nSaved = (int)GRP_nColor;

    UI_SetColorPixel(nOutlineColor);
    GRP_DrawString(szText, x - 1, y, nAlign);
    GRP_DrawString(szText, x + 1, y, nAlign);
    GRP_DrawString(szText, x, y - 1, nAlign);
    GRP_DrawString(szText, x, y + 1, nAlign);
    UI_SetColorPixel(nColor);
    GRP_DrawString(szText, x, y, nAlign);
    GRP_nColor = (uint64_t)nSaved;
}
