/* gamemenu.c - UIGameMenu_*: what the six tabs of the game's menu share. */
#include "game/menu/gamemenu.h"

#include <stddef.h>

#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/data/tables.h"
#include "game/hud/hud_extern.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"

#define MAIN_Y       0x85
#define MAIN_HEIGHT  0x1af
#define TAB_SIZE     0x62
#define TAB_STEP     0x89
#define BACK_Y       6
#define BACK_W       0x4e
#define BACK_H       0x56

UI_BUTTON_NODE uiGameMenuButtonNode[GAMEMENU_COUNT]; /* 0x2e35d8; without links */

static uint8_t s_nCurrentMenu;           /* 0x2e36c8 */
static int64_t s_nGamePlayShortcutIndex; /* 0x2e36d0 */

/* 0x2c13e0 (and 0xb3228): the tabs. The letters open them on a PC. */
static const struct {
    const char *szLabel;
    int64_t     nPopup;
    int         nKey; /* Android key code */
} s_aTab[GAMEMENU_COUNT] = {
    {"C", POPUP_SC_CHARACTER_INFO, 0x1f},    {"I", POPUP_SC_EQUIP, 0x25},
    {"K", POPUP_SC_SKILL, 0x27},             {"P", POPUP_SC_MERCENARY_MANAGER, 0x2c},
    {"M", POPUP_SC_QUESTMENU, 0x29},         {"X", POPUP_SC_SYSTEMMENU, 0x34},
};

/* ---- shared by the tabs ---------------------------------------------------------------- */

const char *GAMEMENU_GetSymbol(int nSymbol)
{
    return MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText);
}

void GAMEMENU_DrawAlpha(int nImage, int nLoc, int x, int y, int nAlign, int nMode, int nAlpha)
{
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc), nAlign, nMode, nAlpha);
}

void GAMEMENU_DrawBackground(void)
{
    if (UI_GetRefreshLCDFlag()) {
        STATE_fpResume();
        GRP_SetScreenSizeFull(); /* PORT */
        GRP_AddAlpha(65);
        GRP_nColor = 0;
        GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
        GRP_RemoveFilter();
        GRP_SaveLCD();
        UI_SetRefreshLCDFlag(0);
    } else {
        GRP_SetScreenSizeFull(); /* PORT */
        GRP_RestoreLCD();
    }
}

void GAMEMENU_DrawTabs(ControlObject *pBack, ControlObject *pMenuGroup)
{
    ControlButton_Draw(pBack);
    for (unsigned i = 0; i < GAMEMENU_COUNT; i++)
        ControlButton_Draw(ControlObject_GetChild(pMenuGroup, i));
}

void GAMEMENU_DrawCorners(int x, int y, int nRight, int nBottom)
{
    MENU_DrawLoc(IMGSYS_UI_003, 0x30, x, y, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMGSYS_UI_003, 0x31, nRight, y, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMGSYS_UI_003, 0x35, x, nBottom, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMGSYS_UI_003, 0x36, nRight, nBottom, GRPX_ALIGN_LEFT, 1);
}

void GAMEMENU_DrawPartyButton(ControlObject *pButton, ControlObject *pGroup)
{
    int    bChosen = UI_IsCursor(pButton);
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);

    MENU_DrawLoc(IMGSYS_UI_004, bChosen ? 0x13 : 0x17, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT,
                 1);
    UIPortrait_DrawPortPartyButton(PARTY_GetMember((int)UI_GetChildIndex(pButton, pGroup)),
                                   (int)rect.nX + 9, (int)rect.nY + 9, bChosen ? 0 : 60);
}

void GAMEMENU_DrawOtherPartyButtons(ControlObject *const apButton[])
{
    for (int i = 0; i < PARTY_MAX; i++)
        if (i != PARTY_nMenuIndex)
            ControlButton_Draw(apButton[i]);
}

void GAMEMENU_SetPartyButton(ControlObject *pGroup, ControlObject *const apButton[])
{
    for (int i = 0; i < PARTY_MAX; i++) {
        if (PARTY_GetMember(i) == NULL) {
            ControlObject_SetActive(apButton[i], 0);
            ControlObject_SetShow(apButton[i], 0);
        }
    }
    ControlObject_SetCursor(pGroup, PARTY_nMenuIndex);
}

