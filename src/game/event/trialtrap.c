/* trialtrap.c - see trialtrap.h. */
#include "game/event/trialtrap.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/element.h"
#include "game/char/player.h"
#include "game/char/weaponfxart.h"
#include "game/core/map.h"
#include "game/core/spr.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/trialmap.h"
#include "game/event/trialtrapart.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

#define CELL       16
#define SECOND     15 /* frames of the game */
#define SAFE       6  /* cells around the start */

#define HOLES_MAX    320
#define STRIPS       10 /* every other one has jets */
#define STRIP_MIN    3  /* cells */
#define STRIP_MAX    12
#define HOLES_CYCLE  (4 * SECOND)
#define HOLES_WARN   12 /* frames in which one sees that they come */
#define HOLES_OUT    20
#define HOLE_X       10 /* pixels around one that are dangerous */
#define HOLE_Y       8

#define VENTS        18
#define HUNTS        4  /* those that come where the hero is */
#define VENT_WARN    20
#define VENT_BURST   14
#define VENT_HURTS   6  /* the first frames of them */
#define REACH_X      23 /* pixels */
#define REACH_Y      14

#define BALLS        4
#define BALL_WAVE    3  /* the first wave with one */
#define BALL_SPEED   3  /* pixels in a frame */
#define BALL_WAY     7  /* cells at least */

#define JAWS         9
#define JAWS_BITE    3  /* frames */
#define JAWS_X       12 /* pixels */
#define JAWS_Y       8
#define JAWS_SHUT    (4 * SECOND)
#define JAWS_OPEN    6  /* frames until it is open again */

#define PITS         5
#define PIT_REACH    15 /* pixels */

#define RAMS         5
#define RAM_CYCLE    (4 * SECOND)
#define RAM_WARN     10 /* frames in which it shakes */
#define RAM_STRIKE   4
#define RAM_HOLD     8
#define RAM_BACK     6
#define RAM_X        18 /* pixels */
#define RAM_Y        42

#define GUARD_TIME   (3 * SECOND / 2) /* nothing hurts again so soon */
#define TRIES        600

/* Percent of the whole life */
#define HURT_SPIKES  4
#define HURT_VENT    6
#define HURT_BALL    6
#define HURT_JAWS    6
#define HURT_BLADES  3
#define HURT_RAM     7
#define HURT_MORE    2  /* percent more for each wave */
#define HURT_OTHERS  35 /* percent of it for those who walk on their own */

typedef struct TRIALHOLE {
    int16_t nX, nY;
    uint8_t nDelay;
    uint8_t bJet;
} TRIALHOLE;

/* Jaws: nTime 0 they wait, then the frames since they shut. Rams: nTime is their delay */
typedef struct TRIALPLACE {
    int nX, nY;
    int nTime;
} TRIALPLACE;

typedef struct TRIALVENT {
    int nX, nY;
    int nTime;  /* frames until it begins; below 0: since then */
} TRIALVENT;

typedef struct TRIALBALL {
    int nX, nY;
    int nStepX, nStepY;
    int nFrom, nTo; /* of the one that changes */
} TRIALBALL;

static TRIALHOLE s_aHole[HOLES_MAX]; /* of a strip from the north to the south */
static TRIALVENT s_aVent[VENTS + HUNTS]; /* the last ones hunt */
static TRIALBALL s_aBall[BALLS];
static TRIALPLACE s_aJaws[JAWS], s_aPit[PITS], s_aRam[RAMS];
static int s_nHoles, s_nVents, s_nBalls, s_nJaws, s_nPits, s_nRams;
static int s_nElement;
static int s_nWave; /* 0: they sleep */
static int s_nTick;
static int s_nHunt; /* frames until the next one */
static int s_aGuard[PARTY_MAX];
static int s_nLastX, s_nLastY; /* where the hero was */

/* ---- where they are ------------------------------------------------------------------------------- */

static int s_nStartX, s_nStartY;

static int trialtrap_IsFree(int x, int y)
{
    return x > 1 && y > 1 && x < MAP_nW - 2 && y < MAP_nH - 2 && !MAP_IsBlocking(x, y) &&
           (MATH_Abs(x - s_nStartX) > SAFE || MATH_Abs(y - s_nStartY) > SAFE);
}

