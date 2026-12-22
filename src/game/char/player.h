/* player.h - PLAYER (the character the player steers, the shortcut bar),
 * PARTY (up to three characters) and STATUSDICE (rolling a character's stats). */
#ifndef INOTIA_GAME_CHAR_PLAYER_H
#define INOTIA_GAME_CHAR_PLAYER_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 16 bytes */
typedef struct PLAYERSHORTCUT {
    uint8_t  nType;  /* +0 CHAR_SHORTCUT_* */
    uint8_t  unk_1;  /* +1 1 */
    uint16_t nID;    /* +4 */
    uint16_t nIcon;  /* +6 */
    union {
        ACT    *pAct;   /* +8 CHAR_SHORTCUT_ACT */
        int64_t nCount; /* CHAR_SHORTCUT_ITEM: how many are left */
    } u;
} PLAYERSHORTCUT;

extern CHAR          *PLAYER_pMainPlayer;   /* the hero */
extern CHAR          *PLAYER_pActivePlayer; /* the steered member of the party */
extern CHAR          *PLAYER_pGazeTarget;
extern CHAR          *PLAYER_pNearNPC;
extern CHAR          *PLAYER_pShortcutPlayer; /* whose skills the bar shows */
extern PLAYERSHORTCUT PLAYER_ShortcutBar[CHAR_SHORTCUT_COUNT];
extern uint8_t        PLAYER_nShortcutIndex; /* first one shown, 0 or 6 */
extern uint8_t        PLAYER_nHate;
extern uint8_t        PLAYER_nHateWaitFrame;
extern uint8_t        PLAYER_nDamageCount;

void PLAYER_Initialize(void);
int  PLAYER_SetMainPlayer(CHAR *pChar);
int  PLAYER_DoCheckNearNPC(void);
int  PLAYER_SetActivePlayer(CHAR *pChar);
void PLAYER_MakeShortcut(CHAR *pChar);
void PLAYER_InitializeShortcut(void);
int  PLAYER_PutShortcut(CHAR *pChar, int nIndex, int nType, int nID);
void PLAYER_UpdateShortcut(int nItemID);
void PLAYER_ScrollShortcut(void);
int  PLAYER_FindShortcut(int nType, int nID); /* -1 none */
int  PLAYER_AddShortcut(CHAR *pChar, int nType, int nID);
void PLAYER_RemoveShortcut(CHAR *pChar, int nIndex);
void PLAYER_RemoveShortcutAll(CHAR *pChar, int nType, int nID);
void PLAYER_RemoveShortcutType(CHAR *pChar, int nType);
void PLAYER_InitializeHate(void);
void PLAYER_AddHate(void);
void PLAYER_ProcessHate(void);
int  PLAYER_IsHateOn(void);

#define PARTY_MAX 3
extern CHAR   *PARTY_pChar[PARTY_MAX];
extern uint8_t PARTY_nSize; /* 0 = count again */
extern int8_t  PARTY_nMenuIndex;
extern int16_t PARTY_nWipeoutX;
extern int16_t PARTY_nWipeoutY;

void  PARTY_Initialize(void);
CHAR *PARTY_GetMember(int nIndex);
int   PARTY_GetSize(void);
int   PARTY_SetMember(int nIndex, CHAR *pChar);
int   PARTY_AddMember(int nIndex, CHAR *pChar);
int   PARTY_Include(CHAR *pChar);
int   PARTY_Exclude(CHAR *pChar, int bForce);
int   PARTY_SetActivePlayer(int nIndex);
int   PARTY_IncludeEvent(CHAR *pChar);
int   PARTY_ExcludeEvent(CHAR *pChar);
void  PARTY_AddHPAsRate(int nPercent, int nEffectID);
void  PARTY_AddMPAsRate(int nPercent, int nEffectID);
int   PARTY_AddHPMPAsRate(int nHPPercent, int nMPPercent, int nEffectID);
int   PARTY_AddHPMP(int nHP, int nMP, int nEffectID);
void  PARTY_Swap(int nIndex1, int nIndex2);
int   PARTY_IsVisible(void);
int   PARTY_GetDeadCount(void);
int   PARTY_GetReviveCost(void);
int   PARTY_IsWipeout(void);
int   PARTY_GetItemChance(void);
int   PARTY_SetPrevActivePlayer(void);
int   PARTY_SetNextActivePlayer(void);
int   PARTY_SetNextActivePlayerAnyway(void);
CHAR *PARTY_FindMember(const CHAR *pChar, int *pnIndex);
int   PARTY_GetIndexAsMercenarySlot(int nSlot); /* -1 none */
void  PARTY_Follow(void);
void  PARTY_SetNextMenuIndex(int nStep);
void  PARTY_SetDefaultMenuIndex(void);
void  PARTY_SetMenuIndex(int nIndex);
CHAR *PARTY_GetMenuCharacter(void);
void  PARTY_DrawNumber(int x, int y, int nNumber);
int   PARTY_GetRestCost(void);
void  PARTY_MoveBack(void);
void  PARTY_DrawMember(int x, int y, int nIndex);
int   PARTY_GetAlivePartySize(void);
void  PARTY_ApplyRest(void);
int   PARTY_IsCombatAll(void);

extern uint8_t STATUSDICE_nType;
extern int8_t  STATUSDICE_nInfo;
extern int8_t  STATUSDICE_nStatus[CHAR_STAT_COUNT]; /* the result of the last roll */
int   STATUSDICE_GetItemID(void);
void  STATUSDICE_Apply(CHAR *pChar);
int   STATUSDICE_Roll(int nType, int nClass);
int   STATUSDICE_RollRevision(int nParam1, int nClass, int bParam3);
int   STATUSDICE_RollForMercenary(int nParam1, int nClass, int bParam3);

#ifdef __cplusplus
}
#endif
#endif
