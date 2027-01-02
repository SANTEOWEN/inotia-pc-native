/* test_shop.c - the shop screens (src/game/shop) in the running game.
 *
 *   test_shop --data RAW_DIR --save DIR --frames 1 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Starts the game as main.c does, goes
 * from the main menu straight into a new game, opens each screen the way the
 * NPC's menu does and works it with key and touch events from the queue the
 * platform layer fills. Next to out.png every screen is saved as
 * out_<name>.png. INOTIA_TEST_SHOP names the part to run, "store" without it. Exits 77 (skipped)
 * when RAW_DIR has no packs. */
#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/element.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/char/char_extern.h"
#include "game/core/appinfo.h"
#include "game/core/lzma.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/materialseller.h"
#include "game/event/event.h"
#include "game/event/npc.h"
#include "game/event/storyway.h"
#include "game/char/mastermode.h"
#include "game/event/trial.h"
#include "game/event/triallook.h"
#include "game/event/trialmap.h"
#include "game/event/trialtrap.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/item/mixsystem.h"
#include "game/menu/menu.h"
#include "game/shop/dealsystem.h"
#include "game/shop/money.h"
#include "game/shop/shop_extern.h"
#include "game/shop/uiinputitemcount.h"
#include "game/shop/uihelp.h"
#include "game/shop/uimercenary.h"
#include "game/shop/uimix.h"
#include "game/shop/shopui.h"
#include "game/shop/uinpcservice.h"
#include "game/shop/uistore.h"
#include "game/char/weaponfx.h"
#include "game/item/weaponicon.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/cal.h"
#include "game/sys/key.h"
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

static void Hold(int x, int y, int nFrames)
{
    int w, h;

    plat_get_logical_size(&w, &h);
    jEventQueuePush(JEV_TOUCH_PRESS, x * 480 / w, y * 320 / h, 1, 1);
    Frames(nFrames);
    jEventQueuePush(JEV_TOUCH_RELEASE, x * 480 / w, y * 320 / h, 1, 1);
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
    for (i = 0; i < 1000 && !(STATE_nState == STATE_GAME && GAMESTATE_nState == GAMESTATE_PLAY); i++) {
        Frames(1);
        if (STATE_nState == STATE_GAME && GAMESTATE_nState == GAMESTATE_EVENT && i % 20 == 19)
            Tap(720, 55); /* skips the opening scene; a key would put the shops into key mode */
    }
    Frames(20);
    CHECK_EQ(STATE_nState, STATE_GAME);
    CHECK_EQ(GAMESTATE_nState, GAMESTATE_PLAY);
    CHECK(PLAYER_pMainPlayer != NULL);
    /* the story revives only those who are down */
    CHECK_EQ(PLAYER_pMainPlayer->nLife, CHAR_GetAttr(PLAYER_pMainPlayer, CHAR_ATTR_MAX_HP));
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
static void TapYes(void) { Tap(293, 275); } /* a text of one or two lines */

static void TapMain(int x, int y)
{
    int w;

    plat_get_logical_size(&w, NULL);
    Tap((CalcResolutionWidth() + x) * w / SGL_GetScreenWidth(),
        (CalcResolutionHeight() + 0x85 + y) * w / SGL_GetScreenWidth());
}

/* The goods of a list: 0x55 + 0x24, 0x1e + 8 when it scrolls; nScrolled: how far */
#define GOODS_END (6 * 0x53 - 9 + 16 - 0x178)
#define GOODS_SHORT (0x50 - 0x1e - 8) /* a list that does not scroll starts lower */
static void TapGoods(int i, int nScrolled)
{
    TapMain(0x55 + 0x24 + i % 4 * 0x53 + 0x25, 0x1e + 8 + i / 4 * 0x53 + 0x25 - nScrolled);
}

static void DragGoods(int nDistance)
{
    int w, h, i;

    plat_get_logical_size(&w, &h);
    for (i = 0; i <= 8; i++) {
        const int x = 0x55 + 0x24 + 0x25;
        const int y = 0x1e + (nDistance < 0 ? 0x130 : 0x50) + nDistance * i / 8;
        const int nX = (CalcResolutionWidth() + x) * 480 / SGL_GetScreenWidth();
        const int nY = (CalcResolutionHeight() + 0x85 + y) * w / SGL_GetScreenWidth() * 320 / h;

        jEventQueuePush(i == 0 ? JEV_TOUCH_PRESS : i == 8 ? JEV_TOUCH_RELEASE : JEV_TOUCH_DRAG, nX, nY, 1, 1);
        Frames(2);
    }
    Frames(40); /* rolls out */
}

/* Nothing here is worth more when it is sold back; for what is made of it, CheckNoFreeGold. With the
 * skills of the mercenaries things cost 2% less and bring 3% more. */
static void CheckNoProfit(void)
{
    for (int i = 0; i < DEALSYSTEM_GetSaleCount(); i++) {
        const ITEM *pItem = DEALSYSTEM_pSaleList[i].pItem;

        CHECK(ITEM_GetBuyPrice(pItem) * 98 > ITEM_GetSellPrice(pItem) * 103);
    }
}

/* offline: the bag, scrolls and potions that were for sale outside of the game */
static void TestOfflineGoods(void)
{
    static const int aGoods[] = { 4, 13, 14, 15, 946, 947, 20, 25, 1010, 1011, 48 };
    static const int aDealer[] = { 2, 357, 378, 589, 612 };
    int64_t nMoney;
    ITEM *pItem;

    INVEN_AddMoney(1000000);
    nMoney = INVEN_GetMoney();
    for (size_t n = 0; n < sizeof aDealer / sizeof aDealer[0]; n++) {
        OpenStore(aDealer[n], NPCTASK_GOODS);
        for (size_t i = 0; i < sizeof aGoods / sizeof aGoods[0]; i++) {
            pItem = DEALSYSTEM_pSaleList[11 + i].pItem;
            CHECK(pItem != NULL && ITEM_GetID(pItem) == aGoods[i]);
            CHECK(ITEM_GetBuyPrice(pItem) > 0 && ITEM_GetSellPrice(pItem) < ITEM_GetBuyPrice(pItem));
        }
        for (int i = 0; i < 3 && POPUPSTATE_Exist(); i++) /* the first may only change to the keys */
            Key(AKEY_BACK);
        CHECK(!POPUPSTATE_Exist());
    }
    OpenStore(2, NPCTASK_GOODS); /* 22 goods in 6 rows, 4.4 of them to be seen */
    CheckNoProfit();
    Shot("offline_top");
    for (int i = 0; i < 5; i++) /* the last row, with the keys; one more is the first again */
        Key(AKEY_DPAD_DOWN);
    Shot("offline_keys");
    Key(AKEY_ENTER);
    CHECK(UIDesc_IsOn());
    TapBuy();
    CHECK_EQ(UIInputItemCount_i32Price, 2500);
    for (int i = 0; i < 3 && POPUPSTATE_Exist(); i++)
        Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
    OpenStore(2, NPCTASK_GOODS);
    TapGoods(11, 0); /* the bag */
    Shot("offline_bag");
    CHECK_EQ(ITEM_GetBuyPrice(DEALSYSTEM_pSaleList[11].pItem), 2150);
    TapBuy();
    TapYes();
    nMoney -= 2150;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    pItem = INVEN_FindItem(4);
    CHECK(pItem != NULL && ITEM_GetBagSlotCount(pItem) == 16);
    Key(AKEY_ENTER);
    DragGoods(-200); /* to the end */
    CHECK(!UIDesc_IsOn());
    Shot("offline_bottom");
    TapGoods(20, GOODS_END);
    CHECK(UIDesc_IsOn());
    Shot("offline_scroll");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    CHECK_EQ(UIInputItemCount_i32Price, 2500);
    Tap(479, 168);
    Tap(311, 335);
    TapYes();
    nMoney -= 2 * 2500;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(INVEN_GetItemCount(1011), 2);
    /* three divine emblems at once, all in one place */
    Key(AKEY_ENTER);
    TapGoods(21, GOODS_END);
    Shot("offline_emblem");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    CHECK_EQ(UIInputItemCount_i32Price, 2500);
    Tap(479, 168);
    Tap(479, 168);
    Tap(311, 335);
    TapYes();
    nMoney -= 3 * 2500;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    pItem = INVEN_FindItem(48);
    CHECK(pItem != NULL && ITEM_GetCumulateCount(pItem) == 3);
    CHECK(ITEM_GetSellPrice(pItem) < ITEM_GetBuyPrice(DEALSYSTEM_pSaleList[11 + 10].pItem));
    Key(AKEY_ENTER);
    DragGoods(200); /* and back */
    TapGoods(0, 0);
    TapBuy();
    CHECK_EQ(UIInputItemCount_i32Price, 8);
    /* a whole stack by holding the arrow, and a bit back */
    Hold(479, 168, 30);
    CHECK(UIInputItemCount_i32InputCount > 15 && UIInputItemCount_i32InputCount < 100);
    Hold(479, 168, 110);
    CHECK_EQ(UIInputItemCount_i32InputCount, ITEM_STACK_MAX);
    Tap(311, 168);
    CHECK_EQ(UIInputItemCount_i32InputCount, ITEM_STACK_MAX - 1);
    Tap(479, 168);
    Shot("count_999");
    CHECK_EQ(UIInputItemCount_i32Price, ITEM_STACK_MAX * 8);
    INVEN_RemoveItemData(5, -1);
    Tap(311, 335);
    TapYes();
    CHECK_EQ(INVEN_GetItemCount(5), ITEM_STACK_MAX);
    Key(AKEY_ENTER);
    Shot("bag_999");
}

static int CountBagItems(void)
{
    int nCount = 0;

    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int i = 0; i < INVEN_SLOT_COUNT; i++)
            nCount += INVEN_pItem[nBag][i] != NULL;
    }
    return nCount;
}

/* offline: the gold fairy, the last of the goods, which is no item for the bags */
static void TestGoldFairy(void)
{
    char szName[256];
    int64_t nMoney;
    ITEM *pItem;
    int nItems;

    CHECK(!FAIRY_Has(FAIRY_GOLD));
    CHECK(!DEALSYSTEM_IsFairy(NULL));
    while ((pItem = ITEMSYSTEM_CreatePerfectItem(4)) != NULL) { /* no place is left */
        if (!INVEN_SaveItem(pItem)) {
            ITEMPOOL_Free(pItem);
            break;
        }
    }
    nItems = CountBagItems();
    INVEN_AddMoney(FAIRY_PRICE - 1 - INVEN_GetMoney());
    OpenStore(2, NPCTASK_GOODS);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 24);
    pItem = DEALSYSTEM_pSaleList[23].pItem;
    CHECK(DEALSYSTEM_IsFairy(pItem) && !DEALSYSTEM_IsFairy(DEALSYSTEM_pSaleList[11].pItem));
    CHECK_EQ(ITEM_GetBuyPrice(pItem), FAIRY_PRICE);
    CHECK(strcmp(ITEM_GetName(pItem, szName), "Gold Fairy") == 0);
    DragGoods(-200);
    TapGoods(23, GOODS_END);
    CHECK(UIDesc_IsOn());
    Shot("fairy_desc");
    TapBuy();
    TapYes();
    CHECK(!FAIRY_Has(FAIRY_GOLD));
    CHECK_EQ(INVEN_GetMoney(), FAIRY_PRICE - 1);
    Key(AKEY_ENTER);

    INVEN_AddMoney(8);
    nMoney = INVEN_GetMoney();
    TapGoods(23, GOODS_END);
    TapBuy();
    TapYes();
    CHECK(FAIRY_Has(FAIRY_GOLD));
    CHECK_EQ(INVEN_GetMoney(), nMoney - FAIRY_PRICE);
    CHECK_EQ(CountBagItems(), nItems);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 23);
    Shot("fairy_bought");
    Key(AKEY_ENTER);
    for (int i = 0; i < 3 && POPUPSTATE_Exist(); i++)
        Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
    OpenStore(2, NPCTASK_GOODS);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 23);
}

/* ---- the materials dealer (materialseller.h) ---------------------------------------- */

static CHAR *FindNPCByFunction(int nFunc)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == CHAR_TYPE_NPC && NPCSYSTEM_GetFuncID(pChar->nID) == nFunc)
            return pChar;
    }
    return NULL;
}

