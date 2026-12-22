/* buff.h - the pool of BUFF nodes (char.h: timed effects on a character) and
 * what BUFFDATABASE says about them. BUFF.nLevel is act id * 100 + level. */
#ifndef INOTIA_GAME_ITEM_BUFF_H
#define INOTIA_GAME_ITEM_BUFF_H

#include <stdint.h>

#include "game/char/char.h" /* BUFF */
#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BUFFPOOL_SIZE 200

extern BUFF *BUFFPOOL_pPool;
extern BUFF *BUFFPOOL_pListPool; /* free nodes */

void  BUFF_Initialize(BUFF *pBuff);
void  BUFF_Destroy(BUFF *pBuff);
void  BUFFPOOL_AddHead(BUFF **ppList, BUFF *pBuff);
BUFF *BUFFPOOL_PopHead(BUFF **ppList);
/* pPrev: the node before pBuff, NULL when it is the head. Returns the node after it. */
BUFF *BUFFPOOL_RemoveNode(BUFF **ppList, BUFF *pPrev, BUFF *pBuff);
void  BUFFPOOL_Free(BUFF *pBuff);
void  BUFFPOOL_Initialize(void);
void  BUFFPOOL_Create(void);
void  BUFFPOOL_Destroy(void);
BUFF *BUFFPOOL_Allocate(void);
void  BUFFPOOL_FreeList(BUFF *pList);
/* The four arguments of a buff formula: act id, level, 200, 10 */
int   BUFFSYSTEM_GetBuffParam(int nParam, int anParam[4]);
void  BUFFSYSTEM_Create(void);
void  BUFFSYSTEM_Destroy(void);
int   BUFFUNIT_GetValue(const BUFFUNITBASE_Record *pUnit, int nParam);

#ifdef __cplusplus
}
#endif
#endif
