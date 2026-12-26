/* uiquestmenu.c - UIQuestMenu, UIQM and the scene QUESTMENU: the groups of
 * quests at the left, what is to do at the right. */
#include <stddef.h>
#include <string.h>

#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/event/event_extern.h"
#include "game/event/evtlist.h"
#include "game/event/evtscene.h"
#include "game/event/quest.h"
#include "game/event/questmenu.h"
#include "game/event/questreward.h"
#include "game/event/tutorial.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"

#define LIST_MAX (UIQUESTMENU_MAIN_MAX + UIQUESTMENU_SUB_MAX)

#define IMAGE_MENU 0x10
enum { /* locs of IMAGE_MENU (names invented) */
    LOC_COMPLETED = 0x10,
    LOC_MAIN      = 0x11,
    LOC_ON_LINE   = 0x12,
    LOC_ON_LEFT   = 0x1c,
    LOC_ON_RIGHT  = 0x1d
};
enum { LOC_BUTTON_ON = 0, LOC_QUIT = 7 }; /* of UI_GetButtonImgGroup(1) */

#define TEXTDATA_QUIT          0x23
#define MENU_QUEST             4 /* the tab */
#define SHORTCUT_NEXT_MENU     0x18 /* KEYSET rows */
#define SHORTCUT_PREV_MENU     0x19

#define LIST_WIDTH    0x202
#define LIST_HEIGHT   0x178
#define ROW_HEIGHT    0x38
#define ROW_STEP      0x40
#define DETAIL_X      0x252
#define DETAIL_WIDTH  0x14a
#define REWARD_GAP    8
#define DESC_X        0x54 /* over the list */

int64_t UIQuestMenu_nMainListSize;
int64_t UIQuestMenu_pMainList[UIQUESTMENU_MAIN_MAX];
int64_t UIQuestMenu_nSubListSize;
int64_t UIQuestMenu_pSubList[UIQUESTMENU_SUB_MAX];
uint8_t UIQuestMenu_ui8State;

static ControlObject  *s_pDetail;            /* 0x2e8f60 */
static ControlObject  *s_pMain;              /* 0x2e8f68 */
static ControlObject  *s_pList;              /* 0x2e8f70 */
static ControlObject  *s_pListGroup;         /* 0x2e8f78 */
static ControlObject  *s_pButtonGroup;       /* 0x2e8f80 */
static ControlObject  *s_apRow[LIST_MAX];    /* 0x2e8f88 */
static UI_BUTTON_NODE  s_aRowNode[LIST_MAX]; /* 0x2e9050 */
static int64_t         s_nShown = -1;        /* 0x2e9438: the row at the right */
static UI_BUTTON_NODE  s_ButtonNode;         /* 0x2e9448 */
static ControlObject  *s_pQuit;              /* 0x2e9470 */
static UI_BUTTON_GRAPH s_Graph;              /* 0x2e9478 */
static ControlObject  *s_pBase;              /* 0x3042b0 */
static ControlObject  *s_pBack;              /* 0x3042b8 */
static ControlObject  *s_pMenuGroup;         /* 0x3042c0 */

/* ---- the groups ------------------------------------------------------------------------ */

/* 0x0017264c size 80 */
void UIQuestMenu_InitGroupList(void)
{
    UIQuestMenu_nMainListSize = 0;
    UIQuestMenu_nSubListSize = 0;
    memset(UIQuestMenu_pMainList, 0xff, sizeof UIQuestMenu_pMainList);
    memset(UIQuestMenu_pSubList, 0xff, sizeof UIQuestMenu_pSubList);
}

/* 0x0017269c size 188 */
int UIQuestMenu_IsGroupListOn(int64_t nGroup)
{
    for (int i = 0; i < QUESTINFOBASE_nRecordCount; i++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(i);

        if (pInfo->nGroupID == nGroup && QUESTSYSTEM_pState[i] != QUESTSTATE_NONE &&
            !(pInfo->nFlags & QUESTFLAG_HIDDEN))
            return 1;
    }
    return 0;
}

static int uiquestmenu_IsMain(int64_t nGroup)
{
    return (QUESTGROUPBASE_GET(nGroup)->nFlags & QUESTGROUP_FLAG_MAIN) != 0;
}

