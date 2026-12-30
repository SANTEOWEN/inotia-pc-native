/* path.c - PATH: the steps of a walk (pool and lists) and the test the A*
 * search uses. */
#include "game/char/astar.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/sys/math.h"

PATH   *PATHPOOL_pPool;
PATH   *PATHPOOL_pListPool;
CHAR   *PATH_pExceptChar;
CHAR   *PATH_pExceptTarget;
uint8_t PATH_bIgnoreCharacter;
uint8_t PATH_bIgnoreParty; /* PORT: the others of the party do not block */

/* 0x0018d35c size 572 : 30 steps around the walker at most; a step may not
 * bring the walker further into another character */
int PATH_IsValid(int nX, int nY, int nTX, int nTY)
{
    int nCX = PATH_pExceptChar->nX >> 3;
    int nCY = PATH_pExceptChar->nY >> 3;
    UTILBOX rtFrom, rtTo;

    if (nTX < MATH_Max(1, nCX - 30) || nTX > MATH_Min(MAP_nW * 2, nCX + 30) ||
        nTY < MATH_Max(1, nCY - 30) || nTY > MATH_Min(MAP_nH * 2, nCY + 30)) {
        return 0;
    }
    if (MAP_IsBlockingByPixel(nTX * 8, nTY * 8)) {
        return 0;
    }
    if (PATH_bIgnoreCharacter) {
        return 1;
    }
    CHAR_GetAreaRect(PATH_pExceptChar, nX * 8, nY * 8, &rtFrom);
    CHAR_GetAreaRect(PATH_pExceptChar, nTX * 8, nTY * 8, &rtTo);
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];
        UTILBOX rtChar;

        if (pChar->nState != CHAR_STATE_NORMAL || pChar == PATH_pExceptChar ||
            pChar == PATH_pExceptTarget) {
            continue;
        }
        if (pChar->nType == CHAR_TYPE_NPC && (NPCINFOBASE_GET(pChar->nID)->nFlags & 0x80) != 0) {
            continue;
        }
        if (PATH_bIgnoreParty && CHAR_IsSameParty(PATH_pExceptChar, pChar)) {
            continue;
        }
        CHAR_GetAreaRect(pChar, pChar->nX, pChar->nY, &rtChar);
        if (UTIL_GetIntersectionArea(&rtFrom, &rtChar) < UTIL_GetIntersectionArea(&rtTo, &rtChar)) {
            return 0;
        }
    }
    return 1;
}

/* 0x0018d6cc size 48 : the row of pTo in both places, as in the original */
int PATH_GetCost(const ASNODE *pFrom, const ASNODE *pTo)
{
    return PATH_IsValid(pFrom->nX, pTo->nY, pTo->nX, pTo->nY) ? 1 : 3;
}

/* 0x001d5a50 size 8 */
void PATH_Destroy(PATH *pPath)
{
    pPath->pNext = NULL;
}

/* 0x001d5a58 size 8 */
void PATH_Initialize(PATH *pPath)
{
    pPath->pNext = NULL;
}

/* 0x001d5a60 size 20 */
void PATHLIST_AddHead(PATH **ppList, PATH *pPath)
{
    if (pPath != NULL) {
        pPath->pNext = *ppList;
        *ppList = pPath;
    }
}

/* 0x001d5a74 size 28 */
PATH *PATHLIST_PopHead(PATH **ppList)
{
    PATH *pPath = *ppList;

    if (pPath != NULL) {
        *ppList = pPath->pNext;
        pPath->pNext = NULL;
    }
    return pPath;
}

/* 0x001d5a90 size 68 */
void PATHPOOL_Initialize(void)
{
    PATHPOOL_pListPool = NULL;
    for (int i = 0; i < PATHPOOL_COUNT; i++) {
        PATHPOOL_Free(&PATHPOOL_pPool[i]);
    }
}

/* 0x001d5ad4 size 92 */
void PATHPOOL_Create(void)
{
    PATHPOOL_pPool = MEM_Malloc(PATHPOOL_COUNT * sizeof(PATH));
    if (PATHPOOL_pPool != NULL) {
        PATHPOOL_Initialize();
    }
}

/* 0x001d5b30 size 100 */
void PATHPOOL_Destroy(void)
{
    if (PATHPOOL_pPool != NULL) {
        MEM_Free(PATHPOOL_pPool);
        PATHPOOL_pPool = NULL;
    }
    PATHPOOL_pListPool = NULL;
}

/* 0x001d5b94 size 32 */
PATH *PATHPOOL_Allocate(void)
{
    return PATHLIST_PopHead(&PATHPOOL_pListPool);
}

/* 0x001d5bb4 size 24 */
void PATHPOOL_Free(PATH *pPath)
{
    PATHLIST_AddHead(&PATHPOOL_pListPool, pPath);
}

/* 0x001d5bcc size 68 */
void PATHPOOL_FreeAll(void)
{
    PATHPOOL_Initialize();
}

/* 0x001d5c10 size 44 */
void PATHPOOL_FreeList(PATH *pList)
{
    while (pList != NULL) {
        PATH *pNext = pList->pNext;

        PATHPOOL_Free(pList);
        pList = pNext;
    }
}
