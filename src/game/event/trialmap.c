/* trialmap.c - see trialmap.h.
 *
 * High ground goes all around the map. Its inner edge is drawn with the cliffs of the desert: seen
 * from the south there is a wall of four rows, from the north and the sides only an edge. Pieces of it
 * reach into the map from the left and the right, and some stand alone. */
#include "game/event/trialmap.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/sys/math.h"

#define W TRIALMAP_W
#define H TRIALMAP_H

#define SIDE       2       /* the high ground at the left and at the right, cells */
#define EDGE_L     (SIDE - 1)
#define EDGE_R     (W - SIDE)
#define STACK_MAX  4       /* tiles on top of each other in a cell */
#define THINGS_MAX 520
#define MIRROR     0x800
#define NO_TILE    0
#define ROOM_MIN   1700    /* cells to walk on */
#define TRIES_MAX  60

#define ATTR_BLOCK  0x8
#define ATTR_MIRROR 0x4

#define GROUP_TILE    0x02
#define GROUP_SHADE   0x11
#define GROUP_OBJECT  0x04
#define GROUP_SHADOW  0x23
#define KIND_TILE     0
#define KIND_FEATURE  4

typedef struct TRIALCELL {
    uint16_t nBase;
    uint16_t aTop[STACK_MAX];
    uint16_t nShade;
    uint8_t  bBlock;
    uint8_t  bHigh;  /* high ground, its wall or its edge */
    uint8_t  bWater;
    uint8_t  bTaken; /* something stands there */
} TRIALCELL;

typedef struct TRIALTHING {
    uint8_t nX, nY, nID, bMirror, nGroup;
} TRIALTHING;

static TRIALCELL s_aCell[H][W];
static TRIALTHING s_aThing[THINGS_MAX];
static int s_nThings;
static uint32_t s_nRandom;

/* Random numbers of its own: those of the game go on as they would */
static int trialmap_Roll(int nFrom, int nTo)
{
    s_nRandom ^= s_nRandom << 13;
    s_nRandom ^= s_nRandom >> 17;
    s_nRandom ^= s_nRandom << 5;
    return nFrom + (int)(s_nRandom % (uint32_t)(nTo - nFrom + 1));
}

static TRIALCELL *trialmap_At(int x, int y)
{
    static TRIALCELL s_Outside;

    return x < 0 || y < 0 || x >= W || y >= H ? &s_Outside : &s_aCell[y][x];
}

/* ---- the tiles of the cliffs ------------------------------------------------------------------------ */

static void trialmap_Base(int x, int y, int nTile)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    pCell->nBase = (uint16_t)nTile;
    memset(pCell->aTop, 0, sizeof pCell->aTop);
    pCell->nShade = NO_TILE;
    pCell->bBlock = pCell->bHigh = 1;
}

static void trialmap_Top(int x, int y, int nTile, int bBlock)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    for (int i = 0; i < STACK_MAX; i++) {
        if (pCell->aTop[i] == NO_TILE) {
            pCell->aTop[i] = (uint16_t)nTile;
            break;
        }
    }
    pCell->bHigh = 1;
    pCell->bBlock |= (uint8_t)bBlock;
}

static void trialmap_Shade(int x, int y, int nTile)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    pCell->nShade = (uint16_t)nTile;
}

static void trialmap_Ground(int x, int nFrom, int nTo)
{
    static const uint16_t s_aTile[] = {618, 618, 617, 618, 617 | MIRROR, 547, 618, 548, 617, 549};

    for (int y = nFrom; y <= nTo; y++) {
        trialmap_Base(x, y, s_aTile[trialmap_Roll(0, 9)]);
    }
}

/* The wall from the south. nLevel is the row of its upper edge where it runs straight; a slope takes
 * two columns and changes it by one. Each returns the next column. nTop: the first row of high ground */
static int trialmap_Flat(int x, int nLevel, int nTop)
{
    const int nMirror = x % 2 != 0 ? MIRROR : 0;

    trialmap_Ground(x, nTop, nLevel - 1);
    trialmap_Base(x, nLevel, 451 | nMirror);
    trialmap_Base(x, nLevel + 1, 460 | nMirror);
    trialmap_Base(x, nLevel + 2, 468 | nMirror);
    trialmap_Top(x, nLevel + 3, 477 | nMirror, 0);
    trialmap_Shade(x, nLevel + 3, 1820);
    trialmap_Shade(x, nLevel + 4, 1832);
    return x + 1;
}