/* Someone in cell (nCX, nCY) leaves the free cells around him connected */
static int IsNoWayThrough(int nCX, int nCY)
{
    int aFree[3][3], nFree = 0, nReached = 0, bMore = 1;

    for (int y = 0; y < 3; y++) {
        for (int x = 0; x < 3; x++) {
            aFree[y][x] = (x != 1 || y != 1) && !MAP_IsBlocking(nCX + x - 1, nCY + y - 1);
            if (aFree[y][x] && nFree++ == 0) {
                aFree[y][x] = 2; /* reached */
                nReached = 1;
            }
        }
    }
    while (bMore) {
        bMore = 0;
        for (int i = 0; i < 9 * 9; i++) {
            const int x = i / 9 % 3, y = i / 9 / 3, nToX = i % 3, nToY = i % 9 / 3;

            if (aFree[y][x] == 2 && aFree[nToY][nToX] == 1 && abs(x - nToX) + abs(y - nToY) == 1) {
                aFree[nToY][nToX] = 2;
                nReached++;
                bMore = 1;
            }
        }
    }
    return nFree > 0 && nReached == nFree;
}

/* Wherever a merchandise dealer is, but for a map that only the makers of the game saw */
static void CheckMaterialPlaces(void)
{
    int nPlaces = 0;

    for (int nMap = 0; nMap < MAPINFOBASE_nRecordCount; nMap++) {
        const CHAR *pDealer, *pSeller;

        GAME_ChangeMap();
        MAP_Load(nMap, 1);
        pDealer = FindNPCByFunction(NPCFUNC_GOODS);
        pSeller = FindNPCByFunction(NPCFUNC_MATERIALS);
        if ((pSeller != NULL) != (pDealer != NULL && nMap != 171)) {
            fprintf(stderr, "map %d\n", nMap);
            CHECK((pSeller != NULL) == (pDealer != NULL));
        }
        if (pSeller == NULL || pDealer == NULL)
            continue;
        nPlaces++;
        if (MAP_IsBlocking(pSeller->nX >> 4, pSeller->nY >> 4) || !IsNoWayThrough(pSeller->nX >> 4, pSeller->nY >> 4) ||
            abs(pSeller->nX - pDealer->nX) + abs(pSeller->nY - pDealer->nY) > 6 * 16) {
            fprintf(stderr, "map %d: a bad place\n", nMap);
            s_nFailed++;
        }
        CHAR_FOR_EACH (pChar) {
            if (pChar != pSeller && pChar->nType == CHAR_TYPE_NPC && abs(pChar->nX - pSeller->nX) < 16 &&
                abs(pChar->nY - pSeller->nY) < 16) {
                fprintf(stderr, "map %d: on NPC %d\n", nMap, pChar->nID);
                s_nFailed++;
            }
        }
    }
    CHECK_EQ(nPlaces, 25);
}

#define COST_NONE INT64_C(1000000000)

/* The least that the goods of an open list cost, with the skill that makes shops cheaper */
static void AddShopCosts(int64_t *pnCost)
{
    for (int i = 0; i < DEALSYSTEM_GetSaleCount(); i++) {
        const ITEM *pItem = DEALSYSTEM_pSaleList[i].pItem;
        int64_t nPrice = ITEM_GetBuyPrice(pItem);

        nPrice -= nPrice / 2 / 25;
        if (!DEALSYSTEM_IsFairy(pItem) && nPrice < pnCost[ITEM_GetID(pItem)])
            pnCost[ITEM_GetID(pItem)] = nPrice;
    }
}

/* Nothing that can be bought or made of what can be bought sells for what it cost, and no recipe is a
 * cheaper way to something that a shop has for much money */
static void CheckNoFreeGold(void)
{
    static int64_t anCost[2048];
    int64_t nElixir;
    int bMore = 1, nMade = 0;

    CHECK(ITEMDATABASE_nRecordCount <= 2048);
    for (int i = 0; i < 2048; i++)
        anCost[i] = COST_NONE;
    DEALSYSTEM_MakeSaleList(2, NPCTASK_GOODS, -1);
    AddShopCosts(anCost);
    DEALSYSTEM_UnloadSale();
    nElixir = anCost[15];
    DEALSYSTEM_MakeSaleList(MATERIALSELLER_GetID(), NPCTASK_MATERIALS, -1);
    AddShopCosts(anCost);
    DEALSYSTEM_UnloadSale();
    CHECK(nElixir < COST_NONE && anCost[61] + 4 * anCost[37] >= nElixir);
    while (bMore) {
        bMore = 0;
        for (int i = 0; i < RECIPEBASE_nRecordCount; i++) {
            const int nResult = RECIPEBASE_GET(i)->nResultItem;
            int64_t nCost;

            if (MIXSYSTEM_IsNeedEuip(i))
                continue;
            nCost = MIXSYSTEM_GetCost(i, NULL);
            for (int k = 0; k < RECIPEBASE_GET(i)->nStuffCount; k++)
                nCost += anCost[MIXSYSTEM_GetStuffItem(i, k)] * MIXSYSTEM_GetStuffCount(i, k);
            if (nCost < anCost[nResult]) {
                anCost[nResult] = nCost;
                bMore = 1;
            }
        }
    }
    for (int i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        int64_t nSell = 0;

        if (anCost[i] >= COST_NONE)
            continue;
        nMade++;
        for (int k = 0; k < 30; k++) { /* equipment is not always the same */
            ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(i);

            if (pItem != NULL && ITEM_GetSellPrice(pItem) > nSell)
                nSell = ITEM_GetSellPrice(pItem);
            ITEMPOOL_Free(pItem);
        }
        nSell += nSell * 3 / 100; /* the skill that makes shops pay more */
        if (nSell >= anCost[i]) {
            fprintf(stderr, "item %d costs %lld and sells for %lld\n", i, (long long)anCost[i], (long long)nSell);
            s_nFailed++;
        }
    }
    CHECK(nMade > 80); /* everything that has a recipe */
}

static void CloseStore(void)
{
    for (int i = 0; i < 3 && POPUPSTATE_Exist(); i++)
        Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
}

static void TestMaterials(void)
{
    CHAR *pSeller;
    ITEM *pMithril;
    int64_t nMoney;
    int nPlace;

    CheckNoFreeGold();
    CheckMaterialPlaces();

    /* up to the dealer of Berkel Capital, and through the menu to the shop */
    MAPSYSTEM_ChangeMap(40, 8, 10, DIR_UP);
    Frames(40);
    pSeller = FindNPCByFunction(NPCFUNC_MATERIALS);
    CHECK(pSeller != NULL && PLAYER_pNearNPC == pSeller);
    if (pSeller == NULL || PLAYER_pNearNPC != pSeller)
        return;
    CHECK(strcmp(CHAR_GetName(pSeller), "Materials Dealer") == 0);
    CHECK_EQ(NPCSYSTEM_CheckFunctionDisplay(pSeller->nID), 0); /* he says something first */
    Shot("materials_npc");
    CHECK(UINpc_InitNPC());
    Open(POPUP_SC_NPC);
    CHECK_EQ(NPCTASKLIST_nCount, 1);
    Shot("materials_talk");
    CHECK_EQ(NPCTASKLIST_GetSlot(0)->nID, NPCFUNC_MATERIALS);
    UINpc_ExeCurrentNpcTask();
    Frames(6);
    CHECK_EQ(NPCTASKLIST_nSelectedID, NPCTASK_MATERIALS);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 15);
    for (nPlace = 0; nPlace < DEALSYSTEM_GetSaleCount(); nPlace++) /* materials, no recipes */
        CHECK(ITEM_GetID(DEALSYSTEM_pSaleList[nPlace].pItem) < 706);
    CHECK_EQ(ITEM_GetID(DEALSYSTEM_pSaleList[0].pItem), 33);

    /* three pieces of mithril */
    INVEN_AddMoney(20000);
    nMoney = INVEN_GetMoney();
    TapGoods(0, -GOODS_SHORT);
    CHECK(UIDesc_IsOn());
    Shot("materials_desc");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    CHECK_EQ(UIInputItemCount_i32Price, 250);
    Tap(479, 168);
    Tap(479, 168);
    Tap(311, 335);
    TapYes();
    nMoney -= 3 * 250;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(INVEN_GetItemCount(33), 3);
    pMithril = INVEN_FindItem(33);
    CHECK(pMithril != NULL && ITEM_GetSellPrice(pMithril) == 17);
    CHECK_EQ(MATERIALSELLER_GetPrice(pMithril), 0); /* it is not one of the goods */
    Key(AKEY_ENTER);

    CloseStore();
    CHECK(!DEALSYSTEM_IsMaterialShop());

    OpenStore(2, NPCTASK_GOODS); /* the other dealer has what he had */
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 24);
    CloseStore();
    /* the tables lose the rows again, and get them back */
    ARMORTRAIT_DestroyTask(); /* these rows come behind */
    TRIAL_DestroyKeeper();
    nPlace = NPCINFOBASE_nRecordCount;
    MATERIALSELLER_Destroy();
    CHECK_EQ(NPCINFOBASE_nRecordCount, nPlace - 1);
    CHECK_EQ(MATERIALSELLER_GetID(), -1);
    CHECK_EQ(NPCSYSTEM_GetFuncID(nPlace - 1), -1);
    MATERIALSELLER_Create();
    CHECK_EQ(MATERIALSELLER_GetID(), nPlace - 1);
    CHECK_EQ(NPCSYSTEM_GetFuncID(nPlace - 1), NPCFUNC_MATERIALS);
    TRIAL_CreateKeeper();
    CHECK_EQ(TRIAL_GetKeeperID(), nPlace);
    ARMORTRAIT_CreateTask();
    CHECK_EQ(NPCFUNCBASE_nRecordCount, NPCFUNC_ENHANCE + 1);
}

static void TestStore(void)
{
    int64_t nMoney;
    ITEM *pItem;
    int i, nRandom;

    INVEN_AddMoney(1000000);
    nMoney = INVEN_GetMoney();
    /* seven small potions of 8, half of 15 (ITEMDATABASE row 5), with touches */
    OpenStore(2, NPCTASK_GOODS);
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), 11 + 13); /* DEALINFOBASE rows 0-10, offline: thirteen more */
    TapGoods(0, 0);
    Shot("goods");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    for (i = 0; i < 6; i++)
        Tap(479, 168);
    CHECK_EQ(UIInputItemCount_i32InputCount, 7);
    CHECK_EQ(UIInputItemCount_i32TotalCount, ITEM_STACK_MAX);
    CHECK_EQ(UIInputItemCount_i32Price, 7 * 8);
    Shot("count");
    Tap(311, 335);
    Shot("buy_ask");
    CHECK(UIPopupMsg_bOn);
    TapYes();
    Shot("bought");
    pItem = INVEN_pItem[0][0];
    CHECK_EQ(ITEM_GetCount(pItem), 5 + 7);
    nMoney -= 7 * 8;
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
    nMoney -= 8 * 144 * 2 / 20;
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
    nMoney += 115 * 2 / 11 + 1;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK(INVEN_pItem[0][1] == NULL);
    Key(AKEY_ENTER);
    Key(AKEY_BACK);
    OpenStore(1, NPCTASK_ARMOUR);
    Shot("armour");
    Key(AKEY_BACK);

    /* random goods: bought pieces are gone, the others stay until the map changes */
    OpenStore(6, NPCTASK_RANDOM);
    nRandom = DEALSYSTEM_GetSaleCount(); /* 4 of the table and up to 8 rolled */
    CHECK(nRandom > 4 && nRandom <= 4 + 8);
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
    CHECK_EQ(DEALSYSTEM_GetSaleCount(), nRandom); /* its place stays empty */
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

/* offline: selling several items at once */
static void TapSlot(int i) { TapMain(0x1e4 + 0x22 + i % 4 * 0x53 + 0x25, 0x1b + i / 4 * 0x53 + 0x25); }
static void TapBag(int i) { TapMain(0x1e4 + 0x185 + 0x1c, 0xc + i * 0x45 + 0x1c); }
static void TapSelectButton(int nFromRight) /* 0 Select Items or Sell, 1 All Common, 2 Cancel */
{
    TapMain(0x1e4 + 0x22 + 0x143 - 100 - nFromRight * 212, 0x1af + 12 + 22);
}

static ITEM *PutGear(int nBag, int nSlot, int nGrade)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(65); /* the first dagger */

    ITEM_SetGrade(pItem, nGrade);
    INVEN_pItem[nBag][nSlot] = pItem;
    return pItem;
}

static void OpenStoreAgain(void)
{
    for (int i = 0; i < 4 && POPUPSTATE_Exist(); i++)
        Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
    OpenStore(2, NPCTASK_GOODS);
}

