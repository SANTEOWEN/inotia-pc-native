/* trialmap.c - see trialmap.h.
 *
 * High ground goes all around the map. Its inner edge is drawn with the cliffs of the desert or of the forest: seen
 * from the south there is a wall of four rows, from the north and the sides only an edge. Pieces of it reach into
 * the map from the left and the right, and some stand alone. In a cave nothing but darkness is there. The shape of
 * the map says where the pieces go. */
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
#define TILE_DARK  1781
#define NO_TILE    0
#define ROOM_MIN   1300    /* cells to walk on */
#define SPURS_MAX  4       /* on each side */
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
    uint8_t  bFlat;  /* high ground where something can stand */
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
static int s_nGround; /* TRIALGROUND_* */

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

/* From the top to the bottom. The first one of a column lies on the high ground above the wall, the last one on the
 * ground below it, and those between are the wall */
typedef struct TRIALCLIFF {
    uint16_t aFlat[5];
    uint16_t aaDown[2][6];  /* a slope has two columns */
    uint16_t aaUp[2][6];
    uint16_t aLeftEnd[6];   /* beside the high ground, the last of those, and beside the wall */
    uint16_t aRightEnd[6];
    uint16_t aFrameLeft[5]; /* where the wall meets the high ground at the sides */
    uint16_t aFrameRight[5];
    uint16_t aCornerLeft[2]; /* where that ends and an edge begins: outside, inside */
    uint16_t aCornerRight[2];
    uint8_t  bFrameTop;      /* they lie on the ground */
    uint8_t  nExtra;         /* rows that a wall is further from the edge */
} TRIALCLIFF;

static const TRIALCLIFF s_aCliff[TRIALGROUND_COUNT] = {
    [TRIALGROUND_DESERT] = {{0, 451, 460, 468, 477},
                            {{0, 452, 461, 469, 478}, {0, 449, 462, 470, 479, 483}},
                            {{0, 473, 458, 466, 475, 482}, {0, 450, 459, 467, 476}},
                            {463, 463, 472, 480, 484, 486},
                            {464, 464, 474, 481, 485, 487},
                            {0, 450, 465, 465, 465},
                            {0, 452, 471, 471, 471},
                            {488, 448},
                            {489, 453},
                            0,
                            0},
    [TRIALGROUND_FOREST] = {{239, 250, 259, 267, 274},
                            {{240, 251, 260, 268, 275}, {241, 252, 261, 269, 276, 280}},
                            {{237, 248, 257, 265, 272, 279}, {238, 249, 258, 266, 273}},
                            {254, 263, 270, 277, 281, 287},
                            {255, 264, 271, 278, 282, 288},
                            {247, 256, 256, 256, 256},
                            {0, 253, 262, 262, 262},
                            {283, 284},
                            {286, 285},
                            1,
                            1},
    [TRIALGROUND_CAVE] = {{0, 524, 460, 468, 477},
                          {{0, 525, 461, 469, 478}, {0, 526, 462, 470, 479, 483}},
                          {{0, 522, 458, 466, 475, 482}, {0, 523, 459, 467, 476}},
                          {541, 541, 472, 480, 484, 486},
                          {542, 542, 474, 481, 485, 487},
                          {0, 536, 543, 543, 543},
                          {0, 0, 537, 544, 544},
                          {556, 521},
                          {557, 453},
                          1,
                          0},
};
static const TRIALCLIFF *s_pCliff;

static void trialmap_Base(int x, int y, int nTile)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    pCell->nBase = (uint16_t)nTile;
    memset(pCell->aTop, 0, sizeof pCell->aTop);
    pCell->nShade = NO_TILE;
    pCell->bBlock = pCell->bHigh = 1;
    pCell->bFlat = 0;
}

static void trialmap_Top(int x, int y, int nTile, int bBlock)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    for (int i = 0; i < STACK_MAX && nTile != NO_TILE; i++) {
        if (pCell->aTop[i] == NO_TILE) {
            pCell->aTop[i] = (uint16_t)nTile;
            break;
        }
    }
    pCell->bHigh = 1;
    pCell->bFlat = 0;
    pCell->bBlock |= (uint8_t)bBlock;
}

static void trialmap_Shade(int x, int y, int nTile)
{
    TRIALCELL *pCell = trialmap_At(x, y);

    pCell->nShade = (uint16_t)nTile;
}

static int trialmap_GrassTile(int x, int y)
{
    return (y % 2 != 0 ? 54 : 44) + (x + y / 2 * 2) % 6;
}

static int trialmap_StoneTile(void)
{
    static const uint16_t s_aTile[] = {618, 618, 617, 618, 617 | MIRROR, 547, 618, 548, 617, 549};

    return s_aTile[trialmap_Roll(0, 9)];
}

/* The high ground */
static void trialmap_Ground(int x, int nFrom, int nTo)
{
    for (int y = nFrom; y <= nTo; y++) {
        trialmap_Base(x, y, s_nGround == TRIALGROUND_CAVE     ? TILE_DARK
                            : s_nGround == TRIALGROUND_FOREST ? trialmap_GrassTile(x, y)
                                                              : trialmap_StoneTile());
        trialmap_At(x, y)->bFlat = s_nGround != TRIALGROUND_CAVE;
    }
}

