/* char_ai.c - CHAR: who is an enemy, whom to go for, and what characters do
 * that nobody controls. */
#include <stddef.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/evade.h"
#include "game/char/mastermode.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/trial.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/sys/math.h"

#define RETRY_FRAMES 8 /* PORT: Master Mode, between two searches for a way */

/* ---- friend and foe ------------------------------------------------------------------ */
/* 0x0018df34 size 84 */
int CHAR_IsHostile(const CHAR *pChar, const CHAR *pTarget)
{
    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    return (pTarget->nTeam == CHAR_TEAM_ENEMY && pChar->nTeam == CHAR_TEAM_PARTY) ||
           (pTarget->nTeam == CHAR_TEAM_PARTY && pChar->nTeam == CHAR_TEAM_ENEMY);
}

/* 0x0018e104 size 36 */
int CHAR_IsFriendly(const CHAR *pChar, const CHAR *pTarget)
{
    return pChar != NULL && pTarget != NULL && pChar->nTeam == pTarget->nTeam;
}

/* 0x001a20e0 size 236 : colour of the target's name by the difference in level */
int CHAR_GetTargetColor(CHAR *pChar, CHAR *pTarget)
{
    int nDiff;

    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    nDiff = pTarget->nLevel - pChar->nLevel;
    if (nDiff > 7) {
        return (int)GRP_procGetPixelFromRGB(0xa8, 0, 0xff);
    }
    if (nDiff > 4) {
        return (int)GRP_procGetPixelFromRGB(0xff, 0, 0);
    }
    if (nDiff > 1) {
        return (int)GRP_procGetPixelFromRGB(0xff, 0xc6, 0);
    }
    if (nDiff >= -1) {
        return (int)GRP_procGetPixelFromRGB(0xff, 0xff, 0xff);
    }
    if (nDiff >= -4) {
        return (int)GRP_procGetPixelFromRGB(0, 0xff, 0x66);
    }
    if (nDiff >= -7) {
        return (int)GRP_procGetPixelFromRGB(0, 0xa8, 0xff);
    }
    return (int)GRP_procGetPixelFromRGB(0x80, 0x80, 0x80);
}

int CHAR_nTargetFrame;

/* ---- targets ------------------------------------------------------------------------- */
/* 0x0018dba0 size 48 */
void CHAR_SetTarget(CHAR *pChar, CHAR *pTarget)
{
    if (pChar->pTarget == NULL || pChar->pTarget != pTarget) {
        CHAR_nTargetFrame = 0x11;
    }
    pChar->pTarget = pTarget;
}

/* name invented: up, not hidden and on the other side. PORT: a boss may see hidden ones */
static int char_IsEnemyInSight(const CHAR *pChar, const CHAR *pTarget)
{
    return pTarget->nState == CHAR_STATE_NORMAL &&
           !TRUESIGHT_IsHiddenFrom(pTarget, pChar) && CHAR_IsHostile(pChar, pTarget);
}

/* name invented: nDistance below 1 is any */
static int char_IsNear(const CHAR *pTarget, int nX, int nY, int nDistance)
{
    return nDistance < 1 || MAP_GetWaitCoordDistance(nX, nY, pTarget->nX, pTarget->nY) <= nDistance;
}

/* 0x00190ac4 size 280 */
int CHAR_CanCatchTarget(CHAR *pChar, CHAR *pTarget, int nMode, int nDistance, int nX, int nY)
{
    if (pTarget->nState != CHAR_STATE_NORMAL) {
        return 0;
    }
    if (nMode == 0) {
        if (!char_IsEnemyInSight(pChar, pTarget)) {
            return 0;
        }
    } else if (nMode == 1) {
        if (!CHAR_IsFriendly(pChar, pTarget) || CHAR_GetDisplayType(pTarget) == CHAR_DISPLAY_AREA) {
            return 0;
        }
    } else if (nMode == 2) {
        if (pTarget->nTeam == CHAR_TEAM_NEUTRAL) {
            return 0;
        }
    }
    return char_IsNear(pTarget, nX, nY, nDistance);
}

