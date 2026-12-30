/* test_achievements.c - the achievements (src/game/sys/achievements.c), their screen and the
 * notice in play (src/game/menu/achievementmenu.c) on the original tables and pictures.
 *
 *   test_achievements --data RAW_DIR --save DIR --frames 3 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". The picture shows the list. Exits 77 (skipped) when
 * RAW_DIR has no packs. */
#include "game/char/fairy.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/file.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/draw/draw_extern.h"
#include "game/draw/imgsys.h"
#include "game/event/event.h"
#include "game/event/quest.h"
#include "game/hud/hud.h"
#include "game/item/item.h"
#include "game/item/item_extern.h"
#include "game/menu/achievementmenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/achievements.h"
#include "game/sys/color.h"
#include "game/sys/hub.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/securevar.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "platform/cs/cs.h"
#include "platform/platform.h"
#include "test_platform.h"

#include <stdio.h>
#include <string.h>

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

/* ---- the game up to a new hero on a map -------------------------------------------------- */

static int StartGame(int nWidth, int nHeight)
{
    /* startClet and StartCletProcess without their timers */
    test_platform_init(nWidth, nHeight);
    SGL_grpInitialize((void *)(intptr_t)OriginalDisplay_Info.nWidth,
                      (void *)(intptr_t)OriginalDisplay_Info.nHeight, NULL);
    MEM_Create();
    CHECK(APPINFO_Initialize());
    GRPX_ReSetClip();
    GMAELOADER_LanguageSetting();
    IMGSYS_LoadTitleImg();
    CHECK(GRP_Initialize());
    COLOR_Initialize();
    FONT_Load();
    GRPX_Init();
    KEYSYSTEM_Create(0);
    POPUPSTATE_Create(5);
    UI_PopupProcessCreate();
    SecureVariableInit();
    UIPlay_CreateMiniMapMemory();
    STATE_EnterInit();
    for (int i = 0; i < 400 && INITSTATE_nState != INITSTATE_DONE; i++) {
        STATE_ProcessInit();
        if (INITSTATE_nState == INITSTATE_ERROR)
            break;
    }
    CHECK_EQ(INITSTATE_nState, INITSTATE_DONE);
    if (s_nFailed != 0)
        return 0;

    MATH_SetRandom(1);
    InputLayer_Create(); /* as the main menu; the opening scene hangs its buttons there */
    GAME_StartNewGame(0, 0, "Tester");
    CHECK(PLAYER_pMainPlayer != NULL);
    if (PLAYER_pMainPlayer == NULL)
        return 0;
    GAMESTATE_bNewGame = 0; /* or the class selection would be put away first */
    STATE_Set(STATE_GAME);
    STATE_NextStartProcess(); /* makes the controls */
    CHECK(UIPlay_GetInstance() != NULL);
    MAP_nID = -1;
    MAP_Load(20, 0);
    CHECK_EQ(MAP_nID, 20);
    PLAYER_pMainPlayer->nX = 408;
    PLAYER_pMainPlayer->nY = 200;
    CHAR_SetSituation(PLAYER_pMainPlayer, CHAR_STATE_NORMAL);
    GAMESTATE_SetState(GAMESTATE_PLAY);
    PLAYER_MakeShortcut(PLAYER_pMainPlayer);
    return 1;
}

/* ---- helpers ------------------------------------------------------------------------------ */

static void Forget(void)
{
    CS_fsRemove(ACHIEVEMENTS_FILE, 1);
    ACHIEVEMENTS_Load();
}

/* The number of achievements in the notices */
static int CountNotices(int *pnNotices)
{
    int nID, nCount, nSum = 0;

    *pnNotices = 0;
    while (ACHIEVEMENTS_TakeNotice(&nID, &nCount)) {
        CHECK(nID >= 0 && nID < ACHIEVEMENT_COUNT);
        nSum += nCount;
        ++*pnNotices;
    }
    return nSum;
}

static int ReadFile(uint8_t *pData, int nMax)
{
    const int hFile = FILE_Open(ACHIEVEMENTS_FILE, 1, 1);
    int nSize;

    if (hFile < 0)
        return -1;
    nSize = FILE_GetSizeFromHandle(hFile);
    CHECK(nSize <= nMax && FILE_Read(hFile, pData, nSize) == nSize);
    FILE_Close(hFile);
    return nSize;
}

