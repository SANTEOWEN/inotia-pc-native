/* quest.c - QUESTSYSTEM, and the marks of finished quests on the exits of the
 * map (MAPSYSTEM_*QuestLink*). */
#include "game/event/quest.h"

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/event/event.h"
#include "game/event/event_extern.h"
#include "game/event/npc.h"
#include "game/item/item.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/flurry.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"

enum { /* QUESTINFOBASE rows with code (names invented) */
    QUEST_SEAL   = 0xa8, /* use the seal ITEM_SEAL */
    QUEST_REVIEW = 0x1e9 /* rate the game */
};
#define ITEM_SEAL 0x32

enum { /* SYMBOLBASE rows (names invented) */
    SYMBOL_0         = 0,
    SYMBOL_COMPLETED = 0x5e,
    SYMBOL_TALK_TO   = 0x9c, /* "talk to %s" */
    SYMBOL_DELIVER   = 0x9d  /* "to %s: %s" */
};

enum { /* TEXTDATABASE rows (names invented) */
    TEXTDATA_NO_ROOM      = 5,
    TEXTDATA_QUEST_FULL   = 0xc,
    TEXTDATA_QUEST_TOO_MANY = 0x22
};

#define USER_QUEST_MAX     10
#define MESSAGE_SIZE       0x80
#define GROUPDESC_SIZE     0x800
#define GROUPDESC_WIDTH    0x14a
#define ITEMCLASS_QUEST    8 /* ITEMCLASSBASE nFlags: goes into the quest bag */
#define MESSAGE_TYPE_QUEST 5 /* INSTANTMSGSYSTEM_Add */

QUEST     *QUESTSYSTEM_pPool;
uint8_t    QUESTSYSTEM_nCount;
uint8_t   *QUESTSYSTEM_pState;
int16_t    QUESTSYSTEM_nActiveQuest;
char      *QUESTSYSTEM_pText;
X_TEXTCTRL QUESTSYSTEM_TextCtrl;

/* 0xb3cfc: quests an online item used to finish, with the one that follows */
#define CLEAR_COUNT 13
static const int16_t s_anClearQuest[CLEAR_COUNT][2] = {
    { 373, 374 }, { 376, 377 }, { 379, 380 }, { 391, 392 }, { 394, 395 }, { 397, 398 }, { 417, 418 },
    { 420, 421 }, { 423, 424 }, { 434, 435 }, { 437, 438 }, { 440, 441 }, { 482, -1 },
};

/* ---- the pool ---------------------------------------------------------------------- */

/* 0x001d72d4 size 20 */
void QUEST_Initialize(QUEST *pQuest)
{
    pQuest->nID = 0;
    memset(pQuest->aCount, 0, sizeof pQuest->aCount);
    pQuest->unk_a = 0xffff;
}

/* 0x001d72e8 size 28 */
void QUEST_Copy(const QUEST *pSrc, QUEST *pDst)
{
    if (pSrc == NULL || pDst == NULL)
        return;
    pDst->nID = pSrc->nID;
    memcpy(pDst->aCount, pSrc->aCount, sizeof pDst->aCount);
}

/* 0x001d7304 size 72 */
int QUEST_GetGroupID(const QUEST *pQuest)
{
    return pQuest == NULL ? -1 : QUESTINFOBASE_GET(pQuest->nID)->nGroupID;
}

/* 0x001d734c size 116 */
void QUESTSYSTEM_Initialize(void)
{
    for (int i = 0; i < QUESTSYSTEM_POOL_SIZE; i++)
        QUEST_Initialize(&QUESTSYSTEM_pPool[i]);
    QUESTSYSTEM_nCount = 0;
    memset(QUESTSYSTEM_pState, QUESTSTATE_NONE, QUESTINFOBASE_nRecordCount);
}

/* 0x001d73c0 size 184 */
void QUESTSYSTEM_Create(void)
{
    QUESTSYSTEM_pState = NULL;
    QUESTSYSTEM_pPool = MEM_Malloc(QUESTSYSTEM_POOL_SIZE * sizeof(QUEST));
    if (QUESTSYSTEM_pPool == NULL)
        return;
    QUESTSYSTEM_pState = MEM_Malloc(QUESTINFOBASE_nRecordCount);
    if (QUESTSYSTEM_pState != NULL)
        QUESTSYSTEM_Initialize();
}

/* 0x001d7478 size 84 */
void QUESTSYSTEM_Destroy(void)
{
    if (QUESTSYSTEM_pPool != NULL) {
        MEM_Free(QUESTSYSTEM_pPool);
        QUESTSYSTEM_pPool = NULL;
    }
    QUESTSYSTEM_nCount = 0;
    if (QUESTSYSTEM_pState != NULL) {
        MEM_Free(QUESTSYSTEM_pState);
        QUESTSYSTEM_pState = NULL;
    }
}

/* 0x001d74cc size 24 */
int QUESTSYSTEM_AllocateSlot(void)
{
    return QUESTSYSTEM_nCount < QUESTSYSTEM_POOL_SIZE ? QUESTSYSTEM_nCount : -1;
}

/* 0x001d74e4 size 68 */
int QUESTSYSTEM_Find(int nQuestID)
{
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        if (QUESTSYSTEM_pPool[i].nID == nQuestID)
            return i;
    }
    return -1;
}

