/* uinpcquest.c - UINpcQuest and its scene: what an NPC says about a quest, and
 * the messages when one begins or ends. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/event.h"
#include "game/event/event_extern.h"
#include "game/event/evtlist.h"
#include "game/event/evtscene.h"
#include "game/event/npc.h"
#include "game/event/extraquest.h"
#include "game/event/quest.h"
#include "game/event/questreward.h"
#include "game/event/trial.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/sgl/sgl.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "game/ui/ui_extern.h"

#define IMAGE_FRAME   0x13
#define LOC_TEXT_LINE 2
enum { LOC_OK = 14, LOC_OK_ON = 8 }; /* of UI_GetButtonImgGroup(1) */

enum { SYMBOL_ACCEPTED = 0x5d, SYMBOL_COMPLETED = 0x5e, SYMBOL_EXP = 0x61 };

#define SCROLL_KEYSTEP     0x78
#define TEXT_X             0x19
#define TEXT_Y             0x37
#define TEXT_W             0x19c
#define WINDOW_Y           0x14
#define BAR_X              6 /* behind the text */
#define OK_WIDTH           0xbe
#define TEXT_H             0x144
#define REWARD_GAP         8
#define POPUP_WIDTH        0x1c2
#define POPUP_TEXT_WIDTH   0x19a
#define POPUP_TITLE_SIZE   256
#define POPUP_TEXT_SIZE    0x200
#define SOUND_QUEST_BEGIN  3
#define SOUND_QUEST_END    4
#define SOUND_FRAME        3 /* of the end popup */

static ControlObject *s_pWindow;      /* 0x2e7310 */
static ControlObject *s_pScroll;      /* 0x2e7318 */
static ControlObject *s_pOK;          /* 0x2e7320 */
static UI_BUTTON_NODE s_OKNode;       /* 0x2e7328 */
static X_TEXTCTRL     s_Text;         /* 0x2e7350 */
static int64_t        s_nTextWidth;   /* PORT: TEXT_W in the usual window */
static uint8_t        s_bPressed;     /* 0x2e7b50 */
static int            s_nPopupState;  /* 0x2e7b54: the state the quest had */
static uint8_t        s_bNoEvent;     /* 0x2e7b58: no event took over */
static int            s_nPopupQuest;  /* 0x2e7b5c */
static X_TEXTCTRL     s_PopupTitle;   /* 0x2e7b60 */
static int            s_nPopupFrame;  /* 0x2e8358 */
static ControlObject *s_pBase;        /* 0x304278 */
static ControlObject *s_pBack;        /* 0x304280 */

/* ---- the window --------------------------------------------------------------------- */

/* 0x0016ac70 size 100 */
static void UINpcQuest_ScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    X_TEXTCTRL_DrawTextControl(&s_Text, (int)rect.nX, (int)(rect.nY + nPosition));
}

/* 0x0016acd4 size 252 */
static int64_t UINpcQuest_ButtonOKExe(ControlObject *pButton)
{
    (void)pButton;
    s_nPopupQuest = QUESTSYSTEM_nActiveQuest;
    s_nPopupState = QUESTSYSTEM_pState[QUESTSYSTEM_nActiveQuest];
    if (s_nPopupState > QUESTSTATE_READY)
        return 1;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    if (s_nPopupState == QUESTSTATE_READY) {
        QUESTSYSTEM_ChangeQuestState(s_nPopupQuest, QUESTSTATE_ENDED);
        s_bNoEvent = EVTSYSTEM_DoCheckAllEvent(EVTWHEN_TALK) == -1;
    } else if (s_nPopupState == QUESTSTATE_NONE) {
        QUESTSYSTEM_ChangeQuestState(s_nPopupQuest, QUESTSTATE_GOING);
        EVTSYSTEM_DoCheckAllEvent(EVTWHEN_TALK);
    }
    return 1;
}

/* 0x0016add0 size 288 */
static void UINpcQuest_DrawButtonOK(ControlObject *pButton)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc((int)UI_GetButtonImgGroup(1), LOC_OK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc((int)UI_GetButtonImgGroup(1), LOC_OK_ON, x, y, GRPX_ALIGN_CENTER, 2);
}