/* 0x00172758 size 572 */
void UIQuestMenu_AddGroupList(int64_t nGroup)
{
    const int bMain = uiquestmenu_IsMain(nGroup);
    int64_t *pnSize = bMain ? &UIQuestMenu_nMainListSize : &UIQuestMenu_nSubListSize;
    int64_t *pList = bMain ? UIQuestMenu_pMainList : UIQuestMenu_pSubList;

    if (*pnSize >= (bMain ? UIQUESTMENU_MAIN_MAX : UIQUESTMENU_SUB_MAX))
        return;
    for (int64_t i = 0; i < *pnSize; i++) {
        if (pList[i] == nGroup)
            return;
    }
    if (UIQuestMenu_IsGroupListOn(nGroup))
        pList[(*pnSize)++] = nGroup;
}

/* 0x00172994 size 252 */
void UIQuestMenu_MakeGroupList(void)
{
    UIQuestMenu_InitGroupList();
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const QUEST *pQuest = &QUESTSYSTEM_pPool[i];

        if (!(QUESTINFOBASE_GET(pQuest->nID)->nFlags & QUESTFLAG_HIDDEN) && QUEST_GetGroupID(pQuest) >= 0)
            UIQuestMenu_AddGroupList(QUEST_GetGroupID(pQuest));
    }
}

/* 0x00172a90 size 52: the main story first */
int64_t UIQuestMenu_GetQuestGroupIndex(int64_t nIndex)
{
    return nIndex < UIQuestMenu_nMainListSize ? UIQuestMenu_pMainList[nIndex] :
                                                UIQuestMenu_pSubList[nIndex - UIQuestMenu_nMainListSize];
}

/* 0x00172ac4 size 88 */
void UIQuestMenu_SetState(int nState)
{
    UIQuestMenu_ui8State = (uint8_t)nState;
    if (nState == UIQUESTMENU_DETAIL) {
        ControlObject_SetActive(s_pDetail, 1);
    } else if (nState == UIQUESTMENU_LIST) {
        ControlObject_SetActive(s_pDetail, 0);
        QUESTSYSTEM_DestroyGroupDesc();
        UIQuestMenu_SetMenuButtonOn(0);
        UIQuestReward_SetQuest(-1); /* PORT */
    }
}

/* 0x00172b1c size 120 */
void UIQuestMenu_SetMenuButtonOn(int bOn)
{
    for (int i = 0; i < ControlObject_GetCount(s_pButtonGroup); i++) {
        ControlObject *pButton = ControlObject_GetChild(s_pButtonGroup, (unsigned)i);

        ControlObject_SetActive(pButton, bOn);
        ControlObject_SetShow(pButton, bOn);
    }
}

/* ---- the buttons below the text ------------------------------------------------------------ */

/* inlined, name invented */
static void uiquestmenu_DrawButton(const ControlObject *pButton, int nLoc)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int nImage = (int)UI_GetButtonImgGroup(1);

    MENU_DrawLoc(nImage, nLoc, (int)rect.nX - 0xf, (int)rect.nY - 0xe, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(nImage, LOC_BUTTON_ON, (int)rect.nX - 0xf, (int)rect.nY - 0xe, GRPX_ALIGN_LEFT, 2);
}

/* 0x00173b18 size 260 */
static void UIQuestMenu_ButtonQuitDraw(ControlObject *pButton)
{
    uiquestmenu_DrawButton(pButton, LOC_QUIT);
}

/* 0x00173c1c size 216: gives up the first quest of the group */
static void UIQuestMenu_Quit(intptr_t nParam)
{
    const int64_t nGroup = UIQuestMenu_GetQuestGroupIndex(ControlObject_GetCursorIndex(s_pListGroup));

    (void)nParam;
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const int nQuestID = QUESTSYSTEM_pPool[i].nID;

        if (QUEST_GetGroupID(&QUESTSYSTEM_pPool[i]) == nGroup) {
            QUESTSYSTEM_RemoveQuestItem(nQuestID);
            QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_NONE);
            break;
        }
    }
    MAPSYSTEM_LoadQuestLink();
    ControlScroll_ResetResultPoint(s_pList);
    UIQuestMenu_Enter();
}

/* 0x00173adc size 60 */
static int64_t UIQuestMenu_ButtonQuitExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_QUIT, 0, UIPOPUPMSG_BANNER, UIQuestMenu_Quit, NULL, 0);
    return 1;
}

