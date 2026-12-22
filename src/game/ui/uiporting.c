/* UIPorting_*: numbers, balloons and gauges drawn with GRPX. */
#include <inttypes.h>
#include <stdio.h>

#include "game/sgl/grpx.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uiporting.h"

#define IMAGE_BALLOON 0x13
#define IMAGE_MONHP   0x14
#define IMAGE_GAUGE   0x16

/* 0x151ad0 size 148 */
void UIPorting_DrawNumber(int64_t nNumber, int x, int y, int nAlign, int nFont)
{
    char szNumber[32];

    snprintf(szNumber, sizeof(szNumber), "%" PRId64, nNumber);
    GRPX_DrawStringWithFont(szNumber, x, y, nAlign, nFont);
}

/* 0x151c08 size 148 */
void UIPorting_DrawNumberPercent(int64_t nPercent, int x, int y, int nAlign, int nFont)
{
    char szNumber[32];

    snprintf(szNumber, sizeof(szNumber), "%" PRId64 "%%", nPercent);
    GRPX_DrawStringWithFont(szNumber, x, y, nAlign, nFont);
}

/* 0x151c9c size 172 */
void UIPorting_DrawNumberPercent2(int64_t nPermille, int x, int y, int nAlign, int nFont)
{
    char szNumber[32];

    snprintf(szNumber, sizeof(szNumber), "%" PRId64 ".%" PRId64 "%%", nPermille / 10,
             nPermille % 10);
    GRPX_DrawStringWithFont(szNumber, x, y, nAlign, nFont);
}

static void UIPorting_DrawLoc(int nImage, int nLoc, int x, int y, int nAlign)
{
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc), nAlign, 1, 0);
}

/* The balloon without its tail; the tail covers the first nTopSkip pixels of the
 * top edge or nBottomSkip of the bottom edge. */
static void UIPorting_DrawBalloon(int x, int y, int w, int h, int nTopSkip, int nBottomSkip)
{
    SGL_Texture     *pImage = IMGSYS_GetGroup(IMAGE_BALLOON);
    const GRPX_PART *pSide = IMGSYS_GetLoc(IMAGE_BALLOON, 9);
    const GRPX_PART *pEdge = IMGSYS_GetLoc(IMAGE_BALLOON, 10);
    int nHalf = IMGSYS_GetLoc(IMAGE_BALLOON, 17)->nHeight / 2; /* of a corner */
    int nInner = h - nHalf * 2 - 1;

    UIPorting_DrawLoc(IMAGE_BALLOON, 17, x, y - nHalf, GRPX_ALIGN_RIGHT);
    UIPorting_DrawLoc(IMAGE_BALLOON, 18, x + w, y - nHalf, GRPX_ALIGN_LEFT);
    UIPorting_DrawLoc(IMAGE_BALLOON, 19, x, y + h - nHalf, GRPX_ALIGN_RIGHT);
    UIPorting_DrawLoc(IMAGE_BALLOON, 20, x + w, y + h - nHalf, GRPX_ALIGN_LEFT);
    GRPX_DrawPartEx(pImage, x + nTopSkip, y - nHalf, pEdge->nSrcX, pEdge->nSrcY, w - nTopSkip, pEdge->nHeight, 0,
                    0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + nBottomSkip, y + h + nHalf, pEdge->nSrcX, pEdge->nSrcY, w - nBottomSkip,
                        pEdge->nHeight, 0, 0, GRPX_ALIGN_LEFT, 1, 0, 1);
    GRPX_DrawPartEx(pImage, x, y + nHalf + 1, pSide->nSrcX, pSide->nSrcY, pSide->nWidth, nInner, 0, 0,
                    GRPX_ALIGN_RIGHT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + w + pSide->nWidth - 1, y + nHalf + 1, pSide->nSrcX, pSide->nSrcY, pSide->nWidth,
                        nInner, 0, 0, GRPX_ALIGN_LEFT, 1, 0, 0);
}

/* The original fills the middle after drawing the tail. */
static void UIPorting_FillBalloon(int x, int y, int w, int h)
{
    int nHalf = IMGSYS_GetLoc(IMAGE_BALLOON, 17)->nHeight / 2;

    if (h > nHalf * 2)
        GRPX_FillRectAlpha(x, y + nHalf + 1, w, h - nHalf * 2 - 1, 0xffffffff, 80);
}

/* 0x151da0 size 732 */
void UIPorting_DrawBalloonRect(int x, int y, int w, int h)
{
    int nHalf = IMGSYS_GetLoc(IMAGE_BALLOON, 17)->nHeight / 2;

    UIPorting_DrawBalloon(x, y, w, h, 0, IMGSYS_GetLoc(IMAGE_BALLOON, 9)->nWidth);
    UIPorting_DrawLoc(IMAGE_BALLOON, 11, x, y + h - nHalf, GRPX_ALIGN_LEFT);
    UIPorting_FillBalloon(x, y, w, h);
}

