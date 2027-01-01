/* elementmenu.c - PORT: the scene TALENTS, all that Nerissa the Elementalist has to offer, on the whole screen: the
 * elements at the left, the talents of one of them on a wheel, and what is chosen there at the right. Nothing here
 * is in the original. */
#include <math.h>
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
#define EDGE        4
#define BACK_H      84 /* the back button, above the elements */
#define LIST_W_MIN  164
#define LIST_W_MAX  236
#define LIST_ROWS   7
#define LIST_GAP    4
#define PANEL_W_MAX 470
#define PANEL_W_WIDE 330
#define PAD         14
#define NODE_SIZE   (ELEMENTICON_SIZE + 4)
#define BUTTON_H    58
#define PILL_H      48 /* what is seen of it */
#define BUTTON_GAP  10
#define MATERIALS_H 92

/* Pictures of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK_ON 2
#define LOC_BACK    3

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e
#define COLOR_OFF   0x5c564e
#define COLOR_NONE  0xf08070

/* What is chosen on the wheel: a talent or */
#define HUB ELEMENT_TALENTS

enum { BUTTON_FIRST, BUTTON_SECOND, BUTTON_COUNT }; /* learn or enter, back to the element or reset */

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_apElement[ELEMENT_COUNT];
static ControlObject *s_pTalk; /* in the last place of the list */
static ControlObject *s_apNode[ELEMENT_TALENTS + 1];
static ControlObject *s_apButton[BUTTON_COUNT];
static int64_t s_nScreenW, s_nScreenH;
static int s_nMidX, s_nMidY; /* of the wheel */
static UIRECT s_Panel;
static int s_nFont; /* of the texts in there, with more room a larger one */
static int s_nLineH;
static int s_nElement; /* stays from one time to the next */
static int s_nSelected = HUB;
static int s_bList;   /* the keys move in the list */
static X_TEXTCTRL s_Text;

static void elementmenu_SetText(void)
{
    char szText[256];

    if (s_nSelected == HUB) {
        snprintf(szText, sizeof szText, "%s", ELEMENT_GetInfo(s_nElement)->szText);
    } else {
        ELEMENT_Describe(s_nElement, s_nSelected, ELEMENT_GetRank(s_nElement, s_nSelected), szText, sizeof szText);
    }
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, szText, (int)s_Panel.nW - 2 * PAD, 0, s_nFont, 0xffffffff);
}

static void elementmenu_Select(int nTalent)
{
    s_nSelected = nTalent;
    elementmenu_SetText();
}

