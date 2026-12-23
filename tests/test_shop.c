/* test_shop.c - the shop screens (src/game/shop) in the running game.
 *
 *   test_shop --data RAW_DIR --save DIR --frames 1 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Starts the game as main.c does, goes
 * from the main menu straight into a new game, opens each screen the way the
 * NPC's menu does and works it with key and touch events from the queue the
 * platform layer fills. Next to out.png every screen is saved as
 * out_<name>.png. INOTIA_TEST_SHOP names one part to run. Exits 77 (skipped)
 * when RAW_DIR has no packs. */
#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/char/char_extern.h"
#include "game/core/appinfo.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/item/mixsystem.h"
#include "game/menu/menu.h"
#include "game/shop/dealsystem.h"
#include "game/shop/money.h"
#include "game/shop/shop_extern.h"
#include "game/shop/uiinputitemcount.h"
#include "game/shop/uimercenary.h"
#include "game/shop/uimix.h"
#include "game/shop/uistore.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/cal.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uiporting.h"
#include "game/ui/uidesc.h"
#include "platform/gles1_compat.h"
#include "platform/platform.h"
#include "platform/screenshot.h"
#include "cs_internal.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int         s_nFailed;
static const char *s_szShot;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)
#define CHECK_EQ(value, expected)                                                        \
    do {                                                                                 \
        long long v_ = (long long)(value);                                               \
        long long e_ = (long long)(expected);                                            \
        if (v_ != e_) {                                                                  \
            fprintf(stderr, "%s:%d: %s is %lld, expected %lld\n", __FILE__, __LINE__, #value, v_, e_); \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

/* ---- driving the game -------------------------------------------------------- */

/* Frames of the game: its timer calls MainProcess when it is time */
static void Frames(int nCount)
{
    const int64_t nEnd = (int64_t)g_nGlobalFrame + nCount;
    int i;

    APPINFO_nTimer = 1; /* as short as it gets */
    for (i = 0; i < 100 * nCount && (int64_t)g_nGlobalFrame < nEnd; i++) {
        SDL_Delay(2);
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeProcess();
        cs_render_requested(1);
    }
}

static void Key(int nKey)
{
    jEventQueuePush(JEV_KEY_PRESS, nKey, -1, 0xff, 0xff);
    Frames(3);
    jEventQueuePush(JEV_KEY_RELEASE, nKey, -1, 0xff, 0xff);
    Frames(3);
}

static void Keys(int nKey, int nCount)
{
    while (nCount-- > 0)
        Key(nKey);
}

/* x, y: pixels of the screenshots */
static void Tap(int x, int y)
{
    int w, h, nX, nY;

    plat_get_logical_size(&w, &h);
    nX = x * 480 / w;
    nY = y * 320 / h;
    jEventQueuePush(JEV_TOUCH_PRESS, nX, nY, 1, 1);
    Frames(3);
    jEventQueuePush(JEV_TOUCH_RELEASE, nX, nY, 1, 1);
    Frames(3);
}

static void Shot(const char *szName)
{
    int w, h;
    unsigned char *pPixels;
    char szPath[1024];

    if (s_szShot == NULL)
        return;
    Frames(6);
    plat_get_logical_size(&w, &h);
    pPixels = malloc((size_t)w * (size_t)h * 4);
    if (pPixels == NULL)
        return;
    gles1_read_pixels_rgba(0, 0, w, h, pPixels);
    snprintf(szPath, sizeof szPath, "%.*s_%s.png", (int)strlen(s_szShot) - 4, s_szShot, szName);
    CHECK(screenshot_write(szPath, pPixels, w, h, 1) == 0);
    free(pPixels);
}

static void Open(int nPopup)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, nPopup);
    Frames(3);
}

static void StartGame(void)
{
    int i;

    for (i = 0; i < 6000 && STATE_nState != STATE_MAINMENU; i++)
        Frames(1);
    CHECK_EQ(STATE_nState, STATE_MAINMENU);
    Frames(20);
    MATH_SetRandom(1);
    GAMEINFO_nActiveSlot = 0;
    GAMESTATE_bNewGame = 1;
    GAME_ExitSaveSlotSelectCharacter(); /* a new game leaves that screen */
    STATE_Set(STATE_GAME);
    for (i = 0; i < 1000 && !(STATE_nState == STATE_GAME && GAMESTATE_nState == GAMESTATE_PLAY); i++)
        Frames(1);
    Frames(20);
    CHECK_EQ(STATE_nState, STATE_GAME);
    CHECK_EQ(GAMESTATE_nState, GAMESTATE_PLAY);
    CHECK(PLAYER_pMainPlayer != NULL);
}

/* ---- the store ----------------------------------------------------------------- */

static CHAR s_Npc;

static void OpenStore(int nNpc, int nTask)
{
    memset(&s_Npc, 0, sizeof s_Npc);
    s_Npc.nType = CHAR_TYPE_NPC;
    s_Npc.nID = (int16_t)nNpc;
    UINpc_pGameStateNpc = &s_Npc;
    NPCTASKLIST_nSelectedID = (uint16_t)nTask;
    Open(POPUP_SC_STORE);
}

/* The button of the store's description boxes and the popup's YES */
static void TapBuy(void) { Tap(556, 393); }
static void TapSell(void) { Tap(246, 393); }
static void TapYes(void) { Tap(293, 285); }

static void TestStore(void)
{
    int64_t nMoney;
    ITEM *pItem;
    int i;

    INVEN_AddMoney(1000000);
    nMoney = INVEN_GetMoney();
    /* seven small potions of 15 (ITEMDATABASE row 5), with touches */
    OpenStore(2, NPCTASK_GOODS);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 11); /* DEALINFOBASE rows 0-10 */
    Tap(158, 188);
    Shot("goods");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    for (i = 0; i < 6; i++)
        Tap(479, 168);
    CHECK_EQ(UIInputItemCount_i32InputCount, 7);
    CHECK_EQ(UIInputItemCount_i32Price, 7 * 15);
    Shot("count");
    Tap(311, 335);
    Shot("buy_ask");
    CHECK(UIPopupMsg_bOn);
    TapYes();
    Shot("bought");
    pItem = INVEN_pItem[0][0];
    CHECK_EQ(ITEM_GetCount(pItem), 5 + 7);
    nMoney -= 7 * 15;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_ENTER);
    CHECK(!UIPopupMsg_bOn);

    /* four of the twelve go, with the keys. EXPRESSBASE row 15: price * 2 / 11 + 1 */
    Keys(AKEY_DPAD_LEFT, 1);
    Shot("key_bag");
    Keys(AKEY_DPAD_LEFT, 4);
    Shot("key_item");
    Key(AKEY_ENTER);
    Shot("key_desc");
    Key(AKEY_ENTER);
    CHECK(UIInputItemCount_IsOn());
    CHECK_EQ(UIInputItemCount_i32Type, UIINPUTITEMCOUNT_SELL);
    CHECK_EQ(UIInputItemCount_i32TotalCount, 12);
    Key(AKEY_DPAD_UP);
    Key(AKEY_ENTER); /* below one comes the whole stack */
    CHECK_EQ(UIInputItemCount_i32InputCount, 12);
    Key(AKEY_DPAD_RIGHT);
    Keys(AKEY_ENTER, 4);
    CHECK_EQ(UIInputItemCount_i32InputCount, 4);
    CHECK_EQ(UIInputItemCount_i32Price, 4 * 3);
    Shot("key_count");
    Key(AKEY_DPAD_DOWN);
    Key(AKEY_DPAD_LEFT);
    Key(AKEY_ENTER);
    Shot("sell_ask");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    Shot("sold");
    nMoney += 4 * 3;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(ITEM_GetCount(INVEN_pItem[0][0]), 8);
    Key(AKEY_ENTER);
    CHECK(!UIPopupMsg_bOn);
    Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());

    /* A weapon: EXPRESSBASE row 16, damage * (level + 140) * 2 / 20. The first
     * dagger has damage 6 and level 4 */
    OpenStore(0, NPCTASK_WEAPON);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 9);
    Tap(168, 188 - 20);
    Shot("weapon");
    TapBuy();
    CHECK(!UIInputItemCount_IsOn());
    TapYes();
    nMoney -= 6 * 144 * 2 / 20;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    pItem = INVEN_pItem[0][1];
    CHECK(pItem != NULL && ITEM_GetID(pItem) == 65);
    Key(AKEY_ENTER);
    Tap(92, 184); /* the next class */
    Shot("weapon2");
    CHECK_EQ(UIStore_ui8SelectedItemClass, 1);
    Tap(518, 148);
    Shot("weapon_sell");
    TapSell();
    TapYes();
    nMoney += 86 * 2 / 11 + 1;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK(INVEN_pItem[0][1] == NULL);
    Key(AKEY_ENTER);
    Key(AKEY_BACK);
    OpenStore(1, NPCTASK_ARMOUR);
    Shot("armour");
    Key(AKEY_BACK);

    /* random goods: bought pieces are gone, the others stay until the map changes */
    OpenStore(6, NPCTASK_RANDOM);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 4 + 8);
    pItem = DEALSYSTEM_pSaleList[5].pItem;
    CHECK(DEALSYSTEM_FindStatic(pItem) != NULL);
    Tap(220, 250);
    Shot("random");
    nMoney -= ITEM_GetBuyPrice(pItem);
    TapBuy();
    TapYes();
    Shot("random_bought");
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK(INVEN_pItem[0][1] == pItem);
    CHECK(DEALSYSTEM_FindStatic(pItem) == NULL);
    Key(AKEY_ENTER);
    pItem = DEALSYSTEM_pSaleList[6].pItem;
    Key(AKEY_BACK);
    OpenStore(6, NPCTASK_RANDOM);
    Shot("random_again");
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 4 + 8); /* its place stays empty */
    CHECK(DEALSYSTEM_pSaleList[5].pItem == NULL);
    CHECK(DEALSYSTEM_FindSale(pItem) != NULL);
    Key(AKEY_BACK);

    /* broken equipment is repaired when bought */
    DEALSYSTEM_UnloadAll(); /* the next map; there are only 16 random goods on one */
    OpenStore(3, NPCTASK_BROKEN);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 12);
    pItem = DEALSYSTEM_pSaleList[1].pItem;
    CHECK(ITEM_IsRealBroken(pItem));
    Tap(220, 188); /* a touch on the first, already chosen with the keys, shows nothing */
    Shot("broken");
    nMoney -= ITEM_GetBuyPrice(pItem);
    TapBuy();
    TapYes();
    Shot("broken_bought");
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK(INVEN_pItem[0][2] == pItem && !ITEM_IsRealBroken(pItem));
    Key(AKEY_ENTER);

    /* no money, no room */
    INVEN_MinusMoney(nMoney - 1);
    Tap(282, 188);
    TapBuy();
    TapYes();
    Shot("no_money");
    CHECK_EQ(INVEN_GetMoney(), 1);
    CHECK(INVEN_pItem[0][3] == NULL);
    Key(AKEY_ENTER);
    INVEN_AddMoney(1000000);
    for (i = 3; i < 16; i++)
        INVEN_pItem[0][i] = ITEMSYSTEM_CreateItem(65);
    Tap(344, 188);
    TapBuy();
    TapYes();
    Shot("no_room");
    CHECK_EQ(INVEN_GetMoney(), 1000001);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 12); /* gaps count */
    Key(AKEY_ENTER);
    Key(AKEY_BACK);

    /* what cannot be sold */
    for (i = 0; i < ITEMDATABASE_nRecordCount && !ITEMDATABASE_IsNoSell(i); i++)
        ;
    ITEMPOOL_Free(INVEN_pItem[0][3]);
    INVEN_pItem[0][3] = ITEMSYSTEM_CreateItem(i);
    OpenStore(2, NPCTASK_GOODS);
    Tap(642, 148);
    TapSell();
    Shot("no_sell");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetMoney(), 1000001);
    CHECK(INVEN_pItem[0][3] != NULL);
    Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
}

