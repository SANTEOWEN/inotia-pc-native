/* char_act.c - CHAR: beginning, repeating and ending actions, and CHAR_Process,
 * what a character does in one frame. */
#include "game/char/char.h"

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/char/bossparry.h"
#include "game/char/truesight.h"
#include "game/core/map.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/gobj.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/sys/math.h"

/* ---- setting an action --------------------------------------------------------------- */

/* 0x0018bec0 size 252 */
void CHAR_SetActionID(CHAR *pChar, int nActID, CHAR *pTarget)
{
    CHAR_SetAction(pChar, CHAR_FindAction(pChar, nActID), pTarget);
}

/* Which blow follows (name invented): the chance of a double attack or of a
 * chain attack, else the three blows of the default attack in turn. */
static ACT *char_PickAttack(CHAR *pChar, ACT *pAct)
{
    int nActID = -1;
    ACT *pOther;

    if (CHAR_IsDoubleAttackOn(pChar)) {
        if (MATH_GetRandom(1, 999) < CHAR_GetAttr(pChar, CHAR_ATTR_LEFT_DAMAGE_RATE)) {
            nActID = ACT_DOUBLE_ATTACK;
        }
    }
    if (nActID < 0 && CHAR_GetAttr(pChar, CHAR_ATTR_CHAIN_RATE) > 0) {
        if (MATH_GetRandom(1, 999) < CHAR_GetAttr(pChar, CHAR_ATTR_CHAIN_RATE)) {
            nActID = ACT_CHAIN_ATTACK;
        }
    }
    if (nActID >= 0) {
        pOther = CHAR_FindActionSure(pChar, nActID);
        return pOther != NULL ? pOther : pAct;
    }
    if (pChar->pAction == NULL || pChar->pAction->nID < 5 || pChar->pAction->nID > ACT_COMBO3) {
        pChar->nCombo = 0;
        pOther = pChar->pDefaultAttack;
    } else {
        pChar->nCombo = (uint8_t)((pChar->nCombo + 1) % 3);
        pOther = pChar->nCombo == 0 ? pChar->pDefaultAttack
                                    : CHAR_FindActionSure(pChar, pChar->nCombo == 1 ? ACT_COMBO2 : ACT_COMBO3);
    }
    return pOther != NULL && pOther->nAnimation >= 0 ? pOther : pAct;
}

/* 0x0018bfbc size 1788 */
void CHAR_SetAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    int bWalk;

    if (pAct == NULL || pAct->nAnimation == ACT_ANIMATION_NONE) {
        return;
    }
    bWalk = CHAR_IsActionWalk(pChar, pAct);
    if (bWalk && CHAR_IsNoMove(pChar)) {
        CHAR_SetActionID(pChar, ACT_STAND, pTarget);
        return;
    }
    if (!bWalk && pChar->pAction != NULL && CHAR_IsCurrentActionWalk(pChar)) {
        CHAR_RemovePath(pChar);
        if ((pChar->nX & 7) || (pChar->nY & 7)) {
            pChar->bWaitCoord = 1;
            return;
        }
    }
    if (!bWalk || !pChar->bActionPending) {
        pChar->bActionPending = 0;
        CHAR_SetNextAction(pChar, pAct, pTarget);
    }
    if (pChar->pDefaultAttack == pAct || (ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_ATTACK)) {
        pAct = char_PickAttack(pChar, pAct);
    }

    pChar->pAction = pAct;
    pChar->nActFrame = 0;
    pChar->bActFrameNew = 1;
    pChar->nActHitCount = 0;
    pChar->pTarget = pTarget;
    pChar->bActStart = 1;
    if (pTarget != NULL && ACTDATABASE_GET(pAct->nID)->nType == ACT_TARGET_ENEMY) {
        CHAR_SetDirection(pChar, UTIL_GetDirection(pChar->nX, pChar->nY, pTarget->nX, pTarget->nY));
    }
    if (ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) {
        int nMana = ACT_GetMana(pChar, pAct->nID, pAct->nLevel);
        int nRate = CHAR_GetAttr(pChar, CHAR_ATTR_MANA_COST_RATE) -
                    CHAR_GetAttr(pChar, CHAR_ATTR_MANA_COST_CUT);

        if (nRate != 1000) {
            nMana = nRate * nMana / 1000;
        }
        pChar->nMana -= nMana;
        CHAR_SetActionNextTime(pChar, pAct);
        pChar->nFlags |= CHAR_FLAG_SKILL;
    } else {
        pChar->nFlags &= (uint8_t)~CHAR_FLAG_SKILL;
    }
}

