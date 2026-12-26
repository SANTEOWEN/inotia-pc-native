/* act.c - ACT_*, ACTPOOL_*, ACTLIST_*, ACTDATA_*, ACTSYSTEM_*: see act.h. */
#include "game/item/act.h"
#include "game/char/act.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/item/acttrans.h"
#include "game/sys/cal.h"


ACT *ACTPOOL_pPool;
ACT *ACTPOOL_pListPool;

/* ---- the tables ----------------------------------------------------------------- */
/* 0x182770 size 124 */
const ACTUNITBASE_Record *ACTDATA_GetActUnit(const ACTDATABASE_Record *pData, int nUnit)
{
    if (pData == NULL || nUnit < 0 || nUnit >= pData->nActUnitCount)
        return NULL;
    return ACTUNITBASE_GET(pData->nActUnitStart + nUnit);
}

/* 0x1827ec size 64 */
int ACT_GetAnimationID(const ACT *pAct)
{
    return ANIMATIONDEFINEBASE_GET(pAct->nAnimation)->nAnimation;
}

/* 0x18282c size 160 */
int ACT_GetMana(const CHAR *pChar, int nActID, int nLevel)
{
    int anParam[4];

    if (nLevel == 0)
        return 0;
    if (!ACTSYSTEM_GetSkillParam(pChar, nActID, nLevel, anParam))
        memset(anParam, 0, sizeof(anParam));
    return CAL_CalculateText(ACTDATABASE_GET(nActID)->nManaExpr, anParam, 4);
}

/* 0x1828cc size 340 */
int ACTSYSTEM_GetSkillParam(const CHAR *pChar, int nActID, int nLevel, int anParam[4])
{
    const SKILLTRAINBASE_Record      *pTrain;
    const SKILLTRAINPOINTBASE_Record *pPoint;
    int nTrain = ACTDATABASE_GET(nActID)->nLevelStep; /* a SKILLTRAINBASE id, see tables.h */

    if (nLevel < 1 || nTrain < 0)
        return 0;
    pTrain = SKILLTRAINBASE_GET(nTrain);
    if (nLevel > pTrain->nMaxLevel)
        nLevel = pTrain->nMaxLevel;
    pPoint = SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + nLevel - 1);
    anParam[0] = pTrain->nNeedLevel;
    anParam[1] = pChar->nMercenarySlot == 0 ? pPoint->nTotalPoint : pPoint->unk_3;
    anParam[2] = 200;
    anParam[3] = 10;
    return 1;
}

/* PORT: is this formula what a level adds to the damage of nActID? The factor of a blow, the
 * critical damage of Twin Blade and the arrows of Multiple Shot. */
static int act_IsDamageFormula(const ACTDATABASE_Record *pData, const char *szExpr)
{
    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if ((pUnit->nType == ACTUNIT_DAMAGE || pUnit->nType == ACTUNIT_MAGIC_DAMAGE ||
             (pUnit->nType == ACTUNIT_ATTR &&
              (pUnit->nBuffID == CHAR_ATTR_CRITICAL_DMG || pUnit->nBuffID == CHAR_ATTR_MULTISHOT_COUNT))) &&
            strcmp(MEMORYTEXT_GetText_E(pUnit->nExpr1), szExpr) == 0)
            return 1;
    }
    return 0;
}

/* PORT: the value of a formula of nActID. The original ends at level 4 or 3 with skill points;
 * what the levels after it add to the damage counts half. The descriptions use it too. */
int ACTSYSTEM_CalculateSkill(const CHAR *pChar, int nActID, const char *szExpr, int anParam[4])
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);
    const int nValue = CAL_Calculate(szExpr, anParam, 4);
    int anFirst[4];
    int nFirst;

    /* without a row anParam has no level; the extra blows (188 and the like) have a fixed one */
    if (pData->nLevelStep < 0 || SKILLTRAINBASE_GET(pData->nLevelStep)->nMaxLevel == 0 ||
        !act_IsDamageFormula(pData, szExpr) ||
        !ACTSYSTEM_GetSkillParam(pChar, nActID, SKILLTRAINBASE_GET(pData->nLevelStep)->nInitLevel, anFirst) ||
        anParam[1] <= anFirst[1])
        return nValue;
    nFirst = CAL_Calculate(szExpr, anFirst, 4);
    return nFirst + (nValue - nFirst) / 2;
}

/* 0x182d9c size 132 */
int ACTSYSTEM_FindDescID(int nActID)
{
    int i;

    for (i = 0; i < SKILLDESCBASE_nRecordCount; i++) {
        if (SKILLDESCBASE_GET(i)->nActID == nActID)
            return i;
    }
    return -1;
}