/* ---- the mercenaries --------------------------------------------------------------- */

/* A touch on a point of the main control of a menu screen */
static void TapMain(int x, int y)
{
    int w;

    plat_get_logical_size(&w, NULL);
    Tap((CalcResolutionWidth() + x) * w / SGL_GetScreenWidth(),
        (CalcResolutionHeight() + 0x85 + y) * w / SGL_GetScreenWidth());
}

static void TapPlace(int i) /* of the list */
{
    TapMain(0x46 + i % 3 * 0x88 + 0x3f, 5 + i / 3 * 0x7b + 0x39);
}

static void TapMenu1(void) { TapMain(0x46 + 0x60, 0x176 + 0x1a); }
static void TapMenu2(void) { TapMain(0x46 + 0xca + 0x60, 0x176 + 0x1a); }

static CHAR *Hire(int nSeal)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(nSeal);
    CHAR *pChar;

    CHECK(INVEN_SaveItem(pItem));
    pChar = MERCENARYSYSTEM_MakeMercenary(pItem);
    CHECK(pChar != NULL);
    return pChar;
}

static void TestMercenary(void)
{
    CHAR *apMerc[4];
    const ITEM *pItem;
    int i;

    for (i = 0; i < 4; i++) {
        apMerc[i] = Hire(42 /* a seal of each class */ + i);
        if (apMerc[i] == NULL)
            return;
        CHECK_EQ(apMerc[i]->nMercenarySlot, i + 1);
    }
    MERCENARYSYSTEM_IncludeParty(apMerc[0]);
    MERCENARYSYSTEM_IncludeParty(apMerc[1]);
    CHECK_EQ(PARTY_GetSize(), 3);
    /* the last is only in the saved game, and has earned something meanwhile */
    CHECK(SAVE_Save());
    CHARSYSTEM_Free(apMerc[3]);
    MERCENARYSYSTEM_pSlotList[4].nExperience = 1;

    Open(POPUP_SC_MERCENARY_MANAGER);
    CHECK_EQ(MERCENARYSYSTEM_pSlotList[4].nExperience, 0);
    CHECK_EQ(UIMercenary_GetState(), UIMERCENARY_NONE);
    Shot("merc");
    TapPlace(0);
    CHECK_EQ(UIMercenary_GetState(), UIMERCENARY_INFO);
    CHECK(UIMercenary_GetSelectedCharList() == apMerc[0]);
    Shot("merc_info");
    TapMain(0x372 + 0x19, 0x29 + 0x75 + 0x39);
    CHECK_EQ(UIMercenary_GetState(), UIMERCENARY_EQUIP);
    Shot("merc_equip");
    TapMain(0x372 + 0x19, 0x29 + 2 * 0x75 + 0x39);
    CHECK_EQ(UIMercenary_GetState(), UIMERCENARY_SKILL);
    Shot("merc_skill");
    TapPlace(7);
    Shot("merc_locked");
    TapPlace(3);
    Shot("merc_waiting");
    CHECK(UIMercenary_GetSelectedCharList() != NULL);
    CHECK_EQ(UIMercenary_GetSelectedCharList()->nMercenarySlot, 4);

    /* the party is full: first the black knight goes out, then the warlock joins */
    TapMenu1();
    Shot("merc_full");
    CHECK(UIPopupMsg_bOn);
    CHECK_EQ(PARTY_GetSize(), 3);
    Key(AKEY_ENTER);
    TapPlace(0);
    TapMenu2(); /* nobody in the party can be discharged */
    CHECK(!UIPopupMsg_bOn);
    TapMenu1();
    CHECK(!UIPopupMsg_bOn);
    CHECK_EQ(PARTY_GetSize(), 2);
    CHECK_EQ(CHAR_GetPartyIndex(apMerc[0]), -1);
    TapPlace(3);
    TapMenu1();
    CHECK_EQ(PARTY_GetSize(), 3);
    CHECK(CHAR_GetPartyIndex(UIMercenary_GetSelectedCharList()) > 0);
    Shot("merc_joined");
    /* a dead one has to stay */
    TapPlace(1);
    CHAR_SetSituation(apMerc[1], CHAR_STATE_DEAD);
    TapMenu1();
    Shot("merc_dead");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK_EQ(PARTY_GetSize(), 3);

    /* his sword goes into the bag */
    TapPlace(0);
    TapMain(0x372 + 0x19, 0x29 + 0x75 + 0x39);
    TapMain(0x1e2 + 131 - 0x55 + 0x20, 367 - 0x85 + 0x20);
    Shot("merc_weapon");
    pItem = CHAR_GetEquipItem(apMerc[0], CHAR_EQUIP_WEAPON);
    CHECK(pItem != NULL && UIDesc_IsOn() && UIDesc_GetData() == pItem);
    CHECK(INVEN_FindItem(ITEM_GetID(pItem)) == NULL);
    Tap(241, 393);
    CHECK(CHAR_GetEquipItem(apMerc[0], CHAR_EQUIP_WEAPON) == NULL);
    CHECK(INVEN_FindItem(ITEM_GetID(pItem)) == pItem);
    Shot("merc_withdrawn");

    /* and he goes home */
    TapMenu2();
    Shot("merc_delete");
    CHECK(UIPopupMsg_bOn);
    TapYes();
    CHECK(!(MERCENARYSYSTEM_pSlotList[1].nFlags & MERCENARYSLOT_USED));
    CHECK(MERCENARYSYSTEM_pSlotList[1].nFlags & MERCENARYSLOT_FLAG_4);
    CHECK_EQ(UIMercenary_GetState(), UIMERCENARY_NONE);
    Shot("merc_deleted");
    TapMain(9 + 0x1c, -4 + 0x1c);
    Shot("merc_page2");
    TapMain(9 + 0x1c, -4 + 0x1c);

    /* with the keys: the third, her skills, the first of them */
    Key(AKEY_DPAD_RIGHT);
    Key(AKEY_DPAD_RIGHT);
    Key(AKEY_ENTER);
    CHECK(UIMercenary_GetSelectedCharList() == apMerc[2]);
    TapMain(0x372 + 0x19, 0x29 + 2 * 0x75 + 0x39);
    Key(AKEY_ENTER);
    Shot("merc_key_skill");
    CHECK_EQ(UIMerc_GetCursorState(), UIMERC_CURSOR_SKILL);
    Keys(AKEY_DPAD_DOWN, 4);
    Shot("merc_key_scroll");
    Key(AKEY_BACK);
    Shot("merc_key_back");
    CHECK_EQ(UIMerc_GetCursorState(), UIMERC_CURSOR_LIST);
    CHECK(POPUPSTATE_Exist());
    Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
    CHECK(UIMercenary_GetSelectedCharList() == NULL);
    CHAR_SetSituation(apMerc[1], CHAR_STATE_NORMAL);
}

