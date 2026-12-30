/* inven.c - INVEN_*: the inventory, and the player's gold. */
#include <string.h>

#include "game/item/item.h"
#include "game/char/herolook.h"
#include "game/event/quest.h"
#include "game/item/item_extern.h"
#include "game/sys/achievements.h"
#include "game/sys/securevar.h"
#include "platform/cs/cs.h"

#define INVEN_MONEY_MAX INT64_C(0xffffffff)
#define QUESTEVENT_ITEM 0

ITEM   *INVEN_pBagSlot[INVEN_BAG_COUNT];               /* 0x2eb5f8 */
ITEM   *INVEN_pItem[INVEN_BAG_COUNT][INVEN_SLOT_COUNT]; /* 0x2eb628 */
int64_t INVEN_nMoney;
int     INVEN_nBagSlotSelected;

/* The bags an item may go into: the quest bag or all others (inline in the original) */
static int IsQuestItem(int nItemID)
{
    return (ITEMDATA_GetClass(ITEMDATABASE_GET(nItemID))->nFlags & ITEMCLASS_QUEST) != 0;
}

static int FirstBag(int bQuest)
{
    return bQuest ? INVEN_BAG_QUEST : 0;
}

static int EndBag(int bQuest)
{
    return bQuest ? INVEN_BAG_COUNT : INVEN_BAG_QUEST;
}

static int IsItemID(int nItemID)
{
    return nItemID >= 0 && nItemID < ITEMDATABASE_nRecordCount;
}

/* Does pItem have this id, NULL allowed? */
static int IsItem(const ITEM *pItem, int nItemID)
{
    return pItem != NULL && ITEM_GetID(pItem) == nItemID;
}

/* The stored amount must match its encrypted copy, or the game ends. */
static void CheckMoney(void)
{
    if (!SV_GoldGet(INVEN_nMoney))
        CS_knlExit(0);
}

/* 0x1b5438 size 88 */
void INVEN_Initialize(void)
{
    memset(INVEN_pBagSlot, 0, sizeof(INVEN_pBagSlot));
    memset(INVEN_pItem, 0, sizeof(INVEN_pItem));
    INVEN_nMoney = 0;
    SV_GoldSet(0);
    INVEN_nBagSlotSelected = 0;
}

/* ---- bags -------------------------------------------------------------------- */
/* 0x1b5490 size 48 */
int INVEN_GetBagSize(int nBag)
{
    if (nBag < 0 || nBag >= INVEN_BAG_COUNT || INVEN_pBagSlot[nBag] == NULL)
        return 0;
    return ITEM_GetBagSlotCount(INVEN_pBagSlot[nBag]);
}

/* 0x1b54c0 size 92 */
int INVEN_GetEmptyBagSlot(void)
{
    int nBag;

    for (nBag = 0; nBag < INVEN_BAG_QUEST; nBag++) {
        if (INVEN_pBagSlot[nBag] == NULL)
            return nBag;
    }
    return -1;
}

/* 0x1b551c size 140 */
int INVEN_IsEmptyBag(int nBag)
{
    int nSize = INVEN_GetBagSize(nBag);
    int nSlot;

    if (nSize == 0)
        return 0;
    for (nSlot = 0; nSlot < nSize; nSlot++) {
        if (INVEN_pItem[nBag][nSlot] != NULL)
            return 0;
    }
    return 1;
}

/* 0x1b55a8 size 216 */
int INVEN_IsHavingEmptySlot(int nCount, int bQuest)
{
    int nFound = 0;
    int nBag, nSlot;

    if (nCount < 1)
        return 1;
    for (nBag = FirstBag(bQuest); nBag < EndBag(bQuest); nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (INVEN_pItem[nBag][nSlot] == NULL && ++nFound >= nCount)
                return 1;
        }
    }
    return 0;
}