/* 0x0016aae4 size 396 */
ControlObject *UINpcQuest_CreateMainControl(ControlObject *pParent)
{
    int64_t nWidth = EVTWINDOW_WIDTH;

    s_pWindow = EVTWINDOW_Create(pParent, WINDOW_Y);
    if (UINpc_pGameStateNpc != NULL && UINpc_pGameStateNpc->nID == TRIAL_GetKeeperID()) { /* PORT: as her list */
        nWidth = EVTWINDOW_WIDE;
        EVTWINDOW_Resize(s_pWindow, WINDOW_Y, nWidth, EVTWINDOW_HEIGHT);
    }
    s_nTextWidth = nWidth - (EVTWINDOW_WIDTH - TEXT_W);
    s_pScroll = ControlScroll_Create(s_pWindow, CONTROLSCROLL_VERTICAL, UINpcQuest_ScrollDraw);
    ControlObject_SetRect(s_pScroll, TEXT_X, TEXT_Y, s_nTextWidth, TEXT_H);
    ControlScroll_SetBarData(s_pScroll, s_nTextWidth + BAR_X, 2, 0x140);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    s_pOK = ControlButton_Create(s_pWindow, UINpcQuest_ButtonOKExe);
    ControlObject_SetControlEventCallType(s_pOK, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pOK, (nWidth - OK_WIDTH) / 2, 0x187, OK_WIDTH, 0x30);
    ControlButton_SetDrawType(s_pOK, 5);
    ControlButton_SetDrawProc(s_pOK, UINpcQuest_DrawButtonOK);
    s_OKNode.pControl = s_pOK;
    ControlScroll_SetKey(s_pScroll, 0, 1);
    ControlScroll_SetKeyStepVariation(s_pScroll, SCROLL_KEYSTEP);
    UIQuestReward_Create(s_pWindow); /* PORT */
    return s_pWindow;
}

/* 0x0016aef0 size 240 */
int UINpcQuest_MakeText(void)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(QUESTSYSTEM_nActiveQuest);
    const char *szText;
    int nText;

    switch (QUESTSYSTEM_pState[QUESTSYSTEM_nActiveQuest]) {
    case QUESTSTATE_NONE:
        nText = pInfo->nText16;
        break;
    case QUESTSTATE_GOING:
        nText = pInfo->nBeginText;
        break;
    case QUESTSTATE_READY:
        nText = pInfo->nText18;
        break;
    default:
        return 0;
    }
    szText = MEMORYTEXT_GetText(nText);
    if (szText == NULL)
        return 0;
    X_TEXTCTRL_SetTextControl(&s_Text, szText, (int)ControlObject_GetAbsoluteRect(s_pScroll).nW, 0, 1,
                              EVTWINDOW_COLOR);
    return 1;
}

/* 0x0016afe0 size 128 */
void UINpcQuest_Enter(void)
{
    /* PORT: what the quest gives stands below the text */
    const int64_t nReward = UIQuestReward_SetQuest(QUESTSYSTEM_nActiveQuest);
    int64_t nHeight = TEXT_H;

    if (nReward > 0) {
        nHeight -= nReward + REWARD_GAP;
        nHeight -= nHeight % GRPX_GetFontHeight(1); /* no half line at the end */
    }
    ControlObject_SetRect(s_pScroll, TEXT_X, TEXT_Y, s_nTextWidth, nHeight);
    ControlScroll_SetBarData(s_pScroll, s_nTextWidth + BAR_X, 2, nHeight - 4);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    if (nReward > 0)
        UIQuestReward_SetRect(TEXT_X, TEXT_Y + TEXT_H - nReward, s_nTextWidth);
    X_TEXTCTRL_InitTextControl(&s_Text);
    if (UINpcQuest_MakeText()) {
        ControlScroll_SetOption(s_pScroll, s_Text.nHeight, GRPX_GetFontHeight(1));
        ControlScroll_ResetResultPoint(s_pScroll);
    } else {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    }
    s_bPressed = 0;
}

/* 0x0016b060 size 60 */
void UINpcQuest_Exit(void)
{
    UIQuestReward_Destroy(); /* PORT */
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    s_nPopupState = QUESTSTATE_NONE;
    s_bNoEvent = 0;
}