static int trialmap_Down(int x, int nLevel, int nTop)
{
    trialmap_Ground(x, nTop, nLevel - 1);
    trialmap_Base(x, nLevel, 452);
    trialmap_Base(x, nLevel + 1, 461);
    trialmap_Base(x, nLevel + 2, 469);
    trialmap_Top(x, nLevel + 3, 478, 1);
    trialmap_Shade(x, nLevel + 3, 1821);
    trialmap_Shade(x, nLevel + 4, 1833);
    x++;
    trialmap_Ground(x, nTop, nLevel - 1);
    trialmap_Base(x, nLevel, 449);
    trialmap_Base(x, nLevel + 1, 462);
    trialmap_Base(x, nLevel + 2, 470);
    trialmap_Base(x, nLevel + 3, 479);
    trialmap_Top(x, nLevel + 4, 483, 0);
    trialmap_Shade(x, nLevel + 4, 1834);
    trialmap_Shade(x, nLevel + 5, 1845);
    return x + 1;
}

static int trialmap_Up(int x, int nLevel, int nTop)
{
    trialmap_Ground(x, nTop, nLevel - 2);
    trialmap_Base(x, nLevel - 1, 473);
    trialmap_Base(x, nLevel, 458);
    trialmap_Base(x, nLevel + 1, 466);
    trialmap_Base(x, nLevel + 2, 475);
    trialmap_Top(x, nLevel + 3, 482, 0);
    trialmap_Shade(x, nLevel + 3, 1830);
    trialmap_Shade(x, nLevel + 4, 1844);
    x++;
    trialmap_Ground(x, nTop, nLevel - 2);
    trialmap_Base(x, nLevel - 1, 450);
    trialmap_Base(x, nLevel, 459);
    trialmap_Base(x, nLevel + 1, 467);
    trialmap_Top(x, nLevel + 2, 476, 1);
    trialmap_Shade(x, nLevel + 2, 1819);
    trialmap_Shade(x, nLevel + 3, 1831);
    return x + 1;
}

/* Where it ends at the left and at the right */
static void trialmap_LeftEnd(int x, int nLevel, int nTop)
{
    for (int y = nTop; y < nLevel; y++) {
        trialmap_Top(x, y, 463, 1);
    }
    trialmap_Top(x, nLevel, 472, 1);
    trialmap_Top(x, nLevel + 1, 480, 1);
    trialmap_Top(x, nLevel + 2, 484, 1);
    trialmap_Top(x, nLevel + 3, 486, 0);
    trialmap_Shade(x, nLevel + 1, 1836);
    trialmap_Shade(x, nLevel + 2, 1848);
    trialmap_Shade(x, nLevel + 3, 1852);
    trialmap_Shade(x, nLevel + 4, 1857);
    trialmap_Shade(x - 1, nLevel + 1, 1835);
    trialmap_Shade(x - 1, nLevel + 2, 1847);
    trialmap_Shade(x - 1, nLevel + 3, 1851);
}

static void trialmap_RightEnd(int x, int nLevel, int nTop)
{
    for (int y = nTop; y < nLevel; y++) {
        trialmap_Top(x, y, 464, 1);
    }
    trialmap_Top(x, nLevel, 474, 1);
    trialmap_Top(x, nLevel + 1, 481, 1);
    trialmap_Top(x, nLevel + 2, 485, 1);
    trialmap_Top(x, nLevel + 3, 487, 0);
    trialmap_Shade(x, nLevel + 1, 1841);
    trialmap_Shade(x, nLevel + 2, 1849);
    trialmap_Shade(x, nLevel + 3, 1853);
    trialmap_Shade(x, nLevel + 4, 1858);
    trialmap_Shade(x + 1, nLevel + 1, 1842);
    trialmap_Shade(x + 1, nLevel + 2, 1850);
    trialmap_Shade(x + 1, nLevel + 3, 1854);
}

/* The wall from column x to nEnd, up and down by chance but between two levels. A slope up begins it
 * (bUpFirst) or one down; nLast: the level where it has to end, -1 any. Returns the level at the end */
