/* buff.c - BUFFPOOL_*, BUFFSYSTEM_*, BUFFUNIT_*: see buff.h. */
#include "game/item/buff.h"

#include <stddef.h>

#include "game/core/mem.h"
#include "game/sys/cal.h"

BUFF *BUFFPOOL_pPool;
BUFF *BUFFPOOL_pListPool;

/* 0x184cec size 144 */
int BUFFUNIT_GetValue(const BUFFUNITBASE_Record *pUnit, int nParam)
{
    int anParam[4];

    if (pUnit == NULL)
        return 0;
    BUFFSYSTEM_GetBuffParam(nParam, anParam);
    return CAL_CalculateText(pUnit->nValueExpr, anParam, 4);
}

/* 0x184d7c size 56 */
int BUFFSYSTEM_GetBuffParam(int nParam, int anParam[4])
{
    anParam[0] = nParam / 100;
    anParam[1] = nParam % 100;
    anParam[2] = 200;
    anParam[3] = 10;
    return 1;
}

/* 0x184db4 size 16 */
void BUFF_Initialize(BUFF *pBuff)
{
    pBuff->nStack = 0;
    pBuff->pCaster = NULL;
    pBuff->pEffect = NULL;
    pBuff->pNext = NULL;
}

/* 0x184dc4 size 16 */
void BUFF_Destroy(BUFF *pBuff)
{
    BUFF_Initialize(pBuff);
}

/* 0x184dd4 size 20 */
void BUFFPOOL_AddHead(BUFF **ppList, BUFF *pBuff)
{
    if (pBuff != NULL) {
        pBuff->pNext = *ppList;
        *ppList = pBuff;
    }
}

/* 0x184de8 size 28 */
BUFF *BUFFPOOL_PopHead(BUFF **ppList)
{
    BUFF *pBuff = *ppList;

    if (pBuff != NULL) {
        *ppList = pBuff->pNext;
        pBuff->pNext = NULL;
    }
    return pBuff;
}

/* 0x184e04 size 72 */
BUFF *BUFFPOOL_RemoveNode(BUFF **ppList, BUFF *pPrev, BUFF *pBuff)
{
    BUFF *pNext;

    if (pBuff == NULL || *ppList == NULL)
        return NULL;
    pNext = pBuff->pNext;
    if (pPrev != NULL)
        pPrev->pNext = pNext;
    else
        *ppList = pNext;
    BUFFPOOL_Free(pBuff);
    return pNext;
}

/* 0x184e4c size 32 */
void BUFFPOOL_Free(BUFF *pBuff)
{
    BUFF_Destroy(pBuff);
    BUFFPOOL_AddHead(&BUFFPOOL_pListPool, pBuff);
}

/* 0x184e6c size 68 */
void BUFFPOOL_Initialize(void)
{
    int i;

    BUFFPOOL_pListPool = NULL;
    for (i = 0; i < BUFFPOOL_SIZE; i++)
        BUFFPOOL_Free(&BUFFPOOL_pPool[i]);
}

/* 0x184eb0 size 104 */
void BUFFPOOL_Create(void)
{
    BUFFPOOL_pListPool = NULL;
    BUFFPOOL_pPool = (BUFF *)MEM_Malloc(BUFFPOOL_SIZE * sizeof(BUFF));
    if (BUFFPOOL_pPool != NULL)
        BUFFPOOL_Initialize();
}

/* 0x184f18 size 60 */
void BUFFPOOL_Destroy(void)
{
    BUFFPOOL_pListPool = NULL;
    if (BUFFPOOL_pPool != NULL) {
        MEM_Free(BUFFPOOL_pPool);
        BUFFPOOL_pPool = NULL;
    }
}

/* 0x184f54 size 40 */
BUFF *BUFFPOOL_Allocate(void)
{
    return BUFFPOOL_PopHead(&BUFFPOOL_pListPool);
}

/* 0x184f7c size 52 */
void BUFFPOOL_FreeList(BUFF *pList)
{
    while (pList != NULL) {
        BUFF *pNext = pList->pNext;

        BUFFPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x184fb0 size 104 */
void BUFFSYSTEM_Create(void)
{
    BUFFPOOL_Create();
}

/* 0x185018 size 60 */
void BUFFSYSTEM_Destroy(void)
{
    BUFFPOOL_Destroy();
}