/* 0x0016b09c size 12 */
void UINpcQuest_Process(void)
{
    ControlScroll_Process(s_pScroll);
    UIQuestReward_Process();
}

/* 0x0016b0a8 size 216 */
void UINpcQuest_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pWindow);

    UINpc_DrawBackground(s_pWindow);
    UI_DrawStringInWidthWithFont(CHAR_GetName(UINpc_pGameStateNpc), rect.nX + 0x3c,
                                 (int)(rect.nY - GRPX_GetFontHeight(1) / 2) + 6, rect.nW - 0x78, 1, 0, 2,
                                 EVTWINDOW_COLOR);
    ControlScroll_Draw(s_pScroll);
    ControlButton_Draw(s_pOK);
    UIQuestReward_Draw();
    UIQuestReward_DrawDesc();
}

/* 0x0016bac8 size 168 */
void UINpcQuest_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    s_bPressed = 1;
    if (UIQuestReward_PressKey()) /* PORT */
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_NODE_PressNode(&s_OKNode);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_MEMBER))
        ControlScroll_KeyEvent(s_pScroll, 0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MEMBER))
        ControlScroll_KeyEvent(s_pScroll, 1);
}

/* 0x0016bb70 size 88 */
void UINpcQuest_ReleaseButtonEvent(void)
{
    if (s_bPressed && KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_NODE_ReleaseNode(&s_OKNode);
}

/* ---- the messages ------------------------------------------------------------------------ */

/* "<quest> accepted" (inlined, name invented) */
static void uinpcquest_MakeTitle(int nQuestID, int nSymbol)
{
    char szTitle[POPUP_TITLE_SIZE];

    X_TEXTCTRL_InitTextControl(&s_PopupTitle);
    snprintf(szTitle, sizeof szTitle, "$A<%s>$B %s", MEMORYTEXT_GetText(QUESTINFOBASE_GET(nQuestID)->nNameText),
             MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText));
    X_TEXTCTRL_SetTextControl(&s_PopupTitle, szTitle, POPUP_TEXT_WIDTH, 2, 1, 0xffffffffu);
}

/* The window in the middle, nHeight high, with an OK button */
static void uinpcquest_CreatePopupControls(int64_t nHeight, UIPOPUPMSG_PROC fpOK, intptr_t nParam)
{
    UIPopupMsg_CreateMainControl((SGL_GetScreenWidth() - POPUP_WIDTH) / 2, (SGL_GetScreenHeight() - nHeight) / 2,
                                 POPUP_WIDTH, nHeight);
    UIPopupMsg_CreateButtonControl(UIPOPUPMSG_OK, UIPOPUPMSG_RECT);
    UIPopupMsg_i32Param = nParam;
    UIPopupMsg_fpOK = fpOK;
}

/* Title and text; where the text begins */
static UIPOINT uinpcquest_DrawPopup(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(UIPopupMsg_GetMainControl());
    const int nMidX = (int)(rect.nX + rect.nW / 2);
    const int y = (int)rect.nY + 0x14 + s_PopupTitle.nHeight;
    const UIPOINT text = { rect.nX + 0x14, y + 0x14 };

    UIPopupMsg_DrawDisplayTypeRectBackground();
    X_TEXTCTRL_DrawTextControl(&s_PopupTitle, nMidX, (int)rect.nY + 0x14);
    MENU_DrawLoc(IMAGE_FRAME, LOC_TEXT_LINE, nMidX, y + 7, GRPX_ALIGN_CENTER, 1);
    UIPopupMsg_DrawText(text.nX, text.nY);
    return text;
}

/* 0x0016b3b4 size 224 */
static void UINpcQuest_DrawBeginPopup(intptr_t nParam)
{
    (void)nParam;
    uinpcquest_DrawPopup();
    UIPopupMsg_DrawButtonGroup();
}

/* 0x0016b494 size 12 */
static void UINpcQuest_ButtonOKBeginPopup(intptr_t nParam)
{
    (void)nParam;
    X_TEXTCTRL_DestroyTextControl(&s_PopupTitle);
}

