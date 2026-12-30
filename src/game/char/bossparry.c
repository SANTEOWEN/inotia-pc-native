/* bossparry.c - see bossparry.h. */
#include "game/char/bossparry.h"

#include <stddef.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/state/clet.h"
#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/item/acttrans.h"
#include "game/state/state.h"
#include "game/sys/math.h"

#define FRAMES_PER_SECOND 15
#define WAIT_MIN    (4 * FRAMES_PER_SECOND)
#define WAIT_MAX    (8 * FRAMES_PER_SECOND)
#define WAIT_PARTY  (4 * FRAMES_PER_SECOND) /* between two of different bosses */
#define FLIGHT_MAX  45
#define REACH_MORE  1 /* its reach is not measured to the pixel */

#define STATES_HELPLESS 0x11c /* asleep, stunned, frightened, 8 */

static BOSSPARRY s_aParry[CHARSYSTEM_POOL_SIZE];
static uint64_t  s_nReadyTime; /* g_nGlobalCoolTimeCount */
static uint64_t  s_nMissTime;

static BOSSPARRY *bossparry_Get(const CHAR *pChar)
{
    return pChar >= CHARSYSTEM_pPool && pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE
               ? &s_aParry[pChar - CHARSYSTEM_pPool]
               : NULL;
}

static int bossparry_IsBoss(const CHAR *pChar)
{
    return MASTERMODE_IsFoe(pChar) && MASTERMODE_IsBoss(pChar);
}

void BOSSPARRY_Reset(const CHAR *pChar)
{
    BOSSPARRY *p = bossparry_Get(pChar);

    if (p != NULL) {
        memset(p, 0, sizeof *p);
    }
}

static void bossparry_Next(BOSSPARRY *p)
{
    p->bWarns = 0;
    p->bStruck = 0;
    p->bLate = 0;
    p->pTarget = NULL;
    p->nBlow = (uint8_t)MATH_GetRandom(0, BOSSBLOW_COUNT - 1);
    p->nWait = (int16_t)MATH_GetRandom(WAIT_MIN, WAIT_MAX);
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (&s_aParry[i] != p && s_aParry[i].bStarted && !s_aParry[i].bWarns) {
            s_aParry[i].nWait = (int16_t)MATH_Max(s_aParry[i].nWait, WAIT_PARTY);
        }
    }
}

/* Frames of its attack before the one that strikes, -1 when that is over or it does something else */
static int bossparry_GetFrames(const CHAR *pChar)
{
    const ACT *pAct = pChar->pAction;

    if (pAct == NULL || pAct != pChar->pDefaultAttack || pAct->nAnimation < 0) {
        return -1;
    }
    if (bossparry_Get(pChar)->bLate) {
        return 0;
    }
    if (pChar->nActHitCount != 0) {
        return -1;
    }
    return ANIMATIONDEFINEBASE_GET(pAct->nAnimation)->nHitFrame - pChar->nActFrame;
}

static int bossparry_IsOnItsWay(const CHAR *pChar)
{
    for (int i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++) {
        if ((ACTTRANSSYSTEM_nUsedInfo >> i & 1) && ACTTRANSSYSTEM_pPool[i].pChar == pChar) {
            return 1;
        }
    }
    return 0;
}

static void bossparry_RemoveShots(const CHAR *pChar)
{
    for (int i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++) {
        if ((ACTTRANSSYSTEM_nUsedInfo >> i & 1) && ACTTRANSSYSTEM_pPool[i].pChar == pChar) {
            ACTTRANSSYSTEM_Free(i);
        }
    }
}

/* One warning at a time, or the player could not tell whom to parry */
static int bossparry_IsAnyWarning(void)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (s_aParry[i].bWarns && CHARSYSTEM_pPool[i].nState == CHAR_STATE_NORMAL && CHARSYSTEM_pPool[i].nLife > 0) {
            return 1;
        }
    }
    return 0;
}

static void bossparry_Warn(CHAR *pChar, BOSSPARRY *p, int bLate)
{
    CHAR *pTarget = pChar->pTarget;

    if (bossparry_GetFrames(pChar) < !bLate || pTarget == NULL || CHAR_GetPartyIndex(pTarget) < 0 ||
        bossparry_IsAnyWarning()) {
        return;
    }
    p->bWarns = 1;
    p->bLate = (uint8_t)bLate;
    p->bStruck = 0;
    p->pTarget = pTarget;
    p->nWarn = (int16_t)MATH_Max(BOSSPARRY_WARN, bossparry_GetFrames(pChar));
}

int BOSSPARRY_Process(CHAR *pChar)
{
    BOSSPARRY *p = bossparry_Get(pChar);

    if (p == NULL || GAMESTATE_nState == 1 || !bossparry_IsBoss(pChar)) {
        return 0;
    }
    if (p->nOpen > 0) {
        p->nOpen--;
        p->nParried++;
        return 1;
    }
    if (!p->bStarted) {
        if (pChar->nFlags & CHAR_FLAG_COMBAT) {
            p->bStarted = 1;
            bossparry_Next(p);
        }
        return 0;
    }
    if (p->bWarns && p->bStruck) { /* it is over when it has landed */
        if (--p->nFlight <= 0 || !bossparry_IsOnItsWay(pChar)) {
            bossparry_Next(p);
        }
        return 0;
    }
    if (p->bWarns && ((pChar->nStateMask & STATES_HELPLESS) || pChar->pTarget != p->pTarget ||
                      p->pTarget->nState != CHAR_STATE_NORMAL || bossparry_GetFrames(pChar) < !p->bLate)) {
        p->bWarns = 0;
        p->bLate = 0; /* broken off; it winds up again */
        p->nWait = FRAMES_PER_SECOND;
    }
    if (!p->bWarns) {
        if (p->nWait > 0) {
            p->nWait--;
        } else {
            bossparry_Warn(pChar, p, 0);
        }
    }
    if (!p->bWarns) {
        return 0;
    }
    p->nWarn--;
    if (p->bLate && p->nWarn <= 0) {
        CHAR_ProcessAction(pChar);
        return 0;
    }
    return p->nWarn + 1 > bossparry_GetFrames(pChar);
}

