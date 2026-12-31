/* test_event.c - events, quests, NPC tasks and the tutorial (src/game/event).
 *
 *   test_event --data RAW_DIR --save DIR --frames 3 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw"; exits 77 (skipped) without it. Then
 * draws the window for rolling the stats and the hints of the tutorial. The
 * numbers come from the tables of game.dat and eventdata.dat, read with a script
 * of their own, and from the disassembly. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/event/event.h"
#include "game/event/extraquest.h"
#include "game/event/trial.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/questreward.h"
#include "game/event/questmenu.h"
#include "game/event/tutorial.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/control.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uidesc.h"
#include "platform/platform.h"
#include "test_char_systems.h"
#include "test_platform.h"

static int s_nFailed;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)
#define CHECK_EQ(value, expected)                                                        \
    do {                                                                                 \
        int v_ = (int)(value);                                                           \
        int e_ = (int)(expected);                                                        \
        if (v_ != e_) {                                                                  \
            fprintf(stderr, "%s:%d: %s is %d, expected %d\n", __FILE__, __LINE__, #value, v_, e_); \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

/* A hero with two empty bags who can level up without a map */
static void make_hero(int nClass)
{
    CHAR *pHero;

    GAMESTATE_nState = GAMESTATE_PLAY;
    pHero = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, nClass);
    CHECK(pHero != NULL);
    if (pHero == NULL)
        exit(1);
    pHero->nX = 10 << 4;
    pHero->nY = 10 << 4;
    PLAYER_SetMainPlayer(pHero);
    PLAYER_SetActivePlayer(pHero);
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(3);
    INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(3);
}

static void test_event_data(void)
{
    int nBX, nBY, nEX, nEY;

    CHECK_EQ(EVTINFOBASE_nRecordCount, 608);
    CHECK_EQ(EVTSYSTEM_nEventStateSize, 76);

    /* one bit each */
    EVTSYSTEM_SetEventState(5, 1);
    EVTSYSTEM_SetEventState(7, 1);
    CHECK_EQ(EVTSYSTEM_pEventState[0], 0xa0);
    CHECK(EVTSYSTEM_GetEventState(5) && !EVTSYSTEM_GetEventState(6));
    EVTSYSTEM_SetEventState(5, 0);
    CHECK_EQ(EVTSYSTEM_pEventState[0], 0x80);
    EVTSYSTEM_InitializeVariable();
    CHECK_EQ(EVTSYSTEM_pEventState[0], 0);

    /* offline: nobody talks about the button of the shop */
    CHECK(EVTSYSTEM_LoadEvent(594));
    CHECK_EQ(EVTSYSTEM_nDataCount, 29 - 9);
    for (int i = 0; i < EVTSYSTEM_nDataCount; i++)
        CHECK(EVTSYSTEM_pData[i].szText == NULL || strstr(EVTSYSTEM_pData[i].szText, "cart button") == NULL);
    EVTSYSTEM_UnloadEvent();
    EVTSYSTEM_InitializeVariable();
    CHECK(!QUESTSYSTEM_IsReadyToBegin(489)); /* to rate the game */

    /* the opening */
    CHECK(EVTSYSTEM_LoadEvent(0));
    CHECK_EQ(EVTSYSTEM_nDataCount, 70);
    CHECK_EQ(EVTSYSTEM_pData[0].nOp, EVTCMD_FILL);
    CHECK_EQ(EVTSYSTEM_pData[2].nOp, 0x26);
    CHECK(EVTSYSTEM_pData[2].nP == 2 && EVTSYSTEM_pData[2].nQ == 611 && EVTSYSTEM_pData[2].nV == 0x25);
    CHECK_EQ(EVTSYSTEM_pData[12].nOp, EVTCMD_TELL_CENTER);
    CHECK_EQ(EVTSYSTEM_pData[28].nOp, EVTCMD_TELL);
    CHECK(strcmp(EVTSYSTEM_pData[28].szText, "Hmm...?") == 0);
    CHECK_EQ(EVTSYSTEM_pData[69].nV, 8);
    EVTSYSTEM_UnloadEvent();
    CHECK(!EVTSYSTEM_LoadEvent(608) && !EVTSYSTEM_LoadEvent(-1));

    /* event 1 begins on map 0 in the cells 0x18, 0x13 to 0x18, 0x16 */
    CHECK(EVTSYSTEM_GetEventArea(1, 0, &nBX, &nBY, &nEX, &nEY));
    CHECK(nBX == 0x18 && nBY == 0x13 && nEX == 0x18 && nEY == 0x16);
    CHECK(!EVTSYSTEM_GetEventArea(1, 1, &nBX, &nBY, &nEX, &nEY));
    CHECK_EQ(EVTSYSTEM_GetEventAsMapLocation(0, 0x18, 0x16), 1);
    CHECK_EQ(EVTSYSTEM_GetEventAsMapLocation(0, 0x18, 0x17), -1);
    EVTSYSTEM_SetEventState(1, 1); /* it happens once */
    CHECK_EQ(EVTSYSTEM_GetEventAsMapLocation(0, 0x18, 0x16), -1);
    EVTSYSTEM_InitializeVariable();
}