/* ---- finding slots ------------------------------------------------------------- */
/* 0x1b5680 size 568 */
int INVEN_FindItemSlot(const ITEM *pItem, uint8_t *pnSlot)
{
    int nBag, nSlot;

    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (INVEN_pItem[nBag][nSlot] == pItem) {
                *pnSlot = INVEN_SLOT(nBag, nSlot);
                return 1;
            }
        }
    }
    return 0;
}

/* 0x1b58b8 size 568: The first empty slot, unless some bag has a stack all of pItem fits on: then the
 * first such stack of the last bag that has one. */
int INVEN_FindSaveSlot(const ITEM *pItem, uint8_t *pnSlot)
{
    int bFound = 0;
    int nItemID, bQuest, nBag, nSlot;

    if (pItem == NULL)
        return 0;
    nItemID = ITEM_GetID(pItem);
    if (nItemID == ITEM_MONEY)
        return 1;
    bQuest = IsQuestItem(nItemID);
    for (nBag = FirstBag(bQuest); nBag < EndBag(bQuest); nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            const ITEM *pSlot = INVEN_pItem[nBag][nSlot];

            if (pSlot == NULL) {
                if (pnSlot != NULL && !bFound)
                    *pnSlot = INVEN_SLOT(nBag, nSlot);
                bFound = 1;
            } else if (IsItem(pSlot, nItemID) && ITEMDATABASE_IsStack(nItemID) &&
                       ITEM_GetCumulateCount(pSlot) + ITEM_GetCumulateCount(pItem) <= ITEM_STACK_MAX) {
                if (pnSlot != NULL)
                    *pnSlot = INVEN_SLOT(nBag, nSlot);
                bFound = 1;
                break;
            }
        }
    }
    return bFound;
}

/* 0x1b65d0 size 220 */
ITEM *INVEN_FindItem(int nItemID)
{
    int nBag, nSlot;

    if (!IsItemID(nItemID))
        return NULL;
    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (IsItem(INVEN_pItem[nBag][nSlot], nItemID))
                return INVEN_pItem[nBag][nSlot];
        }
    }
    return NULL;
}

/* 0x1b68e0 size 212 */
int INVEN_HaveItem(int nItemID)
{
    return INVEN_FindItem(nItemID) != NULL;
}

/* 0x1b64ac size 292 */
int INVEN_GetItemCount(int nItemID)
{
    int nCount = 0;
    int nBag, nSlot;

    if (!IsItemID(nItemID))
        return 0;
    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (IsItem(INVEN_pItem[nBag][nSlot], nItemID))
                nCount += ITEM_GetCumulateCount(INVEN_pItem[nBag][nSlot]);
        }
    }
    return nCount;
}

/* 0x1b6cdc size 420: ppList[nStart..nMax - 1] is cleared first. The original compares the number
 * found, not the index, with nMax: with nStart > 0 it can write past the list. */
int INVEN_MakeItemList(int nItemID, ITEM **ppList, int nStart, int nMax)
{
    int nCount = 0;
    int bQuest, nBag, nSlot, i;

    for (i = nStart; i < nMax; i++)
        ppList[i] = NULL;
    if (!IsItemID(nItemID))
        return 0;
    bQuest = IsQuestItem(nItemID);
    for (nBag = FirstBag(bQuest); nBag < EndBag(bQuest); nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (!IsItem(INVEN_pItem[nBag][nSlot], nItemID))
                continue;
            if (nStart + nCount >= nMax) /* PORT */
                return nCount;
            ppList[nStart + nCount++] = INVEN_pItem[nBag][nSlot];
        }
    }
    return nCount;
}

/* ---- gold ----------------------------------------------------------------------- */
/* 0x1b5d8c size 132 */
int INVEN_AddMoney(int64_t nMoney)
{
    CheckMoney();
    if (INVEN_nMoney > INVEN_MONEY_MAX - nMoney)
        return 0;
    INVEN_SetMoney(INVEN_nMoney + nMoney);
    return 1;
}

/* 0x1b66ac size 60 */
int64_t INVEN_GetMoney(void)
{
    CheckMoney();
    return INVEN_nMoney;
}

