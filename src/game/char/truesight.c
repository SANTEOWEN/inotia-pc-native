/* truesight.c - see truesight.h. The eye is an Eye of Horus, drawn with Codixel. */
#include "game/char/truesight.h"

#include <stddef.h>

#include "game/char/mastermode.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

int TRUESIGHT_Has(const CHAR *pChar)
{
    return MASTERMODE_IsBoss(pChar) && pChar->nTeam == CHAR_TEAM_ENEMY;
}

int TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho)
{
    return (pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)) != 0 && !TRUESIGHT_Has(pWho);
}

/* ---- the eye --------------------------------------------------------------------------- */

#define EYE_W     17
#define EYE_H     13
#define EYE_GAP   4  /* pixels between it and the boss */
#define EYE_ALPHA 60 /* percent */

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

static unsigned truesight_Mix(unsigned nUnder, unsigned nOver)
{
    return (nUnder * (100 - EYE_ALPHA) + nOver * EYE_ALPHA) / 100;
}

/* Into the picture of the map, which has 565 */
void TRUESIGHT_Draw(CHAR *pChar, int x, int y)
{
    int nLeft, nTop;

    if (!TRUESIGHT_Has(pChar) || pChar->nState != CHAR_STATE_NORMAL || GRP_nBPP != 2) {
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
            pLine[nLeft + i] = (uint16_t)(truesight_Mix(nUnder >> 11, nColor >> 19) << 11 |
                                          truesight_Mix(nUnder >> 5 & 63, nColor >> 10 & 63) << 5 |
                                          truesight_Mix(nUnder & 31, nColor >> 3 & 31));
        }
    }
}