/* 0x0018c6b8 size 180 : the event script says itself what comes next */
void CHAR_SetActionForEvent(CHAR *pChar, ACT *pAct)
{
    CHAR_SetAction(pChar, pAct, pChar->pTarget);
    if (ACTDATABASE_GET(pAct->nID)->nTarget != ACT_NEXT_AGAIN) {
        pChar->pNextAction = CHAR_FindAction(pChar, ACT_STAND);
    }
}

/* 0x0018c808 size 412 */
void CHAR_SetNextAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    ACT *pNext;

    switch (ACTDATABASE_GET(pAct->nID)->nTarget) {
    case ACT_NEXT_SAME: {
        ACT *pNow = pChar->pAction;

        if (pNow != NULL && (pNow == pChar->pDefaultAttack ||
                             (ACTDATABASE_GET(pNow->nID)->nFlags & (ACT_FLAG_ATTACK | ACT_FLAG_SKILL)))) {
            pNext = pChar->pDefaultAttack;
        } else {
            pNext = CHAR_FindAction(pChar, ACT_STAND);
        }
        break;
    }
    case ACT_NEXT_AGAIN:
        pNext = pAct;
        break;
    case ACT_NEXT_STAND:
        pNext = CHAR_FindAction(pChar, ACT_STAND);
        break;
    case ACT_NEXT_ATTACK:
        pNext = pChar->pDefaultAttack;
        break;
    default:
        return;
    }
    pChar->pNextAction = pNext;
    pChar->pNextTarget = pTarget;
}

/* 0x0018cc88 size 16 */
void CHAR_SetFrameNum(CHAR *pChar, int nFrame)
{
    pChar->nActFrame = (int8_t)nFrame;
    pChar->bActFrameNew = 1;
}

/* 0x0018cd10 size 224 */
void CHAR_SetActionNextTime(CHAR *pChar, ACT *pAct)
{
    pAct->nNextTime = (uint64_t)(g_nGlobalCoolTimeCount + CHAR_GetActionCoolTime(pChar, pAct));
}

/* ---- questions ------------------------------------------------------------------------- */

/* 0x0018c9a4 size 96 */
int CHAR_IsActionWalk(CHAR *pChar, const ACT *pAct)
{
    return pAct->nID == CHAR_GetTownActID(pChar, ACT_WALK);
}

/* 0x0018cad4 size 80 */
int CHAR_IsCurrentActionWalk(CHAR *pChar)
{
    int nActID = pChar->pAction->nID;

    if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_COSTUME) {
        return nActID == ACT_WALK || nActID == ACT_WALK_TOWN;
    }
    return nActID == ACT_WALK;
}

/* 0x0018f8cc size 96 */
int CHAR_IsCurrentActionStand(CHAR *pChar)
{
    return pChar->pAction->nID == CHAR_GetTownActID(pChar, ACT_STAND);
}

/* 0x0018e490 size 20 */
int CHAR_IsInStateGroup(const CHAR *pChar, int nStateMask)
{
    return (pChar->nStateMask & (uint64_t)(int64_t)nStateMask) != 0;
}

/* 0x0018d0d8 size 136 */
int CHAR_GetActDistance(CHAR *pChar, const ACT *pAct)
{
    return ACTDATABASE_GET(pAct->nID)->nRange + CHAR_GetAttr(pChar, CHAR_ATTR_ACT_RANGE);
}

/* ---- starting an action, walking up to the target first -------------------------------- */