/* One column of a wall. nRow: of its first tile, which lies on the high ground; nRows: of the wall */
static void trialmap_Column(int x, int nRow, int nTop, const uint16_t *pTile, int nRows, int nMirror, int bBlock)
{
    trialmap_Ground(x, nTop, nRow);
    if (pTile[0] != NO_TILE) {
        trialmap_Top(x, nRow, pTile[0], 1);
    }
    for (int i = 1; i <= nRows; i++) {
        trialmap_Base(x, nRow + i, pTile[i] | nMirror);
    }
    trialmap_Top(x, nRow + nRows + 1, pTile[nRows + 1] | nMirror, bBlock);
}

/* The wall from the south. nLevel is the row of its upper edge where it runs straight; a slope takes
 * two columns and changes it by one. Each returns the next column. pnTop[x]: the first row of high ground */
static int trialmap_Flat(int x, int nLevel, const int *pnTop)
{
    trialmap_Column(x, nLevel - 1, pnTop[x], s_pCliff->aFlat, 3, x % 2 != 0 && s_nGround == TRIALGROUND_DESERT ? MIRROR : 0, 0);
    trialmap_Shade(x, nLevel + 3, 1820);
    trialmap_Shade(x, nLevel + 4, 1832);
    return x + 1;
}

static int trialmap_Down(int x, int nLevel, const int *pnTop)
{
    trialmap_Column(x, nLevel - 1, pnTop[x], s_pCliff->aaDown[0], 3, 0, 1);
    trialmap_Shade(x, nLevel + 3, 1821);
    trialmap_Shade(x, nLevel + 4, 1833);
    x++;
    trialmap_Column(x, nLevel - 1, pnTop[x], s_pCliff->aaDown[1], 4, 0, 0);
    trialmap_Shade(x, nLevel + 4, 1834);
    trialmap_Shade(x, nLevel + 5, 1845);
    return x + 1;
}

static int trialmap_Up(int x, int nLevel, const int *pnTop)
{
    trialmap_Column(x, nLevel - 2, pnTop[x], s_pCliff->aaUp[0], 4, 0, 0);
    trialmap_Shade(x, nLevel + 3, 1830);
    trialmap_Shade(x, nLevel + 4, 1844);
    x++;
    trialmap_Column(x, nLevel - 2, pnTop[x], s_pCliff->aaUp[1], 3, 0, 1);
    trialmap_Shade(x, nLevel + 2, 1819);
    trialmap_Shade(x, nLevel + 3, 1831);
    return x + 1;
}

/* Where it ends at the left and at the right */
static void trialmap_End(int x, int nLevel, int nTop, const uint16_t *pTile)
{
    for (int y = nTop; y < nLevel; y++) {
        trialmap_Top(x, y, pTile[y == nLevel - 1], 1);
    }
    for (int i = 0; i < 4; i++) {
        trialmap_Top(x, nLevel + i, pTile[2 + i], i < 3);
    }
}

static void trialmap_LeftEnd(int x, int nLevel, int nTop)
{
    trialmap_End(x, nLevel, nTop, s_pCliff->aLeftEnd);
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
    trialmap_End(x, nLevel, nTop, s_pCliff->aRightEnd);
    trialmap_Shade(x, nLevel + 1, 1841);
    trialmap_Shade(x, nLevel + 2, 1849);
    trialmap_Shade(x, nLevel + 3, 1853);
    trialmap_Shade(x, nLevel + 4, 1858);
    trialmap_Shade(x + 1, nLevel + 1, 1842);
    trialmap_Shade(x + 1, nLevel + 2, 1850);
    trialmap_Shade(x + 1, nLevel + 3, 1854);
}

/* Where it meets the high ground at the sides of the map */
static void trialmap_FrameEnd(int x, int nLevel, const uint16_t *pTile)
{
    for (int i = 0; i < 5; i++) {
        const int y = nLevel - 1 + i;

        if (i > 0 && pTile[i] == NO_TILE) {
            trialmap_Ground(x, y, y);
        } else if (pTile[i] != NO_TILE && (s_pCliff->bFrameTop || i == 0)) {
            trialmap_Top(x, y, pTile[i], 1);
        } else if (pTile[i] != NO_TILE) {
            trialmap_Base(x, y, pTile[i]);
        }
    }
}

/* The wall from column x to nEnd, up and down by chance but between two levels. A slope up begins it
 * (bUpFirst) or one down. Returns the level at the end */