ControlObject *GAMEMENU_CreateButton(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute,
                                     CONTROL_DRAWPROC fpDraw, int nCallType, int64_t x, int64_t y,
                                     int64_t w, int64_t h)
{
    ControlObject *pButton = ControlButton_Create(pParent, fpExecute);

    ControlObject_SetControlEventCallType(pButton, nCallType);
    ControlObject_SetRect(pButton, x, y, w, h);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    return pButton;
}

void GAMEMENU_DrawPicture(int nImage, int nLoc, int nMidX, int nMidY, int nScale, int nMode, int bMirror)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(nImage, nLoc);
    const intptr_t nOld = GRPX_Scale;
    int w, h;

    if (pPart == NULL) {
        return;
    }
    w = pPart->nWidth * nScale / 100;
    h = pPart->nHeight * nScale / 100;
    GRPX_Scale = nScale;
    if (bMirror) {
        GRPX_DrawPartFlip(IMGSYS_GetGroup(nImage), nMidX + w / 2 - 1, nMidY - h / 2, pPart, GRPX_ALIGN_LEFT, nMode, 0,
                          0);
    } else {
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), nMidX - w / 2, nMidY - h / 2, pPart, GRPX_ALIGN_LEFT, nMode, 0);
    }
    GRPX_Scale = nOld;
}

#define LOC_EXCLAMATION 16 /* of IMGSYS_UI_005 */

void GAMEMENU_DrawUpdateMark(int nMidX, int nMidY)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_EXCLAMATION, nMidX, nMidY, 160, 1, 0);
}

#define LOC_PLATE 7 /* of IMGSYS_UI_007 */

int GAMEMENU_GetTextTop(int nMidY, int nFont)
{
    const int nHeight = (int)GRPX_GetFontHeight(nFont);

    return nMidY - nHeight / 2 + nHeight / 8; /* the letters stand high in their line */
}

void GAMEMENU_DrawPlateAt(int nMidX, int nMidY, const char *szText, int nScale, int bLit, unsigned nRGB)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_007, LOC_PLATE, nMidX, nMidY, nScale, 1, 0);
    if (bLit) {
        GAMEMENU_DrawPicture(IMGSYS_UI_007, LOC_PLATE, nMidX, nMidY, nScale, 2, 0);
    }
    GRPX_SetFontColorFromRGB(nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff);
    GRPX_DrawStringWithFont(szText, nMidX, GAMEMENU_GetTextTop(nMidY, 1), GRPX_ALIGN_CENTER, 1);
}

void GAMEMENU_DrawPlate(ControlObject *pControl, const char *szText, int nScale, int bLit, unsigned nRGB)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GAMEMENU_DrawPlateAt((int)(rect.nX + rect.nW / 2), (int)(rect.nY + rect.nH / 2), szText, nScale, bLit, nRGB);
}

void GAMEMENU_DrawTextButton(ControlObject *pButton, const char *szText, int bEnabled)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int    x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int    bPressed = bEnabled && MENU_IsPressed(pButton);

    GRPX_FillRectRGBAlpha(x, y, w, h, 0x7d, 0x6a, 0x46, bEnabled ? 100 : 50);
    GRPX_FillRectRGBAlpha(x + 2, y + 2, w - 4, h - 4, bPressed ? 0x69 : 0x2c, bPressed ? 0x50 : 0x23,
                          bPressed ? 0x31 : 0x18, 100);
    if (bEnabled)
        GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    else
        GRPX_SetFontColorFromRGB(0x75, 0x6a, 0x55);
    GRPX_DrawStringWithFont(szText, x + w / 2, GAMEMENU_GetTextTop(y + h / 2, 1), GRPX_ALIGN_CENTER, 1);
}

void GAMEMENU_PressTabKeys(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB))
        UIGameMenu_ChangeNextMenu();
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB))
        UIGameMenu_ChangePrevMenu();
}

int GAMEMENU_ReleaseTabKeys(void)
{
    if (!UIGameMenu_OpenByIndex(UIGameMenu_GetShortcutMenuIndex(KEY_nCode)))
        return 0;
    KEY_bPressed = 0;
    return 1;
}