/* 0x15207c size 732 */
void UIPorting_DrawBalloonRectEx(int x, int y, int w, int h)
{
    UIPorting_DrawBalloon(x, y, w, h, IMGSYS_GetLoc(IMAGE_BALLOON, 9)->nWidth, 0);
    GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_BALLOON), x, y + 17, IMGSYS_GetLoc(IMAGE_BALLOON, 11),
                      GRPX_ALIGN_LEFT, 1, 0, 1);
    UIPorting_FillBalloon(x, y, w, h);
}

/* The parts of a gauge with round ends. */
typedef struct UIGAUGE {
    int nImage;
    int nLeftLoc;
    int nMiddleLoc;
    int nRightLoc;
    int nMiddleX;
    int nCut; /* taken off a gauge that is not full */
} UIGAUGE;

/* The first nWidth pixels of a part; all of it is placed by its origin. */
static void UIPorting_DrawPartial(int nImage, const GRPX_PART *pPart, int x, int y, int nWidth,
                                  int bFull)
{
    if (bFull)
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, pPart, GRPX_ALIGN_LEFT, 1, 0);
    else
        GRPX_DrawPartEx(IMGSYS_GetGroup(nImage), x, y, pPart->nSrcX, pPart->nSrcY, nWidth,
                        pPart->nHeight, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
}

static int UIPorting_GetGaugeWidth(const GRPX_PART *pPart, int nCut, int nValue, int nMax)
{
    if (nValue == nMax)
        return pPart->nWidth;
    return (nMax == 0 ? 0 : pPart->nWidth * nValue / nMax) - nCut;
}

static void UIPorting_DrawRoundGauge(const UIGAUGE *pGauge, int x, int y, int nValue, int nMax)
{
    const GRPX_PART *pMiddle = IMGSYS_GetLoc(pGauge->nImage, pGauge->nMiddleLoc);
    int              nWidth = UIPorting_GetGaugeWidth(pMiddle, pGauge->nCut, nValue, nMax);

    if (nWidth < 1) /* PORT: DrawMonHP checks only for 0 */
        return;
    UIPorting_DrawPartial(pGauge->nImage, pMiddle, x + pGauge->nMiddleX, y, nWidth, nValue == nMax);
    UIPorting_DrawLoc(pGauge->nImage, pGauge->nLeftLoc, x, y, GRPX_ALIGN_LEFT);
    UIPorting_DrawLoc(pGauge->nImage, pGauge->nRightLoc, x + pGauge->nMiddleX + nWidth, y,
                      GRPX_ALIGN_LEFT);
}

static void UIPorting_DrawFlatGauge(int nLoc, int nCut, int x, int y, int nValue, int nMax)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(IMAGE_GAUGE, nLoc);
    int              nWidth = UIPorting_GetGaugeWidth(pPart, nCut, nValue, nMax);

    if (nWidth > 0)
        UIPorting_DrawPartial(IMAGE_GAUGE, pPart, x, y, nWidth, nValue == nMax);
}

/* 0x16e20c size 448 */
void UIPorting_DrawMonHP(int x, int y, int nValue, int nMax)
{
    static const UIGAUGE sGauge = { IMAGE_MONHP, 21, 22, 23, 5, 0 };

    UIPorting_DrawLoc(IMAGE_MONHP, 19, x, y, GRPX_ALIGN_LEFT); /* the background */
    UIPorting_DrawRoundGauge(&sGauge, x, y, nValue, nMax);
}

/* 0x16e3cc size 524 */
void UIPorting_DrawHP(int x, int y, int nValue, int nMax, int bRound)
{
    static const UIGAUGE sGauge = { IMAGE_GAUGE, 28, 29, 30, 2, 0 };

    if (bRound)
        UIPorting_DrawRoundGauge(&sGauge, x, y, nValue, nMax);
    else
        UIPorting_DrawFlatGauge(34, 0, x, y, nValue, nMax);
}

/* 0x16e5d8 size 532 */
void UIPorting_DrawMP(int x, int y, int nValue, int nMax, int bRound)
{
    static const UIGAUGE sGauge = { IMAGE_GAUGE, 31, 32, 33, 2, 1 };

    if (bRound)
        UIPorting_DrawRoundGauge(&sGauge, x, y, nValue, nMax);
    else
        UIPorting_DrawFlatGauge(35, 1, x, y, nValue, nMax);
}

/* 0x16e7ec size 532 */
void UIPorting_DrawExp(int x, int y, int nValue, int nMax, int bRound)
{
    static const UIGAUGE sGauge = { IMAGE_GAUGE, 36, 37, 38, 2, 1 };

    if (bRound)
        UIPorting_DrawRoundGauge(&sGauge, x, y, nValue, nMax);
    else
        UIPorting_DrawFlatGauge(39, 1, x, y, nValue, nMax);
}