/* ---- combinations ------------------------------------------------------------------ */

static void TestMix(void)
{
    INVEN_AddMoney(100000);
    INVEN_SaveItemData(57, 7);
    INVEN_SaveItemData(28, 6);
    memset(&s_Npc, 0, sizeof s_Npc);
    s_Npc.nType = CHAR_TYPE_NPC;
    s_Npc.nID = 2;
    UINpc_pGameStateNpc = &s_Npc;
    Open(POPUP_SC_MIX);
    Shot("mix_menu");
    Tap(400, 160);
    Shot("mix_potion");
}

/* -------------------------------------------------------------------------------- */

static const struct {
    const char *szName;
    void (*fpRun)(void);
} s_aPart[] = {
    { "store", TestStore },
    { "mercenary", TestMercenary },
    { "mix", TestMix },
};

static int AppInit(void *pUser)
{
    int w, h;
    cs_config config;

    (void)pUser;
    plat_get_logical_size(&w, &h);
    cs_config_defaults(&config);
    config.display_w = config.device_w = w;
    config.display_h = config.device_h = h;
    config.no_dialogs = 1;
    if (cs_platform_init(&config) != 0)
        return -1;
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStart();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStartClet();
    return 0;
}

/* The whole test runs in the first frame of the window. */
static void AppUpdate(void *pUser, double dt)
{
    const char *szPart = getenv("INOTIA_TEST_SHOP");
    size_t i;

    (void)pUser;
    (void)dt;
    StartGame();
    for (i = 0; s_nFailed == 0 && i < sizeof s_aPart / sizeof s_aPart[0]; i++) {
        if (szPart == NULL || strcmp(szPart, s_aPart[i].szName) == 0) {
            printf("part %s\n", s_aPart[i].szName);
            fflush(stdout);
            s_aPart[i].fpRun();
        }
    }
}

static void AppShutdown(void *pUser)
{
    (void)pUser;
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroyClet();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroy();
    cs_platform_shutdown();
}

int main(int argc, char **argv)
{
    plat_config config;
    plat_app app;
    char szPath[1024];
    FILE *pFile;
    int nResult;

    plat_config_defaults(&config);
    config.window_w = 1280;
    config.window_h = 768;
    nResult = plat_parse_args(&config, argc, argv);
    if (nResult != 0)
        return nResult > 0 ? 0 : 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", config.data_dir != NULL ? config.data_dir : ".");
    pFile = fopen(szPath, "rb");
    if (pFile == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(pFile);
    config.max_frames = 1;
    s_szShot = config.screenshot_path;
    memset(&app, 0, sizeof app);
    app.title = "test_shop";
    app.init = AppInit;
    app.update = AppUpdate;
    app.shutdown = AppShutdown;
    nResult = plat_run(&app, &config);
    if (nResult != 0 || s_nFailed != 0) {
        fprintf(stderr, "test_shop: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_shop: ok\n");
    return 0;
}