static void TestSelect(void)
{
    int nRare = 0, nNoSell = 0, nCount = 0;
    int64_t nPrice;
    ITEM *pItem;

    while (ITEMGRADEBASE_GET(nRare)->nRarity < 1)
        nRare++;
    while (!ITEMDATABASE_IsNoSell(nNoSell))
        nNoSell++;
    CHECK(ITEMGRADEBASE_GET(ITEM_GRADE_NORMAL)->nRarity == 0);
    for (int i = 0; i < INVEN_SLOT_COUNT; i++)
        INVEN_RemoveItemDirect(0, i);
    INVEN_SetMoney(1000);
    if (INVEN_pBagSlot[1] == NULL)
        INVEN_pBagSlot[1] = ITEMSYSTEM_CreateItem(ITEM_GetID(INVEN_pBagSlot[0]));
    pItem = ITEMSYSTEM_CreateItem(5); /* small potions */
    ITEM_SetCount(pItem, 12);
    INVEN_pItem[0][0] = pItem;
    PutGear(0, 1, ITEM_GRADE_NORMAL);
    PutGear(0, 2, nRare);
    pItem = PutGear(0, 3, ITEM_GRADE_NORMAL);
    pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 10, 6, 1);
    pItem = PutGear(0, 4, ITEM_GRADE_NORMAL);
    pItem->nSocket = (uint8_t)UTIL_SetBitValue(pItem->nSocket, 3, 0, 1);
    ITEM_SetItemLevel(PutGear(0, 5, ITEM_GRADE_NORMAL), 30);
    INVEN_pItem[0][6] = ITEMSYSTEM_CreateItem(nNoSell);
    PutGear(1, 2, ITEM_GRADE_NORMAL);

    OpenStore(2, NPCTASK_GOODS);
    Shot("select_off");
    TapSlot(0); /* as ever */
    CHECK(UIDesc_IsOn());
    TapSelectButton(0);
    CHECK(!UIDesc_IsOn());
    TapSelectButton(0); /* nothing is marked */
    CHECK(!UIPopupMsg_bOn);
    TapSlot(6);
    CHECK(UIPopupMsg_bOn);
    Shot("select_no_sell");
    Key(AKEY_ENTER);
    CHECK(!UIPopupMsg_bOn);
    TapSelectButton(1); /* two of the seven, in two bags */
    Shot("select_common");
    nPrice = 2 * ITEM_GetSellPrice(INVEN_pItem[0][1]);
    TapSelectButton(0);
    Shot("select_ask");
    CHECK(UIPopupMsg_bOn);
    CHECK_EQ(UIPopupMsg_i32Param, nPrice);
    Tap(507, 275); /* NO; the marks stay */
    CHECK(!UIPopupMsg_bOn && POPUPSTATE_Exist());
    CHECK_EQ(INVEN_GetMoney(), 1000);
    TapSlot(0); /* the stack too, and the rare one there and back */
    CHECK(!UIDesc_IsOn());
    TapSlot(2);
    TapSlot(2);
    TapSelectButton(0);
    nPrice += 12 * ITEM_GetSellPrice(INVEN_pItem[0][0]);
    CHECK_EQ(UIPopupMsg_i32Param, nPrice);
    INVEN_SetMoney(INT64_C(0xffffffff) - nPrice + 1); /* no room for the money */
    TapYes();
    Shot("select_limit");
    CHECK_EQ(INVEN_GetMoney(), INT64_C(0xffffffff) - nPrice + 1);
    CHECK(INVEN_pItem[0][0] != NULL && INVEN_pItem[0][1] != NULL && INVEN_pItem[1][2] != NULL);
    Key(AKEY_ENTER);
    INVEN_SetMoney(1000);
    TapSelectButton(0);
    TapYes();
    Shot("select_sold");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetMoney(), 1000 + nPrice);
    CHECK(INVEN_pItem[0][0] == NULL && INVEN_pItem[0][1] == NULL && INVEN_pItem[1][2] == NULL);
    for (int i = 2; i <= 6; i++)
        nCount += INVEN_pItem[0][i] != NULL;
    CHECK_EQ(nCount, 5);

    /* the mode is over; All Common twice marks nothing; Cancel forgets the marks */
    PutGear(1, 0, ITEM_GRADE_NORMAL);
    TapSlot(2);
    CHECK(UIDesc_IsOn());
    TapSelectButton(0);
    TapSelectButton(1);
    TapSelectButton(1);
    TapSelectButton(0);
    CHECK(!UIPopupMsg_bOn);
    TapBag(1);
    CHECK_EQ(INVEN_nBagSlotSelected, 1);
    TapSlot(0);
    Shot("select_bag");
    TapSelectButton(2);
    TapSelectButton(0);
    TapSelectButton(0);
    CHECK(!UIPopupMsg_bOn);

    /* the keys: R, E and F; the back key leaves the mode first */
    Key(AKEY_A + 'e' - 'a');
    Key(AKEY_A + 'f' - 'a');
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_BACK);
    CHECK(!UIPopupMsg_bOn && POPUPSTATE_Exist() && INVEN_pItem[1][0] != NULL);
    Key(AKEY_BACK);
    CHECK(POPUPSTATE_Exist());
    Key(AKEY_A + 'f' - 'a');
    CHECK(!UIPopupMsg_bOn);
    Key(AKEY_A + 'r' - 'a');
    Key(AKEY_A + 'e' - 'a');
    Key(AKEY_A + 'f' - 'a');
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK(INVEN_pItem[1][0] == NULL);
    Key(AKEY_ENTER);
    CHECK(!UIPopupMsg_bOn);

    /* with the keys OK marks, once for each time; the mode is over the next time */
    OpenStoreAgain();
    Keys(AKEY_DPAD_LEFT, 5); /* past the bag to the first item, then on to the third */
    Keys(AKEY_DPAD_RIGHT, 2);
    Key(AKEY_A + 'f' - 'a');
    CHECK(!UIPopupMsg_bOn);
    Key(AKEY_A + 'r' - 'a');
    Key(AKEY_ENTER);
    CHECK(!UIDesc_IsOn());
    Shot("select_keys");
    Key(AKEY_A + 'f' - 'a');
    CHECK(UIPopupMsg_bOn);
    CHECK_EQ(UIPopupMsg_i32Param, ITEM_GetSellPrice(INVEN_pItem[0][2]));
    Key(AKEY_BACK);
    OpenStoreAgain();
    Key(AKEY_A + 'f' - 'a');
    CHECK(!UIPopupMsg_bOn);
}

/* ---- the mercenaries --------------------------------------------------------------- */

/* A touch on a point of the main control of a menu screen */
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

/* An item of the inventory, the button of its description, COMBINE and a recipe of the list */
static void TapItem(int nSlot) { Tap(456 + 62 * (nSlot % 4), 147 + 62 * (nSlot / 4)); }
static void TapSelect(void) { Tap(246, 393); }
static void TapCombine(void) { Tap(227, 417); }
static void TapRecipe(int nRow)
{
    Tap(349, 104);
    TapMain(0x5a + 0xa0, 0x27 + 0x1c + 0x38 * nRow);
}
static void TapJewel(int nPlace) { TapMain(126 + 124 * nPlace, 0xef + 0x25); }

static int FindSlot(const ITEM *pItem) /* in the first bag */
{
    int i;

    for (i = 0; i < INVEN_SLOT_COUNT && INVEN_pItem[0][i] != pItem; i++)
        ;
    CHECK(i < INVEN_SLOT_COUNT);
    return i;
}

static const char *TextData(int nRow)
{
    return MEMORYTEXT_GetText(TEXTDATABASE_GET(nRow)->nText);
}

/* The materials and costs are the RECIPEBASE and MIXTUREBASE rows named */
static void TestMix(void)
{
    ITEM *apJewel[7];
    ITEM *pDagger, *pItem;
    int64_t nMoney;
    int i, nLevel;

    INVEN_AddMoney(1000);
    nMoney = INVEN_GetMoney();
    INVEN_SaveItemData(57, 7);
    INVEN_SaveItemData(28, 6);
    CHECK_EQ(INVEN_GetItemCount(5), 5);
    CHECK_EQ(INVEN_MakeItemList(28, apJewel, 0, 7), 6);
    memset(&s_Npc, 0, sizeof s_Npc);
    s_Npc.nType = CHAR_TYPE_NPC;
    s_Npc.nID = 2;
    UINpc_pGameStateNpc = &s_Npc;
    Open(POPUP_SC_MIX);
    Shot("mix_menu");

    /* recipe 2: a small potion of 3 herbs; two at once */
    Tap(400, 160);
    CHECK_EQ(UIMix_GetState(), UIMIX_MAIN);
    CHECK_EQ(UIMix_GetType(), UIMIX_POTION);
    Tap(319, 228);
    Shot("mix_potion");
    TapCombine();
    Shot("mix_ask");
    CHECK_EQ(INVEN_GetItemCount(5), 5);
    TapYes();
    Shot("mix_done");
    CHECK_EQ(INVEN_GetItemCount(5), 5 + 2);
    CHECK_EQ(INVEN_GetItemCount(57), 7 - 2 * 3);
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_ENTER);
    TapCombine(); /* one herb is left */
    Shot("mix_no_stuff");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetItemCount(57), 1);
    /* recipe 3: the medium one of 2 small ones and 2 herbs */
    INVEN_SaveItemData(57, 4);
    Tap(349, 104);
    CHECK(UIMix_IsOnRecipeListControl());
    Shot("mix_list");
    TapMain(0x5a + 0xa0, 0x27 + 0x1c + 0x38);
    CHECK(!UIMix_IsOnRecipeListControl());
    Tap(135, 228); /* below one comes the most, two */
    Shot("mix_potion_m");
    TapCombine();
    TapYes();
    CHECK_EQ(INVEN_GetItemCount(6), 2);
    CHECK_EQ(INVEN_GetItemCount(5), 7 - 4);
    CHECK_EQ(INVEN_GetItemCount(57), 5 - 4);
    Key(AKEY_ENTER);
    TapMain(0xd5 + 0x25, 0x3e + 0x25);
    Shot("mix_result_desc");
    CHECK(UIDesc_IsOn());
    Key(AKEY_BACK); /* with a touch screen it stays until something else is touched */
    Tap(400, 470);
    if (UIMix_GetState() == UIMIX_MAIN)
        UIMix_Back();
    Frames(3);
    CHECK_EQ(UIMix_GetState(), UIMIX_MENU);

    /* recipe 12: three jewels and 90 become the next one */
    Tap(400, 210);
    CHECK_EQ(UIMix_GetType(), UIMIX_JEWEL);
    TapJewel(0);
    Shot("mix_jewel");
    TapItem(FindSlot(apJewel[0]));
    Shot("mix_jewel_desc");
    TapSelect();
    TapJewel(1);
    TapItem(FindSlot(apJewel[1]));
    TapItem(FindSlot(apJewel[0]));
    TapSelect(); /* already there */
    Shot("mix_jewel_used");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    TapItem(FindSlot(apJewel[1]));
    TapSelect();
    TapCombine();
    Shot("mix_jewel_two");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetItemCount(28), 6);
    TapJewel(2);
    TapItem(0); /* a potion */
    TapSelect();
    Shot("mix_not_jewel");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    TapItem(FindSlot(apJewel[2]));
    TapSelect();
    Shot("mix_jewel_three");
    TapCombine();
    TapYes();
    Shot("mix_jewel_done");
    CHECK_EQ(INVEN_GetItemCount(28), 6 - 3);
    CHECK_EQ(INVEN_GetItemCount(29), 1);
    nMoney -= 90;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_ENTER);
    UIMix_Back();
    Frames(3);

    /* recipe 16: a socket for 8 of item 40 and a jewel */
    pDagger = ITEMSYSTEM_CreateItem(65);
    pDagger->nSocket = 0;
    CHECK(INVEN_SaveItem(pDagger));
    INVEN_SaveItemData(40, 9);
    Tap(400, 260);
    CHECK_EQ(UIMix_GetType(), UIMIX_SOCKET);
    Shot("mix_socket");
    TapCombine();
    CHECK(UIPopupMsg_bOn); /* nothing chosen */
    Key(AKEY_ENTER);
    TapItem(0);
    TapSelect();
    CHECK(UIPopupMsg_bOn); /* a potion */
    Key(AKEY_ENTER);
    TapItem(FindSlot(pDagger));
    TapSelect();
    Shot("mix_socket_ready");
    TapCombine();
    TapYes();
    Shot("mix_socket_done");
    CHECK(ITEM_GetSocketCount(pDagger) > 0);
    CHECK_EQ(INVEN_GetItemCount(40), 9 - 8);
    CHECK_EQ(INVEN_GetItemCount(28), 3 - 1);
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_ENTER);
    INVEN_SaveItemData(40, 8);
    TapItem(FindSlot(pDagger));
    TapSelect();
    Shot("mix_has_socket");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    UIMix_Back();
    Frames(3);

    /* recipe 0: chaos for 60 * 2, 38 * 2, 33 * 6, 34 * 1 and 700 for each level */
    INVEN_SaveItemData(60, 2);
    INVEN_SaveItemData(38, 2);
    INVEN_SaveItemData(33, 8);
    INVEN_SaveItemData(34, 1);
    nLevel = ITEMSYSTEM_GetAbilityLevel(65);
    CHECK_EQ(nLevel, 4);
    Tap(400, 310);
    CHECK_EQ(UIMix_GetType(), UIMIX_CHAOS);
    Tap(349, 104);
    Shot("mix_elements"); /* their recipes come behind the two of the original */
    Tap(349, 104);
    TapRecipe(1); /* recipe 1, the high one, needs a chaos item */
    TapItem(FindSlot(pDagger));
    TapSelect();
    Shot("mix_no_chaos");
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    TapRecipe(0);
    TapItem(FindSlot(pDagger));
    TapSelect();
    Shot("mix_chaos");
    TapCombine(); /* 2800 */
    Shot("mix_chaos_money");
    CHECK(UIPopupMsg_bOn);
    TapYes();
    if (UIPopupMsg_bOn)
        Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(INVEN_GetItemCount(34), 1);
    INVEN_AddMoney(10000);
    nMoney += 10000;
    TapCombine();
    TapYes();
    Shot("mix_chaos_done");
    CHECK(pDagger->nEnchant & ITEM_CHAOS);
    nMoney -= 4 * 700;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(INVEN_GetItemCount(60), 0);
    CHECK_EQ(INVEN_GetItemCount(38), 0);
    CHECK_EQ(INVEN_GetItemCount(33), 8 - 6);
    CHECK_EQ(INVEN_GetItemCount(34), 0);
    Key(AKEY_ENTER);
    Tap((0x102 + 0x66 + 53) * 3 / 4, 417); /* the button for gems */
    CHECK(!UIPopupMsg_bOn);
    UIMix_Back();
    Frames(3);

    /* the book: empty, then recipe 17: 33 * 2, 35 * 7, 28 * 1 */
    Tap(400, 360);
    CHECK_EQ(UIMix_GetType(), UIMIX_BOOK);
    Shot("mix_book_empty");
    TapCombine();
    CHECK(!UIPopupMsg_bOn);
    UIMix_Back();
    Frames(3);
    CHECK(MIXSYSTEM_AddRecipeBook(17));
    CHECK(MIXSYSTEM_AddRecipeBook(22));
    INVEN_SaveItemData(35, 7);
    Tap(400, 360);
    Shot("mix_book");
    CHECK_EQ(MIXSYSTEM_nRecipeListCount, 2);
    TapCombine();
    TapYes();
    Shot("mix_book_done");
    CHECK_EQ(INVEN_GetItemCount(33), 0);
    CHECK_EQ(INVEN_GetItemCount(35), 0);
    CHECK_EQ(INVEN_GetItemCount(28), 1);
    pItem = INVEN_FindItem(136);
    CHECK(pItem != NULL);
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_ENTER);
    UIMix_Back();
    Frames(3);

    /* no room: the materials stay */
    INVEN_RemoveItemData(6, -1);
    INVEN_SaveItemData(57, 40);
    for (i = 0; i < 16; i++) {
        if (INVEN_pItem[0][i] == NULL)
            INVEN_pItem[0][i] = ITEMSYSTEM_CreateItem(65);
    }
    Tap(400, 160);
    TapRecipe(4); /* recipe 6 makes item 10 of 5 and 58 * 2 */
    TapCombine();
    CHECK(UIPopupMsg_bOn);
    Key(AKEY_ENTER);
    TapRecipe(1);
    TapCombine();
    TapYes();
    Shot("mix_no_room");
    CHECK_EQ(INVEN_GetItemCount(6), 0);
    CHECK_EQ(INVEN_GetItemCount(5), 3);
    CHECK_EQ(strcmp(TextData(5), "Not enough inventory space to proceed."), 0);
    Key(AKEY_ENTER);
    UIMix_Back();
    Frames(3);

    /* with the keys */
    Key(AKEY_DPAD_DOWN);
    Shot("mix_key_menu");
    Key(AKEY_ENTER);
    CHECK_EQ(UIMix_GetState(), UIMIX_MAIN);
    Shot("mix_key_main");
    Key(AKEY_ENTER);
    CHECK(UIDesc_IsOn());
    Key(AKEY_BACK);
    CHECK(!UIDesc_IsOn());
    CHECK_EQ(UIMix_GetState(), UIMIX_MAIN);
    Key(AKEY_DPAD_LEFT); /* the button of the list */
    Key(AKEY_ENTER);
    CHECK(UIMix_IsOnRecipeListControl());
    Key(AKEY_BACK);
    CHECK(!UIMix_IsOnRecipeListControl());
    CHECK_EQ(UIMix_GetState(), UIMIX_MAIN);
    Key(AKEY_ENTER);
    Keys(AKEY_DPAD_DOWN, 2);
    Shot("mix_key_list");
    Key(AKEY_ENTER);
    CHECK(!UIMix_IsOnRecipeListControl());
    Key(AKEY_DPAD_DOWN);
    Key(AKEY_DPAD_DOWN);
    Shot("mix_key_recipe"); /* the third jewel, then COMBINE */
    Key(AKEY_BACK);
    CHECK_EQ(UIMix_GetState(), UIMIX_MENU);
    Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
}