/* ---- the list ------------------------------------------------------------------------------------ */

/* 0x00172cbc size 88 */
static void UIQuestMenu_ListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    (void)pControl;
    (void)nPosition;
    for (int i = 0; i < ControlObject_GetCount(s_pListGroup); i++)
        ControlButton_Draw(s_apRow[i]);
}

/* 0x00172d14 size 100 */
static void UIQuestMenu_DetailScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    X_TEXTCTRL_DrawTextControl(&QUESTSYSTEM_TextCtrl, (int)rect.nX, (int)(rect.nY + nPosition));
}

/* 0x001732b8 size 828 */
static void UIQuestMenu_ButtonListDraw(ControlObject *pButton)
{
    const int64_t nIndex = UI_GetChildIndex(pButton, s_pListGroup);
    const int64_t nGroup = UIQuestMenu_GetQuestGroupIndex(nIndex);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int bMain = nIndex < UIQuestMenu_nMainListSize;

    if (nIndex == s_nShown)
        UI_FillRoundRect2(x + 4, y + 4, w - 8, h - 8, 0x32);
    else
        UI_FillRoundRect(x + 4, y + 4, w - 8, h - 8, 0x32);
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    if (bMain)
        MENU_DrawLoc(IMAGE_MENU, LOC_MAIN, x + 5, y + 5, GRPX_ALIGN_LEFT, 1);
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(QUESTGROUPBASE_GET(nGroup)->nNameText), x + (bMain ? 0x46 : 10),
                            y + 0xd, GRPX_ALIGN_LEFT, 1);
    if (QUESTSYSTEM_IsCompletedGroup((int)nGroup))
        MENU_DrawLoc(IMAGE_MENU, LOC_COMPLETED, x + 0x1cb, y + 4, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pButton)) {
        MENU_DrawLoc(IMAGE_MENU, LOC_ON_LEFT, x, y, GRPX_ALIGN_LEFT, 2);
        MENU_DrawLoc(IMAGE_MENU, LOC_ON_RIGHT, x + w - 0x14, y, GRPX_ALIGN_LEFT, 2);
        MENU_DrawLoc(IMAGE_MENU, LOC_ON_LINE, x + 0x14, y, GRPX_ALIGN_LEFT, 2);
        MENU_DrawLoc(IMAGE_MENU, LOC_ON_LINE, x + 0x14, y + h - 9, GRPX_ALIGN_LEFT, 2);
    }
}

/* The button below the text (inlined, name invented) */
static void uiquestmenu_AddButton(ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw)
{
    UIGameMenu_AddButtonToGroup(s_pButtonGroup, ppButton, fpExecute);
    ControlObject_SetRect(*ppButton, 0x52, 0, 0xa5, 0x34);
    ControlButton_SetDrawType(*ppButton, 5);
    ControlButton_SetDrawProc(*ppButton, fpDraw);
    s_ButtonNode.pControl = *ppButton;
}

/* PORT: the quest of the group that has begun and not ended, the newest first as in
 * QUESTSYSTEM_MakeGroupDesc; -1 none */
static int uiquestmenu_FindRunning(int64_t nGroup)
{
    for (int i = QUESTINFOBASE_nRecordCount - 1; i >= 0; i--) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(i);

        if (pInfo->nGroupID == nGroup && !(pInfo->nFlags & QUESTFLAG_HIDDEN) &&
            (QUESTSYSTEM_pState[i] == QUESTSTATE_GOING || QUESTSYSTEM_pState[i] == QUESTSTATE_READY))
            return i;
    }
    return -1;
}

