/* act.h - ACT (learned actions) and BUFF (active buffs): their pools and
 * lists and the parameters of the skill formulas. The structures are in
 * char.h. The item lane owns the pools (game/item/act.h, buff.h): what
 * act_fallback.c and buff_fallback.c define is dropped once it has them. */
#ifndef INOTIA_GAME_CHAR_ACT_H
#define INOTIA_GAME_CHAR_ACT_H

#include "game/char/char.h"
#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ACT.nAnimation */
#define ACT_ANIMATION_NONE    (-1)
#define ACT_ANIMATION_UNKNOWN (-2)

/* ACTDATABASE rows every character has */
enum {
    ACT_STAND      = 0,
    ACT_STAND_TOWN = 1, /* weapon put away */
    ACT_WALK       = 2,
    ACT_WALK_TOWN  = 3,
    ACT_DIE        = 4
};

/* ACTDATABASE nType: whom it is for (also nType of CHAR_MakeTargetList) */
enum {
    ACT_TARGET_SELF   = 1,
    ACT_TARGET_ENEMY  = 2, /* the one it is started on */
    ACT_TARGET_AREA   = 3, /* everybody around a place */
    ACT_TARGET_HEAL   = 4, /* the weakest friend */
    ACT_TARGET_PARTY  = 5,
    ACT_TARGET_NEAR   = 6, /* the best enemy around */
    ACT_TARGET_AROUND = 7,
    ACT_TARGET_PICK   = 9, /* around an enemy that is chosen first */
    ACT_TARGET_SUMMON = 10, /* its own summoned monsters */
    ACT_TARGET_OTHERS = 12, /* the party without itself */
    ACT_TARGET_OWN    = 13  /* like 1 */
};
/* ACTDATABASE nTarget: what follows it */
enum {
    ACT_NEXT_SAME    = 0, /* fight on after a fight, else stand */
    ACT_NEXT_AGAIN   = 1,
    ACT_NEXT_STAND   = 2,
    ACT_NEXT_ATTACK  = 3
};
enum { /* more ACTDATABASE rows */
    ACT_COMBO2        = 6, /* second and third blow of the default attack */
    ACT_COMBO3        = 7,
    ACT_DOUBLE_ATTACK = 0x13,
    ACT_CHAIN_ATTACK  = 0x70, /* by the chance CHAR_ATTR_CHAIN_RATE */
    ACT_FALL          = 0x74  /* mercenaries die with it */
};

/* ACTDATABASE nFlags */
enum {
    ACT_FLAG_ATTACK  = 0x01, /* default attack */
    ACT_FLAG_SKILL   = 0x02, /* goes into the shortcut bar, has a cool time */
    ACT_FLAG_PASSIVE = 0x04
};

enum { /* BUFFDATABASE rows with a meaning in the code (names invented) */
    BUFF_FROZEN = 0x4e, /* CHAR_Process does nothing else; heals three times the level per tick */
    BUFF_DOOM   = 0x50, /* kills when it ends */
    BUFF_BOMB   = 0x55
};

/* ACTUNITBASE nType */
enum {
    ACTUNIT_BUFF = 2, /* gives the target the buff nBuffID */
    ACTUNIT_ATTR = 4, /* passive: changes the attribute nBuffID */
    ACTUNIT_STAT = 14 /* passive: changes the stat nBuffID */
};

#define ACTPOOL_COUNT  512
#define BUFFPOOL_COUNT 200

extern ACT  *ACTPOOL_pPool;
extern ACT  *ACTPOOL_pListPool;
extern BUFF *BUFFPOOL_pPool;
extern BUFF *BUFFPOOL_pListPool;

int   ACT_GetAnimationID(const ACT *pAct);
int   ACT_GetMana(const CHAR *pChar, int nActID, int nLevel);
void  ACT_Initialize(ACT *pAct);
void  ACT_Destroy(ACT *pAct);
void  ACTPOOL_AddHead(ACT **ppList, ACT *pAct);
void  ACTPOOL_AddTail(ACT **ppList, ACT *pAct);
ACT  *ACTPOOL_PopHead(ACT **ppList);
void  ACTPOOL_Free(ACT *pAct);
void  ACTPOOL_Initialize(void);
void  ACTPOOL_Create(void);
void  ACTPOOL_Destroy(void);
ACT  *ACTPOOL_Allocate(void);
void  ACTPOOL_FreeList(ACT *pList);
ACT  *ACTLIST_RemoveNode(ACT **ppList, ACT *pPrev, ACT *pAct); /* the one after it */
const ACTUNITBASE_Record *ACTDATA_GetActUnit(const ACTDATABASE_Record *pData, int nIndex);

/* Values of the variables a, b, c, d of a skill's formulas. */
int   ACTSYSTEM_GetSkillParam(const CHAR *pChar, int nActID, int nLevel, int aParam[4]);
void  ACTSYSTEM_Create(void);
void  ACTSYSTEM_Destroy(void);
ACT  *ACTSYSTEM_CreateAction(int nActID);
int   ACTSYSTEM_FindDescID(int nActID);              /* SKILLDESCBASE row, -1 none */
int   ACTSYSTEM_FindTrainID(int nClass, int nSlot); /* SKILLTRAINBASE row, -1 none */
int   ACTSYSTEM_FindBuffID(int nActID);

void  BUFF_Initialize(BUFF *pBuff);
void  BUFF_Destroy(BUFF *pBuff);
void  BUFFPOOL_AddHead(BUFF **ppList, BUFF *pBuff);
BUFF *BUFFPOOL_PopHead(BUFF **ppList);
BUFF *BUFFPOOL_RemoveNode(BUFF **ppList, BUFF *pPrev, BUFF *pBuff);
void  BUFFPOOL_Free(BUFF *pBuff);
void  BUFFPOOL_Initialize(void);
void  BUFFPOOL_Create(void);
void  BUFFPOOL_Destroy(void);
BUFF *BUFFPOOL_Allocate(void);
void  BUFFPOOL_FreeList(BUFF *pList);
int   BUFFSYSTEM_GetBuffParam(int nLevel, int aParam[4]);
void  BUFFSYSTEM_Create(void);
void  BUFFSYSTEM_Destroy(void);
int   BUFFUNIT_GetValue(const BUFFUNITBASE_Record *pUnit, int nLevel);

/* Reverse polish formula of memorytext_e; a letter is aValue[letter - 'a']. */
int   CAL_Calculate(const char *szExpr, const int *aValue, int nCount);

#ifdef __cplusplus
}
#endif
#endif
