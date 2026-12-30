/* char_move.c - CHAR: where it stands, turning, collision, walking along a
 * path and looking for a place. Positions are multiples of 8 pixels at rest;
 * paths are found on that grid (astar.c). */
#include "game/char/char.h"

#include "game/char/act.h"
#include "game/char/astar.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/gobj.h"
#include "game/draw/map_draw.h"
#include "game/draw/mapfeature.h"
#include "game/state/clet.h"
#include "game/sys/math.h"

/* ---- place and direction -------------------------------------------------------------- */

/* 0x0018cc98 size 120 */
void CHAR_SetDirection(CHAR *pChar, int nDirection)
{
    static const int8_t s_aDirection3[4] = {0, 0, 2, 1};

    if (CHAR_IsFixed(pChar)) {
        return;
    }
    pChar->nDirection = (uint8_t)nDirection;
    if ((unsigned)nDirection < 4) {
        pChar->nDirection3 = s_aDirection3[nDirection];
    }
}

/* 0x001a1e3c size 112 */
void CHAR_SetDirectionEx(CHAR *pChar, int nDirection, int nDirection3)
{
    if (!CHAR_IsFixed(pChar)) {
        pChar->nDirection = (uint8_t)nDirection;
        pChar->nDirection3 = (int8_t)nDirection3;
    }
}

/* 0x001a1eac size 196 */
void CHAR_SetDirectionFromCoord(CHAR *pChar, int nX, int nY, int nTX, int nTY)
{
    int nDirection3;

    if (!CHAR_IsFixed(pChar)) {
        pChar->nDirection = (uint8_t)UTIL_GetDirectionEx(nX, nY, nTX, nTY, &nDirection3);
        pChar->nDirection3 = (int8_t)nDirection3;
    }
}

/* The room it takes where it stands (name invented). */
static UTILBOX char_GetRect(CHAR *pChar)
{
    UTILBOX rt;

    CHAR_GetAreaRect(pChar, pChar->nX, pChar->nY, &rt);
    return rt;
}

/* 0x0018d5a0 size 300 */
void CHAR_GetAreaRect(CHAR *pChar, int nX, int nY, UTILBOX *pBox)
{
    static const int8_t s_aDefault[4] = {8, 8, 8, 8};
    const int8_t *pArea = s_aDefault; /* left, right, up, down */

    if (pChar->nAreaType >= 0) {
        pArea = CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_AREA ? ANIMATIONAREABASE_GET(pChar->nAreaType)->nArea
                                                                : ANIMATIONTYPEBASE_GET(pChar->nAreaType)->nArea;
    }
    pBox->nX1 = (int16_t)(nX - pArea[0]);
    pBox->nX2 = (int16_t)(nX + pArea[1]);
    pBox->nY1 = (int16_t)(nY - pArea[2]);
    pBox->nY2 = (int16_t)(nY + pArea[3]);
}

/* 0x0018d160 size 140 : 2 when they touch */
int CHAR_GetDistance(CHAR *pChar, CHAR *pTarget)
{
    UTILBOX rtChar;
    UTILBOX rtTarget;

    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    rtChar = char_GetRect(pChar);
    rtTarget = char_GetRect(pTarget);
    return UTIL_GetRectDistance(&rtChar, &rtTarget) + 2;
}

/* 0x0019b7a4 size 120 */
int CHAR_GetDirectionForCharacter(CHAR *pChar, CHAR *pTarget)
{
    UTILBOX rtChar = char_GetRect(pChar);
    UTILBOX rtTarget = char_GetRect(pTarget);

    return UTIL_GetRectDirection(&rtChar, &rtTarget);
}

/* ---- collision ------------------------------------------------------------------------- */

/* 0x0018d598 size 8 */
int CHAR_GetFeatureBlock(CHAR *pChar)
{
    (void)pChar;
    return 0;
}

/* 0x0018ca04 size 208 */
int CHAR_IsNoMove(CHAR *pChar)
{
    return pChar == NULL || pChar->nState != CHAR_STATE_NORMAL || CHAR_IsFixed(pChar) ||
           CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED) < 1 || (pChar->nStateMask & CHAR_STATEMASK_NOMOVE) != 0;
}

/* NPCs that one can walk through (name invented) */
static int char_IsPassable(const CHAR *pChar)
{
    return pChar->nType == CHAR_TYPE_NPC && (NPCINFOBASE_GET(pChar->nID)->nFlags & 0x80) != 0;
}

/* PORT: the members of the party walk through each other. They still avoid to
 * stop in one place: see char_FindPath and char_StepOnPath. */
int CHAR_IsSameParty(const CHAR *pChar, const CHAR *pOther)
{
    return CHAR_GetPartyIndex(pChar) != -1 && CHAR_GetPartyIndex(pOther) != -1;
}

