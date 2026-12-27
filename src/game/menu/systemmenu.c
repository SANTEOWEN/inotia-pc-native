/* systemmenu.c - the last tab of the menu: save, help, back to the main menu.
 * (The settings are only reached from the main menu. PORT: but auto loot and auto potions, which
 * one wants to change while playing, are here as well, and the fairies.) */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/autoassist.h"
#include "game/char/char_extern.h"
#include "game/char/fairy.h"
#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/save.h"
#include "game/hud/hud_extern.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"

enum { /* the list (names invented) */
    LIST_SAVE  = 0,
    LIST_HELP  = 1,
    LIST_EXIT  = 2,
    LIST_COUNT = 3
};
enum { /* PORT: side by side below the list */
    ASSIST_LOOT   = 0,
    ASSIST_POTION = 1,
    ASSIST_FAIRY  = 2,
    ASSIST_COUNT  = 3
};
#define LIST_STEP    0x71
#define ASSIST_WIDTH 262
#define ASSIST_SCALE 92   /* percent, of the plate */
#define COLOR_ASSIST 0xffffff

/* PORT: with auto-save the button for saving is not there: this one is the first */
#define LIST_FIRST (AUTOSAVE_IsOn() ? LIST_HELP : LIST_SAVE)

#define TEXTDATA_REALLY_EXIT 0x14

static ControlObject  *s_pBase;               /* 0x304638 */
static ControlObject  *s_pBack;               /* 0x304640 */
static ControlObject  *s_pMenuGroup;          /* 0x304648 */
static ControlObject  *s_pListGroup;          /* 0x304658 */
static ControlObject  *s_apList[LIST_COUNT];  /* 0x304660 */
static ControlObject  *s_pHelp;               /* 0x304678 */
static uint8_t         s_bHelp;               /* 0x304680 the help is shown */
static UI_BUTTON_NODE  s_aNode[LIST_COUNT];   /* 0x304688 */
static UI_BUTTON_GRAPH s_Graph;               /* 0x304700 */
static ControlObject  *s_apAssist[ASSIST_COUNT]; /* PORT */
static UI_BUTTON_NODE  s_aAssistNode[ASSIST_COUNT];

/* 0x208464 size 60 */
void SystemMenu_SetControlState(void)
{
    ControlObject_SetActive(s_pListGroup, !s_bHelp);
    ControlObject_SetActive(s_pHelp, s_bHelp);
}

/* 0x207c50 size 188: from the help back to the list, from there into the game */
int64_t SystemMenu_ButtonBackExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    if (s_bHelp) {
        s_bHelp = 0;
        SystemMenu_SetControlState();
        return CONTROL_HANDLED;
    }
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    if (tutorialstate == 8 || tutorialstate == 9) {
        t_levelupsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    } else if (tutorialstate == 0xb || tutorialstate == 0xc) {
        t_inappitemsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    }
    return CONTROL_HANDLED;
}

/* 0x207d0c size 36 */
int64_t SystemMenu_ButtonSaveExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    SAVE_ProcessSave(NULL);
    return CONTROL_HANDLED;
}

/* 0x207e34 size 76 */
int64_t SystemMenu_ButtonHelpExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    s_bHelp = 1;
    SystemMenu_SetControlState();
    UIHelp_Enter();
    return CONTROL_HANDLED;
}

/* 0x207e80 size 64 */
int64_t SystemMenu_ButtonExitExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_REALLY_EXIT, 0, 0, SystemMenu_ConfirmExitOK,
                                       SystemMenu_ConfirmExitNo, 0);
    return CONTROL_HANDLED;
}

/* PORT */
int64_t SystemMenu_ButtonAssistExe(ControlObject *pButton)
{
    SOUNDSYSTEM_Play(2);
    if (pButton == s_apAssist[ASSIST_FAIRY]) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_FAIRIES);
        return CONTROL_HANDLED;
    }
    if (pButton == s_apAssist[ASSIST_LOOT])
        AUTOASSIST_SetLoot(!AUTOASSIST_IsLootOn());
    else
        AUTOASSIST_StepPotion(1);
    APPINFO_SaveEnv();
    return CONTROL_HANDLED;
}