/* 0x0018cdf0 size 744 */
int CHAR_BeginAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    int nDistance;

    if (pChar == NULL) {
        return 0; /* the original writes through the null pointer */
    }
    if (pAct == NULL || pTarget == NULL) {
        pChar->bActionPending = 0;
        return 0;
    }
    nDistance = CHAR_GetActDistance(pChar, pAct);
    if (CHAR_GetDistance(pChar, pTarget) <= nDistance) {
        pChar->bActionPending = 0;
        CHAR_SetDirection(pChar, UTIL_GetDirection(pChar->nX, pChar->nY, pTarget->nX, pTarget->nY));
        CHAR_SetAction(pChar, pAct, pTarget);
        return 1;
    }
    if (CHAR_IsInStateGroup(pChar, 1 << CHARSTATE_NO_CHASE) ||
        !CHAR_SearchPathAsTargetAndNotify(pChar, pTarget, nDistance, pChar->pfnMoveEnd)) {
        CHAR_SetActionID(pChar, ACT_STAND, pTarget);
        return 0;
    }
    pChar->pNextAction = pAct;
    pChar->bActionPending = 1;
    pChar->pNextTarget = pTarget;
    CHAR_SetActionID(pChar, ACT_WALK, pTarget);
    return 1;
}

/* 0x0018d2b0 size 172 */
int CHAR_BeginActionID(CHAR *pChar, int nActID, CHAR *pTarget)
{
    return CHAR_BeginAction(pChar, CHAR_FindAction(pChar, nActID), pTarget);
}

/* pAct, or the default attack while pAct cools down (name invented) */
static ACT *char_GetReadyAction(const CHAR *pChar, ACT *pAct)
{
    if ((ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) &&
        (uint64_t)g_nGlobalCoolTimeCount < pAct->nNextTime) {
        return pChar->pDefaultAttack;
    }
    return pAct;
}

/* 0x0018e4a4 size 728 : bNear: the target the player is looking at goes first */
int CHAR_StartActionEx(CHAR *pChar, ACT *pAct, int bNear)
{
    CHAR *pTarget;

    if (pChar == NULL || pAct == NULL) {
        return 0;
    }
    pTarget = pChar->pForcedTarget;
    if (pTarget != NULL) {
        if (pTarget->nState == CHAR_STATE_NORMAL) {
            CHAR_SetTarget(pChar, pTarget);
            pChar->pForcedTarget = NULL;
        } else {
            pTarget = NULL;
        }
    }
    switch (ACTDATABASE_GET(pAct->nID)->nType) {
    case ACT_TARGET_NEAR: {
        CHAR *pFound = NULL;

        if (CHAR_MakeTargetList(pChar, NULL, pChar->nX, pChar->nY, ACT_TARGET_NEAR,
                                CHAR_GetActDistance(pChar, pAct), &pFound, 1) <= 0) {
            if (pChar->pNextAction == NULL) {
                CHAR_SetActionID(pChar, ACT_STAND, NULL);
                return 0;
            }
            CHAR_StartActionEx(pChar, char_GetReadyAction(pChar, pChar->pNextAction), 0);
            return 0;
        }
        pTarget = pFound;
        break;
    }
    case ACT_TARGET_ENEMY:
        if (pTarget == NULL) {
            pTarget = CHAR_GetEnemyTarget(pChar, pAct, bNear);
        }
        if (pTarget == NULL) {
            CHAR_SetActionID(pChar, ACT_STAND, NULL);
            return 0;
        }
        if (PLAYER_pActivePlayer == pChar) {
            if (pTarget == PLAYER_pGazeTarget) {
                PLAYER_pGazeTarget = NULL;
            }
            if (pTarget != pChar->pTarget || pTarget != SCROLLTEXT_Target.pTarget) {
                SCROLLTEXT_Initialize(&SCROLLTEXT_Target);
                SCROLLTEXT_SetTarget(pTarget);
            }
        }
        return CHAR_BeginAction(pChar, pAct, pTarget);
    default:
        pTarget = pChar->pTarget;
        break;
    }
    pChar->bActionPending = 0;
    CHAR_SetAction(pChar, pAct, pTarget);
    return 1;
}

