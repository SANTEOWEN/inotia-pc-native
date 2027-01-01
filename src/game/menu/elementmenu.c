/* elementmenu.c - PORT: the scene TALENTS, all that Nerissa the Elementalist has to offer, on the whole screen: the
 * elements at the left, beside them the three branches of one of them as trees, and below these what is chosen.
 * Nothing here is in the original. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/element.h"
#include "game/event/elementart.h"
#include "game/event/trial.h"
#include "game/event/trialart.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/pill.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/state/state_extern.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen, which is 640 high */
#define EDGE       4
#define BACK_H     84 /* the back button, above the elements */
#define LIST_W_MIN 150
#define LIST_W_MAX 220
#define LIST_ROWS  7
#define LIST_GAP   4
#define GAP        8
#define HEAD_H     64
#define BAR_H      130
#define WIDE       1100 /* what is beside the list: room for more in the bar */

/* A branch */
#define CARD_HEAD 44
#define NAME_H    28 /* below the last talent */
#define PLACE     64 /* of a talent */
#define PLACE_BIG 84 /* of the first and of the last one */

/* Pictures of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK_ON 2
#define LOC_BACK    3

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e
#define COLOR_NONE  0xf08070
#define COLOR_LINE  0x0c080c
#define COLOR_FRAME 0x70583a
#define COLOR_BRASS 0xe0b468
#define COLOR_STEEL 0x4a4654

/* What is chosen: a talent, or the element itself */
#define ELEMENT_ITSELF ELEMENT_TALENTS

enum { BUTTON_FIRST, BUTTON_SECOND, BUTTON_COUNT }; /* learn or enter, back to the element or reset */

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_apElement[ELEMENT_COUNT];
static ControlObject *s_pTalk; /* in the last place of the list */
static ControlObject *s_apNode[ELEMENT_TALENTS];
static ControlObject *s_apButton[BUTTON_COUNT];
static int64_t s_nScreenW, s_nScreenH;
static UIRECT s_Head, s_aCard[ELEMENT_BRANCHES], s_Bar;
static int s_nSideW;   /* the part of the bar with the buttons */
static int s_nElement; /* stays from one time to the next */
static int s_nSelected = ELEMENT_ITSELF;
static int s_bFocus; /* the keys are on "Enter trial" */
static X_TEXTCTRL s_Text;

static int elementmenu_GetTextX(void)
{
    return (int)s_Bar.nX + 24 + PLACE_BIG;
}

/* The part of the bar between the text and the buttons: the materials and the trial, or what a talent needs */
static int elementmenu_GetMiddleX(void)
{
    const int nWidth = s_nSelected != ELEMENT_ITSELF ? 214 : s_Bar.nW >= WIDE ? 490 : 380;

    return (int)(s_Bar.nX + s_Bar.nW) - s_nSideW - nWidth;
}

static void elementmenu_SetText(void)
{
    char szText[256];

    if (s_nSelected == ELEMENT_ITSELF) {
        snprintf(szText, sizeof szText, "%s", ELEMENT_GetInfo(s_nElement)->szText);
    } else {
        ELEMENT_Describe(s_nElement, s_nSelected, ELEMENT_GetRank(s_nElement, s_nSelected), szText, sizeof szText);
    }
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, szText, elementmenu_GetMiddleX() - GAP - elementmenu_GetTextX(), 0, 0, 0xffffffff);
}

static void elementmenu_Select(int nTalent)
{
    s_nSelected = nTalent;
    s_bFocus = 0;
    elementmenu_SetText();
}

static void elementmenu_SelectElement(int nElement)
{
    s_nElement = nElement;
    elementmenu_Select(ELEMENT_ITSELF);
}