/* 0x1b66e8 size 72 */
void INVEN_SetMoney(int64_t nMoney)
{
    CheckMoney();
    INVEN_nMoney = nMoney;
    SV_GoldSet(nMoney);
    ACHIEVEMENTS_OnMoney(nMoney); /* PORT */
}

/* 0x1b6730 size 120 */
int INVEN_MinusMoney(int64_t nMoney)
{
    CheckMoney();
    if (INVEN_nMoney < nMoney)
        return 0;
    INVEN_SetMoney(INVEN_nMoney - nMoney);
    return 1;
}

/* ---- putting items in ------------------------------------------------------------- */
/* 0x1b5af0 size 352 */
ITEM *INVEN_SaveItemDirect(ITEM *pItem, int nBag, int nSlot)
{
    ITEM *pOld = INVEN_pItem[nBag][nSlot];

    if (pOld != NULL && IsItem(pItem, ITEM_GetID(pOld)) && ITEMDATABASE_IsStack(ITEM_GetID(pOld))) {
        int nOld = ITEM_GetCumulateCount(pOld);
        int nNew = ITEM_GetCumulateCount(pItem);

        if (nOld + nNew <= ITEM_STACK_MAX) {
            ITEM_SetCount(pOld, nOld + nNew);
            ITEMPOOL_Free(pItem);
        } else {
            ITEM_SetCount(pOld, ITEM_STACK_MAX);
            /* PORT: the original leaves 2 * nOld - ITEM_STACK_MAX, which can be more than there was */
            ITEM_SetCount(pItem, nOld + nNew - ITEM_STACK_MAX);
        }
        return pItem;
    }
    INVEN_pItem[nBag][nSlot] = pItem;
    return pOld;
}

/* 0x1b5c50 size 316: Gold is counted, and lost when it is too much; the ITEM stays the caller's. */
int INVEN_SaveItem(ITEM *pItem)
{
    int     nItemID, nCount;
    uint8_t nSlot;

    if (pItem == NULL)
        return 0;
    nItemID = ITEM_GetID(pItem);
    if (nItemID == ITEM_MONEY) {
        INVEN_AddMoney(pItem->nValue);
        return 1;
    }
    if (!INVEN_FindSaveSlot(pItem, &nSlot))
        return 0;
    nCount = ITEM_GetCumulateCount(pItem);
    ACHIEVEMENTS_OnItem(pItem); /* PORT */
    INVEN_SaveItemDirect(pItem, INVEN_SLOT_BAG(nSlot), INVEN_SLOT_POS(nSlot));
    PLAYER_UpdateShortcut(nItemID);
    if (!HEROLOOK_IsCollected(nItemID)) { /* PORT: for the wardrobe */
        HEROLOOK_Collect(nItemID);
        if (HEROLOOK_IsCollected(nItemID)) {
            ACHIEVEMENTS_OnLook();
        }
    }
    QUESTSYSTEM_OnEvent(QUESTEVENT_ITEM, nItemID, nCount);
    return 1;
}

/* 0x1b6c40 size 156 */
int INVEN_SaveItemOnEmpty(ITEM *pItem, int nBag)
{
    int nSize = INVEN_GetBagSize(nBag);
    int nSlot;

    for (nSlot = 0; nSlot < nSize; nSlot++) {
        if (INVEN_pItem[nBag][nSlot] == NULL) {
            INVEN_SaveItemDirect(pItem, nBag, nSlot);
            return 1;
        }
    }
    return 0;
}

/* 0x1b5e10 size 404: Is there room for nCount more on the stacks there are? */
int INVEN_CheckSaveInNotEmptySlot(int nItemID, int nCount)
{
    int bQuest, nBag, nSlot;

    if (nItemID == ITEM_MONEY)
        return 1;
    if (!IsItemID(nItemID) || nCount < 1 || !ITEMDATABASE_IsStack(nItemID))
        return 0;
    bQuest = IsQuestItem(nItemID);
    for (nBag = FirstBag(bQuest); nBag < EndBag(bQuest); nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            if (!IsItem(INVEN_pItem[nBag][nSlot], nItemID))
                continue;
            nCount -= ITEM_STACK_MAX - ITEM_GetCount(INVEN_pItem[nBag][nSlot]);
            if (nCount < 1)
                return 1;
        }
    }
    return 0;
}