/* 0x0019b6fc size 8 */
int CHAR_StartAction(CHAR *pChar, ACT *pAct)
{
    return CHAR_StartActionEx(pChar, pAct, 0);
}

/* 0x0019b704 size 160 */
int CHAR_StartActionID(CHAR *pChar, int nActID)
{
    return CHAR_StartActionEx(pChar, CHAR_FindAction(pChar, nActID), 0);
}

/* 0x0018f6c0 size 164 */
int CHAR_StartActionNext(CHAR *pChar)
{
    if (pChar == NULL) {
        return 0;
    }
    if (pChar->pNextAction == NULL) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return 0;
    }
    return CHAR_StartActionEx(pChar, char_GetReadyAction(pChar, pChar->pNextAction), 0);
}

/* ---- combat mode -------------------------------------------------------------------------- */

/* 0x00190bdc size 68 */
void CHAR_SetCombatOn(CHAR *pChar)
{
    pChar->nFlags |= CHAR_FLAG_COMBAT;
    if (!pChar->ai.bCombat) {
        pChar->ai.bCombat = 1;
        pChar->ai.nCombatTime = (int32_t)CS_knlCurrentTime();
    }
}

/* 0x0018f764 size 60 */
void CHAR_StopCombat(CHAR *pChar)
{
    pChar->ai.bCombat = 0;
    pChar->nFlags &= (uint8_t)~CHAR_FLAG_COMBAT;
    HATESYSTEM_RemoveWho(pChar);
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
}

/* 0x00197ae8 size 116 */
int CHAR_CanBeActive(CHAR *pChar)
{
    return pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && CHAR_GetPartyIndex(pChar) != -1 &&
           !CHARSTATESYSTEM_IsNoActive((int)pChar->nStateMask);
}

/* ---- one frame ------------------------------------------------------------------------------ */

/* The character is out of life (name invented). */
static void char_ProcessDeath(CHAR *pChar)
{
    if (pChar->nMercenarySlot >= 1) {
        CHAR_SetDirection(pChar, DIR_DOWN);
        CHAR_FindActionSure(pChar, ACT_FALL);
        CHAR_SetActionID(pChar, ACT_FALL, NULL);
    }
    CHAR_SetSituation(pChar, CHAR_STATE_DYING);
}

/* (name invented) */
static void char_ProcessStates(CHAR *pChar)
{
    CHARSTATE *pPrev = NULL;
    CHARSTATE *pState = pChar->pStateList;

    while (pState != NULL) {
        int nID = pState->nID;

        if (pState->nFrame <= pState->nDuration) {
            pState->nFrame++;
            pPrev = pState;
            pState = pState->pNext;
            continue;
        }
        if (nID == CHARSTATE_SUMMONED) {
            CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
        }
        CHAR_ResetAttributeFromCharState(pChar, nID);
        pChar->nStateMask &= ~(1ull << nID);
        pState = CHARSTATELIST_RemoveNode(&pChar->pStateList, pPrev, pState);
    }
}

static void char_AddEffectID(CHAR *pChar, int nEffectID)
{
    EFFECT *pEffect = EFFECTPOOL_Allocate();

    if (pEffect != NULL) {
        pEffect->nFrame = 0;
        pEffect->nEffectID = (int16_t)nEffectID;
        EFFECTLIST_AddHead(&pChar->pEffectList, pEffect);
    }
}

/* What happens when a buff has run out (name invented). */
static void char_ProcessBuffEnd(CHAR *pChar, BUFF *pBuff)
{
    ACT *pAct = NULL;

    if (pBuff->nID == BUFF_BOMB && !MONSTERAI_RunAIProc(pChar, &pChar->ai, &pAct)) {
        pChar->nLife = 0;
        CHAR_AddActEffect(pChar, pChar, 0x28c);
    }
    if (pBuff->nID == BUFF_DOOM) {
        pChar->nLife = 0;
        CHAR_SetSituation(pChar, CHAR_STATE_DYING);
    }
    CHAR_InitializeFromBuff(pChar, pBuff, 0);
}