static int trialmap_Wall(int x, int nEnd, int nLevel, int nMin, int nMax, const int *pnTop, int bUpFirst, int bUpLast)
{
    int nBefore = 0; /* -1 up, 1 down, 0 flat */

    if (bUpFirst) {
        x = trialmap_Up(x, nLevel--, pnTop);
    } else {
        x = trialmap_Down(x, nLevel++, pnTop);
    }
    while (x <= nEnd - 3) {
        const int nRoll = trialmap_Roll(1, 10);

        if (nRoll <= 3 && nBefore != 1 && nLevel > nMin && nEnd - x >= 5) {
            x = trialmap_Up(x, nLevel--, pnTop);
            nBefore = -1;
        } else if (nRoll >= 8 && nBefore != -1 && nLevel < nMax && nEnd - x >= 5) {
            x = trialmap_Down(x, nLevel++, pnTop);
            nBefore = 1;
        } else {
            x = trialmap_Flat(x, nLevel, pnTop);
            nBefore = 0;
        }
    }
    while (x < nEnd - 1) {
        x = trialmap_Flat(x, nLevel, pnTop);
    }
    if (bUpLast) {
        trialmap_Up(x, nLevel--, pnTop);
    } else {
        trialmap_Down(x, nLevel++, pnTop);
    }
    return nLevel;
}

/* ---- the edge at the north */

enum { EDGE_CORNER, EDGE_UP, EDGE_DOWN }; /* how a straight piece begins: where the whole edge does, or after a step */

/* The tile of a straight piece. nPlace of nLength; nBegin, bUpNext: what comes before and after it; bLast: the corner */
static int trialmap_EdgeTile(int nPlace, int nLength, int nBegin, int bFromBelow, int bUpNext, int bLast)
{
    static const uint16_t s_aMiddle[3] = {454, 457, 447};
    const int bRise = nBegin == EDGE_UP || (nBegin == EDGE_CORNER && bFromBelow);
    const int bFirst = nPlace == 0, bEnd = nPlace == nLength - 1, bBeforeEnd = nPlace == nLength - 2;

    if (s_nGround == TRIALGROUND_DESERT) {
        return bFirst ? (bRise ? 453 : 456) : bEnd ? (bUpNext ? 455 : 448) : s_aMiddle[(nPlace - bRise) % 3];
    }
    if (s_nGround == TRIALGROUND_FOREST) {
        return bFirst       ? (bRise ? 234 : 244)
               : bEnd       ? (bUpNext ? 243 : bLast ? 246 : 236)
               : bBeforeEnd ? (bUpNext ? 242 : bLast ? 245 : 235)
                            : (nPlace == 1 && !bRise ? 245 : 235);
    }
    return bFirst                  ? (!bRise ? 534 : nBegin == EDGE_CORNER ? 530 : 519)
           : bEnd                  ? (bUpNext ? 532 : 521)
           : bBeforeEnd && bUpNext ? 531
                                   : (nPlace == 1 && !bRise ? 535 : 520);
}

/* From column x to nEnd. *pnRow: its row at the start, afterwards at the end. It begins where one comes from below
 * (bFromBelow) or from above, and ends with the corner that goes down (bEndDown) or up. pnTop[x]: the first row below
 * it */