/* 0x0018de3c size 248 : an enemy that goes for a member of the party */
CHAR *CHAR_FindPartyTarget(CHAR *pChar)
{
    CHAR_FOR_EACH (pOther) {
        if (pOther->nState == CHAR_STATE_NORMAL && CHAR_IsHostile(pChar, pOther) && pOther->pTarget != NULL &&
            CHAR_GetPartyIndex(pOther->pTarget) >= 0) {
            return pOther;
        }
    }
    return NULL;
}

/* name invented: the one pChar hates most. pTarget stays unless it is hated a tenth less */
static CHAR *char_GetMostHated(CHAR *pChar, CHAR *pTarget)
{
    int nMax = HATESYSTEM_GetMaxHateSlot(pChar);

    if (nMax < 0) {
        return pTarget;
    }
    /* PORT: the greater margin of Master Mode must not weaken a taunt */
    if (MASTERMODE_IsFoe(pChar) && (pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_PROVOKED)) != 0) {
        const CHARSTATE *pState = CHAR_FindCharState(pChar, CHARSTATE_PROVOKED);

        if (pState != NULL && pState->pCaster != NULL && char_IsEnemyInSight(pChar, pState->pCaster)) {
            return pState->pCaster;
        }
    }
    if (pTarget != NULL) {
        int nSlot = HATESYSTEM_Find(pChar, pTarget);

        if (nSlot >= 0 && HATESYSTEM_pPool[nSlot].nHate * MASTERMODE_GetHateMargin(pChar) / 100 > HATESYSTEM_pPool[nMax].nHate) {
            nMax = nSlot;
        }
    }
    return HATESYSTEM_pPool[nMax].pTarget;
}

/* name invented: friends of the active character help him */
static CHAR *char_FindTargetAsFriend(CHAR *pChar)
{
    if (CHAR_IsHostile(pChar, pChar->pTarget)) {
        return pChar->pTarget;
    }
    if (CHAR_IsHostile(pChar, PLAYER_pActivePlayer->pTarget)) {
        return PLAYER_pActivePlayer->pTarget;
    }
    return CHAR_FindPartyTarget(pChar);
}

/* 0x0018df88 size 380 */
CHAR *CHAR_FindTargetAsAI(CHAR *pChar)
{
    CHAR *pTarget;

    if ((pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_FORCED)) != 0) {
        return pChar->pTarget;
    }
    if (CHAR_IsFriendly(PLAYER_pActivePlayer, pChar)) {
        pTarget = char_FindTargetAsFriend(pChar);
    } else {
        pTarget = char_GetMostHated(pChar, pChar->pTarget);
    }
    return CHAR_IsHostile(pChar, pTarget) ? pTarget : NULL;
}

/* 0x0019b394 size 484 : whom an action is started on. bNear: the enemy the player
 * looks at goes first */
CHAR *CHAR_GetEnemyTarget(CHAR *pChar, ACT *pAct, int bNear)
{
    CHAR *pTarget;

    if ((pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_FORCED)) != 0) {
        return pChar->pTarget;
    }
    if (pChar->nControl == CHAR_CONTROL_PLAYER) {
        pTarget = bNear && PLAYER_pGazeTarget != NULL ? PLAYER_pGazeTarget : pChar->pTarget;
        return CHAR_IsHostile(pChar, pTarget) ? pTarget : CHAR_FindBestTargetByAct(pChar, pAct);
    }
    if (CHAR_IsFriendly(PLAYER_pActivePlayer, pChar)) {
        return char_FindTargetAsFriend(pChar);
    }
    return char_GetMostHated(pChar, CHAR_IsHostile(pChar, pChar->pTarget) ? pChar->pTarget : NULL);
}

