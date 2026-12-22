/* char_extern.h - functions and globals src/game/char uses whose owners have
 * no header yet. char_fallback.c holds a stand-in for each; CMake drops it as
 * soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_CHAR_EXTERN_H
#define INOTIA_GAME_CHAR_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h"
#include "game/item/item.h"
#include "game/ui/ui.h"
#include "platform/cs/cs_extern.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- items (the item lane; prototypes as in its item.h) --------------------- */
ITEM *ITEMSYSTEM_CreateItem(int nItemID);
ITEM *ITEMSYSTEM_CreatePerfectItem(int nItemID);
ITEM *ITEMSYSTEM_MakeMoney(int64_t nMoney);
ITEM *ITEMSYSTEM_MakeItem(int nDropInfo, int nKind, int nLevel);
ITEM *ITEMSYSTEM_MakeEquip(int nLevel, int nGrade, int nKind);
ITEM *ITEMSYSTEM_MakeUnique(int nLevel);
ITEM *ITEMSYSTEM_MakeEpic(int nLevel);
ITEM *ITEMSYSTEM_MakeFixedItem(int nMonsterID);
CHAR *ITEMSYSTEM_MakeMonster(int nLevel);
void  ITEMSYSTEM_ApplySocket(ITEM *pItem);
int   ITEMSYSTEM_FindInRecover(int nItemID);
int   ITEMSYSTEM_FindInBuff(int nItemID);
void  ITEMPOOL_Free(ITEM *pItem);
int   ITEM_GetDamage(const ITEM *pItem);
int   ITEM_GetMagicDamage(const ITEM *pItem);
int   ITEM_GetDefense(const ITEM *pItem);
int   ITEM_GetAttackFrame(const ITEM *pItem);
int   ITEM_GetOptionValue(const ITEM *pItem, const ITEMOPT *pOption);
int   ITEM_GetEquipLevel(const ITEM *pItem);
int   ITEM_IsRealBroken(const ITEM *pItem);
int   ITEM_IsRealEquip(const ITEM *pItem);
int   INVEN_GetItemCount(int nItemID);
ITEM *INVEN_FindItem(int nItemID);
int   INVEN_SaveItem(ITEM *pItem);
int   INVEN_RemoveItem(ITEM *pItem);
void  INVEN_ConsumeItem(ITEM *pItem);
void  INVEN_RemoveItemData(int nItemID, int nCount);
int   MAPITEMSYSTEM_Add(ITEM *pItem, int x, int y);
void  MAPITEMSYSTEM_AddDrop(void *pUnused, int x, int y, int nItemX, int nItemY, int nAnimation,
                            ITEM *pItem);

/* ---- saved games (the menu lane) ---------------------------------------------- */
extern uint8_t GAMEINFO_nActiveSlot;
CHAR *SAVE_LoadCharacterEx(int nSaveSlot, int nMercenarySlot);
int   SAVE_IsSaveLocation(void);

/* ---- monsters ------------------------------------------------------------------- */
int  MONSYSTEM_GetMoney(CHAR *pChar);
int  GENSYSTEM_Add(int nType, int nMonster, int x, int y, int nInterval);
void GENSYSTEM_Reset(int nType, CHAR *pChar);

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
void  NPCBOX_Initialize(void);
extern int   EVTSYSTEM_nState;
extern CHAR *EVTSYSTEM_pFocusChar; /* the view follows it during an event */
int   EVTSYSTEM_DoCheckLocationEvent(int nWhen); /* EVTINFOBASE row, -1 none */
void  EVTSYSTEM_SetEventAreaOff(int nEvent, int nMapID);
extern uint8_t *QUESTSYSTEM_pState; /* per QUESTINFOBASE row: 0 not begun, 1 going on, 2 ready to end */
/* nType 2 over a character, 4 name of the NPC next to the hero */
int   INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
                           int nParam7, void *pChar);

/* ---- projectiles -------------------------------------------------------------------- */
void ACTTRANSSYSTEM_Create(void);
void ACTTRANSSYSTEM_Destroy(void);

/* ---- the screen -------------------------------------------------------------------- */
extern int     GAMESTATE_nState;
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

/* ---- achievements ------------------------------------------------------------------- */
void UnlockAchievement(const char *szID);
void AchievementOnKillEnemy(CHAR *pChar);

#ifdef __cplusplus
}
#endif
#endif