/* PORT */
static void SystemMenu_ButtonAssistDraw(ControlObject *pButton)
{
    const int bSelected = KEY_usingInputCategory == 0 && ControlObject_GetCursor(s_pListGroup) == pButton;
    char szText[32];

    if (pButton == s_apAssist[ASSIST_LOOT])
        snprintf(szText, sizeof szText, "Auto loot: %s", AUTOASSIST_IsLootOn() ? "On" : "Off");
    else if (pButton == s_apAssist[ASSIST_FAIRY])
        snprintf(szText, sizeof szText, "Fairies: %d/%d", FAIRY_GetCount(), FAIRY_COUNT);
    else
        snprintf(szText, sizeof szText, "Auto potions: %s", AUTOASSIST_GetPotionText());
    GAMEMENU_DrawPlate(pButton, szText, ASSIST_SCALE, bSelected || MENU_IsPressed(pButton), COLOR_ASSIST);
}

/* 0x208440 size 32 */
void SystemMenu_ConfirmExitOK(intptr_t nParam)
{
    (void)nParam;
    AUTOSAVE_SaveNow(); /* PORT */
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    GAMESTATE_SetState(GAMESTATE_EXIT);
}

/* 0x208460 size 4 */
void SystemMenu_ConfirmExitNo(intptr_t nParam)
{
    (void)nParam;
}

/* 0x207d30 size 260 */
void SystemMenu_ButtonListDraw(ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    nImage = (int)UI_GetButtonImgGroup(2);
    int    x = (int)rect.nX - 0x23, y = (int)rect.nY - 0x17;

    MENU_DrawLoc(nImage, (int)pData->nDrawID, x, y, GRPX_ALIGN_LEFT, 1);
    if (pData->nState == CONTROLBUTTON_PRESSED)
        MENU_DrawLoc(nImage, 0, x, y, GRPX_ALIGN_LEFT, 2);
}

/* ---- keys -------------------------------------------------------------------------- */

/* 0x2085ac size 108 */
void UISystemMenu_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode == NULL || pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || ControlObject_GetFocusType(pNode->pControl) == 0 ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return;
    TouchHandle_SetCursor(pParent, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
}

/* 0x208618 size 96 */
void UISystemMenu_OnExitNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent != NULL && ControlObject_GetFocusType(pNode->pControl) != 0 &&
        ControlObject_GetActive(pParent) == CONTROL_ACTIVE_ON)
        TouchHandle_SetCursor(pParent, NULL);
}

/* 0x208678 size 184 */
void UISystemMenu_InitGraph(void)
{
    const int nFirst = LIST_FIRST;
    const int nCount = LIST_COUNT - nFirst;

    s_Graph.pCurrent = &s_aNode[nFirst];
    s_Graph.fpOnSelect = UISystemMenu_OnEnterNode;
    s_Graph.fpOnDeselect = UISystemMenu_OnExitNode;
    for (int i = 0; i + 1 < nCount; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[nFirst + i], &s_aNode[nFirst + i + 1]);
    for (int i = ASSIST_COUNT - 1; i >= 0; i--) { /* the left one last: the list leads to it */
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[LIST_EXIT], &s_aAssistNode[i]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aAssistNode[i], &s_aNode[nFirst]);
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aAssistNode[i], &s_aAssistNode[(i + 1) % ASSIST_COUNT]);
    }
    UISystemMenu_OnEnterNode(s_Graph.pCurrent);
}

/* 0x2084d4 size 144 */
void UISystemMenu_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) /* PORT */
        UI_BUTTON_GRAPH_MoveLeft(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT))
        UI_BUTTON_GRAPH_MoveRight(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
}

/* 0x208564 size 72 */
void UISystemMenu_ReleaseButtonEvent(void)
{
    if (KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
}

/* 0x2084a0 size 52 */
void UISystemMenu_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
    memset(s_aAssistNode, 0, sizeof s_aAssistNode);
}

/* ---- the scene ---------------------------------------------------------------------- */