/* 0x001994a4 size 300 : somebody of another team who is hitting pChar */
CHAR *CHAR_FindAttackCharacter(CHAR *pChar)
{
    if (pChar == NULL) {
        return NULL;
    }
    CHAR_FOR_EACH (pOther) {
        if (pOther->nState == CHAR_STATE_NORMAL && pOther->pTarget == pChar && pOther->nTeam != CHAR_TEAM_NEUTRAL &&
            pOther->nTeam != pChar->nTeam && pOther->pAction != NULL &&
            (pOther->pAction == pOther->pDefaultAttack ||
             (ACTDATABASE_GET(pOther->pAction->nID)->nFlags & (ACT_FLAG_ATTACK | ACT_FLAG_SKILL)) != 0)) {
            return pOther;
        }
    }
    return NULL;
}

/* 0x00199718 size 300 : the enemy next to it or before it. nDistance in map cells. */
CHAR *CHAR_FindBestTarget(CHAR *pChar, int nDistance)
{
    CHAR *pBest = NULL;
    int nBest = 0;

    CHAR_FOR_EACH (pOther) {
        /* (sic) the distance is one of 8-pixel units, compared with pixels */
        if (char_IsEnemyInSight(pChar, pOther) && char_IsNear(pOther, pChar->nX, pChar->nY, nDistance * 8)) {
            int nScore = UTIL_GetTargetScore(pChar->nX, pChar->nY, pOther->nX, pOther->nY, pChar->nDirection,
                                             nDistance * 8);

            if (nScore > nBest) {
                nBest = nScore;
                pBest = pOther;
            }
        }
    }
    return pBest;
}

/* 0x0019b578 size 388 */
CHAR *CHAR_FindBestTargetByAct(CHAR *pChar, ACT *pAct)
{
    int nDistance = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT) + CHAR_GetAttr(pChar, CHAR_ATTR_ACT_RANGE);

    if (pAct != NULL) {
        nDistance = MATH_Max(nDistance, CHAR_GetActDistance(pChar, pAct));
    }
    return CHAR_FindBestTarget(pChar, nDistance);
}

/* 0x0019fd58 size 536 : the best but pTarget and those better than it; round and round */
CHAR *CHAR_FindNextTarget(CHAR *pChar, CHAR *pTarget)
{
    CHAR *pBest = NULL;
    CHAR *pNext = NULL;
    int nBest = 0;
    int nNext = 0;
    int nRange;
    int nLimit;

    if (pTarget == NULL) {
        return CHAR_FindBestTargetByAct(pChar, pChar->pAction);
    }
    nRange = (CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT) + CHAR_GetAttr(pChar, CHAR_ATTR_ACT_RANGE)) * 8;
    nLimit = UTIL_GetTargetScore(pChar->nX, pChar->nY, pTarget->nX, pTarget->nY, pChar->nDirection, nRange);
    CHAR_FOR_EACH (pOther) {
        if (char_IsEnemyInSight(pChar, pOther) && char_IsNear(pOther, pChar->nX, pChar->nY, nRange)) {
            int nScore =
                UTIL_GetTargetScore(pChar->nX, pChar->nY, pOther->nX, pOther->nY, pChar->nDirection, nRange);

            if (nScore > nBest) {
                nBest = nScore;
                pBest = pOther;
            }
            if (nScore <= nLimit && nScore > nNext && pOther != pTarget) {
                nNext = nScore;
                pNext = pOther;
            }
        }
    }
    return pNext != NULL ? pNext : pBest;
}

/* name invented */
static int char_GetFullDefense(CHAR *pChar)
{
    return (CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE_RATE) + 1000) * CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE) / 1000;
}

/* 0x00198f2c size 752 : who protects pChar: a monster it has summoned, or the friend with
 * the best defense when that is better than its own */