/* 0x0016b180 size 564 */
void UINpcQuest_MakeTextBeginPopup(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    int64_t nHeight;
    char *szText;

    if (pInfo->nFlags & QUESTFLAG_NOBEGINPOPUP)
        return;
    szText = MEM_Malloc(POPUP_TEXT_SIZE);
    if (szText == NULL)
        return;
    uinpcquest_MakeTitle(nQuestID, SYMBOL_ACCEPTED);
    snprintf(szText, POPUP_TEXT_SIZE, "%s", MEMORYTEXT_GetText(pInfo->nBeginText));
    UIPopupMsg_CreateDisplayFree(UIPOPUPMSG_OK, UINpcQuest_DrawBeginPopup, 0);
    nHeight = UIPopupMsg_SetText(szText, UTIL_TEXT_FREE, POPUP_TEXT_WIDTH) + s_PopupTitle.nHeight + 0x28;
    uinpcquest_CreatePopupControls((nHeight < 0x100 ? 0xff : nHeight) + 0x5f, UINpcQuest_ButtonOKBeginPopup, 0);
    SOUNDSYSTEM_Play(SOUND_QUEST_BEGIN);
}

/* 0x0016b8c4 size 332: nParam is the money */
static void UINpcQuest_DrawEndPopup(intptr_t nParam)
{
    UIPOINT text;

    (void)nParam;
    if (s_nPopupFrame <= SOUND_FRAME && s_nPopupFrame++ == SOUND_FRAME)
        SOUNDSYSTEM_Play(SOUND_QUEST_END);
    text = uinpcquest_DrawPopup();
    if (UIPopupMsg_i32Param > 0) {
        const int64_t y = text.nY + UIPopupMsg_GetTextHeight();

        UI_DrawTextBackground((int)text.nX, (int)y + 3, 0x120);
        MONEY_DrawWithUnit(UIPopupMsg_i32Param, (int)text.nX, (int)y);
    }
    UIPopupMsg_DrawButtonGroup();
}

/* 0x0016ba10 size 184: the next quest at once, if it is that kind */
static void UINpcQuest_ButtonOKEndPopup(intptr_t nParam)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(s_nPopupQuest);
    int nNext;

    (void)nParam;
    X_TEXTCTRL_DestroyTextControl(&s_PopupTitle);
    if (s_nPopupState != QUESTSTATE_READY || !s_bNoEvent || !(pInfo->nFlags & QUESTFLAG_CHAIN))
        return;
    nNext = QUESTSYSTEM_GetNextQuest(s_nPopupQuest, QUESTSTATE_READY, pInfo->nNpcID);
    if (nNext >= 0) {
        QUESTSYSTEM_nActiveQuest = (int16_t)nNext;
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC_QUEST);
    }
}

/* Experience and items, one a line; the money (inlined, name invented) */
static int uinpcquest_PrintReward(int nQuestID, char *szOut)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX]; /* PORT */
    const int nCount = QUESTREWARD_GetGiven(nQuestID, PLAYER_pMainPlayer, apRow);
    char *const pEnd = szOut + POPUP_TEXT_SIZE;
    char *p = szOut;
    int nMoney = 0;

    *p = '\0';
    if (pInfo->nRewardExp != 0)
        p += snprintf(p, (size_t)(pEnd - p), "%s: %d", MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_EXP)->nText),
                      pInfo->nRewardExp);
    for (int i = 0; i < nCount; i++) {
        const QUESTREWARDBASE_Record *pReward = apRow[i];

        if (pReward->nItemID == ITEM_MONEY) {
            nMoney = pReward->nCount;
            continue;
        }
        if (pEnd - p < POPUP_TEXT_SIZE / 4) /* PORT: the original does not look */
            break;
        /* also a line after money that came first (sic: there it counts as a line) */
        p += snprintf(p, (size_t)(pEnd - p), "%s%s", p != szOut || nMoney != 0 ? "&N" : "",
                      ITEMSYSTEM_GetSimpleName(pReward->nItemID));
        if (pReward->nCount > 1)
            p += snprintf(p, (size_t)(pEnd - p), " X%d", pReward->nCount);
    }
    if (EXTRAQUEST_GetFairy(nQuestID) != FAIRY_NONE) /* PORT */
        snprintf(p, (size_t)(pEnd - p), "&N%s", FAIRY_GetInfo(EXTRAQUEST_GetFairy(nQuestID))->szName);
    return nMoney;
}