static void test_conditions(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    const int nMapID = MAP_nID, nX = pHero->nX, nY = pHero->nY;

    /* a place */
    MAP_nID = 0;
    pHero->nX = 0x18 << 4;
    pHero->nY = (0x13 << 4) + 15;
    CHECK(EVTSYSTEM_CheckCondition(1, EVTWHEN_LOCATION));
    pHero->nY = (0x13 << 4) - 1;
    CHECK(!EVTSYSTEM_CheckCondition(1, EVTWHEN_LOCATION));
    pHero->nY = 0x13 << 4;
    MAP_nID = 1;
    CHECK(!EVTSYSTEM_CheckCondition(1, EVTWHEN_LOCATION));
    MAP_nID = nMapID;
    pHero->nX = (int16_t)nX;
    pHero->nY = (int16_t)nY;

    /* event 5: the quests 2 and 22 are both ready (mask 1 << 2) */
    CHECK(!EVTSYSTEM_CheckCondition(5, EVTWHEN_QUEST));
    QUESTSYSTEM_pState[2] = QUESTSTATE_READY;
    CHECK(!EVTSYSTEM_CheckCondition(5, EVTWHEN_QUEST));
    QUESTSYSTEM_pState[22] = QUESTSTATE_READY;
    CHECK(EVTSYSTEM_CheckCondition(5, EVTWHEN_QUEST));
    QUESTSYSTEM_pState[2] = QUESTSTATE_ENDED;
    CHECK(!EVTSYSTEM_CheckCondition(5, EVTWHEN_QUEST));
    QUESTSYSTEM_Initialize();

    /* event 146: quest 81 going, talk to NPC 239 */
    CHECK_EQ(EVTSYSTEM_GetTalkEvent(239), -1);
    QUESTSYSTEM_pState[81] = QUESTSTATE_GOING;
    CHECK_EQ(EVTSYSTEM_GetTalkEvent(239), 146);
    CHECK_EQ(EVTSYSTEM_GetTalkEvent(240), 128); /* asks for nothing else */
    CHECK(!EVTSYSTEM_CheckCondition(146, EVTWHEN_QUEST));
    QUESTSYSTEM_Initialize();
}

/* Quest 157: kill the monsters 142 and 143; 1660 experience, 70 gold and item 963.
 * Given and ended by NPC 351. */
static void test_kill_quest(void)
{
    const int64_t nMoney = INVEN_GetMoney();
    const int64_t nExp = PLAYER_pMainPlayer->nExperience;

    CHECK(QUESTSYSTEM_IsReadyToBegin(157));
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(351), 1);
    CHECK_EQ(QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 142, 0), 0);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(157, QUESTSTATE_GOING), 0);
    CHECK_EQ(QUESTSYSTEM_pState[157], QUESTSTATE_GOING);
    CHECK(QUESTSYSTEM_nCount == 1 && QUESTSYSTEM_Find(157) == 0);
    CHECK(!QUESTSYSTEM_IsReadyToBegin(157));
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(351), 0); /* a list with the quest */

    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 141, 0);
    CHECK(QUESTSYSTEM_pPool[0].aCount[0] == 0 && QUESTSYSTEM_pPool[0].aCount[1] == 0);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 143, 0);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 143, 0); /* one is enough */
    CHECK(QUESTSYSTEM_pPool[0].aCount[0] == 0 && QUESTSYSTEM_pPool[0].aCount[1] == 1);
    CHECK_EQ(QUESTSYSTEM_pState[157], QUESTSTATE_GOING);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 142, 0);
    CHECK_EQ(QUESTSYSTEM_pState[157], QUESTSTATE_READY);
    CHECK(QUESTSYSTEM_IsCompletedGroup(240) && !QUESTSYSTEM_IsCompletedGroup(241));

    CHECK_EQ(QUESTSYTEM_GetRewardCount(157), 2);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(157, QUESTSTATE_ENDED), 0);
    CHECK_EQ(QUESTSYSTEM_pState[157], QUESTSTATE_ENDED);
    CHECK_EQ(QUESTSYSTEM_nCount, 0);
    CHECK_EQ(INVEN_GetMoney() - nMoney, 70);
    CHECK_EQ(PLAYER_pMainPlayer->nExperience - nExp, 1660);
    CHECK_EQ(INVEN_GetItemCount(963), 1);
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(351), 2);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(509, QUESTSTATE_GOING), 2); /* there are 509 */
}