static int trialmap_Wall(int x, int nEnd, int nLevel, int nMin, int nMax, const int *pnTop, int bUpFirst, int bUpLast)
{
    int nBefore = 0; /* -1 up, 1 down, 0 flat */

    if (bUpFirst) {
        x = trialmap_Up(x, nLevel--, pnTop[x]);
    } else {
        x = trialmap_Down(x, nLevel++, pnTop[x]);
    }
    while (x <= nEnd - 3) {
        const int nRoll = trialmap_Roll(1, 10);

        if (nRoll <= 3 && nBefore != 1 && nLevel > nMin && nEnd - x >= 5) {
            x = trialmap_Up(x, nLevel--, pnTop[x]);
            nBefore = -1;
        } else if (nRoll >= 8 && nBefore != -1 && nLevel < nMax && nEnd - x >= 5) {
            x = trialmap_Down(x, nLevel++, pnTop[x]);
            nBefore = 1;
        } else {
            x = trialmap_Flat(x, nLevel, pnTop[x]);
            nBefore = 0;
        }
    }
    while (x < nEnd - 1) {
        x = trialmap_Flat(x, nLevel, pnTop[x]);
    }
    if (bUpLast) {
        trialmap_Up(x, nLevel--, pnTop[x]);
    } else {
        trialmap_Down(x, nLevel++, pnTop[x]);
    }
    return nLevel;
}

/* The edge at the north, from column x to nEnd. *pnRow: its row at the start, afterwards at the end. It
 * begins where one comes from below (bFromBelow) or from above, and ends with the corner that goes down
 * (bEndDown) or up. pnTop[x]: the first row below it */
static void trialmap_Edge(int x, int nEnd, int *pnRow, int nMin, int nMax, int bFromBelow, int bEndDown, int *pnTop)
{
    int nRow = *pnRow, nTile = bFromBelow ? 453 : 456;

    trialmap_Top(x, nRow, nTile, 1);
    pnTop[x] = nRow + 1;
    for (x++; x <= nEnd; x++) {
        const int nLeft = nEnd - x;

        pnTop[x] = nRow + 1;
        if (nLeft == 0) {
            trialmap_Top(x, nRow, bEndDown ? 448 : 455, 1);
            break;
        }
        if (nTile == 454 && nLeft >= 4 && nRow > nMin && trialmap_Roll(1, 3) == 1) {
            trialmap_Top(x, nRow--, 455, 1);
            nTile = 453;
        } else if ((nTile == 457 || nTile == 456) && nLeft >= 4 && nRow < nMax && trialmap_Roll(1, 3) == 1) {
            trialmap_Top(x, nRow++, 448, 1);
            nTile = 456;
            pnTop[x] = nRow + 1;
        } else {
            nTile = nTile == 453 || nTile == 447 ? 454 : nTile == 454 || nTile == 456 ? 457 : 447;
        }
        trialmap_Top(x, nRow, nTile, 1);
    }
    *pnRow = nRow;
}

/* ---- pieces of high ground ------------------------------------------------------------------------------ */

/* Nothing but sand in the cells around */
static int trialmap_IsFree(int nX0, int nY0, int nX1, int nY1)
{
    for (int y = nY0; y <= nY1; y++) {
        for (int x = nX0; x <= nX1; x++) {
            const TRIALCELL *pCell = trialmap_At(x, y);

            if (x < 0 || y < 0 || x >= W || y >= H || pCell->bHigh || pCell->bWater || pCell->bTaken) {
                return 0;
            }
        }
    }
    return 1;
}

static void trialmap_Island(int x, int y, int nWidth, int nDepth)
{
    int aTop[W + 1] = {0};
    int nRow = y + 2, nLevel = y + 3 + nDepth;
    const int nEnd = x + nWidth - 1;

    trialmap_Edge(x, nEnd, &nRow, y, y + 2, 1, 1, aTop);
    trialmap_LeftEnd(x, nLevel, aTop[x]);
    nLevel = trialmap_Wall(x + 1, nEnd - 1, nLevel, y + 4, y + 4 + nDepth, aTop, 0, 1);
    trialmap_RightEnd(nEnd, nLevel, aTop[nEnd]);
}

