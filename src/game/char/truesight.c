/* truesight.c - see truesight.h. The eye is an Eye of Horus, drawn with Codixel. */
#include "game/char/truesight.h"

#include <stddef.h>

#include "game/char/mastermode.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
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
#define EYE_MID_X 7  /* of the pupil */
#define EYE_LIFT  26 /* from the middle of the face to the top of the eye */

enum { EYE_OPEN, EYE_GLOW, EYE_HALF, EYE_SHUT, EYE_COUNT };

static const char s_aEye[EYE_COUNT][EYE_H][EYE_W + 1] = {
    { /* open */
        "....ooooo........",
        "..ooGGGGGooo.....",
        ".oggooooogggoo...",
        "ogooooooooooggo..",
        ".oooGGGGGGoooodo.",
        ".oggWpvvpWggoooo.",
        "ogWWpvVXvpWWgggdo",
        "odgwwpvvpwwggooo.",
        ".oodgggggggdo.oo.",
        "...ogoogoooo.oggo",
        "...ogo.oggooogogo",
        "...odo..oodggo.o.",
        "....o.....ooo....",
    },
    { /* glow */
        "....ooooo........",
        "..ooGGGGGooo.....",
        ".oggooooogggoo...",
        "ogooooooooooggo..",
        ".oooGGGGGGoooodo.",
        ".oggWvVVvWggoooo.",
        "ogWWvVXXVvWWgggdo",
        "odgwwvVVvwwggooo.",
        ".oodgggggggdo.oo.",
        "...ogoogoooo.oggo",
        "...ogo.oggooogogo",
        "...odo..oodggo.o.",
        "....o.....ooo....",
    },
    { /* half */
        "....ooooo........",
        "..ooGGGGGooo.....",
        ".oggooooogggoo...",
        "ogoo.....oooggo..",
        ".o.ooooooooooo...",
        ".ooGGGGGGGGGoooo.",
        "ogGWpvVXvpWGgggdo",
        "odgwwpvvpwwggooo.",
        ".oodgggggggdo.oo.",
        "...ogoogoooo.oggo",
        "...ogo.oggooogogo",
        "...odo..oodggo.o.",
        "....o.....ooo....",
    },
    { /* shut */
        "....ooooo........",
        "..ooGGGGGooo.....",
        ".oggooooogggoo...",
        "ogoo.....oooggo..",
        ".o..........oo...",
        ".oooooooooooooo..",
        "ogGGGGGGGGGgggdo.",
        "odddddddddddgoo..",
        ".oodgggggggdo.oo.",
        "...ogoogoooo.oggo",
        "...ogo.oggooogogo",
        "...odo..oodggo.o.",
        "....o.....ooo....",
    },
};

/* What is shown, for how many frames of the game */
static const struct {
    uint8_t nEye, nFrames;
} s_aStep[] = {{EYE_OPEN, 22}, {EYE_GLOW, 8}, {EYE_OPEN, 22}, {EYE_HALF, 2}, {EYE_SHUT, 3}, {EYE_HALF, 2}};

#define STEP_COUNT ((int)(sizeof(s_aStep) / sizeof(s_aStep[0])))

static int truesight_GetEye(int64_t nFrame)
{
    int nTotal = 0;
    int nTime;
    int i = 0;

    for (int k = 0; k < STEP_COUNT; k++) {
        nTotal += s_aStep[k].nFrames;
    }
    for (nTime = (int)(nFrame % nTotal); nTime >= s_aStep[i].nFrames; i++) {
        nTime -= s_aStep[i].nFrames;
    }
    return s_aStep[i].nEye;
}

/* 0xRRGGBB */
static unsigned truesight_GetColor(char c)
{
    switch (c) {
    case 'G':
        return 0xffe9a0;
    case 'g':
        return 0xf0b83c;
    case 'd':
        return 0xa8641c;
    case 'W':
        return 0xfff8e8;
    case 'w':
        return 0xc9b8c8;
    case 'p':
        return 0x2a1040;
    case 'v':
        return 0x8a2be2;
    case 'V':
        return 0xe08cff;
    case 'X':
        return 0xffffff;
    default: /* 'o', the outline */
        return 0x1a0f1e;
    }
}

/* Horns, legs, tentacles and the like go higher than others above the middle of the face */
static int truesight_GetExtraLift(const CHAR *pChar)
{
    static const struct {
        uint8_t nType, nLift; /* ANIMATIONTYPEBASE row, pixels */
    } s_aLift[] = {{4, 3},  {5, 7},  {9, 7},  {13, 7}, {15, 5}, {16, 2},  {17, 9}, {22, 8},
                   {26, 7}, {28, 3}, {31, 8}, {38, 2}, {49, 9}, {51, 24}, {52, 40}};
    const int nType = CHAR_GetAnimationType(pChar);

    for (size_t i = 0; i < sizeof(s_aLift) / sizeof(s_aLift[0]); i++) {
        if (s_aLift[i].nType == nType) {
            return s_aLift[i].nLift;
        }
    }
    return 0;
}

/* Into the picture of the map, which has 565 */
void TRUESIGHT_Draw(CHAR *pChar, int x, int y)
{
    const char(*pEye)[EYE_W + 1];
    int nFaceX, nFaceY;
    int nLeft, nTop;

    if (!TRUESIGHT_Has(pChar) || pChar->nState != CHAR_STATE_NORMAL || GRP_nBPP != 2) {
        return;
    }
    CHAR_GetFaceOffset(pChar, &nFaceX, &nFaceY);
    pEye = s_aEye[truesight_GetEye(g_nGlobalFrame)];
    if (pChar->nDirection3 != 1) { /* 1: looks to the right (UTIL_GetDirectionFrameEx) */
        nFaceX = -nFaceX;
    }
    nLeft = GRP_nDisplayBX + x + nFaceX - EYE_MID_X;
    nTop = GRP_nDisplayBY + y - nFaceY - EYE_LIFT - truesight_GetExtraLift(pChar);
    for (int j = MATH_Max(0, GRP_nClipBY - nTop); j < EYE_H && nTop + j <= GRP_nClipEY; j++) {
        uint16_t *pLine = (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (nTop + j));

        for (int i = MATH_Max(0, GRP_nClipBX - nLeft); i < EYE_W && nLeft + i <= GRP_nClipEX; i++) {
            if (pEye[j][i] != '.') {
                const unsigned nColor = truesight_GetColor(pEye[j][i]);

                pLine[nLeft + i] = (uint16_t)((nColor >> 19 & 31) << 11 | (nColor >> 10 & 63) << 5 | (nColor >> 3 & 31));
            }
        }
    }
}