/* Quest 7: five of item 636; a weapon by class: 567 for the classes 0 and 5, 568
 * for 1 and 4, 569 for 2 and 3 */
static void test_collect_quest(void)
{
    const int nClass = PLAYER_pMainPlayer->nClass;
    int nWeapon = nClass == 0 || nClass == 5 ? 567 : nClass == 1 || nClass == 4 ? 568 : 569;

    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(7, QUESTSTATE_GOING), 0);
    CHECK_EQ(QUESTSYSTEM_pState[7], QUESTSTATE_GOING);
    CHECK(INVEN_SaveItemData(636, 4));
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_ITEM, 636, 4);
    CHECK_EQ(QUESTSYSTEM_pState[7], QUESTSTATE_GOING);
    CHECK(INVEN_SaveItemData(636, 1));
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_ITEM, 636, 1);
    CHECK_EQ(QUESTSYSTEM_pState[7], QUESTSTATE_READY);
    /* one is gone again */
    INVEN_RemoveItemData(636, 1);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_LOST, 636, 0);
    CHECK_EQ(QUESTSYSTEM_pState[7], QUESTSTATE_GOING);
    CHECK(INVEN_SaveItemData(636, 1));
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_ITEM, 636, 1);
    CHECK_EQ(QUESTSYSTEM_pState[7], QUESTSTATE_READY);

    CHECK_EQ(QUESTSYTEM_GetRewardCount(7), 1);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(7, QUESTSTATE_ENDED), 0);
    CHECK_EQ(INVEN_GetItemCount(636), 0);
    CHECK_EQ(INVEN_GetItemCount(567) + INVEN_GetItemCount(568) + INVEN_GetItemCount(569), 1);
    CHECK_EQ(INVEN_GetItemCount(nWeapon), 1);
}

static void test_other_quests(void)
{
    QUESTSYSTEM_Initialize();
    /* 86: the NPCs 247 and 248, in any order */
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(86, QUESTSTATE_GOING), 0);
    CHECK(QUESTSYSTEM_GetUseItemCompleteIndex(0, 248) >= 0 && QUESTSYSTEM_GetUseItemCompleteIndex(0, 246) < 0);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_CHANGE, 86, 248);
    CHECK(QUESTSYSTEM_GetUseItemCompleteIndex(0, 248) < 0);
    CHECK_EQ(QUESTSYSTEM_pState[86], QUESTSTATE_GOING);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_CHANGE, 85, 247); /* another quest */
    CHECK_EQ(QUESTSYSTEM_pState[86], QUESTSTATE_GOING);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_CHANGE, 86, 247);
    CHECK_EQ(QUESTSYSTEM_pState[86], QUESTSTATE_READY);

    /* 5: only talk, ready at once; 0 can begin only by an event */
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(5, QUESTSTATE_GOING), 0);
    CHECK_EQ(QUESTSYSTEM_pState[5], QUESTSTATE_READY);
    CHECK(!QUESTSYSTEM_IsReadyToBegin(0));

    /* 11 opens when 10 has ended */
    QUESTSYSTEM_pState[10] = QUESTSTATE_READY;
    CHECK(!QUESTSYSTEM_IsReadyToBegin(11));
    QUESTSYSTEM_pState[10] = QUESTSTATE_ENDED;
    CHECK(QUESTSYSTEM_IsReadyToBegin(11));

    /* giving up: the last slot moves to the free one */
    CHECK_EQ(QUESTSYSTEM_nCount, 2);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(86, QUESTSTATE_NONE), 0);
    CHECK(QUESTSYSTEM_nCount == 1 && QUESTSYSTEM_pPool[0].nID == 5 && QUESTSYSTEM_FindQuest(86) == NULL);

    /* the pool */
    QUESTSYSTEM_Initialize();
    for (int i = 0; i < 45; i++)
        CHECK(QUESTSYSTEM_Add(100 + i));
    CHECK(!QUESTSYSTEM_Add(100) && !QUESTSYSTEM_Add(200));
    CHECK_EQ(QUESTSYSTEM_AllocateSlot(), -1);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(2, QUESTSTATE_GOING), 3);
    CHECK(QUESTSYSTEM_RemoveSlot(0) && QUESTSYSTEM_Find(144) == 0);
    CHECK(!QUESTSYSTEM_RemoveSlot(44) && !QUESTSYSTEM_RemoveSlot(-1));
    QUESTSYSTEM_Initialize();
    CHECK_EQ(QUESTSYSTEM_nCount, 0);
}