/* A piece that reaches nWidth cells into the map. Its edge begins in row y; returns the last row */
static int trialmap_LeftSpur(int y, int nWidth, int nDepth)
{
    int aTop[W + 1] = {0};
    int nRow = y + 1, nLevel;
    const int nEnd = EDGE_L + nWidth;

    trialmap_Top(EDGE_L, y, 488, 1);
    trialmap_Top(EDGE_L + 1, y, 448, 1);
    trialmap_Edge(EDGE_L + 1, nEnd, &nRow, y + 1, y + 3, 0, 1, aTop);
    trialmap_Ground(EDGE_L, y + 1, y + 4 + nDepth);
    nLevel = y + 5 + nDepth;
    trialmap_Base(EDGE_L, nLevel, 450);
    for (int i = 1; i <= 3; i++) {
        trialmap_Base(EDGE_L, nLevel + i, 465);
    }
    trialmap_RightEnd(nEnd, trialmap_Wall(EDGE_L + 1, nEnd - 1, nLevel, y + 4, y + 5 + nDepth, aTop, 1, 1), aTop[nEnd]);
    return nLevel + 3;
}

static int trialmap_RightSpur(int y, int nWidth, int nDepth)
{
    int aTop[W + 1] = {0};
    int nRow = y + 3, nLevel = y + 4;
    const int nStart = EDGE_R - nWidth;

    trialmap_Edge(nStart, EDGE_R - 1, &nRow, y + 1, y + 3, 1, 0, aTop);
    trialmap_Top(EDGE_R - 1, nRow - 1, 453, 1);
    for (int i = y; i < nRow - 1; i++) {
        trialmap_Top(EDGE_R, i, 463, 1);
    }
    trialmap_Top(EDGE_R, nRow - 1, 489, 1);
    trialmap_LeftEnd(nStart, nLevel, aTop[nStart]);
    nLevel = trialmap_Wall(nStart + 1, EDGE_R - 1, nLevel, y + 4, y + 4 + nDepth, aTop, 0, 0);
    trialmap_Ground(EDGE_R, nRow, nLevel - 1);
    trialmap_Base(EDGE_R, nLevel, 452);
    for (int i = 1; i <= 3; i++) {
        trialmap_Base(EDGE_R, nLevel + i, 471);
    }
    return nLevel + 3;
}

/* The high ground all around */
static void trialmap_Frame(void)
{
    int aTop[W + 1] = {0};
    int nLevel = trialmap_Roll(4, 6), y, nRow;

    for (int i = 0; i < SIDE - 1; i++) {
        trialmap_Ground(i, 0, H - 1);
        trialmap_Ground(W - 1 - i, 0, H - 1);
    }
    /* the north */
    trialmap_Ground(EDGE_L, 0, nLevel - 1);
    trialmap_Base(EDGE_L, nLevel, 450);
    for (int i = 1; i <= 3; i++) {
        trialmap_Base(EDGE_L, nLevel + i, 465);
    }
    y = nLevel + 4;
    nLevel = trialmap_Wall(EDGE_L + 1, EDGE_R - 1, nLevel, 2, 6, aTop, 1, 0);
    trialmap_Ground(EDGE_R, 0, nLevel - 1);
    trialmap_Base(EDGE_R, nLevel, 452);
    for (int i = 1; i <= 3; i++) {
        trialmap_Base(EDGE_R, nLevel + i, 471);
    }
    nRow = nLevel + 4;
    /* the sides */
    for (;;) {
        const int nGap = trialmap_Roll(3, 8), nWidth = trialmap_Roll(7, 19), nDepth = trialmap_Roll(0, 3);

        if (y + nGap + nDepth + 9 > H - 9) {
            break;
        }
        for (int i = y; i < y + nGap; i++) {
            trialmap_Top(EDGE_L, i, 464, 1);
        }
        y = trialmap_LeftSpur(y + nGap, nWidth, nDepth) + 1;
    }
    for (;;) {
        const int nGap = trialmap_Roll(3, 8), nWidth = trialmap_Roll(7, 19), nDepth = trialmap_Roll(1, 4);

        if (nRow + nGap + nDepth + 9 > H - 9) {
            break;
        }
        for (int i = nRow; i < nRow + nGap; i++) {
            trialmap_Top(EDGE_R, i, 463, 1);
        }
        nRow = trialmap_RightSpur(nRow + nGap, nWidth, nDepth) + 1;
    }
    /* the south */
    for (; y < H - 5; y++) {
        trialmap_Top(EDGE_L, y, 464, 1);
    }
    trialmap_Top(EDGE_L, y, 488, 1);
    trialmap_Top(EDGE_L + 1, y, 448, 1);
    trialmap_Ground(EDGE_L, y + 1, H - 1);
    y++;
    trialmap_Edge(EDGE_L + 1, EDGE_R - 1, &y, H - 5, H - 2, 0, 0, aTop);
    trialmap_Top(EDGE_R - 1, y - 1, 453, 1);
    for (; nRow < y - 1; nRow++) {
        trialmap_Top(EDGE_R, nRow, 463, 1);
    }
    trialmap_Top(EDGE_R, y - 1, 489, 1);
    trialmap_Ground(EDGE_R, y, H - 1);
    for (int x = EDGE_L + 1; x < EDGE_R; x++) {
        trialmap_Ground(x, aTop[x], H - 1);
    }
}

