/* spool.h - SPOOL_* (fixed-size node pool with a used-bit map) and SGRP_*
 * (per-pack table mapping a pack entry to its pool node), the caches behind
 * SNASYS. */
#ifndef INOTIA_GAME_CORE_SPOOL_H
#define INOTIA_GAME_CORE_SPOOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPOOL_INVALID_INDEX 0xffff /* SPOOL_AllocateIndex: pool full */

typedef void (*SPOOL_NodeProc)(void *pNode);
/* Stores a typed destroy/initialize function (e.g. SPR_Destroy) in a pool. */
#define SPOOL_PROC(proc) ((SPOOL_NodeProc)(void (*)(void))(proc))

/* 40 bytes in the original. */
typedef struct SPOOL {
    uint8_t       *pNodes;     /* nCount * nNodeSize bytes */
    uint8_t       *pUsed;      /* one bit per node, LSB first */
    uint16_t       nCount;
    uint16_t       nNodeSize;
    uint16_t       nFreeCount;
    SPOOL_NodeProc procDestroy; /* called on every used node that is freed */
    SPOOL_NodeProc procInitialize; /* called on every node handed out */
} SPOOL;

/* 16 bytes. Pack entries [nBase, nBase+nCount) of one category; pIndex[i] is
 * the pool node holding entry nBase+i, or -1. */
typedef struct SGRP {
    uint16_t nCount;
    uint16_t nBase;
    int16_t *pIndex;
} SGRP;

void *SPOOL_AccessNode(SPOOL *pPool, int nIndex);
void  SPOOL_DestroyNode(SPOOL *pPool, void *pNode);
void  SPOOL_InitializeNode(SPOOL *pPool, void *pNode);
void  SPOOL_Initialize(SPOOL *pPool);
int   SPOOL_Create(SPOOL *pPool, int nCount, int nNodeSize);
void  SPOOL_Destroy(SPOOL *pPool);
void  SPOOL_FreeIndex(SPOOL *pPool, int nIndex);
int   SPOOL_AllocateIndex(SPOOL *pPool);
void  SPOOL_SetUsedOn(SPOOL *pPool, int nIndex);
void  SPOOL_SetUsedOff(SPOOL *pPool, int nIndex);
void  SPOOL_FreeAll(SPOOL *pPool);

int  SGRP_GetPoolIndex(const SGRP *pGroup, int nEntry);
void SGRP_Initialize(SGRP *pGroup);
int  SGRP_Create(SGRP *pGroup);
void SGRP_Destroy(SGRP *pGroup);
void SGRP_SetEmptyAll(SGRP *pGroup);
int  SGRP_SetEmptyByValue(SGRP *pGroup, int nPoolIndex);

#ifdef __cplusplus
}
#endif
#endif