/* Another member of the party that stands where pChar would be at (nX, nY) */
static int char_IsMemberAt(CHAR *pChar, int nX, int nY)
{
    UTILBOX rtChar;
    int i;

    if (CHAR_GetPartyIndex(pChar) == -1) {
        return 0;
    }
    CHAR_GetAreaRect(pChar, nX, nY, &rtChar);
    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pOther = PARTY_GetMember(i);

        if (pOther != NULL && pOther != pChar && pOther->nState == CHAR_STATE_NORMAL &&
            !CHAR_IsCurrentActionWalk(pOther)) {
            UTILBOX rtOther = char_GetRect(pOther);

            if (UTIL_GetIntersectionArea(&rtChar, &rtOther) > 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x00198ac8 size 412 */
int CHAR_CanLocate(CHAR *pChar, int nX, int nY)
{
    const MAPFEATURE *pFeature = MAPFEATURESYSTEM_GetBeginMapfeature(MAPFEATURE_LAYER_OBJECT);
    const MAPFEATURE *pEnd = MAPFEATURESYSTEM_GetEndMapfeature(MAPFEATURE_LAYER_OBJECT);
    UTILBOX rtChar;
    int i;

    if (MAP_IsBlockingByPixel(nX, nY)) {
        return 0;
    }
    CHAR_GetAreaRect(pChar, nX, nY, &rtChar);
    for (; pFeature < pEnd; pFeature++) {
        int16_t aRect[4];
        UTILBOX rtFeature;

        MAPFEATURE_GetAreaRect(pFeature, pFeature->nX, pFeature->nY, aRect);
        rtFeature.nX1 = aRect[0];
        rtFeature.nY1 = aRect[1];
        rtFeature.nX2 = aRect[2];
        rtFeature.nY2 = aRect[3];
        if (UTIL_IsOverlappedRectangle(&rtChar, &rtFeature)) {
            return 0;
        }
    }
    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pOther = &CHARSYSTEM_pPool[i];

        if (pOther->nState == CHAR_STATE_NORMAL && pOther != pChar && !char_IsPassable(pOther)) {
            UTILBOX rtOther = char_GetRect(pOther);

            if (UTIL_IsOverlappedRectangle(&rtChar, &rtOther)) {
                return 0;
            }
        }
    }
    return 1;
}

/* 0x0019ba94 size 332 : whom pChar would press into more than now when it goes
 * from (nX, nY) to (nTX, nTY) */
CHAR *CHARSYSTEM_GetCharacterBlock(CHAR *pChar, int nX, int nY, int nTX, int nTY)
{
    UTILBOX rtFrom;
    UTILBOX rtTo;
    int i;

    CHAR_GetAreaRect(pChar, nX, nY, &rtFrom);
    CHAR_GetAreaRect(pChar, nTX, nTY, &rtTo);
    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pOther = &CHARSYSTEM_pPool[i];

        if (pOther != pChar && pOther->nState == CHAR_STATE_NORMAL && !char_IsPassable(pOther) &&
            !CHAR_IsSameParty(pChar, pOther)) {
            UTILBOX rtOther = char_GetRect(pOther);

            if (UTIL_GetIntersectionArea(&rtFrom, &rtOther) < UTIL_GetIntersectionArea(&rtTo, &rtOther)) {
                return pOther;
            }
        }
    }
    return NULL;
}

/* 0x0019b81c size 184 */
int CHAR_IsBlockedFromObject(CHAR *pChar, int nX, int nY)
{
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pOther = &CHARSYSTEM_pPool[i];

        if (pOther->nState == CHAR_STATE_NORMAL && pOther != pChar &&
            UTIL_IsBlockedAsBlock(pChar->nX, pChar->nY, nX, nY, pOther->nX, pOther->nY, 16)) {
            return 1;
        }
    }
    return 0;
}

/* 0x0019b8d4 size 156 */
int CHAR_IsBlockedFromMapFeature(CHAR *pChar, int nX, int nY)
{
    const MAPFEATURE *pFeature = MAPFEATURESYSTEM_GetBeginMapfeature(MAPFEATURE_LAYER_OBJECT);
    const MAPFEATURE *pEnd = MAPFEATURESYSTEM_GetEndMapfeature(MAPFEATURE_LAYER_OBJECT);

    for (; pFeature < pEnd; pFeature++) {
        if (UTIL_IsBlockedAsBlock(pChar->nX, pChar->nY, nX, nY, pFeature->nX, pFeature->nY, 16)) {
            return 1;
        }
    }
    return 0;
}

/* ---- finding a way --------------------------------------------------------------------- */

/* 0x0018cb24 size 44 */
void CHAR_RemovePath(CHAR *pChar)
{
    if (pChar->pPath != NULL) {
        PATHPOOL_FreeList(pChar->pPath);
        pChar->pPath = NULL;
    }
}

static void char_InitAStar(CHAR *pChar, ASTAR *pStar)
{
    PATH_pExceptChar = pChar;
    ASTAR_ASTAR(pStar);
    pStar->nRows = (uint8_t)(MAP_nW * 2 + 1);
    pStar->pfnValid = PATH_IsValid;
    pStar->pfnCost = PATH_GetCost;
}

/* PORT: around the other members of the party if there is such a way, else through
 * them. To an enemy it may end where one stands; after a friend it ends before that. */
static int char_FindPath(CHAR *pChar, ASTAR *pStar, int nX, int nY, int nTX, int nTY, int nDistance)
{
    int bFound = ASTAR_GeneratePath(pStar, nX >> 3, nY >> 3, nTX >> 3, nTY >> 3, nDistance, 1);

    if (bFound || PATH_bIgnoreCharacter || CHAR_GetPartyIndex(pChar) == -1) {
        return bFound;
    }
    PATH_bIgnoreParty = 1;
    bFound = ASTAR_GeneratePath(pStar, nX >> 3, nY >> 3, nTX >> 3, nTY >> 3, nDistance, 1);
    PATH_bIgnoreParty = 0;
    if (!bFound || CHAR_IsHostile(pChar, PATH_pExceptTarget)) {
        return bFound;
    }
    if (PATH_pExceptTarget == NULL) {
        return !char_IsMemberAt(pChar, nTX, nTY);
    }
    while (pStar->pBest->pParent != NULL && char_IsMemberAt(pChar, pStar->pBest->nX * 8, pStar->pBest->nY * 8)) {
        pStar->pBest = pStar->pBest->pParent;
    }
    return pStar->pBest->pParent != NULL;
}