/* Quests 19 to 22 all want one of monster 58: one kill counts for each
 * (0x1d91e0: a counted kill leaves the "dropped" flag as it was). */
static void test_shared_kill(void)
{
    QUESTSYSTEM_Initialize();
    for (int i = 19; i <= 22; i++)
        CHECK_EQ(QUESTSYSTEM_ChangeQuestState(i, QUESTSTATE_GOING), 0);
    CHECK_EQ(QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 58, 0), 0);
    for (int i = 19; i <= 22; i++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(i);
        const QUEST *pQuest = QUESTSYSTEM_FindQuest(i);

        for (int k = 0; k < pInfo->nCompleteCount; k++)
            CHECK_EQ(pQuest->aCount[k], QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + k)->nItemID == 58);
    }
    QUESTSYSTEM_Initialize();
}

/* How many of nItemID the hero has once nQuestID has ended */
static int end_quest(int nQuestID, int nItemID)
{
    QUESTSYSTEM_Initialize();
    CHECK(QUESTSYSTEM_Add(nQuestID));
    QUESTSYSTEM_pState[nQuestID] = QUESTSTATE_READY;
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_ENDED), 0);
    UIPopupMsg_Free();
    return INVEN_GetItemCount(nItemID);
}

/* Offline play adds equipment to ten quests (QUESTREWARD_GetRows): each class gets what it
 * can put on, and nothing twice. */
static void test_extra_rewards(void)
{
    static const struct {
        int nQuestID, nAdded; /* for each class */
        int anItem[CHAR_CLASS_COUNT];
    } aQuest[] = {
        {179, 1, {741, 741, 741, 741, 741, 741}}, {229, 1, {787, 787, 787, 787, 787, 787}},
        {219, 1, {744, 743, 746, 746, 747, 745}}, {304, 1, {751, 750, 753, 753, 754, 752}},
        {433, 2, {726, 725, 724, 724, 727, 726}}, {436, 1, {729, 729, 729, 729, 729, 729}},
        {352, 1, {756, 756, 756, 756, 756, 756}}, {318, 1, {764, 763, 762, 762, 763, 764}},
        {480, 1, {765, 765, 765, 765, 765, 765}}, {453, 1, {731, 732, 733, 733, 734, 731}},
    };
    CHAR *pHero = PLAYER_pMainPlayer;
    const int nClass = pHero->nClass, nLevel = pHero->nLevel;

    pHero->nLevel = 105;
    for (size_t k = 0; k < sizeof aQuest / sizeof aQuest[0]; k++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(aQuest[k].nQuestID);

        for (int c = 0; c < CHAR_CLASS_COUNT; c++) {
            const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX];
            const int nCount = (pHero->nClass = (uint8_t)c, QUESTREWARD_GetRows(aQuest[k].nQuestID, pHero, apRow));
            int nFromTable = 0, nFound = 0;

            for (int i = 0; i < pInfo->nRewardCount; i++)
                nFromTable += QUESTREWARDBASE_GET(pInfo->nRewardStart + i)->nClassMask >> c & 1;
            CHECK_EQ(nCount, nFromTable + aQuest[k].nAdded);
            CHECK_EQ(QUESTSYTEM_GetRewardCount(aQuest[k].nQuestID), nCount);
            for (int i = nFromTable; i < nCount; i++) {
                ITEM *pItem = ITEMSYSTEM_CreateItem(apRow[i]->nItemID);

                nFound += apRow[i]->nItemID == aQuest[k].anItem[c];
                CHECK(pItem != NULL && apRow[i]->nCount == 1 && CHAR_CanEquipItem(pHero, pItem));
                ITEMPOOL_Free(pItem);
            }
            CHECK_EQ(nFound, 1);
        }
    }
    pHero->nClass = (uint8_t)nClass;
    pHero->nLevel = (uint8_t)nLevel;
    CHECK_EQ(end_quest(480, 765), 1); /* Dominique's Necklace, on top of the ring */
    CHECK_EQ(INVEN_GetItemCount(976), 1);
    INVEN_RemoveItemData(765, -1);
    INVEN_RemoveItemData(976, -1);
}