CHAR *CHAR_FindSkillDisturbTarget(CHAR *pChar, int nDistance)
{
    CHAR *pBest = NULL;
    int nBest;

    if (pChar == NULL) {
        return NULL;
    }
    nBest = char_GetFullDefense(pChar);
    CHAR_FOR_EACH (pOther) {
        if (pOther != pChar && pOther->nState == CHAR_STATE_NORMAL && CHAR_IsFriendly(pChar, pOther) &&
            CHAR_GetDistance(pChar, pOther) <= nDistance) {
            int nDefense;

            if (CHAR_FindSummoner(pOther) == pChar) {
                return pOther;
            }
            nDefense = char_GetFullDefense(pOther);
            if (nDefense > nBest) {
                nBest = nDefense;
                pBest = pOther;
            }
        }
    }
    return pBest;
}

/* 0x0019921c size 648 : the friend who needs it most (EXPRESSBASE row) */
CHAR *CHAR_SelectHealTarget(CHAR *pChar, int nDistance)
{
    CHAR *pBest = pChar;
    int nBest = 0x7fffffff;

    CHAR_FOR_EACH (pOther) {
        int aParam[4];
        int nMax;
        int nValue;

        if (pOther->nState != CHAR_STATE_NORMAL || !CHAR_IsFriendly(pChar, pOther) ||
            CHAR_GetDistance(pChar, pOther) > nDistance || CHAR_GetDisplayType(pOther) == CHAR_DISPLAY_AREA) {
            continue;
        }
        aParam[0] = char_GetFullDefense(pOther);
        aParam[1] = pOther->nLevel;
        aParam[2] = (pOther->nFlags & CHAR_FLAG_COMBAT) != 0;
        nMax = CHAR_GetAttr(pOther, CHAR_ATTR_MAX_HP);
        aParam[3] = nMax != 0 ? pOther->nLife * 100 / nMax : 0;
        nValue = EXPRESS_Calculate(EXPRESS_HEAL_ORDER, aParam, 4);
        if (nValue < nBest) {
            nBest = nValue;
            pBest = pOther;
        }
    }
    return pBest;
}

/* 0x001995d0 size 328 */
int CHAR_SetOneTarget(CHAR *pChar, int nDistance)
{
    CHAR *pTarget = pChar->pTarget;

    if ((pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_FORCED)) == 0 || pTarget == NULL) {
        if (PLAYER_pActivePlayer == pChar && PLAYER_pGazeTarget != NULL) {
            pTarget = PLAYER_pGazeTarget;
            PLAYER_pGazeTarget = NULL;
        } else if (pTarget == NULL) {
            pTarget = CHAR_FindBestTarget(pChar, nDistance);
            if (pTarget == NULL) {
                return 0;
            }
        }
    }
    if (CHAR_GetDistance(pChar, pTarget) > nDistance) {
        return 0;
    }
    if (PLAYER_pActivePlayer == pChar && pTarget != pChar->pTarget) {
        SCROLLTEXT_Initialize(&SCROLLTEXT_Target);
        SCROLLTEXT_SetTarget(pTarget);
    }
    CHAR_SetTarget(pChar, pTarget);
    return 1;
}

/* name invented: ACT_TARGET_NEAR. An enemy nobody is hitting yet and that is no summoned
 * one is better than the best */
static CHAR *char_FindNearTarget(CHAR *pChar, int nX, int nY, int nDistance)
{
    CHAR *pBest = CHAR_FindBestTarget(pChar, nDistance);

    if (pBest != NULL && CHAR_FindAttackCharacter(pBest) == NULL &&
        (pBest->nStateMask & CHARSTATE_BIT(CHARSTATE_SUMMONED)) == 0) {
        return pBest;
    }
    CHAR_FOR_EACH (pOther) {
        if (pOther != pBest && char_IsEnemyInSight(pChar, pOther) && char_IsNear(pOther, nX, nY, nDistance) &&
            (pOther->nStateMask & CHARSTATE_BIT(CHARSTATE_SUMMONED)) == 0) {
            return pOther;
        }
    }
    return pBest;
}