static void trialmap_Edge(int x, int nEnd, int *pnRow, int nMin, int nMax, int bFromBelow, int bEndDown, int *pnTop)
{
    int nRow = *pnRow, nBegin = EDGE_CORNER;

    for (;;) {
        int nLength = trialmap_Roll(4, 7), nStep = trialmap_Roll(0, 1) != 0 ? 1 : -1, bLast;

        if (nRow + nStep < nMin || nRow + nStep > nMax) {
            nStep = -nStep;
        }
        bLast = x + nLength - 1 > nEnd - 3 || nRow + nStep < nMin || nRow + nStep > nMax;
        if (bLast) { /* a step has the last column of one piece and the first of the next */
            nLength = nEnd - x + 1;
        }
        for (int i = 0; i < nLength; i++) {
            trialmap_Top(x + i, nRow, trialmap_EdgeTile(i, nLength, nBegin, bFromBelow, bLast ? !bEndDown : nStep < 0, bLast), 1);
            pnTop[x + i] = i == 0 && nBegin == EDGE_UP ? nRow + 2 : nRow + 1;
        }
        x += nLength - 1;
        if (bLast) {
            break;
        }
        nRow += nStep;
        nBegin = nStep < 0 ? EDGE_UP : EDGE_DOWN;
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
    nLevel = trialmap_Wall(x + 1, nEnd - 1, nLevel, MATH_Max(y + 4, y + nDepth), y + 4 + nDepth, aTop, 0, 1);
    trialmap_RightEnd(nEnd, nLevel, aTop[nEnd]);
}

/* A piece that reaches nWidth cells into the map. Its edge begins in row y; returns the last row */
static int trialmap_LeftSpur(int y, int nWidth, int nDepth)
{
    int aTop[W + 1] = {0};
    int nRow = y + 1;
    const int nEnd = EDGE_L + nWidth, nLevel = y + 5 + s_pCliff->nExtra + nDepth;

    trialmap_Top(EDGE_L, y, s_pCliff->aCornerLeft[0], 1);
    trialmap_Top(EDGE_L + 1, y, s_pCliff->aCornerLeft[1], 1);
    trialmap_Edge(EDGE_L + 1, nEnd, &nRow, y + 1, y + 3, 0, 1, aTop);
    trialmap_Ground(EDGE_L, y + 1, nLevel - 1);
    trialmap_FrameEnd(EDGE_L, nLevel, s_pCliff->aFrameLeft);
    trialmap_RightEnd(nEnd, trialmap_Wall(EDGE_L + 1, nEnd - 1, nLevel, y + 4 + s_pCliff->nExtra, nLevel, aTop, 1, 1), aTop[nEnd]);
    return nLevel + 3;
}

static int trialmap_RightSpur(int y, int nWidth, int nDepth)
{
    int aTop[W + 1] = {0};
    int nRow = y + 3, nLevel = y + 4 + s_pCliff->nExtra;
    const int nStart = EDGE_R - nWidth;

    trialmap_Edge(nStart, EDGE_R - 1, &nRow, y + 1, y + 3, 1, 0, aTop);
    trialmap_Top(EDGE_R - 1, nRow - 1, s_pCliff->aCornerRight[1], 1);
    for (int i = y; i < nRow - 1; i++) {
        trialmap_Top(EDGE_R, i, s_pCliff->aLeftEnd[0], 1);
    }
    trialmap_Top(EDGE_R, nRow - 1, s_pCliff->aCornerRight[0], 1);
    trialmap_LeftEnd(nStart, nLevel, aTop[nStart]);
    nLevel = trialmap_Wall(nStart + 1, EDGE_R - 1, nLevel, nLevel, nLevel + nDepth, aTop, 0, 0);
    trialmap_Ground(EDGE_R, nRow, nLevel - 1);
    trialmap_FrameEnd(EDGE_R, nLevel, s_pCliff->aFrameRight);
    return nLevel + 3;
}

/* ---- the plan of a shape */

typedef struct TRIALSPUR {
    int nY, nWidth, nDepth;
} TRIALSPUR;

static TRIALSPUR s_aaSpur[2][SPURS_MAX]; /* at the left and at the right, from the north to the south */
static int s_anSpurs[2];

static void trialmap_AddSpur(int nSide, int nY, int nWidth, int nDepth)
{
    if (s_anSpurs[nSide] < SPURS_MAX) {
        s_aaSpur[nSide][s_anSpurs[nSide]++] = (TRIALSPUR){nY, nWidth, nDepth};
    }
}

static void trialmap_AddRandomSpurs(int nWidthMin, int nWidthMax)
{
    for (int nSide = 0; nSide < 2; nSide++) {
        for (int y = 9 + trialmap_Roll(3, 8);;) {
            const int nDepth = trialmap_Roll(nSide, 3 + nSide);

            if (y + nDepth + 10 > H - 9) {
                break;
            }
            trialmap_AddSpur(nSide, y, trialmap_Roll(nWidthMin, nWidthMax), nDepth);
            y += nDepth + 10 + trialmap_Roll(3, 8);
        }
    }
}

/* The high ground all around, with the spurs */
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
    trialmap_FrameEnd(EDGE_L, nLevel, s_pCliff->aFrameLeft);
    y = nLevel + 4;
    nLevel = trialmap_Wall(EDGE_L + 1, EDGE_R - 1, nLevel, 2, 6, aTop, 1, 0);
    trialmap_Ground(EDGE_R, 0, nLevel - 1);
    trialmap_FrameEnd(EDGE_R, nLevel, s_pCliff->aFrameRight);
    nRow = nLevel + 4;
    /* the sides */
    for (int i = 0; i < s_anSpurs[0]; i++) {
        const TRIALSPUR *p = &s_aaSpur[0][i];

        for (; y < p->nY; y++) {
            trialmap_Top(EDGE_L, y, s_pCliff->aRightEnd[0], 1);
        }
        y = trialmap_LeftSpur(y, p->nWidth, p->nDepth) + 1;
    }
    for (int i = 0; i < s_anSpurs[1]; i++) {
        const TRIALSPUR *p = &s_aaSpur[1][i];

        for (; nRow < p->nY; nRow++) {
            trialmap_Top(EDGE_R, nRow, s_pCliff->aLeftEnd[0], 1);
        }
        nRow = trialmap_RightSpur(nRow, p->nWidth, p->nDepth) + 1;
    }
    /* the south */
    for (; y < H - 5; y++) {
        trialmap_Top(EDGE_L, y, s_pCliff->aRightEnd[0], 1);
    }
    trialmap_Top(EDGE_L, y, s_pCliff->aCornerLeft[0], 1);
    trialmap_Top(EDGE_L + 1, y, s_pCliff->aCornerLeft[1], 1);
    trialmap_Ground(EDGE_L, y + 1, H - 1);
    y++;
    trialmap_Edge(EDGE_L + 1, EDGE_R - 1, &y, H - 5, H - 2, 0, 0, aTop);
    trialmap_Top(EDGE_R - 1, y - 1, s_pCliff->aCornerRight[1], 1);
    for (; nRow < y - 1; nRow++) {
        trialmap_Top(EDGE_R, nRow, s_pCliff->aLeftEnd[0], 1);
    }
    trialmap_Top(EDGE_R, y - 1, s_pCliff->aCornerRight[0], 1);
    trialmap_Ground(EDGE_R, y, H - 1);
    for (int x = EDGE_L + 1; x < EDGE_R; x++) {
        trialmap_Ground(x, aTop[x], H - 1);
    }
}