/* How many free cells there are from x, y in one direction, without that one */
static int trialtrap_Look(int x, int y, int nStepX, int nStepY)
{
    int n = 0;

    while (n < MAP_MAX_W && trialtrap_IsFree(x + (n + 1) * nStepX, y + (n + 1) * nStepY)) {
        n++;
    }
    return n;
}

static int trialtrap_IsClose(int nX, int nY, const TRIALPLACE *pPlace, int nCount, int nReach)
{
    for (int i = 0; i < nCount; i++) {
        if (MATH_Abs(pPlace[i].nX - nX) <= nReach && MATH_Abs(pPlace[i].nY - nY) <= nReach) {
            return 1;
        }
    }
    return 0;
}

/* Whether a trap that stays where it is lies there. Cells */
static int trialtrap_HasTrap(int nX, int nY, int nReach)
{
    nX = nX * CELL + CELL / 2;
    nY = nY * CELL + CELL / 2;
    nReach *= CELL;
    for (int i = 0; i < s_nHoles; i++) {
        if (MATH_Abs(s_aHole[i].nX - nX) <= nReach && MATH_Abs(s_aHole[i].nY - nY) <= nReach) {
            return 1;
        }
    }
    return trialtrap_IsClose(nX, nY, s_aJaws, s_nJaws, nReach) || trialtrap_IsClose(nX, nY, s_aPit, s_nPits, nReach) ||
           trialtrap_IsClose(nX, nY, s_aRam, s_nRams, nReach);
}

static void trialtrap_AddHole(int nX, int nY, int nDelay, int bJet)
{
    if (s_nHoles < HOLES_MAX) {
        s_aHole[s_nHoles++] = (TRIALHOLE){(int16_t)nX, (int16_t)nY, (uint8_t)nDelay, (uint8_t)bJet};
    }
}

/* Across a way, from one side to the other: one hole in each cell and one where four of them meet */
static void trialtrap_PlaceStrip(int bJet)
{
    int nBest = STRIP_MAX + 1, nBestX = 0, nBestY = 0, bBestAcross = 0, nDelay;

    for (int i = 0; i < TRIES / 4; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3), bAcross = MATH_GetRandom(0, 1);
        int nBefore, nLength;

        if (!trialtrap_IsFree(x, y) || TRIALMAP_IsWater(x, y) || trialtrap_HasTrap(x, y, 7)) {
            continue;
        }
        nBefore = trialtrap_Look(x, y, -bAcross, -!bAcross);
        nLength = nBefore + 1 + trialtrap_Look(x, y, bAcross, !bAcross);
        /* a way, not a hole: one can walk on over it */
        if (nLength >= STRIP_MIN && nLength < nBest && trialtrap_Look(x, y, !bAcross, bAcross) >= 4 &&
            trialtrap_Look(x, y, -!bAcross, -bAcross) >= 3) {
            nBest = nLength;
            nBestX = x - nBefore * bAcross;
            nBestY = y - nBefore * !bAcross;
            bBestAcross = bAcross;
        }
    }
    if (nBest > STRIP_MAX) {
        return;
    }
    nDelay = MATH_GetRandom(0, HOLES_CYCLE - 1);
    for (int y = nBestY; y < nBestY + (bBestAcross ? 2 : nBest); y++) {
        const int nEndX = nBestX + (bBestAcross ? nBest : 2);

        for (int x = nBestX; x < nEndX; x++) {
            if (trialtrap_IsFree(x, y) && !TRIALMAP_IsWater(x, y)) {
                trialtrap_AddHole(x * CELL + CELL / 2, y * CELL + CELL / 2, nDelay, bJet);
            }
        }
        for (int x = nBestX; x < nEndX - 1 && y < nBestY + (bBestAcross ? 2 : nBest) - 1; x++) {
            if (trialtrap_IsFree(x, y) && trialtrap_IsFree(x + 1, y) && trialtrap_IsFree(x, y + 1) && trialtrap_IsFree(x + 1, y + 1) &&
                !TRIALMAP_IsWater(x, y) && !TRIALMAP_IsWater(x + 1, y + 1)) {
                trialtrap_AddHole((x + 1) * CELL, (y + 1) * CELL, nDelay, bJet);
            }
        }
    }
}

