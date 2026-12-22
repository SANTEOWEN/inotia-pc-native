/* monsterai.c - see monsterai.h. The original also has MONSTERAI_00 to _14,
 * which nothing calls. */
#include "game/char/monsterai.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/charsystem.h"
#include "game/data/tables.h"
#include "platform/cs/cs.h"

/* 0x0014ddec size 464 */
int MONSTERAI_Init(CHAR *pChar)
{
    CHARAI *pAI = &pChar->ai;
    const MONDATABASE_Record *pData;

    pAI->nSkillStart = -1;
    for (int i = 0; i < MONSTERAI_SKILL_COUNT; i++) {
        pAI->aSkill[i].nAIType = 0xff;
    }
    pAI->bCombat = 0;
    pAI->nSkillCount = 0;
    pAI->pfnCombat = NULL;
    if (pChar->nType != CHAR_TYPE_MONSTER) {
        return 0;
    }
    pData = MONDATABASE_GET(pChar->nID);
    pAI->pfnCombat = CHAR_ProcessNormalAIOnCombat;
    pAI->nSkillStart = pData->nMonSkillStart;
    if (pAI->nSkillStart < 0) {
        return 0;
    }
    pAI->nSkillCount = pData->nMonSkillCount < MONSTERAI_SKILL_COUNT ? pData->nMonSkillCount
                                                                    : MONSTERAI_SKILL_COUNT;
    for (int i = 0; i < pAI->nSkillCount; i++) {
        const MONSKILLBASE_Record *pRow = MONSKILLBASE_GET(pData->nMonSkillStart + i);
        MONSTERSKILL *pSkill = &pAI->aSkill[i];

        pSkill->unk_0 = 0;
        pSkill->nAIType = pRow->nAIType;
        pSkill->nActID = pRow->nActID;
        pSkill->nParam2 = pRow->nParam2;
        pSkill->nRepeat = pRow->nParam3;
        pSkill->bUse = pRow->nParam4;
    }
    return 1;
}

/* 0x0014dfbc size 564 : the last usable skill wins */
int MONSTERAI_RunAIProc(CHAR *pChar, CHARAI *pAI, ACT **ppAct)
{
    CHAR *pTarget = NULL;
    int bFound = 0;

    if (pChar->nType != CHAR_TYPE_MONSTER) {
        return 0;
    }
    for (int i = 0; i < pAI->nSkillCount; i++) {
        const MONSTERSKILL *pSkill = &pAI->aSkill[i];
        ACT *pAct;

        /* the condition comes first: checking it may restart its clock */
        if (pSkill->bUse != 1 || !MONSTERAI_CheckConditionProgress(pChar, (int8_t)pSkill->nAIType) ||
            pSkill->nRepeat == -1) {
            continue;
        }
        pAct = CHAR_FindAction(pChar, pSkill->nActID);
        if (pAct == NULL || CHAR_GetActionState(pChar, pAct, 1) != 0) {
            continue;
        }
        if (ACTDATABASE_GET(pAct->nID)->nType != 1) {
            if (pTarget == NULL) {
                pTarget = CHAR_GetEnemyTarget(pChar, pAct, 1);
            }
            if (pTarget == NULL ||
                CHAR_GetDistance(pChar, pTarget) > CHAR_GetActDistance(pChar, pAct)) {
                continue;
            }
        }
        if (pSkill->nRepeat == 0) {
            if (CHAR_GetAIRepeatCount(pChar, i) > 0) {
                continue;
            }
            CHAR_AddAIRepeatCount(pChar, i);
        }
        *ppAct = pAct;
        bFound = 1;
    }
    return bFound;
}

/* nLife is above 0 and at most nPercent % of the greatest (name invented) */
static int MONSTERAI_IsLifeBelow(CHAR *pChar, int nPercent)
{
    return pChar->nLife > 0 && pChar->nLife <= CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) * nPercent / 100;
}

/* 0x0014e1f0 size 836 */
int MONSTERAI_CheckConditionProgress(CHAR *pChar, int nAIType)
{
    CHARAI *pAI = &pChar->ai;

    if (!MONSTERAI_IsConditionProgress(nAIType)) {
        return 0;
    }
    switch (nAIType) {
    case 0:
        return MONSTERAI_IsLifeBelow(pChar, 30);
    case 1:
        return pChar->nLife == 0;
    case 3: /* every 10 seconds */
        if (CS_knlCurrentTime() - pAI->nCombatTime < 10000) {
            return 0;
        }
        pAI->nCombatTime = (int32_t)CS_knlCurrentTime();
        return 1;
    case 4:
        return MONSTERAI_IsLifeBelow(pChar, 20);
    case 5: /* once, 10 seconds into the fight */
        if (pAI->nCombatTime == -1 || CS_knlCurrentTime() - pAI->nCombatTime < 10000) {
            return 0;
        }
        pAI->nCombatTime = -1;
        return 1;
    case 6: /* somebody near is badly hurt */
        for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            CHAR *pOther = &CHARSYSTEM_pPool[i];

            if (CHAR_GetDistance(pChar, pOther) < 6 && MONSTERAI_IsLifeBelow(pOther, 40)) {
                return 1;
            }
        }
        return 0;
    case 7: /* every 3 seconds */
        if (CS_knlCurrentTime() - pAI->nCombatTime < 3000) {
            return 0;
        }
        pAI->nCombatTime = (int32_t)CS_knlCurrentTime();
        return 1;
    case 8: /* lost another 30 % */
        if (pChar->nLife < 1 || pAI->nLifeMark * 70 / 100 < pChar->nLife) {
            return 0;
        }
        pAI->nLifeMark = pChar->nLife;
        return 1;
    case 9:
        return MONSTERAI_IsLifeBelow(pChar, 70);
    case 10:
        return MONSTERAI_IsLifeBelow(pChar, 50);
    case 11:
        return MONSTERAI_IsLifeBelow(pChar, 95);
    case 12:
        return 1;
    default:
        return 0;
    }
}

/* 0x0014e534 size 96 */
int MONSTERAI_IsConditionProgress(int nAIType)
{
    return nAIType >= 0 && nAIType < MONAIINFOBASE_nRecordCount &&
           MONAIINFOBASE_GET(nAIType)->nCheckProgress == 1;
}

/* 0x0014e594 size 8 */
int MONSTERAI_CheckConditionTarget(void)
{
    return 0;
}

/* 0x0014e59c size 16 */
int MONSTERAI_IsActive(const CHAR *pChar)
{
    return pChar->ai.nSkillStart >= 0;
}

/* 0x0014e5ac size 92 */
int MONSTERAI_IsConditionTarget(int nAIType)
{
    return nAIType >= 0 && nAIType < MONAIINFOBASE_nRecordCount &&
           MONAIINFOBASE_GET(nAIType)->nCheckProgress == 0;
}