void GAMEMENU_PressGraphKeys(UI_BUTTON_GRAPH *pGraph)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT))
        UI_BUTTON_GRAPH_MoveLeft(pGraph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT))
        UI_BUTTON_GRAPH_MoveRight(pGraph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(pGraph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(pGraph);
}

void GAMEMENU_SetCursorToChild(ControlObject *pParent, const ControlObject *pChild)
{
    int64_t nIndex;

    if (pParent == NULL)
        return;
    nIndex = UI_GetChildIndex(pChild, pParent);
    if (nIndex >= 0)
        ControlObject_SetCursor(pParent, nIndex);
}

/* ---- groups ------------------------------------------------------------------------------ */

/* 0x15c698 size 108 */
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent)
{
    ControlObject *pBase;

    if (pParent == NULL)
        return NULL;
    pBase = UI_CreateGroupBaseControl(pParent, CalcResolutionWidth(), CalcResolutionHeight(),
                                      SGL_GetScreenWidth(), SGL_GetScreenHeight());
    ControlObject_SetAnchor(pBase, CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER));
    return pBase;
}

/* 0x15c704 size 60 */
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent)
{
    if (pParent == NULL)
        return NULL;
    return UI_CreateGroupBaseControl(pParent, 0, MAIN_Y, SGL_GetScreenWidth(), MAIN_HEIGHT);
}

/* 0x15cc90 size 632 */
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent)
{
    ControlObject *pGroup;

    if (pParent == NULL)
        return NULL;
    pGroup = UI_CreateGroupBaseControl(pParent, 0x76, APP_IsGooglePlayGamesPC() ? 16 : 0, 0x310,
                                       TAB_SIZE);
    for (int i = 0; i < GAMEMENU_COUNT; i++)
        uiGameMenuButtonNode[i].pControl =
            GAMEMENU_CreateButton(pGroup, UIGameMenu_ButtonMenuExe, UIGameMenu_DrawMenuButton,
                                  CONTROL_CALL_ON_RELEASE, i * TAB_STEP, 0, TAB_SIZE, TAB_SIZE);
    return pGroup;
}

/* 0x15d26c size 180: takes touches so that nothing below gets them */
ControlObject *UIGameMenu_CreateSubControl(ControlObject *pParent)
{
    ControlObject *pSub;

    if (pParent == NULL)
        return NULL;
    pSub = ControlObject_AddControlObject(pParent, 0, 0, 3, UIGameMenu_SubEvent);
    ControlObject_SetControlProc(pSub, UIGameMenu_SubControlEvent);
    ControlObject_SetRect(pSub, 0, 0, 0x199, MAIN_HEIGHT);
    TouchHandle_UnuseControlEventDrop(pSub);
    TouchHandle_UnuseControlEventMove(pSub);
    TouchHandle_UnuseControlEventOn(pSub);
    TouchHandle_UnuseControlEventMovePointer(pSub);
    return pSub;
}

/* 0x15d320 size 8 */
int64_t UIGameMenu_SubEvent(ControlObject *pControl, int64_t nInput, const void *pParam,
                            void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x15d328 size 56 */
int64_t UIGameMenu_SubControlEvent(ControlObject *pControl, int64_t nEvent,
                                   const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pControl;
    (void)pPoint;
    (void)pParam;
    return nEvent == CONTROL_EVENT_PRESS || nEvent == CONTROL_EVENT_RELEASE ||
           nEvent == CONTROL_EVENT_FOCUS || nEvent == CONTROL_EVENT_UNFOCUS;
}

/* 0x15d360 size 52 */
void UIGameMenu_AddButtonToGroup(ControlObject *pGroup, ControlObject **ppButton,
                                 CONTROL_EXECUTEPROC fpExecute)
{
    *ppButton = ControlButton_Create(pGroup, fpExecute);
    TouchHandle_UnuseControlEventMove(*ppButton);
    ControlObject_SetControlEventCallType(*ppButton, CONTROL_CALL_ON_RELEASE);
}

/* ---- the back button ------------------------------------------------------------------------ */

/* 0x15c83c size 152: at the left edge of the screen, whatever the base's place */
void UIGameMenu_InitBackButton(ControlObject *pButton)
{
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, -CalcResolutionWidth(), BACK_Y, BACK_W, BACK_H);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, UIGameMenu_DrawBackButton);
}

/* 0x15c740 size 252 */
void UIGameMenu_DrawBackButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)rect.nX, y = (int)rect.nY;

    UI_DrawBorderRect(x - 0x14, y, rect.nW + 0x14, rect.nH);
    MENU_DrawLoc(IMGSYS_UI_003, 0x3a, x + 0xf, y + 0x18, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(IMGSYS_UI_003, 0x34, x + 3, y + 0xc, GRPX_ALIGN_LEFT, 2);
}