static int64_t elementmenu_Close(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonElementExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    elementmenu_SelectElement((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonTalkExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC);
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonNodeExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    elementmenu_Select((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonFirstExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nSelected == ELEMENT_ITSELF) {
        SOUNDSYSTEM_Play(2);
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
        UIPlayPorting_bDrawFlag = 1;
        TRIAL_Start(s_nElement);
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(ELEMENT_Learn(s_nElement, s_nSelected) ? 9 : 0);
    elementmenu_SetText();
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonSecondExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    if (s_nSelected == ELEMENT_ITSELF) {
        ELEMENT_Reset(s_nElement);
    } else {
        elementmenu_Select(ELEMENT_ITSELF);
    }
    return CONTROL_HANDLED;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static void elementmenu_Fill(int x, int y, int w, int h, unsigned nRGB, int nAlpha)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16, nRGB >> 8 & 255, nRGB & 255, (unsigned)nAlpha);
}

/* A plate whose corners are cut off in steps of a pixel of the art */
static void elementmenu_FillCut(int x, int y, int w, int h, int nCut, unsigned nRGB, int nAlpha)
{
    for (int i = 0; i < nCut; i += 2) {
        elementmenu_Fill(x + nCut - i, y + i, w - 2 * (nCut - i), 2, nRGB, nAlpha);
        elementmenu_Fill(x + nCut - i, y + h - 2 - i, w - 2 * (nCut - i), 2, nRGB, nAlpha);
    }
    elementmenu_Fill(x, y + nCut, w, h - 2 * nCut, nRGB, nAlpha);
}

/* ... with an edge around it */
static void elementmenu_DrawPlate(const UIRECT *pRect, unsigned nEdge, unsigned nGround)
{
    const int x = (int)pRect->nX, y = (int)pRect->nY, w = (int)pRect->nW, h = (int)pRect->nH;

    elementmenu_FillCut(x, y, w, h, 12, COLOR_LINE, 100);
    elementmenu_FillCut(x + 2, y + 2, w - 4, h - 4, 12, nEdge, 100);
    elementmenu_FillCut(x + 4, y + 4, w - 8, h - 8, 12, COLOR_LINE, 100);
    elementmenu_FillCut(x + 6, y + 6, w - 12, h - 12, 10, nGround, 100);
}

static void elementmenu_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nColor)
{
    SELECTMODE_DrawText(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont, nColor);
}

static unsigned elementmenu_GetColor(int nPixel)
{
    const uint8_t *pRGB = ELEMENTART_GetColor(s_nElement, nPixel);

    return (unsigned)pRGB[0] << 16 | (unsigned)pRGB[1] << 8 | pRGB[2];
}

static void elementmenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

/* Only the sign; a place as in the trees behind the chosen one, and a green dot while there are points to spend */
static void elementmenu_DrawSign(ControlObject *pControl, int nSign, int bPlace, int bDot)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nX = (int)(rect.nX + rect.nW / 2), nY = (int)(rect.nY + rect.nH / 2);

    if (bPlace) {
        ELEMENTICON_DrawPart(s_nElement, TALENTART_LARGE_OPEN, nX, nY);
        ELEMENTICON_DrawTalent(s_nElement, ELEMENT_ITSELF, nX, nY, 1, 0);
    } else {
        ELEMENTICON_DrawSign(nSign, nX, nY - (MENU_IsPressed(pControl) ? 2 : 0));
    }
    if (bDot) {
        elementmenu_Fill(nX + 20, nY - 28, 8, 12, COLOR_LINE, 100);
        elementmenu_Fill(nX + 18, nY - 26, 12, 8, COLOR_LINE, 100);
        elementmenu_Fill(nX + 20, nY - 26, 8, 8, 0x6ee25c, 100);
    }
}

static void elementmenu_DrawElement(ControlObject *pControl)
{
    const int nElement = (int)ControlObject_GetID(pControl);

    elementmenu_DrawSign(pControl, nElement, nElement == s_nElement, ELEMENT_GetPoints(nElement) > 0);
}

static void elementmenu_DrawTalk(ControlObject *pControl)
{
    elementmenu_DrawSign(pControl, ELEMENT_COUNT, 0, TRIAL_GetQuestMark() != 0);
}

/* ---- the trees */

/* The steps from one talent to another; each branch has a shape of its own */
typedef struct TREESHAPE {
    uint8_t aAside[ELEMENT_RINGS]; /* percent of the width, to both sides */
    uint8_t nSteps;
    uint8_t aStep[8][2];
} TREESHAPE;

static const TREESHAPE s_aShape[ELEMENT_BRANCHES] = {
    {{0, 27, 27, 0}, 6, {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 5}}},
    {{0, 27, 27, 0}, 8, {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {1, 4}, {2, 3}, {3, 5}, {4, 5}}},
    {{0, 18, 30, 0}, 6, {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 5}}},
};

