/* firetalent.c - see firetalent.h. */
#include "game/char/firetalent.h"

#include <stddef.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/core/mem.h"
#include "game/draw/effect.h"
#include "game/sys/math.h"

#define ATTR_FIRE      0x16 /* the option Fire, per mille */
#define BURST_REACH    3    /* cells, as in the original */
#define SECOND         15   /* frames of the game */
#define BURN_TICKS     4
#define EFFECT_BURST   315  /* EFFECTINFOBASE */
#define EFFECT_BURNING 121
#define POINTS_MAX     (FIRETALENT_COUNT * FIRETALENT_RANKS)

static const FIRETALENTINFO s_aInfo[FIRETALENT_COUNT] = {
    {"Kindle", "Fire bursts come more often: %s chance.", {"+3%", "+6%", "+9%"}, -1},
    {"Wide Blaze", "Fire bursts reach %s farther.", {"1 cell", "2 cells", "3 cells"}, FIRETALENT_KINDLE},
    {"Lingering Burn", "Enemies hit by a burst burn for 4 seconds. Each second: %s of your normal damage.",
     {"10%", "20%", "30%"}, FIRETALENT_KINDLE},
    {"Feed the Flames", "You do %s damage to burning enemies.", {"+8%", "+16%", "+24%"}, FIRETALENT_BURN},
    {"Chain Burst", "An enemy that you defeat has a %s chance to burst as well.", {"20%", "40%", "60%"},
     FIRETALENT_WIDE},
};

static uint8_t s_aRank[FIRETALENT_COUNT];
static uint8_t s_nPoints; /* not spent */

/* ---- learning --------------------------------------------------------------------------- */

const FIRETALENTINFO *FIRETALENT_GetInfo(int nTalent)
{
    return &s_aInfo[nTalent];
}

int FIRETALENT_GetRank(int nTalent)
{
    return s_aRank[nTalent];
}

int FIRETALENT_GetPoints(void)
{
    return s_nPoints;
}

static int firetalent_GetSpent(void)
{
    int nSpent = 0;

    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        nSpent += s_aRank[i];
    }
    return nSpent;
}

void FIRETALENT_AddPoints(int nPoints)
{
    s_nPoints = (uint8_t)MATH_Min(s_nPoints + nPoints, POINTS_MAX - firetalent_GetSpent());
}

int FIRETALENT_IsOpen(int nTalent)
{
    return s_aInfo[nTalent].nNeed < 0 || s_aRank[s_aInfo[nTalent].nNeed] > 0;
}

int FIRETALENT_CanLearn(int nTalent)
{
    return s_nPoints > 0 && s_aRank[nTalent] < FIRETALENT_RANKS && FIRETALENT_IsOpen(nTalent);
}

int FIRETALENT_Learn(int nTalent)
{
    if (!FIRETALENT_CanLearn(nTalent)) {
        return 0;
    }
    s_aRank[nTalent]++;
    s_nPoints--;
    return 1;
}

void FIRETALENT_Reset(void)
{
    s_nPoints = (uint8_t)(s_nPoints + firetalent_GetSpent());
    memset(s_aRank, 0, sizeof s_aRank);
}

void FIRETALENT_Initialize(void)
{
    memset(s_aRank, 0, sizeof s_aRank);
    s_nPoints = 0;
    FIRETALENT_Forget(NULL);
}

#define SAVE_VERSION 1
#define SAVE_SIZE    (1 + FIRETALENT_COUNT) /* without the header */

int FIRETALENT_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, FIRETALENT_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    MEM_WriteUint8_S(&q, s_nPoints);
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        MEM_WriteUint8_S(&q, s_aRank[i]);
    }
    return (int)(q - p);
}

void FIRETALENT_Load(const uint8_t *pBlock)
{
    FIRETALENT_Initialize();
    if (pBlock == NULL || pBlock[3] < SAVE_SIZE) {
        return;
    }
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        s_aRank[i] = (uint8_t)MATH_Min(pBlock[5 + i], FIRETALENT_RANKS);
    }
    FIRETALENT_AddPoints(pBlock[4]);
}

/* ---- in a fight ----------------------------------------------------------------------------- */

typedef struct BURNING {
    CHAR *pTarget; /* NULL: free */
    CHAR *pChar;   /* who set it on fire */
    int   nDamage; /* each second */
    int   nTime;   /* frames left */
} BURNING;

typedef struct NEXTBURST {
    CHAR *pChar;
    int   nX, nY;
} NEXTBURST;

static BURNING   s_aBurning[CHARSYSTEM_POOL_SIZE];
static NEXTBURST s_aNext[8]; /* those of the next frame */
static int       s_nNext;

static int firetalent_IsUser(const CHAR *pChar)
{
    return pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && CHAR_GetPartyIndex(pChar) >= 0 &&
           CHAR_GetAttr((CHAR *)pChar, ATTR_FIRE) > 0;
}

