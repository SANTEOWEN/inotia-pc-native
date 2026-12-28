/* evade.c - see evade.h. */
#include "game/char/evade.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/state/clet.h"
#include "game/sys/math.h"

#define RADIUS        24 /* steps it looks around */
#define SIZE          (2 * RADIUS + 1)
#define REACH_MAX     24 /* no blow comes from farther away */
#define REACH_MARGIN  2
#define PLACE_TRIES   8
#define THREAT_MAX    (PARTY_MAX * 2) /* with those it has summoned */
#define ROAM_WAY      12 /* steps */
#define MOVE_CHANCE   30 /* percent, out of reach: to walk on, as CHAR_Wander */

typedef struct EVADE {
    int16_t  nHomeX; /* steps */
    int16_t  nHomeY;
    uint8_t  bHome;
    uint8_t  bHurt;
    uint8_t  nReach; /* from so far away it was hit, as CHAR_GetDistance */
    uint64_t nTime;  /* g_nGlobalCoolTimeCount of the last blow */
} EVADE;

/* A cell of 8 pixels that it can walk to */
typedef struct CELL {
    uint16_t nWay;  /* steps, 0 not reached (and where it stands) */
    int8_t   nFrom; /* DIR_* of the last step, -1 none */
    uint8_t  bTried;
} CELL;

static EVADE s_aEvade[CHARSYSTEM_POOL_SIZE];
static CELL  s_aCell[SIZE][SIZE]; /* around the walker */

static const int8_t s_aStep[4][2] = {[DIR_DOWN] = {0, 1}, [DIR_LEFT] = {-1, 0}, [DIR_UP] = {0, -1}, [DIR_RIGHT] = {1, 0}};

static EVADE *evade_Get(const CHAR *pChar)
{
    return pChar >= CHARSYSTEM_pPool && pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE
               ? &s_aEvade[pChar - CHARSYSTEM_pPool]
               : NULL;
}

void EVADE_Reset(const CHAR *pChar)
{
    EVADE *pEvade = evade_Get(pChar);

    if (pEvade != NULL) {
        memset(pEvade, 0, sizeof *pEvade);
    }
}

void EVADE_SetHome(const CHAR *pChar)
{
    EVADE *pEvade = evade_Get(pChar);

    if (pEvade != NULL && !pEvade->bHome) {
        pEvade->nHomeX = (int16_t)(pChar->nX >> 3);
        pEvade->nHomeY = (int16_t)(pChar->nY >> 3);
        pEvade->bHome = 1;
    }
}

void EVADE_OnHit(CHAR *pChar, CHAR *pTarget)
{
    EVADE *pEvade = evade_Get(pTarget);
    int nReach;

    if (pEvade == NULL || pTarget->nType != CHAR_TYPE_MONSTER || pTarget->nTeam != CHAR_TEAM_ENEMY ||
        !CHAR_IsHostile(pChar, pTarget)) {
        return;
    }
    nReach = CHAR_GetDistance(pChar, pTarget);
    if (pChar->pDefaultAttack != NULL) {
        nReach = MATH_Max(nReach, CHAR_GetActDistance(pChar, pChar->pDefaultAttack));
    }
    if (!EVADE_IsHurt(pTarget)) {
        pEvade->nReach = 0;
    }
    pEvade->nReach = (uint8_t)MATH_Min(MATH_Max(nReach, pEvade->nReach), REACH_MAX);
    pEvade->bHurt = 1;
    pEvade->nTime = (uint64_t)g_nGlobalCoolTimeCount;
}

int EVADE_IsHurt(const CHAR *pChar)
{
    const EVADE *pEvade = evade_Get(pChar);

    return pEvade != NULL && pEvade->bHurt && (uint64_t)g_nGlobalCoolTimeCount - pEvade->nTime <= EVADE_FRAMES;
}

/* ---- whom it runs from ------------------------------------------------------------ */

static CHAR *s_apThreat[THREAT_MAX];
static int   s_nThreatCount;

static void evade_FindThreats(CHAR *pChar)
{
    s_nThreatCount = 0;
    for (int i = 0; i < HATESYSTEM_nCount && s_nThreatCount < THREAT_MAX; i++) {
        const HATE *pHate = &HATESYSTEM_pPool[i];

        if (pHate->pWho == pChar && CHAR_CanCatchTarget(pChar, pHate->pTarget, 0, -1, 0, 0)) {
            s_apThreat[s_nThreatCount++] = pHate->pTarget;
        }
    }
}

