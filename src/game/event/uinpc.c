/* uinpc.c - UINpc and its scene: the window with what an NPC has to offer; also
 * resting and reviving at an NPC (UINpcRest, UINpcRevive). */
#include <stddef.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/event/event.h"
#include "game/event/event_extern.h"
#include "game/event/evtlist.h"
#include "game/event/evtscene.h"
#include "game/event/npc.h"
#include "game/event/trial.h"
#include "game/shop/uinpcservice.h"
#include "game/event/quest.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sys/color.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"

#define IMAGE_FRAME 0x13
#define LOC_TITLE   4
#define TEXT_Y      0x37
#define TEXT_BORDER 0x19
#define WINDOW_Y    0x14
#define SCREEN_BORDER 0x30 /* PORT: what a tall window leaves free */

#define SYMBOL_RESTED 0x67
enum { /* TEXTDATABASE rows (names invented) */
    TEXTDATA_NO_MONEY  = 10,
    TEXTDATA_REST      = 0x13, /* rest for so much? */
    TEXTDATA_NONE_DEAD = 0x16,
    TEXTDATA_REVIVE    = 0x1e
};
#define SOUND_TREASURE_BOX 0x18
#define OBJECTCHANGE_LEAVE 1 /* QUESTOBJECTCHANGEBASE nFlags: the NPC goes away */

CHAR   *UINpc_pGameStateNpc;
uint8_t UINpc_bFromNpcToNpcQuest;
int64_t UINpc_i32TaskListIndex;

static ControlObject *s_pWindow;   /* 0x2e64b8 */
static EVTLIST        s_List;      /* 0x2e64c0 ... 0x2e72f8 */
static X_TEXTCTRL     s_DescText;  /* 0x2e6ae0 */
static ControlObject *s_pBase;     /* 0x304260 */
static ControlObject *s_pBack;     /* 0x304268 */

/* ---- the list ------------------------------------------------------------------------- */

/* 0x00169a4c size 88 */
static void UINpc_ListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    (void)pControl;
    (void)nPosition;
    EVTLIST_DrawButtons(&s_List);
}

/* 0x0016a550 size 80 */
void UINpc_ExeCurrentNpcTask(void)
{
    const NPCTASK *pTask = NPCTASKLIST_GetSlot(NPCTASKLIST_nIndex);

    if (pTask == NULL)
        return;
    NPCTASKLIST_SetSelectedTask(pTask->nType, pTask->nID);
    UINpc_ExeNpcTask(pTask);
}

/* 0x00169aa4 size 100 */
static int64_t UINpc_ButtonListExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    NPCTASKLIST_nIndex = (uint8_t)ControlObject_GetCursorIndex(s_List.pGroup);
    UINpc_ExeCurrentNpcTask();
    return 1;
}

/* 0x00169b08 size 492 */
static void UINpc_ButtonListDraw(ControlObject *pButton)
{
    const NPCTASK *pTask = NPCTASKLIST_GetSlot((int)UI_GetChildIndex(pButton, s_List.pGroup));

    if (pTask != NULL)
        EVTLIST_DrawButton(&s_List, pButton, NPCTASK_GetIcon(pTask));
}

/* 0x0016a800 size 128 */
static void UINpc_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    EVTLIST_Select(&s_List, pNode);
}

/* 0x0016a988 size 96 */
static void UINpc_OnExitNode(UI_BUTTON_NODE *pNode)
{
    EVTLIST_Deselect(pNode);
}

/* 0x00169780 size 716 */
ControlObject *UINpc_CreateMainControl(ControlObject *pParent)
{
    const char *aszText[NPCTASKLIST_MAX];

    s_pWindow = EVTWINDOW_Create(pParent, WINDOW_Y);
    if (UINpc_pGameStateNpc != NULL && UINpc_pGameStateNpc->nID == TRIAL_GetKeeperID()) /* PORT: she has more to say and to offer */
        EVTWINDOW_Resize(s_pWindow, WINDOW_Y, EVTWINDOW_WIDE, EVTWINDOW_HEIGHT);
    EVTLIST_Create(&s_List, s_pWindow, UINpc_ListScrollDraw);
    for (int i = 0; i < NPCTASKLIST_nCount; i++)
        aszText[i] = NPCTASKLIST_GetSlot(i)->szText;
    EVTLIST_AddButtons(&s_List, aszText, NPCTASKLIST_nCount, UINpc_ButtonListExe, UINpc_ButtonListDraw,
                       UINpc_OnEnterNode, UINpc_OnExitNode);
    return s_pWindow;
}