/* 0x0018d6fc size 520 : to (nX, nY) or at most nDistance steps from it */
int CHAR_SearchPath(CHAR *pChar, int nX, int nY, int nDistance)
{
    const ASNODE *pNode;
    ASTAR star;
    int bFound;

    CHAR_RemovePath(pChar);
    if (nDistance == 0) {
        const MAPFEATURE *pFeature = MAPFEATURESYSTEM_GetBeginMapfeature(MAPFEATURE_LAYER_OBJECT);
        const MAPFEATURE *pEnd = MAPFEATURESYSTEM_GetEndMapfeature(MAPFEATURE_LAYER_OBJECT);

        if (MAP_IsBlockingByPixel(nX, nY)) {
            return 0;
        }
        for (; pFeature < pEnd; pFeature++) {
            if (MATH_Abs((pFeature->nX >> 3) - (nX >> 3)) + MATH_Abs((pFeature->nY >> 3) - (nY >> 3)) < 2) {
                return 0;
            }
        }
    }
    char_InitAStar(pChar, &star);
    bFound = char_FindPath(pChar, &star, pChar->nX, pChar->nY, nX, nY, nDistance);
    if (bFound) {
        /* from the goal back to where it stands */
        for (pNode = star.pBest; pNode != NULL; pNode = pNode->pParent) {
            PATH *pPath;

            if (pNode->nX == pChar->nX >> 3 && pNode->nY == pChar->nY >> 3) {
                break;
            }
            pPath = PATHPOOL_Allocate();
            if (pPath == NULL) {
                CHAR_RemovePath(pChar);
                bFound = 0;
                break;
            }
            pPath->nX = pNode->nX;
            pPath->nY = pNode->nY;
            PATHLIST_AddHead(&pChar->pPath, pPath);
        }
    }
    ASTAR__ASTAR(&star);
    return bFound;
}

/* 0x0018d904 size 208 : is there one at all */
int CHAR_SearchSimplePath(CHAR *pChar, int nX, int nY, int nTX, int nTY)
{
    ASTAR star;
    int bFound;

    char_InitAStar(pChar, &star);
    bFound = char_FindPath(pChar, &star, nX, nY, nTX, nTY, 0);
    ASTAR__ASTAR(&star);
    return bFound;
}

/* 0x0018d9d4 size 160 */
int CHAR_SearchPathAsTarget(CHAR *pChar, CHAR *pTarget, int nDistance)
{
    int bFound;

    if (pTarget == NULL) {
        return 0;
    }
    CHAR_SetTarget(pChar, pTarget);
    pChar->dest.bTarget = 1;
    pChar->dest.nX = pTarget->nX;
    pChar->dest.nY = pTarget->nY;
    pChar->dest.nDistance = (uint8_t)nDistance;
    pChar->pfnMoveEnd = NULL;
    PATH_bIgnoreCharacter = GAMESTATE_nState == 1;
    PATH_pExceptTarget = pTarget;
    bFound = CHAR_SearchPath(pChar, (uint16_t)pTarget->nX, (uint16_t)pTarget->nY, nDistance);
    PATH_bIgnoreCharacter = 0;
    return bFound;
}

/* 0x0018d1ec size 196 */
int CHAR_SearchPathAsTargetAndNotify(CHAR *pChar, CHAR *pTarget, int nDistance, CHAR_MoveProc pfnEnd)
{
    if (!CHAR_SearchPathAsTarget(pChar, pTarget, nDistance)) {
        return 0;
    }
    if (pfnEnd != NULL) {
        pChar->pfnMoveEnd = pfnEnd;
    }
    return 1;
}

/* 0x0018db54 size 76 */
int CHAR_SearchPathAsLocationEx(CHAR *pChar, int nX, int nY, int nDistance, int bIgnoreCharacter)
{
    int bFound;

    pChar->dest.bTarget = 0;
    pChar->dest.nX = (int16_t)nX;
    pChar->dest.nY = (int16_t)nY;
    pChar->dest.nDistance = (uint8_t)nDistance;
    pChar->pfnMoveEnd = NULL;
    PATH_pExceptTarget = NULL;
    PATH_bIgnoreCharacter = (uint8_t)bIgnoreCharacter;
    bFound = CHAR_SearchPath(pChar, nX, nY, nDistance);
    PATH_bIgnoreCharacter = 0;
    return bFound;
}

/* 0x0018daf4 size 96 */
int CHAR_SearchPathAsLocation(CHAR *pChar, int nX, int nY, int nDistance)
{
    return CHAR_SearchPathAsLocationEx(pChar, nX, nY, nDistance, GAMESTATE_nState == 1);
}

/* 0x0018da74 size 128 */
int CHAR_SearchPathAsLocationAndNotify(CHAR *pChar, int nX, int nY, int nDistance, CHAR_MoveProc pfnEnd)
{
    if (!CHAR_SearchPathAsLocation(pChar, nX, nY, nDistance)) {
        return 0;
    }
    if (pfnEnd != NULL) {
        pChar->pfnMoveEnd = pfnEnd;
    }
    return 1;
}