/* Free and dry cells around that one, and nothing below that hides what lies there */
static int trialtrap_HasRoom(int x, int y, int nBefore, int nAfter)
{
    for (int i = -nBefore; i <= nAfter; i++) {
        for (int k = -nBefore; k <= nAfter; k++) {
            if (!trialtrap_IsFree(x + i, y + k) || TRIALMAP_IsWater(x + i, y + k)) {
                return 0;
            }
        }
    }
    for (int i = -3; i <= nAfter + 2; i++) {
        for (int k = nAfter; k <= nAfter + 5; k++) {
            if (TRIALMAP_HasPlant(x + i, y + k)) {
                return 0;
            }
        }
    }
    return 1;
}

static void trialtrap_PlaceRams(void)
{
    const int nFirst = MATH_GetRandom(0, MAP_nW * MAP_nH - 1);

    for (int i = 0; i < MAP_nW * MAP_nH && s_nRams < RAMS; i++) {
        const int n = (nFirst + i * 37) % (MAP_nW * MAP_nH), x = n % MAP_nW, y = n / MAP_nW;

        if (TRIALMAP_IsWallFoot(x, y) && TRIALMAP_IsWallFoot(x + 1, y) && trialtrap_Look(x, y - 1, 0, 1) >= 4 &&
            trialtrap_Look(x + 1, y - 1, 0, 1) >= 4 && !trialtrap_HasTrap(x, y, 4)) {
            s_aRam[s_nRams++] = (TRIALPLACE){(x + 1) * CELL, y * CELL, MATH_GetRandom(0, RAM_CYCLE - 1)};
        }
    }
}

static void trialtrap_PlacePits(void)
{
    for (int i = 0; i < TRIES && s_nPits < PITS; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3);

        if (trialtrap_HasRoom(x, y, 1, 2) && !trialtrap_HasTrap(x, y, 4) &&
            !trialtrap_IsClose(x * CELL, y * CELL, s_aPit, s_nPits, 9 * CELL)) {
            s_aPit[s_nPits++] = (TRIALPLACE){(x + 1) * CELL, (y + 1) * CELL, 0};
        }
    }
}

static void trialtrap_PlaceJaws(void)
{
    for (int i = 0; i < TRIES && s_nJaws < JAWS; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3);

        if (trialtrap_HasRoom(x, y, 1, 1) && !trialtrap_HasTrap(x, y, 3) &&
            !trialtrap_IsClose(x * CELL, y * CELL, s_aJaws, s_nJaws, 6 * CELL)) {
            s_aJaws[s_nJaws++] = (TRIALPLACE){x * CELL + CELL / 2, y * CELL + CELL / 2, 0};
        }
    }
}

static void trialtrap_PlaceVents(void)
{
    for (int i = 0; i < TRIES && s_nVents < VENTS; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3);
        int bFree = !trialtrap_HasTrap(x, y, 2) && trialtrap_HasRoom(x, y, 1, 1);

        for (int k = 0; k < s_nVents; k++) {
            bFree &= MATH_Abs(s_aVent[k].nX / CELL - x) > 5 || MATH_Abs(s_aVent[k].nY / CELL - y) > 4;
        }
        if (bFree) {
            s_aVent[s_nVents++] = (TRIALVENT){x * CELL + CELL / 2, y * CELL + CELL / 2, MATH_GetRandom(SECOND, 6 * SECOND)};
        }
    }
}

static void trialtrap_PlaceBalls(void)
{
    for (int i = 0; i < TRIES && s_nBalls < BALLS; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3), bAcross = MATH_GetRandom(0, 1);
        int nBefore, nAfter, bFar = trialtrap_IsFree(x, y);

        for (int k = 0; k < s_nBalls; k++) {
            bFar &= MATH_Abs(s_aBall[k].nX / CELL - x) > 9 || MATH_Abs(s_aBall[k].nY / CELL - y) > 9;
        }
        if (!bFar) {
            continue;
        }
        nBefore = trialtrap_Look(x, y, -bAcross, -!bAcross);
        nAfter = trialtrap_Look(x, y, bAcross, !bAcross);
        if (nBefore + 1 + nAfter >= BALL_WAY) {
            const int nAt = (bAcross ? x : y) * CELL + CELL / 2;

            s_aBall[s_nBalls++] = (TRIALBALL){x * CELL + CELL / 2, y * CELL + CELL / 2, bAcross * BALL_SPEED, !bAcross * BALL_SPEED,
                                              nAt - nBefore * CELL, nAt + nAfter * CELL};
        }
    }
}