/* Quest 135: one of two items for every class, by chance and only when it ends */
static void test_choice_reward(void)
{
    enum { TRIES = 2000 };
    CHAR *pHero = PLAYER_pMainPlayer;
    const int nClass = pHero->nClass;
    const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX];
    int nGloves = 0, nFree;

    for (int c = 0; c < CHAR_CLASS_COUNT; c++) {
        pHero->nClass = (uint8_t)c;
        CHECK_EQ(QUESTREWARD_GetRows(135, pHero, apRow), 2);
        CHECK(apRow[0]->nItemID == 609 && apRow[1]->nItemID == 610);
        CHECK_EQ(QUESTSYTEM_GetRewardCount(135), 1);
    }
    pHero->nClass = (uint8_t)nClass;
    for (int i = 0; i < TRIES; i++) {
        const int nCount = QUESTREWARD_Roll(135, pHero, apRow);
        const int nItemID = apRow[0]->nItemID;

        CHECK(nCount == 1 && (nItemID == 609 || nItemID == 610));
        CHECK(QUESTREWARD_GetGiven(135, pHero, apRow) == 1 && apRow[0]->nItemID == nItemID);
        nGloves += nItemID == 609;
    }
    CHECK(nGloves > TRIES * 45 / 100 && nGloves < TRIES * 55 / 100);
    for (int i = 0; i < 4; i++) {
        const int nGiven = end_quest(135, 609) + INVEN_GetItemCount(610);

        CHECK_EQ(nGiven, 1);
        INVEN_RemoveItemData(609, -1);
        INVEN_RemoveItemData(610, -1);
    }
    /* one free place is enough, none is not */
    for (nFree = 0; INVEN_IsHavingEmptySlot(nFree + 1, 0); nFree++) {
    }
    CHECK(INVEN_SaveItemData(97, nFree - 1) && QUESTSYSTEM_CheckReward(135));
    CHECK(INVEN_SaveItemData(97, 1) && !QUESTSYSTEM_CheckReward(135));
    INVEN_RemoveItemData(97, -1);
    QUESTSYSTEM_Initialize();
}

static int count_free_items(void)
{
    int nCount = 0;

    for (int i = 0; i < ITEMPOOL_SIZE; i++)
        nCount += !(ITEMPOOL_pPool[i].nPoolFlags & 1);
    return nCount;
}

static void press_key(int (*pfnKey)(void), int nRow, int nExpected)
{
    KEY_nCode = KEYSET_nData[nRow][0];
    CHECK_EQ(pfnKey(), nExpected);
}

/* The list of the rewards in the windows, with the keys */
static void test_reward_list(void)
{
    ControlObject *pBase = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, 960, 640);
    const int nPool = count_free_items();
    const int64_t nSeed = MATH_GetRandomSeed();
    const ITEM *pItem;

    KEYSET_Update(0);
    UIDesc_Init();
    UIQuestReward_Create(pBase);
    UIQuestReward_CreateDesc(pBase);
    CHECK_EQ(UIQuestReward_SetQuest(-1), 0);
    CHECK(UIQuestReward_SetQuest(5) >= 0);
    press_key(UIQuestReward_PressKey, KEYSET_OK, 0); /* nothing chosen: OK is for the window */
    CHECK(UIQuestReward_SetQuest(135) > 100);
    UIQuestReward_SetRect(20, 20, 400);
    press_key(UIQuestReward_PressKey, KEYSET_OK, 0);
    press_key(UIQuestReward_ReleaseKey, KEYSET_OK, 0);
    press_key(UIQuestReward_PressKey, KEYSET_RIGHT, 1);
    press_key(UIQuestReward_PressKey, KEYSET_OK, 1);
    press_key(UIQuestReward_ReleaseKey, KEYSET_OK, 1);
    CHECK(UIQuestReward_IsDescOn());
    CHECK(MATH_GetRandomSeed() == nSeed); /* looking changes nothing */
    pItem = UIDesc_GetData();
    CHECK_EQ(ITEM_GetID(pItem), 609);
    press_key(UIQuestReward_PressKey, KEYSET_RIGHT, 1); /* the next one at once */
    pItem = UIDesc_GetData();
    CHECK_EQ(ITEM_GetID(pItem), 610);
    CHECK_EQ(count_free_items(), nPool - 1);
    press_key(UIQuestReward_ReleaseKey, KEYSET_BACK, 1);
    CHECK(!UIQuestReward_IsDescOn());
    press_key(UIQuestReward_ReleaseKey, KEYSET_BACK, 0); /* now it closes the window */
    CHECK_EQ(count_free_items(), nPool);
    UIQuestReward_Destroy();
    TouchHandle_DeleteControl(pBase);
}