int BOSSPARRY_OnStrike(CHAR *pChar)
{
    BOSSPARRY *p = bossparry_Get(pChar);

    if (p == NULL || p->bStruck || pChar->pAction != pChar->pDefaultAttack || GAMESTATE_nState == 1) {
        return 0;
    }
    if (!p->bWarns) {
        if (p->bStarted && p->nWait <= 0 && pChar->pAction->nAnimation >= 0 &&
            ANIMATIONDEFINEBASE_GET(pChar->pAction->nAnimation)->nHitFrame < 1) {
            bossparry_Warn(pChar, p, 1);
        }
        return p->bWarns;
    }
    p->bStruck = 1;
    p->nWarn = 0;
    p->nFlight = FLIGHT_MAX;
    if (ACTDATABASE_GET(pChar->pAction->nID)->nProcess != 2 &&
        CHAR_GetDistance(pChar, p->pTarget) > CHAR_GetActDistance(pChar, pChar->pAction) + REACH_MORE) {
        CHAR_SuccessOnMiss(pChar, p->pTarget);
        return 1;
    }
    return 0;
}

int BOSSPARRY_Take(CHAR *pChar, const CHAR *pTarget)
{
    BOSSPARRY *p = bossparry_Get(pChar);
    int nBlow;

    if (p == NULL || !p->bWarns || !p->bStruck || p->pTarget != pTarget) {
        return -1;
    }
    nBlow = p->nBlow;
    bossparry_Next(p);
    return nBlow;
}

int BOSSPARRY_Press(void)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;
    CHAR *pHero = PLAYER_pActivePlayer;

    if (!MASTERMODE_IsOn() || pHero == NULL || pHero->nState != CHAR_STATE_NORMAL ||
        CHAR_IsInStateGroup(pHero, STATES_HELPLESS) || BOSSPARRY_GetCoolTime() > 0) {
        return 0;
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        BOSSPARRY *p = &s_aParry[i];
        CHAR *pBoss = &CHARSYSTEM_pPool[i];

        if (!p->bWarns || p->nBlow != BOSSBLOW_STUN || pBoss->nState != CHAR_STATE_NORMAL) {
            continue;
        }
        CHAR_AddDefaultAttackSound(pBoss, p->pTarget, CHAR_HIT_PARRY);
        CHAR_AddActEffect(pHero, pBoss, 0x52);
        MAP_SetShake(1);
        bossparry_RemoveShots(pBoss);
        CHAR_RemovePath(pBoss);
        CHAR_SetActionID(pBoss, ACT_STAND, NULL);
        bossparry_Next(p);
        p->nOpen = BOSSPARRY_OPEN;
        p->bCounter = 1;
        p->nParried = 0;
        return 1;
    }
    s_nReadyTime = nTime + BOSSPARRY_COOLTIME;
    s_nMissTime = nTime;
    return 0;
}

int BOSSPARRY_GetCoolTime(void)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;

    /* the count begins anew with another game */
    return nTime < s_nReadyTime && s_nReadyTime - nTime <= BOSSPARRY_COOLTIME ? (int)(s_nReadyTime - nTime) : 0;
}

int BOSSPARRY_GetMissed(void)
{
    return BOSSPARRY_GetCoolTime() > 0 ? BOSSPARRY_COOLTIME - BOSSPARRY_GetCoolTime() : 1000;
}

int BOSSPARRY_IsFight(void)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (s_aParry[i].bStarted && pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0 &&
            (pChar->nFlags & CHAR_FLAG_COMBAT) && bossparry_IsBoss(pChar)) {
            return 1;
        }
    }
    return 0;
}

int BOSSPARRY_TakeCounter(const CHAR *pChar, const CHAR *pTarget)
{
    BOSSPARRY *p = bossparry_Get(pTarget);

    if (p == NULL || p->nOpen <= 0 || !p->bCounter || pChar != PLAYER_pActivePlayer) {
        return 0;
    }
    p->bCounter = 0;
    return 1;
}

int BOSSPARRY_CanWarn(const CHAR *pChar)
{
    return pChar->pDefaultAttack != NULL && pChar->pDefaultAttack->nAnimation >= 0;
}

int BOSSPARRY_GetDamage(const CHAR *pTarget, int nDamage)
{
    const BOSSPARRY *p = bossparry_Get(pTarget);

    return p != NULL && p->nOpen > 0 ? nDamage + nDamage * BOSSPARRY_DAMAGE / 100 : nDamage;
}

const BOSSPARRY *BOSSPARRY_Get(const CHAR *pChar)
{
    const BOSSPARRY *p = bossparry_Get(pChar);

    return p != NULL && pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0 && (p->bWarns || p->nOpen > 0) &&
                   bossparry_IsBoss(pChar)
               ? p
               : NULL;
}