/* 1: the character is frozen (name invented). */
static int char_ProcessBuffs(CHAR *pChar)
{
    BUFF *pPrev = NULL;
    BUFF *pBuff = pChar->pBuffList;
    int bFrozen = 0;

    while (pBuff != NULL) {
        const BUFFDATABASE_Record *pData = BUFFDATABASE_GET(pBuff->nID);

        if (pData->nType & 2) {
            int nTick = pData->nTick * 0x18006 >> 16; /* tenths of a second to frames */

            if (nTick != 0 ? (uint16_t)pBuff->nFrame % nTick == 0 : pBuff->nFrame == 0) {
                CHAR_ApplyDot(pChar, pBuff);
            }
        }
        if ((uint16_t)pBuff->nFrame > (uint16_t)pBuff->nDuration) {
            char_ProcessBuffEnd(pChar, pBuff);
            pBuff = BUFFPOOL_RemoveNode(&pChar->pBuffList, pPrev, pBuff);
            continue;
        }
        pBuff->nFrame++;
        if (pBuff->nID == 0x1a && (uint16_t)pBuff->nFrame % 10 == 0) {
            char_AddEffectID(pChar, 0x1e);
            char_AddEffectID(pChar, 0x1c4);
        } else if (pBuff->nID == 0x22) {
            if ((uint16_t)pBuff->nFrame % 25 == 0) {
                CHAR_AddActEffect(pChar, pChar, 0x1f9);
            }
            if ((uint16_t)pBuff->nFrame % 15 == 0) {
                CHAR_AddActEffect(pChar, pChar, 0xc1);
            }
        } else if (pBuff->nID == BUFF_DEMON_MANA) { /* PORT: as with 0x22, and a cross */
            if ((uint16_t)pBuff->nFrame % 15 == 0) {
                CHAR_AddActEffect(pChar, pChar, EFFECT_MANA);
            }
            if ((uint16_t)pBuff->nFrame % 45 == 0) {
                CHAR_ShowDemonMana(pChar);
            }
        } else if (pBuff->nID == BUFF_FROZEN) {
            bFrozen = 1;
        }
        pPrev = pBuff;
        pBuff = pBuff->pNext;
    }
    return bFrozen;
}

static void char_NextAniFrame(CHAR *pChar)
{
    int nFrameCount = pChar->pAction->nFrameCount;

    pChar->nAniFrame = (int8_t)(nFrameCount != 0 ? (pChar->nAniFrame + 1) % nFrameCount : pChar->nAniFrame + 1);
}

/* A frame of walking (name invented). */
static void char_ProcessWalk(CHAR *pChar)
{
    if (pChar->nControl == CHAR_CONTROL_PLAYER && KEY_bPressed) {
        CHAR_RemovePath(pChar); /* the keys move the character */
        return;
    }
    if (pChar->pPath != NULL) {
        if (CHAR_MoveAsPath(pChar)) {
            if (CHAR_HasExtraStep(pChar)) { /* PORT */
                CHAR_MoveAsPath(pChar);
            }
            char_NextAniFrame(pChar);
            return;
        }
        CHAR_RemovePath(pChar);
    }
    /* there: now what it came for, unless an enemy has calmed down */
    if (pChar->bActionPending &&
        ((PLAYER_pActivePlayer != NULL && pChar->nTeam == PLAYER_pActivePlayer->nTeam) ||
         HATESYSTEM_Find(pChar, pChar->pNextTarget) >= 0)) {
        /* PORT: two of the party who got to an enemy in the same place */
        if (pChar->nControl != CHAR_CONTROL_PLAYER && CHAR_IsHostile(pChar, pChar->pNextTarget) &&
            CHAR_StepApart(pChar, pChar->pNextTarget, CHAR_GetActDistance(pChar, pChar->pNextAction))) {
            return;
        }
        CHAR_BeginAction(pChar, pChar->pNextAction, pChar->pNextTarget);
        return;
    }
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    if (pChar->pfnMoveEnd != NULL) {
        pChar->pfnMoveEnd(pChar);
        pChar->pfnMoveEnd = NULL;
    }
}