/* 0x001904e8 size 1400 : whom an ACT_TARGET_* reaches from nX, nY */
int CHAR_MakeTargetList(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nType, int nDistance, CHAR **ppList,
                        int nMax)
{
    int nMode = 0;
    int nCount = 0;

    switch (nType) {
    case ACT_TARGET_SELF:
    case ACT_TARGET_OWN:
        ppList[0] = pChar;
        return 1;
    case ACT_TARGET_HEAL:
        ppList[0] = CHAR_SelectHealTarget(pChar, nDistance);
        return ppList[0] != NULL;
    case ACT_TARGET_NEAR:
        ppList[0] = char_FindNearTarget(pChar, nX, nY, nDistance);
        return ppList[0] != NULL;
    case ACT_TARGET_PARTY:
    case ACT_TARGET_OTHERS:
        for (int i = 0; i < PARTY_MAX && nCount < nMax; i++) {
            CHAR *pMember = PARTY_GetMember(i);

            if (pMember != NULL && !(nType == ACT_TARGET_OTHERS && pMember == pChar) &&
                CHAR_CanCatchTarget(pChar, pMember, 1, nDistance, nX, nY)) {
                ppList[nCount++] = pMember;
            }
        }
        return nCount;
    case ACT_TARGET_SUMMON:
        CHAR_FOR_EACH (pOther) {
            if (nCount < nMax && pOther->nState == CHAR_STATE_NORMAL && CHAR_FindSummoner(pOther) == pChar &&
                pChar != NULL) {
                ppList[nCount++] = pOther;
            }
        }
        return nCount;
    case ACT_TARGET_PICK:
        if (CHAR_SetOneTarget(pChar, nDistance)) {
            nX = pChar->pTarget->nX;
            nY = pChar->pTarget->nY;
        }
        break;
    case ACT_TARGET_AROUND:
        nMode = 2;
        break;
    case ACT_TARGET_AREA:
    case ACT_TARGET_AREA2:
        break;
    default:
        ppList[0] = pTarget;
        return pTarget != NULL;
    }
    CHAR_FOR_EACH (pOther) {
        if (nCount < nMax && CHAR_CanCatchTarget(pChar, pOther, nMode, nDistance, nX, nY)) {
            ppList[nCount++] = pOther;
        }
    }
    return nCount;
}

/* 0x0018fbf4 size 360 : what a monster that is not peaceful sees */
CHAR *CHAR_LookAroundEnemy(CHAR *pChar)
{
    int nSight;

    if (pChar->nType == CHAR_TYPE_MONSTER &&
        (MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_DRAWFLAG_PEACEFUL) != 0 &&
        !TRUESIGHT_IsOn(pChar)) { /* PORT: a boss looks for whom it has lost */
        return NULL;
    }
    nSight = TRUESIGHT_GetSight(pChar); /* PORT */
    CHAR_FOR_EACH (pOther) {
        if (char_IsEnemyInSight(pChar, pOther) &&
            char_IsNear(pOther, pChar->nX, pChar->nY, nSight)) {
            return pOther;
        }
    }
    return NULL;
}

/* ---- which action ---------------------------------------------------------------------- */
/* 0x0018e128 size 84 */
int CHAR_IsSkillOn(CHAR *pChar)
{
    return pChar != NULL && pChar->pAction != NULL &&
           (ACTDATABASE_GET(pChar->pAction->nID)->nFlags & ACT_FLAG_SKILL) != 0;
}

/* 0x001903b4 size 308 : why it cannot be used now, CHAR_ACTSTATE_OK when it can */
int CHAR_GetActionState(CHAR *pChar, ACT *pAct, int bCheckMana)
{
    const ACTDATABASE_Record *pData;

    if (pAct == NULL) {
        return CHAR_ACTSTATE_NONE;
    }
    pData = ACTDATABASE_GET(pAct->nID);
    if (bCheckMana && ACT_GetMana(pChar, pAct->nID, pAct->nLevel) > pChar->nMana) {
        return CHAR_ACTSTATE_NO_MANA;
    }
    if ((uint64_t)g_nGlobalCoolTimeCount < pAct->nNextTime) {
        return CHAR_ACTSTATE_COOLTIME;
    }
    if ((pData->nFlags & ACT_FLAG_SKILL) != 0 && (pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_SILENCE)) != 0) {
        return CHAR_ACTSTATE_SILENCE;
    }
    if (!CHAR_CheckCondition(pChar, pData->nCondition)) {
        return pData->nCondition == 15   ? CHAR_ACTSTATE_CONDITION15
               : pData->nCondition == 36 ? CHAR_ACTSTATE_CONDITION36
                                         : CHAR_ACTSTATE_CONDITION;
    }
    return CHAR_ACTSTATE_OK;
}

