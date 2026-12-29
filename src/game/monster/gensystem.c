/* gensystem.c - see gensystem.h. */
#include "game/monster/gensystem.h"
#include "game/event/quest.h"

#include <stddef.h>
#include <string.h>

#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/state/clet.h"
#include "game/sys/math.h"

GENSLOT *GENSYSTEM_pData;
int      GENSYSTEM_nCount;
int64_t  GENSYSTEM_nCheckTime;

/* MAPINFOBASE nFlags read here: rarer guests on some maps (names invented) */
#define MAPINFO_FLAG_GUEST_1 0x04 /* MONDATABASE row 1 instead of 2, everybody back 20 % sooner */
#define MAPINFO_FLAG_GUEST_0 0x08 /* MONDATABASE row 0 */

#define WALL_RADIUS 8 /* cells, gensystem_LeaveWall */

#define QUEST_STATE_GEN 1 /* QUESTSYSTEM_pState: in progress */

/* 0x001b2f90 size 36. PORT: the original leaves the memory as it is until
 * GENSYSTEM_Initialize. */
void GENSYSTEM_Create(void)
{
    GENSYSTEM_pData = MEM_Malloc(GENSYSTEM_POOL_SIZE * sizeof(GENSLOT));
    if (GENSYSTEM_pData != NULL) {
        memset(GENSYSTEM_pData, 0, GENSYSTEM_POOL_SIZE * sizeof(GENSLOT));
    }
}

/* 0x001b2fb4 size 48 */
void GENSYSTEM_Destroy(void)
{
    if (GENSYSTEM_pData != NULL) {
        MEM_Free(GENSYSTEM_pData);
        GENSYSTEM_pData = NULL;
    }
}

/* Empties a place and marks it as free (inlined everywhere, name invented) */
static void gensystem_ClearSlot(GENSLOT *pSlot)
{
    pSlot->nInterval = 0;
    pSlot->nWait = 0;
    pSlot->pObject = NULL;
    pSlot->nFlags &= (uint8_t)~(GENSLOT_FLAG_USED | GENSLOT_FLAG_OUT);
}

/* 0x001b2fe4 size 92 */
GENSLOT *GENSYSTEM_Allocate(void)
{
    for (int i = 0; i < GENSYSTEM_POOL_SIZE; i++) {
        GENSLOT *pSlot = &GENSYSTEM_pData[i];

        if (!(pSlot->nFlags & GENSLOT_FLAG_USED)) {
            gensystem_ClearSlot(pSlot);
            pSlot->nFlags |= GENSLOT_FLAG_USED;
            GENSYSTEM_nCount++;
            return pSlot;
        }
    }
    return NULL;
}

/* 0x001b3040 size 32 */
GENSLOT *GENSYSTEM_GetSlot(int nIndex)
{
    return (unsigned)nIndex < GENSYSTEM_POOL_SIZE ? &GENSYSTEM_pData[nIndex] : NULL;
}

/* 0x001b3060 size 48 */
void GENSYSTEM_Free(GENSLOT *pSlot)
{
    gensystem_ClearSlot(pSlot);
    if (GENSYSTEM_nCount > 0) {
        GENSYSTEM_nCount--;
    }
}

/* 0x001b3090 size 80 */
void GENSYSTEM_Initialize(void)
{
    GENSYSTEM_nCount = 0;
    GENSYSTEM_nCheckTime = 0;
    if (GENSYSTEM_pData == NULL) { /* PORT: check, for tests that load a map without GENSYSTEM_Create */
        return;
    }
    for (int i = 0; i < GENSYSTEM_POOL_SIZE; i++) {
        gensystem_ClearSlot(&GENSYSTEM_pData[i]);
    }
}

/* Now and then somebody else comes in place of an ordinary monster (part of
 * the next function, name invented). */
static int gensystem_ChooseMonster(int nMonster)
{
    const MAPINFOBASE_Record *pInfo = MAPINFOBASE_GET(MAP_nID);
    int nDice;

    if (MAP_IsNoSave(MAP_nID) || MONDATABASE_GET(nMonster)->nFlags != 0 ||
        CHARLOCSYSTEM_Find(CHAR_TYPE_MONSTER, nMonster) >= 0) {
        return nMonster;
    }
    nDice = MATH_GetRandom(0, 99);
    if (pInfo->nFlags & MAPINFO_FLAG_GUEST_0) {
        if (nDice < 5) {
            return 0;
        }
    } else if (pInfo->nFlags & MAPINFO_FLAG_GUEST_1) {
        if (nDice < 5) {
            return 1;
        }
    } else {
        return nDice < 5 ? 2 : nMonster;
    }
    if (nDice < 7) {
        return 2;
    }
    return nDice < 17 && pInfo->nGenMonster >= 0 ? pInfo->nGenMonster : nMonster;
}

