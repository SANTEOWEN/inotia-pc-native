/* char_extern.h - functions and globals src/game/char uses whose owners have
 * no header yet. char_fallback.c holds a stand-in for each; CMake drops it as
 * soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_CHAR_EXTERN_H
#define INOTIA_GAME_CHAR_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h"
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

/* ---- quests and events ------------------------------------------------------------ */
extern int16_t  EVTSYSTEM_nObjectType; /* who the event is about */
extern int16_t  EVTSYSTEM_nObjectID;
int   EVTSYSTEM_GetEventState(int nEvent);
CHAR *EVTSYSTEM_FindCharacter(int nType, int nID);
int   EVTSYSTEM_DoCheckAllEvent(int nWhen);
int   QUESTSYSTEM_IsReadyToBegin(int nQuestID);
void  QUESTSYSTEM_OnEvent(int nEvent, int nID, int nCount); /* 0 item, 1 monster killed */
int   EVTSYSTEM_GetTalkEvent(int nNPCID); /* -1 none */
int   QUESTSYSTEM_GetUseItemCompleteIndex(int nIndex, int nNPCID); /* -1 none */
int   QUESTSYSTEM_ExceptionalQuestByItem(int nItemID); /* the quest that using a seal fulfils */
void  NPCBOX_Initialize(void);
extern CHAR *EVTSYSTEM_pObject; /* who an event of time 5 (life gets low) is about */
int   QUESTSYSTEM_CheckQuestObjectChange(CHAR *pChar); /* 1: it turns into somebody else */
extern int   EVTSYSTEM_nState;
extern CHAR *EVTSYSTEM_pFocusChar; /* the view follows it during an event */
int   EVTSYSTEM_DoCheckLocationEvent(int nWhen); /* EVTINFOBASE row, -1 none */
void  EVTSYSTEM_SetEventAreaOff(int nEvent, int nMapID);
extern uint8_t *QUESTSYSTEM_pState; /* per QUESTINFOBASE row: 0 not begun, 1 going on, 2 ready to end */
/* nType 2 over a character, 4 name of the NPC next to the hero */
int   INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
                           int nParam7, void *pChar);

int  NPCSYSTEM_CheckFunctionDisplay(int nNPCID); /* 0: show the menu, 1: run its only task, more: nothing */
int  UINpc_InitNPC(void);
void UINpc_ExeCurrentNpcTask(void);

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

/* ---- tutorial ------------------------------------------------------------------------ */
extern uint8_t t_barricadecheck;
extern uint8_t t_barricadesaveinfo;
void TutorialDelstate(int64_t nState);
extern uint8_t t_levelupsaveinfo; /* the tutorial about new levels is done */
extern uint8_t tutorialdraw;
extern int64_t tutorialstate;
void Tutorialaddstate(void);
int64_t Tutorialgetstate(void); /* takes the next lesson off the list; 99 none */
extern uint8_t tutorialpotion; /* the lesson about potions */
extern uint8_t tutorialhpotioncheck;
extern uint8_t t_hpsaveinfo; /* and it is done */
extern uint8_t t_inappmarketinfo;
extern uint8_t t_inappmarketcheck;
extern uint8_t t_dealersaveinfo;

/* ---- achievements ------------------------------------------------------------------- */
void UnlockAchievement(const char *szID);
void AchievementOnKillEnemy(CHAR *pChar);

#ifdef __cplusplus
}
#endif
#endif