/* 0x00190a80 size 8 */
int CHAR_ProcessAIByType(CHAR *pChar)
{
    (void)pChar;
    return 0;
}

/* 0x00190abc size 8 */
int CHAR_ProcessAITarget(CHAR *pChar)
{
    (void)pChar;
    return 0;
}

/* 0x00190a88 size 36 */
int CHAR_ActionAI(CHAR *pChar, CHAR *pTarget)
{
    CHAR_SetAction(pChar, pChar->pDefaultAttack, pTarget);
    return 1;
}

/* name invented: the chance of a skill, ACTDATABASE nAIKind. nMoment as in
 * CHAR_ProcessAIOnCombat */
static int char_WantsToUse(CHAR *pChar, const ACT *pAct, int nMoment)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(pAct->nID);
    int bOften = pAct->nUsage == 2;
    CHAR *apTarget[16];
    int nCount;
    int nRate;

    switch (pData->nAIKind) {
    case 1:
        return MATH_GetRandom(1, 99) < (bOften ? 100 : 30);
    case 2:
        nRate = nMoment == 1 ? (bOften ? 100 : 50) : (bOften ? 50 : 30);
        return MATH_GetRandom(1, 99) < nRate;
    case 3:
    case 5: /* somebody has less life than that */
        nRate = pData->nAIKind == 3 ? (bOften ? 70 : 50) : (bOften ? 40 : 20);
        nCount = CHAR_MakeTargetList(pChar, NULL, pChar->nX, pChar->nY, pData->nType, CHAR_GetActDistance(pChar, pAct),
                                     apTarget, 16);
        for (int i = 0; i < nCount; i++) {
            if (apTarget[i]->nLife < CHAR_GetAttr(apTarget[i], CHAR_ATTR_MAX_HP) * nRate / 100) {
                return 1;
            }
        }
        return 0;
    case 4:
        for (int i = 0; i < PARTY_MAX; i++) {
            const CHAR *pMember = PARTY_GetMember(i);

            if (pMember != NULL && pMember != pChar && (pMember->nFlags & CHAR_FLAG_COMBAT) != 0 &&
                MATH_GetRandom(1, 99) < (bOften ? 80 : 60)) {
                return 1;
            }
        }
        return 0;
    default:
        return 0;
    }
}

/* 0x0019000c size 920 : the first skill it feels like, 0 none */
int CHAR_ProcessNormalAIOnCombat(CHAR *pChar, int nMoment, ACT **ppAct)
{
    if (nMoment == 1 && PARTY_IsCombatAll()) {
        PLAYER_nDamageCount = 0;
    }
    if (CHAR_GetSkillUsage(pChar) != 1) {
        return 0;
    }
    for (ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        if (ACTDATABASE_GET(pAct->nID)->nAIKind != 0 && pAct->nUsage != 0 &&
            CHAR_GetActionState(pChar, pAct, 1) == CHAR_ACTSTATE_OK && char_WantsToUse(pChar, pAct, nMoment)) {
            if (ppAct != NULL) {
                *ppAct = pAct;
            }
            return 1;
        }
    }
    return 0;
}

/* name invented: forgets the fight */
static void char_EndCombat(CHAR *pChar)
{
    pChar->ai.bCombat = 0;
    pChar->nFlags &= (uint8_t)~CHAR_FLAG_COMBAT;
    HATESYSTEM_RemoveWho(pChar);
}

