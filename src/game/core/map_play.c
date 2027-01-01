/* map_play.c - MAP, the gameplay half: where one can walk, the view that
 * glides to another place, shaking. MAP_SetFocus is in draw/map_draw.c. */
#include "game/core/map.h"

#include <stddef.h>

#include "game/char/player.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/event/trial.h"
#include "game/sys/math.h"

uint8_t MAP_bFocusMove;
int     MAP_nFocusMoveBX, MAP_nFocusMoveBY, MAP_nFocusMoveEX, MAP_nFocusMoveEY;
int     MAP_nFocusMoveFrame;
int     MAP_nFocusMoveGap;

/* ---- ways to other maps ------------------------------------------------------------- */

/* 0x001c5784 size 108 */
const MAPLINK *MAP_FindMapLink(int nCX, int nCY, int nDirection)
{
    for (int i = 0; i < MAPSYSTEM_nLinkCount; i++) {
        const MAPLINK *pLink = &MAPSYSTEM_pLink[i];

        if (pLink->nX == nCX && pLink->nY == nCY &&
            (MAPLINK_GetDirection(pLink) == MAPLINK_ANY_DIRECTION || MAPLINK_GetDirection(pLink) == nDirection)) {
            return pLink;
        }
    }
    return NULL;
}

/* 0x001c57f0 size 84 */
const MAPLINK *MAP_FindMapLinkNoDir(int nCX, int nCY)
{
    for (int i = 0; i < MAPSYSTEM_nLinkCount; i++) {
        if (MAPSYSTEM_pLink[i].nX == nCX && MAPSYSTEM_pLink[i].nY == nCY) {
            return &MAPSYSTEM_pLink[i];
        }
    }
    return NULL;
}

/* 0x001c14d8 size 84 */
int MAP_IsNoSave(int nMapID)
{
    return (MAPINFOBASE_GET(nMapID)->nFlags & 1) || !SAVE_bSaveFlag ||
           (TRIAL_IsOn() && nMapID == MAP_nID); /* PORT */
}

/* ---- walking ---------------------------------------------------------------------- */

/* 0x001c6030 size 92 : outside the map nothing blocks */
int MAP_IsBlocking(int nCX, int nCY)
{
    if (nCX < 0 || nCY < 0 || nCX >= MAP_nW || nCY >= MAP_nH) {
        return 0;
    }
    return (MAP_nBaseInfo[nCY][nCX] & MAP_INFO_BLOCK) != 0;
}