void TRIALTRAP_Clear(void)
{
    s_nHoles = s_nVents = s_nBalls = s_nJaws = s_nPits = s_nRams = 0;
    s_nWave = 0;
}

void TRIALTRAP_Place(int nElement, int nStartX, int nStartY)
{
    TRIALTRAP_Clear();
    s_nElement = nElement;
    s_nStartX = nStartX;
    s_nStartY = nStartY;
    s_nTick = 0;
    s_nHunt = 5 * SECOND;
    memset(s_aGuard, 0, sizeof s_aGuard);
    for (int i = 0; i < STRIPS; i++) {
        trialtrap_PlaceStrip(i % 2);
    }
    trialtrap_PlaceRams();
    trialtrap_PlacePits();
    trialtrap_PlaceJaws();
    trialtrap_PlaceVents();
    trialtrap_PlaceBalls();
    for (int i = VENTS; i < VENTS + HUNTS; i++) {
        s_aVent[i].nTime = INT32_MAX;
    }
}

/* ---- what they do ---------------------------------------------------------------------------------- */

/* Frames since the warning of something that comes again and again, or below 0 */
static int trialtrap_GetTime(int nDelay, int nCycle, int nLasts)
{
    return s_nWave == 0 ? -1 : (s_nTick + nDelay) % nCycle - (nCycle - nLasts);
}

static int trialtrap_GetHoleTime(const TRIALHOLE *p)
{
    return trialtrap_GetTime(p->nDelay, HOLES_CYCLE, HOLES_WARN + HOLES_OUT);
}

static int trialtrap_GetRamTime(const TRIALPLACE *p)
{
    return trialtrap_GetTime(p->nTime, RAM_CYCLE, RAM_WARN + RAM_STRIKE + RAM_HOLD + RAM_BACK);
}

static int trialtrap_CountBalls(void)
{
    return s_nWave < BALL_WAVE ? 0 : MATH_Min(s_nBalls, 1 + (s_nWave - BALL_WAVE) / 2);
}

static int trialtrap_IsNear(int nX, int nY, int nReachX, int nReachY)
{
    return nX * nX * nReachY * nReachY + nY * nY * nReachX * nReachX <= nReachX * nReachX * nReachY * nReachY;
}

/* What hurts somebody there, percent of the life */
static int trialtrap_GetHurt(int nX, int nY)
{
    if (s_nWave == 0) {
        return 0;
    }
    for (int i = 0; i < VENTS + HUNTS; i++) {
        const int nTime = -s_aVent[i].nTime - VENT_WARN;

        if ((i < s_nVents || i >= VENTS) && nTime >= 0 && nTime < VENT_HURTS &&
            trialtrap_IsNear(nX - s_aVent[i].nX, nY - s_aVent[i].nY, REACH_X, REACH_Y)) {
            return HURT_VENT;
        }
    }
    for (int i = 0; i < trialtrap_CountBalls(); i++) {
        if (trialtrap_IsNear(nX - s_aBall[i].nX, nY - s_aBall[i].nY, 17, 12)) {
            return HURT_BALL;
        }
    }
    for (int i = 0; i < s_nRams; i++) {
        const int nTime = trialtrap_GetRamTime(&s_aRam[i]) - RAM_WARN;

        if (nTime >= 0 && nTime < RAM_STRIKE && MATH_Abs(nX - s_aRam[i].nX) <= RAM_X && nY >= s_aRam[i].nY &&
            nY <= s_aRam[i].nY + RAM_Y) {
            return HURT_RAM;
        }
    }
    for (int i = 0; i < s_nJaws; i++) {
        if (s_aJaws[i].nTime <= JAWS_BITE && trialtrap_IsNear(nX - s_aJaws[i].nX, nY - s_aJaws[i].nY, JAWS_X, JAWS_Y)) {
            return HURT_JAWS;
        }
    }
    for (int i = 0; i < s_nHoles; i++) {
        const int nTime = trialtrap_GetHoleTime(&s_aHole[i]) - HOLES_WARN;

        if (nTime >= 0 && nTime < HOLES_OUT - 4 && trialtrap_IsNear(nX - s_aHole[i].nX, nY - s_aHole[i].nY, HOLE_X, HOLE_Y)) {
            return HURT_SPIKES;
        }
    }
    if (trialtrap_IsClose(nX, nY, s_aPit, s_nPits, PIT_REACH)) {
        return HURT_BLADES;
    }
    return 0;
}