/* 0x0018f7a0 size 300 */
void CHAR_ProcessAIOnCombat(CHAR *pChar, int nMoment)
{
    ACT *pAct = NULL;
    int bFound;

    if (pChar->nType == CHAR_TYPE_MONSTER) {
        bFound = CHAR_FindBuff(pChar, BUFF_BOMB) == NULL && MONSTERAI_IsActive(pChar) &&
                 MONSTERAI_RunAIProc(pChar, &pChar->ai, &pAct);
    } else {
        if (pChar->nState == CHAR_STATE_DYING || pChar->nState == CHAR_STATE_DEAD || pChar->nLife < 1) {
            return;
        }
        bFound = CHAR_ProcessNormalAIOnCombat(pChar, nMoment, &pAct);
    }
    if (!bFound) {
        pAct = pChar->pDefaultAttack;
    }
    if (!CHAR_StartActionEx(pChar, pAct, 1)) {
        if (!TRIAL_IsEnemy(pChar) && EVADE_Process(pChar)) { /* PORT: hit by somebody it has no way to */
            return;
        }
        /* PORT: in Master Mode it does not forget somebody it cannot get to at the moment */
        if (MASTERMODE_IsFoe(pChar) && !TRIAL_IsEnemy(pChar) && HATESYSTEM_GetMaxHateSlot(pChar) >= 0) {
            pChar->nAIWait = RETRY_FRAMES;
            CHAR_SetActionID(pChar, ACT_STAND, NULL);
            return;
        }
        char_EndCombat(pChar);
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        if (pChar->nTeam == CHAR_TEAM_ENEMY) {
            pChar->nAIWait = 3;
        }
    }
}

/* name invented: CHARSTATE_FEAR: a step to any side */
static void char_RunAbout(CHAR *pChar)
{
    int nDirection = MATH_GetRandom(0, 3);

    for (int i = 0; i < 4; i++) {
        if (CHAR_MakeMove(pChar, CHAR_TurnDirection(nDirection, i), 8)) {
            CHAR_SetActionID(pChar, ACT_WALK, NULL);
            return;
        }
    }
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
}

/* name invented: during an event only what the event has asked for is done */
static int char_StartEventAction(CHAR *pChar)
{
    const ACT *pAct = pChar->pAction;
    ACT *pNext = pChar->pNextAction;

    if (pNext == NULL ||
        !(ACTDATABASE_GET(pAct->nID)->nTarget == ACT_NEXT_AGAIN || pAct->nID == ACT_WALK ||
          pAct->nID == ACT_WALK_TOWN || pAct->nID == ACT_FALL)) {
        return 0;
    }
    if ((ACTDATABASE_GET(pNext->nID)->nFlags & ACT_FLAG_SKILL) != 0 &&
        (uint64_t)g_nGlobalCoolTimeCount < pNext->nNextTime) {
        pNext = pChar->pDefaultAttack;
    }
    CHAR_StartActionEx(pChar, pNext, 0);
    return 1;
}

/* name invented: the character the player controls */
static void char_ProcessPlayerKey(CHAR *pChar)
{
    if (PLAYKEY_bPressed) {
        PLAYKEY_bPressed = 0;
        if (KEYSET_HasCodeImpl(PLAYKEY_nCode, 4)) { /* OK: attack */
            CHAR_StartActionEx(pChar, pChar->pDefaultAttack, 1);
            return;
        }
        if (KEYSET_HasCodeImpl(PLAYKEY_nCode, 0x15)) {
            PARTY_Follow();
            return;
        }
    }
    CHAR_StartActionNext(pChar);
}

/* 0x0018f0e4 size 1500 : what to do next. CHAR_Process asks when an action has ended or the
 * character stands. */