/* ---- resting and reviving ------------------------------------------------------------ */

/* The NPC's menu asks these questions; the list of combinations stands in for it */
static void TestService(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    CHAR *apMerc[2];
    int64_t nMoney;
    int i, nCost;

    INVEN_AddMoney(100000);
    nMoney = INVEN_GetMoney();
    for (i = 0; i < 2; i++) {
        apMerc[i] = Hire(42 + i);
        CHECK(apMerc[i] != NULL);
        if (apMerc[i] == NULL)
            return;
        CHECK(PARTY_Include(apMerc[i]));
        CHAR_SetSituation(apMerc[i], CHAR_STATE_NORMAL);
        apMerc[i]->nX = pHero->nX;
        apMerc[i]->nY = pHero->nY;
    }
    memset(&s_Npc, 0, sizeof s_Npc);
    s_Npc.nType = CHAR_TYPE_NPC;
    s_Npc.nID = 2;
    UINpc_pGameStateNpc = &s_Npc;


    pHero->nLife = 1;
    apMerc[0]->nLife = 2;
    apMerc[0]->nMana = 0;
    CHAR_SetSituation(apMerc[1], CHAR_STATE_DEAD);
    apMerc[1]->nLife = 0;
    nCost = 2 * pHero->nLevel; /* EXPRESSBASE row 0x21: the living times the hero's level */
    CHECK_EQ(PARTY_GetRestCost(), nCost);
    Open(POPUP_SC_MIX);
    UINpcRest_Rest_Confirm();
    Shot("rest_ask");
    TapYes();
    Frames(4);
    Shot("rest_dark");
    Frames(20);
    CHECK(!POPUPSTATE_Exist());
    Shot("rest_done");
    nMoney -= nCost;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(pHero->nLife, CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP));
    CHECK_EQ(apMerc[0]->nLife, CHAR_GetAttr(apMerc[0], CHAR_ATTR_MAX_HP));
    CHECK_EQ(apMerc[0]->nMana, CHAR_GetAttr(apMerc[0], CHAR_ATTR_MAX_MP));
    CHECK_EQ(apMerc[1]->nState, CHAR_STATE_DEAD);
    CHECK_EQ(apMerc[1]->nLife, 0);

    /* two for each level of the dead and ten */
    Open(POPUP_SC_MIX);
    UINpcRevive_Revive_Confirm();
    Shot("revive_ask");
    TapYes();
    Shot("revive_dark");
    Frames(20);
    CHECK(!POPUPSTATE_Exist());
    Shot("revive_done");
    nMoney -= 2 * apMerc[1]->nLevel + 10;
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    CHECK_EQ(apMerc[1]->nState, CHAR_STATE_NORMAL);
    CHECK_EQ(apMerc[1]->nLife, CHAR_GetAttr(apMerc[1], CHAR_ATTR_MAX_HP));
    CHECK(abs(apMerc[1]->nX - pHero->nX) < 64 && abs(apMerc[1]->nY - pHero->nY) < 64);

    Open(POPUP_SC_MIX);
    UINpcRevive_NoTargetConfirm();
    Shot("revive_nobody");
    Key(AKEY_ENTER);
    UINpcRevive_NoMoney_Confirm();
    Key(AKEY_ENTER);
    UINpcRest_NoMoney_Confirm();
    Shot("rest_no_money");
    Key(AKEY_ENTER);
    CHECK_EQ(INVEN_GetMoney(), nMoney);
    Key(AKEY_BACK);
    CHECK(!POPUPSTATE_Exist());
}

/* ---- the help pages ---------------------------------------------------------------- */

/* They are a part of the system menu, another module: this scene takes its place. It
 * is put over the list of combinations, which is what opens and closes. */
static ControlObject *s_pHelpBase;

static void HelpProcess(void)
{
    UIHelp_Process();
    SHOPUI_DrawBackground();
    GRPX_Start();
    UIHelp_Draw();
    GRPX_End();
}

static int64_t HelpEvent(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType == CONTROL_INPUT_KEYPRESS)
        UIHelp_PressButtonEvent();
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        UIHelp_ReleaseButtonEvent();
    else
        TouchHandle_Event(s_pHelpBase, nType, (const void *)nParam, NULL);
    return 0;
}

static void TapHelp(int nRow) { TapMain(0x2f + 0x80, 0x1b + 0x1c + 0x40 * nRow); }

static void TestHelp(void)
{
    POPUPSTATE *pState;
    int i;

    memset(&s_Npc, 0, sizeof s_Npc);
    s_Npc.nType = CHAR_TYPE_NPC;
    s_Npc.nID = 2;
    UINpc_pGameStateNpc = &s_Npc;
    Open(POPUP_SC_MIX);
    pState = (POPUPSTATE *)Array_GetData(&g_arrPopupStack) + Array_GetCount(&g_arrPopupStack) - 1;
    CHECK_EQ(pState->nID, POPUP_SC_MIX);
    s_pHelpBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    UIHelp_CreateMainControl(UIGameMenu_CreateMainControl(s_pHelpBase));
    UIHelp_Enter();
    pState->fpProcess = HelpProcess;
    pState->fpEvent = HelpEvent;
    CHECK_EQ(UIHelp_ui8State, UIHELP_CONTROLS);
    Shot("help_controls");
    TapMain(0x15e + 189 + 90, 0xf + 30); /* a part of the picture */
    Shot("help_controls4");
    TapHelp(1);
    CHECK_EQ(UIHelp_ui8State, UIHELP_GAMEMENU);
    Shot("help_menu");
    TapHelp(2);
    CHECK_EQ(UIHelp_ui8State, UIHELP_TEXT);
    Shot("help_class");
    TapHelp(4);
    Shot("help_stats");
    TapHelp(2); /* longer than the page */
    jEventQueuePush(JEV_TOUCH_PRESS, 330, 230, 1, 1); /* drag the text up */
    Frames(2);
    for (i = 0; i < 10; i++) {
        jEventQueuePush(JEV_TOUCH_DRAG, 330, 220 - 10 * i, 1, 1);
        Frames(2);
    }
    jEventQueuePush(JEV_TOUCH_RELEASE, 330, 130, 1, 1);
    Frames(20);
    Shot("help_scrolled");
    /* the keys take the first row again; the last is above it */
    Key(AKEY_DPAD_UP);
    Shot("help_key_last");
    Key(AKEY_ENTER);
    CHECK_EQ(UIHelp_ui8State, UIHELP_TEXT);
    Key(AKEY_DPAD_UP);
    Key(AKEY_ENTER);
    Shot("help_questions");
    UIHelp_Terminate();
    TouchHandle_DeleteControl(s_pHelpBase);
    UIHelp_Exit();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    Frames(3);
    CHECK(!POPUPSTATE_Exist());
}

/* ---- everybody is dead -------------------------------------------------------------- */

static void TestWipeout(void)
{
    const int nState = GAMESTATE_nState;

    APPINFO_nEtcInfo &= (uint8_t)~0x1e;
    Open(POPUP_SC_WIPEOUT);
    CHECK(POPUPSTATE_Exist());
    Shot("wipeout");
    CHECK_EQ(APPINFO_nEtcInfo & 0x1e, 2 << GAMEINFO_nActiveSlot); /* noted for the next load */
    Key(AKEY_DPAD_DOWN); /* offline: there is only one row, no revival to buy */
    Key(AKEY_BACK); /* does not lead out */
    CHECK(POPUPSTATE_Exist());
    Key(AKEY_DPAD_UP);
    Key(AKEY_ENTER);
    Shot("wipeout_exit");
    CHECK(UIPopupMsg_bOn);
    CHECK_EQ(GAMESTATE_nState, nState);
    Key(AKEY_ENTER);
    CHECK(GAMESTATE_nState != nState || STATE_nState == STATE_MAINMENU);
}

/* ---- the portal scroll (teleport.h) ------------------------------------------------- */