static int elementmenu_IsBig(int nTalent)
{
    const int nRing = ELEMENT_GetRing(nTalent);

    return nRing == 0 || nRing == ELEMENT_RINGS - 1;
}

/* The middle of a talent on the screen */
static void elementmenu_GetPlace(int nTalent, int *pnX, int *pnY)
{
    const int nBranch = nTalent / ELEMENT_NODES, nRing = ELEMENT_GetRing(nTalent);
    const UIRECT *pCard = &s_aCard[nBranch];
    const int nTop = (int)pCard->nY + CARD_HEAD + GAP + 4 + PLACE_BIG / 2;
    const int nBottom = (int)(pCard->nY + pCard->nH) - NAME_H - 10 - PLACE_BIG / 2;
    const int nAside = MATH_Min((int)pCard->nW, 340) * s_aShape[nBranch].aAside[nRing] / 100;

    *pnX = (int)(pCard->nX + pCard->nW / 2) + (nTalent % ELEMENT_NODES % 2 == 1 ? -nAside : nAside);
    *pnY = nTop + (nBottom - nTop) * nRing / (ELEMENT_RINGS - 1);
}

static int elementmenu_GetState(int nTalent)
{
    return ELEMENT_GetRank(s_nElement, nTalent) > 0  ? TALENTSTATE_LEARNED
           : ELEMENT_IsOpen(s_nElement, nTalent) ? TALENTSTATE_OPEN
                                                     : TALENTSTATE_CLOSED;
}

/* In the colours of the element from one that is learned to the next that is open, with a gem once that is learned too */
static void elementmenu_DrawStep(int nFrom, int nTo)
{
    const int bLit = elementmenu_GetState(nFrom) == TALENTSTATE_LEARNED && elementmenu_GetState(nTo) != TALENTSTATE_CLOSED;
    const int bDone = bLit && elementmenu_GetState(nTo) == TALENTSTATE_LEARNED;
    const unsigned nRGB = bLit ? elementmenu_GetColor(bDone ? 6 : 4) : 0x706c7e;
    const int nColor = (int)(0xff000000u | (nRGB & 255) << 16 | (nRGB & 0xff00) | nRGB >> 16);
    int x1, y1, x2, y2, bFlat;

    elementmenu_GetPlace(nFrom, &x1, &y1);
    elementmenu_GetPlace(nTo, &x2, &y2);
    bFlat = MATH_Abs(x2 - x1) > MATH_Abs(y2 - y1);
    for (int i = 0; i < 2 * 9; i++) { /* first a wide dark one */
        const int n = i % 9 - 4, x = bFlat ? 0 : n, y = bFlat ? n : 0;

        if (i < 9 || MATH_Abs(n) <= 1) {
            GRPX_DrawLine(x1 + x, y1 + y, x2 + x, y2 + y, i < 9 ? (int)0xff0c080cu : nColor);
        }
    }
    if (bDone) {
        ELEMENTICON_DrawPart(s_nElement, TALENTART_GEM_LIT, (x1 + x2) / 2, (y1 + y2) / 2);
    }
}

static void elementmenu_DrawPlace(int nTalent, int nMidX, int nMidY, int bBig)
{
    const int nState = elementmenu_GetState(nTalent);

    ELEMENTICON_DrawPart(s_nElement, (bBig ? TALENTART_LARGE_LEARNED : TALENTART_PLACE_LEARNED) + nState, nMidX, nMidY);
    ELEMENTICON_DrawTalent(s_nElement, nTalent, nMidX, nMidY, bBig, nState == TALENTSTATE_CLOSED);
}

/* A gem for each rank, on the lower edge */
static void elementmenu_DrawRanks(int nTalent, int nMidX, int nY)
{
    const int nRank = ELEMENT_GetRank(s_nElement, nTalent), nMax = ELEMENT_GetMaxRank(nTalent);

    for (int i = 0; i < nMax; i++) {
        ELEMENTICON_DrawPart(s_nElement, i < nRank ? TALENTART_GEM_FULL : TALENTART_GEM_EMPTY, nMidX + (2 * i - nMax + 1) * 8, nY);
    }
}