void CHAR_ProcessAI(CHAR *pChar)
{
    int nMoment = 0;

    if ((pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_FEAR)) != 0) {
        char_RunAbout(pChar);
        return;
    }
    if ((pChar->nStateMask & 0x10c) != 0) { /* 2, 3, 8: cannot do anything */
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return;
    }
    if (GAMESTATE_nState == 1 || (pChar->nType == CHAR_TYPE_NPC && pChar->nTeam == CHAR_TEAM_NEUTRAL)) {
        if (!char_StartEventAction(pChar)) {
            CHAR_SetActionID(pChar, ACT_STAND, NULL);
        }
        return;
    }
    if (pChar->pTarget != NULL && pChar->pTarget->nState != CHAR_STATE_NORMAL) {
        char_EndCombat(pChar);
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return;
    }
    if (pChar->nControl == CHAR_CONTROL_PLAYER) {
        char_ProcessPlayerKey(pChar);
        return;
    }
    EVADE_SetHome(pChar); /* PORT */
    if ((pChar->nFlags & CHAR_FLAG_COMBAT) == 0) {
        CHAR *pEnemy;

        if (CHAR_IsFriendly(PLAYER_pActivePlayer, pChar)) {
            if (CHAR_IsCurrentActionStand(pChar) ||
                (pChar->pTarget == PLAYER_pActivePlayer && CHAR_IsCurrentActionWalk(pChar))) {
                CHAR_Follow(pChar, PLAYER_pActivePlayer);
            } else {
                CHAR_StartActionNext(pChar);
            }
            return;
        }
        if (TRIAL_IsEnemy(pChar)) { /* PORT: comes from wherever it is */
            pEnemy = TRIAL_Chase(pChar);
            if (pEnemy == NULL) {
                return;
            }
            HATESYSTEM_Add(pChar, pEnemy, pChar->nLevel + 10);
            CHAR_ProcessAIOnCombat(pChar, 1);
            return;
        }
        if (TRUESIGHT_IsSearching(pChar)) { /* PORT: stays where it has lost somebody */
            pChar->nAIWait = 0;
        }
        if (pChar->nAIWait != 0) {
            pChar->nAIWait--;
            CHAR_Flee(pChar, PLAYER_pActivePlayer);
            return;
        }
        pEnemy = CHAR_LookAroundEnemy(pChar);
        if (pEnemy == NULL) {
            CHAR_Wander(pChar);
            return;
        }
        HATESYSTEM_Add(pChar, pEnemy, pChar->nLevel + 10);
        nMoment = 1;
    }
    /* PORT: see above; walks about meanwhile, it must not look frozen */
    if (nMoment == 0 && pChar->nAIWait != 0 && MASTERMODE_IsFoe(pChar) && !EVADE_IsHurt(pChar)) {
        pChar->nAIWait--;
        CHAR_Wander(pChar);
        return;
    }
    CHAR_ProcessAIOnCombat(pChar, nMoment);
}

/* 0x0019f990 size 292 : a boss does something while it dies; it strikes in the hit frame */
void CHAR_ProcessAIDying(CHAR *pChar)
{
    const ANIMATIONDEFINEBASE_Record *pDefine;
    const ACT *pAct;

    if (pChar->nStateFrame == 0 && (pChar->nType != CHAR_TYPE_MONSTER || pChar->nID > 2)) {
        CHAR_ProcessAIOnCombat(pChar, 2);
    }
    pAct = pChar->pAction;
    if (pAct == NULL || pAct->nAnimation < 0) {
        return;
    }
    pDefine = ANIMATIONDEFINEBASE_GET(pAct->nAnimation);
    CHAR_SetFrameNum(pChar, pChar->nActFrame + 1);
    if ((ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) != 0 && pChar->nActFrame == 0 &&
        pDefine->nCasterEffect != -1) {
        CHAR_AddActEffect(pChar, pChar, pDefine->nCasterEffect);
    }
    if (pChar->nActFrame == pDefine->nHitFrame) {
        CHAR_ProcessAction(pChar);
        pChar->nActHitCount++;
        pChar->nFlags &= (uint8_t)~CHAR_FLAG_SKILL;
    }
}