/* 0x001d7528 size 48 */
void QUESTSYSTEM_CopySlot(int nSrc, int nDst)
{
    if (QUESTSYSTEM_pPool != NULL)
        QUEST_Copy(&QUESTSYSTEM_pPool[nSrc], &QUESTSYSTEM_pPool[nDst]);
}

/* 0x001d7558 size 128 */
int QUESTSYSTEM_RemoveSlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= QUESTSYSTEM_nCount)
        return 0;
    if (QUESTSYSTEM_nCount > 1)
        QUESTSYSTEM_CopySlot(QUESTSYSTEM_nCount - 1, nSlot);
    QUEST_Initialize(&QUESTSYSTEM_pPool[QUESTSYSTEM_nCount - 1]);
    QUESTSYSTEM_nCount--;
    return 1;
}

/* 0x001d75d8 size 124 */
int QUESTSYSTEM_Add(int nQuestID)
{
    if (QUESTSYSTEM_Find(nQuestID) >= 0 || QUESTSYSTEM_AllocateSlot() < 0)
        return 0;
    QUESTSYSTEM_pPool[QUESTSYSTEM_nCount++].nID = (uint16_t)nQuestID;
    return 1;
}

/* 0x001d7654 size 80 */
QUEST *QUESTSYSTEM_FindQuest(int nQuestID)
{
    const int nSlot = QUESTSYSTEM_Find(nQuestID);

    return nSlot < 0 ? NULL : &QUESTSYSTEM_pPool[nSlot];
}

/* 0x001d76a4 size 172 */
int QUESTSYSTEM_GetUserQuestSize(void)
{
    int nCount = 0;

    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        if (!(QUESTINFOBASE_GET(QUESTSYSTEM_pPool[i].nID)->nFlags & QUESTFLAG_HIDDEN))
            nCount++;
    }
    return nCount;
}

/* ---- begin and end -------------------------------------------------------------------- */

static int quest_IsID(int nQuestID)
{
    return nQuestID >= 0 && nQuestID < QUESTINFOBASE_nRecordCount;
}

/* The quest wants items: COLLECT or DELIVER */
static int quest_IsItemType(int nType)
{
    return nType == QUESTTYPE_COLLECT || nType == QUESTTYPE_DELIVER;
}

/* How often a row of the quest was counted; only 8 are kept */
static int quest_GetCount(const QUEST *pQuest, int nIndex)
{
    return nIndex < QUEST_COUNT_MAX ? pQuest->aCount[nIndex] : 0;
}

static const char *quest_GetSymbol(int nSymbol)
{
    return MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText);
}

/* 0x001d7750 size 304 */
int QUESTSYSTEM_IsReadyToBegin(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo;

    if (!quest_IsID(nQuestID))
        return 0;
    pInfo = QUESTINFOBASE_GET(nQuestID);
    if (pInfo->nType == QUESTTYPE_CLOSED || QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_NONE)
        return 0;
    for (int i = 0; i < pInfo->nLinkCount; i++) {
        const QUESTLINKBASE_Record *pLink = QUESTLINKBASE_GET(pInfo->nLinkStart + i);

        if (QUESTSYSTEM_pState[pLink->nQuestID] < pLink->nState)
            return 0;
    }
    return 1;
}

/* The active player wears the item (inlined, name invented) */
static int quest_IsWorn(int nItemID)
{
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        const ITEM *pItem = CHAR_GetEquipItem(PLAYER_pActivePlayer, i);

        if (pItem != NULL && ITEM_GetID(pItem) == nItemID)
            return 1;
    }
    return 0;
}

/* 0x001d7880 size 572 */
int QUESTSYSTEM_IsComplete(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo;
    const QUEST *pQuest;

    if (!quest_IsID(nQuestID))
        return 0;
    pInfo = QUESTINFOBASE_GET(nQuestID);
    pQuest = QUESTSYSTEM_FindQuest(nQuestID);
    if (pQuest == NULL)
        return 0;
    if (pInfo->nType == QUESTTYPE_TALK)
        return 1;
    if (pInfo->nType > QUESTTYPE_KILL || pInfo->nCompleteCount == 0)
        return 0;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        if (!quest_IsItemType(pInfo->nType)) {
            if (quest_GetCount(pQuest, i) < pWant->nCount)
                return 0;
        } else if (INVEN_GetItemCount(pWant->nItemID) < pWant->nCount) {
            /* one worn piece makes the quest complete, whatever follows (sic) */
            return quest_IsWorn(pWant->nItemID);
        }
    }
    return 1;
}

/* Into the bags, else on the ground (inlined, name invented) */
static void quest_GiveItem(int nItemID, int nCount, const CHAR *pAt)
{
    if (!INVEN_SaveItemData(nItemID, nCount))
        MAPITEMSYSTEM_CreateItem(nItemID, nCount, pAt->nX, pAt->nY);
}

/* 0x001d7abc size 512 */
void QUESTSYSTEM_ApplyPrepare(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);

    for (int i = 0; i < pInfo->nPrepareCount; i++) {
        const QUESTPREPAREBASE_Record *pItem = QUESTPREPAREBASE_GET(pInfo->nPrepareStart + i);

        quest_GiveItem(pItem->nItemID, pItem->nCount, PLAYER_pActivePlayer);
    }
    if (pInfo->nType != QUESTTYPE_DELIVER)
        return;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pItem = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        quest_GiveItem(pItem->nItemID, pItem->nCount, PLAYER_pActivePlayer);
    }
}