/* 0x1b5fa4 size 180 */
int INVEN_CalculateEmptySlotCountForSave(int nItemID, int nCount)
{
    int nSlots, nRest;

    if (nItemID <= 0 || nCount < 1 || !IsItemID(nItemID))
        return 0;
    if (!ITEMDATABASE_IsStack(nItemID))
        return nCount;
    nSlots = nCount / ITEM_STACK_MAX;
    nRest = nCount % ITEM_STACK_MAX;
    if (nRest != 0 && !INVEN_CheckSaveInNotEmptySlot(nItemID, nRest))
        nSlots++;
    return nSlots;
}

/* 0x1b6058 size 348: All or nothing. When it fails the original also takes away the items that did
 * not fit: one stack or item more than it had put in, if the player has one. */
int INVEN_SaveItemData(int nItemID, int nCount)
{
    int nLeft = nCount;

    if (nItemID == ITEM_MONEY) {
        INVEN_AddMoney(nCount);
        return 1;
    }
    while (nLeft > 0) {
        ITEM *pItem = ITEMSYSTEM_CreateItem(nItemID);
        int   nSaved = 1;

        if (pItem == NULL)
            break;
        if (ITEMDATABASE_IsStack(nItemID)) {
            nSaved = nLeft < ITEM_STACK_MAX ? nLeft : ITEM_STACK_MAX;
            ITEM_SetCount(pItem, nSaved);
        }
        nLeft -= nSaved;
        if (!INVEN_SaveItem(pItem)) {
            ITEMPOOL_Free(pItem); /* PORT: the original loses it */
            break;
        }
        if (nLeft == 0)
            return 1;
    }
    if (nCount < 1)
        return 1;
    INVEN_RemoveItemData(nItemID, nCount - nLeft);
    return 0;
}

/* ---- taking items out ---------------------------------------------------------------- */
/* 0x1b6388 size 112 */
void INVEN_RemoveItemDirect(int nBag, int nSlot)
{
    ITEM *pItem = INVEN_pItem[nBag][nSlot];
    int   nItemID;

    if (pItem == NULL)
        return;
    nItemID = ITEM_GetID(pItem);
    ITEMPOOL_Free(pItem);
    INVEN_pItem[nBag][nSlot] = NULL;
    PLAYER_UpdateShortcut(nItemID);
}

/* 0x1b63f8 size 180 */
int INVEN_RemoveItem(ITEM *pItem)
{
    uint8_t nSlot;

    if (!INVEN_FindItemSlot(pItem, &nSlot))
        return 0;
    INVEN_RemoveItemDirect(INVEN_SLOT_BAG(nSlot), INVEN_SLOT_POS(nSlot));
    return 1;
}

/* 0x1b61b4 size 468 */
void INVEN_RemoveItemData(int nItemID, int nCount)
{
    int nRemoved = 0;
    int nBag, nSlot;

    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize; nSlot++) {
            ITEM *pItem = INVEN_pItem[nBag][nSlot];
            int   nHere;

            if (!IsItem(pItem, nItemID))
                continue;
            if (nCount == -1) {
                INVEN_RemoveItemDirect(nBag, nSlot);
                continue;
            }
            nHere = ITEM_GetCumulateCount(pItem);
            if (ITEMDATABASE_IsStack(nItemID) && nRemoved + nHere > nCount) {
                ITEM_SetCount(pItem, nRemoved + nHere - nCount);
                return;
            }
            INVEN_RemoveItemDirect(nBag, nSlot);
            nRemoved += nHere;
            if (nRemoved >= nCount)
                return;
        }
    }
}

