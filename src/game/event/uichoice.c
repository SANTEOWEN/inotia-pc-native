/* uichoice.c - UIChoice and its scene: the player picks an answer in an event. */
#include <stddef.h>

#include "game/char/teleport.h"
#include "game/data/tables.h"
#include "game/event/event.h"
#include "game/event/event_extern.h"
#include "game/event/evtlist.h"
#include "game/event/evtscene.h"
#include "game/event/npc.h"
#include "game/menu/menu.h"
#include "game/state/state.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"

#define ICON_CHOICE 0x18
#define TEXT_Y      0x19

int16_t     UICHOICE_nID = -1;
int8_t      UICHOICE_nFocusIndex;
uint8_t     UICHOICE_nItemCount;
const char *UICHOICE_pMainText;
const char *UICHOICE_pItemText[UICHOICE_TEXT_MAX];
_Static_assert(TELEPORT_CHOICE_MAX <= UICHOICE_TEXT_MAX, "UICHOICE_pItemText");

static int16_t        s_nSavedID = -1; /* 0x2d72bc */
static X_TEXTCTRL     s_MainText;      /* 0x2e08c0 */
static ControlObject *s_pWindow;       /* 0x2e10c0 */
static EVTLIST        s_List;          /* 0x2e10b8 ... 0x2e1218 */
static ControlObject *s_pBase;         /* 0x3041e8 */

/* 0x00152f40 size 24 */
void UIChoice_PrepareRefresh(void)
{
    s_nSavedID = UICHOICE_nID;
}

/* 0x00152f58 size 564 */
void UIChoice_Init(void)
{
    const CHOICEBASE_Record *pChoice;

    if (TELEPORT_IsChoosing()) { /* PORT */
        UICHOICE_nFocusIndex = 0;
        UICHOICE_nItemCount = (uint8_t)TELEPORT_GetChoices(UICHOICE_pItemText, &UICHOICE_pMainText);
        return;
    }
    if (UICHOICE_nID < 0)
        UICHOICE_nID = s_nSavedID;
    s_nSavedID = -1;
    if (UICHOICE_nID < 0)
        return;
    pChoice = CHOICEBASE_GET(UICHOICE_nID);
    UICHOICE_pMainText = MEMORYTEXT_GetText(pChoice->nMainText);
    UICHOICE_nFocusIndex = 0;
    UICHOICE_nItemCount = 0;
    for (int i = 0; i < UICHOICE_ITEM_MAX; i++) {
        UICHOICE_pItemText[i] = MEMORYTEXT_GetText(pChoice->nItemText[i]);
        if (UICHOICE_nItemCount == i && UICHOICE_pItemText[i] != NULL && UICHOICE_pItemText[i][0] != '\0')
            UICHOICE_nItemCount++;
    }
}

/* 0x0015318c size 236 */
void UIChoice_Exit(void)
{
    UICHOICE_pMainText = NULL;
    for (int i = 0; i < UICHOICE_TEXT_MAX; i++)
        UICHOICE_pItemText[i] = NULL;
    UICHOICE_nID = -1;
    X_TEXTCTRL_DestroyTextControl(&s_MainText);
    EVTLIST_DestroyText(&s_List);
}

/* 0x00153278 size 348 */
void UIChoice_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pWindow);

    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    if (s_MainText.nHeight > 0)
        X_TEXTCTRL_DrawTextControl(&s_MainText, (int)rect.nX + 0x19, (int)rect.nY + TEXT_Y);
    ControlScroll_Draw(s_List.pScroll);
    if (s_MainText.nHeight > 0)
        EVTWINDOW_DrawLine(s_pWindow, s_MainText.nHeight + 0x25);
    EVTLIST_DrawCursor(&s_List);
}

/* 0x001533d4 size 12 */
void UIChoice_Process(void)
{
    ControlScroll_Process(s_List.pScroll);
}

/* 0x0015377c size 88 */
static void UIChoice_ListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    (void)pControl;
    (void)nPosition;
    EVTLIST_DrawButtons(&s_List);
}

/* 0x001537d4 size 88 */
static int64_t UIChoice_ButtonListExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (TELEPORT_IsChoosing()) { /* PORT */
        TELEPORT_Choose((int)ControlObject_GetCursorIndex(s_List.pGroup));
        return 1;
    }
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UICHOICE_nFocusIndex = (int8_t)ControlObject_GetCursorIndex(s_List.pGroup);
    if (EVTSYSTEM_DoCheckAllEvent(EVTWHEN_CHOICE) == -1)
        GAMESTATE_SetState(GAMESTATE_PLAY);
    return 1;
}

