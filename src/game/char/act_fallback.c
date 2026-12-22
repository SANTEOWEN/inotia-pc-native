/* act_fallback.c - ACT (learned actions): pool, lists and ACTSYSTEM. */
#include "game/char/act.h"

#include <string.h>

#include "game/char/char_extern.h"
#include "game/core/mem.h"
#include "game/sys/memorytext.h"

#ifndef INOTIA_HAVE_ACTPOOL_pPool
ACT *ACTPOOL_pPool;
#endif
#ifndef INOTIA_HAVE_ACTPOOL_pListPool
ACT *ACTPOOL_pListPool;
#endif

#ifndef INOTIA_HAVE_ACTDATA_GetActUnit
/* 0x00182770 size 124 */
const ACTUNITBASE_Record *ACTDATA_GetActUnit(const ACTDATABASE_Record *pData, int nIndex)
{
    if (pData == NULL || nIndex < 0 || nIndex >= pData->nActUnitCount) {
        return NULL;
    }
    return ACTUNITBASE_GET(pData->nActUnitStart + nIndex);
}
#endif

#ifndef INOTIA_HAVE_ACT_GetAnimationID
/* 0x001827ec size 64 */
int ACT_GetAnimationID(const ACT *pAct)
{
    return ANIMATIONDEFINEBASE_GET(pAct->nAnimation)->nAnimation;
}
#endif

