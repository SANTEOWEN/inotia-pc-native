/* elementmenu.c - PORT: the scene TALENTS, all that Nerissa the Elementalist has to offer, on the whole screen: the
 * elements at the left, the talents of one of them on a wheel, and what is chosen there at the right. Nothing here
 * is in the original, but the rings, the glow, the badges, the frames and the buttons are its own. */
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
#define PANEL_W_MIN 330 /* rather a smaller wheel */
#define PANEL_W_WIDE 380
#define PAD         20
#define NODE_SIZE    64
#define HEAD_SIZE    84  /* the large sign in the panel */
#define BUTTON_H     52
#define BUTTON_GAP  10
#define MATERIALS_H 92
#define BAND_H      38

/* Pictures of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK_ON 2
#define LOC_BACK    3

/* IMGSYS_UI_005: what is around a skill */
#define LOC_BADGE 15
#define LOC_RING  18
#define LOC_GLOW  20
/* IMGSYS_UI_003 */
#define LOC_CHECK 25
#define LOC_PLUS  26
/* The long button of IMGSYS_UI_012 */
#define LOC_LONG  24

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e
#define COLOR_OFF   0x8a8278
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
static int s_nZoom;          /* of the wheel, in percent */
static UIRECT s_Panel;
static int s_nFont; /* of the texts in there, with more room a larger one */
static int s_nLineH;
static int s_nElement; /* stays from one time to the next */
static int s_nSelected = HUB;
static int s_bList;   /* the keys move in the list */
static X_TEXTCTRL s_Text;
static const int s_aImage[] = {IMGSYS_UI_TITLE_SETTINGS_01, IMGSYS_UI_012}; /* the others always are there */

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

/* The round frame of a skill, nPercent as large, and the glow around the one that is chosen */
static void elementmenu_DrawRing(int nMidX, int nMidY, int nPercent, int bGlow)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_RING, nMidX, nMidY, nPercent, 1, 0);
    if (bGlow) {
        GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_GLOW, nMidX, nMidY, nPercent, 2, 0);
    }
}

