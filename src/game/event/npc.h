/* npc.h - what an NPC has to offer: the list of its tasks (NPCTASKLIST), the
 * window with that list (UINpc), the window of one quest (UINpcQuest) and the
 * window of a choice in an event (UIChoice). */
#ifndef INOTIA_GAME_EVENT_NPC_H
#define INOTIA_GAME_EVENT_NPC_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/ui/control.h"
#include "game/ui/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- NPCTASK ------------------------------------------------------------------ */
enum { /* NPCTASK.nType (names invented) */
    NPCTASK_QUEST    = 0, /* nID: QUESTINFOBASE row */
    NPCTASK_FUNCTION = 1, /* nID: NPCFUNCBASE row */
    NPCTASK_2        = 2, /* never made */
    NPCTASK_USE_ITEM = 3, /* nID: the NPC */
    NPCTASK_OBJECT   = 4  /* nID: QUESTOBJECTCHANGEBASE row */
};

enum { /* NPCFUNCBASE rows with code (names invented) */
    NPCFUNC_REST         = 0,
    NPCFUNC_STORE_FIRST  = 1,
    NPCFUNC_STORE_LAST   = 6,
    NPCFUNC_MIX          = 0x23,
    NPCFUNC_SPRING       = 0x24,
    NPCFUNC_TREASURE_BOX = 0x25,
    NPCFUNC_REVIVE       = 0x27,
    NPCFUNC_LEGEND_SWORD = 0x2c
};

typedef struct NPCTASK { /* 0x10 bytes */
    uint8_t  nType;     /* +0 NPCTASK_* */
    uint16_t nID;       /* +2 */
    uint8_t  nTextFlag; /* +4 UTIL_TEXT_* */
    char    *szText;    /* +8 */
} NPCTASK;

#define NPCTASKLIST_MAX 32

extern uint8_t  NPCTASKLIST_nCount;
extern uint8_t  NPCTASKLIST_nIndex; /* the one the cursor is on */
extern NPCTASK *NPCTASKLIST_pData;
extern const char *NPCTASKLIST_pDescText; /* what the NPC says */
extern uint8_t  NPCTASKLIST_nSelectedType;
extern uint16_t NPCTASKLIST_nSelectedID;

void NPCTASK_Initialize(NPCTASK *pTask);
void NPCTASK_Destroy(NPCTASK *pTask);
int  NPCTASK_GetIcon(const NPCTASK *pTask); /* loc of image 0x11, -1 none */

int  NPCTASKLIST_Create(void);
void NPCTASKLIST_Destroy(void);
int  NPCTASKLIST_Add(int nType, int nID);
int  NPCTASKLIST_AddEx(int nType, int nID, char *szText, int nTextFlag);
NPCTASK *NPCTASKLIST_GetSlot(int nIndex);
void NPCTASKLIST_SetSelectedTask(int nType, int nID);
int  NPCTASKLIST_MakeDlg(int nIndex);

/* ---- NPCSYSTEM ------------------------------------------------------------------ */
void NPCSYSTEM_Create(void);  /* empty */
void NPCSYSTEM_Destroy(void); /* empty */
int  NPCSYSTEM_CheckFunctionDisplay(int nNPCID); /* 0: show the list, 1: run its only task, 2: it has none */
int  NPCSYSTEM_MakeFunctionList(int nNPCID);
int  NPCSYSTEM_GetFuncID(int nNPCID); /* NPCFUNCBASE row, -1 none */

/* ---- NPCBOX: the old window, only its name is still made --------------------------- */
extern int16_t    NPCBOX_nFrameW, NPCBOX_nFrameH, NPCBOX_nFrameBX, NPCBOX_nFrameBY;
extern SCROLLTEXT NPCBOX_scrollText;
void NPCBOX_Initialize(void);
void NPCBOX_Destroy(void);
int  NPCBOX_Create(const char *szName);
void NPCBOX_DrawChar(CHAR *pChar);
void NPCBOX_DrawName(void);

/* ---- UINpc ---------------------------------------------------------------------------- */
extern CHAR   *UINpc_pGameStateNpc; /* who is being talked to */
extern uint8_t UINpc_bFromNpcToNpcQuest;
extern int64_t UINpc_i32TaskListIndex; /* never read */
int  UINpc_InitNPC(void);
void UINpc_ExeNpcTask(const NPCTASK *pTask);
void UINpc_ExeCurrentNpcTask(void);
ControlObject *UINpc_CreateMainControl(ControlObject *pParent);
void UINpc_Enter(void);
void UINpc_Exit(void);
void UINpc_Terminate(void);
void UINpc_Process(void);
void UINpc_Draw(void);
void UINpc_DrawBackground(const ControlObject *pControl);
void UINpc_PressButtonEvent(void);
void UINpc_ReleaseButtonEvent(void);
void UINpc_InitGraph(void);
void UINpc_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl);
void UINpc_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos);
/* Resting and reviving (0: over) */
extern uint8_t UINpc_RESTSTATE_nFrame;
extern uint8_t UINpcRevive_bSave;
void    UINpcRest_Init(void);
void    UINpcRest_DrawRest(void);
int64_t UINpcRest_ProcessRest(void);
void    UINpcRest_Rest_Confirm(void);
void    UINpcRest_NoMoney_Confirm(void);
void    UINpcRevive_EnterRevive(void);
int64_t UINpcRevive_ProcessRevive(void);
void    UINpcRevive_DrawRevive(void);
void    UINpcRevive_Revive_Confirm(void);
void    UINpcRevive_NoTargetConfirm(void);
void    UINpcRevive_NoMoney_Confirm(void);

/* ---- UINpcQuest ------------------------------------------------------------------------- */
ControlObject *UINpcQuest_CreateMainControl(ControlObject *pParent);
void UINpcQuest_Enter(void);
void UINpcQuest_Exit(void);
void UINpcQuest_Process(void);
void UINpcQuest_Draw(void);
void UINpcQuest_PressButtonEvent(void);
void UINpcQuest_ReleaseButtonEvent(void);
int  UINpcQuest_MakeText(void);
void UINpcQuest_MakeTextBeginPopup(int nQuestID); /* "... accepted" */
void UINpcQuest_MakeTextEndPopup(int nQuestID);   /* "... completed" and the reward */

/* ---- UIChoice ------------------------------------------------------------------------------ */
#define UICHOICE_ITEM_MAX 6
extern int16_t UICHOICE_nID;         /* CHOICEBASE row, -1 none */
extern int8_t  UICHOICE_nFocusIndex; /* the answer */
extern uint8_t UICHOICE_nItemCount;
extern const char *UICHOICE_pMainText;
extern const char *UICHOICE_pItemText[UICHOICE_ITEM_MAX];
void UIChoice_PrepareRefresh(void); /* the choice survives closing the window */
void UIChoice_Init(void);
void UIChoice_Exit(void);
void UIChoice_CreateControl(ControlObject *pParent);
void UIChoice_Terminate(void);
void UIChoice_Process(void);
void UIChoice_Draw(void);
void UIChoice_PressButtonEvent(void);
void UIChoice_ReleaseButtonEvent(void);
void UIChoice_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl);
void UIChoice_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos);

#ifdef __cplusplus
}
#endif
#endif
