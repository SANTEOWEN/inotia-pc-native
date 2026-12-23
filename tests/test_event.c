/* test_event.c - events, quests, NPC tasks and the tutorial (src/game/event), as
 * far as they run without a display. Works in ./test_event_dir.
 *   test_event RAW_DIR
 * RAW_DIR is the output of "assetx --raw"; exits 77 (skipped) without it. The
 * numbers come from the tables of game.dat and eventdata.dat, read with a script
 * of their own, and from the disassembly. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/event/event.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/tutorial.h"
#include "game/item/item.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "platform/core_os.h"
#include "platform/vfs.h"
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
    CHECK_EQ(EVTSYSTEM_GetTalkEvent(240), -1);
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
    CHECK_EQ(QUESTSYSTEM_ChangeQuestState(507, QUESTSTATE_GOING), 2); /* there are 507 */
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
    CHECK_EQ(Tutorialgetstate(), TUTORIAL_2);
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
    tutorialsaveslot = 4; /* there are four */
    CHECK(!Tutorialchecksave());
    TutorialAllfiledelete();
    tutorialsaveslot = 1;
    CHECK(!Tutorialcheckload());
}

int main(int argc, char **argv)
{
    const char *szDir = "test_event_dir";
    char szPath[1024];
    FILE *f;

    snprintf(szPath, sizeof szPath, "%s/eventdata.dat", argc > 1 ? argv[1] : ".");
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (system("rm -rf test_event_dir") != 0)
        fprintf(stderr, "could not clear %s\n", szDir);
    core_os_mkdir(szDir);
    vfs_init(argv[1], szDir);
    test_platform_init(0, 0);
    MEM_Create();
    MATH_SetRandom(1234);
    CHECK(APPINFO_Initialize());
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    test_create_char_systems();
    MAPSYSTEM_Create();

    test_event_data();
    make_hero(CHAR_CLASS_PRIEST);
    test_conditions();
    test_kill_quest();
    test_collect_quest();
    test_other_quests();
    test_quest_text();
    test_npc();
    test_tutorial();

    if (s_nFailed != 0) {
        fprintf(stderr, "test_event: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_event: ok\n");
    return 0;
}
