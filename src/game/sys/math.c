/* MATH: integer trigonometry, small helpers and the game's random numbers. */
#include "game/sys/math.h"

/* 0x2d70ac: sin(0..90 degrees) * 100 */
static const int MATH_nSin100[91] = {
    0, 2, 3, 5, 7, 9, 10, 12, 14, 16, 17, 19, 21, 22, 24,
    26, 28, 29, 31, 33, 34, 36, 37, 39, 41, 42, 44, 45, 47, 48,
    50, 52, 53, 54, 56, 57, 59, 60, 62, 63, 64, 66, 67, 68, 69,
    71, 72, 73, 74, 75, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86,
    87, 87, 88, 89, 90, 91, 91, 92, 93, 93, 94, 95, 95, 96, 96,
    97, 97, 97, 98, 98, 98, 99, 99, 99, 99, 100, 100, 100, 100, 100,
    100,
};

/* 0x2d7218: state of the linear congruential generator */
static int64_t MATH_nRandSeed = 1;

/* 0x1495e0 size 176 */
int MATH_Sin100(int nDegree)
{
    unsigned nAngle;

    nDegree %= 360;
    if (nDegree < 0)
        nDegree += 360;
    nAngle = (unsigned)nDegree;
    if (nAngle < 90)
        return MATH_nSin100[nAngle];
    if (nAngle < 180)
        return MATH_nSin100[180 - nAngle];
    if (nAngle < 270)
        return -MATH_nSin100[nAngle - 180];
    return -MATH_nSin100[360 - nAngle];
}

/* 0x149690 size 188 */
int MATH_Cos100(int nDegree)
{
    return MATH_Sin100(nDegree + 90);
}

/* 0x14974c size 12 */
int MATH_Max(int a, int b)
{
    return a > b ? a : b;
}

/* 0x149758 size 12 */
int MATH_Min(int a, int b)
{
    return a < b ? a : b;
}

/* 0x149764 size 12 */
int MATH_Abs(int n)
{
    return n < 0 ? -n : n;
}

/* 0x149770 size 20 */
int MATH_Sign(int n)
{
    return n > 0 ? 1 : -(n != 0);
}

/* 0x149784 size 48: octagonal approximation, no square root */
int MATH_GetDistance(int x1, int y1, int x2, int y2)
{
    unsigned dx = (unsigned)MATH_Abs(x1 - x2);
    unsigned dy = (unsigned)MATH_Abs(y1 - y2);
    unsigned nMin = dx < dy ? dx : dy;

    return (int)(dx + dy - (nMin >> 2) - (nMin >> 1) + (nMin >> 3));
}

/* 0x1497b4 size 16 */
void MATH_SetRandom(int64_t nSeed)
{
    MATH_nRandSeed = nSeed;
}

/* PORT: not in the original */
int64_t MATH_GetRandomSeed(void)
{
    return MATH_nRandSeed;
}

/* 0x1497c4 size 44 */
int MATH_GetRandomAsLinear(void)
{
    MATH_nRandSeed = (int64_t)((uint64_t)MATH_nRandSeed * 0x41c64e6d + 0x3039);
    return (int)(((uint32_t)MATH_nRandSeed >> 16) & 0x7fff);
}

/* 0x1497f0 size 80 */
int MATH_GetRandom(int nMin, int nMax)
{
    if (nMin == nMax)
        return nMin;
    if (nMin > nMax) {
        int nSwap = nMin;
        nMin = nMax;
        nMax = nSwap;
    }
    return nMin + MATH_GetRandomAsLinear() % (nMax - nMin + 1);
}