/* 0x0018dbd0 size 224 */
int CHAR_MakeMove(CHAR *pChar, int nDirection, int nDistance)
{
    int nX = pChar->nX;
    int nY = pChar->nY;

    UTIL_GetCoordFromDirection(nX, nY, nDirection, nDistance, &nX, &nY);
    return CHAR_SearchPathAsLocationAndNotify(pChar, nX, nY, 0, pChar->pfnMoveEnd);
}

/* 0x0018dcb0 size 364 : one step */
void CHAR_Flee(CHAR *pChar, CHAR *pTarget)
{
    int nDirection;

    if (pChar == NULL || pTarget == NULL) {
        return;
    }
    nDirection = UTIL_GetDirection(pTarget->nX, pTarget->nY, pChar->nX, pChar->nY);
    if (!CHAR_MakeMove(pChar, nDirection, 8)) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return;
    }
    CHAR_SetDirection(pChar, nDirection);
    CHAR_SetActionID(pChar, ACT_WALK, NULL);
}

/* 0x0018fd5c size 688 */
void CHAR_Wander(CHAR *pChar)
{
    int nDirection = pChar->nDirection;

    if (!CHAR_IsNoMove(pChar) && CHAR_IsCurrentActionStand(pChar)) {
        int bMove = MATH_GetRandom(0, 99) < 30 && !TRUESIGHT_IsSearching(pChar); /* PORT: that */
        int nTurn = MATH_GetRandom(0, 99);

        if (nTurn < (bMove ? 50 : 30)) {
            nDirection = CHAR_TurnDirection(nDirection, 1);
        }
        if (bMove && CHAR_MakeMove(pChar, nDirection, UTIL_PlayDice(1, 4, 2) * 8)) {
            CHAR_SetActionID(pChar, ACT_WALK, NULL);
            return;
        }
    }
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    CHAR_SetDirection(pChar, nDirection);
}

/* PORT: a member of the party that shares its place with another one that stands, goes to the
 * nearest free place at most nReach steps from pTarget. 1: is on its way */