/* 0x00173018 size 672: a side quest can be given up */
static int64_t UIQuestMenu_ButtonListExe(ControlObject *pButton)
{
    const int64_t nIndex = UI_GetChildIndex(pButton, s_pListGroup);
    const int64_t nGroup = UIQuestMenu_GetQuestGroupIndex(nIndex);
    int64_t nHeight, nReward;
    UIRECT rect;

    if (!QUESTSYSTEM_CreateGroupDesc((int)nGroup))
        return 1;
    SOUNDSYSTEM_Play(2);
    ControlObject_DeleteChild(s_pButtonGroup);
    s_ButtonNode.pControl = NULL;
    if (!uiquestmenu_IsMain(nGroup))
        uiquestmenu_AddButton(&s_pQuit, UIQuestMenu_ButtonQuitExe, UIQuestMenu_ButtonQuitDraw);
    /* PORT: offline, a quest of QUESTSYSTEM_CanUseClear could be finished for gems */
    nHeight = ControlObject_GetCount(s_pButtonGroup) == 0 ? 0x186 : 0x14a;
    if (ControlObject_GetCount(s_pButtonGroup) != 0)
        UIQuestMenu_SetMenuButtonOn(1);
    /* PORT: below the text what the quest that goes on gives */
    nReward = UIQuestReward_SetQuest(uiquestmenu_FindRunning(nGroup));
    if (nReward > 0) {
        UIQuestReward_SetRect(DETAIL_X, 0x14 + nHeight - nReward, DETAIL_WIDTH);
        nHeight -= nReward + REWARD_GAP;
    }
    ControlObject_SetRect(s_pDetail, DETAIL_X, 0x14, DETAIL_WIDTH, nHeight);
    ControlScroll_SetOption(s_pDetail, QUESTSYSTEM_TextCtrl.nHeight, GRPX_GetFontHeight(1));
    ControlScroll_ResetResultPoint(s_pDetail);
    rect = ControlObject_GetAbsoluteRect(s_pDetail);
    ControlScroll_SetBarData(s_pDetail, rect.nW + 6, 2, rect.nH - 4);
    ControlScroll_SetBarDrawType(s_pDetail, 0, 0);
    UIQuestMenu_SetState(UIQUESTMENU_DETAIL);
    s_nShown = nIndex;
    return 1;
}

/* 0x00172b94 size 296 */
void UIQuestMenu_CreateMainControl(ControlObject *pParent)
{
    s_pMain = pParent;
    s_pList = ControlScroll_Create(pParent, CONTROLSCROLL_VERTICAL, UIQuestMenu_ListScrollDraw);
    ControlObject_SetRect(s_pList, 0x23, 0x1b, LIST_WIDTH, LIST_HEIGHT);
    ControlScroll_SetBarData(s_pList, 0x208, 2, 0x174);
    ControlScroll_SetBarDrawType(s_pList, 0, 0);
    s_pListGroup = UI_CreateGroupBaseControl(s_pList, 0, 0, LIST_WIDTH, 0);
    ControlScroll_SetTargetGroup(s_pList, s_pListGroup);
    s_pDetail = ControlScroll_Create(pParent, CONTROLSCROLL_VERTICAL, UIQuestMenu_DetailScrollDraw);
    ControlScroll_SetKey(s_pDetail, 0, 1);
    ControlScroll_SetKeyStepVariation(s_pDetail, 0x78);
    s_pButtonGroup = UI_CreateGroupBaseControl(pParent, DETAIL_X, 0x168, DETAIL_WIDTH, 0x34);
    UIQuestReward_Create(pParent); /* PORT */
}

/* 0x00172d78 size 672 */
void UIQuestMenu_UpdateListControl(void)
{
    const int64_t nCount = UIQuestMenu_nMainListSize + UIQuestMenu_nSubListSize;
    const int64_t nHeight = nCount * ROW_STEP - (ROW_STEP - ROW_HEIGHT);
    UIRECT rect;

    ControlObject_DeleteChild(s_pListGroup);
    ControlScroll_SetOption(s_pList, nHeight, ROW_HEIGHT);
    ControlScroll_SetMinVariation(s_pList, 12);
    rect = ControlObject_GetRelativeRect(s_pListGroup);
    ControlObject_SetRect(s_pListGroup, rect.nX, rect.nY, rect.nW, nHeight);
    for (int i = 0; i < LIST_MAX; i++) {
        s_apRow[i] = NULL;
        if (i < nCount) {
            s_apRow[i] = ControlButton_Create(s_pListGroup, UIQuestMenu_ButtonListExe);
            ControlObject_SetControlEventCallType(s_apRow[i], CONTROL_CALL_ON_RELEASE);
            ControlObject_SetRect(s_apRow[i], 0, i * ROW_STEP, LIST_WIDTH, ROW_HEIGHT);
            ControlButton_SetDrawProc(s_apRow[i], UIQuestMenu_ButtonListDraw);
            ControlButton_SetScrollControl(s_apRow[i], s_pList);
        }
        s_aRowNode[i].pControl = s_apRow[i];
    }
}