/* 0x1b67a8 size 312 */
void INVEN_ConsumeItem(ITEM *pItem)
{
    if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && ITEM_GetCount(pItem) > 1)
        ITEM_SetCount(pItem, ITEM_GetCount(pItem) - 1);
    else
        INVEN_RemoveItem(pItem);
}

/* 0x1b69b4 size 652 */
int INVEN_MoveItem(ITEM *pItem, int nCount, int nBag, int nSlot)
{
    ITEM   *pTarget;
    int     nHave, nFromBag, nFromSlot;
    uint8_t nFrom;

    if (pItem == NULL || !INVEN_FindItemSlot(pItem, &nFrom))
        return 0;
    nFromBag = INVEN_SLOT_BAG(nFrom);
    nFromSlot = INVEN_SLOT_POS(nFrom);
    nHave = ITEM_GetCumulateCount(pItem);
    if ((nBag == INVEN_BAG_QUEST) != (nFromBag == INVEN_BAG_QUEST))
        return 0;
    pTarget = INVEN_pItem[nBag][nSlot];
    if (pTarget == NULL) {
        ITEM *pCopy;

        if (!ITEMDATABASE_IsStack(ITEM_GetID(pItem)) || nHave == nCount) {
            INVEN_pItem[nFromBag][nFromSlot] = NULL;
            INVEN_pItem[nBag][nSlot] = pItem;
            return 1;
        }
        if (nHave < nCount)
            return 0;
        pCopy = ITEMSYSTEM_CopyAsNewUID(pItem);
        if (pCopy == NULL)
            return 0;
        ITEM_SetCount(pItem, nHave - nCount);
        ITEM_SetCount(pCopy, nCount);
        INVEN_SaveItemDirect(pCopy, nBag, nSlot);
        return 1;
    }
    if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && IsItem(pTarget, ITEM_GetID(pItem))) {
        int nThere = ITEM_GetCumulateCount(pTarget);

        if (nThere + nCount > ITEM_STACK_MAX)
            nCount = ITEM_STACK_MAX - nThere;
        if (nHave < nCount)
            return 0;
        if (nHave == nCount)
            INVEN_RemoveItem(pItem);
        else
            ITEM_SetCount(pItem, nHave - nCount);
        ITEM_SetCount(pTarget, nThere + nCount);
        return 1;
    }
    return 0;
}

/* ---- PORT: sorting, not in the original ---------------------------------------------------- */

/* The place of a kind of item: what is used, what makes other things better, what is
 * worn, the rest; by ITEMCLASSBASE row */
static int inven_GetKindOrder(const ITEM *pItem)
{
    static const uint8_t s_aFirst[] = {22, 23, 35, 24, 30, 28, 29, 32, 33, 31, 25, 27, 26};
    const int nClass = ITEM_GetData(pItem)->nItemClass;

    for (int i = 0; i < (int)sizeof s_aFirst; i++) {
        if (s_aFirst[i] == nClass)
            return i;
    }
    return (int)sizeof s_aFirst + nClass; /* equipment: weapons, then armour */
}

/* Below 0: pA comes before pB */
static int inven_Compare(const ITEM *pA, const ITEM *pB)
{
    int nDiff = inven_GetKindOrder(pA) - inven_GetKindOrder(pB);

    if (nDiff == 0 && (ITEM_GetClass(pA)->nFlags & ITEMCLASS_EQUIP)) { /* the best first */
        nDiff = ITEMSYSTEM_GetRarity(pB) - ITEMSYSTEM_GetRarity(pA);
        if (nDiff == 0)
            nDiff = ITEM_GetEquipLevel(pB) - ITEM_GetEquipLevel(pA);
    }
    if (nDiff == 0)
        nDiff = ITEM_GetID(pA) - ITEM_GetID(pB);
    if (nDiff == 0)
        nDiff = ITEM_GetCumulateCount(pB) - ITEM_GetCumulateCount(pA);
    return nDiff;
}