/* 0x15d0b0 size 308: a back button is known by its size and place */
void UIGameMenu_RealignBackButtons(void)
{
    ControlObject *pMenu = InputLayer_GetMenu();

    if (pMenu == NULL)
        return;
    for (ControlObject *pBase = ControlObject_GetHead(pMenu); pBase != NULL;
         pBase = ControlObject_GetNext(pBase)) {
        if (ControlObject_GetAnchor(pBase) !=
            CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER))
            continue;
        for (ControlObject *p = ControlObject_GetHead(pBase); p != NULL;
             p = ControlObject_GetNext(p)) {
            UIRECT rect = ControlObject_GetRelativeRect(p);

            if (rect.nW == BACK_W && rect.nH == BACK_H && rect.nY == BACK_Y)
                ControlObject_SetRect(p, -CalcResolutionWidth(), BACK_Y, BACK_W, BACK_H);
        }
    }
}

/* ---- the tabs --------------------------------------------------------------------------------- */

/* 0x15c8d4 size 120 */
int64_t UIGameMenu_ButtonMenuExe(ControlObject *pButton)
{
    int64_t nMenu;

    SOUNDSYSTEM_Play(1);
    nMenu = UI_GetChildIndex(pButton, ControlObject_GetParent(pButton));
    if (nMenu != s_nCurrentMenu) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
        if (nMenu >= 0 && nMenu < GAMEMENU_COUNT)
            UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, s_aTab[nMenu].nPopup);
    }
    return CONTROL_HANDLED;
}

/* Name invented: the lesson about new levels ends when the skills are opened */
static void EndLevelUpLesson(void)
{
    tutorialstate = Tutorialgetstate();
    t_levelupsaveinfo = 1;
}

/* 0x15c94c size 764 */
void UIGameMenu_DrawMenuButton(ControlObject *pButton)
{
    static const uint8_t s_aIcon[GAMEMENU_COUNT] = {2, 3, 4, 0xb, 0xc, 0xd};
    int64_t nMenu = UI_GetChildIndex(pButton, ControlObject_GetParent(pButton));
    UIRECT  rect = ControlObject_GetAbsoluteRect(pButton);
    int     x = (int)rect.nX, y = (int)rect.nY;
    int     bGlow = 0;

    if (nMenu < 0 || nMenu >= GAMEMENU_COUNT)
        return;
    MENU_DrawLoc(IMGSYS_UI_003, s_aIcon[nMenu], x, y, GRPX_ALIGN_LEFT, 1);
    if (nMenu != s_nCurrentMenu)
        MENU_DrawLoc(IMGSYS_UI_003, 5, x, y, GRPX_ALIGN_LEFT, 1); /* darker */
    if (MENU_IsPressed(pButton)) {
        if (nMenu == GAMEMENU_SKILL && tutorialstate == 9)
            EndLevelUpLesson();
        bGlow = 1;
    } else if (tutorialdraw && ((nMenu == GAMEMENU_SKILL && tutorialstate == 9) ||
                                (nMenu == GAMEMENU_EQUIP && tutorialstate == 0xb))) {
        bGlow = g_nGlobalFrame % 10 < 4;
    }
    if (bGlow)
        MENU_DrawLoc(IMGSYS_UI_003, 0xe, x - 4, y - 2, GRPX_ALIGN_LEFT, 2);
    if (UIGameMenu_GetShortcutLabel((uint64_t)nMenu) != NULL) {
        x += (int)(rect.nW >> 1);
        MENU_DrawLoc(IMGSYS_UI_015, 10, x, y + 8, GRPX_ALIGN_CENTER, 1);
        GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
        GRPX_DrawStringWithFont(s_aTab[nMenu].szLabel, x, y + 8 - (int)(GRPX_GetFontHeight(0) / 2),
                                GRPX_ALIGN_CENTER, 0);
    }
}

/* 0x15cc48 size 72 */
const char *UIGameMenu_GetShortcutLabel(uint64_t nMenu)
{
    if (!APP_IsGooglePlayGamesPC() || nMenu >= GAMEMENU_COUNT)
        return NULL;
    return s_aTab[nMenu].szLabel;
}

/* 0x15cf08 size 12 */
void UIGameMenu_SetCurrentMenu(ControlObject *pMenuGroup, int nMenu)
{
    s_nCurrentMenu = (uint8_t)nMenu;
    ControlObject_SetCursor(pMenuGroup, nMenu);
}