int CHAR_StepApart(CHAR *pChar, CHAR *pTarget, int nReach)
{
    enum { STEPS = 4 }; /* to each side */
    const int16_t nX = pChar->nX;
    const int16_t nY = pChar->nY;
    int nSteps;
    int dx;
    int dy;

    if (GAMESTATE_nState == 1 || pTarget == NULL || CHAR_IsNoMove(pChar) || !char_IsMemberAt(pChar, nX, nY)) {
        return 0;
    }
    for (nSteps = 1; nSteps <= STEPS * 2; nSteps++) {
        for (dx = -STEPS; dx <= STEPS; dx++) {
            for (dy = -STEPS; dy <= STEPS; dy++) {
                const int nTX = (nX & ~7) + dx * 8;
                const int nTY = (nY & ~7) + dy * 8;
                int nDistance;

                if (MATH_Abs(dx) + MATH_Abs(dy) != nSteps || !CHAR_CanLocate(pChar, nTX, nTY)) {
                    continue;
                }
                pChar->nX = (int16_t)nTX;
                pChar->nY = (int16_t)nTY;
                nDistance = CHAR_GetDistance(pChar, pTarget);
                pChar->nX = nX;
                pChar->nY = nY;
                if (nDistance <= nReach && CHAR_SearchPathAsLocation(pChar, nTX, nTY, 0)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* 0x0018f92c size 712 : fights along with pTarget or walks after it */
void CHAR_Follow(CHAR *pChar, CHAR *pTarget)
{
    CHAR *pEnemy = pTarget->pTarget;

    if (pEnemy != NULL && (pTarget->nFlags & CHAR_FLAG_COMBAT) && CHAR_IsHostile(pTarget, pEnemy)) {
        CHAR_BeginAction(pChar, pChar->pDefaultAttack, pEnemy);
        return;
    }
    if (pChar == NULL) {
        return; /* the original goes on */
    }
    if (CHAR_GetPartyIndex(pChar) != -1 && PLAYER_IsHateOn()) {
        int nAutoAttack = CHAR_GetAutoAttack(pChar);

        if (nAutoAttack == 2 || (nAutoAttack == 1 && PLAYER_nDamageCount > 2)) {
            CHAR_ProcessAIOnCombat(pChar, 1);
        }
        return;
    }
    if (pChar->nFlags & CHAR_FLAG_COMBAT) {
        CHAR_StopCombat(pChar);
    }
    if (CHAR_GetDistance(pChar, pTarget) > 4 && CHAR_SearchPathAsTarget(pChar, pTarget, 4)) {
        CHAR_SetActionID(pChar, ACT_WALK, pTarget);
        return;
    }
    if (CHAR_StepApart(pChar, pTarget, 4)) { /* PORT */
        CHAR_SetActionID(pChar, ACT_WALK, NULL);
        return;
    }
    if (pChar->nStateMask & (1u << CHARSTATE_SUMMONED)) {
        CHAR_Wander(pChar);
    } else if (!CHAR_IsCurrentActionStand(pChar) || CHAR_GetAnimationFrame(pChar) < 0) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
    }
}

/* ---- walking --------------------------------------------------------------------------------- */

/* Puts n on a multiple of 8; bUp and bDown force a side (name invented) */
static int16_t char_AlignCoord(int16_t n, int bDown, int bUp)
{
    int nRest = n % 8;

    if (nRest == 0) {
        return n;
    }
    return (int16_t)(n - nRest + (bDown || (!bUp && nRest < 5) ? 0 : 8));
}

/* 0x0018c76c size 156 */
void CHAR_SetWaitCoord(CHAR *pChar, int nDirection)
{
    pChar->nX = char_AlignCoord(pChar->nX, nDirection == DIR_LEFT, nDirection == DIR_RIGHT);
    pChar->nY = char_AlignCoord(pChar->nY, nDirection == DIR_UP, nDirection == DIR_DOWN);
    pChar->bWaitCoord = 0;
}

/* 0x001a2018 size 20 */
void CHAR_SetOnWater(CHAR *pChar, int bOnWater)
{
    pChar->bOnWater = (uint8_t)bOnWater;
    CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MOVE_SPEED);
}

/* 0x0019c120 size 228 */
void CHAR_CheckOnWater(CHAR *pChar)
{
    const int nCX = pChar->nX >> 4, nCY = pChar->nY >> 4;
    int bWater;
    GOBJ *pSplash;

    if (pChar->nType == CHAR_TYPE_MONSTER &&
        (MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_DRAWFLAG_NO_SPLASH)) {
        return;
    }
    /* PORT: the hero of a new game is on no map yet when the opening begins;
     * the original reads outside of the array then */
    bWater = nCX >= 0 && nCX < (int)(sizeof MAP_nBaseInfo[0] / sizeof MAP_nBaseInfo[0][0]) && nCY >= 0 &&
             nCY < (int)(sizeof MAP_nBaseInfo / sizeof MAP_nBaseInfo[0]) &&
             (MAP_nBaseInfo[nCY][nCX] & MAP_INFO_WATER) != 0;
    if (bWater != (pChar->bOnWater != 0)) {
        CHAR_SetOnWater(pChar, bWater);
    } else if (bWater) {
        pSplash = GOBJPOOL_Allocate();
        if (pSplash != NULL) {
            pSplash->nType = 0;
            pSplash->nX = pChar->nX;
            pSplash->nY = pChar->nY;
            GOBJLIST_AddHead(&GOBJPOOL_pListUsed, pSplash);
        }
    }
}

/* 0x0019bbe0 size 1344 : 0 done, 1 a wall, 2 somebody is in the way, 3 it
 * cannot move at all. bForce: only try it out, that is change nX and nY. */
int CHAR_Move(CHAR *pChar, int nDirection, int nDistance, int bForce)
{
    int nX;
    int nY;

    if (CHAR_IsNoMove(pChar)) {
        return 3;
    }
    UTIL_GetCoordFromDirection(pChar->nX, pChar->nY, nDirection, nDistance, &nX, &nY);
    if (MAP_IsBlockingByPixel(nX, nY)) {
        return 1;
    }
    if (GAMESTATE_nState != 1) {
        CHAR *pOther = CHARSYSTEM_GetCharacterBlock(pChar, pChar->nX, pChar->nY, nX, nY);

        /* PORT: in the original a member of the party that stands in the way of the player steps
         * aside, or blocks if it cannot; here nobody has to (CHAR_IsSameParty) */
        if (pOther != NULL) {
            return 2;
        }
    }
    pChar->nX = (int16_t)nX;
    pChar->nY = (int16_t)nY;
    if (bForce) {
        return 0;
    }
    if ((pChar->nControl == CHAR_CONTROL_PLAYER && PLAYER_pActivePlayer == pChar) ||
        (pChar->nControl == CHAR_CONTROL_EVENT && EVTSYSTEM_pFocusChar == pChar)) {
        MAP_SetFocus(nX, nY);
    }
    CHAR_CheckOnWater(pChar);
    if (EVTSYSTEM_nState == 0 && PLAYER_pActivePlayer == pChar &&
        (MAP_nBaseInfo[nY >> 4][nX >> 4] & MAP_INFO_EVENT)) {
        int nEvent = EVTSYSTEM_DoCheckLocationEvent(EVTWHEN_LOCATION, nX >> 4, nY >> 4);

        if (nEvent != -1 && !(EVTINFOBASE_GET(nEvent)->nFlags & 4)) {
            EVTSYSTEM_SetEventAreaOff(nEvent, MAP_nID); /* happens only once */
        }
    }
    return 0;
}

/* PORT: a speed is a small whole number of pixels, so who is some permille faster goes a second
 * step in some of the frames: bosses in Master Mode, and who is hidden by Whist */
int CHAR_HasExtraStep(CHAR *pChar)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;

    if (GAMESTATE_nState == 1 || pChar->bWaitCoord) {
        return 0;
    }
    if (CHAR_FindBuff(pChar, BUFF_WHIST) != NULL) {
        return EVTSYSTEM_nState == 0 &&
               (nTime + 1) * CHAR_WHIST_SPEED / 1000 != nTime * CHAR_WHIST_SPEED / 1000;
    }
    return MASTERMODE_HasExtraStep(pChar);
}

/* Could it get around what is in front of it on this side (name invented)? */
static int char_TryAround(CHAR *pChar, int nSide, int nSpeed)
{
    int16_t nX = pChar->nX;
    int16_t nY = pChar->nY;
    int bFree = 0;
    int i;

    for (i = 0; i < 4 && !bFree; i++) {
        if (CHAR_Move(pChar, nSide, nSpeed, 1) != 0) {
            break;
        }
        bFree = CHAR_Move(pChar, pChar->nDirection, nSpeed, 1) == 0;
    }
    pChar->nX = nX;
    pChar->nY = nY;
    return bFree;
}

/* 0x0019c204 size 720 : slides along an obstacle at most four steps wide */
int CHAR_MoveAsBlock(CHAR *pChar)
{
    int nSpeed = CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED);
    int nSide = CHAR_TurnDirection(pChar->nDirection, 1);

    if (!char_TryAround(pChar, nSide, nSpeed)) {
        nSide = CHAR_TurnDirection(pChar->nDirection, 3);
        if (!char_TryAround(pChar, nSide, nSpeed)) {
            return 0;
        }
    }
    CHAR_SetDirection(pChar, nSide);
    return CHAR_Move(pChar, nSide, nSpeed, 0) == 0;
}

/* 0x0019f33c size 432 : on to the next multiple of 8 */
void CHAR_MoveOnWaitCoord(CHAR *pChar)
{
    int nDirection = pChar->nDirection;
    int nRestX = pChar->nX % 8;
    int nRestY = pChar->nY % 8;
    int nDistance;

    if (nRestX == 0 && nRestY == 0) {
        return;
    }
    nDistance = CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED);
    if (nRestX != 0) {
        nDistance = MATH_Min(nDistance, nDirection == DIR_RIGHT ? 8 - nRestX : nRestX);
    }
    if (nRestY != 0) {
        nDistance = MATH_Min(nDistance, nDirection == DIR_DOWN ? 8 - nRestY : nRestY);
    }
    if (CHAR_Move(pChar, nDirection, nDistance, 0) != 0) {
        CHAR_SetWaitCoord(pChar, CHAR_TurnDirection(nDirection, 2)); /* back */
    }
}