static int quest_IsQuestItem(int nItemID)
{
    return (ITEMCLASSBASE_GET(ITEMDATABASE_GET(nItemID)->nItemClass)->nFlags & ITEMCLASS_QUEST) != 0;
}

/* Adds the slots an item needs to anSlot[0] (bags) or [1] (quest bag)
 * (inlined, name invented) */
static void quest_AddSlots(int nItemID, int nCount, int anSlot[2])
{
    anSlot[quest_IsQuestItem(nItemID)] += INVEN_CalculateEmptySlotCountForSave(nItemID, nCount);
}

static int quest_HasSlots(const int anSlot[2])
{
    return INVEN_IsHavingEmptySlot(anSlot[1], 1) && INVEN_IsHavingEmptySlot(anSlot[0], 0);
}

/* 0x001d7cbc size 740 */
int QUESTSYSTEM_CheckPrepare(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    int anSlot[2] = { 0, 0 };

    for (int i = 0; i < pInfo->nPrepareCount; i++) {
        const QUESTPREPAREBASE_Record *pItem = QUESTPREPAREBASE_GET(pInfo->nPrepareStart + i);

        quest_AddSlots(pItem->nItemID, pItem->nCount, anSlot);
    }
    for (int i = 0; pInfo->nType == QUESTTYPE_DELIVER && i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pItem = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        quest_AddSlots(pItem->nItemID, pItem->nCount, anSlot);
    }
    return quest_HasSlots(anSlot);
}

/* A row of QUESTGENBASE starts working (inlined, name invented) */
static void quest_AddGen(int nGen)
{
    const QUESTGENBASE_Record *pGen = QUESTGENBASE_GET(nGen);

    GENSYSTEM_Add(pGen->nType == 0 ? 2 : 1, nGen, pGen->nX, pGen->nY, pGen->nFlags);
}

/* 0x001d7fa0 size 356 */
void QUESTSYSTEM_MakeGen(int nQuestID)
{
    const int nType = QUESTINFOBASE_GET(nQuestID)->nType;

    if (nType != QUESTTYPE_COLLECT && nType != QUESTTYPE_KILL)
        return;
    for (int i = 0; i < QUESTGENBASE_nRecordCount; i++) {
        if (QUESTGENBASE_GET(i)->nQuestID == nQuestID && QUESTGENBASE_GET(i)->nMapID == MAP_nID)
            quest_AddGen(i);
    }
}

/* The hero's class gets this reward */
static int quest_IsRewardFor(const QUESTREWARDBASE_Record *pReward, const CHAR *pChar)
{
    return pReward->nClassMask >> (pChar->nClass & 0x1f) & 1;
}

/* 0x001d8104 size 456 */
int QUESTSYSTEM_CheckReward(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    int anSlot[2] = { 0, 0 };

    for (int i = 0; i < pInfo->nRewardCount; i++) {
        const QUESTREWARDBASE_Record *pReward = QUESTREWARDBASE_GET(pInfo->nRewardStart + i);

        if (quest_IsRewardFor(pReward, PLAYER_pMainPlayer))
            quest_AddSlots(pReward->nItemID, pReward->nCount, anSlot);
    }
    return quest_HasSlots(anSlot);
}

/* 0x001d9450 size 432: takes what the quest wanted */
void QUESTSYSTEM_RemoveQuestItem(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);

    if (!quest_IsItemType(pInfo->nType))
        return;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pItem = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        INVEN_RemoveItemData(pItem->nItemID, quest_IsQuestItem(pItem->nItemID) ? -1 : pItem->nCount);
        if (!(pInfo->nFlags & QUESTFLAG_REPEAT))
            MAPITEMSYSTEM_RemoveItem(pItem->nItemID);
    }
}

/* The active player also takes them off (inlined, name invented) */
static void quest_TakeWornItems(const QUESTINFOBASE_Record *pInfo)
{
    if (!quest_IsItemType(pInfo->nType))
        return;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const int nItemID = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i)->nItemID;

        for (int nSlot = 0; nSlot < CHAR_EQUIP_COUNT; nSlot++) {
            const ITEM *pItem = CHAR_GetEquipItem(PLAYER_pActivePlayer, nSlot);

            if (pItem != NULL && ITEM_GetID(pItem) == nItemID)
                CHAR_ResetEquipItem(PLAYER_pActivePlayer, nSlot);
        }
    }
}

/* 0x001d82cc size 836. PORT: the original has RemoveQuestItem in the same loop
 * as the worn items; the order makes no difference. */
void QUESTSYSTEM_ApplyReward(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    const CHAR *pHero = PLAYER_pMainPlayer;

    QUESTSYSTEM_RemoveQuestItem(nQuestID);
    quest_TakeWornItems(pInfo);
    MERCENARYSYSTEM_AddExpFixed(pInfo->nRewardExp);
    for (int i = 0; i < pInfo->nRewardCount; i++) {
        const QUESTREWARDBASE_Record *pReward = QUESTREWARDBASE_GET(pInfo->nRewardStart + i);

        if (quest_IsRewardFor(pReward, pHero))
            quest_GiveItem(pReward->nItemID, pReward->nCount, pHero);
    }
}

/* 0x001d8610 size 216 (sic) */
int QUESTSYTEM_GetRewardCount(int nQuestID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    int nCount = 0;

    for (int i = 0; i < pInfo->nRewardCount; i++)
        nCount += quest_IsRewardFor(QUESTREWARDBASE_GET(pInfo->nRewardStart + i), PLAYER_pMainPlayer);
    return nCount;
}