/* 0x00169cf4 size 384 */
void UINpc_Enter(void)
{
    const int64_t nWidth = ControlObject_GetAbsoluteRect(s_pWindow).nW;
    int64_t nListY;

    X_TEXTCTRL_InitTextControl(&s_DescText);
    if (NPCTASKLIST_pDescText != NULL)
        X_TEXTCTRL_SetTextControl(&s_DescText, NPCTASKLIST_pDescText, (int)nWidth - 2 * TEXT_BORDER, 0, 1, EVTWINDOW_COLOR);
    nListY = s_DescText.nHeight < 1 ? TEXT_Y : s_DescText.nHeight + 0x43;
    if (nWidth > EVTWINDOW_WIDTH) { /* PORT: as high as it needs to be to show all of the buttons */
        const int64_t nMax = ControlObject_GetAbsoluteRect(ControlObject_GetParent(s_pWindow)).nH - 2 * SCREEN_BORDER;

        EVTWINDOW_Resize(s_pWindow, WINDOW_Y, nWidth, MATH_Min(EVTLIST_GetWindowHeight(&s_List, nListY), nMax));
    }
    EVTLIST_Place(&s_List, nListY);
    UINpc_InitGraph();
    s_List.bPressed = 0;
}

/* 0x0016a9e8 size 144 */
void UINpc_InitGraph(void)
{
    EVTLIST_InitGraph(&s_List);
}

/* 0x0016a148 size 132 */
void UINpc_Exit(void)
{
    UINpc_bFromNpcToNpcQuest = 0;
    X_TEXTCTRL_DestroyTextControl(&s_DescText);
    EVTLIST_DestroyText(&s_List);
}

/* 0x0016a5a0 size 364 */
void UINpc_Terminate(void)
{
    EVTLIST_ForgetGraph(&s_List);
}

/* 0x00169e74 size 12 */
void UINpc_Process(void)
{
    ControlScroll_Process(s_List.pScroll);
}

/* 0x0016a094 size 180 */
void UINpc_DrawBackground(const ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    MENU_DrawLoc(IMAGE_FRAME, LOC_TITLE, (int)(rect.nX + rect.nW / 2), (int)rect.nY + 6, GRPX_ALIGN_CENTER, 1);
}

/* 0x00169e80 size 532 */
void UINpc_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pWindow);

    UINpc_DrawBackground(s_pWindow);
    UI_DrawStringInWidthWithFont(CHAR_GetName(UINpc_pGameStateNpc), rect.nX + 0x3c,
                                 (int)(rect.nY - GRPX_GetFontHeight(1) / 2) + 6, rect.nW - 0x78, 1, 0, 2,
                                 EVTWINDOW_COLOR);
    if (s_DescText.nHeight > 0)
        X_TEXTCTRL_DrawTextControl(&s_DescText, (int)rect.nX + TEXT_BORDER, (int)rect.nY + TEXT_Y);
    if (s_List.pGroup == NULL || ControlObject_GetCount(s_List.pGroup) == 0)
        return;
    ControlScroll_Draw(s_List.pScroll);
    if (s_DescText.nHeight > 0)
        EVTWINDOW_DrawLine(s_pWindow, s_DescText.nHeight + 0x42);
    EVTLIST_DrawCursor(&s_List);
}

/* 0x0016a70c size 156 */
void UINpc_PressButtonEvent(void)
{
    EVTLIST_PressKey(&s_List);
}

/* 0x0016a7a8 size 88 */
void UINpc_ReleaseButtonEvent(void)
{
    EVTLIST_ReleaseKey(&s_List);
}

/* 0x0016a880 size 264 */
void UINpc_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl)
{
    EVTLIST_AdjustScroll(pScroll, s_List.pScroll, pControl);
}

/* 0x0016aa78 size 108 */
void UINpc_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos)
{
    EVTLIST_SetScroll(pScroll, nPos);
}

/* ---- the tasks ----------------------------------------------------------------------------- */

/* 0x0016a1cc size 112 */
int UINpc_InitNPC(void)
{
    UINpc_pGameStateNpc = PLAYER_pNearNPC;
    if (!NPCBOX_Create(CHAR_GetName(UINpc_pGameStateNpc)) || !NPCTASKLIST_Create())
        return 0;
    if (NPCSYSTEM_MakeFunctionList(UINpc_pGameStateNpc->nID))
        return 1;
    NPCTASKLIST_Destroy();
    return 0;
}

static void uinpc_CloseWindow(void)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
}

static void uinpc_OpenInstead(int nPopup)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, nPopup);
}