static void WriteFile(const uint8_t *pData, int nSize)
{
    const int hFile = FILE_Open(ACHIEVEMENTS_FILE, 4, 1);

    CHECK(hFile >= 0);
    CHECK(nSize == 0 || FILE_Write(hFile, pData, nSize) == nSize);
    FILE_Close(hFile);
}

/* ---- checks ------------------------------------------------------------------------------- */

static void CheckTable(void)
{
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        const ACHIEVEMENT *pInfo = ACHIEVEMENTS_Get(i);

        CHECK(pInfo->szTitle != NULL && pInfo->szText != NULL && pInfo->nGoal > 0);
        CHECK(pInfo->nCounter != ACHIEVEMENTCOUNT_NONE || pInfo->nGoal == 1);
        CHECK(IMGSYS_GetLoc(pInfo->nImage, pInfo->nLoc) != NULL);
        /* it has to fit into the narrowest list */
        CHECK(GRPX_GetTextWidthWithFont(pInfo->szTitle, (int)strlen(pInfo->szTitle), 1) < 480);
        CHECK(GRPX_GetTextWidthWithFont(pInfo->szText, (int)strlen(pInfo->szText), 0) < 540);
    }
}

static void CheckOnce(void)
{
    /* all that the original calls */
    static const char *const aszStore[] = {"Aw", "BA", "BQ", "FQ", "Fg", "GQ", "Gg", "HA", "HQ"};
    uint8_t aData[2048];
    char szID[32];
    int nNotices;

    Forget();
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
    CHECK_EQ(ReadFile(aData, sizeof aData), -1);
    UnlockAchievement("CgkI18jg34wPEAIQHQ");
    UnlockAchievement("CgkI18jg34wPEAIQHQ");
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_DICE);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_DICE));
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 1);
    CHECK_EQ(CountNotices(&nNotices), 1);
    CHECK(ReadFile(aData, sizeof aData) > 0); /* at once */

    Forget();
    UnlockAchievement("no such one");
    ACHIEVEMENTS_Unlock(-1);
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_COUNT);
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
    for (int i = 0; i < (int)(sizeof aszStore / sizeof aszStore[0]); i++) {
        snprintf(szID, sizeof szID, "CgkI18jg34wPEAIQ%s", aszStore[i]);
        UnlockAchievement(szID);
        CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), i + 1);
    }
    CHECK_EQ(CountNotices(&nNotices), 9); /* none is lost */
    CHECK(nNotices <= 4);
}

static void CheckCounts(void)
{
    enum { MONSTER = 55, SPIDER = 10, BOX = 1 };
    CHAR *pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, MONSTER);
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, SPIDER);
    const int nTeam = pMonster != NULL ? pMonster->nTeam : 0;
    int nNotices;

    CHECK(pBoss != NULL && pMonster != NULL);
    if (pBoss == NULL || pMonster == NULL)
        return;
    CHECK(MASTERMODE_IsBoss(pBoss) && !MASTERMODE_IsBoss(pMonster));
    Forget();
    pMonster->nID = BOX;
    AchievementOnKillEnemy(pMonster);
    pMonster->nID = SPIDER;
    pMonster->nTeam = CHAR_TEAM_PARTY;
    AchievementOnKillEnemy(pMonster);
    pMonster->nTeam = (uint8_t)nTeam;
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_100), 0);
    for (int i = 0; i < 99; i++)
        AchievementOnKillEnemy(pMonster);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_100), 99);
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
    AchievementOnKillEnemy(pBoss);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_KILL_100) && ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_BOSS_1));
    CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_MASTER_BOSS));
    AchievementOnKillEnemy(pMonster);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_100), 100);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_1000), 101);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_BOSS_10), 1);
    CHECK_EQ(CountNotices(&nNotices), 2);
    MASTERMODE_Set(1);
    AchievementOnKillEnemy(pBoss);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_MASTER_BOSS));
    ACHIEVEMENTS_OnEventEnd(558);
    CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENDING));
    ACHIEVEMENTS_OnEventEnd(559);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENDING) && ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_MASTER_ENDING));
    MASTERMODE_Set(0);
    for (int i = 0; i < 10; i++)
        ACHIEVEMENTS_OnCraft();
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_CRAFT));
    AchievementOnKillEnemy(pMonster);

    /* all of it is still there the next time */
    CHECK(ACHIEVEMENTS_Save());
    ACHIEVEMENTS_Load();
    CHECK_EQ(CountNotices(&nNotices), 0);
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 6);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_10000), 103);
    CHARSYSTEM_Free(pBoss);
    CHARSYSTEM_Free(pMonster);
}

