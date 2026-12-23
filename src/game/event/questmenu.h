/* questmenu.h - UIQuestMenu/UIQM: the tab of the game menu with the quests of
 * the player, and UIRollDice, the window that rolls new stats. */
#ifndef INOTIA_GAME_EVENT_QUESTMENU_H
#define INOTIA_GAME_EVENT_QUESTMENU_H

#include <stdint.h>

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- UIQuestMenu ------------------------------------------------------------------ */
#define UIQUESTMENU_MAIN_MAX 5
#define UIQUESTMENU_SUB_MAX  20
enum { /* UIQuestMenu_ui8State (names invented) */
    UIQUESTMENU_LIST   = 0,
    UIQUESTMENU_DETAIL = 1 /* the text of a group is shown */
};
extern int64_t UIQuestMenu_nMainListSize;
extern int64_t UIQuestMenu_pMainList[UIQUESTMENU_MAIN_MAX]; /* QUESTGROUPBASE rows */
extern int64_t UIQuestMenu_nSubListSize;
extern int64_t UIQuestMenu_pSubList[UIQUESTMENU_SUB_MAX];
extern uint8_t UIQuestMenu_ui8State;

void    UIQuestMenu_InitGroupList(void);
int     UIQuestMenu_IsGroupListOn(int64_t nGroup); /* one of its quests has begun */
void    UIQuestMenu_AddGroupList(int64_t nGroup);
void    UIQuestMenu_MakeGroupList(void);
int64_t UIQuestMenu_GetQuestGroupIndex(int64_t nIndex);
void    UIQuestMenu_SetState(int nState);
void    UIQuestMenu_SetMenuButtonOn(int bOn);
void    UIQuestMenu_CreateMainControl(ControlObject *pParent);
void    UIQuestMenu_UpdateListControl(void);
void    UIQuestMenu_Enter(void);
void    UIQuestMenu_Process(void);
void    UIQuestMenu_Draw(void);
void    UIQM_Terminate(void);
void    UIQM_PressButtonEvent(void);
void    UIQM_ReleaseButtonEvent(void);
void    UIQM_AdjustScrollPosition(CONTROLSCROLL *pScroll, const ControlObject *pControl);
void    UIQM_InitGraph(void);
void    UIQM_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos);

/* ---- UIRollDice ------------------------------------------------------------------------ */
extern ControlObject *UIRollDice_Buttons[3]; /* roll, apply, cancel */
ControlObject *UIRollDice_CreateBaseControl(ControlObject *pParent);
void UIRollDice_Create(void); /* shows it */
void UIRollDice_Free(intptr_t nParam); /* hides it */
int  UIRollDice_IsOn(void);
void UIRollDice_Draw(void);

#ifdef __cplusplus
}
#endif
#endif
