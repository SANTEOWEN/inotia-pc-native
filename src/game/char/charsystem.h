/* charsystem.h - CHARSYSTEM (the character pool) and the small systems
 * around it: CHARLOCSYSTEM (NPCs moved by events), NAMEHIDESYSTEM (names shown
 * as "???"), HATESYSTEM (who is angry with whom), CHARSTATE pool, PATH pool
 * and the A* search. */
#ifndef INOTIA_GAME_CHAR_CHARSYSTEM_H
#define INOTIA_GAME_CHAR_CHARSYSTEM_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

extern CHAR   *CHARSYSTEM_pPool; /* CHARSYSTEM_POOL_SIZE entries */
extern int8_t  CHARSYSTEM_nHeroMercenarySlot;
extern char    CHARSYSTEM_pHeroName[CHAR_NAME_SIZE];

/* All entries of the pool in use (name invented). */
#define CHAR_FOR_EACH(pChar)                                                                   \
    for (CHAR *pChar = CHARSYSTEM_pPool; pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE; pChar++) \
        if (pChar->nState != CHAR_STATE_FREE)

void  CHARSYSTEM_Initialize(void);
void  CHARSYSTEM_Create(void);
void  CHARSYSTEM_Destroy(void);
void  CHARSYSTEM_ClearAll(void);
CHAR *CHARSYSTEM_Allocate(void);
void  CHARSYSTEM_Free(CHAR *pChar);
void  CHARSYSTEM_FreeAll(void);
CHAR *CHARSYSTEM_Find(int nType, int nID);          /* also in the party */
CHAR *CHARSYSTEM_FindCharacter(int nType, int nID); /* pool only */
CHAR *CHARSYSTEM_FindByLocation(int nX, int nY);
CHAR *CHARSYSTEM_FindAsMercenarySlot(int nSlot);
CHAR *CHARSYSTEM_FindSummon(CHAR *pSummoner);
CHAR *CHARSYSTEM_GetCharacterBlock(CHAR *pChar, int nX, int nY, int nTX, int nTY);
int   CHARSYSTEM_ApplyNPCInfo(CHAR *pChar);
CHAR *CHARSYSTEM_Produce(int nType, int nID); /* nID: class, monster or NPC */
CHAR *CHARSYSTEM_ProduceRandomBoss(void); /* never does */
int   CHARSYSTEM_GetMonsterLevel(int nMonsterID, int nMapID);
void  CHARSYSTEM_ForgetMeAsTarget(CHAR *pChar, int bEnemies); /* only by its enemies */
void  CHARSYSTEM_ForgetMe(CHAR *pChar);
void  CHARSYSTEM_Remove(CHAR *pChar);
void  CHARSYSTEM_RemoveByID(int nType, int nID);
CHAR *CHARSYSTEM_Change(CHAR *pChar, int nType, int nID);
void  CHARSYSTEM_Process(void);
void  CHARSYSTEM_ProcessAttributeRegen(void);
void  CHARSYSTEM_RemoveMap(void); /* everybody but the party */
void  CHARSYSTEM_InitializeMap(void);
int   CHARSYSTEM_Revive(CHAR *pChar, int nX, int nY, int nRate, int bEffect);
void  CHARSYSTEM_RemoveSummon(CHAR *pSummoner);
void  CHARSYSTEM_Die(CHAR *pChar);
void  CHARSYSTEM_DropItem(CHAR *pChar);
void  CHARSYSTEM_DropManaGem(CHAR *pChar, CHAR *pTarget, int nActID); /* what a blow knocks out of pTarget */
int   CHARSYSTEM_GetDefaultAttributeValue(int nType, int nAttr);
void  CHARSYSTEM_ResetAttributeAsParty(void);
void  CHARSYSTEM_RemoveAsSave(void);
void  CHARSYSTEM_ResetInfoState(void);
int   CHARSYSTEM_GetInfoStateFromQuest(int nNPCID, int nQuestID);
int   CHARSYSTEM_FindPortrait(int nType, int nID); /* PORTRAITBASE row, -1 none */
int   CHARSYSTEM_IsCombatWin(void);
int   CHARSYSTEM_GetSkillList(void);
void  CHARSYSTEM_LoadResource(CHAR *pChar);
void  CHARSYSTEM_LoadSimpleResource(CHAR *pChar, ACT *pAct);
void  CHARSYSTEM_LoadResourceAll(void);
void  CHARSYSTEM_UpdateTownAll(void);
void  CHARSYSTEM_RemoveEffectAll(void);
void  CHARSYSTEM_SetLifeAll(int nType, int nLife);

/* An NPC or monster that is not where its map file puts it. 10 bytes. */
typedef struct CHARLOC {
    uint8_t  nType;      /* +0 CHAR_TYPE_* */
    uint16_t nID;        /* +2 */
    uint16_t nMapID;     /* +4 */
    uint8_t  nX;         /* +6 cell */
    uint8_t  nY;         /* +7 */
    uint8_t  nDirection; /* +8 */
} CHARLOC;
#define CHARLOCSYSTEM_POOL_SIZE 256