/* The one of CheckCounts, with every byte wrong once and cut off everywhere */
static void CheckDamagedFile(void)
{
    static uint8_t aData[2048], aBad[2048];
    const int nSize = ReadFile(aData, sizeof aData);

    CHECK(nSize > 0);
    memset(aBad, 0xff, sizeof aBad);
    WriteFile(aBad, sizeof aBad);
    ACHIEVEMENTS_Load();
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
    for (int i = 0; i < nSize; i++) {
        memcpy(aBad, aData, (size_t)nSize);
        aBad[i] ^= 0x41;
        WriteFile(aBad, nSize);
        ACHIEVEMENTS_Load();
        CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
        CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_KILL_10000), 0);
        WriteFile(aData, i);
        ACHIEVEMENTS_Load();
        CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);
    }
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_JEWEL); /* it goes on from there */
    ACHIEVEMENTS_Load();
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 1);
    WriteFile(aData, nSize);
    ACHIEVEMENTS_Load();
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 6);
}

/* A hero from before there were achievements */
static void CheckOldHero(void)
{
    ITEM *pItem = ITEMPOOL_Allocate();
    int nNotices, nID, nCount;

    CHAR_SetLevel(PLAYER_pMainPlayer, 55);
    INVEN_SetMoney(250000);
    QUESTSYSTEM_pState[2] = QUESTSTATE_ENDED;
    QUESTSYSTEM_pState[36] = QUESTSTATE_GOING;
    CHECK(pItem != NULL);
    if (pItem == NULL)
        return;
    pItem->nUID = APPINFO_AllocateItemUID();
    pItem->nInfo = (uint16_t)(77 << 6);
    pItem->nValue = 100 << 25;
    pItem->nEnchant = 9 << 6;
    for (int i = 0; i < INVEN_SLOT_COUNT; i++) {
        if (INVEN_pItem[0][i] == NULL) {
            INVEN_pItem[0][i] = pItem;
            break;
        }
    }
    SAVE_bSaveFlag = 1; /* as GAME_Initialize */
    CHECK(SAVE_Save());
    Forget();
    CHECK_EQ(ACHIEVEMENTS_GetUnlockedCount(), 0);

    GAME_Initialize();
    CHECK(SAVE_Load());
    CHECK(PLAYER_pMainPlayer != NULL && PLAYER_pMainPlayer->nLevel == 55);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_LEVEL_10) && ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_LEVEL_30) &&
          ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_LEVEL_50) && !ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_LEVEL_70));
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_GRAFTON) && !ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_YIRZUCH));
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENCHANT_8) && !ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENCHANT_12));
    CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENDING));
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_GOLD), 250000);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_LEVEL_70), 55);
    CHECK_EQ(ACHIEVEMENTS_GetProgress(ACHIEVEMENT_QUEST), 1);
    /* one notice for all of them */
    CHECK(ACHIEVEMENTS_TakeNotice(&nID, &nCount));
    CHECK_EQ(nCount, ACHIEVEMENTS_GetUnlockedCount());
    CHECK_EQ(CountNotices(&nNotices), 0);
    /* and nothing new when it is loaded again */
    ACHIEVEMENTS_Load();
    CHECK(SAVE_Load());
    CHECK_EQ(CountNotices(&nNotices), 0);
    INVEN_SetMoney(1000000);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_GOLD));
    INVEN_SetMoney(5);
    CHECK_EQ(CountNotices(&nNotices), 1);
}

/* The companions of the story wear yellow and purple things that nobody can take: they are not
 * the player's */
