/* charloc.c - CHARLOCSYSTEM (characters that events have moved) and
 * NAMEHIDESYSTEM (characters whose name is still hidden). */
#include "game/char/charsystem.h"

#include "game/char/char_extern.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/data/tables.h"

CHARLOC  *CHARLOCSYSTEM_pPool;
int16_t   CHARLOCSYSTEM_nCount;
NAMEHIDE *NAMEHIDESYSTEM_pPool;
uint8_t   NAMEHIDESYSTEM_nCount;

/* 0x001a4724 size 20 */
void CHARLOC_Initialize(CHARLOC *pLoc)
{
    if (pLoc != NULL) {
        pLoc->nType = 0;
        pLoc->nID = 0;
        pLoc->nMapID = 0;
        pLoc->nX = 0;
        pLoc->nY = 0;
    }
}

/* 0x001a4738 size 44 */
void CHARLOC_Copy(const CHARLOC *pFrom, CHARLOC *pTo)
{
    if (pFrom != NULL && pTo != NULL) {
        *pTo = *pFrom;
    }
}

/* 0x001a4764 size 76 */
void CHARLOCSYSTEM_Initialize(void)
{
    for (int i = 0; i < CHARLOCSYSTEM_POOL_SIZE; i++) {
        CHARLOC_Initialize(&CHARLOCSYSTEM_pPool[i]);
    }
    CHARLOCSYSTEM_nCount = 0;
}

/* 0x001a47b0 size 112 */
void CHARLOCSYSTEM_Create(void)
{
    CHARLOCSYSTEM_nCount = 0;
    CHARLOCSYSTEM_pPool = MEM_Malloc(CHARLOCSYSTEM_POOL_SIZE * sizeof(CHARLOC));
    if (CHARLOCSYSTEM_pPool != NULL) {
        CHARLOCSYSTEM_Initialize();
    }
}

/* 0x001a4820 size 60 */
void CHARLOCSYSTEM_Destroy(void)
{
    CHARLOCSYSTEM_nCount = 0;
    if (CHARLOCSYSTEM_pPool != NULL) {
        MEM_Free(CHARLOCSYSTEM_pPool);
        CHARLOCSYSTEM_pPool = NULL;
    }
}

/* 0x001a485c size 24 */
int CHARLOCSYSTEM_AllocateSlot(void)
{
    return CHARLOCSYSTEM_nCount < CHARLOCSYSTEM_POOL_SIZE ? CHARLOCSYSTEM_nCount : -1;
}

/* 0x001a4874 size 64 */
void CHARLOCSYSTEM_CopySlot(int nFrom, int nTo)
{
    if (CHARLOCSYSTEM_pPool != NULL) {
        CHARLOC_Copy(&CHARLOCSYSTEM_pPool[nFrom], &CHARLOCSYSTEM_pPool[nTo]);
    }
}

/* 0x001a48b4 size 176 */
int CHARLOCSYSTEM_RemoveSlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= CHARLOCSYSTEM_nCount) {
        return 0;
    }
    if (CHARLOCSYSTEM_nCount > 1) {
        CHARLOCSYSTEM_CopySlot(CHARLOCSYSTEM_nCount - 1, nSlot);
    }
    CHARLOC_Initialize(&CHARLOCSYSTEM_pPool[CHARLOCSYSTEM_nCount - 1]);
    CHARLOCSYSTEM_nCount--;
    return 1;
}

/* 0x001a4964 size 100 */
int CHARLOCSYSTEM_Find(int nType, int nID)
{
    for (int i = 0; i < CHARLOCSYSTEM_nCount; i++) {
        if (CHARLOCSYSTEM_pPool[i].nType == nType && CHARLOCSYSTEM_pPool[i].nID == nID) {
            return i;
        }
    }
    return -1;
}

/* 0x001a49c8 size 168 */
int CHARLOCSYSTEM_Add(int nType, int nID, int nMapID, int nX, int nY, int nDirection)
{
    int nSlot = CHARLOCSYSTEM_Find(nType, nID);
    CHARLOC *pLoc;

    if (nSlot < 0) {
        nSlot = CHARLOCSYSTEM_AllocateSlot();
        if (nSlot < 0) {
            return 0;
        }
        CHARLOCSYSTEM_nCount++;
    }
    pLoc = &CHARLOCSYSTEM_pPool[nSlot];
    pLoc->nType = (uint8_t)nType;
    pLoc->nID = (uint16_t)nID;
    pLoc->nMapID = (uint16_t)nMapID;
    pLoc->nX = (uint8_t)nX;
    pLoc->nY = (uint8_t)nY;
    pLoc->nDirection = (uint8_t)nDirection;
    return 1;
}

/* 0x001a4a70 size 700 : monsters come through the generator (GENSYSTEM), but
 * for those of MONDATABASE nFlags 2 and 3 */
