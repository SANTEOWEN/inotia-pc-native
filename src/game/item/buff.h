/* buff.h - BUFF: a timed effect on a character (a row of BUFFDATABASE), kept in
 * a list at CHAR +0x248; and the pool the nodes come from. */
#ifndef INOTIA_GAME_ITEM_BUFF_H
#define INOTIA_GAME_ITEM_BUFF_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

typedef struct BUFF { /* 0x28 bytes */
    uint16_t     nBuffID;   /* +0 BUFFDATABASE id */
    uint16_t     nDuration; /* +2 frames left */
    uint16_t     unk_4;     /* +4 0 at the start (CHAR_CreateBuff); counts in CHAR_Process */
    uint8_t      unk_6[2];
    int          nParam;    /* +8 act id * 100 + level, see BUFFSYSTEM_GetBuffParam */
    uint8_t      nStack;    /* +0xc times it was renewed, up to BUFFDATABASE nType bits 2-7 */
    uint8_t      unk_d[3];
    struct CHAR *pCaster;   /* +0x10 */
    int64_t      unk_18;    /* +0x18 cleared by BUFF_Initialize */
    struct BUFF *pNext;     /* +0x20 */
} BUFF;

#if UINTPTR_MAX > 0xffffffffu
static_assert(sizeof(BUFF) == 0x28 && offsetof(BUFF, nParam) == 8, "BUFF");
static_assert(offsetof(BUFF, pCaster) == 0x10 && offsetof(BUFF, pNext) == 0x20, "BUFF pointers");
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