static void CheckCompanions(void)
{
    static const int aNPC[] = {249, 509, 510, 599, 587}; /* Olaf, the stranger, Azad, Portia, Shin */
    ITEM *pItem;
    int nNotices;

    for (size_t i = 0; i < sizeof aNPC / sizeof aNPC[0]; i++) {
        CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_NPC, aNPC[i]);
        int nPurple = 0;

        CHECK(pChar != NULL && PARTY_IncludeEvent(pChar));
        if (pChar == NULL)
            return;
        for (int j = 0; j < CHAR_EQUIP_COUNT; j++) {
            pItem = CHAR_GetEquipItem(pChar, j);
            nPurple += pItem != NULL && ITEMSYSTEM_GetRarity(pItem) == 4;
        }
        CHECK(nPurple > 0);
        Forget();
        ACHIEVEMENTS_Check(); /* as each time the game is saved */
        CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_EPIC));
        CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_UNIQUE));
        CHECK(PARTY_ExcludeEvent(pChar));
        CHARSYSTEM_Free(pChar);
    }

    /* what the hero wears counts, */
    Forget();
    pItem = ITEMSYSTEM_CreateItem(124); /* Heathen's Mace */
    CHECK(pItem != NULL && CHAR_GetEquipItem(PLAYER_pMainPlayer, CHAR_EQUIP_RING2) == NULL);
    CHAR_SetEquipItem(PLAYER_pMainPlayer, CHAR_EQUIP_RING2, pItem);
    ACHIEVEMENTS_Check();
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_EPIC));
    CHECK(!ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_UNIQUE));
    CHAR_ResetEquipItem(PLAYER_pMainPlayer, CHAR_EQUIP_RING2);
    /* and what comes into the bags, by its own grade only */
    Forget();
    for (int nGrade = 0; nGrade < 10; nGrade++) {
        ITEM_SetGrade(pItem, nGrade);
        ACHIEVEMENTS_OnItem(pItem);
    }
    CHECK_EQ(CountNotices(&nNotices), 0);
    ITEM_SetGrade(pItem, 11);
    ACHIEVEMENTS_OnItem(pItem);
    CHECK(ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_EPIC));
    CHECK_EQ(CountNotices(&nNotices), 1);
    ITEMPOOL_Free(pItem);
    Forget();
}

static void CheckNotice(void)
{
    int nFrames = 0;

    Forget();
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_EPIC);
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_JEWEL);
    CHECK(!ACHIEVEMENTMENU_IsNoticeShown());
    UIPlayPorting_bDrawFlag = 0; /* no display: it waits */
    GAMESTATE_DrawPlay();
    CHECK(!ACHIEVEMENTMENU_IsNoticeShown());
    UIPlayPorting_bDrawFlag = 1;
    do {
        GAMESTATE_DrawPlay();
        nFrames++;
    } while ((ACHIEVEMENTMENU_IsNoticeShown() || nFrames < 60) && nFrames < 1000);
    CHECK_EQ(nFrames, 100); /* one after the other */
}

/* ---- the title ------------------------------------------------------------------------------- */

static void Frame(void)
{
    UI_PopupProcess();
    if (POPUPSTATE_Exist())
        POPUPSTATE_Process();
    else
        STATE_ProcessMainMenu();
}

static void Touch(int nType, int64_t x, int64_t y)
{
    const TOUCHPOINT point = {x, y, 0};

    if (POPUPSTATE_Exist())
        CHECK(POPUPSTATE_Event(nType, (intptr_t)&point, 0));
    else
        TouchHandle_Event(InputLayer_GetRoot(), nType, &point, NULL);
}

static void Tap(int64_t x, int64_t y)
{
    KEY_usingInputCategory = 1;
    Touch(CONTROL_INPUT_PRESS, x, y);
    Touch(CONTROL_INPUT_RELEASE, x, y);
    Frame();
}

static void PressKey(int nRow)
{
    KEY_nCode = KEYSET_nData[nRow][0];
    KEY_bPressed = 1;
    if (POPUPSTATE_Exist())
        POPUPSTATE_Event(CONTROL_INPUT_KEYPRESS, KEY_nCode, 0);
    else
        STATE_PressKeyMainMenu(KEY_nCode);
    KEY_bPressed = 0;
    Frame();
}

static ControlObject *FindOfType(ControlObject *pParent, int nUserType)
{
    for (int i = 0; i < ControlObject_GetCount(pParent); i++) {
        ControlObject *pChild = ControlObject_GetChild(pParent, (unsigned)i);
        ControlObject *pFound = ControlObject_GetUserType(pChild) == nUserType ? pChild : FindOfType(pChild, nUserType);

        if (pFound != NULL)
            return pFound;
    }
    return NULL;
}

static int64_t GetScrollPos(void)
{
    ControlObject *pScroll = FindOfType(InputLayer_GetMenu(), CONTROL_USERTYPE_SCROLL);

    CHECK(pScroll != NULL);
    return pScroll != NULL ? ((const CONTROLSCROLL *)ControlObject_GetData(pScroll))->nPos : 1;
}

