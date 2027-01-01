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
#include "game/draw/map_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/trialtrapart.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

#define CELL       16
#define SECOND     15 /* frames of the game */
#define SAFE       6  /* cells around the start */

#define SPIKES_MAX   96 /* cells */
#define STRIPS       9
#define STRIP_MIN    3  /* cells */
#define STRIP_MAX    12
#define SPIKES_CYCLE (4 * SECOND)
#define SPIKES_WARN  10 /* frames half out */
#define SPIKES_OUT   18

#define VENTS        18
#define HUNTS        4  /* those that come where the hero is */
#define VENT_WARN    20
#define VENT_BURST   8
#define VENT_HURTS   6  /* the first frames of them */
#define REACH_X      23 /* pixels */
#define REACH_Y      14

#define BALLS        4
#define BALL_WAVE    3  /* the first wave with one */
#define BALL_SPEED   3  /* pixels in a frame */
#define BALL_WAY     7  /* cells at least */

#define GUARD_TIME   SECOND /* nothing hurts again so soon */
#define TRIES        600

/* Percent of the whole life */
#define HURT_SPIKES  6
#define HURT_VENT    8
#define HURT_BALL    7
#define HURT_MORE    3  /* percent more for each wave */
#define HURT_OTHERS  35 /* percent of it for those who walk on their own */

typedef struct TRIALSPIKES {
    uint8_t nX, nY;  /* cell */
    uint8_t nDelay;
} TRIALSPIKES;

typedef struct TRIALVENT {
    int nX, nY;
    int nTime;  /* frames until it begins; below 0: since then */
} TRIALVENT;

typedef struct TRIALBALL {
    int nX, nY;
    int nStepX, nStepY;
    int nFrom, nTo; /* of the one that changes */
} TRIALBALL;

static TRIALSPIKES s_aSpikes[SPIKES_MAX];
static TRIALVENT s_aVent[VENTS + HUNTS]; /* the last ones hunt */
static TRIALBALL s_aBall[BALLS];
static int s_nSpikes, s_nVents, s_nBalls;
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

static int trialtrap_HasSpikes(int nX, int nY, int nReach)
{
    for (int i = 0; i < s_nSpikes; i++) {
        if (MATH_Abs(s_aSpikes[i].nX - nX) <= nReach && MATH_Abs(s_aSpikes[i].nY - nY) <= nReach) {
            return 1;
        }
    }
    return 0;
}

/* Across a way, from one side to the other */
static void trialtrap_PlaceStrip(void)
{
    int nBest = STRIP_MAX + 1, nBestX = 0, nBestY = 0, bBestAcross = 0;

    for (int i = 0; i < TRIES / 4; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3), bAcross = MATH_GetRandom(0, 1);
        int nBefore, nLength;

        if (!trialtrap_IsFree(x, y) || trialtrap_HasSpikes(x, y, 7)) {
            continue;
        }
        nBefore = trialtrap_Look(x, y, -bAcross, -!bAcross);
        nLength = nBefore + 1 + trialtrap_Look(x, y, bAcross, !bAcross);
        /* a way, not a hole: one can walk on over it */
        if (nLength >= STRIP_MIN && nLength < nBest && trialtrap_Look(x, y, !bAcross, bAcross) >= 3 &&
            trialtrap_Look(x, y, -!bAcross, -bAcross) >= 3) {
            nBest = nLength;
            nBestX = x - nBefore * bAcross;
            nBestY = y - nBefore * !bAcross;
            bBestAcross = bAcross;
        }
    }
    if (nBest <= STRIP_MAX && s_nSpikes + nBest <= SPIKES_MAX) {
        const int nDelay = MATH_GetRandom(0, SPIKES_CYCLE - 1);

        for (int i = 0; i < nBest; i++) {
            s_aSpikes[s_nSpikes++] =
                (TRIALSPIKES){(uint8_t)(nBestX + i * bBestAcross), (uint8_t)(nBestY + i * !bBestAcross), (uint8_t)nDelay};
        }
    }
}

static void trialtrap_PlaceVents(void)
{
    for (int i = 0; i < TRIES && s_nVents < VENTS; i++) {
        const int x = MATH_GetRandom(2, MAP_nW - 3), y = MATH_GetRandom(2, MAP_nH - 3);
        int bFree = !trialtrap_HasSpikes(x, y, 2);

        for (int k = 0; k < 9; k++) {
            bFree &= trialtrap_IsFree(x + k % 3 - 1, y + k / 3 - 1);
        }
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
    s_nSpikes = s_nVents = s_nBalls = 0;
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
        trialtrap_PlaceStrip();
    }
    trialtrap_PlaceVents();
    trialtrap_PlaceBalls();
    for (int i = VENTS; i < VENTS + HUNTS; i++) {
        s_aVent[i].nTime = INT32_MAX;
    }
}

/* ---- what they do ---------------------------------------------------------------------------------- */

static int trialtrap_GetSpikesFrame(const TRIALSPIKES *p)
{
    const int nTime = s_nWave == 0 ? 0 : (s_nTick + p->nDelay) % SPIKES_CYCLE - (SPIKES_CYCLE - SPIKES_WARN - SPIKES_OUT);

    return nTime < 0 || s_nWave == 0 ? 0 : nTime < SPIKES_WARN ? 1 : 2;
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
    for (int i = 0; i < s_nSpikes; i++) {
        if (s_aSpikes[i].nX == nX / CELL && s_aSpikes[i].nY == nY / CELL && trialtrap_GetSpikesFrame(&s_aSpikes[i]) == 2) {
            return HURT_SPIKES;
        }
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
        }
        s_nWave = 0;
        return;
    }
    s_nWave = nWave;
    s_nTick++;
    trialtrap_ProcessVents();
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