/* 0x182e20 size 176 */
int ACTSYSTEM_FindTrainID(int nClass, int nPosition)
{
    int i;

    for (i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        if (SKILLTRAINBASE_GET(i)->nClass == nClass && SKILLTRAINBASE_GET(i)->nSlot == nPosition)
            return i;
    }
    return -1;
}

/* 0x182ed0 size 216 */
int ACTSYSTEM_FindBuffID(int nActID)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);
    int i;

    for (i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if (pUnit->nType == ACTUNIT_BUFF)
            return pUnit->nBuffID;
    }
    return -1;
}

/* ---- nodes and lists --------------------------------------------------------------- */
/* 0x182a20 size 32 */
void ACT_Initialize(ACT *pAct)
{
    pAct->nLevel = 0;
    pAct->nAnimation = -2;
    pAct->nFrameCount = 0xfe;
    pAct->nUsage = 1;
    pAct->unk_8[0] = 0;
    pAct->unk_8[1] = 0;
    pAct->nNextTime = 0;
    pAct->pNext = NULL;
}

/* 0x182a40 size 32 */
void ACT_Destroy(ACT *pAct)
{
    ACT_Initialize(pAct);
}

/* 0x182a60 size 20 */
void ACTPOOL_AddHead(ACT **ppList, ACT *pAct)
{
    if (pAct != NULL) {
        pAct->pNext = *ppList;
        *ppList = pAct;
    }
}

/* 0x182a74 size 40 */
void ACTPOOL_AddTail(ACT **ppList, ACT *pAct)
{
    if (pAct == NULL)
        return;
    while (*ppList != NULL)
        ppList = &(*ppList)->pNext;
    *ppList = pAct;
    pAct->pNext = NULL;
}

/* 0x182a9c size 28 */
ACT *ACTPOOL_PopHead(ACT **ppList)
{
    ACT *pAct = *ppList;

    if (pAct != NULL) {
        *ppList = pAct->pNext;
        pAct->pNext = NULL;
    }
    return pAct;
}

/* 0x182ab8 size 88 */
ACT *ACTLIST_RemoveNode(ACT **ppList, ACT *pPrev, ACT *pAct)
{
    ACT *pNext;

    if (pAct == NULL || *ppList == NULL)
        return NULL;
    pNext = pAct->pNext;
    if (pPrev != NULL)
        pPrev->pNext = pNext;
    else
        *ppList = pNext;
    ACTPOOL_Free(pAct);
    return pNext;
}

/* 0x182b10 size 48 */
void ACTPOOL_Free(ACT *pAct)
{
    ACT_Destroy(pAct);
    ACTPOOL_AddHead(&ACTPOOL_pListPool, pAct);
}

/* 0x182b40 size 92 */
void ACTPOOL_Initialize(void)
{
    int i;

    ACTPOOL_pListPool = NULL;
    for (i = 0; i < ACTPOOL_SIZE; i++)
        ACTPOOL_Free(&ACTPOOL_pPool[i]);
}

/* 0x182b9c size 116 */
void ACTPOOL_Create(void)
{
    ACTPOOL_pPool = (ACT *)MEM_Malloc(ACTPOOL_SIZE * sizeof(ACT));
    if (ACTPOOL_pPool != NULL)
        ACTPOOL_Initialize();
}

/* 0x182c10 size 44 */
void ACTPOOL_Destroy(void)
{
    MEM_Free(ACTPOOL_pPool);
    ACTPOOL_pPool = NULL;
    ACTPOOL_pListPool = NULL; /* PORT: the original leaves it dangling */
}

/* 0x182c3c size 56 */
ACT *ACTPOOL_Allocate(void)
{
    ACT *pAct = ACTPOOL_PopHead(&ACTPOOL_pListPool);

    if (pAct != NULL)
        ACT_Initialize(pAct);
    return pAct;
}

/* 0x182c74 size 68 */
void ACTPOOL_FreeList(ACT *pList)
{
    while (pList != NULL) {
        ACT *pNext = pList->pNext;

        ACTPOOL_Free(pList);
        pList = pNext;
    }
}

/* 0x182cb8 size 116 */
void ACTSYSTEM_Create(void)
{
    ACTPOOL_Create();
    ACTTRANSSYSTEM_Create();
}

/* 0x182d2c size 48 */
void ACTSYSTEM_Destroy(void)
{
    ACTTRANSSYSTEM_Destroy();
    ACTPOOL_Destroy();
}

/* 0x182d5c size 64 */
ACT *ACTSYSTEM_CreateAction(int nActID)
{
    ACT *pAct = ACTPOOL_Allocate();

    if (pAct != NULL)
        pAct->nID = (uint16_t)nActID;
    return pAct;
}