static void quest_SetState(int nQuestID, int nState)
{
    QUESTSYSTEM_pState[nQuestID] = (uint8_t)nState;
    CHARSYSTEM_ResetInfoState();
}

static int quest_Refuse(int nText, int nResult)
{
    UIPopupMsg_CreateOKFromTextData(nText, UIPOPUPMSG_BANNER, NULL, 0);
    return nResult;
}

/* To QUESTSTATE_GOING; the result of ChangeQuestState (inlined, name invented) */
static int quest_Begin(int nQuestID)
{
    int nState = QUESTSTATE_GOING;

    if (QUESTSYSTEM_nCount >= QUESTSYSTEM_POOL_SIZE)
        return quest_Refuse(TEXTDATA_QUEST_FULL, 3);
    if (GAMESTATE_nState != GAMESTATE_EVENT) {
        if (!(QUESTGROUPBASE_GET(QUESTINFOBASE_GET(nQuestID)->nGroupID)->nFlags & QUESTGROUP_FLAG_MAIN) &&
            QUESTSYSTEM_GetUserQuestSize() >= USER_QUEST_MAX)
            return quest_Refuse(TEXTDATA_QUEST_TOO_MANY, 3);
        if (!QUESTSYSTEM_CheckPrepare(nQuestID))
            return quest_Refuse(TEXTDATA_NO_ROOM, 1);
    }
    QUESTSYSTEM_ApplyPrepare(nQuestID);
    QUESTSYSTEM_Add(nQuestID);
    if (QUESTSYSTEM_IsComplete(nQuestID))
        nState = QUESTSTATE_READY;
    else
        QUESTSYSTEM_MakeGen(nQuestID);
    UINpcQuest_MakeTextBeginPopup(nQuestID);
    if (nState == QUESTSTATE_READY)
        MAPSYSTEM_AddQuestLinkAsQuest(nQuestID);
    quest_SetState(nQuestID, nState);
    return 0;
}

/* To QUESTSTATE_ENDED (inlined, name invented) */
static int quest_End(int nQuestID)
{
    if (GAMESTATE_nState != GAMESTATE_EVENT && !QUESTSYSTEM_CheckReward(nQuestID))
        return quest_Refuse(TEXTDATA_NO_ROOM, 1);
    QUESTSYSTEM_ApplyReward(nQuestID);
    UINpcQuest_MakeTextEndPopup(nQuestID);
    QUESTSYSTEM_RemoveSlot(QUESTSYSTEM_Find(nQuestID));
    MAPSYSTEM_RemoveQuestLinkAsQuest(nQuestID);
    Flurry_EventPlayInfiniteDungeonQuest();
    quest_SetState(nQuestID,
                   QUESTINFOBASE_GET(nQuestID)->nFlags & QUESTFLAG_REPEAT ? QUESTSTATE_NONE : QUESTSTATE_ENDED);
    return 0;
}

/* 0x001d86e8 size 1080 */
int QUESTSYSTEM_ChangeQuestState(int nQuestID, int nState)
{
    if (!quest_IsID(nQuestID))
        return 2;
    if (QUESTSYSTEM_pState[nQuestID] == nState)
        return 0;
    switch (nState) {
    case QUESTSTATE_NONE:
        QUESTSYSTEM_RemoveSlot(QUESTSYSTEM_Find(nQuestID));
        break;
    case QUESTSTATE_GOING:
        if (QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_READY)
            return quest_Begin(nQuestID);
        break;
    case QUESTSTATE_READY:
        QUESTSYSTEM_Add(nQuestID);
        MAPSYSTEM_AddQuestLinkAsQuest(nQuestID);
        break;
    case QUESTSTATE_ENDED:
        return quest_End(nQuestID);
    default:
        break;
    }
    quest_SetState(nQuestID, nState);
    return 0;
}

/* ---- what happens ------------------------------------------------------------------------- */

/* "name: 1/5" (inlined, name invented) */
static void quest_ShowProgress(const QUESTINFOBASE_Record *pInfo, int nNameText, int nHave, int nNeed)
{
    char *szText;

    if (pInfo->nFlags & QUESTFLAG_NOMESSAGE)
        return;
    szText = MEM_Malloc(MESSAGE_SIZE);
    if (szText == NULL)
        return;
    snprintf(szText, MESSAGE_SIZE, "%s: %d/%d", MEMORYTEXT_GetText(nNameText), nHave, nNeed);
    INSTANTMSGSYSTEM_Add(MESSAGE_TYPE_QUEST, szText, 0, 0, 0, 30, UTIL_TEXT_FREE, NULL);
}

/* Something was reached: maybe the quest is complete (inlined, name invented) */
static void quest_CheckComplete(int nQuestID)
{
    if (!QUESTSYSTEM_IsComplete(nQuestID))
        return;
    QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_READY);
    EVTSYSTEM_DoCheckAllEvent(EVTWHEN_QUEST);
}

/* The parts of QUESTSYSTEM_OnEvent, names invented. 1: the event is used up. */