static CHAR *AddMercenary(int nClass)
{
    CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, nClass);

    CHECK(pChar != NULL);
    pChar->nX = PLAYER_pActivePlayer->nX;
    pChar->nY = PLAYER_pActivePlayer->nY;
    CHECK(PARTY_Include(pChar));
    return pChar;
}

/* Waits until the hero is on map nMapID and can move */
static void WaitForMap(int nMapID)
{
    for (int i = 0; i < 100 && (MAP_nID != nMapID || GAMESTATE_nState != GAMESTATE_PLAY); i++)
        Frames(1);
    CHECK_EQ(MAP_nID, nMapID);
    CHECK_EQ(GAMESTATE_nState, GAMESTATE_PLAY);
}

static void TestPortal(void)
{
    static const int s_anVillage[TELEPORT_VILLAGE_COUNT] = { 37, 59, 63, 67, 93, 125, 178, 185, 228, 325 };
    const int nScroll = TELEPORT_GetScrollID();
    const char *apText[TELEPORT_CHOICE_MAX], *szTitle;
    CHAR *apParty[3];
    int64_t nMoney;
    int nLeft;

    CHECK(nScroll > 0);
    INVEN_AddMoney(1000000);
    nMoney = INVEN_GetMoney();
    OpenStore(2, NPCTASK_GOODS); /* the last but one, before the fairy */
    CHECK_EQ(ITEM_GetID(DEALSYSTEM_pSaleList[DEALSYSTEM_GetSaleCount() - 2].pItem), nScroll);
    DragGoods(-200);
    TapGoods(22, GOODS_END);
    Shot("portal_desc");
    TapBuy();
    CHECK(UIInputItemCount_IsOn());
    CHECK_EQ(UIInputItemCount_i32Price, 500);
    Hold(479, 168, 30);
    nLeft = (int)UIInputItemCount_i32InputCount;
    CHECK(nLeft > TELEPORT_VILLAGE_COUNT);
    Tap(311, 335);
    TapYes();
    CHECK_EQ(INVEN_GetMoney(), nMoney - nLeft * 500);
    CHECK_EQ(INVEN_GetItemCount(nScroll), nLeft);
    CHECK(ITEM_GetSellPrice(INVEN_FindItem(nScroll)) < 500);
    Key(AKEY_ENTER);
    CloseStore();

    apParty[0] = PLAYER_pActivePlayer;
    apParty[1] = AddMercenary(1);
    apParty[2] = AddMercenary(2);
    TELEPORT_SetVisited(0);
    TELEPORT_Open(); /* nowhere to go */
    CHECK(!TELEPORT_IsChoosing());
    TELEPORT_SetVisited((1u << TELEPORT_VILLAGE_COUNT) - 1);
    for (int i = 0; i < TELEPORT_VILLAGE_COUNT; i++) {
        const int nFrom = MAP_nID;
        int nCount;

        TELEPORT_Open();
        CHECK(TELEPORT_IsChoosing());
        nCount = TELEPORT_GetChoices(apText, &szTitle);
        CHECK_EQ(nCount, i == 0 ? TELEPORT_VILLAGE_COUNT + 1 : TELEPORT_VILLAGE_COUNT);
        TELEPORT_Choose(i == 0 ? 0 : i - 1); /* the one where the hero is, is not in the list */
        CHECK(!TELEPORT_IsHidden(apParty[0]));
        Frames(40);
        CHECK_EQ(MAP_nID, nFrom); /* the circle goes first */
        CHECK(TELEPORT_IsCasting());
        for (int j = 0; j < 3; j++)
            CHECK(TELEPORT_IsHidden(apParty[j]));
        WaitForMap(s_anVillage[i]);
        CHECK_EQ(INVEN_GetItemCount(nScroll), --nLeft);
        for (int j = 0; j < 3; j++) { /* apart from each other, and not in a wall */
            const CHAR *pChar = apParty[j], *pNext = apParty[(j + 1) % 3];

            CHECK(!MAP_IsBlocking(pChar->nX >> 4, pChar->nY >> 4));
            if (abs(pChar->nX - pNext->nX) < 12 && abs(pChar->nY - pNext->nY) < 12) {
                fprintf(stderr, "map %d: two in one place\n", MAP_nID);
                s_nFailed++;
            }
        }
        Frames(25);
        for (int j = 0; j < 3; j++)
            CHECK(!TELEPORT_IsHidden(apParty[j]));
        CHECK(KEY_bActive);
    }
    TELEPORT_Open();
    TELEPORT_Choose(-1); /* stays, and keeps the scroll */
    Frames(5);
    CHECK_EQ(INVEN_GetItemCount(nScroll), nLeft);
    CHECK(!TELEPORT_IsCasting() && !TELEPORT_IsChoosing());
    CHECK_EQ(GAMESTATE_nState, GAMESTATE_PLAY);
}

/* The story goes on where no village is (storyway.h): the pits stay open, and the scroll goes there */
static int CountPits(void)
{
    int nCount = 0;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++)
        nCount += CHARSYSTEM_pPool[i].nState == CHAR_STATE_NORMAL && CHARSYSTEM_pPool[i].nType == CHAR_TYPE_NPC &&
                  CHARSYSTEM_pPool[i].nID == 308;
    return nCount;
}

static void TestStoryWay(void)
{
    const char *apText[TELEPORT_CHOICE_MAX], *szTitle;
    CHAR *pHero = PLAYER_pActivePlayer;

    CHECK(STORYWAY_Get(~0u) == NULL); /* nothing has happened yet */
    MAPSYSTEM_ChangeMap(98, 4, 30, DIR_DOWN);
    CHECK_EQ(CountPits(), 0);
    CHECK_EQ(MAPSYSTEM_nLinkCount, 4); /* those of the file */

    EVTSYSTEM_SetEventState(125, 1); /* the part with Pendrik Village */
    CHECK(STORYWAY_Get(0) != NULL && STORYWAY_Get(0)->nMapID == 85);
    CHECK(STORYWAY_Get(1 << 4) == NULL);
    EVTSYSTEM_SetEventState(148, 1); /* they have fallen */
    CHECK(STORYWAY_Get(~0u) != NULL && STORYWAY_Get(~0u)->nMapID == 100);
    MAPSYSTEM_ChangeMap(93, 33, 28, DIR_LEFT); /* the same map would not be loaded again */
    MAPSYSTEM_ChangeMap(98, 4, 30, DIR_DOWN);
    CHECK_EQ(CountPits(), 2);
    pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    CHAR_SetDirection(pHero, DIR_DOWN);
    Frames(20);
    Shot("pit");
    for (int i = 0; i < 40 && MAP_nID == 98; i++) { /* walks into it */
        pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
        Key(AKEY_DPAD_DOWN);
    }
    WaitForMap(100);
    CHECK(!MAP_IsBlocking(pHero->nX >> 4, pHero->nY >> 4));
    CHECK(EVTSYSTEM_GetEventState(148));

    TELEPORT_SetVisited(1 << 4 | 1 << 0);
    INVEN_SaveItemData(TELEPORT_GetScrollID(), 2);
    MAPSYSTEM_ChangeMap(93, 33, 28, DIR_LEFT);
    Frames(5);
    TELEPORT_Open();
    CHECK(TELEPORT_IsChoosing());
    CHECK_EQ(TELEPORT_GetChoices(apText, &szTitle), 3); /* Berkel Capital, the way back, "Stay here" */
    CHECK(strstr(apText[1], "Land of Exile") != NULL);
    Frames(10);
    Shot("way_back");
    TELEPORT_Choose(1);
    Frames(40);
    WaitForMap(100);

    EVTSYSTEM_SetEventState(156, 1); /* they are back in Berkel Capital: nobody needs to go there any more */
    CHECK(STORYWAY_Get(1) == NULL);
    MAPSYSTEM_ChangeMap(98, 4, 30, DIR_DOWN);
    CHECK_EQ(CountPits(), 0);

    pHero->nX = 0 * 16 + 8; /* an event for another map has left him in a wall */
    pHero->nY = 0 * 16 + 8;
    CHECK(MAP_IsBlocking(0, 0));
    STORYWAY_LeaveWalls();
    CHECK(!MAP_IsBlocking(pHero->nX >> 4, pHero->nY >> 4));
}

/* ---- the elemental trial (trial.h, element.h) ---- */

static CHAR *FindChar(int nType, int nID)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState == CHAR_STATE_NORMAL && pChar->nType == nType && pChar->nID == nID)
            return pChar;
    }
    return NULL;
}

/* In the bags and on the ground */
static int CountMaterial(int nItemID)
{
    int nCount = INVEN_GetItemCount(nItemID);

    for (int i = 0; i < MAPITEMSYSTEM_nCount; i++)
        nCount += ITEM_GetID(MAPITEMSYSTEM_pPool[i].pItem) == nItemID;
    return nCount;
}

/* They begin out of sight, in different parts of the map, and nobody in a wall */
static void CheckPacks(void)
{
    const CHAR *pFirst = NULL;
    int nFar = 0;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];
        const int nX = pChar->nX >> 4, nY = pChar->nY >> 4;

        if (pChar->nType != CHAR_TYPE_MONSTER || pChar->nState == CHAR_STATE_FREE)
            continue;
        CHECK(!MAP_IsBlocking(nX, nY));
        CHECK(abs(nX - (PLAYER_pActivePlayer->nX >> 4)) > 9 || abs(nY - (PLAYER_pActivePlayer->nY >> 4)) > 6);
        if (pFirst == NULL)
            pFirst = pChar;
        nFar = MATH_Max(nFar, MATH_GetDistance(nX, nY, pFirst->nX >> 4, pFirst->nY >> 4));
    }
    CHECK(nFar > 5);
}

/* A potion does nothing there; a red gem heals, and stays where it is while nobody is hurt */
static void TestTrialGem(CHAR *pHero)
{
    const int nMax = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP), nPotions = INVEN_GetItemCount(5);

    INVEN_SaveItemData(5, 2);
    pHero->nLife = nMax / 2;
    CHECK(!CHAR_UseItemEx(pHero, INVEN_FindItem(5), 0));
    CHECK(pHero->nLife == nMax / 2 && INVEN_GetItemCount(5) == nPotions + 2);
    MAPITEMSYSTEM_CreateItem(TRIAL_GetGemID(), 1, pHero->nX, pHero->nY);
    CHAR_PickItemAll(pHero, 12);
    CHECK_EQ(pHero->nLife, nMax / 2 + nMax / 10);
    CHECK_EQ(CountMaterial(TRIAL_GetGemID()), 0);
    for (int i = 0; i < PARTY_MAX; i++) {
        if (PARTY_GetMember(i) != NULL)
            PARTY_GetMember(i)->nLife = CHAR_GetAttr(PARTY_GetMember(i), CHAR_ATTR_MAX_HP);
    }
    MAPITEMSYSTEM_CreateItem(TRIAL_GetGemID(), 1, pHero->nX, pHero->nY);
    CHAR_PickItemAll(pHero, 12);
    CHECK_EQ(CountMaterial(TRIAL_GetGemID()), 1);
    CHECK_EQ(INVEN_GetItemCount(TRIAL_GetGemID()), 0);
    Shot("trial_gem");
}

/* They lie all over the map but not where the party comes to, hurt whoever stands on them and never kill */
static void TestTrialTraps(CHAR *pHero)
{
    const int nX = pHero->nX, nY = pHero->nY, nMax = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);

    for (int nKind = 0; nKind < TRIALTRAP_KINDS; nKind++) {
        CHECK(TRIALTRAP_GetCount(nKind) > 0 || nKind == TRIALTRAP_RAM || nKind == TRIALTRAP_BLADES); /* these need much room */
        if (TRIALTRAP_GetCount(nKind) == 0)
            continue;
        for (int i = 0; i < TRIALTRAP_GetCount(nKind); i++) {
            int nTrapX, nTrapY;

            TRIALTRAP_GetPlace(nKind, i, &nTrapX, &nTrapY);
            CHECK(!MAP_IsBlocking(nTrapX / 16, nTrapY / 16));
            CHECK(MATH_Abs(nTrapX / 16 - TRIALMAP_START_X) > 6 || MATH_Abs(nTrapY / 16 - TRIALMAP_START_Y) > 6);
            CHECK(!TRIALTRAP_IsDangerous(nTrapX, nTrapY)); /* they sleep */
        }
        pHero->nLife = nMax;
        for (int i = 0; i < 400; i++) {
            int nTrapX, nTrapY;

            TRIALTRAP_GetPlace(nKind, 0, &nTrapX, &nTrapY);
            pHero->nX = (int16_t)nTrapX;
            pHero->nY = (int16_t)nTrapY;
            TRIALTRAP_Process(TRIAL_WAVES);
        }
        CHECK(pHero->nLife < nMax && pHero->nLife >= 1);
        pHero->nLife = 2;
        for (int i = 0; i < 400; i++)
            TRIALTRAP_Process(TRIAL_WAVES);
        CHECK_EQ(pHero->nLife, 1);
        TRIALTRAP_Process(0);
    }
    pHero->nX = (int16_t)nX;
    pHero->nY = (int16_t)nY;
    pHero->nLife = nMax;
}