/* 0x0016b4a0 size 1060 */
void UINpcQuest_MakeTextEndPopup(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    int64_t nHeight;
    char *szText;
    int nMoney;

    if (pInfo->nFlags & QUESTFLAG_NOENDPOPUP)
        return;
    s_nPopupFrame = 0;
    uinpcquest_MakeTitle(nQuestID, SYMBOL_COMPLETED);
    UIPopupMsg_CreateDisplayFree(UIPOPUPMSG_OK, UINpcQuest_DrawEndPopup, 0);
    szText = MEM_Malloc(POPUP_TEXT_SIZE);
    if (szText == NULL)
        return;
    nMoney = uinpcquest_PrintReward(nQuestID, szText);
    nHeight = UIPopupMsg_SetText(szText, UTIL_TEXT_FREE, POPUP_TEXT_WIDTH) + s_PopupTitle.nHeight + 0x28 +
              (nMoney == 0 ? 0x5f : 0x7f);
    uinpcquest_CreatePopupControls(nHeight < 0x15f ? 0x15e : nHeight, UINpcQuest_ButtonOKEndPopup, nMoney);
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* 0x00203364 size 56 */
static int64_t NpcQuest_ButtonCloseExe(ControlObject *pButton)
{
    (void)pButton;
    if (UIQuestReward_IsDescOn()) { /* PORT: first the box about an item */
        UIQuestReward_CloseDesc();
        return 1;
    }
    EVTSCENE_Close();
    return 1;
}

/* 0x00203304 size 96 */
void Scene_Init_POPUP_SC_NPC_QUEST(void)
{
    UIRECT rect;

    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, NpcQuest_ButtonCloseExe);
    UIGameMenu_InitBackButton(s_pBack);
    UINpcQuest_CreateMainControl(s_pBase);
    UIQuestReward_CreateDesc(s_pBase); /* PORT: over the window */
    rect = ControlObject_GetRelativeRect(s_pWindow);
    UIQuestReward_SetDescPoint(rect.nX + (rect.nW - UIQUESTREWARD_DESC_WIDTH) / 2, rect.nY);
    UINpcQuest_Enter();
}

/* 0x00203618 size 152 */
void Scene_Draw_POPUP_SC_NPC_QUEST(void)
{
    EVTWINDOW_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pBack);
    UINpcQuest_Draw();
    GRPX_End();
}

/* 0x0020339c size 156 */
void Scene_Process_POPUP_SC_NPC_QUEST(void)
{
    UINpcQuest_Process();
    Scene_Draw_POPUP_SC_NPC_QUEST();
}

/* 0x00203438 size 52 */
void Scene_Terminate_POPUP_SC_NPC_QUEST(void)
{
    UINpcQuest_Exit();
    TouchHandle_DeleteControl(s_pBase);
    UIPlayPorting_bDrawFlag = 1;
}

/* 0x002036b0 size 28 */
void Scene_Resume_POPUP_SC_NPC_QUEST(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x00203558 size 68 */
int64_t Scene_Event_KeyPress_POPUP_SC_NPC_QUEST(void)
{
    return EVTSCENE_PressKey(UINpcQuest_PressButtonEvent);
}

/* 0x0020359c size 124 */
int64_t Scene_Event_KeyRelease_POPUP_SC_NPC_QUEST(void)
{
    if (KEY_bReleased && UIQuestReward_ReleaseKey()) { /* PORT */
        KEY_ResetReleased();
        return 0;
    }
    return EVTSCENE_ReleaseKey(UINpcQuest_ReleaseButtonEvent);
}

/* 0x0020346c size 236 */
int64_t Scene_Event_POPUP_SC_NPC_QUEST(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return EVTSCENE_Event(s_pBase, nType, nParam, Scene_Event_KeyPress_POPUP_SC_NPC_QUEST,
                          Scene_Event_KeyRelease_POPUP_SC_NPC_QUEST);
}
