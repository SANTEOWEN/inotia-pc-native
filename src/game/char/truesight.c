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

/* ---- when it is open ------------------------------------------------------------------- */

enum { PHASE_CLOSED, PHASE_LOST, PHASE_OPEN }; /* lost: somebody hides from it */

typedef struct TRUESIGHT {
    uint8_t nPhase;
    int16_t nLeft; /* frames, not when closed */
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

static int truesight_IsHidden(const CHAR *pChar)
{
    return (pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)) != 0;
}

static void truesight_SetPhase(TRUESIGHT *pSight, int nPhase, int nFrames)
{
    pSight->nPhase = (uint8_t)nPhase;
    pSight->nLeft = (int16_t)nFrames;
}

/* Is somebody hidden where it would see and attack him? */
static int truesight_IsHiddenNear(CHAR *pChar)
{
    const int nSight = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT);

    if (MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_DRAWFLAG_PEACEFUL) {
        return 0;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL && truesight_IsHidden(pMember) &&
            MAP_GetWaitCoordDistance(pChar->nX, pChar->nY, pMember->nX, pMember->nY) <= nSight) {
            return 1;
        }
    }
    return 0;
}

/* The eye has closed: as when somebody hides (CHARSYSTEM_ForgetMeAsTarget) */
static void truesight_ForgetHidden(CHAR *pChar)
{
    if (pChar->pTarget != NULL && TRUESIGHT_IsHiddenFrom(pChar->pTarget, pChar)) {
        TRUESIGHT_OnHide(pChar, pChar->pTarget);
        CHAR_SetTarget(pChar, NULL);
    }
    if (pChar->pNextTarget != NULL && TRUESIGHT_IsHiddenFrom(pChar->pNextTarget, pChar)) {
        TRUESIGHT_OnHide(pChar, pChar->pNextTarget);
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

/* The time begins when it fights, with him or with somebody else */
void TRUESIGHT_OnHide(CHAR *pChar, const CHAR *pHidden)
{
    TRUESIGHT *pSight = truesight_Get(pChar);

    if (pSight != NULL && pSight->nPhase == PHASE_CLOSED && truesight_IsBoss(pChar) &&
        (pChar->pTarget == pHidden || pChar->pNextTarget == pHidden || (pChar->nFlags & CHAR_FLAG_COMBAT))) {
        truesight_SetPhase(pSight, PHASE_LOST, TRUESIGHT_ESCAPE);
    }
}

void TRUESIGHT_Process(CHAR *pChar)
{
    TRUESIGHT *pSight = truesight_Get(pChar);

    if (pSight == NULL || GAMESTATE_nState == 1 || !truesight_IsBoss(pChar)) {
        return;
    }
    if (pSight->nPhase == PHASE_CLOSED) {
        if (truesight_IsHiddenNear(pChar)) { /* came hidden */
            truesight_SetPhase(pSight, PHASE_LOST, TRUESIGHT_ESCAPE);
        }
    } else if (--pSight->nLeft <= 0) {
        if (pSight->nPhase == PHASE_LOST) {
            truesight_SetPhase(pSight, PHASE_OPEN, TRUESIGHT_OPEN);
            if ((pChar->nFlags & CHAR_FLAG_COMBAT) && HATESYSTEM_GetMaxHateSlot(pChar) < 0) {
                CHAR_StopCombat(pChar); /* the old fight; it begins a new one */
            }
            pChar->nAIWait = 0; /* does not step back any more */
            if (CHAR_IsCurrentActionStand(pChar) && CHAR_FindBuff(pChar, BUFF_FROZEN) == NULL) {
                CHAR_ProcessAI(pChar); /* now, not when it has stood for a while */
            }
        } else {
            truesight_SetPhase(pSight, PHASE_CLOSED, 0);
            truesight_ForgetHidden(pChar);
        }
    }
}

int TRUESIGHT_IsOn(const CHAR *pChar)
{
    const TRUESIGHT *pSight = truesight_Get(pChar);

    return pSight != NULL && pSight->nPhase == PHASE_OPEN && truesight_IsBoss(pChar);
}

int TRUESIGHT_IsSearching(const CHAR *pChar)
{
    const TRUESIGHT *pSight = truesight_Get(pChar);

    return pSight != NULL && pSight->nPhase == PHASE_LOST && truesight_IsBoss(pChar);
}

int TRUESIGHT_GetSight(CHAR *pChar)
{
    const int nSight = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT);

    return TRUESIGHT_IsOn(pChar) ? MATH_Max(nSight, TRUESIGHT_RANGE) : nSight;
}

int TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho)
{
    return truesight_IsHidden(pTarget) && !TRUESIGHT_IsOn(pWho);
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
    if (pSight->nPhase == PHASE_LOST && pSight->nLeft < TRUESIGHT_FADE) {
        return (unsigned)(EYE_ALPHA * (TRUESIGHT_FADE - pSight->nLeft) / TRUESIGHT_FADE);
    }
    return pSight->nPhase == PHASE_OPEN ? EYE_ALPHA : 0;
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

int TRUESIGHT_GetEyeTop(CHAR *pChar)
{
    return truesight_GetHeight(pChar) + EYE_GAP + EYE_H;
}