/* Kills what the wave has brought. How many there were */
static int ClearWave(void)
{
    int nKilled = 0;

    for (int i = 0; i < 300 && !TRIAL_IsFighting(); i++)
        Frames(1);
    CHECK(TRIAL_IsFighting());
    CheckPacks();
    Frames(12);
    if (TRIAL_GetWave() == 3)
        Shot("trial");
    for (int k = 0; k < 60 && TRIAL_IsFighting(); k++) {
        for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            CHAR *pChar = &CHARSYSTEM_pPool[i];

            if (pChar->nType != CHAR_TYPE_MONSTER || pChar->nState != CHAR_STATE_NORMAL)
                continue;
            CHECK(pChar->nID >= TRIAL_GetMonsterID(TRIAL_GetElement(), 0)); /* none of the story */
            pChar->nLife = 1;
            CHAR_AddDamage(PLAYER_pMainPlayer, pChar, 100, CHAR_HIT_NORMAL, 0);
            nKilled++;
        }
        PLAYER_pMainPlayer->nLife = CHAR_GetAttr(PLAYER_pMainPlayer, CHAR_ATTR_MAX_HP);
        Frames(1);
    }
    CHECK(!TRIAL_IsFighting());
    return nKilled;
}

static void TestTrialFight(int nElement)
{
    const int nEmber = TRIAL_GetItemID(nElement, TRIALITEM_SHARD), nCore = TRIAL_GetItemID(nElement, TRIALITEM_CORE);
    const int nPoints = ELEMENT_GetPoints(nElement), nClears = TRIAL_GetClears(nElement);
    const int nRunes = INVEN_GetItemCount(TRIAL_GetItemID(nElement, TRIALITEM_RUNE)), nDifficulty = TRIAL_GetDifficulty();
    const int nExperience = (int)PLAYER_pMainPlayer->nExperience;
    CHAR *pBox;

    TRIAL_Start(nElement);
    Frames(20);
    WaitForMap(381);
    CHECK(TRIAL_IsOn() && TRIAL_GetWave() == 1 && TRIAL_GetElement() == nElement);
    CHECK(MAP_IsNoSave(MAP_nID) && MAPSYSTEM_nLinkCount == 0);
    CHECK(FindChar(CHAR_TYPE_NPC, TRIAL_GetKeeperID()) != NULL);
    CHECK(MAP_nW == TRIALMAP_W && MAP_nH == TRIALMAP_H);
    TestTrialGem(PLAYER_pActivePlayer);
    TestTrialTraps(PLAYER_pActivePlayer);
    for (int nWave = 1; nWave <= TRIAL_WAVES; nWave++) {
        CHECK_EQ(TRIAL_GetWave(), nWave);
        CHECK_EQ(ClearWave(), nWave % 5 == 0 ? 3 : 4 + nWave / 8);
        if (nWave % 5 != 0)
            continue;
        CHECK(nWave != 5 || TRIAL_GetTimeLeft() == TRIAL_TIME); /* the clock is full again */
        Frames(3);
        pBox = FindChar(CHAR_TYPE_NPC, 212);
        CHECK(pBox != NULL);
        Shot("trial_chest");
        CHAR_OpenTreasureBox(PLAYER_pActivePlayer, pBox);
        CHAR_OpenTreasureBox(PLAYER_pActivePlayer, pBox); /* not twice */
        CHECK_EQ(CountMaterial(nCore), nWave == 5 ? 1 : 3);
        Frames(40);
        Shot("trial_drops");
    }
    CHECK_EQ(CountMaterial(TRIAL_GetItemID(nElement, TRIALITEM_RUNE)), nRunes + 1);
    CHECK_EQ(ELEMENT_GetPoints(nElement), nPoints + 3);
    CHECK(TRIAL_GetBestWave(nElement) == TRIAL_WAVES && TRIAL_GetClears(nElement) == nClears + 1);
    CHECK_EQ(TRIAL_GetDifficulty(), nDifficulty + 1);
    CHECK_EQ((int)PLAYER_pMainPlayer->nExperience, nExperience); /* none there */
    MAPITEMSYSTEM_CreateItem(nEmber, 2, PLAYER_pActivePlayer->nX + 90, PLAYER_pActivePlayer->nY); /* comes along */
    Frames(160);
    WaitForMap(325);
    CHECK(!TRIAL_IsOn());
    CHECK(INVEN_GetItemCount(nEmber) >= 2); /* and so does what the chest had */
    CHECK(INVEN_GetItemCount(nCore) == 3 && INVEN_GetItemCount(TRIAL_GetItemID(nElement, TRIALITEM_RUNE)) == nRunes + 1);
}

/* The element covers all of the weapon but the string of a bow, and its icon is drawn with it */
static void TestTrialLook(const ITEM *pWeapon, int nElement)
{
    uint8_t aSword[] = {0, 1, 2, 1}, aBow[] = {0, 1, 2, 1};

    CHECK(WEAPONFX_Mark(aSword, 4, 0) == 3 && aSword[0] == 0 && aSword[2] == 1);
    CHECK(WEAPONFX_Mark(aBow, 4, 1) == 2 && aBow[2] == 0);
    CHECK_EQ(ELEMENT_FromItem(pWeapon), nElement);
    CHECK(!WEAPONICON_Draw(ITEM_GetData(pWeapon), WEAPONFX_NONE, 0, 0, 100));
    CHECK(WEAPONICON_Draw(ITEM_GetData(pWeapon), nElement + 1, 0, 0, 100));
    CHECK(!WEAPONICON_Draw(ITEMDATABASE_GET(TRIAL_GetItemID(nElement, TRIALITEM_CORE)), nElement + 1, 0, 0, 100));
}

/* Each element has a recipe with its own shard, which puts it on a weapon that has none */
static void TestTrialRecipe(CHAR *pHero)
{
    ITEM *pWeapon = CHAR_GetEquipItem(pHero, CHAR_EQUIP_WEAPON);
    const int nWeaponID = ITEM_GetID(pWeapon);
    int nFound = 0;

    CHECK(MIXSYSTEM_CreateRecipeList(1, 1));
    CHECK_EQ(MIXSYSTEM_nRecipeListCount, 2 + ELEMENT_COUNT);
    for (int i = 0; i < RECIPEBASE_nRecordCount; i++) {
        const int nElement = TRIAL_GetRecipeElement(i);
        ITEM *pItem, *pOther;

        if (nElement < 0)
            continue;
        nFound |= 1 << nElement;
        pItem = nElement == ELEMENT_FIRE ? pWeapon : ITEMSYSTEM_CreatePerfectItem(nWeaponID);
        pOther = ITEMSYSTEM_CreatePerfectItem(TRIAL_GetItemID(nElement, TRIALITEM_CORE));
        CHECK_EQ(MIXSYSTEM_GetStuffItem(i, 0), TRIAL_GetItemID(nElement, TRIALITEM_SHARD));
        CHECK_EQ(MIXSYSTEM_GetStuffCount(i, 0), 15);
        CHECK_EQ(MIXSYSTEM_GetStuffItem(i, 1), TRIAL_GetItemID(nElement, TRIALITEM_RUNE));
        CHECK(pItem != NULL && pOther != NULL);
        CHECK_EQ(ITEM_GetID(pOther), TRIAL_GetItemID(nElement, TRIALITEM_CORE));
        CHECK_EQ(MIXSYSTEM_CheckMixture(i, pOther), MIXCHECK_NOT_WEAPON);
        CHECK_EQ(MIXSYSTEM_CheckMixture(i, pItem), MIXCHECK_OK);
        CHECK_EQ(MIXSYSTEM_GetCost(i, pItem), 20 * ITEM_GetAbilityLevel(pItem));
        CHECK_EQ(MIXSYSTEM_MakeItem(i, &pItem), 0);
        CHECK_EQ(MIXSYSTEM_CheckMixture(i, pItem), MIXCHECK_HAS_ELEMENT);
        TestTrialLook(pItem, nElement);
    }
    CHECK_EQ(nFound, (1 << ELEMENT_COUNT) - 1);
    CHAR_ResetAttrUpdatedAll(pHero);
    CHECK_EQ(ELEMENT_GetChance(pHero, ELEMENT_FIRE), ELEMENT_GetInfo(ELEMENT_FIRE)->nChance);
}

/* Every talent of every element: the rings open one after the other, and each has a text and a value */
static void TestTalents(void)
{
    char szText[256];

    for (int e = 0; e < ELEMENT_COUNT; e++) {
        ELEMENT_Initialize();
        CHECK(!ELEMENT_Learn(e, 0));
        ELEMENT_AddPoints(e, 200);
        CHECK_EQ(ELEMENT_GetPoints(e), ELEMENT_POINTS);
        for (int k = 0; k < ELEMENT_TALENTS; k++) {
            const ELEMENTTALENT *pTalent = &ELEMENT_GetInfo(e)->aTalent[k];
            const int nValue = ELEMENT_GetValue(e, pTalent->nKind);

            if (k % ELEMENT_NODES == 0)
                ELEMENT_Reset(e);
            CHECK(ELEMENT_GetRing(k) == 0 || ELEMENT_GetSpent(e, k / ELEMENT_NODES) >= ELEMENT_GetNeed(ELEMENT_GetRing(k)));
            CHECK(k % ELEMENT_NODES != 0 || !ELEMENT_IsOpen(e, k + 1));
            for (int i = 0; i < ELEMENT_GetMaxRank(k); i++)
                CHECK(ELEMENT_Learn(e, k));
            CHECK(!ELEMENT_Learn(e, k));
            CHECK(k % ELEMENT_NODES == 0 || ELEMENT_GetValue(e, pTalent->nKind) > nValue);
            ELEMENT_Describe(e, k, 1, szText, sizeof szText);
            CHECK(strlen(pTalent->szName) > 0 && strlen(szText) > 10 && strchr(szText, '#') == NULL);
        }
        CHECK_EQ(ELEMENT_GetSpent(e, -1), 14);
    }
    ELEMENT_Initialize();
}

static CHAR *AddTrialMonster(const CHAR *pHero)
{
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, TRIAL_GetMonsterID(ELEMENT_FIRE, TRIALMONSTER_FIRST));

    pMonster->nX = (int16_t)(pHero->nX + 32);
    pMonster->nY = pHero->nY;
    CHAR_SetSituation(pMonster, CHAR_STATE_NORMAL);
    return pMonster;
}

/* What an element sets off hurts, and marks those that it can mark; none of them breaks with all talents */
static void TestElementFight(CHAR *pHero, CHAR *pMate)
{
    uint8_t aSave[ELEMENT_SAVE_SIZE];
    static const uint8_t s_aOld[] = {0x46, 0x54, 1, 6, 4, 3, 2, 1, 0, 0};

    for (int e = 0; e < ELEMENT_COUNT; e++) {
        CHAR *pMonster = AddTrialMonster(pHero);
        const int nLife = pMonster->nLife;

        ELEMENT_AddPoints(e, ELEMENT_POINTS);
        for (int i = 0; i < 3; i++) {
            for (int k = 0; k < ELEMENT_TALENTS; k++)
                ELEMENT_Learn(e, k);
        }
        CHECK_EQ(ELEMENT_GetSpent(e, -1), ELEMENT_POINTS);
        ELEMENT_Strike(pHero, pMonster, e, CHAR_GetUsualDamage(pHero));
        for (int i = 0; i < 100; i++) {
            ELEMENT_Process();
            ELEMENTFX_Process();
        }
        CHECK(pMonster->nLife < nLife); /* poison takes a while */
        CHECK(!ELEMENT_IsMarked(pMonster, e) || ELEMENT_GetInfo(e)->szMarked != NULL);
        CHARSYSTEM_Remove(pMonster);
        ELEMENT_Forget(pMonster);
        CHECK(!ELEMENT_IsMarked(pMonster, e));
        pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    }
    {
        CHAR *pMonster = AddTrialMonster(pHero);

        CHECK_EQ(ELEMENT_GetDamage(pMate, pMonster, 1000), 1000); /* no weapon with an element */
        CHECK(ELEMENT_GetDamage(pHero, pMonster, 1000) >= 1000);
        CHECK_EQ(ELEMENT_GetDamage(pMonster, pMate, 10), 10);
        CHECK(ELEMENT_GetDamage(pMonster, pHero, 1000) <= 1000);
        CHARSYSTEM_Remove(pMonster);
    }
    CHECK_EQ(ELEMENT_Save(aSave), ELEMENT_SAVE_SIZE);
    ELEMENT_Load(NULL, NULL);
    CHECK_EQ(ELEMENT_GetSpent(ELEMENT_HELL, -1), 0);
    ELEMENT_Load(aSave, NULL);
    CHECK_EQ(ELEMENT_GetSpent(ELEMENT_HELL, -1), ELEMENT_POINTS);
    ELEMENT_Load(NULL, s_aOld); /* version 5 of the test: its points come back */
    CHECK(ELEMENT_GetPoints(ELEMENT_FIRE) == 10 && ELEMENT_GetSpent(ELEMENT_FIRE, -1) == 0);
    ELEMENT_Initialize();
}