static void elementmenu_SelectElement(int nElement)
{
    s_nElement = nElement;
    elementmenu_Select(HUB);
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
    s_bList = 1;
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
    s_bList = 0;
    elementmenu_Select((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t elementmenu_ButtonFirstExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nSelected == HUB) {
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
    if (s_nSelected == HUB) {
        ELEMENT_Reset(s_nElement);
    } else {
        elementmenu_Select(HUB);
    }
    return CONTROL_HANDLED;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static void elementmenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

static void elementmenu_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nColor)
{
    SELECTMODE_DrawText(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont, nColor);
}

/* A number on a small plate around nMidX, nMidY */
static void elementmenu_DrawNumber(const char *szText, int nMidX, int nMidY, unsigned nColor)
{
    const int nW = GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 0) + 8;

    GRPX_FillRectRGBAlpha(nMidX - nW / 2 - 1, nMidY - 10, nW + 2, 20, 112, 90, 58, 100);
    GRPX_FillRectRGBAlpha(nMidX - nW / 2, nMidY - 9, nW, 18, 14, 11, 12, 100);
    elementmenu_DrawText(szText, nMidX, nMidY, GRPX_ALIGN_CENTER, 0, nColor);
}

/* Only the sign; a ring for the chosen one, and a green dot while there are points to spend */
static void elementmenu_DrawSign(ControlObject *pControl, int nSign, int bRing, int bDot)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nX = (int)(rect.nX + rect.nW / 2), nY = (int)(rect.nY + rect.nH / 2);

    if (bRing || MENU_IsPressed(pControl)) {
        ELEMENTICON_DrawRing(nX, nY);
    }
    ELEMENTICON_DrawSign(nSign, nX, nY);
    if (bDot) {
        GRPX_FillRectRGBAlpha(nX + 20, nY - 28, 8, 12, 12, 8, 12, 100);
        GRPX_FillRectRGBAlpha(nX + 18, nY - 26, 12, 8, 12, 8, 12, 100);
        GRPX_FillRectRGBAlpha(nX + 20, nY - 26, 8, 8, 110, 226, 92, 100);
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

/* Where a talent is, from the middle of the wheel */
static void elementmenu_GetPlace(int nTalent, int *pnX, int *pnY)
{
    static const struct {
        float fAside, fFar;
    } s_aPlace[ELEMENT_NODES] = {{0, 86}, {-35, 142}, {35, 142}, {-15, 197}, {15, 197}, {0, 250}};
    const float fAngle = ((float)(nTalent / ELEMENT_NODES * 120 - 90) + s_aPlace[nTalent % ELEMENT_NODES].fAside) * 3.14159265f / 180.0f;

    *pnX = nTalent == HUB ? 0 : (int)lroundf(cosf(fAngle) * s_aPlace[nTalent % ELEMENT_NODES].fFar);
    *pnY = nTalent == HUB ? 0 : (int)lroundf(sinf(fAngle) * s_aPlace[nTalent % ELEMENT_NODES].fFar);
}

/* From one talent outwards to the next, in the colours of the element once that is open */
static void elementmenu_DrawLine(int nFrom, int nTo)
{
    const int bOpen = ELEMENT_IsOpen(s_nElement, nTo) && ELEMENT_GetRank(s_nElement, nFrom) > 0;
    const uint8_t *pRGB = ELEMENTART_GetColor(s_nElement, 6);
    const int nColor = bOpen ? (int)(0xff000000u | (unsigned)pRGB[2] << 16 | (unsigned)pRGB[1] << 8 | pRGB[0]) : (int)0xff6a6660u;
    int x1, y1, x2, y2, bFlat;

    elementmenu_GetPlace(nFrom, &x1, &y1);
    elementmenu_GetPlace(nTo, &x2, &y2);
    bFlat = MATH_Abs(x2 - x1) > MATH_Abs(y2 - y1);
    for (int i = -2; i <= 2; i++) {
        GRPX_DrawLine(s_nMidX + x1 + (bFlat ? 0 : i), s_nMidY + y1 + (bFlat ? i : 0), s_nMidX + x2 + (bFlat ? 0 : i),
                      s_nMidY + y2 + (bFlat ? i : 0), MATH_Abs(i) == 2 ? (int)0xff0c0a0cu : nColor);
    }
}

static void elementmenu_DrawNode(ControlObject *pControl)
{
    const int nTalent = (int)ControlObject_GetID(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY;
    const int bOn = !s_bList && (nTalent == s_nSelected || MENU_IsPressed(pControl));
    int nRank, nMax, bOpen;
    char szText[16];

    if (nTalent == HUB) {
        return; /* part of the wheel */
    }
    nRank = ELEMENT_GetRank(s_nElement, nTalent);
    nMax = ELEMENT_GetMaxRank(nTalent);
    bOpen = ELEMENT_IsOpen(s_nElement, nTalent);
    GRPX_FillRectRGBAlpha(x - 2, y - 2, NODE_SIZE + 4, NODE_SIZE + 4, 10, 8, 10, 100);
    if (nRank == nMax) { /* gold, green while there is more to learn, grey */
        GRPX_FillRectRGBAlpha(x, y, NODE_SIZE, NODE_SIZE, 250, 204, 92, 100);
    } else if (bOpen && (nRank > 0 || ELEMENT_GetPoints(s_nElement) > 0)) {
        GRPX_FillRectRGBAlpha(x, y, NODE_SIZE, NODE_SIZE, 86, 206, 84, 100);
    } else {
        GRPX_FillRectRGBAlpha(x, y, NODE_SIZE, NODE_SIZE, 112, 108, 104, 100);
    }
    ELEMENTICON_DrawTalent(s_nElement, nTalent, x + 2, y + 2, !bOpen);
    if (bOn) {
        for (int i = 0; i < 2; i++) {
            GRPX_FillRectRGBAlpha(x - 4, y - 4 + i * (NODE_SIZE + 5), NODE_SIZE + 8, 3, 255, 255, 255, 100);
            GRPX_FillRectRGBAlpha(x - 4 + i * (NODE_SIZE + 5), y - 4, 3, NODE_SIZE + 8, 255, 255, 255, 100);
        }
    }
    snprintf(szText, sizeof szText, "%d/%d", nRank, nMax);
    elementmenu_DrawNumber(szText, x + NODE_SIZE - 10, y + NODE_SIZE - 3,
                           nRank == nMax ? 0xfacc5c : bOpen ? COLOR_BONUS : COLOR_DIM);
}

static void elementmenu_DrawWheel(void)
{
    static const uint8_t s_aStep[][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 5}};
    static const int s_aRingY[ELEMENT_RINGS] = {0, 114, 170, 224};
    char szText[8];

    ELEMENTICON_DrawWheel(s_nElement, s_nMidX, s_nMidY);
    if (s_nSelected == HUB && !s_bList) {
        const int n = ELEMENTWHEEL_HUB - 8;

        for (int i = 0; i < 4; i++) { /* four corners around it */
            const int x = s_nMidX + (i & 1 ? n - 14 : -n), y = s_nMidY + (i & 2 ? n - 3 : -n);

            GRPX_FillRectRGBAlpha(x, y, 14, 3, 255, 255, 255, 100);
            GRPX_FillRectRGBAlpha(s_nMidX + (i & 1 ? n - 3 : -n), s_nMidY + (i & 2 ? n - 14 : -n), 3, 14, 255, 255, 255, 100);
        }
    }
    for (int i = 0; i < ELEMENT_BRANCHES; i++) {
        for (size_t k = 0; k < sizeof s_aStep / sizeof s_aStep[0]; k++) {
            elementmenu_DrawLine(i * ELEMENT_NODES + s_aStep[k][0], i * ELEMENT_NODES + s_aStep[k][1]);
        }
    }
    for (int i = 1; i < ELEMENT_RINGS; i++) { /* between the branches, as many points as the ring needs */
        snprintf(szText, sizeof szText, "%d", ELEMENT_GetNeed(i));
        elementmenu_DrawNumber(szText, s_nMidX, s_nMidY + s_aRingY[i], COLOR_GOLD);
        elementmenu_DrawNumber(szText, s_nMidX - s_aRingY[i] * 866 / 1000, s_nMidY - s_aRingY[i] / 2, COLOR_GOLD);
        elementmenu_DrawNumber(szText, s_nMidX + s_aRingY[i] * 866 / 1000, s_nMidY - s_aRingY[i] / 2, COLOR_GOLD);
    }
    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        ControlButton_Draw(s_apNode[i]);
    }
}

static int elementmenu_DrawHead(int nIconElement, const char *szName, const char *szRight, unsigned nRightColor)
{
    const int x = (int)s_Panel.nX + PAD, y = (int)s_Panel.nY + PAD;
    const int nTextX = x + NODE_SIZE + 12;

    GRPX_FillRectRGBAlpha(x - 2, y - 2, NODE_SIZE, NODE_SIZE, 196, 158, 96, 100);
    if (nIconElement >= 0) {
        ELEMENTICON_DrawElement(nIconElement, x, y, 0);
    } else {
        ELEMENTICON_DrawTalent(s_nElement, s_nSelected, x, y, !ELEMENT_IsOpen(s_nElement, s_nSelected));
    }
    elementmenu_DrawText(szName, nTextX, y + 11, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    elementmenu_DrawText(szRight, nTextX, y + 38, GRPX_ALIGN_LEFT, s_nFont, nRightColor);
    GRPX_FillRectRGBAlpha(x, y + NODE_SIZE + 6, (int)s_Panel.nW - 2 * PAD, 2, 112, 90, 58, 80);
    X_TEXTCTRL_DrawTextControl(&s_Text, x, y + NODE_SIZE + 16);
    return y + NODE_SIZE + 16 + s_Text.nHeight + 20;
}

static void elementmenu_DrawMaterial(int nItem, int nMidX, int y)
{
    const int nItemID = TRIAL_GetItemID(s_nElement, nItem);
    char szText[16];

    TRIALICON_Draw(TRIAL_GetItemIcon(nItemID), nMidX, y, GRPX_ALIGN_CENTER, 0);
    snprintf(szText, sizeof szText, "x %d", (int)INVEN_GetItemCount(nItemID));
    elementmenu_DrawText(szText, nMidX, y + 72, GRPX_ALIGN_CENTER, s_nFont, COLOR_TEXT);
}

static void elementmenu_DrawPanelElement(void)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(s_nElement);
    const int x = (int)s_Panel.nX + PAD, nW = (int)s_Panel.nW - 2 * PAD, nPoints = ELEMENT_GetPoints(s_nElement);
    const int nSpent = ELEMENT_GetSpent(s_nElement, -1);
    char szText[128];
    int y;

    snprintf(szText, sizeof szText, "Points: %d  (%d / %d)", nPoints, nSpent, ELEMENT_POINTS);
    y = elementmenu_DrawHead(s_nElement, pInfo->szName, szText, nPoints > 0 ? COLOR_BONUS : COLOR_TEXT);
    for (int i = 0; i < 3; i++) {
        elementmenu_DrawMaterial(i, x + nW * (2 * i + 1) / 6, y - 10);
    }
    y += MATERIALS_H;
    snprintf(szText, sizeof szText, "15 x %s", pInfo->aszMaterial[0][0]);
    elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, COLOR_GOLD);
    elementmenu_DrawText("+ 1 x Blank Rune", x, y + s_nLineH - 4, GRPX_ALIGN_LEFT, s_nFont, COLOR_GOLD);
    elementmenu_DrawText("at a Fusion Machine", x, y + 2 * (s_nLineH - 4), GRPX_ALIGN_LEFT, s_nFont, COLOR_GOLD);
    y += 3 * s_nLineH;
    snprintf(szText, sizeof szText, "Best wave: %d / %d  (%d x)", TRIAL_GetBestWave(s_nElement), TRIAL_WAVES,
             TRIAL_GetClears(s_nElement));
    elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, COLOR_TEXT);
    for (int i = 0; i < 2; i++) {
        snprintf(szText, sizeof szText, "Wave %d: %s", 5 * (i + 1), pInfo->aMonster[TRIALMONSTER_BOSS1 + i].szName);
        elementmenu_DrawText(szText, x, y + (i + 1) * s_nLineH, GRPX_ALIGN_LEFT, s_nFont, COLOR_DIM);
    }
}

