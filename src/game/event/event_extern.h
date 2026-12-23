/* event_extern.h - foreign functions and globals src/game/event uses whose
 * owners have no header yet. event_fallback.c holds a stand-in for each; CMake
 * drops it as soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_EVENT_EXTERN_H
#define INOTIA_GAME_EVENT_EXTERN_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the map (lane M) ----------------------------------------------------------- */
int  MAP_AddEventID(int nEvent, int nBX, int nBY, int nEX, int nEY); /* how many there are, -1: full */
int  MAP_GetEventID(int nCX, int nCY, int nWhen); /* -1: none */
void MAP_SetEventAreaOff(int nBX, int nBY, int nEX, int nEY); /* cells */
int  MAPTRASHSYSTEM_Add(int nMapID, int nKind, int nID);
int  MAPTRASHSYSTEM_Remove(int nMapID, int nKind, int nID);
int  MONSYSTEM_GetQuestItemDropRate(int nMonster, int nItemID); /* percent, 0: it has none */

/* ---- messages (lane N) ------------------------------------------------------------ */
extern int8_t INSTANTMSGSYSTEM_nTipCount;
void INSTANTSYSTEM_DestroyType(int nType);

/* ---- the frame of the game menu (lane N) ------------------------------------------- */
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent); /* the six tabs */
void UIGameMenu_InitBackButton(ControlObject *pButton);
void UIGameMenu_SetCurrentMenu(ControlObject *pGroup, int nMenu);
int64_t UIGameMenu_OpenByIndex(int64_t nMenu); /* 0: no such menu */
int  UIGameMenu_GetShortcutMenuIndex(int64_t nCode); /* or -1 */
void UIGameMenu_AddButtonToGroup(ControlObject *pGroup, ControlObject **ppButton,
                                 CONTROL_EXECUTEPROC fpExecute);
void UIGameMenu_ChangeNextMenu(void);
void UIGameMenu_ChangePrevMenu(void);
void UIEquip_RefreshItemArea(void);
void UIEquip_RestoreCurNode(void);

#ifdef __cplusplus
}
#endif
#endif