/* ---- sand, water and what stands there ---------------------------------------------------------------- */

static void trialmap_Sand(void)
{
    static const uint8_t s_aRow[2][5] = {{119, 120, 121, 122, 123}, {131, 132, 133, 134, 119}};

    memset(s_aCell, 0, sizeof s_aCell);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            s_aCell[y][x].nBase = s_aRow[y % 2][(x + y / 2 * 2) % 5];
        }
    }
}

#define DESERT_W 40
#define DESERT_H 40

static int trialmap_DesertTile(const uint8_t *pDesert, int x, int y)
{
    const uint8_t *p = pDesert + 4 + (y * DESERT_W + x) * 2;

    return (p[0] & 7) << 8 | p[1];
}

/* A darker place in the sand, as it is in the desert of the story, or the same the other way round */
#define DARK_X 18
#define DARK_Y 8
#define DARK_W 10
#define DARK_H 7

static int trialmap_IsPlain(int nTile)
{
    return (nTile >= 119 && nTile <= 123) || (nTile >= 131 && nTile <= 134);
}

static void trialmap_DarkSand(const uint8_t *pDesert)
{
    const int nX = trialmap_Roll(0, W - DARK_W), nY = trialmap_Roll(3, H - DARK_H - 2), bMirror = trialmap_Roll(0, 1);

    for (int i = 0; i < DARK_W * DARK_H; i++) {
        if (!trialmap_IsPlain(s_aCell[nY + i / DARK_W][nX + i % DARK_W].nBase)) {
            return; /* not over another one */
        }
    }
    for (int i = 0; i < DARK_W * DARK_H; i++) {
        const int nTile = trialmap_DesertTile(pDesert, DARK_X + i % DARK_W, DARK_Y + i / DARK_W);

        if (nTile >= 70 && nTile <= 118 && (nTile < 111 || nTile > 114)) {
            s_aCell[nY + i / DARK_W][nX + (bMirror ? DARK_W - 1 - i % DARK_W : i % DARK_W)].nBase =
                (uint16_t)(nTile | (bMirror ? MIRROR : 0));
        }
    }
}

/* A lighter place, or a small dune */
static void trialmap_LightSand(void)
{
    static const uint16_t s_aTile[3][2][3] = {
        {{124, 125, 126}, {135, 136, 137}}, {{111, 112, 0}, {0, 0, 0}}, {{113, 114, 0}, {0, 0, 0}}};
    const int nKind = trialmap_Roll(0, 2), nX = trialmap_Roll(0, W - 3), nY = trialmap_Roll(3, H - 4);

    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 6; i++) {
            TRIALCELL *pCell = &s_aCell[nY + i / 3][nX + i % 3];

            if (k == 0 && !trialmap_IsPlain(pCell->nBase)) {
                return;
            }
            if (k == 1 && s_aTile[nKind][i / 3][i % 3] != 0) {
                pCell->nBase = s_aTile[nKind][i / 3][i % 3];
            }
        }
    }
}

#define LAKE_W 11
#define LAKE_H 7