extern CHARLOC *CHARLOCSYSTEM_pPool;
extern int16_t  CHARLOCSYSTEM_nCount;
void  CHARLOC_Initialize(CHARLOC *pLoc);
void  CHARLOC_Copy(const CHARLOC *pFrom, CHARLOC *pTo);
void  CHARLOCSYSTEM_Initialize(void);
void  CHARLOCSYSTEM_Create(void);
void  CHARLOCSYSTEM_Destroy(void);
int   CHARLOCSYSTEM_AllocateSlot(void);
void  CHARLOCSYSTEM_CopySlot(int nFrom, int nTo);
int   CHARLOCSYSTEM_RemoveSlot(int nSlot);
int   CHARLOCSYSTEM_Find(int nType, int nID);
int   CHARLOCSYSTEM_Add(int nType, int nID, int nMapID, int nX, int nY, int nDirection);
void  CHARLOCSYSTEM_Load(void); /* puts those of the current map on it */

typedef struct NAMEHIDE {
    uint16_t nType; /* CHAR_TYPE_* */
    uint16_t nID;
} NAMEHIDE;
#define NAMEHIDESYSTEM_POOL_SIZE 8
extern NAMEHIDE *NAMEHIDESYSTEM_pPool;
extern uint8_t   NAMEHIDESYSTEM_nCount;
void  NAMEHIDE_Initialize(NAMEHIDE *pHide);
void  NAMEHIDE_Copy(const NAMEHIDE *pFrom, NAMEHIDE *pTo);
void  NAMEHIDESYSTEM_Initialize(void);
void  NAMEHIDESYSTEM_Create(void);
void  NAMEHIDESYSTEM_Destroy(void);
int   NAMEHIDESYSTEM_AllocateSlot(void);
void  NAMEHIDESYSTEM_CopySlot(int nFrom, int nTo);
int   NAMEHIDESYSTEM_RemoveSlot(int nSlot);
int   NAMEHIDESYSTEM_Find(int nType, int nID); /* -1 none */
int   NAMEHIDESYSTEM_Add(int nType, int nID);

typedef struct HATE {
    CHAR    *pWho;    /* +0 the angry one */
    CHAR    *pTarget; /* +8 */
    int32_t  nHate;   /* +0x10 */
    uint64_t nTime;   /* +0x18 g_nGlobalCoolTimeCount of the last change */
} HATE;
#define HATESYSTEM_POOL_SIZE 64
extern HATE  *HATESYSTEM_pPool;
extern int8_t HATESYSTEM_nCount;
void  HATE_Initialize(HATE *pHate);
void  HATE_Copy(const HATE *pFrom, HATE *pTo);
int   HATESYSTEM_Create(void);
void  HATESYSTEM_Initialize(void);
void  HATESYSTEM_Destroy(void);
int   HATESYSTEM_GetOldestSlot(void);
int   HATESYSTEM_AllocateSlot(void);
int   HATESYSTEM_RemoveSlot(int nSlot);
int   HATESYSTEM_Find(const CHAR *pWho, const CHAR *pTarget);
void  HATESYSTEM_CopySlot(int nFrom, int nTo);
int   HATESYSTEM_Add(CHAR *pWho, CHAR *pTarget, int nHate);
void  HATESYSTEM_RemoveCharacter(const CHAR *pChar);
void  HATESYSTEM_RemoveWho(const CHAR *pWho);
void  HATESYSTEM_Process(void);
int   HATESYSTEM_GetMaxHateSlot(CHAR *pWho); /* -1 none */
void  HATESYSTEM_CalculateAll(CHAR *pTarget, int nOp, int nOperand);

#define CHARSTATEPOOL_COUNT 128
extern CHARSTATE *CHARSTATEPOOL_pPool;
extern CHARSTATE *CHARSTATEPOOL_pListPool;
void  CHARSTATE_Initialize(CHARSTATE *pState);
void  CHARSTATE_Destroy(CHARSTATE *pState);
void  CHARSTATELIST_AddHead(CHARSTATE **ppList, CHARSTATE *pState);
CHARSTATE *CHARSTATELIST_PopHead(CHARSTATE **ppList);
CHARSTATE *CHARSTATELIST_RemoveNode(CHARSTATE **ppList, CHARSTATE *pPrev, CHARSTATE *pState);
void  CHARSTATEPOOL_Free(CHARSTATE *pState);
void  CHARSTATEPOOL_Initialize(void);
void  CHARSTATEPOOL_Create(void);
void  CHARSTATEPOOL_Destroy(void);
CHARSTATE *CHARSTATEPOOL_Allocate(void);
void  CHARSTATEPOOL_FreeList(CHARSTATE *pList);
int   CHARSTATESYSTEM_IsNoActive(int nStateMask);

#define PATHPOOL_COUNT 256
extern PATH    *PATHPOOL_pPool;
extern PATH    *PATHPOOL_pListPool;
extern CHAR    *PATH_pExceptChar;     /* the one that wants to walk */
extern CHAR    *PATH_pExceptTarget;   /* does not block it */
extern uint8_t  PATH_bIgnoreCharacter;
extern uint8_t  PATH_bIgnoreParty;
struct ASNODE;
int   PATH_IsValid(int nX, int nY, int nTX, int nTY); /* one step, in 8-pixel units */
int   PATH_GetCost(const struct ASNODE *pFrom, const struct ASNODE *pTo);
void  PATH_Initialize(PATH *pPath);
void  PATH_Destroy(PATH *pPath);
void  PATHLIST_AddHead(PATH **ppList, PATH *pPath);
PATH *PATHLIST_PopHead(PATH **ppList);
void  PATHPOOL_Initialize(void);
void  PATHPOOL_Create(void);
void  PATHPOOL_Destroy(void);
PATH *PATHPOOL_Allocate(void);
void  PATHPOOL_Free(PATH *pPath);
void  PATHPOOL_FreeAll(void);
void  PATHPOOL_FreeList(PATH *pList);

#ifdef __cplusplus
}
#endif
#endif