/* Moves as much as fits from pFrom to pTo; 1 when nothing is left */
static int inven_JoinStacks(ITEM *pTo, ITEM *pFrom)
{
    const int nTo = ITEM_GetCumulateCount(pTo);
    const int nFrom = ITEM_GetCumulateCount(pFrom);
    const int nMove = nFrom < ITEM_STACK_MAX - nTo ? nFrom : ITEM_STACK_MAX - nTo;

    if (nMove <= 0)
        return 0;
    ITEM_SetCount(pTo, nTo + nMove);
    if (nMove == nFrom)
        return 1;
    ITEM_SetCount(pFrom, nFrom - nMove);
    return 0;
}

/* The bags from nFirst to before nEnd as if they were one */
static void inven_SortBags(int nFirst, int nEnd)
{
    ITEM *apItem[INVEN_BAG_COUNT * INVEN_SLOT_COUNT];
    int   nCount = 0, nNext = 0;

    for (int nBag = nFirst; nBag < nEnd; nBag++) {
        for (int nSlot = 0; nSlot < INVEN_GetBagSize(nBag); nSlot++) {
            ITEM *pItem = INVEN_pItem[nBag][nSlot];
            int   i;

            if (pItem == NULL)
                continue;
            INVEN_pItem[nBag][nSlot] = NULL;
            for (i = 0; ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && i < nCount; i++) {
                if (IsItem(apItem[i], ITEM_GetID(pItem)) && inven_JoinStacks(apItem[i], pItem))
                    break;
            }
            if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && i < nCount) {
                ITEMPOOL_Free(pItem);
                continue;
            }
            apItem[nCount++] = pItem;
        }
    }
    for (int i = 1; i < nCount; i++) { /* those that are alike stay in their order */
        ITEM *pItem = apItem[i];
        int   k = i;

        for (; k > 0 && inven_Compare(pItem, apItem[k - 1]) < 0; k--)
            apItem[k] = apItem[k - 1];
        apItem[k] = pItem;
    }
    for (int nBag = nFirst; nBag < nEnd; nBag++) {
        for (int nSlot = 0; nSlot < INVEN_GetBagSize(nBag) && nNext < nCount; nSlot++)
            INVEN_pItem[nBag][nSlot] = apItem[nNext++];
    }
}

void INVEN_SortAll(void)
{
    inven_SortBags(FirstBag(0), EndBag(0));
    inven_SortBags(FirstBag(1), EndBag(1));
}

void INVEN_SortBag(int nBag)
{
    if (INVEN_GetBagSize(nBag) > 0)
        inven_SortBags(nBag, nBag + 1);
}

/* ---- dead mercenaries were items once --------------------------------------------------- */
/* 0x1b6e80 size 8 */
int INVEN_ProcessDeadMercenary(void)
{
    return 0;
}

/* 0x1b6e88 size 4 */
void INVEN_RemoveDeadMercenary(void)
{
}

/* 0x1b6e8c size 8 */
int INVEN_HaveDeadMercenary(void)
{
    return 0;
}

/* ---- lists of slots for new items ---------------------------------------------------------- */
/* 0x1b6e94 size 320: Without the quest flag it also offers the quest bag (after the others), as in
 * the original: the loop ends one bag late. */
int INVEN_GetEmptySaveSlotEx(int bQuest, int nCount, uint8_t *pSlot, int nMax, int *pnIndex)
{
    int nLimit = pSlot != NULL ? nMax : nCount;
    int nIndex = pnIndex != NULL ? *pnIndex : 0;
    int nBag, nSlot;

    if (nCount < 1)
        return 1;
    if (nLimit <= nIndex)
        return 0;
    /* PORT: the original looks through the bags that are left even when done, and
     * writes one more slot for each that has an empty one. */
    for (nBag = FirstBag(bQuest); nBag < INVEN_BAG_COUNT && nCount > 0 && nIndex < nLimit; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize && nCount > 0 && nIndex < nLimit; nSlot++) {
            if (INVEN_pItem[nBag][nSlot] != NULL)
                continue;
            if (pSlot != NULL)
                pSlot[nIndex] = INVEN_SLOT(nBag, nSlot);
            nIndex++;
            nCount--;
        }
    }
    if (pnIndex != NULL)
        *pnIndex = nIndex;
    return nCount < 1;
}