int TRIALTRAP_IsDangerous(int nX, int nY)
{
    return trialtrap_GetHurt(nX, nY) > 0;
}

static void trialtrap_Hurt(CHAR *pMember, int nPercent)
{
    int nDamage = (int)((int64_t)CHAR_GetAttr(pMember, CHAR_ATTR_MAX_HP) * nPercent * (100 + HURT_MORE * s_nWave) / 10000);

    if (pMember != PLAYER_pActivePlayer) {
        nDamage = nDamage * HURT_OTHERS / 100;
    }
    nDamage = MATH_Min(MATH_Max(nDamage, 1), pMember->nLife - 1);
    if (nDamage <= 0) {
        return;
    }
    nDamage = ELEMENT_GetDamage(NULL, pMember, nDamage);
    CHAR_AddLife(pMember, -nDamage);
    CHAR_AddDamageEffect(pMember, nDamage, 0);
    pMember->bHit |= 1;
}

static void trialtrap_ProcessVents(void)
{
    const CHAR *pHero = PLAYER_pActivePlayer;
    const int nRest = (11 - s_nWave / 2) * SECOND / 2;

    for (int i = 0; i < VENTS + HUNTS; i++) {
        TRIALVENT *p = &s_aVent[i];

        if ((i >= s_nVents && i < VENTS) || p->nTime == INT32_MAX) {
            continue;
        }
        if (--p->nTime <= -(VENT_WARN + VENT_BURST)) {
            p->nTime = i < VENTS ? nRest + MATH_GetRandom(0, 2 * SECOND) : INT32_MAX;
        }
    }
    if (--s_nHunt <= 0) { /* one below the hero, later more where he is going to */
        const int nCount = MATH_Min(1 + s_nWave / 4, HUNTS);
        const int nWayX = MATH_Min(MATH_Max(pHero->nX - s_nLastX, -4), 4), nWayY = MATH_Min(MATH_Max(pHero->nY - s_nLastY, -4), 4);

        for (int i = 0; i < nCount; i++) {
            TRIALVENT *p = &s_aVent[VENTS + i];
            const int nAhead = i * VENT_WARN / 2;

            p->nX = pHero->nX + nWayX * nAhead + (i > 0 ? MATH_GetRandom(-20, 20) : 0);
            p->nY = pHero->nY + nWayY * nAhead + (i > 0 ? MATH_GetRandom(-14, 14) : 0);
            p->nTime = i * 6;
            if (MAP_IsBlocking(p->nX / CELL, p->nY / CELL)) {
                p->nTime = INT32_MAX;
            }
        }
        s_nHunt = (15 - s_nWave) * SECOND / 2;
    }
}

static void trialtrap_ProcessJaws(void)
{
    for (int i = 0; i < s_nJaws; i++) {
        TRIALPLACE *p = &s_aJaws[i];

        if (p->nTime > 0) {
            p->nTime = p->nTime < JAWS_SHUT + JAWS_OPEN ? p->nTime + 1 : 0;
            continue;
        }
        for (int k = 0; k < PARTY_MAX; k++) {
            const CHAR *pMember = PARTY_GetMember(k);

            if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL &&
                trialtrap_IsNear(pMember->nX - p->nX, pMember->nY - p->nY, JAWS_X, JAWS_Y)) {
                p->nTime = 1;
            }
        }
    }
}

