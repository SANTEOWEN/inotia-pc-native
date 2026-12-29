/* act.c - ACT_*, ACTPOOL_*, ACTLIST_*, ACTDATA_*, ACTSYSTEM_*: see act.h. */
#include "game/item/act.h"
#include "game/char/act.h"

#include <stddef.h>
#include <stdio.h>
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

/* PORT: what these skills do is in a second act. That one has no levels: the original reads the
 * row before its own and is as strong at level 1 as at level 8. */
static const struct {
    uint8_t nActID;
    uint8_t nSkill; /* the act the player learns */
} s_aSecondAct[] = {
    { 110, 58 }, /* the blow of Monster's Scream */
    { 111, 64 }, /* the bolt of Lightning of Hell */
};

static int act_GetSkillOfSecond(int nActID)
{
    for (size_t i = 0; i < sizeof s_aSecondAct / sizeof s_aSecondAct[0]; i++)
        if (s_aSecondAct[i].nActID == nActID)
            return s_aSecondAct[i].nSkill;
    return -1;
}

/* 0x1828cc size 340 */
int ACTSYSTEM_GetSkillParam(const CHAR *pChar, int nActID, int nLevel, int anParam[4])
{
    const SKILLTRAINBASE_Record      *pTrain;
    const SKILLTRAINPOINTBASE_Record *pPoint;
    int nTrain = ACTDATABASE_GET(nActID)->nLevelStep; /* a SKILLTRAINBASE id, see tables.h */
    int nSkill = act_GetSkillOfSecond(nActID);
    int anSkill[4], anFirst[4];
    const int nOldLevel = nLevel;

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
    /* PORT: the levels after the original last one add what they add to the skill */
    if (nSkill >= 0) {
        int nFirst = SKILLTRAINBASE_GET(ACTDATABASE_GET(nSkill)->nLevelStep)->nInitLevel;

        if (nOldLevel > nFirst && ACTSYSTEM_GetSkillParam(pChar, nSkill, nOldLevel, anSkill) &&
            ACTSYSTEM_GetSkillParam(pChar, nSkill, nFirst, anFirst))
            anParam[1] += anSkill[1] - anFirst[1];
    }
    return 1;
}

/* name invented */
static int act_HasDamageFormula(int nActID, const char *szExpr)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);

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

/* PORT: is this formula what a level adds to the damage of nActID? The factor of a blow, the
 * critical damage of Twin Blade and the arrows of Multiple Shot. */
static int act_IsDamageFormula(int nActID, const char *szExpr)
{
    for (size_t i = 0; i < sizeof s_aSecondAct / sizeof s_aSecondAct[0]; i++)
        if (s_aSecondAct[i].nSkill == nActID && act_HasDamageFormula(s_aSecondAct[i].nActID, szExpr))
            return 1;
    return act_HasDamageFormula(nActID, szExpr);
}

/* PORT: values that are the same at every level, or a whole number that some levels do not
 * raise, in skills where nothing else grows. So much more for each level after the original last. */
static const struct {
    uint8_t nActID;
    uint8_t nAdd;
    const char *szExpr;
} s_aLevelBonus[] = {
    { 45, 10, "15 10*" },  /* Dark Sense: 1% evasion */
    { 50, 5, "560" },      /* Touch of Agony: 0.5% damage of each blow */
    { 59, 1, "b3/1+" },    /* Mage's Claw: 1 mana, instead of what the formula adds */
    { 96, 10, "520" },     /* Multiple Shot: 1% damage of each arrow */
};

/* PORT: how many levels after the original last one, 4 or 3, anParam is; anFirst is that one.
 * 0 for what is not a skill with levels. */
static int act_GetLevelsAbove(const CHAR *pChar, int nActID, const int anParam[4], int anFirst[4])
{
    int nSkill = act_GetSkillOfSecond(nActID);
    int nTrain = ACTDATABASE_GET(nSkill >= 0 ? nSkill : nActID)->nLevelStep;
    int anLevel[4];
    int nLevel;

    /* without a row anParam has no level; the extra blows (188 and the like) have a fixed one */
    if (nTrain < 0 || SKILLTRAINBASE_GET(nTrain)->nMaxLevel == 0)
        return 0;
    nLevel = SKILLTRAINBASE_GET(nTrain)->nInitLevel;
    if (!ACTSYSTEM_GetSkillParam(pChar, nActID, nLevel, anFirst))
        return 0;
    for (int i = SKILLTRAINBASE_GET(nTrain)->nMaxLevel; i > nLevel; i--)
        if (ACTSYSTEM_GetSkillParam(pChar, nActID, i, anLevel) && anParam[1] >= anLevel[1])
            return i - nLevel;
    return 0;
}

/* PORT: nScale times the value of a formula of nActID. The original ends at level 4 or 3 with
 * skill points. A level after it adds less than those before, and the original's rounding (7 and
 * 7.5 seconds are both 7) would leave some of them without any effect, so they are not rounded
 * in between. What they add to the damage counts half. */
int ACTSYSTEM_CalculateSkillScaled(const CHAR *pChar, int nActID, const char *szExpr, int anParam[4],
                                   int nScale)
{
    const int nValue = CAL_Calculate(szExpr, anParam, 4);
    int anFirst[4];
    int nAbove = act_GetLevelsAbove(pChar, nActID, anParam, anFirst);
    int nFirst;

    if (nAbove == 0)
        return nValue * nScale;
    nFirst = CAL_Calculate(szExpr, anFirst, 4);
    for (size_t i = 0; i < sizeof s_aLevelBonus / sizeof s_aLevelBonus[0]; i++)
        if (s_aLevelBonus[i].nActID == nActID && strcmp(s_aLevelBonus[i].szExpr, szExpr) == 0)
            return (nFirst + s_aLevelBonus[i].nAdd * nAbove) * nScale;
    if (act_IsDamageFormula(nActID, szExpr))
        return (nFirst + (nValue - nFirst) / 2) * nScale;
    return CAL_CalculateExact(szExpr, anParam, 4, nScale);
}

int ACTSYSTEM_CalculateSkill(const CHAR *pChar, int nActID, const char *szExpr, int anParam[4])
{
    return ACTSYSTEM_CalculateSkillScaled(pChar, nActID, szExpr, anParam, 1);
}

/* PORT: a value of a description. bPermille: szFormat has two numbers; else it has one "%d",
 * which gets a decimal for a part of a second. */
int ACTSYSTEM_FormatSkill(char *szOut, size_t nSize, const char *szFormat, const CHAR *pChar, int nActID,
                          const char *szExpr, int anParam[4], int bPermille)
{
    /* what these count is whole: blows, mana, arrows */
    const int bCount = nActID == 50 || nActID == 59 || nActID == 90 || nActID == 96;
    const char *pNumber = strstr(szFormat, "%d");
    int nValue = ACTSYSTEM_CalculateSkill(pChar, nActID, szExpr, anParam);
    int nTenths;

    if (bPermille)
        return snprintf(szOut, nSize, szFormat, nValue / 10, nValue % 10);
    nTenths = ACTSYSTEM_CalculateSkillScaled(pChar, nActID, szExpr, anParam, 10);
    if (!bCount && nTenths % 10 != 0 && pNumber != NULL) {
        char szTenths[96];

        snprintf(szTenths, sizeof szTenths, "%.*s%%d.%s", (int)(pNumber - szFormat), szFormat, pNumber);
        return snprintf(szOut, nSize, szTenths, nTenths / 10, nTenths % 10);
    }
    return snprintf(szOut, nSize, szFormat, nValue);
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