/* 0x0015382c size 468 */
static void UIChoice_ButtonListDraw(ControlObject *pButton)
{
    EVTLIST_DrawButton(&s_List, pButton, ICON_CHOICE);
}

/* 0x00153b34 size 128 */
static void UIChoice_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    EVTLIST_Select(&s_List, pNode);
}

/* 0x00153cbc size 96 */
static void UIChoice_OnExitNode(UI_BUTTON_NODE *pNode)
{
    EVTLIST_Deselect(pNode);
}

/* 0x001533e0 size 924 */
void UIChoice_CreateControl(ControlObject *pParent)
{
    int64_t nListY;

    s_pWindow = EVTWINDOW_Create(pParent, 0);
    X_TEXTCTRL_InitTextControl(&s_MainText);
    X_TEXTCTRL_SetTextControl(&s_MainText, UICHOICE_pMainText, 0x19c, 0, 1, EVTWINDOW_COLOR);
    nListY = s_MainText.nHeight < 1 ? TEXT_Y : s_MainText.nHeight + 0x25;
    EVTLIST_Create(&s_List, s_pWindow, UIChoice_ListScrollDraw);
    ControlScroll_SetBarData(s_List.pScroll, 0x1b8, 3, 0x18b - nListY);
    ControlScroll_SetBarDrawType(s_List.pScroll, 0, 0);
    EVTLIST_AddButtons(&s_List, UICHOICE_pItemText, UICHOICE_nItemCount, UIChoice_ButtonListExe,
                       UIChoice_ButtonListDraw, UIChoice_OnEnterNode, UIChoice_OnExitNode);
    EVTLIST_Place(&s_List, nListY);
    ControlScroll_SetMinVariation(s_List.pScroll, 12);
    EVTLIST_InitGraph(&s_List);
}

/* 0x00153a00 size 64 */
void UIChoice_Terminate(void)
{
    EVTLIST_ForgetGraph(&s_List);
}

/* 0x00153a40 size 156 */
void UIChoice_PressButtonEvent(void)
{
    if (TELEPORT_IsChoosing() && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) { /* PORT */
        TELEPORT_Choose(-1);
        return;
    }
    EVTLIST_PressKey(&s_List);
}

/* 0x00153adc size 88 */
void UIChoice_ReleaseButtonEvent(void)
{
    EVTLIST_ReleaseKey(&s_List);
}

/* 0x00153bb4 size 264 */
void UIChoice_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl)
{
    EVTLIST_AdjustScroll(pScroll, s_List.pScroll, pControl);
}

/* 0x00153e20 size 108 */
void UIChoice_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos)
{
    EVTLIST_SetScroll(pScroll, nPos);
}

/* ---- the scene ------------------------------------------------------------------------- */

/* 0x00201ac8 size 64 */
void Scene_Init_POPUP_SC_CHOICE(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    UIChoice_Init();
    UIChoice_CreateControl(s_pBase);
}

/* 0x00201d0c size 140 */
void Scene_Draw_POPUP_SC_CHOICE(void)
{
    EVTWINDOW_DrawBackground();
    GRPX_Start();
    UIChoice_Draw();
    GRPX_End();
}

/* 0x00201b08 size 144 */
void Scene_Process_POPUP_SC_CHOICE(void)
{
    UIChoice_Process();
    Scene_Draw_POPUP_SC_CHOICE();
}

/* 0x00201b98 size 56 */
void Scene_Terminate_POPUP_SC_CHOICE(void)
{
    UIChoice_Terminate();
    TouchHandle_DeleteControl(s_pBase);
    UIChoice_Exit();
    UIPlayPorting_bDrawFlag = 1;
}

/* 0x00201d98 size 28 */
void Scene_Resume_POPUP_SC_CHOICE(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x00201c84 size 68 */
int64_t Scene_Event_KeyPress_POPUP_SC_CHOICE(void)
{
    return EVTSCENE_PressKey(UIChoice_PressButtonEvent);
}

/* 0x00201cc8 size 68 */
int64_t Scene_Event_KeyRelease_POPUP_SC_CHOICE(void)
{
    if (KEY_bReleased) {
        if (KEY_usingInputCategory == 0)
            UIChoice_ReleaseButtonEvent();
        KEY_bPressed = 0; /* not KEY_bReleased (sic) */
    }
    return 0;
}

/* 0x00201bd0 size 180 */
int64_t Scene_Event_POPUP_SC_CHOICE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return EVTSCENE_Event(s_pBase, nType, nParam, Scene_Event_KeyPress_POPUP_SC_CHOICE,
                          Scene_Event_KeyRelease_POPUP_SC_CHOICE);
}