/* The distance to the nearest one it is angry with, if it stood on that cell */
static int evade_GetThreatDistance(CHAR *pChar, int nCX, int nCY)
{
    const int16_t nX = pChar->nX, nY = pChar->nY;
    int nMin = REACH_MAX * 4;

    pChar->nX = (int16_t)(nCX * 8);
    pChar->nY = (int16_t)(nCY * 8);
    for (int i = 0; i < s_nThreatCount; i++) {
        nMin = MATH_Min(nMin, CHAR_GetDistance(pChar, s_apThreat[i]));
    }
    pChar->nX = nX;
    pChar->nY = nY;
    return nMin;
}

/* Another one than the target it had no way to; 1: goes for that one */
static int evade_AttackOther(CHAR *pChar)
{
    for (int i = 0; i < s_nThreatCount; i++) {
        if (CHAR_BeginAction(pChar, pChar->pDefaultAttack, s_apThreat[i])) {
            return 1;
        }
    }
    return 0;
}

/* There is a way to one of them, only others stand in it */
static int evade_IsCrowded(CHAR *pChar)
{
    const int nDistance = pChar->pDefaultAttack != NULL ? CHAR_GetActDistance(pChar, pChar->pDefaultAttack) : 4;

    for (int i = 0; i < s_nThreatCount; i++) {
        if (CHAR_SearchPathAsLocationEx(pChar, s_apThreat[i]->nX, s_apThreat[i]->nY, nDistance, 1)) {
            CHAR_RemovePath(pChar);
            return 1;
        }
    }
    return 0;
}

/* ---- where to ---------------------------------------------------------------------- */

static int evade_GetHomeDistance(const EVADE *pEvade, int nCX, int nCY)
{
    return MATH_Max(MATH_Abs(nCX - pEvade->nHomeX), MATH_Abs(nCY - pEvade->nHomeY));
}

/* Fills s_aCell with the ways to all places near it. CHAR_SearchPath gives up too early for that. */
static void evade_FindWays(const CHAR *pChar, const EVADE *pEvade)
{
    static uint16_t s_aQueue[SIZE * SIZE];
    const int nCX = pChar->nX >> 3, nCY = pChar->nY >> 3;
    const int nLeash = MATH_Max(EVADE_LEASH, evade_GetHomeDistance(pEvade, nCX, nCY));
    int nHead = 0, nTail = 0;

    memset(s_aCell, 0, sizeof s_aCell);
    s_aCell[RADIUS][RADIUS].nFrom = -1;
    s_aQueue[nTail++] = RADIUS * SIZE + RADIUS;
    while (nHead < nTail) {
        const int nRow = s_aQueue[nHead] / SIZE, nColumn = s_aQueue[nHead] % SIZE;

        nHead++;
        for (int i = 0; i < 4; i++) {
            const int c = nColumn + s_aStep[i][0], r = nRow + s_aStep[i][1];
            const int nX = nCX + c - RADIUS, nY = nCY + r - RADIUS;

            if (c < 0 || r < 0 || c >= SIZE || r >= SIZE || (c == RADIUS && r == RADIUS) || s_aCell[r][c].nWay != 0 ||
                nX < 1 || nY < 1 || nX > MAP_nW * 2 || nY > MAP_nH * 2 ||
                evade_GetHomeDistance(pEvade, nX, nY) > nLeash || MAP_IsBlockingByPixel(nX * 8, nY * 8)) {
                continue;
            }
            s_aCell[r][c].nWay = (uint16_t)(s_aCell[nRow][nColumn].nWay + 1);
            s_aCell[r][c].nFrom = (int8_t)i;
            s_aQueue[nTail++] = (uint16_t)(r * SIZE + c);
        }
    }
}

/* The best cell not tried yet: the nearest one out of reach, else one of those farthest from
 * them. Some chance is in it, so that a pack does not run to one place. bRoam: any near one
 * out of reach. */