/* Luna's quest is not in the tables of the files */
static void test_fairy_quest(void)
{
    const int nQuestID = EXTRAQUEST_GetID();
    const int nTables = 507; /* quests in the files */
    const int64_t nMoney = INVEN_GetMoney();
    uint8_t aNew[1024], aOld[1024];
    int nNew, nOld;
    char szText[2048];

    CHECK_EQ(nQuestID, nTables);
    CHECK_EQ(QUESTINFOBASE_nRecordCount, nTables + 2); /* and that of trial.h */
    CHECK_EQ(QUESTGROUPBASE_nRecordCount, 262);
    CHECK_EQ(QUESTCOMPLETEBASE_nRecordCount, 516);
    CHECK(strcmp(MEMORYTEXT_GetText(QUESTINFOBASE_GET(nQuestID)->nNameText), "A Light in the Grass") == 0);
    CHECK(MEMORYTEXT_GetText(MEMORYTEXT_EXTRA_END) == NULL);

    /* she has it for everybody, as the only thing */
    QUESTSYSTEM_Initialize();
    FAIRY_Initialize();
    CHECK_EQ(CHARSYSTEM_GetInfoStateFromQuest(EXTRAQUEST_LUNA, nQuestID), 3);
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(EXTRAQUEST_LUNA), 1);
    CHECK(NPCTASKLIST_Create() && NPCSYSTEM_MakeFunctionList(EXTRAQUEST_LUNA));
    CHECK(NPCTASKLIST_nCount == 1 && NPCTASKLIST_GetSlot(0)->nID == nQuestID);
    NPCTASKLIST_Destroy();

    /* a file of an older version ends two quests earlier */
    QUESTSYSTEM_pState[2] = QUESTSTATE_ENDED;
    QUESTSYSTEM_pState[nTables - 1] = QUESTSTATE_ENDED;
    QUESTINFOBASE_nRecordCount -= 2;
    nOld = SAVE_SaveQuest(aOld);
    QUESTINFOBASE_nRecordCount += 2;
    QUESTSYSTEM_Initialize();
    CHECK(SAVE_LoadQuest(aOld));
    CHECK_EQ(QUESTSYSTEM_pState[2], QUESTSTATE_ENDED);
    CHECK_EQ(QUESTSYSTEM_pState[nTables - 1], QUESTSTATE_ENDED);
    CHECK(QUESTSYSTEM_IsReadyToBegin(nQuestID));

    /* begin, give up, begin again */
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_GOING), 0);
    CHECK(UIPopupMsg_bOn);
    UIPopupMsg_Free();
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_NONE), 0);
    CHECK_EQ(QUESTSYSTEM_nCount, 0);
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_GOING), 0);
    UIPopupMsg_Free();
    CHECK(QUESTSYSTEM_MakeGroupDesc(QUESTINFOBASE_GET(nQuestID)->nGroupID, szText));
    CHECK(strstr(szText, "Slime: 0/8") != NULL);

    /* slimes of all kinds, but nobody else; in the middle to a file and back */
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 66, 0); /* a wolf */
    for (int i = 0; i < 4; i++)
        QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, i % 2 ? 63 : 223, 0);
    CHECK_EQ(QUESTSYSTEM_FindQuest(nQuestID)->aCount[0], 4);
    nNew = SAVE_SaveQuest(aNew);
    CHECK_EQ(nNew, nOld + 11); /* the one that goes on; the 509th needs another byte */
    QUESTSYSTEM_Initialize();
    CHECK(SAVE_LoadQuest(aNew));
    CHECK_EQ(QUESTSYSTEM_pState[nQuestID], QUESTSTATE_GOING);
    CHECK_EQ(QUESTSYSTEM_FindQuest(nQuestID)->aCount[0], 4);
    for (int i = 0; i < 4; i++) {
        CHECK_EQ(QUESTSYSTEM_pState[nQuestID], QUESTSTATE_GOING);
        QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, i % 2 ? 101 : 541, 0);
    }
    CHECK_EQ(QUESTSYSTEM_pState[nQuestID], QUESTSTATE_READY);
    CHECK_EQ(CHARSYSTEM_GetInfoStateFromQuest(EXTRAQUEST_LUNA, nQuestID), 5);

    CHECK(!FAIRY_Has(FAIRY_BLUE));
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(nQuestID, QUESTSTATE_ENDED), 0);
    CHECK(UIPopupMsg_bOn && UIPopupMsg_i32Param == 100);
    UIPopupMsg_Free();
    CHECK(FAIRY_Has(FAIRY_BLUE) && FAIRY_GetActive() == FAIRY_BLUE);
    CHECK_EQ(INVEN_GetMoney() - nMoney, 100);
    CHECK(QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_ENDED && !QUESTSYSTEM_IsReadyToBegin(nQuestID));

    /* the tables come back as they were, and it can be done again */
    TRIAL_DestroyQuest(); /* its rows come behind */
    EXTRAQUEST_Destroy();
    CHECK_EQ(QUESTINFOBASE_nRecordCount, nTables);
    CHECK_EQ(EXTRAQUEST_GetTarget(5, 63), 63);
    EXTRAQUEST_Create();
    EXTRAQUEST_Create();
    CHECK_EQ(QUESTINFOBASE_nRecordCount, nTables + 1);
    CHECK_EQ(EXTRAQUEST_GetID(), nQuestID);
    TRIAL_CreateQuest();
    QUESTSYSTEM_Initialize();
    FAIRY_Initialize();
}