/* A digit in a round badge, as the levels of the skills have it */
static void elementmenu_DrawBadge(int nNumber, int nMidX, int nMidY)
{
    static const uint8_t s_aDigit[] = {24, 29, 30, 34, 35, 40, 43, 44, 45, 45}; /* 0..8 of IMGSYS_UI_003 */

    MENU_DrawLoc(IMGSYS_UI_005, LOC_BADGE, nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
    if (nNumber <= 8) {
        MENU_DrawLoc(IMGSYS_UI_003, s_aDigit[nNumber], nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
    } else { /* there is none for 9 */
        elementmenu_DrawText("9", nMidX + 1, nMidY, GRPX_ALIGN_CENTER, 0, COLOR_GOLD);
    }
}

/* Only the sign; a ring for the chosen one, and a green dot while there are points to spend */
static void elementmenu_DrawSign(ControlObject *pControl, int nSign, int bRing, int bDot)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nX = (int)(rect.nX + rect.nW / 2), nY = (int)(rect.nY + rect.nH / 2);

    if (bRing) {
        ELEMENTICON_DrawTalent(s_nElement, ELEMENT_TALENTS, nX, nY, 1, 0);
        elementmenu_DrawRing(nX, nY, 84, 1);
    } else {
        ELEMENTICON_DrawSign(nSign, nX, nY - (MENU_IsPressed(pControl) ? 2 : 0));
    }
    if (bDot) {
        GRPX_FillRectRGBAlpha(nX + 24, nY - 30, 8, 12, 12, 8, 12, 100);
        GRPX_FillRectRGBAlpha(nX + 22, nY - 28, 12, 8, 12, 8, 12, 100);
        GRPX_FillRectRGBAlpha(nX + 24, nY - 28, 8, 8, 110, 226, 92, 100);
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
    } s_aPlace[ELEMENT_NODES] = {{0, 91}, {-34, 146}, {34, 146}, {-15, 199}, {15, 199}, {0, 243}};
    const float fAngle = ((float)(nTalent / ELEMENT_NODES * 120 - 90) + s_aPlace[nTalent % ELEMENT_NODES].fAside) * 3.14159265f / 180.0f;

    *pnX = nTalent == HUB ? 0 : (int)lroundf(cosf(fAngle) * s_aPlace[nTalent % ELEMENT_NODES].fFar);
    *pnY = nTalent == HUB ? 0 : (int)lroundf(sinf(fAngle) * s_aPlace[nTalent % ELEMENT_NODES].fFar);
}

/* From one talent outwards to the next, in the colours of the element once that is open */
static void elementmenu_DrawLine(int nFrom, int nTo)
{
    const int bOpen = ELEMENT_IsOpen(s_nElement, nTo) && ELEMENT_GetRank(s_nElement, nFrom) > 0;
    const uint8_t *pRGB = ELEMENTART_GetColor(s_nElement, 6);
    const int nColor = bOpen ? (int)(0xff000000u | (unsigned)pRGB[2] << 16 | (unsigned)pRGB[1] << 8 | pRGB[0]) : (int)0xff3e586eu;
    int x1, y1, x2, y2, bFlat;

    elementmenu_GetPlace(nFrom, &x1, &y1);
    elementmenu_GetPlace(nTo, &x2, &y2);
    bFlat = MATH_Abs(x2 - x1) > MATH_Abs(y2 - y1);
    for (int k = 0; k < 2; k++) { /* first a wide dark one */
        for (int i = k - 3; i <= 3 - k; i++) {
            if (k == 0 || MATH_Abs(i) <= 1) {
                GRPX_DrawLine(s_nMidX + x1 + (bFlat ? 0 : i), s_nMidY + y1 + (bFlat ? i : 0), s_nMidX + x2 + (bFlat ? 0 : i),
                              s_nMidY + y2 + (bFlat ? i : 0), k == 0 ? (int)0xff0c0a0cu : nColor);
            }
        }
    }
}

/* Round and in the ring of a skill; its badge has the rank, a tick once there is no more to learn, or a plus for a point that can
 * be spent here */
static void elementmenu_DrawNode(ControlObject *pControl)
{
    const int nTalent = (int)ControlObject_GetID(pControl);
    const int bOn = !s_bList && (nTalent == s_nSelected || MENU_IsPressed(pControl));
    int nRank, x, y;

    if (nTalent == HUB) {
        return; /* part of the wheel */
    }
    elementmenu_GetPlace(nTalent, &x, &y);
    x += s_nMidX;
    y += s_nMidY;
    nRank = ELEMENT_GetRank(s_nElement, nTalent);
    ELEMENTICON_DrawTalent(s_nElement, nTalent, x, y, 0, !ELEMENT_IsOpen(s_nElement, nTalent));
    elementmenu_DrawRing(x, y, 68, bOn);
    if (nRank == ELEMENT_GetMaxRank(nTalent)) {
        GAMEMENU_DrawPicture(IMGSYS_UI_003, LOC_CHECK, x + 22, y + 21, 42, 1, 0);
    } else if (nRank > 0) {
        elementmenu_DrawBadge(nRank, x + 22, y + 21);
    } else if (ELEMENT_CanLearn(s_nElement, nTalent)) {
        GAMEMENU_DrawPicture(IMGSYS_UI_003, LOC_PLUS, x + 22, y + 21, 42, 1, 0);
    }
}

static void elementmenu_DrawWheel(void)
{
    static const uint8_t s_aStep[][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 5}};
    static const int s_aRingY[ELEMENT_RINGS] = {0, 118, 173, 226};
    const GRPX_ZOOM Old = GRPX_SetZoom((GRPX_ZOOM){s_nMidX, s_nMidY, s_nZoom});

    ELEMENTICON_DrawWheel(s_nElement, s_nMidX, s_nMidY);
    ELEMENTICON_DrawTalent(s_nElement, HUB, s_nMidX, s_nMidY, 1, 0);
    if (s_nSelected == HUB && !s_bList) {
        GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_GLOW, s_nMidX, s_nMidY, 116, 2, 0);
    }
    for (int i = 0; i < ELEMENT_BRANCHES; i++) {
        for (size_t k = 0; k < sizeof s_aStep / sizeof s_aStep[0]; k++) {
            elementmenu_DrawLine(i * ELEMENT_NODES + s_aStep[k][0], i * ELEMENT_NODES + s_aStep[k][1]);
        }
    }
    for (int i = 1; i < ELEMENT_RINGS; i++) { /* between the branches, as many points as the ring needs */
        elementmenu_DrawBadge(ELEMENT_GetNeed(i), s_nMidX, s_nMidY + s_aRingY[i]);
        elementmenu_DrawBadge(ELEMENT_GetNeed(i), s_nMidX - s_aRingY[i] * 866 / 1000, s_nMidY - s_aRingY[i] / 2);
        elementmenu_DrawBadge(ELEMENT_GetNeed(i), s_nMidX + s_aRingY[i] * 866 / 1000, s_nMidY - s_aRingY[i] / 2);
    }
    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        ControlButton_Draw(s_apNode[i]);
    }
    GRPX_SetZoom(Old);
}

/* ---- the panel: what is chosen */

