/* truesight.c - see truesight.h. The eye is an Eye of Horus, drawn with Codixel. */
#include "game/char/truesight.h"

#include <stddef.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/sgl/grp.h"
#include "game/state/state.h"
#include "game/sys/math.h"

/* ---- the spell -------------------------------------------------------------------------- */

/* 2 and 3: asleep and stunned, 8 cannot do anything either (CHAR_ProcessAI) */
#define NO_CAST_STATES \
    (CHARSTATE_BIT(CHARSTATE_SLEEP) | CHARSTATE_BIT(CHARSTATE_STUN) | CHARSTATE_BIT(8) | \
     CHARSTATE_BIT(CHARSTATE_SILENCE))

enum { PHASE_IDLE, PHASE_WAIT, PHASE_CAST, PHASE_ON }; /* idle: nobody is there */

typedef struct TRUESIGHT {
    uint8_t nPhase;
    int16_t nLeft; /* frames */
} TRUESIGHT;

static TRUESIGHT s_aSight[CHARSYSTEM_POOL_SIZE];

static TRUESIGHT *truesight_Get(const CHAR *pChar)
{
    return pChar >= CHARSYSTEM_pPool && pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE
               ? &s_aSight[pChar - CHARSYSTEM_pPool]
               : NULL;
}

static int truesight_IsBoss(const CHAR *pChar)
{
    return MASTERMODE_IsBoss(pChar) && pChar->nTeam == CHAR_TEAM_ENEMY;
}

/* It fights, or somebody whom it would attack is near, hidden or not. bBegun: the fight has
 * begun, and it still looks for somebody who went a few steps away */
static int truesight_IsAwake(CHAR *pChar, int bBegun)
{
    int nSight;

    if (pChar->nFlags & CHAR_FLAG_COMBAT) {
        return 1;
    }
    if (MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_DRAWFLAG_PEACEFUL) {
        return 0;
    }
    nSight = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT);
    if (bBegun) {
        nSight = MATH_Max(nSight, TRUESIGHT_RANGE);
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL &&
            MAP_GetWaitCoordDistance(pChar->nX, pChar->nY, pMember->nX, pMember->nY) <= nSight) {
            return 1;
        }
    }
    return 0;
}

static void truesight_SetPhase(TRUESIGHT *pSight, int nPhase, int nFrames)
{
    pSight->nPhase = (uint8_t)nPhase;
    pSight->nLeft = (int16_t)nFrames;
}

/* As when somebody hides (CHARSYSTEM_ForgetMeAsTarget): it looks for another one */
static void truesight_ForgetHidden(CHAR *pChar)
{
    if (pChar->pTarget != NULL && TRUESIGHT_IsHiddenFrom(pChar->pTarget, pChar)) {
        CHAR_SetTarget(pChar, NULL);
    }
    if (pChar->pNextTarget != NULL && TRUESIGHT_IsHiddenFrom(pChar->pNextTarget, pChar)) {
        pChar->pNextTarget = NULL;
        pChar->pNextAction = CHAR_FindAction(pChar, ACT_STAND);
    }
}

void TRUESIGHT_Reset(const CHAR *pChar)
{
    TRUESIGHT *pSight = truesight_Get(pChar);

    if (pSight != NULL) {
        memset(pSight, 0, sizeof *pSight);
    }
}

void TRUESIGHT_Process(CHAR *pChar)
{
    TRUESIGHT *pSight = truesight_Get(pChar);

    if (pSight == NULL || GAMESTATE_nState == 1 || !truesight_IsBoss(pChar)) {
        return;
    }
    if (pSight->nLeft > 0) {
        pSight->nLeft--;
    }
    switch (pSight->nPhase) {
    case PHASE_IDLE:
        if (truesight_IsAwake(pChar, 0)) {
            truesight_SetPhase(pSight, PHASE_WAIT, MATH_GetRandom(TRUESIGHT_FIRST_MIN, TRUESIGHT_FIRST_MAX));
        }
        break;
    case PHASE_WAIT:
        if (pSight->nLeft > 0) {
            break;
        }
        if (!truesight_IsAwake(pChar, 1)) {
            pSight->nPhase = PHASE_IDLE;
        } else if ((pChar->nStateMask & NO_CAST_STATES) == 0 && CHAR_FindBuff(pChar, BUFF_FROZEN) == NULL) {
            truesight_SetPhase(pSight, PHASE_CAST, TRUESIGHT_CAST);
        }
        break;
    case PHASE_CAST:
        if (pSight->nLeft == 0) {
            truesight_SetPhase(pSight, PHASE_ON, TRUESIGHT_TIME);
        }
        break;
    case PHASE_ON:
        if (pSight->nLeft == 0) {
            truesight_SetPhase(pSight, PHASE_WAIT, MATH_GetRandom(TRUESIGHT_BREAK_MIN, TRUESIGHT_BREAK_MAX));
            truesight_ForgetHidden(pChar);
        }
        break;
    }
}

int TRUESIGHT_IsOn(const CHAR *pChar)
{
    const TRUESIGHT *pSight = truesight_Get(pChar);

    return pSight != NULL && pSight->nPhase == PHASE_ON && truesight_IsBoss(pChar);
}

int TRUESIGHT_GetSight(CHAR *pChar, const CHAR *pTarget)
{
    const int nSight = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT);

    return (pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)) != 0 && TRUESIGHT_IsOn(pChar)
               ? MATH_Max(nSight, TRUESIGHT_RANGE)
               : nSight;
}

int TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho)
{
    return (pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)) != 0 && !TRUESIGHT_IsOn(pWho);
}

/* ---- the eye --------------------------------------------------------------------------- */

#define EYE_W     17
#define EYE_H     13
#define EYE_GAP   4  /* pixels between it and the boss */
#define EYE_ALPHA 60 /* percent, when it is there in full */

static const char s_aEye[EYE_H][EYE_W + 1] = {
    "....ooooo........",
    "..ooGGGGGooo.....",
    ".oggooooogggoo...",
    "ogooooooooooggo..",
    ".oooGGGGGGoooodo.",
    ".ogg.pvvp.ggoooo.",
    "og..pvVVvp..gggdo",
    "odg..pvvp..ggooo.",
    ".oodgggggggdo.oo.",
    "...ogoogoooo.oggo",
    "...ogo.oggooogogo",
    "...odo..oodggo.o.",
    "....o.....ooo....",
};

/* How high the middle of a boss is while it stands: the highest of all views. In pixels by
 * ANIMATIONTYPEBASE row, measured from what CHAR_DrawEx draws */
static const uint8_t s_aHeight[] = {
    [0] = 39, [2] = 15, [3] = 33, [4] = 36, [5] = 39, [6] = 16, [7] = 34, [8] = 22,
    [9] = 28, [10] = 22, [11] = 28, [12] = 25, [13] = 27, [14] = 13, [15] = 52, [16] = 39,
    [17] = 49, [18] = 44, [19] = 37, [20] = 40, [21] = 30, [22] = 57, [26] = 41, [27] = 32,
    [28] = 46, [31] = 43, [33] = 44, [34] = 42, [38] = 87, [49] = 75, [51] = 144, [52] = 179,
    [53] = 62,
};

#define HEIGHT_COUNT ((int)(sizeof(s_aHeight) / sizeof(s_aHeight[0])))
#define HEIGHT_OTHER 40

#define TYPE_COSTUME  34 /* people in armour */
#define COSTUME_TALL  36 /* the one with the high helmet (Slayer Jurupaz) */
#define HEIGHT_TALL   50

static int truesight_GetHeight(CHAR *pChar)
{
    const int nType = CHAR_GetAnimationType(pChar);

    if (nType == TYPE_COSTUME && CHAR_GetDisplayInfo(pChar) == COSTUME_TALL) {
        return HEIGHT_TALL;
    }
    return nType >= 0 && nType < HEIGHT_COUNT && s_aHeight[nType] != 0 ? s_aHeight[nType] : HEIGHT_OTHER;
}

/* 0xRRGGBB */
static unsigned truesight_GetColor(char c)
{
    switch (c) {
    case 'G':
        return 0xb4ecff;
    case 'g':
        return 0x46a8ff;
    case 'd':
        return 0x1f5fc4;
    case 'p':
        return 0x2a1040;
    case 'v':
        return 0x8a2be2;
    case 'V':
        return 0xe08cff;
    default: /* 'o', the outline */
        return 0x1a0f1e;
    }
}

/* Percent. It comes slowly, as a warning */
static unsigned truesight_GetAlpha(const CHAR *pChar)
{
    const TRUESIGHT *pSight = truesight_Get(pChar);

    if (pSight == NULL || !truesight_IsBoss(pChar)) {
        return 0;
    }
    if (pSight->nPhase == PHASE_CAST) {
        return (unsigned)(EYE_ALPHA * (TRUESIGHT_CAST - pSight->nLeft) / TRUESIGHT_CAST);
    }
    return pSight->nPhase == PHASE_ON ? EYE_ALPHA : 0;
}

static unsigned truesight_Mix(unsigned nUnder, unsigned nOver, unsigned nAlpha)
{
    return (nUnder * (100 - nAlpha) + nOver * nAlpha) / 100;
}

/* Into the picture of the map, which has 565 */
void TRUESIGHT_Draw(CHAR *pChar, int x, int y)
{
    const unsigned nAlpha = truesight_GetAlpha(pChar);
    int nLeft, nTop;

    if (nAlpha == 0 || pChar->nState != CHAR_STATE_NORMAL || GRP_nBPP != 2) {
        return;
    }
    nLeft = GRP_nDisplayBX + x - EYE_W / 2;
    nTop = GRP_nDisplayBY + y - truesight_GetHeight(pChar) - EYE_GAP - EYE_H;
    for (int j = MATH_Max(0, GRP_nClipBY - nTop); j < EYE_H && nTop + j <= GRP_nClipEY; j++) {
        uint16_t *pLine = (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (nTop + j));

        for (int i = MATH_Max(0, GRP_nClipBX - nLeft); i < EYE_W && nLeft + i <= GRP_nClipEX; i++) {
            const unsigned nUnder = pLine[nLeft + i];
            unsigned nColor;

            if (s_aEye[j][i] == '.') {
                continue;
            }
            nColor = truesight_GetColor(s_aEye[j][i]);
            pLine[nLeft + i] = (uint16_t)(truesight_Mix(nUnder >> 11, nColor >> 19, nAlpha) << 11 |
                                          truesight_Mix(nUnder >> 5 & 63, nColor >> 10 & 63, nAlpha) << 5 |
                                          truesight_Mix(nUnder & 31, nColor >> 3 & 31, nAlpha));
        }
    }
}