static int quest_OnItem(const QUEST *pQuest, int nItemID, int nCount)
{
    const int nQuestID = pQuest->nID;
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);

    if (QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_GOING || !quest_IsItemType(pInfo->nType))
        return 0;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);
        int nHave;

        if (pWant->nItemID != nItemID)
            continue;
        nHave = INVEN_GetItemCount(nItemID);
        if (nHave - nCount >= pWant->nCount)
            return 0; /* there were enough before */
        quest_ShowProgress(pInfo, ITEMDATABASE_GET(nItemID)->nNameText, nHave < pWant->nCount ? nHave : pWant->nCount,
                           pWant->nCount);
        if (nHave >= pWant->nCount)
            quest_CheckComplete(nQuestID);
        return 1;
    }
    return 0;
}

/* Counts one for row nIndex of the quest */
static void quest_Count(QUEST *pQuest, int nIndex, int nNameText)
{
    const int nQuestID = pQuest->nID;
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    const int nNeed = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + nIndex)->nCount;
    const int nHave = quest_GetCount(pQuest, nIndex) + 1;

    if (nIndex < QUEST_COUNT_MAX) /* PORT: the original writes past the row; no quest has so many */
        pQuest->aCount[nIndex] = (uint8_t)nHave;
    quest_ShowProgress(pInfo, nNameText, nHave, nNeed);
    if (nHave >= nNeed)
        quest_CheckComplete(nQuestID);
}

/* The row of the quest that wants nID and is not done, or -1; only the first
 * match counts when bFirst */
static int quest_FindOpenRow(const QUEST *pQuest, int nID, int bFirst)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(pQuest->nID);

    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        if (pWant->nItemID != nID)
            continue;
        if (quest_GetCount(pQuest, i) < pWant->nCount)
            return i;
        if (bFirst)
            break;
    }
    return -1;
}

/* A monster may drop an item the quest wants; 1 when it did */
static int quest_DropItem(const QUESTINFOBASE_Record *pInfo, int nMonster, int nParam)
{
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);
        const int nRate = MONSYSTEM_GetQuestItemDropRate(nMonster, pWant->nItemID);
        ITEM *pItem;

        if (nRate <= 0)
            continue;
        if (INVEN_GetItemCount(pWant->nItemID) >= pWant->nCount || MATH_GetRandom(1, 99) >= nRate)
            return 0;
        pItem = ITEMSYSTEM_CreateItem(pWant->nItemID);
        if (pItem == NULL)
            return 0;
        MAPITEMSYSTEM_Add(pItem, (int)((uint32_t)nParam >> 16), nParam & 0xffff);
        return 1;
    }
    return 0;
}

/* pbUsed: a quest has counted or dropped something already */
static int quest_OnKill(QUEST *pQuest, int nMonster, int nParam, int *pbUsed)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(pQuest->nID);

    if (QUESTSYSTEM_pState[pQuest->nID] != QUESTSTATE_GOING)
        return 0;
    if (pInfo->nType == QUESTTYPE_KILL) {
        const int nRow = quest_FindOpenRow(pQuest, nMonster, 1);

        if (nRow < 0)
            return 0;
        quest_Count(pQuest, nRow, MONDATABASE_GET(nMonster)->nNameText);
        /* after a drop or another kill quest the rest gets nothing (sic) */
        *pbUsed = !*pbUsed;
        return !*pbUsed;
    }
    if (pInfo->nType == QUESTTYPE_COLLECT && !*pbUsed)
        *pbUsed = quest_DropItem(pInfo, nMonster, nParam);
    return 0;
}

static void quest_OnChange(QUEST *pQuest, int nQuestID, int nNPCID)
{
    int nRow;

    if (pQuest->nID != nQuestID || QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_GOING ||
        QUESTINFOBASE_GET(nQuestID)->nType != QUESTTYPE_OBJECT)
        return;
    nRow = quest_FindOpenRow(pQuest, nNPCID, 0);
    if (nRow >= 0)
        quest_Count(pQuest, nRow, NPCINFOBASE_GET(nNPCID)->nNameText);
}

static void quest_OnLost(const QUEST *pQuest, int nItemID)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(pQuest->nID);

    if (QUESTSYSTEM_pState[pQuest->nID] != QUESTSTATE_READY || !quest_IsItemType(pInfo->nType))
        return;
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

        if (pWant->nItemID == nItemID && INVEN_GetItemCount(nItemID) < pWant->nCount) {
            QUESTSYSTEM_ChangeQuestState(pQuest->nID, QUESTSTATE_GOING);
            return;
        }
    }
}

/* 0x001d8b20 size 2112 */
int QUESTSYSTEM_OnEvent(int nEvent, int nID, int nParam)
{
    int bUsed = 0;

    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        QUEST *pQuest = &QUESTSYSTEM_pPool[i];

        switch (nEvent) {
        case QUESTSYSTEM_EVENT_ITEM:
            if (quest_OnItem(pQuest, nID, nParam))
                return 1;
            break;
        case QUESTSYSTEM_EVENT_KILL:
            if (quest_OnKill(pQuest, nID, nParam, &bUsed))
                return 1;
            break;
        case QUESTSYSTEM_EVENT_CHANGE:
            quest_OnChange(pQuest, nID, nParam);
            break;
        case QUESTSYSTEM_EVENT_LOST:
            quest_OnLost(pQuest, nID);
            break;
        default:
            break;
        }
    }
    return 0;
}

/* 0x001d9360 size 240 */
int QUESTSYSTEM_ExceptionalQuestByItem(int nItemID)
{
    if (nItemID != ITEM_SEAL || QUESTSYSTEM_pState[QUEST_SEAL] != QUESTSTATE_GOING)
        return 0;
    QUESTSYSTEM_ChangeQuestState(QUEST_SEAL, QUESTSTATE_READY);
    return 1;
}