/* Returns where the next line goes. szSmall: below the name; the band below both has two texts, each in its corner */
static int elementmenu_DrawHead(const char *szName, const char *szSmall, const char *szLeft, const char *szRight, unsigned nRightColor)
{
    const int x = (int)s_Panel.nX + PAD, y = (int)s_Panel.nY + PAD, nW = (int)s_Panel.nW - 2 * PAD;
    const int nMidX = x + HEAD_SIZE / 2, nMidY = y + HEAD_SIZE / 2, nTextX = x + HEAD_SIZE + 10, nBandY = y + HEAD_SIZE + 8;

    ELEMENTICON_DrawTalent(s_nElement, s_nSelected, nMidX, nMidY, 1, s_nSelected != HUB && !ELEMENT_IsOpen(s_nElement, s_nSelected));
    elementmenu_DrawRing(nMidX, nMidY, 84, 0);
    elementmenu_DrawText(szName, nTextX, nMidY - 14, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    elementmenu_DrawText(szSmall, nTextX, nMidY + 15, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    UI_FillRoundRect2(x, nBandY, nW, BAND_H, 70);
    elementmenu_DrawText(szLeft, x + 14, nBandY + BAND_H / 2, GRPX_ALIGN_LEFT, s_nFont, COLOR_TEXT);
    elementmenu_DrawText(szRight, x + nW - 14, nBandY + BAND_H / 2, GRPX_ALIGN_RIGHT, s_nFont, nRightColor);
    X_TEXTCTRL_DrawTextControl(&s_Text, x + 2, nBandY + BAND_H + 12);
    return nBandY + BAND_H + 12 + s_Text.nHeight + 24;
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
    char szText[128], szRight[16];
    int y;

    snprintf(szText, sizeof szText, "Points: %d", nPoints);
    snprintf(szRight, sizeof szRight, "%d / %d", ELEMENT_GetSpent(s_nElement, -1), ELEMENT_POINTS);
    y = elementmenu_DrawHead(pInfo->szName, "Talents", szText, szRight, nPoints > 0 ? COLOR_BONUS : COLOR_GOLD);
    for (int i = 0; i < 3; i++) {
        elementmenu_DrawMaterial(i, x + nW * (2 * i + 1) / 6, y - 12);
    }
    y += MATERIALS_H;
    snprintf(szText, sizeof szText, "15 %s", pInfo->aszMaterial[0][0]);
    elementmenu_DrawText(szText, x + 2, y, GRPX_ALIGN_LEFT, 0, COLOR_GOLD);
    elementmenu_DrawText("+ 1 Blank Rune at a Fusion Machine", x + 2, y + s_nLineH, GRPX_ALIGN_LEFT, 0, COLOR_GOLD);
    y += 2 * s_nLineH + 8;
    snprintf(szText, sizeof szText, "Best wave: %d / %d  (%d x)", TRIAL_GetBestWave(s_nElement), TRIAL_WAVES,
             TRIAL_GetClears(s_nElement));
    elementmenu_DrawText(szText, x + 2, y, GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
    for (int i = 0; i < 2; i++) {
        snprintf(szText, sizeof szText, "Wave %d: %s", 5 * (i + 1), pInfo->aMonster[TRIALMONSTER_BOSS1 + i].szName);
        elementmenu_DrawText(szText, x + 2, y + (i + 1) * s_nLineH, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    }
}

static void elementmenu_DrawPanelTalent(void)
{
    const ELEMENTTALENT *pTalent = &ELEMENT_GetInfo(s_nElement)->aTalent[s_nSelected];
    const int nRank = ELEMENT_GetRank(s_nElement, s_nSelected), nMax = ELEMENT_GetMaxRank(s_nSelected);
    const int nBranch = s_nSelected / ELEMENT_NODES, nNeed = ELEMENT_GetNeed(ELEMENT_GetRing(s_nSelected));
    const int x = (int)s_Panel.nX + PAD + 2, nPoints = ELEMENT_GetPoints(s_nElement);
    const char *szBranch = ELEMENT_GetInfo(s_nElement)->aszBranch[nBranch];
    char szText[128], szRight[48];
    int y;

    snprintf(szText, sizeof szText, "Points: %d", nPoints);
    snprintf(szRight, sizeof szRight, "Rank %d / %d", nRank, nMax);
    y = elementmenu_DrawHead(pTalent->szName, szBranch, szText, szRight, nRank > 0 ? COLOR_BONUS : COLOR_GOLD);
    for (int i = 1; i <= nMax && nMax > 1; i++) {
        snprintf(szText, sizeof szText, "Rank %d:  %d%s", i, pTalent->nStep * i,
                 pTalent->nKind == ELEMENTKIND_REACH || pTalent->nKind == ELEMENTKIND_JUMP || pTalent->nKind == ELEMENTKIND_TIME ? "" : "%");
        elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, s_nFont, i == nRank ? COLOR_BONUS : i < nRank ? COLOR_TEXT : COLOR_DIM);
        y += s_nLineH + 2;
    }
    y += 8;
    if (!ELEMENT_IsOpen(s_nElement, s_nSelected)) {
        snprintf(szText, sizeof szText, "Spend %d points in %s first", nNeed, szBranch);
        elementmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, 0, COLOR_NONE);
    } else if (nRank < nMax && nPoints == 0) {
        elementmenu_DrawText(ELEMENT_GetSpent(s_nElement, -1) >= ELEMENT_POINTS ? "All points are spent" : "Its trial gives you points", x, y,
                             GRPX_ALIGN_LEFT, 0, COLOR_NONE);
    }
}

/* A long button of the original, made as short as it has to be: its left and its right end. nFrame: what its picture has around it */
static void elementmenu_DrawLong(int nImage, int nLoc, int nFrame, int x, int y, int w, int nMode, int nAlpha)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(nImage, nLoc);
    const int nLeft = w / 2, nRight = w - nLeft;

    if (pPart != NULL) {
        SGL_Texture *pTexture = IMGSYS_GetGroup(nImage);

        GRPX_DrawPartEx(pTexture, x, y - 13, pPart->nSrcX + nFrame, pPart->nSrcY, nLeft, pPart->nHeight, 0, 0, GRPX_ALIGN_LEFT, nMode,
                        nAlpha);
        GRPX_DrawPartEx(pTexture, x + nLeft, y - 13, pPart->nSrcX + pPart->nWidth - nFrame - nRight, pPart->nSrcY, nRight, pPart->nHeight,
                        0, 0, GRPX_ALIGN_LEFT, nMode, nAlpha);
    }
}

/* bMain: the one that matters is the brown one */
static void elementmenu_DrawButton(ControlObject *pControl, const char *szText, int bEnabled, int bMain)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, bPressed = bEnabled && MENU_IsPressed(pControl);

    elementmenu_DrawLong(IMGSYS_UI_012, LOC_LONG, 9, x, y, w, 1, !bEnabled ? 60 : bMain ? 0 : 35);
    if (bPressed) {
        elementmenu_DrawLong(IMGSYS_UI_012, LOC_LONG, 9, x, y, w, 2, 40);
    }
    elementmenu_DrawText(szText, x + w / 2, y + BUTTON_H / 2, GRPX_ALIGN_CENTER, w >= 150 ? 1 : 0,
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

    GRPX_FillRectRGBAlpha(0, 0, (int)s_nScreenW, (int)s_nScreenH, 8, 6, 10, 45);
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        ControlButton_Draw(s_apElement[i]);
    }
    ControlButton_Draw(s_pTalk);
    elementmenu_DrawWheel();
    GRPX_FillRectRGBAlpha(x + 8, y + 8, w - 16, h - 16, 0, 0, 0, 60);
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
    int nListW, nCellW, nCellH, nFree, nButtonW, nWheel;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nWheel = MATH_Min((int)s_nScreenW - LIST_W_MIN - PANEL_W_MIN - 4 * EDGE, 2 * ELEMENTWHEEL_RADIUS);
    s_nZoom = nWheel * 100 / (2 * ELEMENTWHEEL_RADIUS);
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
        ControlObject_SetRect(s_apNode[i], s_nMidX + (x - nSize / 2) * s_nZoom / 100, s_nMidY + (y - nSize / 2) * s_nZoom / 100,
                              nSize * s_nZoom / 100, nSize * s_nZoom / 100);
    }
    s_nFont = s_Panel.nW >= PANEL_W_WIDE ? 1 : 0;
    s_nLineH = s_nFont > 0 ? 32 : 26;
    nButtonW = ((int)s_Panel.nW - 2 * PAD - BUTTON_GAP) / 2;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlObject_SetRect(s_apButton[i], s_Panel.nX + PAD + i * (nButtonW + BUTTON_GAP), s_Panel.nY + s_Panel.nH - PAD - BUTTON_H,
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
    for (size_t i = 0; i < sizeof s_aImage / sizeof s_aImage[0]; i++) {
        IMGSYS_UnitLoad(s_aImage[i]);
    }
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
    for (size_t i = 0; i < sizeof s_aImage / sizeof s_aImage[0]; i++) {
        IMGSYS_UnitUnload(s_aImage[i]);
    }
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