/* 0x001735f4 size 424 */
void UIQuestMenu_Enter(void)
{
    UIQuestMenu_MakeGroupList();
    UIQuestMenu_UpdateListControl();
    s_nShown = -1;
    UIQuestMenu_SetState(UIQUESTMENU_LIST);
    UIQM_InitGraph();
}

/* 0x0017379c size 136: moving the list closes the text */
void UIQuestMenu_Process(void)
{
    ControlScroll_Process(s_pList);
    if (ControlScroll_IsRun(s_pList) && UIQuestMenu_ui8State == UIQUESTMENU_DETAIL)
        UIQuestMenu_SetState(UIQUESTMENU_LIST);
    if (UIQuestMenu_ui8State == UIQUESTMENU_DETAIL)
        ControlScroll_Process(s_pDetail);
    UIQuestReward_Process(); /* PORT */
}

/* 0x00173824 size 264 */
void UIQuestMenu_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pMain);

    UI_DrawBorderRect((int)rect.nX + 0xe, (int)rect.nY, 0x22c, 0x1af);
    UI_DrawBorderRect((int)rect.nX + 0x23c, (int)rect.nY, 0x176, 0x1af);
    ControlScroll_Draw(s_pList);
    if (UIQuestMenu_ui8State != UIQUESTMENU_DETAIL)
        return;
    ControlScroll_Draw(s_pDetail);
    for (int i = 0; i < ControlObject_GetCount(s_pButtonGroup); i++) {
        ControlObject *pButton = ControlObject_GetChild(s_pButtonGroup, (unsigned)i);

        if (ControlObject_GetShow(pButton) == CONTROL_SHOW_ON)
            ControlButton_Draw(pButton);
    }
    UIQuestReward_Draw(); /* PORT */
    UIQuestReward_DrawDesc();
}

/* ---- UIQM: the keys ---------------------------------------------------------------------------- */

/* 0x00173f50 size 280 */
void UIQM_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aRowNode, 0, sizeof s_aRowNode);
}

/* 0x00174068 size 220 */
void UIQM_PressButtonEvent(void)
{
    if (!KEY_bPressed || UIQuestReward_PressKey()) /* PORT: the keys of the rewards */
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_NODE_PressNode(&s_ButtonNode);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_MEMBER))
        ControlScroll_KeyEvent(s_pDetail, 0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MEMBER))
        ControlScroll_KeyEvent(s_pDetail, 1);
}

/* 0x00174144 size 72 */
void UIQM_ReleaseButtonEvent(void)
{
    if (KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_NODE_ReleaseNode(&s_ButtonNode);
}

/* 0x0017421c size 264 */
void UIQM_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl)
{
    EVTLIST_AdjustScroll(pScroll, s_pList, pControl);
}

/* 0x00174414 size 108 */
void UIQM_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos)
{
    EVTLIST_SetScroll(pScroll, nPos);
}

/* 0x0017418c size 144: also opens it */
static void UIQM_OnEnterQMElemNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode == NULL || pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || !ControlObject_GetFocusType(pNode->pControl) ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return;
    TouchHandle_SetCursor(pParent, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    UIQM_AdjustScrollPosition(ControlObject_GetData(s_pList), pNode->pControl);
    UI_BUTTON_NODE_PressNode(pNode);
    UI_BUTTON_NODE_ReleaseNode(pNode);
}

/* 0x00174324 size 96 */
static void UIQM_OnExitQMElemNode(UI_BUTTON_NODE *pNode)
{
    EVTLIST_Deselect(pNode);
}

/* 0x00174384 size 144 */
void UIQM_InitGraph(void)
{
    int nLast = 0;

    s_Graph.pCurrent = &s_aRowNode[0];
    s_Graph.fpOnSelect = UIQM_OnEnterQMElemNode;
    s_Graph.fpOnDeselect = UIQM_OnExitQMElemNode;
    for (; nLast + 1 < LIST_MAX && s_aRowNode[nLast + 1].pControl != NULL; nLast++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aRowNode[nLast], &s_aRowNode[nLast + 1]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aRowNode[nLast], &s_aRowNode[0]);
    UIQM_OnEnterQMElemNode(s_Graph.pCurrent);
}