/* 0x2079d8 size 632 */
void Scene_Init_POPUP_SC_SYSTEMMENU(void)
{
    static const CONTROL_EXECUTEPROC s_apExe[LIST_COUNT] = {
        SystemMenu_ButtonSaveExe, SystemMenu_ButtonHelpExe, SystemMenu_ButtonExitExe};
    ControlObject *pMain;

    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, SystemMenu_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    pMain = UIGameMenu_CreateMainControl(s_pBase);
    s_pListGroup = UI_CreateGroupBaseControl(
        pMain, (SGL_GetScreenWidth() - 400) / 2 - CalcResolutionWidth(), 0x3c, 400, 0);
    for (int i = LIST_FIRST; i < LIST_COUNT; i++) {
        s_apList[i] = GAMEMENU_CreateButton(s_pListGroup, s_apExe[i], SystemMenu_ButtonListDraw,
                                            CONTROL_CALL_ON_RELEASE, 0, (i - LIST_FIRST) * LIST_STEP, 400, 0x49);
        ControlButton_SetDrawID(s_apList[i], i + 1);
        s_aNode[i].pControl = s_apList[i];
    }
    for (int i = 0; i < ASSIST_COUNT; i++) {
        s_apAssist[i] = GAMEMENU_CreateButton(s_pListGroup, SystemMenu_ButtonAssistExe, SystemMenu_ButtonAssistDraw,
                                              CONTROL_CALL_ON_RELEASE, 200 + (2 * i - ASSIST_COUNT) * ASSIST_WIDTH / 2,
                                              (LIST_COUNT - LIST_FIRST) * LIST_STEP, ASSIST_WIDTH, 0x49);
        s_aAssistNode[i].pControl = s_apAssist[i];
    }
    s_pHelp = UIHelp_CreateMainControl(pMain);
    s_bHelp = 0;
    SystemMenu_SetControlState();
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, GAMEMENU_SYSTEM);
    UISystemMenu_InitGraph();
}

/* 0x2081f0 size 564 */
static void Scene_Draw_POPUP_SC_SYSTEMMENU(void)
{
    ControlObject *pCursor;

    GAMEMENU_DrawBackground();
    GRPX_Start();
    GAMEMENU_DrawTabs(s_pBack, s_pMenuGroup);
    if (s_bHelp) {
        UIHelp_Draw();
    } else {
        for (int i = LIST_FIRST; i < LIST_COUNT; i++)
            ControlButton_Draw(s_apList[i]);
        for (int i = 0; i < ASSIST_COUNT; i++)
            ControlButton_Draw(s_apAssist[i]);
        pCursor = ControlObject_GetCursor(s_pListGroup);
        if (KEY_usingInputCategory == 0 && pCursor != NULL && pCursor != s_apAssist[ASSIST_LOOT] &&
            pCursor != s_apAssist[ASSIST_POTION] && pCursor != s_apAssist[ASSIST_FAIRY]) {
            UIRECT rect = ControlObject_GetAbsoluteRect(pCursor);

            GAMEMENU_DrawAlpha((int)UI_GetButtonImgGroup(2), 0, (int)rect.nX - 0x23,
                               (int)rect.nY - 0x17, GRPX_ALIGN_LEFT, 2, 40);
        }
    }
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && (tutorialstate == 9 || tutorialstate == 0xb))
        TutorialMenuDescription();
    GRPX_End();
}

/* 0x207ec0 size 44 */
void Scene_Process_POPUP_SC_SYSTEMMENU(void)
{
    if (s_bHelp)
        UIHelp_Process();
    Scene_Draw_POPUP_SC_SYSTEMMENU();
}

/* 0x207eec size 96 */
void Scene_Terminate_POPUP_SC_SYSTEMMENU(void)
{
    UISystemMenu_Terminate();
    UIHelp_Terminate();
    TouchHandle_DeleteControl(s_pBase);
    UIHelp_Exit();
    UI_SetRefreshLCDFlag(1);
}

/* 0x208424 size 28 */
void Scene_Resume_POPUP_SC_SYSTEMMENU(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x208014 size 132 */
static void Scene_Event_KeyPress_POPUP_SC_SYSTEMMENU(void)
{
    if (!KEY_bPressed)
        return;
    GAMEMENU_PressTabKeys();
    if (s_bHelp)
        UIHelp_PressButtonEvent();
    else
        UISystemMenu_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x208098 size 344 */
static void Scene_Event_KeyRelease_POPUP_SC_SYSTEMMENU(void)
{
    if (!KEY_bReleased || GAMEMENU_ReleaseTabKeys())
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        SystemMenu_ButtonBackExe(NULL);
    if (s_bHelp)
        UIHelp_ReleaseButtonEvent();
    else
        UISystemMenu_ReleaseButtonEvent();
    KEY_bPressed = 0;
}

/* 0x207f4c size 200 */
int64_t Scene_Event_POPUP_SC_SYSTEMMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_SYSTEMMENU();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_SYSTEMMENU();
    return 0;
}