static void trialmap_Lake(int nX, int nY)
{
    /* Water, and the shore that lies on the sand */
    static const uint16_t s_aLake[LAKE_H][LAKE_W] = {
        {0, 0, 144, 145, 146, 147, 148, 0, 0, 0, 0},       {144, 145, 154, 1155, 1156, 1157, 158, 159, 160, 0, 0},
        {169, 1170, 1171, 2880, 2880, 2880, 1172, 1173, 176, 0, 0}, {165, 166, 167, 1153, 1143, 2880, 1184, 1157, 158, 147, 160},
        {0, 0, 177, 1170, 1171, 2880, 2880, 2880, 1172, 1173, 174}, {0, 0, 165, 179, 152, 1153, 1142, 1149, 180, 163, 164},
        {0, 0, 0, 0, 165, 166, 151, 183, 164, 0, 0},
    };

    for (int y = 0; y < LAKE_H; y++) {
        for (int x = 0; x < LAKE_W; x++) {
            TRIALCELL *pCell = trialmap_At(nX + x, nY + y);

            if (s_aLake[y][x] >= 1000) {
                pCell->nBase = (uint16_t)(s_aLake[y][x] - 1000);
            } else if (s_aLake[y][x] != 0) {
                pCell->aTop[0] = s_aLake[y][x];
            }
            pCell->bWater = s_aLake[y][x] != 0;
        }
    }
}

static void trialmap_AddThing(int x, int y, int nID, int bMirror, int nGroup)
{
    if (s_nThings < THINGS_MAX) {
        s_aThing[s_nThings++] = (TRIALTHING){(uint8_t)x, (uint8_t)y, (uint8_t)nID, (uint8_t)bMirror, (uint8_t)nGroup};
    }
}

typedef struct TRIALPLANT {
    uint8_t nID, nShadow, bBlock;
} TRIALPLANT;

/* MAPFEATUREINFOBASE */
static const TRIALPLANT s_aPlant[] = {
    {24, 0, 0},   {24, 0, 0},   {15, 139, 0}, {15, 139, 0}, {19, 0, 0},   {11, 139, 0}, {2, 139, 0},
    {30, 142, 1}, {30, 142, 1}, {20, 140, 1}, {29, 139, 1}, {29, 139, 1}, {23, 143, 1}, {21, 140, 1},
    {26, 140, 1}, {22, 141, 1}, {17, 142, 1},
};
#define PLANT_COUNT ((int)(sizeof s_aPlant / sizeof s_aPlant[0]))
#define PLANT_PALM  (PLANT_COUNT - 1)

static void trialmap_Plant(int x, int y, int nPlant)
{
    const TRIALPLANT *pPlant = &s_aPlant[nPlant];
    const int bMirror = trialmap_Roll(0, 1);
    TRIALCELL *pCell = trialmap_At(x, y);

    if (pPlant->nShadow != 0) {
        trialmap_AddThing(x, y, pPlant->nShadow, bMirror, GROUP_SHADOW);
    }
    trialmap_AddThing(x, y, pPlant->nID, bMirror, GROUP_OBJECT);
    pCell->bTaken = 1;
    pCell->bBlock |= pPlant->bBlock;
}

static void trialmap_Plants(void)
{
    for (int i = 0; i < 1200 && s_nThings < THINGS_MAX - 60; i++) {
        const int x = trialmap_Roll(0, W - 1), y = trialmap_Roll(0, H - 1);
        int bSame = 1, bAlone = 1;

        for (int k = 0; k < 25; k++) {
            const TRIALCELL *pNear = trialmap_At(x + k % 5 - 2, y + k / 5 - 2);

            bAlone &= !pNear->bTaken;
            /* whole on the high ground or whole on the sand: not on a wall or an edge */
            if (k / 5 >= 1 && k / 5 <= 3 && k % 5 >= 1 && k % 5 <= 3 && x + k % 5 - 2 >= 0 && x + k % 5 - 2 < W &&
                y + k / 5 - 2 >= 0 && y + k / 5 - 2 < H) {
                bSame &= s_aCell[y][x].bHigh ? (pNear->nBase & ~MIRROR) >= 547 && pNear->aTop[0] == NO_TILE
                                             : !pNear->bHigh && !pNear->bWater;
            }
        }
        if (bAlone && bSame && (s_aCell[y][x].bHigh || trialmap_Roll(1, 3) == 1)) {
            trialmap_Plant(x, y, trialmap_Roll(0, PLANT_PALM - 1));
        }
    }
}

/* ---- the whole map ---------------------------------------------------------------------------------------- */