/* ---- the scene ------------------------------------------------------------------------------------- */

/* Leaves the menu; a lesson that was about the menu is over then (inlined, name
 * invented) */
static void questmenu_Close(void)
{
    EVTSCENE_Close();
    if (tutorialstate == TUTORIAL_LEVELUP_8 || tutorialstate == TUTORIAL_LEVELUP_9)
        t_levelupsaveinfo = 1;
    else if (tutorialstate == TUTORIAL_INAPP_11 || tutorialstate == TUTORIAL_INAPP_12)
        t_inappitemsaveinfo = 1;
    else
        return;
    tutorialstate = Tutorialgetstate();
}

/* 0x00203f18 size 132 */
static int64_t QuestMenu_ButtonBackExe(ControlObject *pButton)
{
    (void)pButton;
    if (UIQuestReward_IsDescOn()) { /* PORT: first the box about an item */
        UIQuestReward_CloseDesc();
        return 1;
    }
    questmenu_Close();
    return 1;
}

/* 0x00203e94 size 132 */
void Scene_Init_POPUP_SC_QUESTMENU(void)
{
    ControlObject *pMain;

    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, QuestMenu_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    pMain = UIGameMenu_CreateMainControl(s_pBase);
    UIQuestMenu_CreateMainControl(pMain);
    UIQuestReward_CreateDesc(s_pBase); /* PORT: over the list */
    UIQuestReward_SetDescPoint(DESC_X, ControlObject_GetRelativeRect(pMain).nY);
    UIQuestMenu_Enter();
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, MENU_QUEST);
}

/* 0x002041c8 size 324 */
void Scene_Draw_POPUP_SC_QUESTMENU(void)
{
    EVTWINDOW_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < ControlObject_GetCount(s_pMenuGroup); i++) /* six */
        ControlButton_Draw(ControlObject_GetChild(s_pMenuGroup, (unsigned)i));
    UIQuestMenu_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && (tutorialstate == TUTORIAL_LEVELUP_9 || tutorialstate == TUTORIAL_INAPP_11))
        TutorialMenuDescription();
    GRPX_End();
}

/* 0x00203f9c size 28 */
void Scene_Process_POPUP_SC_QUESTMENU(void)
{
    UIQuestMenu_Process();
    Scene_Draw_POPUP_SC_QUESTMENU();
}

/* 0x00203fb8 size 36 */
void Scene_Terminate_POPUP_SC_QUESTMENU(void)
{
    UIQM_Terminate();
    UIQuestReward_Destroy(); /* PORT */
    TouchHandle_DeleteControl(s_pBase);
}

/* 0x0020430c size 28 */
void Scene_Resume_POPUP_SC_QUESTMENU(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x0020408c size 108 */
int64_t Scene_Event_KeyPress_POPUP_SC_QUESTMENU(void)
{
    if (KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, SHORTCUT_NEXT_MENU))
            UIGameMenu_ChangeNextMenu();
        if (KEYSET_HasCodeImpl(KEY_nCode, SHORTCUT_PREV_MENU))
            UIGameMenu_ChangePrevMenu();
        UIQM_PressButtonEvent();
        KEY_bPressed = 0;
    }
    return 0;
}

/* 0x002040f8 size 208 */
int64_t Scene_Event_KeyRelease_POPUP_SC_QUESTMENU(void)
{
    if (!KEY_bReleased)
        return 0;
    if (UIQuestReward_ReleaseKey()) { /* PORT */
        KEY_bPressed = 0;
        return 0;
    }
    if (!UIGameMenu_OpenByIndex(UIGameMenu_GetShortcutMenuIndex(KEY_nCode))) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
            questmenu_Close();
        UIQM_ReleaseButtonEvent();
    }
    KEY_bPressed = 0; /* not KEY_bReleased (sic) */
    return 0;
}

/* 0x00203fdc size 176 */
int64_t Scene_Event_POPUP_SC_QUESTMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return EVTSCENE_Event(s_pBase, nType, nParam, Scene_Event_KeyPress_POPUP_SC_QUESTMENU,
                          Scene_Event_KeyRelease_POPUP_SC_QUESTMENU);
}