/* One frame along pPath (name invented). */
static int char_StepOnPath(CHAR *pChar)
{
    PATH *pPath = PATHLIST_PopHead(&pChar->pPath);
    int bAligned = ((pChar->nX | pChar->nY) & 7) == 0;
    int nSpeed;
    int nDirection;
    int nLeft;
    int bPassed = 0;
    int nX;
    int nY;

    if (pPath == NULL) {
        if (!bAligned) {
            pChar->bWaitCoord = 1;
        }
        return 0;
    }
    nX = pPath->nX * 8;
    nY = pPath->nY * 8;
    /* PORT: another member has stopped where the way ends */
    if (pChar->pPath == NULL && bAligned && GAMESTATE_nState != 1 && char_IsMemberAt(pChar, nX, nY) &&
        !(pChar->dest.bTarget && CHAR_IsHostile(pChar, pChar->pTarget))) {
        PATHLIST_AddHead(&pChar->pPath, pPath);
        return 0;
    }
    nSpeed = CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED);
    nDirection = UTIL_GetDirection(pChar->nX, pChar->nY, nX, nY);
    if (nDirection != pChar->nDirection && !bAligned) {
        pChar->bWaitCoord = 1; /* turns only on a multiple of 8 */
        PATHLIST_AddHead(&pChar->pPath, pPath);
        return 1;
    }
    CHAR_SetDirection(pChar, nDirection);
    nLeft = nDirection == DIR_DOWN    ? nY - pChar->nY
            : nDirection == DIR_LEFT  ? pChar->nX - nX
            : nDirection == DIR_UP    ? pChar->nY - nY
            : nDirection == DIR_RIGHT ? nX - pChar->nX
                                      : nSpeed;
    if (nSpeed > nLeft) {
        const PATH *pNext = pChar->pPath;

        if (pNext != NULL && UTIL_GetDirection(nX, nY, pNext->nX * 8, pNext->nY * 8) == nDirection) {
            bPassed = 1; /* does not stop there */
        } else {
            nSpeed = nLeft;
        }
    }
    if (CHAR_Move(pChar, nDirection, nSpeed, 0) != 0) {
        PATHLIST_AddHead(&pChar->pPath, pPath);
        return 0;
    }
    if (bPassed || (pChar->nX == nX && pChar->nY == nY)) {
        PATHPOOL_Free(pPath);
    } else {
        PATHLIST_AddHead(&pChar->pPath, pPath);
    }
    return 1;
}

/* 0x0019f4ec size 1000 */
int CHAR_MoveAsPath(CHAR *pChar)
{
    CHAR *pTarget = pChar->pTarget;

    if (pChar->pPath == NULL) {
        return 0;
    }
    if (pChar->dest.bTarget) {
        if (pTarget == NULL || CHAR_GetDistance(pChar, pTarget) <= pChar->dest.nDistance) {
            return 0;
        }
        if ((GAMESTATE_nState == 1 ||
             (PLAYER_pActivePlayer != NULL && pChar->nTeam == PLAYER_pActivePlayer->nTeam)) &&
            (pChar->dest.nX != pTarget->nX || pChar->dest.nY != pTarget->nY)) {
            /* the target has moved on */
            if ((pChar->nX | pChar->nY) & 7) {
                CHAR_MoveOnWaitCoord(pChar);
                return 1;
            }
            if (!CHAR_SearchPathAsTargetAndNotify(pChar, pTarget, pChar->dest.nDistance, pChar->pfnMoveEnd)) {
                return 0;
            }
        }
    }
    return char_StepOnPath(pChar);
}