void TRIALTRAP_Process(int nWave)
{
    if (PLAYER_pActivePlayer == NULL) {
        return;
    }
    if (nWave == 0) {
        if (s_nWave != 0) { /* what has begun does not go on in the next wave */
            for (int i = 0; i < VENTS + HUNTS; i++) {
                s_aVent[i].nTime = i < VENTS ? MATH_GetRandom(SECOND, 6 * SECOND) : INT32_MAX;
            }
            s_nHunt = 4 * SECOND;
            s_nTick = 0;
            for (int i = 0; i < s_nJaws; i++) {
                s_aJaws[i].nTime = 0;
            }
        }
        s_nWave = 0;
        return;
    }
    s_nWave = nWave;
    s_nTick++;
    trialtrap_ProcessVents();
    trialtrap_ProcessJaws();
    for (int i = 0; i < trialtrap_CountBalls(); i++) {
        TRIALBALL *p = &s_aBall[i];
        const int nAt = (p->nStepX != 0 ? p->nX : p->nY) + p->nStepX + p->nStepY;

        if (nAt < p->nFrom || nAt > p->nTo) {
            p->nStepX = -p->nStepX;
            p->nStepY = -p->nStepY;
        } else {
            p->nX += p->nStepX;
            p->nY += p->nStepY;
        }
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);
        int nPercent;

        s_aGuard[i] = MATH_Max(s_aGuard[i] - 1, 0);
        if (pMember == NULL || pMember->nState != CHAR_STATE_NORMAL || s_aGuard[i] > 0) {
            continue;
        }
        nPercent = trialtrap_GetHurt(pMember->nX, pMember->nY);
        if (nPercent > 0) {
            trialtrap_Hurt(pMember, nPercent);
            s_aGuard[i] = GUARD_TIME;
        }
    }
    s_nLastX = PLAYER_pActivePlayer->nX;
    s_nLastY = PLAYER_pActivePlayer->nY;
}

/* The spikes or the jets among the holes: how many, and the one with this index */
static int trialtrap_FindHole(int bJet, int nIndex, const TRIALHOLE **ppHole)
{
    int n = 0;

    for (int i = 0; i < s_nHoles; i++) {
        if (s_aHole[i].bJet == bJet && n++ == nIndex) {
            *ppHole = &s_aHole[i];
        }
    }
    return n;
}

int TRIALTRAP_GetCount(int nKind)
{
    switch (nKind) {
    case TRIALTRAP_SPIKES: return trialtrap_FindHole(0, -1, NULL);
    case TRIALTRAP_JET:    return trialtrap_FindHole(1, -1, NULL);
    case TRIALTRAP_VENT:   return s_nVents;
    case TRIALTRAP_BALL:   return s_nBalls;
    case TRIALTRAP_JAWS:   return s_nJaws;
    case TRIALTRAP_BLADES: return s_nPits;
    default:               return s_nRams;
    }
}

void TRIALTRAP_GetPlace(int nKind, int nIndex, int *pnX, int *pnY)
{
    if (nKind == TRIALTRAP_SPIKES || nKind == TRIALTRAP_JET) {
        const TRIALHOLE *pHole = s_aHole;

        trialtrap_FindHole(nKind == TRIALTRAP_JET, nIndex, &pHole);
        *pnX = pHole->nX;
        *pnY = pHole->nY;
    } else if (nKind == TRIALTRAP_VENT) {
        *pnX = s_aVent[nIndex].nX;
        *pnY = s_aVent[nIndex].nY;
    } else if (nKind == TRIALTRAP_BALL) {
        *pnX = s_aBall[nIndex].nX;
        *pnY = s_aBall[nIndex].nY;
    } else {
        const TRIALPLACE *p = nKind == TRIALTRAP_JAWS ? &s_aJaws[nIndex] : nKind == TRIALTRAP_BLADES ? &s_aPit[nIndex] : &s_aRam[nIndex];

        *pnX = p->nX;
        *pnY = p->nY + (nKind == TRIALTRAP_RAM ? RAM_Y / 2 : 0);
    }
}

/* ---- how they look ------------------------------------------------------------------------------------ */

#define PICTURES_MAX 36 /* frames of all parts */
#define PICTURE_SIZE (40 * 74)
#define COLORS       16

static uint16_t s_aPalette[COLORS];
static SPR s_aPicture[PICTURES_MAX];
static int s_nPaletteElement = -1;

static void trialtrap_MakePalette(void)
{
    static const uint8_t s_aaRest[COLORS - 8][3] = {{16, 14, 24},    {44, 50, 76},    {70, 78, 108}, {98, 110, 144},
                                                    {142, 154, 184}, {188, 200, 220}, {28, 30, 50},  {250, 252, 255}};

    s_nPaletteElement = s_nElement;
    for (int i = 1; i < COLORS; i++) {
        const uint8_t *pRGB = i < 8 ? WEAPONFXART_aColor[s_nElement + 1][i - 1] : s_aaRest[i - 8];

        s_aPalette[i] = (uint16_t)GRP_procGetPixelFromRGB(pRGB[0], pRGB[1], pRGB[2]);
    }
}

