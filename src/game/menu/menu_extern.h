/* menu_extern.h - functions and globals the menu and the save files use whose
 * owners have no header yet. menu_fallback.c holds a stand-in for each; CMake
 * drops a stand-in as soon as another source file defines the symbol. Do not
 * include it together with core_extern.h, which still has its own view of CHAR. */
#ifndef INOTIA_GAME_MENU_EXTERN_H
#define INOTIA_GAME_MENU_EXTERN_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/char_extern.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/item/act.h"
#include "game/item/acttrans.h"
#include "game/item/buff.h"
#include "game/item/item.h"
#include "game/item/mixsystem.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/notifier.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ControlObject;

/* ---- the running game ------------------------------------------------------ */
extern int64_t GAMEINFO_nConnectCount;
extern int64_t GAMEINFO_nCreateTime;

/* ---- quests, events, recipes, map state ----------------------------------------- */
#define MAPTRASHSYSTEM_COUNT 256
extern uint8_t *MAPTRASHSYSTEM_pTrash; /* MAPTRASHSYSTEM_COUNT entries of 8 bytes */
void MAPTRASHSYSTEM_Initialize(void);

void MAP_LoadDeadMercenary(void);

/* ---- the rest of what GAME_Initialize resets --------------------------------------- */
void ASSYSTEM_Initialize(void);
void GENSYSTEM_Initialize(void);
void GOBJPOOL_Initialize(void);
void WEATHERSYSTEM_Initialize(void);
void WEATHERSYSTEM_Draw(void);
void WEATHERSYSTEM_Create(void);
void WEATHERSYSTEM_Destroy(void);
void GOBJSYSTEM_RemoveAll(void);
void INSTANTEFFECT_RemoveAll(void);
void INSTANTMSGSYSTEM_Unload(void);
void DEALSYSTEM_Initialize(void);

/* ---- the running game (state_game.c) ------------------------------------------------ */
extern int64_t  GENSYSTEM_nCheckTime;
void DEALSYSTEM_UnloadAll(void);
void GENSYSTEM_Process(void);
void GOBJSYSTEM_Process(void);
void INSTANTMSGSYSTEM_Process(void);
void INSTANTMSGSYSTEM_Draw(void);
void MAP_ApplySkillEffect(void);
void MAP_ProcessSkillEffect(void);
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex);
int  UIGameMenu_GetShortcutMenuIndex(int64_t nCode);
int64_t UIGameMenu_OpenFromPlay(int64_t nMenu); /* 0: nothing opened */
void UIPlay_Create(int bVirtualKey);
void UIPlay_Init(void);
void UIPlay_Draw(void);
int64_t UIPlay_CallMenu(struct ControlObject *pControl);
void UIPlayPorting_Draw(void);
void UIPortrait_UnloadEvent(void);
void WEATHERSYSTEM_Process(void);

/* ---- the tutorial --------------------------------------------------------------------- */
void T_Mainplayerset(void);

#ifdef __cplusplus
}
#endif
#endif