static void elementmenu_DrawNode(ControlObject *pControl)
{
    const int nTalent = (int)ControlObject_GetID(pControl), bBig = elementmenu_IsBig(nTalent);
    const int nSize = bBig ? PLACE_BIG : PLACE;
    int x, y;

    elementmenu_GetPlace(nTalent, &x, &y);
    elementmenu_DrawPlace(nTalent, x, y, bBig);
    elementmenu_DrawRanks(nTalent, x, y + nSize / 2 - 2);
    if (nTalent == s_nSelected || MENU_IsPressed(pControl)) {
        ELEMENTICON_DrawBrackets(s_nElement, x - nSize / 2 - 6, y - nSize / 2 - 6, nSize + 12, nSize + 12);
    }
}

/* A dark one of the element, and some red, blue or green for the branch */
static unsigned elementmenu_MixColor(int nBranch, int nPercent)
{
    static const uint8_t s_aaTone[ELEMENT_BRANCHES][3] = {{190, 62, 48}, {78, 84, 200}, {52, 146, 88}};
    const uint8_t *pRGB = ELEMENTART_GetColor(s_nElement, 1);
    unsigned nRGB = 0;

    for (int i = 0; i < 3; i++) {
        nRGB = nRGB << 8 | (unsigned)(10 + (pRGB[i] * 2 + s_aaTone[nBranch][i]) * nPercent / 300);
    }
    return nRGB;
}

static void elementmenu_DrawBranch(int nBranch)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(s_nElement);
    const UIRECT *pCard = &s_aCard[nBranch];
    const TREESHAPE *pShape = &s_aShape[nBranch];
    const int x = (int)pCard->nX, y = (int)pCard->nY, w = (int)pCard->nW, h = (int)pCard->nH, nFirst = nBranch * ELEMENT_NODES;
    const int bChosen = s_nSelected / ELEMENT_NODES == nBranch, nLast = nFirst + ELEMENT_NODES - 1;
    int nMax = 0, nTopX, nTopY, nLastX, nLastY;
    char szText[16];

    for (int i = nFirst; i <= nLast; i++) {
        nMax += ELEMENT_GetMaxRank(i);
    }
    elementmenu_DrawPlate(pCard, bChosen ? COLOR_BRASS : COLOR_STEEL, elementmenu_MixColor(nBranch, 24));
    elementmenu_FillCut(x + 6, y + 6, w - 12, CARD_HEAD - 6, 10, elementmenu_MixColor(nBranch, 62), 100);
    elementmenu_Fill(x + 6, y + CARD_HEAD - 12, w - 12, 12, elementmenu_MixColor(nBranch, 62), 100);
    elementmenu_Fill(x + 14, y + CARD_HEAD + 2, w - 28, 2, bChosen ? COLOR_BRASS : COLOR_STEEL, 100);
    elementmenu_DrawText(pInfo->aszBranch[nBranch], x + 22, y + CARD_HEAD / 2 + 3, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    snprintf(szText, sizeof szText, "%d / %d", ELEMENT_GetSpent(s_nElement, nBranch), nMax);
    elementmenu_DrawText(szText, x + w - 22, y + CARD_HEAD / 2 + 3, GRPX_ALIGN_RIGHT, 0, COLOR_TEXT);
    elementmenu_GetPlace(nFirst, &nTopX, &nTopY);
    elementmenu_GetPlace(nLast, &nLastX, &nLastY);
    ELEMENTICON_DrawCircle(s_nElement, nTopX, (nTopY + nLastY) / 2);
    for (int i = 0; i < pShape->nSteps; i++) {
        elementmenu_DrawStep(nFirst + pShape->aStep[i][0], nFirst + pShape->aStep[i][1]);
    }
    for (int i = nFirst; i <= nLast; i++) {
        ControlButton_Draw(s_apNode[i]);
    }
    elementmenu_DrawText(pInfo->aTalent[nLast].szName, nLastX, y + h - NAME_H / 2 - 4, GRPX_ALIGN_CENTER, 0,
                         elementmenu_GetState(nLast) == TALENTSTATE_CLOSED ? COLOR_DIM : COLOR_GOLD);
}

/* ---- the head: the name, what the colours of the places mean, and the points */