static const SPR *trialtrap_GetPicture(int nPart, int nFrame)
{
    static uint8_t s_aaPixel[PICTURES_MAX][PICTURE_SIZE];
    const TRIALTRAPART_PART *pPart = &TRIALTRAPART_aPart[nPart];
    int nPicture = nFrame;

    for (int i = 0; i < nPart; i++) {
        nPicture += TRIALTRAPART_aPart[i].nFrames;
    }
    if (s_nPaletteElement != s_nElement) {
        trialtrap_MakePalette();
    }
    if (s_aPicture[nPicture].pPixels == NULL) {
        const int nX = pPart->nX + nFrame * pPart->nW, nY = pPart->nY;

        for (int i = 0; i < pPart->nW * pPart->nH; i++) {
            s_aaPixel[nPicture][i] = (uint8_t)(TRIALTRAPART_aPixel[nY + i / pPart->nW][nX + i % pPart->nW] - 'a');
        }
        s_aPicture[nPicture] = (SPR){pPart->nW, pPart->nH, pPart->nOriginX, pPart->nOriginY, SPR_FLAG_PALETTED | SPR_FLAG_TRANSPARENT,
                                     0, 0, 0, s_aPalette, s_aPalette, s_aaPixel[nPicture]};
    }
    return &s_aPicture[nPicture];
}

static void trialtrap_Show(int nPart, int nFrame, int nX, int nY)
{
    SPR_Draw(trialtrap_GetPicture(nPart, nFrame), MAP_SCREEN_X(nX), MAP_SCREEN_Y(nY));
}

/* Where an element breaks out: an effect of the game's own (EFFECTINFOBASE), a part of its frames, and how far
 * below its place it stands */
typedef struct TRIALBURST {
    uint16_t nEffectID;
    uint8_t  nFirst, nCount;
    int8_t   nBelow;
} TRIALBURST;

static const TRIALBURST s_aBurst[ELEMENT_COUNT] = {
    [ELEMENT_FIRE]      = {189, 0, 12, 8},  /* a pillar of fire */
    [ELEMENT_FREEZE]    = {574, 7, 4, 36},  /* blocks of ice */
    [ELEMENT_WIND]      = {655, 0, 8, 10},  /* a whirlwind */
    [ELEMENT_DIVINE]    = {550, 0, 16, 10}, /* a beam of light */
    [ELEMENT_DARKNESS]  = {444, 0, 8, 10},
    [ELEMENT_POISON]    = {469, 2, 8, 8},   /* a cloud */
    [ELEMENT_CALM]      = {336, 0, 6, -18},
    [ELEMENT_BLOOD]     = {423, 0, 14, 4},  /* swords that cross */
    [ELEMENT_LIGHTNING] = {216, 0, 10, 0},  /* the Priest's */
    [ELEMENT_MOON]      = {525, 0, 7, 34},
    [ELEMENT_SOUL]      = {431, 0, 10, 14},  /* souls that fall */
    [ELEMENT_NATURE]    = {522, 0, 7, 34},
    [ELEMENT_HELL]      = {371, 2, 10, 20}, /* the ground blows up */
};

static void trialtrap_ShowBurst(int nTime, int nX, int nY)
{
    const TRIALBURST *p = &s_aBurst[s_nElement];
    const EFFECTINFOBASE_Record *pInfo = EFFECTINFOBASE_GET(p->nEffectID);

    SNASYS_DrawAnimationAsPaletteID(pInfo->nSprite, pInfo->nAnimation, p->nFirst + nTime * p->nCount / VENT_BURST, MAP_SCREEN_X(nX),
                                    MAP_SCREEN_Y(nY - p->nBelow), 0, pInfo->nPalette);
}

/* In front of the hero, or behind him */
static int trialtrap_IsAbove(int nY)
{
    return PLAYER_pActivePlayer == NULL || nY >= PLAYER_pActivePlayer->nY;
}

