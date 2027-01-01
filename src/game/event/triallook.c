/* triallook.c - see triallook.h. */
#include "game/event/triallook.h"

#include <stddef.h>

#include "game/char/element.h"
#include "game/event/trialmap.h"
#include "game/sys/math.h"

/* MAPCOLORBASE */
enum {
    COLOR_GREEN,      /* and a brown cave */
    COLOR_AUTUMN = 3, /* red trees; yellow caves and deserts */
    COLOR_NIGHT,      /* blue woods, caves nearly black with green crystals */
    COLOR_SNOW,
    COLOR_DUSK,       /* brown */
    COLOR_MAGIC,      /* blue, with purple trees */
    COLOR_SWAMP,
    COLOR_MIDNIGHT,
    COLOR_GOLD
};

typedef struct TRIALLOOK {
    uint8_t nGround, nColor, nTint;
} TRIALLOOK;

#define DESERT TRIALGROUND_DESERT
#define FOREST TRIALGROUND_FOREST
#define CAVE   TRIALGROUND_CAVE

static const TRIALLOOK s_aaLook[ELEMENT_COUNT][TRIALLOOK_COUNT] = {
    [ELEMENT_FIRE] = {{DESERT, COLOR_AUTUMN, 0}, {CAVE, COLOR_GREEN, 45}, {FOREST, COLOR_AUTUMN, 35}, {DESERT, COLOR_AUTUMN, 55}},
    [ELEMENT_FREEZE] = {{FOREST, COLOR_SNOW, 15}, {CAVE, COLOR_SNOW, 35}, {CAVE, COLOR_MAGIC, 25}, {DESERT, COLOR_SNOW, 70}},
    [ELEMENT_WIND] = {{FOREST, COLOR_GOLD, 0}, {DESERT, COLOR_AUTUMN, 45}, {FOREST, COLOR_GREEN, 45}, {CAVE, COLOR_AUTUMN, 60}},
    [ELEMENT_DIVINE] = {{FOREST, COLOR_GOLD, 35}, {CAVE, COLOR_AUTUMN, 30}, {DESERT, COLOR_AUTUMN, 60}, {FOREST, COLOR_SNOW, 50}},
    [ELEMENT_DARKNESS] = {{CAVE, COLOR_NIGHT, 30}, {FOREST, COLOR_NIGHT, 35}, {CAVE, COLOR_MAGIC, 70}, {DESERT, COLOR_AUTUMN, 80}},
    [ELEMENT_POISON] = {{FOREST, COLOR_SWAMP, 20}, {CAVE, COLOR_SWAMP, 20}, {FOREST, COLOR_DUSK, 35}, {DESERT, COLOR_AUTUMN, 75}},
    [ELEMENT_CALM] = {{FOREST, COLOR_SNOW, 60}, {FOREST, COLOR_MAGIC, 45}, {DESERT, COLOR_AUTUMN, 75}, {CAVE, COLOR_GREEN, 70}},
    [ELEMENT_BLOOD] = {{CAVE, COLOR_GREEN, 65}, {FOREST, COLOR_AUTUMN, 50}, {DESERT, COLOR_AUTUMN, 75}, {FOREST, COLOR_DUSK, 50}},
    [ELEMENT_LIGHTNING] = {{CAVE, COLOR_MAGIC, 0}, {FOREST, COLOR_MAGIC, 50}, {DESERT, COLOR_AUTUMN, 75}, {CAVE, COLOR_GREEN, 70}},
    [ELEMENT_MOON] = {{FOREST, COLOR_MAGIC, 0}, {FOREST, COLOR_NIGHT, 35}, {CAVE, COLOR_MAGIC, 40}, {DESERT, COLOR_AUTUMN, 75}},
    [ELEMENT_SOUL] = {{CAVE, COLOR_NIGHT, 50}, {FOREST, COLOR_MAGIC, 45}, {DESERT, COLOR_AUTUMN, 75}, {CAVE, COLOR_SWAMP, 55}},
    [ELEMENT_NATURE] = {{FOREST, COLOR_GREEN, 0}, {FOREST, COLOR_AUTUMN, 0}, {FOREST, COLOR_GOLD, 0}, {CAVE, COLOR_GREEN, 55}},
    [ELEMENT_HELL] = {{CAVE, COLOR_GREEN, 75}, {FOREST, COLOR_DUSK, 55}, {DESERT, COLOR_AUTUMN, 75}, {CAVE, COLOR_NIGHT, 45}},
};

static uint16_t s_aTint[0x10000];
static int s_nElement = -1, s_nLook = -1, s_nShape = -1;

int TRIALLOOK_Mix(const uint8_t (*pRamp)[3], int nSteps, int nLight, int nChannel, int nOld, int nShare)
{
    const int nPlace = nLight * (nSteps - 1), nStep = MATH_Min(nPlace / 255, nSteps - 2), nPart = nPlace - nStep * 255;
    const int nNew = pRamp[nStep][nChannel] + (pRamp[nStep + 1][nChannel] - pRamp[nStep][nChannel]) * nPart / 255;

    return (nNew * nShare + nOld * (100 - nShare)) / 100;
}

static void triallook_MakeTint(void)
{
    static const uint8_t s_aaFire[3][3] = {{46, 16, 20}, {178, 76, 44}, {255, 214, 138}}; /* it has no ground of its own */
    const uint8_t (*pRamp)[3] = s_nElement == ELEMENT_FIRE ? s_aaFire : ELEMENT_GetInfo(s_nElement)->aaGround;
    const int nShare = s_aaLook[s_nElement][s_nLook].nTint;

    for (int i = 0; i < 0x10000 && nShare > 0; i++) {
        const int aOld[3] = {(i >> 11) * 255 / 31, (i >> 5 & 63) * 255 / 63, (i & 31) * 255 / 31};
        const int nLight = (aOld[0] * 30 + aOld[1] * 52 + aOld[2] * 18) / 100;
        int aNew[3];

        for (int k = 0; k < 3; k++) {
            /* the darkness of a cave stays black */
            aNew[k] = TRIALLOOK_Mix(pRamp, 3, nLight, k, aOld[k], nLight < 16 ? nShare * nLight / 16 : nShare);
        }
        s_aTint[i] = (uint16_t)(aNew[0] >> 3 << 11 | aNew[1] >> 2 << 5 | aNew[2] >> 3);
    }
}

/* One of nCount, but not nLast */
static int triallook_ChooseOther(int nCount, int nLast)
{
    const int n = MATH_GetRandom(0, nCount - (nLast >= 0 ? 2 : 1));

    return n + (nLast >= 0 && n >= nLast);
}

void TRIALLOOK_Choose(int nElement, int nLook, int nShape)
{
    s_nLook = nLook >= 0 ? nLook % TRIALLOOK_COUNT : triallook_ChooseOther(TRIALLOOK_COUNT, s_nElement == nElement ? s_nLook : -1);
    s_nShape = nShape >= 0 ? nShape % TRIALSHAPE_COUNT : triallook_ChooseOther(TRIALSHAPE_COUNT, s_nShape);
    s_nElement = nElement;
    triallook_MakeTint();
}

int TRIALLOOK_GetGround(void)
{
    return s_aaLook[s_nElement][s_nLook].nGround;
}

int TRIALLOOK_GetShape(void)
{
    return s_nShape;
}

int TRIALLOOK_GetMapColor(void)
{
    return s_aaLook[s_nElement][s_nLook].nColor;
}

const uint16_t *TRIALLOOK_GetTint(void)
{
    return s_aaLook[s_nElement][s_nLook].nTint > 0 ? s_aTint : NULL;
}