static CELL *evade_ChooseCell(CHAR *pChar, int nReach, int bRoam, int *pnColumn, int *pnRow)
{
    CELL *pBest = NULL;
    int nBest = 0;

    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            CELL *pCell = &s_aCell[r][c];
            int nDistance, nScore;

            if (pCell->nWay == 0 || pCell->bTried) {
                continue;
            }
            nDistance = evade_GetThreatDistance(pChar, (pChar->nX >> 3) + c - RADIUS, (pChar->nY >> 3) + r - RADIUS);
            if (nDistance > nReach) {
                nScore = bRoam ? MATH_GetRandom(1, 1000) : 10000 - pCell->nWay + MATH_GetRandom(0, 7);
            } else {
                nScore = nDistance * 8 + MATH_GetRandom(0, 31);
            }
            if (bRoam && (nDistance <= nReach || pCell->nWay > ROAM_WAY)) {
                continue;
            }
            if (pBest == NULL || nScore > nBest) {
                pBest = pCell;
                nBest = nScore;
                *pnColumn = c;
                *pnRow = r;
            }
        }
    }
    return pBest;
}

/* The way there, only its corners: the pool of steps is small and for all */
static int evade_MakePath(CHAR *pChar, int nColumn, int nRow)
{
    const int nX = (pChar->nX >> 3) - RADIUS, nY = (pChar->nY >> 3) - RADIUS;
    int nLast = -1;

    CHAR_RemovePath(pChar);
    while (nColumn != RADIUS || nRow != RADIUS) {
        const int nFrom = s_aCell[nRow][nColumn].nFrom;

        if (nFrom != nLast) {
            PATH *pPath = PATHPOOL_Allocate();

            if (pPath == NULL) {
                CHAR_RemovePath(pChar);
                return 0;
            }
            pPath->nX = (int16_t)(nX + nColumn);
            pPath->nY = (int16_t)(nY + nRow);
            PATHLIST_AddHead(&pChar->pPath, pPath);
            nLast = nFrom;
        }
        nColumn -= s_aStep[nFrom][0];
        nRow -= s_aStep[nFrom][1];
    }
    return pChar->pPath != NULL;
}

static int evade_Run(CHAR *pChar, const EVADE *pEvade, int nReach, int bRoam)
{
    evade_FindWays(pChar, pEvade);
    for (int i = 0; i < PLACE_TRIES; i++) {
        int nColumn, nRow;
        CELL *pCell = evade_ChooseCell(pChar, nReach, bRoam, &nColumn, &nRow);

        if (pCell == NULL) {
            return 0;
        }
        pCell->bTried = 1;
        if (CHAR_CanLocate(pChar, pChar->nX + (nColumn - RADIUS) * 8, pChar->nY + (nRow - RADIUS) * 8) &&
            evade_MakePath(pChar, nColumn, nRow)) {
            pChar->dest.bTarget = 0;
            pChar->pfnMoveEnd = NULL;
            pChar->bActionPending = 0;
            CHAR_SetActionID(pChar, ACT_WALK, NULL);
            return 1;
        }
    }
    return 0;
}

int EVADE_Process(CHAR *pChar)
{
    EVADE *pEvade = evade_Get(pChar);
    int nReach, bSafe;

    if (pEvade == NULL || GAMESTATE_nState == 1 || pChar->nState != CHAR_STATE_NORMAL ||
        pChar->nType != CHAR_TYPE_MONSTER || pChar->nTeam != CHAR_TEAM_ENEMY || CHAR_IsNoMove(pChar) ||
        (pChar->nStateMask & (CHARSTATE_BIT(CHARSTATE_FORCED) | CHARSTATE_BIT(CHARSTATE_NO_CHASE))) != 0 ||
        !EVADE_IsHurt(pChar)) {
        return 0;
    }
    evade_FindThreats(pChar);
    if (s_nThreatCount == 0) {
        return 0;
    }
    if (evade_AttackOther(pChar)) {
        return 1;
    }
    if (evade_IsCrowded(pChar)) {
        return 0;
    }
    EVADE_SetHome(pChar);
    nReach = pEvade->nReach + REACH_MARGIN;
    bSafe = evade_GetThreatDistance(pChar, pChar->nX >> 3, pChar->nY >> 3) > nReach;
    if ((bSafe && MATH_GetRandom(0, 99) >= MOVE_CHANCE) || !evade_Run(pChar, pEvade, nReach, bSafe)) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
    }
    return 1;
}
