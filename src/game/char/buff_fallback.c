/* buff_fallback.c - BUFF (active buffs): pool, lists and the buff formulas. */
#include "game/char/act.h"
#include "game/data/tables.h"

#include "game/core/mem.h"
#include "game/sys/memorytext.h"

#ifndef INOTIA_HAVE_BUFFPOOL_pPool
BUFF *BUFFPOOL_pPool;
#endif
#ifndef INOTIA_HAVE_BUFFPOOL_pListPool
BUFF *BUFFPOOL_pListPool;
#endif

#ifndef INOTIA_HAVE_BUFFUNIT_GetValue
/* 0x00184cec size 144 */
int BUFFUNIT_GetValue(const BUFFUNITBASE_Record *pUnit, int nLevel)
{
    int aParam[4];

    if (pUnit == NULL) {
        return 0;
    }
    BUFFSYSTEM_GetBuffParam(nLevel, aParam);
    return CAL_Calculate(MEMORYTEXT_GetText_E(pUnit->nValueExpr), aParam, 4);
}
#endif

#ifndef INOTIA_HAVE_BUFFSYSTEM_GetBuffParam
/* 0x00184d7c size 56 : a buff's level is the skill's parameters a * 100 + b */
int BUFFSYSTEM_GetBuffParam(int nLevel, int aParam[4])
{
    aParam[0] = nLevel / 100;
    aParam[1] = nLevel % 100;
    aParam[2] = 200;
    aParam[3] = 10;
    return 1;
}
#endif

#ifndef INOTIA_HAVE_BUFF_Initialize
/* 0x00184db4 size 16 */
void BUFF_Initialize(BUFF *pBuff)
{
    pBuff->nStack = 0;
    pBuff->pEffect = NULL;
    pBuff->pNext = NULL;
    pBuff->pCaster = NULL;
}
#endif

#ifndef INOTIA_HAVE_BUFF_Destroy
/* 0x00184dc4 size 16 */
void BUFF_Destroy(BUFF *pBuff)
{
    BUFF_Initialize(pBuff);
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_AddHead
/* 0x00184dd4 size 20 */
void BUFFPOOL_AddHead(BUFF **ppList, BUFF *pBuff)
{
    if (pBuff != NULL) {
        pBuff->pNext = *ppList;
        *ppList = pBuff;
    }
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_PopHead
/* 0x00184de8 size 28 */
BUFF *BUFFPOOL_PopHead(BUFF **ppList)
{
    BUFF *pBuff = *ppList;

    if (pBuff != NULL) {
        *ppList = pBuff->pNext;
        pBuff->pNext = NULL;
    }
    return pBuff;
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_RemoveNode
/* 0x00184e04 size 72 */
BUFF *BUFFPOOL_RemoveNode(BUFF **ppList, BUFF *pPrev, BUFF *pBuff)
{
    BUFF *pNext;

    if (pBuff == NULL || *ppList == NULL) {
        return NULL;
    }
    pNext = pBuff->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    } else {
        *ppList = pNext;
    }
    BUFFPOOL_Free(pBuff);
    return pNext;
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_Free
/* 0x00184e4c size 32 */
void BUFFPOOL_Free(BUFF *pBuff)
{
    BUFF_Destroy(pBuff);
    BUFFPOOL_AddHead(&BUFFPOOL_pListPool, pBuff);
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_Initialize
/* 0x00184e6c size 68 */
void BUFFPOOL_Initialize(void)
{
    BUFFPOOL_pListPool = NULL;
    for (int i = 0; i < BUFFPOOL_COUNT; i++) {
        BUFFPOOL_Free(&BUFFPOOL_pPool[i]);
    }
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_Create
/* 0x00184eb0 size 104 */
void BUFFPOOL_Create(void)
{
    BUFFPOOL_pListPool = NULL;
    BUFFPOOL_pPool = MEM_Malloc(BUFFPOOL_COUNT * sizeof(BUFF));
    if (BUFFPOOL_pPool != NULL) {
        BUFFPOOL_Initialize();
    }
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_Destroy
/* 0x00184f18 size 60 */
void BUFFPOOL_Destroy(void)
{
    BUFFPOOL_pListPool = NULL;
    if (BUFFPOOL_pPool != NULL) {
        MEM_Free(BUFFPOOL_pPool);
        BUFFPOOL_pPool = NULL;
    }
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_Allocate
/* 0x00184f54 size 40 */
BUFF *BUFFPOOL_Allocate(void)
{
    BUFF *pBuff = BUFFPOOL_PopHead(&BUFFPOOL_pListPool);

    if (pBuff != NULL) {
        BUFF_Initialize(pBuff);
    }
    return pBuff;
}
#endif

#ifndef INOTIA_HAVE_BUFFPOOL_FreeList
/* 0x00184f7c size 52 */
void BUFFPOOL_FreeList(BUFF *pList)
{
    while (pList != NULL) {
        BUFF *pNext = pList->pNext;

        BUFFPOOL_Free(pList);
        pList = pNext;
    }
}
#endif

#ifndef INOTIA_HAVE_BUFFSYSTEM_Create
/* 0x00184fb0 size 104 */
void BUFFSYSTEM_Create(void)
{
    BUFFPOOL_Create();
}
#endif

#ifndef INOTIA_HAVE_BUFFSYSTEM_Destroy
/* 0x00185018 size 60 */
void BUFFSYSTEM_Destroy(void)
{
    BUFFPOOL_Destroy();
}
#endif