/* ---- looking for a place ------------------------------------------------------------------------ */

/* 0x0019db74 size 640 : a free place for pChar at (nX, nY) or, for the left and
 * right directions, in the same row of the box, looking that way first. The
 * original means to try the other rows as well but gives up after one. */
int CHAR_FindValidLocationEx(CHAR *pChar, int nDirection, int nX, int nY, const UTILBOX *pBox, int *pnX,
                             int *pnY)
{
    int nCX1 = MATH_Max(pBox->nX1 >> 3, 0);
    int nCX2 = MATH_Min(pBox->nX2 >> 3, MAP_nW * 2);
    int nCX = nX >> 3;
    int nCount = nDirection == DIR_LEFT || nDirection == DIR_RIGHT ? nCX2 - nCX1 + 1 : 1;
    int i;

    if (nCX2 < nCX1) {
        return 0;
    }
    for (i = 0; i < nCount; i++) {
        if (CHAR_CanLocate(pChar, nCX * 8, nY & ~7)) {
            *pnX = nCX * 8;
            *pnY = nY & ~7;
            return 1;
        }
        if (nDirection == DIR_LEFT) {
            nCX = nCX > nCX1 ? nCX - 1 : nCX1;
        } else { /* goes on at the left end, unlike the other direction */
            nCX = nCX >= nCX2 ? nCX1 : nCX + 1;
        }
    }
    return 0;
}

/* 0x00197240 size 732 : a place for pTarget nMin to nMin + nMax pixels beside
 * pChar that pChar could walk to; nDirection first, then the sides */
int CHAR_FindCharacterLocation(CHAR *pChar, CHAR *pTarget, int nDirection, int nMin, int nMax, int *pnX,
                               int *pnY)
{
    static const int8_t s_aTurn[4] = {0, 1, 3, 2};
    UTILBOX rt = char_GetRect(pChar);
    int nX = pChar->nX;
    int nY = pChar->nY;
    int i;

    for (i = 0; i < 4; i++) {
        int nTry = CHAR_TurnDirection(nDirection, s_aTurn[i]);
        UTILBOX rtFind;
        int nTX = nX;
        int nTY = nY;
        int nFoundX;
        int nFoundY;

        rtFind.nX1 = (int16_t)(nX - nMax);
        rtFind.nX2 = (int16_t)(nX + nMax);
        rtFind.nY1 = (int16_t)(nY - nMax);
        rtFind.nY2 = (int16_t)(nY + nMax);
        switch (nTry) {
        case DIR_DOWN:
            nTY = rt.nY2 + nMin;
            rtFind.nY1 = (int16_t)(rt.nY2 - 8);
            rtFind.nY2 = (int16_t)(nTY + nMax);
            break;
        case DIR_LEFT:
            nTX = rt.nX1 - nMin;
            rtFind.nX1 = (int16_t)(nTX - nMax);
            rtFind.nX2 = (int16_t)(rt.nX1 - 8);
            break;
        case DIR_UP:
            nTY = rt.nY1 - nMin;
            rtFind.nY1 = (int16_t)(nTY - nMax);
            rtFind.nY2 = (int16_t)(rt.nY1 - 8);
            break;
        default:
            nTX = rt.nX2 + nMin;
            rtFind.nX1 = (int16_t)(rt.nX2 - 8);
            rtFind.nX2 = (int16_t)(nTX + nMax);
            break;
        }
        if (CHAR_FindValidLocationEx(pTarget, CHAR_TurnDirection(nTry, 2), nTX, nTY, &rtFind, &nFoundX,
                                     &nFoundY) &&
            CHAR_SearchSimplePath(pChar, nX, nY, nFoundX, nFoundY)) {
            *pnX = nFoundX;
            *pnY = nFoundY;
            return 1;
        }
    }
    return 0;
}

/* 0x0019cc7c size 732 : beside pTarget where pChar can walk to: behind its back
 * first, in front of it last */
int CHAR_FindCharacterBackLocation(CHAR *pChar, CHAR *pTarget, int *pnX, int *pnY)
{
    static const int8_t s_aTurn[4] = {2, 3, 1, 0};
    int nX = pTarget->nX;
    int nY = pTarget->nY;
    UTILBOX rtChar;
    UTILBOX rtTarget = char_GetRect(pTarget);
    int i;

    CHAR_GetAreaRect(pChar, nX, nY, &rtChar);
    for (i = 0; i < 4; i++) {
        int nTry = CHAR_TurnDirection(pTarget->nDirection, s_aTurn[i]);
        UTILBOX rtFind = rtTarget;
        int nTX = nX;
        int nTY = nY;
        int nFoundX;
        int nFoundY;

        switch (nTry) {
        case DIR_DOWN:
            nTY = nY - rtChar.nY1 + rtTarget.nY2 + 8;
            rtFind.nY1 = (int16_t)(rtTarget.nY2 - 8);
            rtFind.nY2 = (int16_t)nTY;
            break;
        case DIR_LEFT:
            nTX = rtTarget.nX1 - nX + rtChar.nX1 - 8;
            rtFind.nX1 = (int16_t)nTX;
            rtFind.nX2 = (int16_t)(rtTarget.nX1 - 8);
            break;
        case DIR_UP:
            nTY = rtTarget.nY1 - 8 + nY - rtChar.nY2;
            rtFind.nY1 = (int16_t)nTY;
            rtFind.nY2 = (int16_t)(rtTarget.nY1 - 8);
            break;
        default:
            nTX = rtTarget.nX2 - nX + rtChar.nX2 + 8;
            rtFind.nX1 = (int16_t)(rtTarget.nX2 - 8);
            rtFind.nX2 = (int16_t)nTX;
            break;
        }
        /* asks for the room of pTarget, not of pChar, as the original does */
        if (CHAR_FindValidLocationEx(pTarget, CHAR_TurnDirection(nTry, 2), nTX, nTY, &rtFind, &nFoundX,
                                     &nFoundY) &&
            CHAR_SearchSimplePath(pChar, pChar->nX, pChar->nY, nFoundX, nFoundY)) {
            *pnX = nFoundX;
            *pnY = nFoundY;
            return 1;
        }
    }
    return 0;
}