#ifndef INOTIA_HAVE_ACT_GetMana
/* 0x0018282c size 160 */
int ACT_GetMana(const CHAR *pChar, int nActID, int nLevel)
{
    int aParam[4];

    if (nLevel == 0) {
        return 0;
    }
    if (!ACTSYSTEM_GetSkillParam(pChar, nActID, nLevel, aParam)) {
        memset(aParam, 0, sizeof aParam);
    }
    return CAL_Calculate(MEMORYTEXT_GetText_E(ACTDATABASE_GET(nActID)->nManaExpr), aParam, 4);
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_GetSkillParam
/* 0x001828cc size 340 : a = level the skill needs, b = strength at this skill
 * level (the hero has a column of his own), c = 200, d = 10. */
int ACTSYSTEM_GetSkillParam(const CHAR *pChar, int nActID, int nLevel, int aParam[4])
{
    int nTrain;
    const SKILLTRAINBASE_Record *pTrain;
    const SKILLTRAINPOINTBASE_Record *pPoint;

    if (nLevel < 1) {
        return 0;
    }
    nTrain = ACTDATABASE_GET(nActID)->nLevelStep;
    if (nTrain < 0) {
        return 0;
    }
    pTrain = SKILLTRAINBASE_GET(nTrain);
    aParam[0] = pTrain->nNeedLevel;
    if (nLevel > pTrain->nMaxLevel) {
        nLevel = pTrain->nMaxLevel;
    }
    pPoint = SKILLTRAINPOINTBASE_GET(nLevel + pTrain->nTrainPointStart - 1);
    aParam[1] = pChar->nMercenarySlot == 0 ? pPoint->nTotalPoint : pPoint->unk_3;
    aParam[2] = 200;
    aParam[3] = 10;
    return 1;
}
#endif

#ifndef INOTIA_HAVE_ACT_Initialize
/* 0x00182a20 size 32 */
void ACT_Initialize(ACT *pAct)
{
    pAct->nLevel = 0;
    pAct->nNextTime = 0;
    pAct->pNext = NULL;
    pAct->nAnimation = ACT_ANIMATION_UNKNOWN;
    pAct->nFrameCount = 0xfe;
    pAct->unk_7[0] = 1;
    pAct->unk_7[1] = 0;
    pAct->unk_7[2] = 0;
}
#endif

#ifndef INOTIA_HAVE_ACT_Destroy
/* 0x00182a40 size 32 */
void ACT_Destroy(ACT *pAct)
{
    ACT_Initialize(pAct);
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_AddHead
/* 0x00182a60 size 20 */
void ACTPOOL_AddHead(ACT **ppList, ACT *pAct)
{
    if (pAct != NULL) {
        pAct->pNext = *ppList;
        *ppList = pAct;
    }
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_AddTail
/* 0x00182a74 size 40 */
void ACTPOOL_AddTail(ACT **ppList, ACT *pAct)
{
    if (pAct == NULL) {
        return;
    }
    while (*ppList != NULL) {
        ppList = &(*ppList)->pNext;
    }
    *ppList = pAct;
    pAct->pNext = NULL;
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_PopHead
/* 0x00182a9c size 28 */
ACT *ACTPOOL_PopHead(ACT **ppList)
{
    ACT *pAct = *ppList;

    if (pAct != NULL) {
        *ppList = pAct->pNext;
        pAct->pNext = NULL;
    }
    return pAct;
}
#endif

#ifndef INOTIA_HAVE_ACTLIST_RemoveNode
/* 0x00182ab8 size 88 */
ACT *ACTLIST_RemoveNode(ACT **ppList, ACT *pPrev, ACT *pAct)
{
    ACT *pNext;

    if (pAct == NULL || *ppList == NULL) {
        return NULL;
    }
    pNext = pAct->pNext;
    if (pPrev != NULL) {
        pPrev->pNext = pNext;
    } else {
        *ppList = pNext;
    }
    ACTPOOL_Free(pAct);
    return pNext;
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_Free
/* 0x00182b10 size 48 */
void ACTPOOL_Free(ACT *pAct)
{
    ACT_Destroy(pAct);
    ACTPOOL_AddHead(&ACTPOOL_pListPool, pAct);
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_Initialize
/* 0x00182b40 size 92 */
void ACTPOOL_Initialize(void)
{
    ACTPOOL_pListPool = NULL;
    for (int i = 0; i < ACTPOOL_COUNT; i++) {
        ACTPOOL_Free(&ACTPOOL_pPool[i]);
    }
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_Create
/* 0x00182b9c size 116 */
void ACTPOOL_Create(void)
{
    ACTPOOL_pPool = MEM_Malloc(ACTPOOL_COUNT * sizeof(ACT));
    if (ACTPOOL_pPool != NULL) {
        ACTPOOL_Initialize();
    }
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_Destroy
/* 0x00182c10 size 44 */
void ACTPOOL_Destroy(void)
{
    MEM_Free(ACTPOOL_pPool);
    ACTPOOL_pPool = NULL;
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_Allocate
/* 0x00182c3c size 56 */
ACT *ACTPOOL_Allocate(void)
{
    ACT *pAct = ACTPOOL_PopHead(&ACTPOOL_pListPool);

    if (pAct != NULL) {
        ACT_Initialize(pAct);
    }
    return pAct;
}
#endif

#ifndef INOTIA_HAVE_ACTPOOL_FreeList
/* 0x00182c74 size 68 */
void ACTPOOL_FreeList(ACT *pList)
{
    while (pList != NULL) {
        ACT *pNext = pList->pNext;

        ACTPOOL_Free(pList);
        pList = pNext;
    }
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_Create
/* 0x00182cb8 size 116 */
void ACTSYSTEM_Create(void)
{
    ACTPOOL_Create();
    ACTTRANSSYSTEM_Create();
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_Destroy
/* 0x00182d2c size 48 */
void ACTSYSTEM_Destroy(void)
{
    ACTTRANSSYSTEM_Destroy();
    ACTPOOL_Destroy();
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_CreateAction
/* 0x00182d5c size 64 */
ACT *ACTSYSTEM_CreateAction(int nActID)
{
    ACT *pAct = ACTPOOL_Allocate();

    if (pAct != NULL) {
        pAct->nID = (uint16_t)nActID;
    }
    return pAct;
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_FindDescID
/* 0x00182d9c size 132 */
int ACTSYSTEM_FindDescID(int nActID)
{
    for (int i = 0; i < SKILLDESCBASE_nRecordCount; i++) {
        if (SKILLDESCBASE_GET(i)->nActID == nActID) {
            return i;
        }
    }
    return -1;
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_FindTrainID
/* 0x00182e20 size 176 */
int ACTSYSTEM_FindTrainID(int nClass, int nSlot)
{
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        if (SKILLTRAINBASE_GET(i)->nClass == nClass && SKILLTRAINBASE_GET(i)->nSlot == nSlot) {
            return i;
        }
    }
    return -1;
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_FindBuffID
/* 0x00182ed0 size 216 */
int ACTSYSTEM_FindBuffID(int nActID)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);

    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTUNITBASE_GET(pData->nActUnitStart + i);

        if (pUnit->nType == ACTUNIT_BUFF) {
            return pUnit->nBuffID;
        }
    }
    return -1;
}
#endif