/* The effects of the action's animation that start in this frame (name
 * invented). */
static void char_ProcessActEffects(CHAR *pChar, int nActID, const ANIMATIONDEFINEBASE_Record *pDefine)
{
    uint8_t bFlip;
    int i;

    if (pChar->nActFrame == pDefine->nEffectFrame) {
        int nDirection = UTIL_GetDirectionFrameEx(1, pChar->nDirection, (uint8_t)pChar->nDirection3, &bFlip);

        for (i = 0; i < 4; i++) {
            EFFECTSYSTEM_AddEffectEx(pDefine->nEffect[i], pChar->nX, pChar->nY, nDirection, bFlip);
        }
    }
    if (pChar->nActFrame == pDefine->nEffect2Frame) {
        CHAR *apTarget[16];
        int nCount = CHAR_MakeTargetList(pChar, pChar->pTarget, pChar->nX, pChar->nY, pDefine->nEffect2Target,
                                         ACTDATABASE_GET(nActID)->nRange, apTarget, 16);

        for (i = 0; i < nCount; i++) {
            UTIL_GetDirectionFrameEx(1, apTarget[i]->nDirection, (uint8_t)apTarget[i]->nDirection3, &bFlip);
            EFFECTSYSTEM_AddEffectEx(pDefine->nEffect2, apTarget[i]->nX, apTarget[i]->nY, 0, bFlip);
        }
    }
}

/* A frame of what is not walking (name invented). */
static void char_ProcessCurrentAction(CHAR *pChar, ACT *pAct)
{
    const ANIMATIONDEFINEBASE_Record *pDefine =
        pAct->nAnimation >= 0 ? ANIMATIONDEFINEBASE_GET(pAct->nAnimation) : NULL;

    switch (pAct->nID) {
    case ACT_DOUBLE_ATTACK:
        CHAR_ProcessDoubleAttack(pChar);
        break;
    case 0x17:
    case 0x41:
    case 0x56:
        CHAR_ProcessShieldBash(pChar);
        break;
    case 0x19:
        CHAR_ProcessSwordDancingOfDeath(pChar);
        break;
    case 0x23:
        CHAR_ProcessShowerHitting(pChar);
        break;
    case 0x27:
        CHAR_ProcessDarknessAssault(pChar);
        break;
    case 0x32:
        CHAR_ProcessFingerOfPain(pChar);
        break;
    case 0x36:
        CHAR_ProcessHellFire(pChar);
        break;
    case 0x46:
    case 0x9c:
        CHAR_ProcessWheelWind(pChar);
        break;
    case 0x54:
        CHAR_ProcessShinyLight(pChar);
        break;
    case 0x60:
        CHAR_ProcessMultiflyShoot(pChar);
        break;
    case 0xa3:
        CHAR_ProcessThunder(pChar);
        break;
    case 0xa5:
        CHAR_ProcessDeadSpace(pChar);
        break;
    case 0xb1:
    case 0xb2:
        CHAR_ProcessMeteo(pChar, pAct->nID);
        break;
    default:
        if (pDefine == NULL) {
            break;
        }
        if ((ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) && pChar->nActFrame == 0 &&
            pDefine->nCasterEffect != -1) {
            CHAR_AddActEffect(pChar, pChar, pDefine->nCasterEffect);
        }
        if (pChar->nActFrame == pDefine->nHitFrame) {
            CHAR_ProcessAction(pChar);
            pChar->nActHitCount++;
            pChar->nFlags &= (uint8_t)~CHAR_FLAG_SKILL;
        }
        break;
    }
    if (pDefine != NULL) {
        char_ProcessActEffects(pChar, pAct->nID, pDefine);
    }
}