/* ---- texts ---------------------------------------------------------------------------------- */

/* One row of what a quest wants; *pbDone when it is there (inlined, name
 * invented). The length. */
static int quest_PrintRow(const QUESTINFOBASE_Record *pInfo, const QUESTCOMPLETEBASE_Record *pWant, int nCount,
                          int bReady, char *szOut, int *pbDone)
{
    const int nID = pWant->nItemID, nNeed = pWant->nCount;
    int nHave = bReady ? nNeed : nCount;
    int nNameText;

    *pbDone = bReady;
    switch (pInfo->nType) {
    case QUESTTYPE_TALK:
        return sprintf(szOut, quest_GetSymbol(SYMBOL_TALK_TO), MEMORYTEXT_GetText(NPCINFOBASE_GET(nID)->nNameText));
    case QUESTTYPE_COLLECT:
    case QUESTTYPE_DELIVER:
        if (!bReady)
            nHave = INVEN_GetItemCount(nID);
        *pbDone = nHave >= nNeed || bReady;
        if (pInfo->nType == QUESTTYPE_DELIVER)
            return sprintf(szOut, quest_GetSymbol(SYMBOL_DELIVER),
                           MEMORYTEXT_GetText(NPCINFOBASE_GET(pInfo->nNpcID)->nNameText),
                           MEMORYTEXT_GetText(ITEMDATABASE_GET(nID)->nNameText));
        nNameText = ITEMDATABASE_GET(nID)->nNameText;
        break;
    case QUESTTYPE_OBJECT:
        nNameText = NPCINFOBASE_GET(nID)->nNameText;
        break;
    case QUESTTYPE_KILL:
        nNameText = MONDATABASE_GET(nID)->nNameText;
        break;
    default:
        return sprintf(szOut, "%s", quest_GetSymbol(SYMBOL_0));
    }
    *pbDone = nHave >= nNeed || bReady;
    return sprintf(szOut, "%s: %d/%d", MEMORYTEXT_GetText(nNameText), nHave < nNeed ? nHave : nNeed, nNeed);
}

/* 0x001d9600 size 1152: the rows in the colour S when done, else R */
int QUESTSYSTEM_MakeDetailInfo(int nQuestID, char *szOut)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    const QUEST *pQuest = QUESTSYSTEM_FindQuest(nQuestID);
    const int bReady = (QUESTSYSTEM_pState[nQuestID] & ~1) == QUESTSTATE_READY;
    char *p = szOut;

    *p = '\0'; /* PORT: a quest without rows left what was there */
    for (int i = 0; i < pInfo->nCompleteCount; i++) {
        char *pColor = p;
        int bDone;

        p += sprintf(p, "$R&N");
        p += quest_PrintRow(pInfo, QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i),
                            pQuest == NULL ? 0 : quest_GetCount(pQuest, i), bReady, p, &bDone);
        if (bDone)
            pColor[1] = 'S';
        p += sprintf(p, "$B");
    }
    return (int)(p - szOut);
}

/* The group's quest is shown: visible and begun (inlined, name invented) */
static int quest_IsShownInGroup(int nQuestID, int nGroup)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);

    return pInfo->nGroupID == nGroup && !(pInfo->nFlags & QUESTFLAG_HIDDEN) &&
           QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_NONE;
}

/* 0x001d9a80 size 572: the newest quest first */
int QUESTSYSTEM_MakeGroupDesc(int nGroup, char *szOut)
{
    int nLeft = 0;
    char *p = szOut;

    if (nGroup < 0 || nGroup >= QUESTGROUPBASE_nRecordCount)
        return 0;
    for (int i = 0; i < QUESTINFOBASE_nRecordCount; i++)
        nLeft += quest_IsShownInGroup(i, nGroup);
    for (int i = QUESTINFOBASE_nRecordCount - 1; i >= 0; i--) {
        const int bEnded = QUESTSYSTEM_pState[i] == QUESTSTATE_ENDED;

        if (!quest_IsShownInGroup(i, nGroup))
            continue;
        if (bEnded)
            p += sprintf(p, "&C$G[%s]&N", quest_GetSymbol(SYMBOL_COMPLETED));
        p += sprintf(p, "%s", MEMORYTEXT_GetText(QUESTINFOBASE_GET(i)->nBeginText));
        if (bEnded)
            p += sprintf(p, "&C");
        else
            p += QUESTSYSTEM_MakeDetailInfo(i, p);
        if (--nLeft == 0)
            break;
        p += sprintf(p, "&N$G-----------------------------------------$B&N");
    }
    return 1;
}

/* 0x001da2d0 size 152 */
int QUESTSYSTEM_CreateGroupDesc(int nGroup)
{
    char *szText;

    X_TEXTCTRL_InitTextControl(&QUESTSYSTEM_TextCtrl);
    QUESTSYSTEM_pText = NULL;
    szText = MEM_Malloc(GROUPDESC_SIZE);
    if (szText == NULL)
        return 0;
    if (!QUESTSYSTEM_MakeGroupDesc(nGroup, szText)) {
        MEM_Free(szText);
        return 0;
    }
    QUESTSYSTEM_pText = szText;
    X_TEXTCTRL_SetTextControl(&QUESTSYSTEM_TextCtrl, szText, GROUPDESC_WIDTH, 0, 0, 0xffffffffu);
    return 1;
}