int FIRETALENT_GetBurstChance(const CHAR *pChar)
{
    return firetalent_IsUser(pChar) ? s_aRank[FIRETALENT_KINDLE] * 30 : 0;
}

int FIRETALENT_GetBurstReach(const CHAR *pChar)
{
    return firetalent_IsUser(pChar) ? BURST_REACH + s_aRank[FIRETALENT_WIDE] : BURST_REACH;
}

void FIRETALENT_OnBurst(CHAR *pChar, int nX, int nY)
{
    if (firetalent_IsUser(pChar)) {
        EFFECTSYSTEM_AddEffectEx(EFFECT_BURST, (int16_t)nX, (int16_t)nY, 0, 0);
    }
}

static BURNING *firetalent_Find(const CHAR *pTarget)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (s_aBurning[i].pTarget == pTarget) {
            return &s_aBurning[i];
        }
    }
    return NULL;
}

void FIRETALENT_OnBurstHit(CHAR *pChar, CHAR *pTarget, int nNormal)
{
    BURNING *pBurning;

    if (s_aRank[FIRETALENT_BURN] == 0 || !firetalent_IsUser(pChar) || pTarget->nState != CHAR_STATE_NORMAL ||
        pTarget->nLife < 1) {
        return;
    }
    pBurning = firetalent_Find(pTarget);
    if (pBurning == NULL) {
        pBurning = firetalent_Find(NULL);
    }
    if (pBurning != NULL) { /* another burst begins it anew, it does not add up */
        pBurning->pTarget = pTarget;
        pBurning->pChar = pChar;
        pBurning->nDamage = MATH_Max(1, nNormal * s_aRank[FIRETALENT_BURN] / 10);
        pBurning->nTime = BURN_TICKS * SECOND;
    }
}

int FIRETALENT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage)
{
    if (s_aRank[FIRETALENT_FUEL] == 0 || nDamage < 1 || !firetalent_IsUser(pChar) || firetalent_Find(pTarget) == NULL) {
        return nDamage;
    }
    return nDamage + nDamage * (8 * s_aRank[FIRETALENT_FUEL]) / 100;
}

void FIRETALENT_OnKill(CHAR *pChar, const CHAR *pTarget)
{
    if (s_aRank[FIRETALENT_CHAIN] == 0 || !firetalent_IsUser(pChar) || CHAR_GetPartyIndex(pTarget) >= 0 ||
        s_nNext >= (int)(sizeof s_aNext / sizeof s_aNext[0]) ||
        MATH_GetRandom(1, 100) > 20 * s_aRank[FIRETALENT_CHAIN]) {
        return;
    }
    s_aNext[s_nNext].pChar = pChar;
    s_aNext[s_nNext].nX = pTarget->nX;
    s_aNext[s_nNext++].nY = pTarget->nY;
}

void FIRETALENT_Forget(const CHAR *pChar)
{
    int nLeft = 0;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (pChar == NULL || s_aBurning[i].pTarget == pChar || s_aBurning[i].pChar == pChar) {
            s_aBurning[i].pTarget = NULL;
        }
    }
    for (int i = 0; i < s_nNext; i++) {
        if (pChar != NULL && s_aNext[i].pChar != pChar) {
            s_aNext[nLeft++] = s_aNext[i];
        }
    }
    s_nNext = nLeft;
}

void FIRETALENT_Process(void)
{
    NEXTBURST aNow[sizeof s_aNext / sizeof s_aNext[0]];
    const int nNow = s_nNext;

    memcpy(aNow, s_aNext, sizeof aNow);
    s_nNext = 0;
    for (int i = 0; i < nNow; i++) {
        if (firetalent_IsUser(aNow[i].pChar)) {
            CHAR_BurstAt(aNow[i].pChar, aNow[i].nX, aNow[i].nY);
        }
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        BURNING *pBurning = &s_aBurning[i];

        if (pBurning->pTarget == NULL) {
            continue;
        }
        if (pBurning->pTarget->nState != CHAR_STATE_NORMAL || pBurning->pChar->nState != CHAR_STATE_NORMAL ||
            pBurning->pTarget->nLife < 1) {
            pBurning->pTarget = NULL;
            continue;
        }
        if (pBurning->nTime % SECOND == 0) {
            CHAR_AddEffect(pBurning->pTarget, pBurning->pTarget, EFFECT_BURNING);
        }
        pBurning->nTime--;
        if (pBurning->nTime % SECOND == 0) {
            CHAR_AddDamage(pBurning->pChar, pBurning->pTarget, pBurning->nDamage, CHAR_HIT_TICK, 0);
        }
        if (pBurning->nTime <= 0) {
            pBurning->pTarget = NULL;
        }
    }
}