/* As many strong monsters as may be are on the map already (part of the next function) */
static int gensystem_IsStrongOut(void)
{
    int nCount = 0;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_FREE && pChar->nType == CHAR_TYPE_MONSTER &&
            (pChar->nTownFlags & CHAR_TOWNFLAG_HARD)) {
            nCount++;
        }
    }
    return nCount >= MASTERMODE_GetStrongLimit();
}

/* 0x001b30e0 size 700 : 2 in 100 ordinary monsters are a few levels stronger,
 * but only one on the map at a time.
 * PORT: more of both in Master Mode */
CHAR *GENSYSTEM_ProduceMonster(const GENSLOT *pSlot)
{
    int nMonster;
    CHAR *pChar;

    if (pSlot == NULL || (pSlot->nFlags & GENSLOT_FLAG_TYPE) != GENSLOT_TYPE_MONSTER) {
        return NULL;
    }
    nMonster = gensystem_ChooseMonster(pSlot->nID);
    pChar = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nMonster);
    if (nMonster != pSlot->nID || pChar == NULL || MONDATABASE_GET(nMonster)->nFlags != 0 ||
        MATH_GetRandom(0, 99) >= MASTERMODE_GetStrongChance()) {
        return pChar;
    }
    if (!gensystem_IsStrongOut() && pChar->nLevel > 2) {
        CHAR_SetLevel(pChar, MATH_GetRandom(2, 3) + pChar->nLevel);
        pChar->nTownFlags |= CHAR_TOWNFLAG_HARD;
        CHAR_UpdateAttr(pChar, CHAR_ATTR_MAX_HP);
        CHAR_UpdateAttr(pChar, CHAR_ATTR_DAMAGE);
        CHAR_UpdateAttr(pChar, CHAR_ATTR_MAGIC_DAMAGE);
    }
    pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    return pChar;
}

/* PORT: some places of the original maps are inside a wall (maps 92 and 205), and who appears
 * there can never move: the nearest free cell then */
static void gensystem_LeaveWall(int *pnCX, int *pnCY)
{
    if (!MAP_IsBlocking(*pnCX, *pnCY)) {
        return;
    }
    for (int nRadius = 1; nRadius <= WALL_RADIUS; nRadius++) {
        for (int y = *pnCY - nRadius; y <= *pnCY + nRadius; y++) {
            for (int x = *pnCX - nRadius; x <= *pnCX + nRadius; x++) {
                if (x > 0 && y > 0 && x < MAP_nW - 1 && y < MAP_nH - 1 && !MAP_IsBlocking(x, y)) {
                    *pnCX = x;
                    *pnCY = y;
                    return;
                }
            }
        }
    }
}

/* Puts a monster in a cell, where it fades in (inlined, name invented) */
static void gensystem_PlaceMonster(CHAR *pChar, int nCX, int nCY)
{
    if (!CHAR_IsFixed(pChar)) {
        gensystem_LeaveWall(&nCX, &nCY);
    }
    pChar->nX = (int16_t)(nCX << 4 | 8);
    pChar->nY = (int16_t)(nCY << 4 | 8);
    pChar->nEventState = 1;
    CHAR_SetSituation(pChar, CHAR_STATE_FADE_IN);
}

/* What a quest asks for (part of the next function, name invented) */
static void *gensystem_ProduceQuest(const GENSLOT *pSlot)
{
    const QUESTGENBASE_Record *pGen = QUESTGENBASE_GET(pSlot->nID);

    if (QUESTSYSTEM_pState == NULL || QUESTSYSTEM_pState[pGen->nQuestID] != QUEST_STATE_GEN) { /* PORT: first check */
        return NULL;
    }
    if ((pSlot->nFlags & GENSLOT_FLAG_TYPE) == GENSLOT_TYPE_QUEST_ITEM) {
        ITEM *pItem = ITEMSYSTEM_CreateItem(pGen->nItemID);

        if (pItem != NULL) {
            MAPITEMSYSTEM_Add(pItem, pGen->nX << 4 | 8, pGen->nY << 4 | 8);
        }
        return pItem;
    } else {
        CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, pGen->nItemID);

        if (pChar != NULL) {
            gensystem_PlaceMonster(pChar, pGen->nX, pGen->nY);
        }
        return pChar;
    }
}

/* 0x001b339c size 576 : runs every GENSYSTEM_CHECK_GAP frames. Original bug:
 * looks only at the first GENSYSTEM_nCount places, so once a place that is
 * used only once has been freed, the last ones are not looked at. */