void CHARLOCSYSTEM_Load(void)
{
    if (EVTSYSTEM_GetEventState(0x18b) == 1) {
        CHARLOCSYSTEM_RemoveSlot(CHARLOCSYSTEM_Find(CHAR_TYPE_NPC, 0x3c));
    }
    for (int i = 0; i < CHARLOCSYSTEM_nCount; i++) {
        const CHARLOC *pLoc = &CHARLOCSYSTEM_pPool[i];
        CHAR *pChar;

        if (pLoc->nMapID != MAP_nID) {
            continue;
        }
        if (pLoc->nType == CHAR_TYPE_MONSTER) {
            const MONDATABASE_Record *pData = MONDATABASE_GET(pLoc->nID);

            if (pData->nFlags != 3 && pData->nFlags != 2) {
                GENSYSTEM_Add(0, pLoc->nID, pLoc->nX, pLoc->nY, pData->nGenID);
                continue;
            }
        }
        pChar = EVTSYSTEM_FindCharacter(pLoc->nType, pLoc->nID);
        if (pChar == NULL) {
            continue;
        }
        pChar->nX = (int16_t)(pLoc->nX * 16 + 8);
        pChar->nY = (int16_t)(pLoc->nY * 16 + 8);
        CHAR_SetDirection(pChar, DIR_DOWN);
        /* the direction goes to the action; harmless, 0 to 3 are the stand and
         * walk actions */
        CHAR_SetActionID(pChar, pLoc->nDirection, NULL);
        CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
        if (pLoc->nType == CHAR_TYPE_PLAYER) {
            pChar->nTeam = CHAR_TEAM_PARTY;
        } else if (pLoc->nType == CHAR_TYPE_MONSTER) {
            pChar->nTeam = pLoc->nID >= 0xee && pLoc->nID < 0xf2 ? CHAR_TEAM_PARTY : CHAR_TEAM_ENEMY;
        } else {
            pChar->nTeam = CHAR_TEAM_NEUTRAL;
        }
    }
}

/* 0x001d0804 size 12 */
void NAMEHIDE_Initialize(NAMEHIDE *pHide)
{
    if (pHide != NULL) {
        pHide->nType = 0;
        pHide->nID = 0;
    }
}

/* 0x001d0810 size 20 */
void NAMEHIDE_Copy(const NAMEHIDE *pFrom, NAMEHIDE *pTo)
{
    if (pFrom != NULL && pTo != NULL) {
        *pTo = *pFrom;
    }
}

/* 0x001d0824 size 40 */
void NAMEHIDESYSTEM_Initialize(void)
{
    for (int i = 0; i < NAMEHIDESYSTEM_POOL_SIZE; i++) {
        NAMEHIDE_Initialize(&NAMEHIDESYSTEM_pPool[i]);
    }
    NAMEHIDESYSTEM_nCount = 0;
}

/* 0x001d084c size 60 */
void NAMEHIDESYSTEM_Create(void)
{
    NAMEHIDESYSTEM_pPool = MEM_Malloc(NAMEHIDESYSTEM_POOL_SIZE * sizeof(NAMEHIDE));
    if (NAMEHIDESYSTEM_pPool != NULL) {
        NAMEHIDESYSTEM_Initialize();
    }
}

/* 0x001d0888 size 60 */
void NAMEHIDESYSTEM_Destroy(void)
{
    if (NAMEHIDESYSTEM_pPool != NULL) {
        MEM_Free(NAMEHIDESYSTEM_pPool);
        NAMEHIDESYSTEM_pPool = NULL;
    }
    NAMEHIDESYSTEM_nCount = 0;
}

/* 0x001d08c4 size 24 */
int NAMEHIDESYSTEM_AllocateSlot(void)
{
    return NAMEHIDESYSTEM_nCount < NAMEHIDESYSTEM_POOL_SIZE ? NAMEHIDESYSTEM_nCount : -1;
}

/* 0x001d08dc size 28 */
void NAMEHIDESYSTEM_CopySlot(int nFrom, int nTo)
{
    if (NAMEHIDESYSTEM_pPool != NULL) {
        NAMEHIDE_Copy(&NAMEHIDESYSTEM_pPool[nFrom], &NAMEHIDESYSTEM_pPool[nTo]);
    }
}

/* 0x001d08f8 size 96 */
int NAMEHIDESYSTEM_RemoveSlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= NAMEHIDESYSTEM_nCount) {
        return 0;
    }
    if (NAMEHIDESYSTEM_nCount > 1) {
        NAMEHIDESYSTEM_CopySlot(NAMEHIDESYSTEM_nCount - 1, nSlot);
    }
    NAMEHIDE_Initialize(&NAMEHIDESYSTEM_pPool[NAMEHIDESYSTEM_nCount - 1]);
    NAMEHIDESYSTEM_nCount--;
    return 1;
}

/* 0x001d0958 size 96 */
int NAMEHIDESYSTEM_Find(int nType, int nID)
{
    for (int i = 0; i < NAMEHIDESYSTEM_nCount; i++) {
        if (NAMEHIDESYSTEM_pPool[i].nType == nType && NAMEHIDESYSTEM_pPool[i].nID == nID) {
            return i;
        }
    }
    return -1;
}

/* 0x001d09b8 size 140 */
int NAMEHIDESYSTEM_Add(int nType, int nID)
{
    int nSlot = NAMEHIDESYSTEM_Find(nType, nID);

    if (nSlot < 0) {
        nSlot = NAMEHIDESYSTEM_AllocateSlot();
        if (nSlot < 0) {
            return 0;
        }
        NAMEHIDESYSTEM_nCount++;
    }
    NAMEHIDESYSTEM_pPool[nSlot].nType = (uint16_t)nType;
    NAMEHIDESYSTEM_pPool[nSlot].nID = (uint16_t)nID;
    return 1;
}