/* Closes what cannot be reached from the start. Returns how many cells are left */
static int trialmap_CloseRest(void)
{
    static const int8_t s_aStep[4][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
    static uint8_t s_aQueue[W * H][2];
    static uint8_t s_aSeen[H][W];
    int nQueue = 1;

    memset(s_aSeen, 0, sizeof s_aSeen);
    s_aQueue[0][0] = TRIALMAP_START_X;
    s_aQueue[0][1] = TRIALMAP_START_Y;
    s_aSeen[TRIALMAP_START_Y][TRIALMAP_START_X] = 1;
    for (int i = 0; i < nQueue; i++) {
        for (int k = 0; k < 4; k++) {
            const int x = s_aQueue[i][0] + s_aStep[k][0], y = s_aQueue[i][1] + s_aStep[k][1];

            if (x >= 0 && y >= 0 && x < W && y < H && !s_aSeen[y][x] && !s_aCell[y][x].bBlock) {
                s_aSeen[y][x] = 1;
                s_aQueue[nQueue][0] = (uint8_t)x;
                s_aQueue[nQueue++][1] = (uint8_t)y;
            }
        }
    }
    for (int i = 0; i < W * H; i++) {
        s_aCell[i / W][i % W].bBlock |= !s_aSeen[i / W][i % W];
    }
    return nQueue;
}

static void trialmap_Fill(const uint8_t *pDesert)
{
    const int nIslands = trialmap_Roll(8, 12), nLakes = trialmap_Roll(1, 2);

    s_nThings = 0;
    trialmap_Sand();
    for (int i = 0; i < 60; i++) {
        trialmap_DarkSand(pDesert);
    }
    for (int i = 0; i < 70; i++) {
        trialmap_LightSand();
    }
    trialmap_Frame();
    for (int k = 0; k < 9 * 7; k++) { /* room for the party */
        trialmap_At(TRIALMAP_START_X - 6 + k % 9, TRIALMAP_START_Y - 4 + k / 9)->bTaken = 1;
    }
    for (int i = 0, n = 0; i < 900 && n < nIslands; i++) {
        const int nWidth = trialmap_Roll(7, 15), nDepth = trialmap_Roll(1, 4);
        const int x = trialmap_Roll(3, W - 10), y = trialmap_Roll(5, H - 12);

        if (trialmap_IsFree(x - 3, y - 2, x + nWidth + 2, y + nDepth + 9)) {
            trialmap_Island(x, y, nWidth, nDepth);
            n++;
        }
    }
    for (int i = 0, n = 0; i < 300 && n < nLakes; i++) {
        const int x = trialmap_Roll(3, W - LAKE_W - 3), y = trialmap_Roll(6, H - LAKE_H - 6);

        if (trialmap_IsFree(x - 1, y - 2, x + LAKE_W, y + LAKE_H)) {
            trialmap_Lake(x, y);
            for (int k = 0; k < 3; k++) { /* palms at the water */
                const int nX = x + trialmap_Roll(0, 1) * (LAKE_W - 1), nY = y + (k == 0 ? 0 : trialmap_Roll(1, LAKE_H) - 1);

                if (!trialmap_At(nX, nY)->bWater && !trialmap_At(nX, nY)->bTaken) {
                    trialmap_Plant(nX, nY, PLANT_PALM);
                }
            }
            n++;
        }
    }
    trialmap_Plants();
}

static void trialmap_Write16(uint8_t **pp, int nValue)
{
    MEM_WriteUint8_S(pp, (uint8_t)nValue);
    MEM_WriteUint8_S(pp, (uint8_t)(nValue >> 8));
}

static void trialmap_WriteObject(uint8_t **pp, int x, int y, int nKind, int nID, int bMirror)
{
    MEM_WriteUint8_S(pp, (uint8_t)x);
    MEM_WriteUint8_S(pp, (uint8_t)y);
    MEM_WriteUint8_S(pp, (uint8_t)(nKind << 4 | (bMirror ? 8 : 0) | (nID >> 8 & 7)));
    MEM_WriteUint8_S(pp, (uint8_t)nID);
}

static int trialmap_CountThings(int nGroup)
{
    int nCount = 0;

    for (int i = 0; i < s_nThings; i++) {
        nCount += s_aThing[i].nGroup == nGroup;
    }
    return nCount;
}

/* The tiles of one layer; returns their number. p NULL: only counts */
static int trialmap_WriteTiles(uint8_t **pp, int nGroup)
{
    int nCount = 0;

    for (int i = 0; i < STACK_MAX; i++) {
        for (int k = 0; k < W * H; k++) {
            const TRIALCELL *pCell = &s_aCell[k / W][k % W];
            const int nTile = nGroup == GROUP_SHADE ? (i == 0 ? pCell->nShade : NO_TILE) : pCell->aTop[i];

            if (nTile == NO_TILE) {
                continue;
            }
            nCount++;
            if (pp != NULL) {
                trialmap_WriteObject(pp, k % W, k / W, KIND_TILE, nTile & ~MIRROR, nTile & MIRROR);
            }
        }
    }
    return nCount;
}

static uint8_t *trialmap_WriteFile(int *pnSize)
{
    static const uint8_t s_aGroup[] = {GROUP_TILE, GROUP_SHADE, GROUP_SHADOW, GROUP_OBJECT};
    const int nObjects = trialmap_CountThings(GROUP_OBJECT), nShadows = trialmap_CountThings(GROUP_SHADOW);
    const int nTiles = trialmap_WriteTiles(NULL, GROUP_TILE) + trialmap_WriteTiles(NULL, GROUP_SHADE);
    uint8_t *pFile = MEM_Malloc((size_t)(4 + W * H * 2 + 10 + 1 + 4 * 3 + (nTiles + s_nThings) * 4 + 1));
    uint8_t *p = pFile;

    if (pFile == NULL) {
        return NULL;
    }
    trialmap_Write16(&p, 0);
    MEM_WriteUint8_S(&p, W);
    MEM_WriteUint8_S(&p, H);
    for (int i = 0; i < W * H; i++) {
        const TRIALCELL *pCell = &s_aCell[i / W][i % W];
        const int nAttr = (pCell->bBlock ? ATTR_BLOCK : 0) | (pCell->nBase & MIRROR ? ATTR_MIRROR : 0);

        MEM_WriteUint8_S(&p, (uint8_t)(nAttr << 4 | (pCell->nBase >> 8 & 7)));
        MEM_WriteUint8_S(&p, (uint8_t)pCell->nBase);
    }
    trialmap_Write16(&p, nObjects + nShadows);
    trialmap_Write16(&p, nObjects);
    trialmap_Write16(&p, 0);
    trialmap_Write16(&p, nShadows);
    trialmap_Write16(&p, 0);
    MEM_WriteUint8_S(&p, sizeof s_aGroup);
    for (size_t i = 0; i < sizeof s_aGroup; i++) {
        const int bTiles = s_aGroup[i] == GROUP_TILE || s_aGroup[i] == GROUP_SHADE;

        MEM_WriteUint8_S(&p, s_aGroup[i]);
        trialmap_Write16(&p, bTiles ? trialmap_WriteTiles(NULL, s_aGroup[i]) : trialmap_CountThings(s_aGroup[i]));
        if (bTiles) {
            trialmap_WriteTiles(&p, s_aGroup[i]);
        }
        for (int k = 0; !bTiles && k < s_nThings; k++) {
            if (s_aThing[k].nGroup == s_aGroup[i]) {
                trialmap_WriteObject(&p, s_aThing[k].nX, s_aThing[k].nY, KIND_FEATURE, s_aThing[k].nID, s_aThing[k].bMirror);
            }
        }
    }
    MEM_WriteUint8_S(&p, 0); /* no way out */
    *pnSize = (int)(p - pFile);
    return pFile;
}

uint8_t *TRIALMAP_Build(const uint8_t *pDesert, int nDesertSize, uint32_t nSeed, int *pnSize)
{
    if (nDesertSize < 4 + DESERT_W * DESERT_H * 2 || pDesert[2] != DESERT_W || pDesert[3] != DESERT_H) {
        return NULL; /* the data of another version */
    }
    s_nRandom = nSeed * 2654435761u | 1;
    for (int i = 0; i < TRIES_MAX; i++) {
        trialmap_Fill(pDesert);
        if (!s_aCell[TRIALMAP_START_Y][TRIALMAP_START_X].bBlock && !s_aCell[TRIALMAP_KEEPER_Y][TRIALMAP_KEEPER_X].bHigh &&
            trialmap_CloseRest() >= ROOM_MIN) {
            return trialmap_WriteFile(pnSize);
        }
    }
    return NULL;
}
