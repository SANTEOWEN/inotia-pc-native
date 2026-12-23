/* char_extern.h - functions and globals src/game/char uses whose owners have
 * no header yet. char_fallback.c holds a stand-in for each; CMake drops it as
 * soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_CHAR_EXTERN_H
#define INOTIA_GAME_CHAR_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h"
#include "game/event/event.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/tutorial.h"
#include "game/item/acttrans.h"
#include "game/item/item.h"
#include "game/ui/ui.h"
#include "platform/cs/cs_extern.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- saved games (the menu lane) ---------------------------------------------- */
extern uint8_t GAMEINFO_nActiveSlot;
int   SAVE_IsSaveLocation(void);

/* ---- monsters ------------------------------------------------------------------- */
int  MONSYSTEM_GetMoney(CHAR *pChar);
int  GENSYSTEM_Add(int nType, int nMonster, int x, int y, int nInterval);
void GENSYSTEM_Reset(int nType, void *pObject); /* 0: a CHAR has died, 1: an ITEM was taken */

/* ---- quests, events, NPCs, tutorial: game/event/ ------------------------------------- */
/* nType 2 over a character, 4 name of the NPC next to the hero */
int   INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
                           int nParam7, void *pChar);

/* ---- the screen -------------------------------------------------------------------- */
extern int     GAMESTATE_nState;
extern int     GAMEPLAY_nFillTrans; /* percent; 100: no veil */
extern int     GAMEPLAY_nFillColor;
void UIPlay_NextMap(void); /* the small map: next size */
void UIPlay_CallInAppShopProc(void);
extern unsigned char UIPlayPorting_bDrawFlag;
void GAMESTATE_SetState(int nState);
extern SCROLLTEXT SCROLLTEXT_Target; /* name of the active player's target */
void SCROLLTEXT_SetTarget(CHAR *pTarget);

/* ---- achievements ------------------------------------------------------------------- */
void UnlockAchievement(const char *szID);
void AchievementOnKillEnemy(CHAR *pChar);

#ifdef __cplusplus
}
#endif
#endif