/* The same number gives the same map, another one another, and there is room in each */
static void TestTrialMaps(void)
{
    uint8_t *pFile = NULL, *pMap = NULL, *pFirst, *pAgain, *pOther;
    int nSize, nFirst, nAgain, nOther;

    CHECK(RES_LoadToPool("m381.dat", &pFile, &nSize) == 0 && pFile[0] == 1);
    CHECK(LZMA_Decode(pFile + 1, nSize, &pMap, &nSize));
    for (int i = 0; i < TRIALGROUND_COUNT * TRIALSHAPE_COUNT; i++) {
        const int nGround = i % TRIALGROUND_COUNT, nShape = i / TRIALGROUND_COUNT;

        pFirst = TRIALMAP_Build(pMap, nSize, nGround, nShape, 7, &nFirst);
        pAgain = TRIALMAP_Build(pMap, nSize, nGround, nShape, 7, &nAgain);
        pOther = TRIALMAP_Build(pMap, nSize, nGround, nShape, 8, &nOther);
        CHECK(pFirst != NULL && pAgain != NULL && pOther != NULL);
        CHECK(nFirst == nAgain && memcmp(pFirst, pAgain, (size_t)nFirst) == 0);
        CHECK(nFirst != nOther || memcmp(pFirst, pOther, (size_t)nFirst) != 0);
        MEM_Free(pFirst);
        MEM_Free(pAgain);
        MEM_Free(pOther);
    }
    CHECK(TRIALMAP_Build(pMap, 100, TRIALGROUND_DESERT, TRIALSHAPE_OPEN, 7, &nOther) == NULL); /* not the map that it knows */
    MEM_Free(pMap);
    MEM_Free(pFile);
}

/* Whoever comes back finds another look and another shape */
static void TestTrialLooks(void)
{
    for (int i = 0, nLast = -1, nLastShape = -1; i < 40; i++) {
        int nLook;

        TRIALLOOK_Choose(ELEMENT_NATURE, -1, -1); /* whose looks are all different */
        nLook = TRIALLOOK_GetGround() * 16 + TRIALLOOK_GetMapColor();
        CHECK(nLook != nLast && TRIALLOOK_GetShape() != nLastShape);
        CHECK(TRIALLOOK_GetShape() >= 0 && TRIALLOOK_GetShape() < TRIALSHAPE_COUNT);
        nLast = nLook;
        nLastShape = TRIALLOOK_GetShape();
    }
}

/* Fills the bags with what the next level of nTrait costs */
static void PayFor(const ITEM *pItem, int nTrait)
{
    ARMORTRAITCOST Cost;

    CHECK(ARMORTRAIT_GetCost(pItem, nTrait, &Cost));
    INVEN_AddMoney(Cost.nGold - INVEN_GetMoney());
    for (int i = 0; i < Cost.nStuff; i++) {
        ITEM *pStuff = ITEMSYSTEM_CreatePerfectItem(Cost.aStuff[i].nItemID);

        CHECK(!ARMORTRAIT_CanPay(&Cost));
        CHECK(pStuff != NULL && ARMORTRAIT_GetItemIcon(Cost.aStuff[i].nItemID) >= -1);
        ITEM_SetCount(pStuff, Cost.aStuff[i].nCount);
        CHECK(INVEN_SaveItem(pStuff));
    }
    CHECK(ARMORTRAIT_CanPay(&Cost));
}

static ITEM *MakeArmor(int nClass, int nLevel)
{
    for (int i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        if (ITEMDATABASE_GET(i)->nItemClass == nClass && ITEMSYSTEM_GetEquipLevel(i) >= nLevel &&
            ITEMSYSTEM_GetEquipLevel(i) < nLevel + 20 && !(ITEMDATABASE_GET(i)->nClassMask & ITEMDATA_NOCHANGE))
            return ITEMSYSTEM_CreatePerfectItem(i);
    }
    return NULL;
}

/* How much of 1000 damage the hero takes from it */
static int TakeFrom(int nMonsterID, CHAR *pHero)
{
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nMonsterID);
    const int nDamage = ARMORTRAIT_GetDamage(pMonster, pHero, 1000);

    CHARSYSTEM_Remove(pMonster);
    return nDamage;
}

static int CountDrops(int nItemID)
{
    int nCount = 0;

    for (int i = 0; i < MAPITEMSYSTEM_POOL_SIZE; i++) {
        const ITEM *pItem = i < MAPITEMSYSTEM_nCount ? MAPITEMSYSTEM_pPool[i].pItem : NULL;

        nCount += pItem != NULL && ITEM_GetID(pItem) == nItemID;
    }
    return nCount;
}

/* The armour sellers put an attribute onto armour: what it costs, how high it goes and what it does */
/* Taps the tab of the bags in the window ENHANCE, which comes after those of the party */
static void TapEnhanceBags(const char *szShot)
{
    const int nPlace = PARTY_GetSize();
    int w, h;

    plat_get_logical_size(&w, &h);
    Tap(52 * w / (int)SGL_GetScreenWidth(), (92 + nPlace * 113 + 56) * h / (int)SGL_GetScreenHeight());
    Frames(3);
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_ENHANCE);
    Shot(szShot);
}

/* Each kind of piece takes a material of its own, and that comes from two parts of the world and nowhere else */
static void TestArmorPieces(int nBoss)
{
    static const uint8_t s_aClass[ARMORPIECE_COUNT] = {13, 14, 17, 11, 15, 16};
    static const uint16_t s_aMap[ARMORPIECE_COUNT][2] = {{71, 240}, {46, 182}, {155, 326}, {139, 236}, {42, 231}, {154, 319}};

    for (int i = 0; i < ARMORPIECE_COUNT; i++) {
        ITEM *pItem = MakeArmor(s_aClass[i], 20);
        ARMORTRAITCOST Cost;

        CHECK(pItem != NULL && ARMORTRAIT_GetPiece(pItem) == i);
        CHECK(ARMORTRAIT_GetCost(pItem, ARMORTRAIT_HEART, &Cost) && Cost.nStuff == 2);
        CHECK(Cost.aStuff[0].nItemID == ARMORTRAIT_GetItemID(ARMORTRAIT_PIECE + i) && Cost.aStuff[0].nCount == 1);
        ITEMPOOL_Free(pItem);
        for (int k = 0; k < 2; k++) {
            CHAR *pMonster;

            MAPSYSTEM_ChangeMap(s_aMap[i][k], 10, 10, DIR_UP);
            Frames(20);
            pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nBoss);
            while (MAPITEMSYSTEM_nCount > 0)
                MAPITEMSYSTEM_DestroySlot(0);
            CHARSYSTEM_DropItem(pMonster);
            for (int n = 0; n < ARMORPIECE_COUNT; n++)
                CHECK_EQ(CountDrops(ARMORTRAIT_GetItemID(ARMORTRAIT_PIECE + n)), n == i ? 3 : 0);
            CHARSYSTEM_Remove(pMonster);
        }
    }
    CHECK(ARMORTRAIT_GetPieceOfMap(63) < 0 && ARMORTRAIT_GetPieceOfMap(0) < 0);
    /* saves hold these numbers: the materials from before have theirs still */
    CHECK_EQ(ARMORTRAIT_GetItemID(ARMORTRAIT_SIGIL) + 1, ARMORTRAIT_GetItemID(ARMORTRAIT_PIECE));
    CHECK_EQ(strcmp(MEMORYTEXT_GetText(ITEMDATABASE_GET(ARMORTRAIT_GetItemID(ARMORTRAIT_SIGIL))->nNameText), "Guardian Sigil"), 0);
}

static void TestEnhance(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    static const uint8_t s_aStore[][2] = {{63, 0}, {67, 0}, {93, 0}, {185, 0}, {230, 0}}; /* some of the villages */
    ITEM *pOld = CHAR_GetEquipItem(pHero, CHAR_EQUIP_BODY), *pBody = MakeArmor(11, 80), *pLow = MakeArmor(10, 20);
    const int nBoss = 340; /* Mutated Abbot, level 92 */
    ARMORTRAITCOST Cost;
    CHAR *pMonster;
    int nLevel, nLife, nMana;

    for (size_t i = 0; i < sizeof s_aStore / sizeof s_aStore[0]; i++) {
        MAPSYSTEM_ChangeMap(s_aStore[i][0], 10, 10, DIR_UP);
        Frames(20);
        CHECK(FindNPCByFunction(NPCFUNC_ARMOR) != NULL);
    }
    CHECK(pBody != NULL && pLow != NULL);
    CHECK(ARMORTRAIT_IsArmor(pBody) && !ARMORTRAIT_IsArmor(CHAR_GetEquipItem(pHero, CHAR_EQUIP_WEAPON)));
    CHECK(ARMORTRAIT_FromItem(pBody, &nLevel) == -1 && nLevel == 0);
    CHECK(ARMORTRAIT_GetMaxLevel(pBody) == 5 && ARMORTRAIT_GetMaxLevel(pLow) == 2);
    for (int i = 0; i < ARMORTRAIT_COUNT; i++)
        CHECK(strlen(MEMORYTEXT_GetText(MEMORYTEXT_ARMOR + i)) > 3);

    CHECK(!ARMORTRAIT_Enhance(pBody, ARMORTRAIT_STONE)); /* nothing to pay with */
    for (int i = 1; i <= ARMORTRAIT_LEVELS; i++) {
        PayFor(pBody, ARMORTRAIT_STONE);
        CHECK(ARMORTRAIT_GetCost(pBody, ARMORTRAIT_STONE, &Cost) && Cost.nStuff == (i < 4 ? 2 : i - 1));
        CHECK_EQ(Cost.aStuff[0].nItemID, ARMORTRAIT_GetItemID(ARMORTRAIT_PIECE + ARMORPIECE_BODY));
        CHECK(ARMORTRAIT_Enhance(pBody, ARMORTRAIT_STONE));
        CHECK(ARMORTRAIT_FromItem(pBody, &nLevel) == ARMORTRAIT_STONE && nLevel == i);
        CHECK(INVEN_GetMoney() == 0 && INVEN_GetItemCount(Cost.aStuff[0].nItemID) == 0);
    }
    CHECK(!ARMORTRAIT_GetCost(pBody, ARMORTRAIT_STONE, &Cost) && !ARMORTRAIT_Enhance(pBody, ARMORTRAIT_STONE));
    for (int i = 1; i <= 2; i++) {
        PayFor(pLow, ARMORTRAIT_THORNS);
        CHECK(ARMORTRAIT_Enhance(pLow, ARMORTRAIT_THORNS));
    }
    CHECK(!ARMORTRAIT_GetCost(pLow, ARMORTRAIT_THORNS, &Cost)); /* too low a piece for more */
    CHECK_EQ(ITEMSYSTEM_ChangeOption(pBody), 1); /* other options, the same attribute */
    CHECK(ARMORTRAIT_FromItem(pBody, &nLevel) == ARMORTRAIT_STONE && nLevel == 5);

    /* what each of them does */
    CHAR_SetEquipItem(pHero, CHAR_EQUIP_BODY, pBody);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_STONE, 5);
    pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    CHECK(TakeFrom(0, pHero) == 950 && TakeFrom(nBoss, pHero) == 950);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_WARD, 5);
    CHECK(TakeFrom(0, pHero) == 1000 && TakeFrom(nBoss, pHero) == 900);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_STAND, 5);
    CHECK_EQ(TakeFrom(0, pHero), 1000);
    pHero->nLife = pHero->nLife / 5;
    CHECK_EQ(TakeFrom(0, pHero), 850);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_MEND, 5);
    nLife = pHero->nLife;
    for (int i = 0; i < 75; i++)
        ARMORTRAIT_Process();
    CHECK_EQ(pHero->nLife, nLife + CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP) / 100);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_GEM, 5);
    nLife = pHero->nLife;
    pHero->nMana = 0;
    ARMORTRAIT_OnGem(10, 10, 1);
    CHECK_EQ(pHero->nLife, nLife + CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP) / 10 / 2);
    nMana = pHero->nMana;
    CHECK_EQ(nMana, CHAR_GetAttr(pHero, CHAR_ATTR_MAX_MP) / 10 / 2);
    ARMORTRAIT_ResetAttr(pHero);
    nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_COOLTIME_RATE), 1000);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_HEART, 5);
    ARMORTRAIT_ResetAttr(pHero);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP), nLife + nLife / 10);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_FOCUS, 5);
    ARMORTRAIT_ResetAttr(pHero);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_COOLTIME_RATE), 950);
    CHECK_EQ(CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP), nLife);
    ARMORTRAIT_Put(pBody, ARMORTRAIT_THORNS, 5);
    pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nBoss);
    CHAR_SetSituation(pMonster, CHAR_STATE_NORMAL);
    nLife = pMonster->nLife;
    ARMORTRAIT_OnHurt(pHero, pMonster);
    CHECK(pMonster->nLife < nLife);

    /* a boss leaves a sigil and materials of its level */
    for (int i = 0; i < ARMORTRAIT_MATERIALS; i++)
        CHECK_EQ(CountDrops(ARMORTRAIT_GetItemID(i)), 0);
    CHARSYSTEM_DropItem(pMonster);
    CHECK_EQ(CountDrops(ARMORTRAIT_GetItemID(ARMORTRAIT_SIGIL)), 1);
    CHECK_EQ(CountDrops(ARMORTRAIT_GetItemID(4)), 3);
    CHARSYSTEM_Remove(pMonster);
    TestArmorPieces(nBoss);

    /* the window: from the seller, by keys and by touch */
    MAPSYSTEM_ChangeMap(323, 6, 12, DIR_UP);
    Frames(40);
    CHECK(PLAYER_pNearNPC != NULL && PLAYER_pNearNPC == FindNPCByFunction(NPCFUNC_ARMOR));
    CHECK(UINpc_InitNPC());
    Open(POPUP_SC_NPC);
    CHECK_EQ(NPCTASKLIST_nCount, 2);
    CHECK(NPCTASKLIST_GetSlot(0)->nID == NPCFUNC_ARMOR && NPCTASKLIST_GetSlot(1)->nID == NPCFUNC_ENHANCE);
    NPCTASKLIST_nIndex = 1;
    UINpc_ExeCurrentNpcTask();
    Frames(6);
    CHECK_EQ(POPUPSTATE_GetCurrentID(), POPUP_SC_ENHANCE);
    Shot("enhance");
    CHECK_EQ(PARTY_GetSize(), 1); /* the tabs of the places without anybody are under that of the bags */
    TapEnhanceBags("enhance_bags");
    Key(AKEY_BACK);
    Frames(6);
    CHECK_EQ(POPUPSTATE_GetCurrentID(), -1);
    AddMercenary(1);
    Open(POPUP_SC_ENHANCE);
    TapEnhanceBags("enhance_bags2");
    Key(AKEY_BACK);
    Frames(6);
    CHECK_EQ(POPUPSTATE_GetCurrentID(), -1);
    CHAR_SetEquipItem(pHero, CHAR_EQUIP_BODY, pOld);
    ITEMPOOL_Free(pBody);
    ITEMPOOL_Free(pLow);
    CHAR_ResetAttrUpdatedAll(pHero);
}