void GENSYSTEM_Process(void)
{
    for (int i = 0; i < GENSYSTEM_nCount; i++) {
        GENSLOT *pSlot = GENSYSTEM_GetSlot(i);
        void *pObject = NULL;
        int nWait;

        if (pSlot == NULL || /* PORT: check */
            (pSlot->nFlags & (GENSLOT_FLAG_USED | GENSLOT_FLAG_OUT)) != GENSLOT_FLAG_USED) {
            continue;
        }
        nWait = (int)pSlot->nWait;
        if (nWait > 0) {
            nWait -= GENSYSTEM_CHECK_GAP;
        }
        if (nWait <= 0) {
            switch (pSlot->nFlags & GENSLOT_FLAG_TYPE) {
            case GENSLOT_TYPE_QUEST_MONSTER:
            case GENSLOT_TYPE_QUEST_ITEM:
                pObject = gensystem_ProduceQuest(pSlot);
                break;
            case GENSLOT_TYPE_MONSTER: {
                CHAR *pChar = GENSYSTEM_ProduceMonster(pSlot);

                if (pChar == NULL) {
                    break;
                }
                pChar->nGenSlot = (int16_t)i;
                gensystem_PlaceMonster(pChar, pSlot->nX, pSlot->nY);
                if (MONDATABASE_GET(pChar->nID)->nFlags == 0) {
                    pObject = pChar;
                } else { /* bosses do not come back */
                    pSlot->nFlags &= (uint8_t)~GENSLOT_FLAG_USED;
                }
                break;
            }
            default:
                break;
            }
        }
        pSlot->nWait = nWait;
        if (pObject != NULL) {
            pSlot->pObject = pObject;
            pSlot->nFlags |= GENSLOT_FLAG_OUT;
        }
    }
}

/* 0x001b35dc size 348 */
int GENSYSTEM_Add(int nType, int nID, int x, int y, int nInterval)
{
    GENSLOT *pSlot = NULL;

    if (GENSYSTEM_pData == NULL) { /* PORT: check, as in GENSYSTEM_Initialize */
        return 0;
    }
    for (int i = 0; i < GENSYSTEM_POOL_SIZE && pSlot == NULL; i++) {
        if (!(GENSYSTEM_pData[i].nFlags & GENSLOT_FLAG_USED)) {
            pSlot = &GENSYSTEM_pData[i];
        }
    }
    if (pSlot == NULL) {
        return 0;
    }
    pSlot->nFlags = (uint8_t)nType;
    pSlot->nID = (uint16_t)nID;
    pSlot->nX = (uint8_t)x;
    pSlot->nY = (uint8_t)y;
    pSlot->pObject = NULL;
    pSlot->nInterval = nInterval * 15 / 10;
    pSlot->nWait = 0;
    GENSYSTEM_nCount++;
    if (MAPINFOBASE_GET(MAP_nID)->nFlags & MAPINFO_FLAG_GUEST_1) {
        pSlot->nInterval = pSlot->nInterval * 80 / 100;
    }
    if (MAP_bInfiniteMap) { /* everybody comes only after a while */
        pSlot->nWait += pSlot->nInterval - GENSYSTEM_nCheckTime + g_nGlobalCoolTimeCount + MAP_nGenTime;
    }
    pSlot->nFlags |= GENSLOT_FLAG_USED;
    return 1;
}

/* 0x001b3738 size 220 */
void GENSYSTEM_Reset(int nType, void *pObject)
{
    for (int i = 0; i < GENSYSTEM_nCount; i++) {
        GENSLOT *pSlot = GENSYSTEM_GetSlot(i);
        int bItem;

        if (pSlot == NULL || /* PORT: check */
            !(pSlot->nFlags & GENSLOT_FLAG_USED) || !(pSlot->nFlags & GENSLOT_FLAG_OUT) ||
            pSlot->pObject != pObject) {
            continue;
        }
        bItem = (pSlot->nFlags & GENSLOT_FLAG_TYPE) == GENSLOT_TYPE_QUEST_ITEM;
        if ((pSlot->nFlags & GENSLOT_FLAG_TYPE) > GENSLOT_TYPE_QUEST_ITEM || nType != bItem) {
            continue;
        }
        if (pSlot->nInterval == 0) {
            GENSYSTEM_Free(pSlot);
        } else {
            pSlot->nFlags &= (uint8_t)~GENSLOT_FLAG_OUT;
            pSlot->nWait += pSlot->nInterval - GENSYSTEM_nCheckTime + g_nGlobalCoolTimeCount;
        }
        return;
    }
}