static void elementmenu_DrawPanelTalent(void)
{
    const ELEMENTTALENT *pTalent = &ELEMENT_GetInfo(s_nElement)->aTalent[s_nSelected];
    const int nRank = ELEMENT_GetRank(s_nElement, s_nSelected), nMax = ELEMENT_GetMaxRank(s_nSelected);
    const int nBranch = s_nSelected / ELEMENT_NODES, nNeed = ELEMENT_GetNeed(ELEMENT_GetRing(s_nSelected));
    const int x = (int)s_Panel.nX + PAD;
    char szText[128], szRight[48];
    int y;

    snprintf(szRight, sizeof szRight, "%s   Rank %d / %d", ELEMENT_GetInfo(s_nElement)->aszBranch[nBranch], nRank, nMax);
    y = elementmenu_DrawHead(-1, pTalent->szName, szRight, nRank > 0 ? COLOR_BONUS : COLOR_TEXT);
    for (int i = 1; i <= nMax && nMax > 1; i++) {
        snprintf(szText, sizeof szText, "Rank %d:  %d%s", i, pTalent->nStep * i,
                 pTalent->nKind == ELEMENTKIND_REACH || pTalent->nKind == ELEMENTKIND_JUMP || pTalent->nKind == ELEMENTKIND_TIME ? "" : "%");
        elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, i == nRank ? COLOR_BONUS : i < nRank ? COLOR_TEXT : COLOR_DIM);
        y += s_nLineH;
    }
    y += 8;
    if (!ELEMENT_IsOpen(s_nElement, s_nSelected)) {
        snprintf(szText, sizeof szText, "Spend %d points in %s first", nNeed, ELEMENT_GetInfo(s_nElement)->aszBranch[nBranch]);
        elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, COLOR_NONE);
    } else if (nRank < nMax && ELEMENT_GetPoints(s_nElement) == 0) {
        elementmenu_DrawText(ELEMENT_GetSpent(s_nElement, -1) >= ELEMENT_POINTS ? "All 30 points are spent" : "Its trial gives you points", x, y,
                             GRPX_ALIGN_LEFT, s_nFont, COLOR_NONE);
    } else if (nRank < nMax) {
        snprintf(szText, sizeof szText, "Points: %d", ELEMENT_GetPoints(s_nElement));
        elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, COLOR_BONUS);
    }
}