/* 0x15cf14 size 12 */
int UIGameMenu_GetCurrentMenu(void)
{
    return s_nCurrentMenu;
}

/* 0x15cf20 size 144 */
int UIGameMenu_GetShortcutMenuIndex(int64_t nCode)
{
    if (APP_IsGooglePlayGamesPC())
        for (int i = 0; i < GAMEMENU_COUNT; i++)
            if (nCode == s_aTab[i].nKey)
                return i;
    return -1;
}

/* 0x15cfb0 size 120 */
int64_t UIGameMenu_OpenByIndex(int64_t nMenu)
{
    if (nMenu < 0 || nMenu >= GAMEMENU_COUNT)
        return 0;
    if (nMenu == s_nCurrentMenu)
        return 1;
    SOUNDSYSTEM_Play(1);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, s_aTab[nMenu].nPopup);
    return 1;
}

/* 0x15d028 size 124 */
int64_t UIGameMenu_OpenFromPlay(int64_t nMenu)
{
    if (nMenu < 0 || nMenu >= GAMEMENU_COUNT)
        return 0;
    SOUNDSYSTEM_Play(0);
    s_nGamePlayShortcutIndex = PLAYER_nShortcutIndex;
    UIPlayPorting_bDrawFlag = 0;
    PARTY_SetDefaultMenuIndex();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, s_aTab[nMenu].nPopup);
    return 1;
}

/* 0x15d0a4 size 12 */
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex)
{
    s_nGamePlayShortcutIndex = nIndex;
}

/* 0x15d4c0 size 12 */
int64_t UIGameMenu_GetGamePlayShortcutIndex(void)
{
    return s_nGamePlayShortcutIndex;
}

/* Name invented: as if the tab's button was touched */
static void TouchTab(int nMenu)
{
    UI_BUTTON_NODE_PressNode(&uiGameMenuButtonNode[nMenu]);
    UI_BUTTON_NODE_ReleaseNode(&uiGameMenuButtonNode[nMenu]);
    if (nMenu == GAMEMENU_SKILL && tutorialstate == 9)
        EndLevelUpLesson();
}

/* 0x15d4cc size 144 */
void UIGameMenu_ChangeNextMenu(void)
{
    TouchTab((s_nCurrentMenu + 1) % GAMEMENU_COUNT);
}

/* 0x15d55c size 144 */
void UIGameMenu_ChangePrevMenu(void)
{
    TouchTab((s_nCurrentMenu + GAMEMENU_COUNT - 1) % GAMEMENU_COUNT);
}

/* 0x15d1e4 size 136: closes and opens the screen on top, but for the save slots,
 * the counting of items, the world map and some of the shop's.
 * PORT: the original returns whether it did, which nobody uses. */
void UIGameMenu_RefreshForScreenChange(void)
{
    int64_t nID;

    if (!POPUPSTATE_Exist())
        return;
    nID = POPUPSTATE_GetCurrentID();
    if (nID < 0 || nID > 0x1a)
        return;
    if (nID == POPUP_SC_CHOICE)
        UIChoice_PrepareRefresh();
    else if (!((0x7f673fdu >> nID) & 1))
        return;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, nID);
}

/* 0x15d394 size 300: 13 high, with round ends of 7 each */
void UIGameMenu_DrawCharacterInfoValueBar(int x, int y, int64_t nWidth, int64_t nKind,
                                          int64_t nValue, int64_t nMax)
{
    int64_t nFull = nWidth - 14;
    int64_t nLength = 0;
    int     nLoc = nKind == 2 ? 0x3f : nKind == 1 ? 0x3b : 0x37;

    if (nWidth < 15 || nValue == 0)
        return;
    if (nMax != 0)
        nLength = nFull * nValue / nMax;
    if (nLength > nFull)
        nLength = nFull;
    MENU_DrawLoc(IMGSYS_UI_003, nLoc, x, y, GRPX_ALIGN_LEFT, 1);
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMGSYS_UI_003), x + 7, y, 0xc, (int)nKind * 0x10 + 0x1b3,
                    (int)nLength, 13, 0, 0, 0, 1, 0);
    MENU_DrawLoc(IMGSYS_UI_003, nLoc + 2, x + 7 + (int)nLength, y, GRPX_ALIGN_LEFT, 1);
}

int GAMEMENU_IsCloseKey(void) /* name invented */
{
    return KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_CLOSE) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK);
}