static void CheckTitle(void)
{
    const int nX = SGL_GetScreenWidth() - 52, nMidX = SGL_GetScreenWidth() / 2;
    int64_t nPos;

    STATE_Set(STATE_MAINMENU);
    STATE_NextStartProcess();
    Frame();
    CHECK(!POPUPSTATE_Exist());
    Tap(nX, 50);
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_ACHIEVEMENTS);
    CHECK_EQ(GetScrollPos(), 0);

    /* with the finger, to the end and no further */
    Touch(CONTROL_INPUT_PRESS, nMidX, 500);
    for (int y = 480; y >= 200; y -= 20) {
        Touch(CONTROL_INPUT_MOVE, nMidX, y);
        Frame();
    }
    nPos = GetScrollPos();
    CHECK(nPos < -150);
    Touch(CONTROL_INPUT_RELEASE, nMidX, 200);
    CHECK(POPUPSTATE_Exist());
    for (int i = 0; i < ACHIEVEMENT_COUNT + 5; i++)
        PressKey(KEYSET_DOWN);
    nPos = GetScrollPos();
    CHECK(nPos < -2000);
    PressKey(KEYSET_DOWN);
    CHECK_EQ(GetScrollPos(), nPos);
    PressKey(KEYSET_UP);
    CHECK(GetScrollPos() > nPos);

    PressKey(KEYSET_BACK);
    CHECK(!POPUPSTATE_Exist());
    ShowAchievements();
    Frame();
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_ACHIEVEMENTS);
    Tap(36, 50); /* the back button */
    CHECK(!POPUPSTATE_Exist());
    Tap(52, 50); /* the gear is still in its corner */
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_OPTION_MMENU);
    PressKey(KEYSET_BACK);
    CHECK(!POPUPSTATE_Exist());

    /* the fairies: only one that is there can be called; a second tap sends it away */
    FAIRY_Initialize();
    FAIRY_Give(FAIRY_BLUE);
    FAIRY_Give(FAIRY_GOLD);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_FAIRIES);
    Frame();
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_FAIRIES);
    Tap(nMidX - 100, 350); /* gold, the first of the second row */
    CHECK_EQ(FAIRY_GetActive(), FAIRY_GOLD);
    Tap(nMidX + 100, 350); /* pink */
    CHECK_EQ(FAIRY_GetActive(), FAIRY_GOLD);
    Tap(nMidX - 100, 350);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_NONE);
    PressKey(KEYSET_UP);
    PressKey(KEYSET_OK);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_BLUE);
    /* the row below: whether they collect things, and the potion to both sides, round and round */
    Tap(nMidX - 100, 580);
    CHECK(!FAIRY_IsLooting());
    Tap(nMidX - 100, 580);
    CHECK(FAIRY_IsLooting());
    CHECK_EQ(FAIRY_GetPotion(), FAIRY_POTION_AUTO);
    Tap(nMidX + 350, 580);
    CHECK_EQ(FAIRY_GetPotion(), 5);
    Tap(nMidX + 350, 580);
    CHECK_EQ(FAIRY_GetPotion(), 6);
    for (int i = 0; i < 3; i++)
        Tap(nMidX + 40, 580);
    CHECK_EQ(FAIRY_GetPotion(), 14); /* the elixir, only when it is chosen */
    Tap(nMidX + 350, 580);
    CHECK_EQ(FAIRY_GetPotion(), FAIRY_POTION_AUTO);
    for (int i = 0; i < 4; i++)
        PressKey(KEYSET_DOWN); /* stays in the last row */
    PressKey(KEYSET_OK);
    CHECK(FAIRY_IsLooting());
    CHECK_EQ(FAIRY_GetPotion(), 5); /* where the last tap was */
    PressKey(KEYSET_LEFT);
    PressKey(KEYSET_OK);
    CHECK(!FAIRY_IsLooting());
    CHECK_EQ(FAIRY_GetActive(), FAIRY_BLUE);
    PressKey(KEYSET_BACK);
    CHECK(!POPUPSTATE_Exist());
    ShowAchievements(); /* for the picture */
    Frame();
}

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    if (!StartGame(w, h))
        return -1;
    CheckTable();
    CheckOnce();
    CheckCounts();
    CheckDamagedFile();
    CheckCompanions();
    CheckNotice();
    CheckOldHero();
    CheckTitle();
    return s_nFailed != 0 ? -1 : 0;
}

static void Scene_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
    Frame();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = {0};
    char szPath[1024];
    FILE *f;
    int nResult;

    setvbuf(stdout, NULL, _IONBF, 0);
    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_achievements";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    if (s_nFailed == 0 && nResult == 0)
        printf("test_achievements: ok\n");
    return s_nFailed != 0 ? 1 : nResult;
}