/* A bar with round ends, in steps as large as the pixels of the signs */
static void elementmenu_FillPill(int x, int y, int w, int h, unsigned nRGB)
{
    const float fRadius = (float)h / 2.0f;
    int nTop = 0, nLast = -1;

    for (int i = 0; i <= h; i += 2) { /* rows of the same width at once */
        const float fY = (float)i + 1.0f - fRadius;
        const int nIn = i >= h ? -2 : (int)lroundf((fRadius - sqrtf(fRadius * fRadius - fY * fY)) / 2.0f) * 2;

        if (nIn != nLast) {
            if (nLast >= 0) {
                GRPX_FillRectRGBAlpha(x + nLast, y + nTop, w - 2 * nLast, i - nTop, nRGB >> 16, nRGB >> 8 & 255, nRGB & 255, 100);
            }
            nTop = i;
            nLast = nIn;
        }
    }
}

/* bMain: the one that matters is filled, the other one has only its edge */
static void elementmenu_DrawButton(ControlObject *pControl, const char *szText, int bEnabled, int bMain)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX + 6, y = (int)rect.nY, w = (int)rect.nW - 12; /* clear of the corners of the frame */
    const int bPressed = bEnabled && MENU_IsPressed(pControl);

    elementmenu_FillPill(x, y, w, PILL_H, !bEnabled ? 0x3a342c : bMain ? COLOR_GOLD : 0x7d6a46);
    elementmenu_FillPill(x + 2, y + 2, w - 4, PILL_H - 4, bPressed ? 0x8a6a3c : bMain && bEnabled ? 0x54401f : 0x15110f);
    elementmenu_DrawText(szText, x + w / 2, y + PILL_H / 2, GRPX_ALIGN_CENTER, 1,
                         !bEnabled ? COLOR_OFF : bPressed || bMain ? COLOR_TEXT : COLOR_GOLD);
}