static void test_quest_text(void)
{
    char szText[1024];

    QUESTSYSTEM_Initialize();
    QUESTSYSTEM_ChangeQuestState(2, QUESTSTATE_GOING);
    CHECK_EQ(QUESTSYSTEM_MakeDetailInfo(2, szText), strlen(szText));
    CHECK(strcmp(szText, "$R&NEarl Grafton: 0/1$B") == 0);
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, 55, 0);
    CHECK_EQ(QUESTSYSTEM_pState[2], QUESTSTATE_READY);
    QUESTSYSTEM_MakeDetailInfo(2, szText);
    CHECK(strcmp(szText, "$S&NEarl Grafton: 1/1$B") == 0);
    QUESTSYSTEM_Initialize();
}

/* offline: three texts are shorter, in every language */
static void test_offline_text(void)
{
    static const char *const aszFile[] = { "memorytext.dat", "memorytext_de.dat", "memorytext_fr.dat", "memorytext_jp.dat",
                                           "memorytext_zhhans.dat", "memorytext_zhhant.dat", "memorytext_en.dat" };

    for (size_t i = 0; i < sizeof aszFile / sizeof aszFile[0]; i++) {
        MEMORYTEXT_Destroy();
        MEMORYTEXT_Create(aszFile[i]);
        printf("%s: %s | %s | %s\n", aszFile[i], MEMORYTEXT_GetText(35309), MEMORYTEXT_GetText(35329),
               MEMORYTEXT_GetText(35487));
        CHECK(strstr(MEMORYTEXT_GetText(35487), "Data Backup") == NULL);
    }
    CHECK(strcmp(MEMORYTEXT_GetText(35309), "Save, Game Menu") == 0);
    CHECK(strstr(MEMORYTEXT_GetText(35329), "cash") == NULL);
}

static void test_npc(void)
{
    CHECK_EQ(NPCSYSTEM_GetFuncID(5), NPCFUNC_REST);
    CHECK_EQ(NPCSYSTEM_GetFuncID(428), NPCFUNC_MIX);
    CHECK_EQ(NPCSYSTEM_GetFuncID(618), NPCFUNC_REVIVE);
    CHECK_EQ(NPCSYSTEM_GetFuncID(41), -1);
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(5), 0);  /* the innkeeper says something */
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(41), 2); /* a soldier */

    CHECK(NPCTASKLIST_Create());
    CHECK(NPCSYSTEM_MakeFunctionList(5));
    CHECK_EQ(NPCTASKLIST_nCount, 1);
    CHECK(NPCTASKLIST_GetSlot(0)->nType == NPCTASK_FUNCTION && NPCTASKLIST_GetSlot(0)->nID == NPCFUNC_REST);
    CHECK(NPCTASKLIST_pDescText != NULL && strncmp(NPCTASKLIST_pDescText, "A warm and cozy bed", 19) == 0);
    NPCTASKLIST_Destroy();

    CHECK(NPCTASKLIST_Create());
    CHECK(NPCSYSTEM_MakeFunctionList(351));
    CHECK_EQ(NPCTASKLIST_nCount, 1);
    CHECK(NPCTASKLIST_GetSlot(0)->nType == NPCTASK_QUEST && NPCTASKLIST_GetSlot(0)->nID == 157);
    NPCTASKLIST_Destroy();
}

static int queue_is(int a, int b, int c, int d, int e)
{
    return pretutorialstate[0] == a && pretutorialstate[1] == b && pretutorialstate[2] == c &&
           pretutorialstate[3] == d && pretutorialstate[4] == e;
}

