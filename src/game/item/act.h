/* act.h - ACT: an action (skill) a character knows, a row of ACTDATABASE with
 * its level, kept in a list at CHAR +0x2a0; and the pool the nodes come from. */
#ifndef INOTIA_GAME_ITEM_ACT_H
#define INOTIA_GAME_ITEM_ACT_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

typedef struct ACT { /* 0x20 bytes */
    uint16_t    nActID;           /* +0 ACTDATABASE id */
    uint8_t     nLevel;           /* +2 */
    uint8_t     unk_3;
    int16_t     nAnimationDefine; /* +4 ANIMATIONDEFINEBASE id, -1 none, -2 not looked up */
    int8_t      nFrameCount;      /* +6 of that animation, -2 not looked up */
    uint8_t     unk_7;            /* +7 1 at the start */
    uint16_t    unk_8;            /* +8 0 at the start */
    uint8_t     unk_a[6];
    int64_t     nNextTime;        /* +0x10 when it can be used again (CHAR_SetActionNextTime) */
    struct ACT *pNext;            /* +0x18 */
} ACT;

#if UINTPTR_MAX > 0xffffffffu
static_assert(sizeof(ACT) == 0x20 && offsetof(ACT, nAnimationDefine) == 4, "ACT");
static_assert(offsetof(ACT, nNextTime) == 0x10 && offsetof(ACT, pNext) == 0x18, "ACT list");
#endif

#define ACTPOOL_SIZE 512

extern ACT *ACTPOOL_pPool;
extern ACT *ACTPOOL_pListPool; /* free nodes */

int  ACT_GetAnimationID(const ACT *pAct);
int  ACT_GetMana(const struct CHAR *pChar, int nActID, int nLevel);
void ACT_Initialize(ACT *pAct);
void ACT_Destroy(ACT *pAct);
const ACTUNITBASE_Record *ACTDATA_GetActUnit(const ACTDATABASE_Record *pData, int nUnit);
/* pPrev: the node before pAct, NULL when it is the head. Returns the node after it. */
ACT *ACTLIST_RemoveNode(ACT **ppList, ACT *pPrev, ACT *pAct);
void ACTPOOL_AddHead(ACT **ppList, ACT *pAct);
void ACTPOOL_AddTail(ACT **ppList, ACT *pAct);
ACT *ACTPOOL_PopHead(ACT **ppList);
void ACTPOOL_Free(ACT *pAct);
void ACTPOOL_Initialize(void);
void ACTPOOL_Create(void);
void ACTPOOL_Destroy(void);
ACT *ACTPOOL_Allocate(void);
void ACTPOOL_FreeList(ACT *pList);
/* The four arguments of a skill formula; 0 when nLevel is below 1 or the act has
 * no training row. */
int  ACTSYSTEM_GetSkillParam(const struct CHAR *pChar, int nActID, int nLevel, int anParam[4]);
void ACTSYSTEM_Create(void);
void ACTSYSTEM_Destroy(void);
ACT *ACTSYSTEM_CreateAction(int nActID);
int  ACTSYSTEM_FindDescID(int nActID);                 /* SKILLDESCBASE row or -1 */
int  ACTSYSTEM_FindTrainID(int nClass, int nPosition); /* SKILLTRAINBASE row or -1 */
int  ACTSYSTEM_FindBuffID(int nActID);                 /* BUFFDATABASE id or -1 */

#ifdef __cplusplus
}
#endif
#endif