static void elementmenu_DrawLegend(int x, int nMidY)
{
    static const struct {
        const char *szText;
        unsigned nRGB;
    } s_aLegend[] = {{"Learned", 0}, {"Open", COLOR_BRASS}, {"Locked", 0x646474}};

    for (int i = 0; i < 3; i++) {
        elementmenu_FillCut(x, nMidY - 9, 18, 18, 6, COLOR_LINE, 100);
        elementmenu_FillCut(x + 2, nMidY - 7, 14, 14, 4, i == 0 ? elementmenu_GetColor(7) : s_aLegend[i].nRGB, 100);
        elementmenu_FillCut(x + 6, nMidY - 3, 6, 6, 2, COLOR_LINE, 100);
        elementmenu_DrawText(s_aLegend[i].szText, x + 26, nMidY, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
        x += 26 + GRPX_GetTextWidthWithFont(s_aLegend[i].szText, (int)strlen(s_aLegend[i].szText), 0) + 20;
    }
}

static void elementmenu_DrawHead(void)
{
    const int x = (int)s_Head.nX, y = (int)s_Head.nY, nRight = x + (int)s_Head.nW;
    const int nPoints = ELEMENT_GetPoints(s_nElement), nSpent = ELEMENT_GetSpent(s_nElement, -1);
    const int nBarX = nRight - 10 * ELEMENT_POINTS;
    char szText[64];

    ELEMENTICON_DrawPart(s_nElement, TALENTART_TITLE, x + 28, y + HEAD_H / 2);
    snprintf(szText, sizeof szText, "%s Talents", ELEMENT_GetInfo(s_nElement)->szName);
    elementmenu_DrawText(szText, x + 64, y + 20, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    elementmenu_DrawText("Choose your path", x + 64, y + 46, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    elementmenu_DrawLegend((x + 64 + nBarX) / 2 - 40, y + HEAD_H / 2);
    elementmenu_DrawText("Points available", nBarX, y + 20, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    snprintf(szText, sizeof szText, "%d / %d", nPoints, ELEMENT_POINTS);
    elementmenu_DrawText(szText, nRight - 2, y + 20, GRPX_ALIGN_RIGHT, 1, nPoints > 0 ? COLOR_BONUS : COLOR_GOLD);
    for (int i = 0; i < ELEMENT_POINTS; i++) { /* spent, to be spent, still to be won */
        elementmenu_Fill(nBarX + 10 * i, y + 42, 8, 8,
                         i < nSpent ? elementmenu_GetColor(6) : i < nSpent + nPoints ? COLOR_BONUS : 0x322e38, 100);
    }
    elementmenu_Fill(x, y + HEAD_H - 4, (int)s_Head.nW, 2, COLOR_FRAME, 100);
}

/* ---- the bar: what is chosen */

static void elementmenu_DrawMaterial(int nItem, int nMidX, int y)
{
    const int nItemID = TRIAL_GetItemID(s_nElement, nItem);
    char szText[16];

    TRIALICON_Draw(TRIAL_GetItemIcon(nItemID), nMidX, y, GRPX_ALIGN_CENTER, 0);
    snprintf(szText, sizeof szText, "x %d", (int)INVEN_GetItemCount(nItemID));
    elementmenu_DrawText(szText, nMidX, y + 74, GRPX_ALIGN_CENTER, 0, COLOR_TEXT);
}

static void elementmenu_DrawBarElement(int nMiddleX)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(s_nElement);
    const int x = (int)s_Bar.nX, y = (int)s_Bar.nY, nPitch = s_Bar.nW >= WIDE ? 76 : 62, nTextX = nMiddleX + 3 * nPitch + 16;
    char szText[128];

    ELEMENTICON_DrawPart(s_nElement, TALENTART_LARGE_LEARNED, x + 16 + PLACE_BIG / 2, y + BAR_H / 2);
    ELEMENTICON_DrawTalent(s_nElement, ELEMENT_ITSELF, x + 16 + PLACE_BIG / 2, y + BAR_H / 2, 1, 0);
    for (int i = 0; i < 3; i++) {
        elementmenu_DrawMaterial(i, nMiddleX + 6 + nPitch / 2 + nPitch * i, y + 18);
    }
    snprintf(szText, sizeof szText, "Rune: 15 %s", pInfo->aszMaterial[0][0]);
    elementmenu_DrawText(szText, nTextX, y + 24, GRPX_ALIGN_LEFT, 0, COLOR_GOLD);
    elementmenu_DrawText("+ 1 Blank Rune, fused", nTextX, y + 44, GRPX_ALIGN_LEFT, 0, COLOR_GOLD);
    snprintf(szText, sizeof szText, s_Bar.nW >= WIDE ? "Best wave: %d / %d  (%d x)" : "Best wave: %d / %d",
             TRIAL_GetBestWave(s_nElement), TRIAL_WAVES, TRIAL_GetClears(s_nElement));
    elementmenu_DrawText(szText, nTextX, y + 66, GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
    for (int i = 0; i < 2; i++) {
        snprintf(szText, sizeof szText, "%d: %s", 5 * (i + 1), pInfo->aMonster[TRIALMONSTER_BOSS1 + i].szName);
        elementmenu_DrawText(szText, nTextX, y + 86 + 20 * i, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    }
}

static void elementmenu_DrawBarTalent(int nMiddleX)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(s_nElement);
    const int nRank = ELEMENT_GetRank(s_nElement, s_nSelected), nMax = ELEMENT_GetMaxRank(s_nSelected);
    const int nNeed = ELEMENT_GetNeed(ELEMENT_GetRing(s_nSelected)), x = (int)s_Bar.nX, y = (int)s_Bar.nY;
    const char *szBranch = pInfo->aszBranch[s_nSelected / ELEMENT_NODES];
    const int bOpen = ELEMENT_IsOpen(s_nElement, s_nSelected);
    char szText[128];

    elementmenu_DrawPlace(s_nSelected, x + 16 + PLACE_BIG / 2, y + BAR_H / 2, 1);
    elementmenu_DrawText(pInfo->aTalent[s_nSelected].szName, elementmenu_GetTextX(), y + 26, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    snprintf(szText, sizeof szText, "Rank %d / %d", nRank, nMax);
    elementmenu_DrawText(szText, nMiddleX - 14, y + 26, GRPX_ALIGN_RIGHT, 0, nRank > 0 ? COLOR_BONUS : COLOR_DIM);
    nMiddleX += 16;
    elementmenu_DrawText("Requires", nMiddleX, y + 26, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    if (nNeed == 0) {
        snprintf(szText, sizeof szText, "Nothing");
    } else {
        snprintf(szText, sizeof szText, "%d points in %s", nNeed, szBranch);
    }
    elementmenu_DrawText(szText, nMiddleX, y + 50, GRPX_ALIGN_LEFT, 0, bOpen ? COLOR_GOLD : COLOR_NONE);
    if (nRank == nMax) {
        elementmenu_DrawText("Fully learned", nMiddleX, y + 84, GRPX_ALIGN_LEFT, 0, COLOR_BONUS);
    } else {
        elementmenu_DrawText("Cost: 1 point", nMiddleX, y + 78, GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
        if (ELEMENT_GetPoints(s_nElement) == 0) {
            elementmenu_DrawText(ELEMENT_GetSpent(s_nElement, -1) >= ELEMENT_POINTS ? "All points are spent" : "Its trial gives points",
                                 nMiddleX, y + 102, GRPX_ALIGN_LEFT, 0, COLOR_NONE);
        }
    }
}

static void elementmenu_DrawBar(void)
{
    const int y = (int)s_Bar.nY, nRight = (int)(s_Bar.nX + s_Bar.nW), nMiddleX = elementmenu_GetMiddleX();

    elementmenu_DrawPlate(&s_Bar, COLOR_FRAME, 0x17131a);
    elementmenu_Fill(nMiddleX, y + 18, 2, BAR_H - 36, COLOR_FRAME, 100);
    elementmenu_Fill(nRight - s_nSideW, y + 18, 2, BAR_H - 36, COLOR_FRAME, 100);
    X_TEXTCTRL_DrawTextControl(&s_Text, elementmenu_GetTextX(), s_nSelected == ELEMENT_ITSELF ? y + (BAR_H - s_Text.nHeight) / 2 : y + 46);
    if (s_nSelected == ELEMENT_ITSELF) {
        elementmenu_DrawBarElement(nMiddleX);
    } else {
        elementmenu_DrawBarTalent(nMiddleX);
    }
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlButton_Draw(s_apButton[i]);
    }
    if (s_bFocus) {
        const UIRECT rect = ControlObject_GetAbsoluteRect(s_apButton[BUTTON_FIRST]);

        ELEMENTICON_DrawBrackets(s_nElement, (int)rect.nX, (int)rect.nY - 6, (int)rect.nW, PILL_H + 12);
    }
}

static void elementmenu_DrawFirst(ControlObject *pControl)
{
    if (s_nSelected == ELEMENT_ITSELF) {
        PILL_Draw(pControl, "Enter trial", 1, 1);
    } else {
        PILL_Draw(pControl, "Learn", ELEMENT_CanLearn(s_nElement, s_nSelected), 1);
    }
}

static void elementmenu_DrawSecond(ControlObject *pControl)
{
    if (s_nSelected == ELEMENT_ITSELF) {
        PILL_Draw(pControl, "Reset", ELEMENT_GetSpent(s_nElement, -1) > 0, 0);
    } else {
        PILL_Draw(pControl, "Back", 1, 0);
    }
}

static void elementmenu_Draw(void)
{
    elementmenu_Fill(0, 0, (int)s_nScreenW, (int)s_nScreenH, 0x08060a, 70);
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        ControlButton_Draw(s_apElement[i]);
    }
    ControlButton_Draw(s_pTalk);
    elementmenu_DrawHead();
    for (int i = 0; i < ELEMENT_BRANCHES; i++) {
        elementmenu_DrawBranch(i);
    }
    elementmenu_DrawBar();
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void elementmenu_Layout(void)
{
    int nListW, nCellW, nCellH, nLeft, nWide, nCardW, nCardY;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nListW = MATH_Min(MATH_Max((int)s_nScreenW * 14 / 100, LIST_W_MIN), LIST_W_MAX);
    nLeft = EDGE + nListW + GAP;
    nWide = (int)s_nScreenW - nLeft - GAP;
    s_Head = (UIRECT){nLeft, GAP, nWide, HEAD_H};
    s_Bar = (UIRECT){nLeft, s_nScreenH - GAP - BAR_H, nWide, BAR_H};
    nCardY = GAP + HEAD_H + 2;
    nCardW = (nWide - (ELEMENT_BRANCHES - 1) * GAP) / ELEMENT_BRANCHES;
    for (int i = 0; i < ELEMENT_BRANCHES; i++) {
        s_aCard[i] = (UIRECT){nLeft + i * (nCardW + GAP), nCardY, nCardW, s_Bar.nY - 6 - nCardY};
    }
    s_nSideW = nWide >= WIDE ? 230 : 186;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    nCellW = (nListW - LIST_GAP) / 2;
    nCellH = ((int)s_nScreenH - BACK_H - EDGE - (LIST_ROWS - 1) * LIST_GAP) / LIST_ROWS;
    for (int i = 0; i <= ELEMENT_COUNT; i++) {
        ControlObject_SetRect(i < ELEMENT_COUNT ? s_apElement[i] : s_pTalk, EDGE + i % 2 * (nCellW + LIST_GAP),
                              BACK_H + i / 2 * (nCellH + LIST_GAP), nCellW, nCellH);
    }
    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        const int nSize = elementmenu_IsBig(i) ? PLACE_BIG : PLACE + 8;
        int x, y;

        elementmenu_GetPlace(i, &x, &y);
        ControlObject_SetRect(s_apNode[i], x - nSize / 2, y - nSize / 2, nSize, nSize);
    }
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlObject_SetRect(s_apButton[i], s_Bar.nX + s_Bar.nW - s_nSideW + 8, s_Bar.nY + 13 + i * (PILL_H + 8), s_nSideW - 18, PILL_H);
    }
    elementmenu_SetText();
}

static ControlObject *elementmenu_CreateButton(CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw, int nID)
{
    ControlObject *pButton = ControlButton_Create(s_pScene, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    ControlObject_SetID(pButton, (unsigned)nID);
    return pButton;
}

void Scene_Init_POPUP_SC_TALENTS(void)
{
    UI_SetRefreshLCDFlag(1);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = elementmenu_CreateButton(elementmenu_Close, elementmenu_DrawBack, 0);
    ControlObject_SetRect(s_pBack, 0, 2, 74, 81);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        s_apElement[i] = elementmenu_CreateButton(elementmenu_ButtonElementExe, elementmenu_DrawElement, i);
    }
    s_pTalk = elementmenu_CreateButton(elementmenu_ButtonTalkExe, elementmenu_DrawTalk, 0);
    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        s_apNode[i] = elementmenu_CreateButton(elementmenu_ButtonNodeExe, elementmenu_DrawNode, i);
    }
    s_apButton[BUTTON_FIRST] = elementmenu_CreateButton(elementmenu_ButtonFirstExe, elementmenu_DrawFirst, 0);
    s_apButton[BUTTON_SECOND] = elementmenu_CreateButton(elementmenu_ButtonSecondExe, elementmenu_DrawSecond, 0);
    X_TEXTCTRL_InitTextControl(&s_Text);
    s_nSelected = ELEMENT_ITSELF;
    s_bFocus = 0;
    elementmenu_Layout();
}

void Scene_Process_POPUP_SC_TALENTS(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        elementmenu_Layout();
    }
    GAMEMENU_DrawBackground();
    GRPX_Start();
    elementmenu_Draw();
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_TALENTS(void)
{
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = s_pBack = NULL;
}

void Scene_Resume_POPUP_SC_TALENTS(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* ---- keys: the arrows go through the list and, from its right side on, over the trees ---- */

static void elementmenu_MoveInList(int nDX, int nDY)
{
    const int nPlace = s_nElement + nDX + 2 * nDY;

    if (nDX > 0 && (s_nElement % 2 == 1 || s_nElement == ELEMENT_COUNT - 1)) {
        elementmenu_Select(0);
    } else if (nPlace >= 0 && nPlace < ELEMENT_COUNT && (nDX == 0 || nPlace / 2 == s_nElement / 2)) {
        elementmenu_SelectElement(nPlace);
    }
}

/* The nearest talent in that direction; what lies aside counts more */
static void elementmenu_MoveInTrees(int nDX, int nDY)
{
    int nBest = -1, nBestWay = 1 << 20, nX, nY;

    elementmenu_GetPlace(s_nSelected, &nX, &nY);
    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        int x, y, nAhead, nAside;

        elementmenu_GetPlace(i, &x, &y);
        nAhead = (x - nX) * nDX + (y - nY) * nDY;
        nAside = MATH_Abs((x - nX) * nDY) + MATH_Abs((y - nY) * nDX);
        if (i != s_nSelected && nAhead > 10 && nAhead * 2 > nAside && nAhead + 2 * nAside < nBestWay &&
            (nDY == 0 || i / ELEMENT_NODES == s_nSelected / ELEMENT_NODES)) {
            nBest = i;
            nBestWay = nAhead + 2 * nAside;
        }
    }
    if (nBest >= 0) {
        elementmenu_Select(nBest);
    } else if (nDX < 0) {
        elementmenu_Select(ELEMENT_ITSELF);
    }
}

static void elementmenu_Move(int nDX, int nDY)
{
    SOUNDSYSTEM_Play(1);
    if (s_bFocus) {
        s_bFocus = 0;
    } else if (s_nSelected == ELEMENT_ITSELF) {
        elementmenu_MoveInList(nDX, nDY);
    } else {
        elementmenu_MoveInTrees(nDX, nDY);
    }
}

static void elementmenu_PressKey(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
        elementmenu_Close(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
        elementmenu_Move(0, -1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
        elementmenu_Move(0, 1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        elementmenu_Move(-1, 0);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        elementmenu_Move(1, 0);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK) && s_nSelected == ELEMENT_ITSELF && !s_bFocus) {
        SOUNDSYSTEM_Play(1);
        s_bFocus = 1; /* and enters with the next one, so that nobody is in a trial by mistake */
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        elementmenu_ButtonFirstExe(NULL);
    }
}

int64_t Scene_Event_POPUP_SC_TALENTS(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pScene, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        elementmenu_PressKey();
        KEY_bPressed = 0;
    }
    return 1;
}