/* ---- the ground, water and what stands there ------------------------------------------------------------- */

static void trialmap_Floor(void)
{
    static const uint8_t s_aSand[2][5] = {{119, 120, 121, 122, 123}, {131, 132, 133, 134, 119}};

    memset(s_aCell, 0, sizeof s_aCell);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            s_aCell[y][x].nBase = (uint16_t)(s_nGround == TRIALGROUND_CAVE     ? trialmap_StoneTile()
                                             : s_nGround == TRIALGROUND_FOREST ? trialmap_GrassTile(x, y)
                                                                               : s_aSand[y % 2][(x + y / 2 * 2) % 5]);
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
    nTile &= ~MIRROR;
    return (nTile >= 119 && nTile <= 123) || (nTile >= 131 && nTile <= 134) || (nTile >= 44 && nTile <= 59) ||
           (nTile >= 547 && nTile <= 549) || nTile == 617 || nTile == 618;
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

/* Other ground: earth in the grass, gravel and flat stones in a cave. It is as wide and as high as one likes */
typedef struct TRIALPATCHROW {
    uint8_t  nInset;
    uint8_t  nSide; /* tiles at the left and at the right */
    uint8_t  nMiddle;
    uint16_t aLeft[4], aMiddle[4], aRight[4];
} TRIALPATCHROW;

typedef struct TRIALPATCH {
    uint8_t nGround, nRows;
    uint8_t nRepeat; /* the row that there can be more of */
    TRIALPATCHROW aRow[7];
} TRIALPATCH;

static const TRIALPATCH s_aPatch[] = {
    {TRIALGROUND_FOREST, 5, 2,
     {{2, 1, 2, {3}, {4, 5}, {6}},
      {0, 3, 2, {3, 14, 15}, {16, 17}, {18, 19, 6}},
      {0, 2, 4, {22, 23}, {66, 67, 68, 69}, {24, 21}},
      {0, 3, 2, {28, 11, 12}, {29, 30}, {8, 9, 31}},
      {2, 1, 2, {28}, {10, 35}, {31}}}},
    {TRIALGROUND_CAVE, 7, 3,
     {{2, 2, 1, {566, 567}, {568}, {569, 570}},
      {2, 2, 2, {581, 582}, {558, 559}, {583, 584}},
      {0, 4, 2, {566, 567, 625, 626}, {558, 559}, {623, 624, 569, 570}},
      {0, 2, 2, {581, 582}, {558, 559}, {583, 584}},
      {0, 4, 2, {594, 595, 610, 611}, {558, 559}, {608, 609, 597, 598}},
      {2, 2, 2, {581, 582}, {558, 559}, {583, 584}},
      {2, 2, 1, {594, 595}, {596}, {597, 598}}}},
    {TRIALGROUND_CAVE, 3, 1,
     {{0, 2, 1, {561, 562}, {563}, {564, 565}},
      {0, 2, 1, {576, 577}, {578}, {579, 580}},
      {0, 2, 1, {589, 590}, {591}, {592, 593}}}},
};
#define PATCH_COUNT ((int)(sizeof s_aPatch / sizeof s_aPatch[0]))

static void trialmap_Patch(void)
{
    const TRIALPATCH *pPatch = &s_aPatch[trialmap_Roll(0, PATCH_COUNT - 1)];
    const int nWidth = trialmap_Roll(8, 14), nMore = trialmap_Roll(0, 3), nHeight = pPatch->nRows + nMore;
    const int nX = trialmap_Roll(0, W - nWidth), nY = trialmap_Roll(3, H - nHeight - 2);

    if (pPatch->nGround != s_nGround) {
        return;
    }
    for (int i = 0; i < nWidth * nHeight; i++) {
        if (!trialmap_IsPlain(s_aCell[nY + i / nWidth][nX + i % nWidth].nBase)) {
            return;
        }
    }
    for (int y = 0; y < nHeight; y++) {
        const int nRow = y <= pPatch->nRepeat ? y : MATH_Max(y - nMore, pPatch->nRepeat);
        const TRIALPATCHROW *pRow = &pPatch->aRow[nRow];

        for (int x = pRow->nInset; x < nWidth - pRow->nInset; x++) {
            const int nLeft = x - pRow->nInset, nRight = nWidth - pRow->nInset - 1 - x;

            s_aCell[nY + y][nX + x].nBase = nLeft < pRow->nSide    ? pRow->aLeft[nLeft]
                                            : nRight < pRow->nSide ? pRow->aRight[pRow->nSide - 1 - nRight]
                                                                   : pRow->aMiddle[(nX + x + y / 2) % pRow->nMiddle];
        }
    }
}

/* Small things that lie on the ground */
static void trialmap_Litter(void)
{
    static const uint16_t s_aaTile[TRIALGROUND_COUNT][8] = {
        [TRIALGROUND_FOREST] = {202, 211, 213, 217, 218, 227, 214, 202}, [TRIALGROUND_CAVE] = {550, 551, 550, 549, 550, 549, 551, 550}};
    const int x = trialmap_Roll(0, W - 1), y = trialmap_Roll(0, H - 1), nTile = s_aaTile[s_nGround][trialmap_Roll(0, 7)];
    TRIALCELL *pCell = &s_aCell[y][x];

    if (nTile == NO_TILE || pCell->bWater || pCell->aTop[0] != NO_TILE || !trialmap_IsPlain(pCell->nBase)) {
        return;
    }
    if (s_nGround == TRIALGROUND_CAVE) {
        pCell->nBase = (uint16_t)nTile;
    } else {
        pCell->aTop[0] = (uint16_t)nTile;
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

/* MAPFEATUREINFOBASE; what is there more often stands there more than once */
static const TRIALPLANT s_aDesertPlant[] = {
    {24, 0, 0},   {24, 0, 0},   {15, 139, 0}, {15, 139, 0}, {19, 0, 0},   {11, 139, 0}, {2, 139, 0},  {30, 142, 1},
    {30, 142, 1}, {20, 140, 1}, {29, 139, 1}, {29, 139, 1}, {23, 143, 1}, {21, 140, 1}, {26, 140, 1}, {22, 141, 1},
};
static const TRIALPLANT s_aForestPlant[] = {
    {0, 143, 1}, {0, 143, 1}, {0, 143, 1}, {0, 143, 1}, {13, 140, 1}, {1, 139, 1},  {10, 139, 1}, {16, 140, 0},
    {2, 139, 0}, {3, 0, 0},   {4, 0, 0},   {4, 0, 0},   {5, 0, 0},    {6, 0, 0},    {24, 0, 0},   {9, 141, 1},
};
static const TRIALPLANT s_aCavePlant[] = {
    {56, 0, 0}, {56, 0, 0}, {56, 0, 0}, {55, 0, 0}, {55, 0, 0},   {53, 0, 1},   {53, 0, 1}, {54, 0, 1},
    {52, 0, 1}, {57, 0, 1}, {57, 0, 1}, {58, 0, 1}, {15, 139, 0}, {11, 139, 0}, {61, 0, 1}, {59, 141, 1},
};
static const TRIALPLANT s_Palm = {17, 142, 1};
#define PLANT_COUNT 16
_Static_assert(sizeof s_aDesertPlant / sizeof(TRIALPLANT) == PLANT_COUNT && sizeof s_aForestPlant / sizeof(TRIALPLANT) == PLANT_COUNT &&
                   sizeof s_aCavePlant / sizeof(TRIALPLANT) == PLANT_COUNT,
               "as many for each ground");

static void trialmap_Plant(int x, int y, const TRIALPLANT *pPlant)
{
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
    static const TRIALPLANT *const s_apPlant[TRIALGROUND_COUNT] = {s_aDesertPlant, s_aForestPlant, s_aCavePlant};

    for (int i = 0; i < 1200 && s_nThings < THINGS_MAX - 60; i++) {
        const int x = trialmap_Roll(0, W - 1), y = trialmap_Roll(0, H - 1);
        int bSame = 1, bAlone = 1;

        for (int k = 0; k < 25; k++) {
            const TRIALCELL *pNear = trialmap_At(x + k % 5 - 2, y + k / 5 - 2);

            bAlone &= !pNear->bTaken;
            /* whole on the high ground or whole on the sand: not on a wall or an edge */
            if (k / 5 >= 1 && k / 5 <= 3 && k % 5 >= 1 && k % 5 <= 3 && x + k % 5 - 2 >= 0 && x + k % 5 - 2 < W &&
                y + k / 5 - 2 >= 0 && y + k / 5 - 2 < H) {
                bSame &= s_aCell[y][x].bHigh ? pNear->bFlat : !pNear->bHigh && !pNear->bWater;
            }
        }
        if (bAlone && bSame && (s_aCell[y][x].bHigh || trialmap_Roll(1, 3) == 1)) {
            trialmap_Plant(x, y, &s_apPlant[s_nGround][trialmap_Roll(0, PLANT_COUNT - 1)]);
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

static int trialmap_TryIsland(int x, int y, int nWidth, int nDepth)
{
    if (!trialmap_IsFree(x - 3, y - 2, x + nWidth + 2, y + nDepth + 9)) {
        return 0;
    }
    trialmap_Island(x, y, nWidth, nDepth);
    return 1;
}

static void trialmap_AddIslands(int nCount, int nWidthMin, int nWidthMax, int nDepthMax)
{
    for (int i = 0; i < 900 && nCount > 0; i++) {
        const int nWidth = trialmap_Roll(nWidthMin, nWidthMax), nDepth = trialmap_Roll(1, nDepthMax);
        const int x = trialmap_Roll(3, W - 10), y = trialmap_Roll(5, H - 12);

        nCount -= trialmap_TryIsland(x, y, nWidth, nDepth);
    }
}

static void trialmap_AddLakes(int nCount)
{
    for (int i = 0; i < 300 && nCount > 0; i++) {
        const int x = trialmap_Roll(3, W - LAKE_W - 3), y = trialmap_Roll(6, H - LAKE_H - 6);

        if (!trialmap_IsFree(x - 1, y - 2, x + LAKE_W, y + LAKE_H)) {
            continue;
        }
        trialmap_Lake(x, y);
        nCount--;
        for (int k = 0; k < 3 && s_nGround == TRIALGROUND_DESERT; k++) { /* palms at the water */
            const int nX = x + trialmap_Roll(0, 1) * (LAKE_W - 1), nY = y + (k == 0 ? 0 : trialmap_Roll(1, LAKE_H) - 1);

            if (!trialmap_At(nX, nY)->bWater && !trialmap_At(nX, nY)->bTaken) {
                trialmap_Plant(nX, nY, &s_Palm);
            }
        }
    }
}

/* Where the two walls that go across the map stand: the party comes between them */
#define WALL_NORTH 11
#define WALL_SOUTH 33

/* Spurs from both sides in one row, with one way or two ways through between them */
static void trialmap_PlanChambers(TRIALSPUR aIsland[2])
{
    for (int i = 0; i < 2; i++) {
        const int y = (i == 0 ? WALL_NORTH : WALL_SOUTH) + trialmap_Roll(0, 1), nDepth = trialmap_Roll(0, 1);
        const int nGate = trialmap_Roll(7, 10), bTwo = trialmap_Roll(0, 1);
        const int nLeft = bTwo ? trialmap_Roll(8, 15) : trialmap_Roll(9, W - 2 * SIDE - nGate - 9);

        trialmap_AddSpur(0, y, nLeft, nDepth);
        aIsland[i].nWidth = 0;
        if (bTwo) {
            const int nRight = trialmap_Roll(8, 15);

            trialmap_AddSpur(1, y, nRight, nDepth);
            aIsland[i] = (TRIALSPUR){y, W - 2 * SIDE - nLeft - nRight - 2 * nGate + 1, nDepth + 1};
        } else {
            trialmap_AddSpur(1, y, W - 2 * SIDE - nLeft - nGate, nDepth);
        }
    }
}

static void trialmap_PlanSpurs(int nShape, TRIALSPUR aIsland[2])
{
    memset(s_anSpurs, 0, sizeof s_anSpurs);
    switch (nShape) {
    case TRIALSHAPE_OPEN:
        trialmap_AddRandomSpurs(7, 19);
        break;
    case TRIALSHAPE_WINDING: { /* there and back again */
        const int nSide = trialmap_Roll(0, 1);

        trialmap_AddSpur(nSide, WALL_NORTH + trialmap_Roll(0, 1), trialmap_Roll(34, 44), trialmap_Roll(0, 1));
        trialmap_AddSpur(!nSide, WALL_SOUTH + trialmap_Roll(0, 1), trialmap_Roll(34, 44), trialmap_Roll(0, 1));
        break;
    }
    case TRIALSHAPE_CHAMBERS:
        trialmap_PlanChambers(aIsland);
        break;
    case TRIALSHAPE_LAKES:
        trialmap_AddRandomSpurs(7, 11);
        break;
    default:
        break;
    }
}

/* A wall around the middle with ways through it */
static void trialmap_Ring(void)
{
    for (int i = 0; i < 2; i++) {
        const int nGate = trialmap_Roll(26, 33), nLeft = trialmap_Roll(13, 15), nRight = trialmap_Roll(44, 46);
        const int y = i == 0 ? 11 + trialmap_Roll(0, 1) : 36 + trialmap_Roll(0, 2), nDepth = trialmap_Roll(1, 2);

        trialmap_TryIsland(nLeft, y, nGate - 3 - nLeft, nDepth);
        trialmap_TryIsland(nGate + 4, y, nRight - nGate - 3, trialmap_Roll(1, 2));
    }
    for (int i = 0; i < 2; i++) {
        for (int nTry = 0; nTry < 30; nTry++) {
            if (trialmap_TryIsland(i == 0 ? trialmap_Roll(5, 9) : trialmap_Roll(43, 47), trialmap_Roll(16, 24), trialmap_Roll(7, 9),
                                   trialmap_Roll(5, 12))) {
                break;
            }
        }
    }
}

static void trialmap_Pillars(void)
{
    for (int i = 0; i < 5 * 4; i++) {
        const int bShift = i / 5 % 2 != 0;

        if (trialmap_Roll(1, 8) > 1) {
            const int nX = 4 + i % 5 * 11 + bShift * 4 + trialmap_Roll(0, 1), nY = 11 + i / 5 * 10, nWidth = trialmap_Roll(7, 8);

            if (trialmap_IsFree(nX - 2, nY - 1, nX + nWidth + 1, nY + 9)) { /* closer than others */
                trialmap_Island(nX, nY, nWidth, 1);
            }
        }
    }
}

/* Long pieces from the north to the south */
static void trialmap_Lanes(void)
{
    static const uint8_t s_aX[4] = {5, 15, 36, 47};

    for (int i = 0; i < 4; i++) {
        const int nBreak = trialmap_Roll(1, 3), x = s_aX[i] + trialmap_Roll(0, 1);

        if (nBreak == 1) {
            trialmap_TryIsland(x, trialmap_Roll(10, 13), 7, trialmap_Roll(20, 26));
        } else {
            const int nMiddle = trialmap_Roll(24, 31);

            trialmap_TryIsland(x, 10, 7, nMiddle - 10 - 12);
            trialmap_TryIsland(x, nMiddle + 1, 7, MATH_Max(H - 16 - nMiddle - 1, 1));
        }
    }
}

static void trialmap_Fill(const uint8_t *pDesert, int nShape)
{
    TRIALSPUR aIsland[2] = {{0}};

    s_nThings = 0;
    trialmap_Floor();
    for (int i = 0; i < 60; i++) {
        if (s_nGround == TRIALGROUND_DESERT) {
            trialmap_DarkSand(pDesert);
        } else {
            trialmap_Patch();
        }
    }
    for (int i = 0; i < 70; i++) {
        if (s_nGround == TRIALGROUND_DESERT) {
            trialmap_LightSand();
        }
    }
    trialmap_PlanSpurs(nShape, aIsland);
    trialmap_Frame();
    for (int k = 0; k < 9 * 7; k++) { /* room for the party */
        trialmap_At(TRIALMAP_START_X - 6 + k % 9, TRIALMAP_START_Y - 4 + k / 9)->bTaken = 1;
    }
    switch (nShape) {
    case TRIALSHAPE_OPEN:
        trialmap_AddIslands(trialmap_Roll(8, 12), 7, 15, 4);
        trialmap_AddLakes(trialmap_Roll(1, 2));
        break;
    case TRIALSHAPE_CHAMBERS:
        for (int i = 0; i < 2; i++) {
            if (aIsland[i].nWidth > 0) {
                trialmap_Island(EDGE_L + s_aaSpur[0][i].nWidth + (W - 2 * SIDE - s_aaSpur[0][i].nWidth - s_aaSpur[1][i].nWidth -
                                aIsland[i].nWidth) / 2 + 1, aIsland[i].nY, aIsland[i].nWidth, aIsland[i].nDepth);
            }
        }
        trialmap_AddLakes(trialmap_Roll(0, 2));
        break;
    case TRIALSHAPE_RING:
        trialmap_Ring();
        trialmap_AddLakes(trialmap_Roll(0, 2));
        break;
    case TRIALSHAPE_LAKES:
        trialmap_AddLakes(trialmap_Roll(6, 8));
        trialmap_AddIslands(trialmap_Roll(1, 3), 7, 10, 2);
        break;
    case TRIALSHAPE_PILLARS:
        trialmap_Pillars();
        break;
    case TRIALSHAPE_LANES:
        trialmap_Lanes();
        break;
    default:
        trialmap_AddLakes(trialmap_Roll(1, 2));
        break;
    }
    for (int i = 0; i < 160; i++) {
        trialmap_Litter();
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

uint8_t *TRIALMAP_Build(const uint8_t *pDesert, int nDesertSize, int nGround, int nShape, uint32_t nSeed, int *pnSize)
{
    if (nDesertSize < 4 + DESERT_W * DESERT_H * 2 || pDesert[2] != DESERT_W || pDesert[3] != DESERT_H) {
        return NULL; /* the data of another version */
    }
    s_nRandom = nSeed * 2654435761u | 1;
    s_nGround = nGround;
    s_pCliff = &s_aCliff[nGround];
    for (int i = 0; i < TRIES_MAX; i++) {
        trialmap_Fill(pDesert, nShape);
        if (!s_aCell[TRIALMAP_START_Y][TRIALMAP_START_X].bBlock && !s_aCell[TRIALMAP_KEEPER_Y][TRIALMAP_KEEPER_X].bHigh &&
            trialmap_CloseRest() >= ROOM_MIN) {
            return trialmap_WriteFile(pnSize);
        }
    }
    return NULL;
}

int TRIALMAP_IsWallFoot(int nX, int nY)
{
    return s_pCliff != NULL && nX >= 0 && nX < W && nY > 2 && nY < H && !s_aCell[nY][nX].bBlock &&
           (s_aCell[nY - 1][nX].nBase & ~MIRROR) == s_pCliff->aFlat[3];
}

int TRIALMAP_IsWater(int nX, int nY)
{
    return nX >= 0 && nX < W && nY >= 0 && nY < H && s_aCell[nY][nX].bWater;
}

int TRIALMAP_HasPlant(int nX, int nY)
{
    return nX >= 0 && nX < W && nY >= 0 && nY < H && s_aCell[nY][nX].bBlock && !s_aCell[nY][nX].bHigh && !s_aCell[nY][nX].bWater;
}