/* 0x0019ddf4 size 1164 : steps out of pTarget; bFar walks the two steps */
void CHAR_AppearFromCharacter(CHAR *pChar, CHAR *pTarget, int nDirection, int bFar)
{
    int i;

    if (pChar == NULL || pTarget == NULL) {
        return;
    }
    pChar->nX = pTarget->nX;
    pChar->nY = pTarget->nY;
    for (i = 0; i < 4; i++) {
        int nTry = CHAR_TurnDirection(nDirection, i);
        int nX;
        int nY;

        UTIL_GetCoordFromDirection(pTarget->nX, pTarget->nY, nTry, 16, &nX, &nY);
        if (CHAR_SearchPathAsLocationEx(pChar, nX, nY, 0, 0)) {
            CHAR_SetDirection(pChar, nTry);
            if (!bFar) {
                pChar->nX = (int16_t)nX;
                pChar->nY = (int16_t)nY;
            }
            CHAR_SetActionID(pChar, bFar ? ACT_WALK : ACT_STAND, NULL);
            return;
        }
    }
    CHAR_SetDirection(pChar, nDirection);
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
}

/* 0x001988f8 size 464 : two steps away from pChar */
void CHAR_Knockback(CHAR *pChar, CHAR *pTarget)
{
    if (pChar == NULL || pTarget == NULL) {
        return;
    }
    if (!CHAR_IsNoMove(pTarget)) {
        int dx = MATH_Sign((pTarget->nX >> 3) - (pChar->nX >> 3));
        int dy = MATH_Sign((pTarget->nY >> 3) - (pChar->nY >> 3));
        int nX;
        int nY;

        if (dx == 0 && dy == 0) {
            UTIL_GetCoordFromDirection(0, 0, pChar->nDirection, 2, &dx, &dy);
        } else if (dx == 0 || dy == 0) {
            dx *= 2;
            dy *= 2;
        }
        nX = ((pTarget->nX >> 3) + dx) * 8;
        nY = ((pTarget->nY >> 3) + dy) * 8;
        if (CHAR_CanLocate(pTarget, nX, nY)) {
            pTarget->nX = (int16_t)nX;
            pTarget->nY = (int16_t)nY;
        }
    }
    CHAR_SetActionID(pTarget, ACT_STAND, pTarget->pTarget);
}

/* ---- the NPC to talk to --------------------------------------------------------------------------- */

/* 0x0019f044 size 628 : PLAYER_pNearNPC is the nearest one at most 4 steps from
 * the player; of two equally near ones, the one the player faces */
void CHAR_CheckActivePlayerNear(CHAR *pChar)
{
    CHAR *pNear = PLAYER_pNearNPC;
    CHAR *pPlayer = PLAYER_pActivePlayer;
    int nDistance;

    if (pChar == NULL || pPlayer == NULL || pChar->nType != CHAR_TYPE_NPC ||
        pChar->nTeam != CHAR_TEAM_NEUTRAL) {
        if (pNear == pChar) {
            PLAYER_pNearNPC = NULL;
        }
        return;
    }
    if (NPCINFOBASE_GET(pChar->nID)->nFlags & 0x20) {
        return;
    }
    nDistance = CHAR_GetDistance(pChar, pPlayer);
    if (nDistance > 6) {
        if (pNear == pChar) {
            PLAYER_pNearNPC = NULL;
        }
        return;
    }
    if (pNear != NULL) {
        int nNearDistance = CHAR_GetDistance(pNear, pPlayer);

        if (nNearDistance < nDistance) {
            return;
        }
        if (nNearDistance == nDistance) {
            int nDirection = CHAR_GetDirectionForCharacter(pPlayer, pChar);

            if (CHAR_GetDirectionForCharacter(pPlayer, pNear) == nDirection ||
                nDirection != pPlayer->nDirection) {
                return;
            }
        }
    }
    if (pNear != pChar && GAMESTATE_nState != 1 && !(NPCINFOBASE_GET(pChar->nID)->nFlags & 1)) {
        if (t_barricadecheck && !t_barricadesaveinfo && PLAYER_pMainPlayer->nLevel < 5) {
            tutorialdraw = 1;
            if (tutorialstate != 13) {
                Tutorialaddstate(tutorialstate);
                TutorialDelstate(13);
                tutorialstate = 13;
            }
        }
        INSTANTMSGSYSTEM_Add(4, CHAR_GetName(pChar), 0, 0, 0, 20, 0, NULL);
    }
    PLAYER_pNearNPC = pChar;
}
