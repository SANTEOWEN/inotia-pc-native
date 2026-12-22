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

/* ACTDATABASE nFlags */
enum {
    ACT_FLAG_ATTACK  = 0x01, /* default attack */
    ACT_FLAG_SKILL   = 0x02, /* goes into the shortcut bar, has a cool time */
    ACT_FLAG_PASSIVE = 0x04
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