/* 0x001da368 size 60 */
void QUESTSYSTEM_DestroyGroupDesc(void)
{
    X_TEXTCTRL_DestroyTextControl(&QUESTSYSTEM_TextCtrl);
    if (QUESTSYSTEM_pText != NULL) {
        MEM_Free(QUESTSYSTEM_pText);
        QUESTSYSTEM_pText = NULL;
    }
}

/* ---- questions ---------------------------------------------------------------------------------- */

/* 0x001d9cbc size 260: the quest of nNPCID that nQuestID opens */
int QUESTSYSTEM_GetNextQuest(int nQuestID, int nState, int nNPCID)
{
    for (int i = 0; i < QUESTLINKBASE_nRecordCount; i++) {
        const QUESTLINKBASE_Record *pLink = QUESTLINKBASE_GET(i);
        const int nNext = pLink->unk_0;

        if (pLink->nQuestID == nQuestID && pLink->nState <= nState &&
            QUESTINFOBASE_GET(nNext)->nPrevQuest == nNPCID && QUESTSYSTEM_IsReadyToBegin(nNext))
            return nNext;
    }
    return -1;
}

/* 0x001d9dc0 size 272: the map was loaded */
void QUESTSYSTEM_LoadGenInfo(void)
{
    for (int i = 0; i < QUESTGENBASE_nRecordCount; i++) {
        const QUESTGENBASE_Record *pGen = QUESTGENBASE_GET(i);

        if (pGen->nMapID == MAP_nID && QUESTSYSTEM_pState[pGen->nQuestID] == QUESTSTATE_GOING)
            quest_AddGen(i);
    }
}

/* The change of nNPCID for the quest in slot nSlot (inlined, name invented) */
static const QUESTOBJECTCHANGEBASE_Record *quest_FindChange(int nSlot, int nNPCID)
{
    const int nQuestID = QUESTSYSTEM_pPool[nSlot].nID;

    if (QUESTINFOBASE_GET(nQuestID)->nType != QUESTTYPE_OBJECT || QUESTSYSTEM_pState[nQuestID] != QUESTSTATE_GOING)
        return NULL;
    for (int i = 0; i < QUESTOBJECTCHANGEBASE_nRecordCount; i++) {
        const QUESTOBJECTCHANGEBASE_Record *pChange = QUESTOBJECTCHANGEBASE_GET(i);

        if (pChange->nQuestID == nQuestID && pChange->nNpcID == nNPCID)
            return pChange;
    }
    return NULL;
}

/* 0x001d9ed0 size 476: a monster with little life may become an NPC */
int QUESTSYSTEM_CheckQuestObjectChange(CHAR *pChar)
{
    if (pChar == NULL || pChar->nType != CHAR_TYPE_MONSTER)
        return 0;
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const QUESTOBJECTCHANGEBASE_Record *pChange = quest_FindChange(i, pChar->nID);
        const char *szText;
        CHAR *pNew;

        if (pChange == NULL)
            continue;
        if (QUESTSYSTEM_GetUseItemCompleteIndex(i, pChange->nEventParam) < 0)
            return 0;
        pNew = CHARSYSTEM_Change(pChar, CHAR_TYPE_NPC, pChange->nEventParam);
        if (pNew == NULL)
            return 0;
        szText = MEMORYTEXT_GetText(pChange->nText);
        if (*szText != '\0')
            INSTANTMSGSYSTEM_Add(2, szText, 0, 0, 0, 30, 0, pChar);
        return 1;
    }
    return 0;
}

/* 0x001da0ac size 372 */
int QUESTSYSTEM_GetUseItemCompleteIndex(int nIndex, int nNPCID)
{
    const QUEST *pQuest = &QUESTSYSTEM_pPool[nIndex];
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(pQuest->nID);
    int nRow;

    if (QUESTSYSTEM_pState[pQuest->nID] != QUESTSTATE_GOING || pInfo->nType != QUESTTYPE_OBJECT)
        return -1;
    nRow = quest_FindOpenRow(pQuest, nNPCID, 0);
    return nRow < 0 ? -1 : pInfo->nCompleteStart + nRow;
}

/* 0x001da220 size 176 */
int QUESTSYSTEM_GetObjectChangeIndex(int nQuestID, int nNPCID)
{
    for (int i = 0; i < QUESTOBJECTCHANGEBASE_nRecordCount; i++) {
        const QUESTOBJECTCHANGEBASE_Record *pChange = QUESTOBJECTCHANGEBASE_GET(i);

        if (pChange->nQuestID == nQuestID && pChange->nEventParam == nNPCID)
            return i;
    }
    return -1;
}

/* 0x001da3a4 size 220 */
int QUESTSYSTEM_IsCompletedGroup(int nGroup)
{
    if (nGroup < 0 || nGroup >= QUESTGROUPBASE_nRecordCount)
        return 0;
    for (int i = 0; i < QUESTINFOBASE_nRecordCount; i++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(i);

        if (pInfo->nGroupID == nGroup && !(pInfo->nFlags & QUESTFLAG_HIDDEN) &&
            QUESTSYSTEM_pState[i] == QUESTSTATE_READY)
            return 1;
    }
    return 0;
}

/* ---- finishing a quest with a bought item ------------------------------------------------------------ */