/* 0x001c608c size 524 */
int MAP_IsBlockingByPixel(int nX, int nY)
{
    int nCX;
    int nCY;

    if (nX < 8 || nY < 8 || nX > MAP_nW * 16 - 8 || nY > MAP_nH * 16 - 8) {
        return 1;
    }
    for (nCY = (nY - 8) >> 4; nCY <= (nY + 7) >> 4; nCY++) {
        for (nCX = (nX - 8) >> 4; nCX <= (nX + 7) >> 4; nCX++) {
            if (MAP_IsBlocking(nCX, nCY)) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x001c6298 size 36 */
int MAP_GetWaitCoordDistance(int x1, int y1, int x2, int y2)
{
    return MATH_GetDistance(x1, y1, x2, y2) / 8;
}

/* 0x0019c4d4 size 32 */
int MAP_GetNearestWaitCoord(int n)
{
    return (n + 4) & ~7;
}

/* 0x0019c4f4 size 416 : of the places at most nDistance steps away from
 * (nTX, nTY), the one next to (nX, nY); all in pixels but nDistance */
void MAP_GetNearWaitCoord(int nX, int nY, int nTX, int nTY, int nDistance, int *pnX, int *pnY)
{
    int nBX;
    int nBY;
    int nEX;
    int nEY;
    int nBest;
    int x;
    int y;

    nX >>= 3;
    nY >>= 3;
    nTX >>= 3;
    nTY >>= 3;
    nBX = nX < nTX ? nTX - nDistance : nTX;
    nEX = nX < nTX ? nTX : nTX + nDistance;
    nBY = nY < nTY ? nTY - nDistance : nTY;
    nEY = nY < nTY ? nTY : nTY + nDistance;
    nBest = MATH_Abs(nTX - nX) + MATH_Abs(nTY - nY);
    *pnX = nTX * 8;
    *pnY = nTY * 8;
    for (y = nBY; y <= nEY; y++) {
        for (x = nBX; x <= nEX; x++) {
            int nSteps = MATH_Abs(x - nX) + MATH_Abs(y - nY);

            if (MATH_Abs(x - nTX) + MATH_Abs(y - nTY) <= nDistance && nSteps < nBest) {
                nBest = nSteps;
                *pnX = x * 8;
                *pnY = y * 8;
            }
        }
    }
}

/* 0x001c58d0 size 296 */
void MAP_SetEventAreaOn(int nBX, int nBY, int nEX, int nEY)
{
    int nCX;
    int nCY;

    for (nCY = nBY; nCY <= nEY; nCY++) {
        for (nCX = nBX; nCX <= nEX; nCX++) {
            MAP_nBaseInfo[nCY][nCX] |= MAP_INFO_EVENT;
        }
    }
}

/* ---- the gliding view --------------------------------------------------------------- */

static int map_Clamp(int n, int nMin, int nMax)
{
    return n < nMin ? nMin : n > nMax ? nMax : n;
}

/* 0x001c5d14 size 308 : longer ways than 120 pixels take ten frames */
void MAP_SetFocusMove(int nX, int nY, int nGap)
{
    int nDistance;

    if (nGap <= 0) {
        return;
    }
    nX = map_Clamp(nX, MAP_nFocusBX, MAP_nFocusEX);
    nY = map_Clamp(nY, MAP_nFocusBY, MAP_nFocusEY);
    if (nX == MAP_nFocusX && nY == MAP_nFocusY) {
        return;
    }
    nDistance = MATH_GetDistance(nX, nY, MAP_nFocusX, MAP_nFocusY);
    MAP_bFocusMove = 1;
    MAP_nFocusMoveFrame = 0;
    MAP_nFocusMoveGap = nDistance > 120 ? nDistance / 10 : nGap;
    MAP_nFocusMoveBX = MAP_nFocusX;
    MAP_nFocusMoveBY = MAP_nFocusY;
    MAP_nFocusMoveEX = nX;
    MAP_nFocusMoveEY = nY;
}

/* n, on the way from nBegin to nEnd, is there (name invented) */
static int map_IsReached(int nBegin, int nEnd, int n)
{
    return (nEnd > nBegin && n >= nEnd) || (nEnd < nBegin && n <= nEnd);
}

/* 0x001c5e48 size 488 */
void MAP_MoveFocus(void)
{
    int dx = MAP_nFocusMoveEX - MAP_nFocusMoveBX;
    int dy = MAP_nFocusMoveEY - MAP_nFocusMoveBY;
    int nStep;

    MAP_nFocusMoveFrame++;
    nStep = MAP_nFocusMoveFrame * MAP_nFocusMoveGap;
    if (nStep > 0) {
        int nDistance = MATH_GetDistance(MAP_nFocusMoveBX, MAP_nFocusMoveBY, MAP_nFocusMoveEX,
                                         MAP_nFocusMoveEY);

        if (dx == 0) {
            dy = dy >= 0 ? nStep : -nStep;
        } else if (dy == 0) {
            dx = dx >= 0 ? nStep : -nStep;
        } else if (nDistance != 0) {
            dx = dx * nStep / nDistance;
            dy = dy * nStep / nDistance;
        } else {
            dx = 0;
            dy = 0;
        }
    }
    if (dx != 0 || dy != 0) {
        int nX = map_Clamp(MAP_nFocusMoveBX + dx, MAP_nFocusBX, MAP_nFocusEX);
        int nY = map_Clamp(MAP_nFocusMoveBY + dy, MAP_nFocusBY, MAP_nFocusEY);

        if (!(dx != 0 && map_IsReached(MAP_nFocusMoveBX, MAP_nFocusMoveEX, nX)) &&
            !(dy != 0 && map_IsReached(MAP_nFocusMoveBY, MAP_nFocusMoveEY, nY))) {
            MAP_SetFocus(nX, nY);
            return;
        }
    }
    MAP_bFocusMove = 0;
    MAP_SetFocus(MAP_nFocusMoveEX, MAP_nFocusMoveEY);
}

/* ---- shaking -------------------------------------------------------------------------- */

static void map_FocusPlayer(void)
{
    if (PLAYER_pActivePlayer != NULL) {
        MAP_SetFocus(PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY);
    }
}

/* 0x001c5b20 size 56 */
void MAP_InitializeShake(void)
{
    MAP_nShakeType = 0;
    MAP_nShakeFrame = 0;
    map_FocusPlayer();
}

/* 0x001c5b58 size 56 */
void MAP_SetShakeOff(void)
{
    MAP_InitializeShake();
}

/* 0x001c5b90 size 100 */
void MAP_SetShake(int nType)
{
    if (nType != 0) {
        MAP_SetShakeOff();
    }
    MAP_nShakeType = (uint8_t)nType;
    MAP_nShakeFrame = 0;
}

/* 0x001c5bf4 size 288 */
void MAP_ProcessShake(void)
{
    static const int8_t s_aOffset[6][2] = {
        {-6, -6}, {12, 12}, {-2, -10}, {-7, 7}, {4, -5}, {-2, 3}
    }; /* 0xb3c0e */

    if (MAP_bFocusMove || (MAP_nShakeType == 1 && MAP_nShakeFrame >= 6)) {
        MAP_SetShakeOff();
        return;
    }
    if (MAP_nShakeType == 1) {
        MAP_SetFocus(MAP_nFocusX + s_aOffset[MAP_nShakeFrame][0],
                     MAP_nFocusY + s_aOffset[MAP_nShakeFrame][1]);
    } else {
        MAP_nShakeType = 0;
        MAP_nShakeFrame = 0;
        map_FocusPlayer();
    }
    MAP_nShakeFrame++;
}