int TRIALTRAP_GetCount(int nKind)
{
    return nKind == TRIALTRAP_SPIKES ? s_nSpikes : nKind == TRIALTRAP_VENT ? s_nVents : s_nBalls;
}

void TRIALTRAP_GetPlace(int nKind, int nIndex, int *pnX, int *pnY)
{
    if (nKind == TRIALTRAP_SPIKES) {
        *pnX = s_aSpikes[nIndex].nX * CELL + CELL / 2;
        *pnY = s_aSpikes[nIndex].nY * CELL + CELL / 2;
    } else if (nKind == TRIALTRAP_VENT) {
        *pnX = s_aVent[nIndex].nX;
        *pnY = s_aVent[nIndex].nY;
    } else {
        *pnX = s_aBall[nIndex].nX;
        *pnY = s_aBall[nIndex].nY;
    }
}

/* ---- how they look ------------------------------------------------------------------------------------ */

#define PICTURES_MAX 32 /* frames of all parts */
#define PICTURE_SIZE (48 * 56)
#define COLORS       16

static uint16_t s_aPalette[COLORS];
static SPR s_aPicture[PICTURES_MAX];
static int s_nPaletteElement = -1;

static void trialtrap_MakePalette(void)
{
    static const uint8_t s_aaRest[COLORS - 8][3] = {{12, 8, 12},     {52, 50, 62},    {100, 100, 116}, {156, 160, 174},
                                                    {224, 228, 236}, {14, 10, 16}, {34, 30, 38},    {0, 0, 0}};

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
        const int bDown = nPart == TRIALTRAPART_MARK, nRow = (TRIALTRAPART_W - pPart->nX) / pPart->nW;
        const int nX = pPart->nX + (bDown ? 0 : nFrame % nRow) * pPart->nW, nY = pPart->nY + (bDown ? nFrame : nFrame / nRow) * pPart->nH;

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

/* What comes out of the ground */
static int trialtrap_GetBurst(void)
{
    static const uint8_t s_aBurst[ELEMENT_COUNT] = {
        [ELEMENT_FIRE] = TRIALTRAPART_FLAME,       [ELEMENT_FREEZE] = TRIALTRAPART_CRYSTAL, [ELEMENT_WIND] = TRIALTRAPART_TWIST,
        [ELEMENT_DIVINE] = TRIALTRAPART_BOLT,      [ELEMENT_DARKNESS] = TRIALTRAPART_FLAME, [ELEMENT_POISON] = TRIALTRAPART_SPLASH,
        [ELEMENT_CALM] = TRIALTRAPART_TWIST,       [ELEMENT_BLOOD] = TRIALTRAPART_SPLASH,   [ELEMENT_LIGHTNING] = TRIALTRAPART_BOLT,
        [ELEMENT_MOON] = TRIALTRAPART_CRYSTAL,     [ELEMENT_SOUL] = TRIALTRAPART_TWIST,     [ELEMENT_NATURE] = TRIALTRAPART_CRYSTAL,
        [ELEMENT_HELL] = TRIALTRAPART_FLAME};

    return s_aBurst[s_nElement];
}

/* In front of the hero, or behind him */
static int trialtrap_IsAbove(int nY)
{
    return PLAYER_pActivePlayer == NULL || nY >= PLAYER_pActivePlayer->nY;
}

void TRIALTRAP_Draw(int bAbove)
{
    if (GRP_nBPP != 2) {
        return;
    }
    for (int i = 0; i < s_nSpikes && !bAbove; i++) {
        trialtrap_Show(TRIALTRAPART_SPIKES, trialtrap_GetSpikesFrame(&s_aSpikes[i]), s_aSpikes[i].nX * CELL + CELL / 2,
                       s_aSpikes[i].nY * CELL + CELL / 2);
    }
    for (int i = 0; i < VENTS + HUNTS && s_nWave > 0; i++) {
        const TRIALVENT *p = &s_aVent[i];
        const int nTime = -p->nTime;

        if ((i >= s_nVents && i < VENTS) || nTime < 0) {
            continue;
        }
        if (nTime < VENT_WARN && !bAbove) {
            trialtrap_Show(TRIALTRAPART_MARK, nTime * 4 / VENT_WARN, p->nX, p->nY);
        } else if (nTime >= VENT_WARN && bAbove == trialtrap_IsAbove(p->nY)) {
            trialtrap_Show(trialtrap_GetBurst(), MATH_Min((nTime - VENT_WARN) * 4 / VENT_BURST, 3), p->nX, p->nY);
        }
    }
    for (int i = 0; i < trialtrap_CountBalls(); i++) {
        const TRIALBALL *p = &s_aBall[i];
        const int nTurn = s_nTick / 2 % 4;

        if (bAbove == trialtrap_IsAbove(p->nY)) {
            trialtrap_Show(TRIALTRAPART_BALL, p->nStepX + p->nStepY > 0 ? nTurn : 3 - nTurn, p->nX, p->nY);
        }
    }
}