/* A row of NPCFUNCBASE (inlined, name invented) */
static void uinpc_ExeFunction(int nFuncID)
{
    switch (nFuncID) {
    case NPCFUNC_REST:
        if (INVEN_GetMoney() < PARTY_GetRestCost())
            UINpcRest_NoMoney_Confirm();
        else
            UINpcRest_Rest_Confirm();
        break;
    case NPCFUNC_MIX:
        uinpc_OpenInstead(POPUP_SC_MIX);
        break;
    case NPCFUNC_SPRING:
        CHAR_DrinkSpring(PLAYER_pActivePlayer, UINpc_pGameStateNpc);
        uinpc_CloseWindow();
        break;
    case NPCFUNC_TREASURE_BOX: /* the original also counts for an achievement */
        CHAR_OpenTreasureBox(PLAYER_pActivePlayer, UINpc_pGameStateNpc);
        uinpc_CloseWindow();
        SOUNDSYSTEM_Play(SOUND_TREASURE_BOX);
        break;
    case NPCFUNC_REVIVE:
        if (PARTY_GetDeadCount() == 0)
            UINpcRevive_NoTargetConfirm();
        else if (INVEN_GetMoney() < PARTY_GetReviveCost())
            UINpcRevive_NoMoney_Confirm();
        else
            UINpcRevive_Revive_Confirm();
        break;
    case NPCFUNC_ENHANCE: /* PORT */
        uinpc_OpenInstead(POPUP_SC_ENHANCE);
        break;
    case NPCFUNC_MATERIALS: /* PORT */
        uinpc_OpenInstead(POPUP_SC_STORE);
        break;
    case NPCFUNC_LEGEND_SWORD:
        uinpc_CloseWindow();
        ITEMSYSTEM_ProcessLegendSword();
        break;
    default:
        if (nFuncID >= NPCFUNC_TRIAL && nFuncID <= NPCFUNC_TRIAL_LAST) /* PORT */
            TRIAL_ExeFunction(nFuncID);
        if (nFuncID >= NPCFUNC_STORE_FIRST && nFuncID <= NPCFUNC_STORE_LAST)
            uinpc_OpenInstead(POPUP_SC_STORE);
        break;
    }
}

/* The NPC becomes part of a quest (inlined, name invented) */
static void uinpc_ExeObjectChange(int nChange)
{
    const QUESTOBJECTCHANGEBASE_Record *pChange = QUESTOBJECTCHANGEBASE_GET(nChange);

    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_CHANGE, pChange->nQuestID, pChange->nEventParam);
    if (pChange->nFlags & OBJECTCHANGE_LEAVE) {
        CHAR_SetSituation(UINpc_pGameStateNpc, CHAR_STATE_FADE_OUT);
        PLAYER_pNearNPC = NULL;
    } else {
        CHAR_UpdateInfoState(UINpc_pGameStateNpc);
    }
    if (GAMESTATE_nState != GAMESTATE_EVENT)
        uinpc_CloseWindow();
}

/* 0x0016a23c size 788 */
void UINpc_ExeNpcTask(const NPCTASK *pTask)
{
    switch (pTask->nType) {
    case NPCTASK_QUEST:
        QUESTSYSTEM_nActiveQuest = (int16_t)pTask->nID;
        uinpc_OpenInstead(POPUP_SC_NPC_QUEST);
        break;
    case NPCTASK_FUNCTION:
        uinpc_ExeFunction(pTask->nID);
        break;
    case NPCTASK_USE_ITEM:
        EVTSYSTEM_DoCheckAllEvent(EVTWHEN_NPC_MENU);
        break;
    case NPCTASK_OBJECT:
        uinpc_ExeObjectChange(pTask->nID);
        break;
    default:
        break;
    }
}

/* ---- the scene -------------------------------------------------------------------------------- */

/* 0x00202f80 size 56 */
static int64_t Npc_ButtonCloseExe(ControlObject *pButton)
{
    (void)pButton;
    EVTSCENE_Close();
    return 1;
}

/* 0x00202f20 size 96 */
void Scene_Init_POPUP_SC_NPC(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, Npc_ButtonCloseExe);
    UIGameMenu_InitBackButton(s_pBack);
    UINpc_CreateMainControl(s_pBase);
    UINpc_Enter();
}

/* 0x0020323c size 172 */
void Scene_Draw_POPUP_SC_NPC(void)
{
    EVTWINDOW_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pBack);
    UINpc_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x00202fb8 size 176 */
void Scene_Process_POPUP_SC_NPC(void)
{
    UINpc_Process();
    Scene_Draw_POPUP_SC_NPC();
}

/* 0x00203068 size 40 */
void Scene_Terminate_POPUP_SC_NPC(void)
{
    UINpc_Terminate();
    UINpc_Exit();
    TouchHandle_DeleteControl(s_pBase);
}

/* 0x002032e8 size 28 */
void Scene_Resume_POPUP_SC_NPC(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x0020317c size 68 */
int64_t Scene_Event_KeyPress_POPUP_SC_NPC(void)
{
    return EVTSCENE_PressKey(UINpc_PressButtonEvent);
}

/* 0x002031c0 size 124 */
int64_t Scene_Event_KeyRelease_POPUP_SC_NPC(void)
{
    return EVTSCENE_ReleaseKey(UINpc_ReleaseButtonEvent);
}

/* 0x00203090 size 236 */
int64_t Scene_Event_POPUP_SC_NPC(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return EVTSCENE_Event(s_pBase, nType, nParam, Scene_Event_KeyPress_POPUP_SC_NPC,
                          Scene_Event_KeyRelease_POPUP_SC_NPC);
}