static void test_tutorial(void)
{
    TutorialStart();
    CHECK_EQ(tutorialstate, TUTORIAL_MOVE);
    CHECK(queue_is(99, 99, 99, 99, 99));
    CHECK_EQ(Tutorialgetstate(), TUTORIAL_NONE); /* offline: TUTORIAL_2, the shop */
    Tutorialaddstate(5); /* the first lessons do not wait */
    CHECK(queue_is(99, 99, 99, 99, 99));
    for (int i = 6; i <= 11; i++)
        Tutorialaddstate(i);
    CHECK(queue_is(11, 10, 9, 8, 7));
    Tutorialaddstate(9); /* it waits already */
    CHECK(queue_is(11, 10, 9, 8, 7));
    TutorialDelstate(9);
    CHECK(queue_is(11, 10, 8, 7, 99));
    CHECK_EQ(Tutorialgetstate(), 11);
    CHECK(queue_is(10, 8, 7, 99, 99));

    /* the file of the slot */
    tutorialsaveslot = 1;
    tutorialstate = TUTORIAL_BARRICADE;
    t_hpsaveinfo = 1;
    t_dealersaveinfo = 1;
    CHECK(Tutorialchecksave());
    TutorialStart();
    CHECK(t_hpsaveinfo == 0 && queue_is(99, 99, 99, 99, 99));
    CHECK(Tutorialcheckload());
    CHECK(queue_is(13, 10, 8, 7, 99));
    CHECK(t_hpsaveinfo == 1 && t_levelupsaveinfo == 0 && t_inappitemsaveinfo == 0 && t_barricadesaveinfo == 0 &&
          t_dealersaveinfo == 1 && t_inappmarketinfo == 0);
    tutorialsaveslot = 2;
    CHECK(!Tutorialcheckload());
    tutorialsaveslot = SAVE_SLOT_COUNT; /* one too many */
    CHECK(!Tutorialchecksave());
    TutorialAllfiledelete();
    tutorialsaveslot = 1;
    CHECK(!Tutorialcheckload());
}

/* ---- the window ------------------------------------------------------------------------- */

static void PressButton(ControlObject *pButton)
{
    ((CONTROLBUTTON *)ControlObject_GetData(pButton))->fpExecute(pButton);
}

static int Test_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    if (!GRP_Initialize())
        return -1;
    GRPX_CreateFont();
    COLOR_Initialize();
    MATH_SetRandom(1234);
    CHECK(APPINFO_Initialize());
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    CHECK(FILEPACK_Create());
    for (int i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(SNASYS_Create());
    SNASYS_CreateGroup(1); /* icons */
    IMGSYS_Load();
    for (int i = 0; i < 5; i++)
        UI_SetButtonImgGroup(i, IMGSYS_UI_BUT_ENG_001 + i);
    CHECK(RES_MoveToFileEx("eventdata.dat", 1)); /* installed at the first start */
    test_create_char_systems();
    MAPSYSTEM_Create();
    TouchHandle_Create();
    CHECK(InputLayer_Create() != NULL);

    test_event_data();
    make_hero(CHAR_CLASS_PRIEST);
    test_conditions();
    test_kill_quest();
    test_shared_kill();
    test_collect_quest();
    test_other_quests();
    test_extra_rewards();
    test_choice_reward();
    test_reward_list();
    test_fairy_quest();
    test_quest_text();
    test_offline_text();
    test_npc();
    test_tutorial();

    UIRollDice_CreateBaseControl(InputLayer_GetMenu());
    UIRollDice_Free(0); /* UIEquip_Enter does this */
    CHECK(!UIRollDice_IsOn());
    UIRollDice_Create();
    CHECK(UIRollDice_IsOn());
    /* the roll takes a die; the button is off when it was the last one */
    CHECK(INVEN_SaveItemData(STATUSDICE_GetItemID(), 2));
    PressButton(UIRollDice_Buttons[0]);
    CHECK_EQ(INVEN_GetItemCount(STATUSDICE_GetItemID()), 1);
    CHECK(ControlObject_GetActive(UIRollDice_Buttons[0]) == CONTROL_ACTIVE_ON && (STATUSDICE_nInfo & 1));
    PressButton(UIRollDice_Buttons[0]);
    CHECK_EQ(INVEN_GetItemCount(STATUSDICE_GetItemID()), 0);
    CHECK(ControlObject_GetActive(UIRollDice_Buttons[0]) == CONTROL_ACTIVE_OFF);
    return 0;
}

static void Test_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
    GRP_Clear(24, 32, 64);
    SGL_FrameBufferToScreen();
    UIRollDice_Draw();
    tutorialstate = TUTORIAL_MOVE;
    TutorialDescription();
    SGL_Flush();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = { 0 };
    char szPath[1024];
    FILE *f;
    int nResult;

    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/eventdata.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_event";
    app.init = Test_Init;
    app.update = Test_Update;
    nResult = plat_run(&app, &cfg);
    if (nResult == 0 && s_nFailed == 0)
        printf("event: all checks passed\n");
    return nResult != 0 ? nResult : s_nFailed != 0;
}