/* They come for the party wherever it is; when the time is up, she does */
static void TestTrialTime(CHAR *pHero)
{
    int nBefore = 0, nAfter = 0, nFrames = 0;

    TRIAL_Start(ELEMENT_FIRE);
    Frames(20);
    WaitForMap(381);
    for (int i = 0; i < 300 && !TRIAL_IsFighting(); i++)
        Frames(1);
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            if (TRIAL_IsEnemy(&CHARSYSTEM_pPool[i]) && CHARSYSTEM_pPool[i].nState != CHAR_STATE_FREE)
                *(k == 0 ? &nBefore : &nAfter) += MATH_GetDistance(CHARSYSTEM_pPool[i].nX, CHARSYSTEM_pPool[i].nY, pHero->nX, pHero->nY);
        }
        Frames(k == 0 ? 60 : 0);
    }
    CHECK(nAfter < nBefore * 3 / 4);
    CHECK(TRIAL_GetTimeLeft() < TRIAL_TIME && !TRIAL_IsHunting());
    TRIAL_SetTimeLeft(1);
    pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    while (nFrames < 40 && !TRIAL_IsHunting()) {
        Frames(1);
        nFrames++;
    }
    CHECK(TRIAL_IsHunting());
    for (nFrames = 0; nFrames < 300 && TRIAL_IsOn(); nFrames++)
        Frames(1);
    CHECK(!TRIAL_IsOn()); /* nobody is left, and the party is back */
    WaitForMap(325);
    CHECK(pHero->nState == CHAR_STATE_NORMAL);
}

/* The life of its boss */
static int StartLastWave(void)
{
    const int nID = TRIAL_GetMonsterID(ELEMENT_FREEZE, TRIALMONSTER_BOSS2);

    TRIAL_SetWave(TRIAL_WAVES);
    TRIAL_Start(ELEMENT_FREEZE);
    Frames(20);
    WaitForMap(381);
    for (int i = 0; i < 300 && !TRIAL_IsFighting(); i++)
        Frames(1);
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (CHARSYSTEM_pPool[i].nState != CHAR_STATE_FREE && CHARSYSTEM_pPool[i].nType == CHAR_TYPE_MONSTER && CHARSYSTEM_pPool[i].nID == nID)
            return CHAR_GetAttr(&CHARSYSTEM_pPool[i], CHAR_ATTR_MAX_HP);
    }
    CHECK(!"no boss");
    return 0;
}

/* A trial that is won opens the next place, and closes that one; the last one stays */
static void TestTrialStops(void)
{
    uint8_t aSave[128];
    int nSize, nNormal;

    TRIAL_Initialize();
    CHECK(TRIAL_GetStop() == 0 && TRIAL_GetDifficulty() == 1);
    for (int i = 0; i < TRIAL_STOPS; i++) {
        TRIAL_SetProgress(1, 3);
        MAPSYSTEM_ChangeMap(TRIAL_GetStopMap(i), 25, 20, DIR_UP);
        CHECK(FindChar(CHAR_TYPE_NPC, TRIAL_GetKeeperID()) != NULL);
        CHECK_EQ(TRIAL_GetStopState(), i < 1 ? TRIALSTOP_DONE : i == 1 ? TRIALSTOP_OPEN : TRIALSTOP_LATER);
        CHECK(strlen(TRIAL_GetStopName(i)) > 4 && strlen(TRIAL_GetWayText()) > 20);
        if (i != 1) {
            TRIAL_Start(ELEMENT_FIRE);
            CHECK(!TRIAL_IsTravelling());
        }
    }
    nSize = TRIAL_Save(aSave);
    CHECK(nSize <= (int)sizeof aSave);
    TRIAL_Initialize();
    TRIAL_Load(aSave);
    CHECK(TRIAL_GetStop() == 1 && TRIAL_GetDifficulty() == 3);
    aSave[2] = 2; /* a save of 1.33, without the places */
    aSave[3] -= 2;
    TRIAL_Load(aSave); /* no trial yet: from the first place */
    CHECK(TRIAL_GetStop() == 0 && TRIAL_GetDifficulty() == 1);
    aSave[4 + 3 * 2] = 7;
    TRIAL_Load(aSave); /* and with one in Mist Village that is where it goes on */
    CHECK(TRIAL_GetStop() == TRIAL_STOPS - 1 && TRIAL_GetBestWave(2) == 7);

    TRIAL_SetProgress(1, 3);
    MAPSYSTEM_ChangeMap(TRIAL_GetStopMap(1), 13, 19, DIR_UP);
    nNormal = StartLastWave();
    TRIAL_Leave();
    Frames(20);
    WaitForMap(TRIAL_GetStopMap(1));
    MASTERMODE_Set(1); /* 5 percent more in the second place, not twice as much */
    CHECK(MATH_Abs(StartLastWave() - nNormal * 105 / 100) <= 2);
    MASTERMODE_Set(0);
    ClearWave(); /* won */
    Frames(3);
    CHAR_OpenTreasureBox(PLAYER_pActivePlayer, FindChar(CHAR_TYPE_NPC, 212));
    CHECK_EQ(TRIAL_GetStop(), 2);
    Frames(160);
    WaitForMap(TRIAL_GetStopMap(1));
    CHECK_EQ(TRIAL_GetStopState(), TRIALSTOP_DONE);
    TRIAL_Initialize();
    TRIAL_SetProgress(TRIAL_STOPS - 1, 1);
    MAPSYSTEM_ChangeMap(325, 25, 20, DIR_UP);
}

static void TestTrial(void)
{
    const int nQuest = TRIAL_GetQuestID();
    CHAR *pHero = PLAYER_pMainPlayer, *pMate = AddMercenary(1);

    CHECK(nQuest > 0 && TRIAL_GetKeeperID() > 0);
    MAPSYSTEM_ChangeMap(325, 25, 20, DIR_UP);
    CHECK(FindChar(CHAR_TYPE_NPC, TRIAL_GetKeeperID()) != NULL);
    CHECK(pHero->nLevel < TRIAL_LEVEL && !QUESTSYSTEM_IsReadyToBegin(nQuest));
    TRIAL_Start(ELEMENT_FIRE); /* too young */
    CHECK_EQ(GAMESTATE_nState, GAMESTATE_PLAY);
    CHAR_SetLevel(pHero, 84);
    CHAR_SetLevel(pMate, 84);
    CHECK_EQ(CHARSYSTEM_GetInfoStateFromQuest(TRIAL_GetKeeperID(), nQuest), 3);
    QUESTSYSTEM_ChangeQuestState(nQuest, QUESTSTATE_GOING);
    UIPopupMsg_ButtonOKExe(NULL);
    CHECK(!UIPopupMsg_bOn);
    TestTrialStops();
    TestTrialMaps();
    TestTrialLooks();
    TestTrialFight(ELEMENT_FIRE);
    TestTrialFight(ELEMENT_HELL); /* the last rows of everything, and the dragon */
    CHECK_EQ(QUESTSYSTEM_pState[nQuest], QUESTSTATE_GOING); /* the weapon is missing */

    CHARSYSTEM_Die(pMate);
    TRIAL_Start(ELEMENT_WIND); /* who is dead stays so, on the way in and on the way out */
    Frames(20);
    WaitForMap(381);
    Frames(20);
    CHECK_EQ(pMate->nState, CHAR_STATE_DEAD);
    TRIAL_Leave();
    Frames(20);
    WaitForMap(325);
    CHECK(pHero->nState == CHAR_STATE_NORMAL && pMate->nState == CHAR_STATE_DEAD);
    CHARSYSTEM_Revive(pMate, pHero->nX, pHero->nY, 100, 0);

    TRIAL_Start(ELEMENT_WIND); /* everybody down: back, one of them with a little life */
    Frames(20);
    WaitForMap(381);
    Frames(20);
    CHARSYSTEM_Die(pMate);
    CHARSYSTEM_Die(pHero);
    Frames(20);
    WaitForMap(325);
    CHECK(!TRIAL_IsOn() && pHero->nState == CHAR_STATE_NORMAL && pMate->nState == CHAR_STATE_DEAD);
    CHECK(pHero->nLife >= CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP) / 10 && pHero->nLife < CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP) / 4);
    CHECK_EQ(MERCENARYSYSTEM_pSlotList[pMate->nMercenarySlot].nMapID, 325); /* not in a map that is gone */
    CHARSYSTEM_Revive(pMate, pHero->nX, pHero->nY, 100, 0);
    TestTrialTime(pHero);
    CHARSYSTEM_Revive(pMate, pHero->nX, pHero->nY, 100, 0);

    TestTrialRecipe(pHero);
    CHECK_EQ(QUESTSYSTEM_pState[nQuest], QUESTSTATE_READY);
    TestTalents();
    TestElementFight(pHero, pMate);
}

/* -------------------------------------------------------------------------------- */

static const struct {
    const char *szName;
    void (*fpRun)(void);
} s_aPart[] = {
    { "store", TestStore },
    { "goods", TestOfflineGoods },
    { "fairy", TestGoldFairy },
    { "materials", TestMaterials },
    { "portal", TestPortal },
    { "storyway", TestStoryWay },
    { "trial", TestTrial },
    { "enhance", TestEnhance },
    { "mercenary", TestMercenary },
    { "mix", TestMix },
    { "service", TestService },
    { "help", TestHelp },
    { "wipeout", TestWipeout },
    { "select", TestSelect },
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
    int bFound = 0;
    size_t i;

    (void)pUser;
    (void)dt;
    StartGame();
    if (szPart == NULL)
        szPart = s_aPart[0].szName;
    for (i = 0; s_nFailed == 0 && i < sizeof s_aPart / sizeof s_aPart[0]; i++) {
        if (strcmp(szPart, s_aPart[i].szName) == 0) {
            bFound = 1;
            printf("part %s\n", s_aPart[i].szName);
            fflush(stdout);
            s_aPart[i].fpRun();
        }
    }
    CHECK(bFound);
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