/* 0x1b6fd4 size 504 */
int INVEN_GetCumulateSaveSlotEx(int nItemID, int nCount, uint8_t *pSlot, int nMax, int *pnIndex)
{
    int nLimit = pSlot != NULL ? nMax : nCount;
    int nIndex = pnIndex != NULL ? *pnIndex : 0;
    int nBag, nSlot;

    if (nCount < 1)
        return 1; /* as in the original, where it makes GetNeededSaveSlotEx ask for a slot */
    if (nLimit <= nIndex)
        return 0;
    for (nBag = FirstBag(IsQuestItem(nItemID)); nBag < INVEN_BAG_COUNT && nCount > 0; nBag++) {
        int nSize = INVEN_GetBagSize(nBag);

        for (nSlot = 0; nSlot < nSize && nCount > 0; nSlot++) {
            const ITEM *pItem = INVEN_pItem[nBag][nSlot];

            /* PORT: the original reads empty slots (address 8) too */
            if (!IsItem(pItem, nItemID) || ITEM_GetCount(pItem) >= ITEM_STACK_MAX)
                continue;
            if (pSlot != NULL && nIndex < nMax) /* PORT: no check in the original */
                pSlot[nIndex] = INVEN_SLOT(nBag, nSlot);
            nIndex++;
            nCount -= ITEM_STACK_MAX - ITEM_GetCount(pItem);
        }
    }
    if (pnIndex != NULL)
        *pnIndex = nIndex;
    return nCount < 0 ? 0 : nCount;
}

/* 0x1b71cc size 104: The number of slots still missing */
int INVEN_GetEmptySaveSlotFromEmptySlot(int nCount, uint8_t *pSlot, int nMax, const int *pnIndex,
                                        const uint8_t *pEmpty, int nEmpty)
{
    int nLimit = pSlot != NULL ? nMax : nCount;
    int nIndex = pnIndex != NULL ? *pnIndex : 0;
    int i;

    if (nLimit <= nIndex)
        return 0;
    for (i = 0; i < nEmpty; i++) {
        if (pSlot != NULL)
            pSlot[nIndex + i] = pEmpty[nIndex + i];
        if (--nCount == 0)
            return 0;
    }
    return nCount;
}

/* 0x1b7234 size 528 */
int INVEN_GetNeededSaveSlotEx(int nItemID, int nCount, uint8_t *pSlot, int nMax, int *pnIndex,
                              const uint8_t *pEmpty, int nEmpty)
{
    int nSlots = nCount;
    int bStack;

    if (nItemID == ITEM_MONEY)
        return 1;
    bStack = ITEMDATABASE_IsStack(nItemID);
    if (bStack)
        nSlots = (nCount + ITEM_STACK_MAX - 1) / ITEM_STACK_MAX;
    if (nSlots < 1)
        return 1;
    if (pEmpty != NULL && nEmpty > 0) {
        nSlots = INVEN_GetEmptySaveSlotFromEmptySlot(nSlots, pSlot, nMax, pnIndex, pEmpty, nEmpty);
        if (nSlots < 1)
            return 1;
        /* Bug of the original: what the slots of pEmpty take, instead of what is
         * left over. */
        nCount = nEmpty * ITEM_STACK_MAX;
    }
    if (bStack) {
        nCount = INVEN_GetCumulateSaveSlotEx(nItemID, nCount, pSlot, nMax, pnIndex);
        if (nCount == 0)
            return 1;
        nSlots = (nCount + ITEM_STACK_MAX - 1) / ITEM_STACK_MAX;
    }
    return INVEN_GetEmptySaveSlotEx(IsQuestItem(nItemID), nSlots, pSlot, nMax, pnIndex);
}