static void elementmenu_DrawFirst(ControlObject *pControl)
{
    if (s_nSelected == HUB) {
        elementmenu_DrawButton(pControl, "Enter trial", 1, 1);
    } else {
        elementmenu_DrawButton(pControl, "Learn", ELEMENT_CanLearn(s_nElement, s_nSelected), 1);
    }
}

static void elementmenu_DrawSecond(ControlObject *pControl)
{
    if (s_nSelected == HUB) {
        elementmenu_DrawButton(pControl, "Reset", ELEMENT_GetSpent(s_nElement, -1) > 0, 0);
    } else {
        elementmenu_DrawButton(pControl, "Back", 1, 0);
    }
}

static void elementmenu_Draw(void)
{
    const int x = (int)s_Panel.nX, y = (int)s_Panel.nY, w = (int)s_Panel.nW, h = (int)s_Panel.nH;

    GRPX_FillRectRGBAlpha(0, 0, (int)s_nScreenW, (int)s_nScreenH, 8, 6, 10, 55);
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        ControlButton_Draw(s_apElement[i]);
    }
    ControlButton_Draw(s_pTalk);
    elementmenu_DrawWheel();
    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 60);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    if (s_nSelected == HUB) {
        elementmenu_DrawPanelElement();
    } else {
        elementmenu_DrawPanelTalent();
    }
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlButton_Draw(s_apButton[i]);
    }
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void elementmenu_Layout(void)
{
    const int nWheel = 2 * ELEMENTWHEEL_RADIUS;
    int nListW, nCellW, nCellH, nFree, nButtonW, bWide;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nFree = (int)s_nScreenW - nWheel - 4 * EDGE;
    nListW = MATH_Min(MATH_Max(nFree * 30 / 100, LIST_W_MIN), LIST_W_MAX);
    s_Panel.nW = MATH_Min(nFree - nListW, PANEL_W_MAX);
    s_Panel.nX = s_nScreenW - EDGE - s_Panel.nW;
    s_Panel.nY = EDGE;
    s_Panel.nH = s_nScreenH - 2 * EDGE;
    s_nMidX = (EDGE + nListW + (int)s_Panel.nX) / 2;
    s_nMidY = (int)s_nScreenH / 2;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    nCellW = (nListW - LIST_GAP) / 2;
    nCellH = ((int)s_nScreenH - BACK_H - EDGE - (LIST_ROWS - 1) * LIST_GAP) / LIST_ROWS;
    for (int i = 0; i <= ELEMENT_COUNT; i++) {
        ControlObject_SetRect(i < ELEMENT_COUNT ? s_apElement[i] : s_pTalk, EDGE + i % 2 * (nCellW + LIST_GAP),
                              BACK_H + i / 2 * (nCellH + LIST_GAP), nCellW, nCellH);
    }
    for (int i = 0; i <= HUB; i++) {
        const int nSize = i == HUB ? 2 * ELEMENTWHEEL_HUB - 20 : NODE_SIZE;
        int x, y;

        elementmenu_GetPlace(i, &x, &y);
        ControlObject_SetRect(s_apNode[i], s_nMidX + x - nSize / 2, s_nMidY + y - nSize / 2, nSize, nSize);
    }
    bWide = s_Panel.nW >= PANEL_W_WIDE; /* the buttons side by side */
    s_nFont = bWide ? 1 : 0;
    s_nLineH = bWide ? 32 : 26;
    nButtonW = bWide ? ((int)s_Panel.nW - 2 * PAD - BUTTON_GAP) / 2 : (int)s_Panel.nW - 2 * PAD;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlObject_SetRect(s_apButton[i], s_Panel.nX + PAD + (bWide ? i * (nButtonW + BUTTON_GAP) : 0),
                              s_Panel.nY + s_Panel.nH - PAD - BUTTON_H - (bWide ? 0 : (1 - i) * (BUTTON_H + BUTTON_GAP)),
                              nButtonW, BUTTON_H);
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
    for (int i = 0; i <= HUB; i++) {
        s_apNode[i] = elementmenu_CreateButton(elementmenu_ButtonNodeExe, elementmenu_DrawNode, i);
    }
    s_apButton[BUTTON_FIRST] = elementmenu_CreateButton(elementmenu_ButtonFirstExe, elementmenu_DrawFirst, 0);
    s_apButton[BUTTON_SECOND] = elementmenu_CreateButton(elementmenu_ButtonSecondExe, elementmenu_DrawSecond, 0);
    X_TEXTCTRL_InitTextControl(&s_Text);
    s_nSelected = HUB;
    s_bList = 1;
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

/* ---- keys: the arrows go through the list and, from its right side on, over the wheel ---- */

static void elementmenu_MoveInList(int nDX, int nDY)
{
    const int nPlace = s_nElement + nDX + 2 * nDY;

    if (nDX > 0 && (s_nElement % 2 == 1 || s_nElement == ELEMENT_COUNT - 1)) {
        s_bList = 0;
        elementmenu_Select(HUB);
    } else if (nPlace >= 0 && nPlace < ELEMENT_COUNT && (nDX == 0 || nPlace / 2 == s_nElement / 2)) {
        elementmenu_SelectElement(nPlace);
    }
}

/* The nearest place in that direction; what lies aside counts more */
static void elementmenu_MoveOnWheel(int nDX, int nDY)
{
    int nBest = -1, nBestWay = 1 << 20, nX, nY;

    elementmenu_GetPlace(s_nSelected, &nX, &nY);
    for (int i = 0; i <= HUB; i++) {
        int x, y, nAhead, nAside;

        elementmenu_GetPlace(i, &x, &y);
        nAhead = (x - nX) * nDX + (y - nY) * nDY;
        nAside = MATH_Abs((x - nX) * nDY) + MATH_Abs((y - nY) * nDX);
        if (i != s_nSelected && nAhead > 10 && nAhead * 2 > nAside && nAhead + 2 * nAside < nBestWay) {
            nBest = i;
            nBestWay = nAhead + 2 * nAside;
        }
    }
    if (nBest >= 0) {
        elementmenu_Select(nBest);
    } else if (nDX < 0) {
        s_bList = 1;
        elementmenu_Select(HUB);
    }
}

static void elementmenu_Move(int nDX, int nDY)
{
    SOUNDSYSTEM_Play(1);
    if (s_bList) {
        elementmenu_MoveInList(nDX, nDY);
    } else {
        elementmenu_MoveOnWheel(nDX, nDY);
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
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK) && s_bList) { /* so that nobody is in a trial by mistake */
        elementmenu_ButtonNodeExe(s_apNode[HUB]);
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
