/* act.h - the pool of ACT nodes (char.h: actions and skills a character knows)
 * and what ACTDATABASE says about them. */
#ifndef INOTIA_GAME_ITEM_ACT_H
#define INOTIA_GAME_ITEM_ACT_H

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h" /* ACT */
#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ACTPOOL_SIZE 1024 /* PORT: 512 in the original, whose list of the slots loads 12 characters, not 18 */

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
/* PORT: a formula of nActID with those arguments; levels above the original 4 or 3 add half of
 * the damage, and what they add to the rest is not rounded away */
int  ACTSYSTEM_CalculateSkill(const struct CHAR *pChar, int nActID, const char *szExpr, int anParam[4]);
int  ACTSYSTEM_CalculateSkillScaled(const struct CHAR *pChar, int nActID, const char *szExpr, int anParam[4],
                                    int nScale);
/* PORT: writes such a value for a description, as snprintf */
int  ACTSYSTEM_FormatSkill(char *szOut, size_t nSize, const char *szFormat, const struct CHAR *pChar, int nActID,
                           const char *szExpr, int anParam[4], int bPermille);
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