/* 0x001da480 size 248 */
int QUESTSYSTEM_CanUseClear(int nGroup)
{
    for (int i = 0; i < CLEAR_COUNT; i++) {
        const int nQuestID = s_anClearQuest[i][0];

        if (QUESTSYSTEM_Find(nQuestID) >= 0 && QUESTINFOBASE_GET(nQuestID)->nGroupID == nGroup &&
            QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_GOING)
            return 1;
    }
    return 0;
}

/* 0x001da578 size 1032 */
int QUESTSYSTEM_UseClearInApp(int nGroup)
{
    for (int i = 0; i < CLEAR_COUNT; i++) {
        if (QUESTINFOBASE_GET(s_anClearQuest[i][0])->nGroupID == nGroup) {
            QUESTSYSTEM_ChangeQuestState(s_anClearQuest[i][0], QUESTSTATE_READY);
            QUESTSYSTEM_ChangeQuestState(s_anClearQuest[i][1], QUESTSTATE_READY); /* not for -1 */
            return 1;
        }
    }
    return 0;
}

/* 0x001da980 size 268. PORT: the original then opens the page of the store
 * (GotoReview), which is not there any more. */
void QUESTSYSTEM_AcceptReivew(intptr_t nParam)
{
    (void)nParam;
    QUESTSYSTEM_ChangeQuestState(QUEST_REVIEW, QUESTSTATE_READY);
    SAVE_Save();
}

/* 0x001daa8c size 12 */
void QUESTSYSTEM_RefuseReview(intptr_t nParam)
{
    (void)nParam;
    QUESTSYSTEM_ChangeQuestState(QUEST_REVIEW, QUESTSTATE_NONE);
}

/* ---- the marks on the exits of the map ------------------------------------------------------------------ */

#define QUESTLINK_NONE (-1)
#define FRAME_QUESTLINK 0x342 /* of the sprite pack 8 */

static MAPQUESTLINK *quest_GetLinks(void)
{
    return (MAPQUESTLINK *)MAPSYSTEM_pQuestLink;
}

/* 0x001c699c size 144 */
int MAPSYSTEM_AddQuestLink(int nQuestID, int x, int y)
{
    MAPQUESTLINK *pLink = quest_GetLinks();

    for (int i = 0; i < MAPSYSTEM_nQuestLinkCount; i++, pLink++) {
        if (pLink->nX == x && pLink->nY == y)
            return 1;
    }
    if (MAPSYSTEM_nQuestLinkCount >= MAPSYSTEM_QUESTLINK_MAX)
        return 0;
    MAPSYSTEM_nQuestLinkCount++;
    pLink->nQuestID = (int16_t)nQuestID;
    pLink->nX = (int16_t)x;
    pLink->nY = (int16_t)y;
    return 1;
}

/* 0x001c6a2c size 156 */
void MAPSYSTEM_LoadQuestLink(void)
{
    MAPSYSTEM_nQuestLinkCount = 0;
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const int nQuestID = QUESTSYSTEM_pPool[i].nID;

        if (QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_READY)
            MAPSYSTEM_AddQuestLinkAsQuest(nQuestID);
    }
}

/* 0x001c6ac8 size 320: in the middle of the exits to the map of the quest */
void MAPSYSTEM_AddQuestLinkAsQuest(int nQuestID)
{
    const int nMapID = QUESTINFOBASE_GET(nQuestID)->nMapLink;
    int x = 0, y = 0, nCount = 0;

    if (nMapID < 0)
        return;
    for (int i = 0; i < MAPSYSTEM_nLinkCount; i++) {
        const MAPLINK *pLink = &MAPSYSTEM_pLink[i];

        if ((pLink->nTarget & 0x3ff) == nMapID) {
            x += pLink->nX * 16 + 8;
            y += pLink->nY * 16 + 8;
            nCount++;
        }
    }
    if (nCount != 0)
        MAPSYSTEM_AddQuestLink(nQuestID, x / nCount, y / nCount);
}

/* 0x001c6c08 size 352 */
void MAPSYSTEM_RemoveQuestLinkAsQuest(int nQuestID)
{
    MAPQUESTLINK *pLink = quest_GetLinks();

    for (int i = 0; i < MAPSYSTEM_nQuestLinkCount; i++) {
        if (pLink[i].nQuestID == nQuestID)
            pLink[i].nQuestID = QUESTLINK_NONE;
    }
}

/* 0x001c3324 size 312 */
void MAPSYSTEM_DrawQuestLink(void)
{
    const MAPQUESTLINK *pLink = quest_GetLinks();
    int nFrames;

    if (MAPSYSTEM_nQuestLinkCount == 0)
        return;
    nFrames = SNASYS_GetFrameSize(8, FRAME_QUESTLINK);
    for (int i = 0; i < MAPSYSTEM_nQuestLinkCount; i++) {
        if (pLink[i].nQuestID == QUESTLINK_NONE)
            continue;
        SNASYS_DrawAnimationAsPaletteID(8, FRAME_QUESTLINK, nFrames == 0 ? 0 : (int)(g_nGlobalFrame % nFrames),
                                        MAP_nDisplayBX + pLink[i].nX - MAP_nDisplayBTX * 16,
                                        MAP_nDisplayBY + (pLink[i].nY < 0x1f ? 0x1e : pLink[i].nY) -
                                            MAP_nDisplayBTY * 16,
                                        0, -1);
    }
}