static void trialtrap_DrawHole(const TRIALHOLE *p, int bAbove)
{
    static const uint8_t s_aFlame[] = {3, 3, 4, 4, 5, 5, 4, 5, 5, 4, 4, 5, 5, 4, 5, 6, 6, 6, 7, 7};
    const int nTime = trialtrap_GetHoleTime(p), nOut = nTime - HOLES_WARN;
    int nPart = TRIALTRAPART_SPIKE, nFrame;

    if (p->bJet && nTime >= 0) {
        nPart = TRIALTRAPART_JET;
        nFrame = nOut >= 0 ? s_aFlame[nOut] : nTime < 4 ? 0 : 1 + nTime / 2 % 2;
    } else if (nTime < 0) {
        nFrame = 0;
    } else {
        nFrame = nOut < 0 ? (nTime < HOLES_WARN - 2 ? 1 : 2) : nOut < 1 ? 3 : nOut < 4 ? 4 : nOut < HOLES_OUT - 4 ? 5 : nOut < HOLES_OUT - 2 ? 3 : 2;
    }
    if (bAbove == (nOut >= 0 && trialtrap_IsAbove(p->nY))) {
        trialtrap_Show(nPart, nFrame, p->nX, p->nY);
    }
}

static void trialtrap_DrawRam(const TRIALPLACE *p, int bAbove)
{
    static const uint8_t s_aFar[] = {2, 10, 26, 40, 40}; /* as in traps.js: how far out its foot is */
    const int nTime = trialtrap_GetRamTime(p), nOut = nTime - RAM_WARN, nBack = nOut - RAM_STRIKE - RAM_HOLD;
    const int nFrame = nOut < 0 ? 0 : nOut < 2 ? 1 + nOut : nOut < RAM_STRIKE + 1 ? 3 : nBack < 0 ? 4 : nBack < RAM_BACK / 2 ? 2 : 1;

    if (bAbove == (nFrame > 0 && trialtrap_IsAbove(p->nY + s_aFar[nFrame]))) {
        trialtrap_Show(TRIALTRAPART_RAM, nFrame, p->nX + (nTime >= 0 && nOut < 0 ? nTime / 2 % 2 : 0), p->nY);
    }
}

void TRIALTRAP_Draw(int bAbove)
{
    if (GRP_nBPP != 2) {
        return;
    }
    for (int i = 0; i < s_nPits && !bAbove; i++) {
        trialtrap_Show(TRIALTRAPART_BLADES, s_nWave > 0 ? s_nTick % 4 : 0, s_aPit[i].nX, s_aPit[i].nY);
    }
    for (int i = 0; i < s_nRams; i++) {
        trialtrap_DrawRam(&s_aRam[i], bAbove);
    }
    for (int i = 0; i < s_nJaws && !bAbove; i++) {
        const int nTime = s_aJaws[i].nTime;

        trialtrap_Show(TRIALTRAPART_JAWS, nTime == 0 ? 0 : nTime < 2 ? 1 : nTime <= 2 + JAWS_BITE ? 2 : nTime < JAWS_SHUT ? 3 : 4,
                       s_aJaws[i].nX, s_aJaws[i].nY);
    }
    for (int i = 0; i < s_nHoles; i++) {
        trialtrap_DrawHole(&s_aHole[i], bAbove);
    }
    for (int i = 0; i < VENTS + HUNTS && s_nWave > 0; i++) {
        const TRIALVENT *p = &s_aVent[i];
        const int nTime = -p->nTime;

        if ((i >= s_nVents && i < VENTS) || nTime < 0) {
            continue;
        }
        if (nTime < VENT_WARN && !bAbove) {
            trialtrap_Show(TRIALTRAPART_MARK, nTime * 4 / VENT_WARN, p->nX, p->nY);
        } else if (nTime >= VENT_WARN && nTime < VENT_WARN + VENT_BURST && bAbove == trialtrap_IsAbove(p->nY)) {
            trialtrap_ShowBurst(nTime - VENT_WARN, p->nX, p->nY);
        }
    }
    for (int i = 0; i < trialtrap_CountBalls(); i++) {
        const TRIALBALL *p = &s_aBall[i];
        const int nTurn = s_nTick % 4;

        if (bAbove == trialtrap_IsAbove(p->nY)) {
            trialtrap_Show(TRIALTRAPART_BALL, p->nStepX + p->nStepY > 0 ? nTurn : 3 - nTurn, p->nX, p->nY);
        }
    }
}