/* 0x0019e3f0 size 3156 */
void CHAR_Process(CHAR *pChar)
{
    ACT *pAct;

    CHAR_CheckActivePlayerNear(pChar);
    if (pChar->nLife < 1) {
        if (GAMESTATE_nState != 1 || CHAR_GetPartyIndex(pChar) == -1) {
            char_ProcessDeath(pChar);
            return;
        }
        pChar->nLife = 1; /* nobody of the party dies during an event */
    }
    if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_AREA) {
        CHAR_SetFrameNum(pChar, pChar->nActFrame + 1);
        if (pChar->nActFrame >= SNASYS_GetFrameSize(10, CHAR_GetAnimationType(pChar))) {
            CHAR_SetFrameNum(pChar, 0);
        }
        return;
    }
    TRUESIGHT_Process(pChar); /* PORT */
    char_ProcessStates(pChar);
    if (GAMESTATE_nState != 1 && char_ProcessBuffs(pChar)) {
        return;
    }
    if (BOSSPARRY_Process(pChar)) { /* PORT: winds up, or is open after a parry */
        return;
    }
    pAct = pChar->pAction;
    if (pAct == NULL) {
        return;
    }
    if (!pChar->bWaitCoord) {
        if (CHAR_IsActionWalk(pChar, pAct)) {
            char_ProcessWalk(pChar);
            return;
        }
        if (pChar->bOnWater && (g_nGlobalFrame & 3) == 0) {
            GOBJ *pSplash = GOBJPOOL_Allocate();

            if (pSplash != NULL) {
                pSplash->nType = 0;
                pSplash->nX = pChar->nX;
                pSplash->nY = pChar->nY;
                GOBJLIST_AddHead(&GOBJPOOL_pListUsed, pSplash);
            }
        }
    } else if ((pChar->nX & 7) == 0 && (pChar->nY & 7) == 0) {
        pChar->bWaitCoord = 0;
        CHAR_StartActionNext(pChar);
    } else {
        if (CHAR_IsActionWalk(pChar, pAct)) {
            char_NextAniFrame(pChar);
        } else {
            CHAR_SetActionID(pChar, ACT_WALK, pChar->pTarget);
        }
        CHAR_MoveOnWaitCoord(pChar);
    }

    if (!pChar->bActStart) {
        int nLookFrame = -1;

        CHAR_SetFrameNum(pChar, pChar->nActFrame + 1);
        if (PLAYER_pActivePlayer != pChar && pChar->nMercenarySlot >= 0 && CHAR_IsCurrentActionStand(pChar) &&
            (pChar->nActFrame == 4 || pChar->nActFrame == 7 || pChar->nActFrame == 10)) {
            nLookFrame = pChar->nActFrame;
        }
        if (CHAR_GetAnimationFrame(pChar) < 0) {
            CHAR_ProcessAI(pChar);
            pAct = pChar->pAction;
            if (pAct->nID == ACT_STAND && nLookFrame >= 0) {
                CHAR_SetFrameNum(pChar, nLookFrame); /* goes on standing */
                pChar->bActStart = 0;
            }
        }
    }
    char_ProcessCurrentAction(pChar, pAct);
    pChar->bActStart = 0;
}

/* 0x0019fab4 size 332 */
void CHAR_ProcessDying(CHAR *pChar)
{
    static const uint16_t s_aAnimation[3] = {0x81b, 0x81d, 0x84a};
    int nFrames = 10;

    if (pChar->nType == CHAR_TYPE_MONSTER && pChar->nID < 3) {
        nFrames = SNASYS_GetFrameSize(4, s_aAnimation[pChar->nID]);
    } else if (pChar->nMercenarySlot >= 1) {
        int nFall = SNASYS_GetFrameSize(6, 0xf7c);

        nFrames = nFall + 10;
        if (pChar->nStateFrame == 1) {
            INSTANTMSGSYSTEM_Add(2, MEMORYTEXT_GetText(TEXTDATABASE_GET(0x78)->nText), 0, 0, 0, nFall + 5, 0,
                                 pChar);
        }
    }
    CHAR_ProcessAIDying(pChar);
    pChar->nStateFrame++;
    if (pChar->nStateFrame > nFrames) {
        CHARSYSTEM_Die(pChar);
    }
}
