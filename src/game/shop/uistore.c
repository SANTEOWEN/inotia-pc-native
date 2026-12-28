/* uistore.c - UIStore_*: the store screen, scene STORE (uistore.h). On the left
 * the goods, on the right the inventory; a description box with a button to buy
 * or sell opens over the other side.
 * PORT: offline. A dealer can have more than 16 goods. The list without classes
 * scrolls, with a finger or the arrow keys (names invented: UIStore_*Goods*). */
#include "game/shop/uistore.h"

#include <stdio.h>
#include <string.h>

#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/menu/menu.h"
#include "game/shop/dealsystem.h"
#include "game/shop/shop_extern.h"
#include "game/shop/shopui.h"
#include "game/shop/uiinputitemcount.h"
#include "game/state/state_extern.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/uidesc.h"

#define CATEGORY_MAX    20
#define CATEGORY_WIDTH  0x58
#define CATEGORY_HEIGHT 0x45
#define BUY_ITEM_COUNT  16
#define GOODS_MAX       DEALSYSTEM_SALE_MAX /* a multiple of 4 */
#define GOODS_STEP      0x53
#define GOODS_BORDER    8 /* room for the cursor around the goods */

enum { /* TEXTDATABASE rows */
    TEXTDATA_BUY      = 8,
    TEXTDATA_SELL     = 9,
    TEXTDATA_NO_MONEY = 0xa,
    TEXTDATA_NO_ROOM  = 0xb,
    TEXTDATA_FAILED   = 0xc,
    TEXTDATA_SOLD     = 0x1f,
    TEXTDATA_BOUGHT   = 0x20,
    TEXTDATA_NO_SELL  = 0x21
};

uint8_t  UIStore_ui8BuyType;
uint8_t  UIStore_ui8ItemClassArrayCount;
uint8_t *UIStore_pItemClassArray;
int64_t  UIStore_ui8SelectedItemClass;

static ControlObject  *s_pMain;                     /* 0x2e9e88 */
static ControlObject  *s_pBuyGroup;                 /* 0x2e9e90 */
static ControlObject  *s_pCategoryScroll;           /* 0x2e9e98 */
static ControlObject  *s_pCategoryGroup;            /* 0x2e9ea0 */
static UI_BUTTON_NODE  s_aCategoryNode[CATEGORY_MAX]; /* 0x2e9ea8 */
static ControlObject  *s_pBuyItemGroup;             /* 0x2ea1c8 */
static UI_BUTTON_NODE  s_aBuyNode[GOODS_MAX];       /* 0x2ea1d0, in turns with the inventory's; PORT: 16 */
static ControlObject  *s_pGoodsScroll;              /* PORT: only for UISTORE_LIST */
static INVENPANEL      s_Inven;                     /* 0x2ea7c0 */
static ControlObject  *s_pSellButton;               /* 0x2ea7d8 */
static ControlObject  *s_pBuyButton;                /* 0x2ea808 */
static UI_BUTTON_NODE  s_DescNode;                  /* 0x2ea7e0 the button of the description */
static uint8_t         s_bKeyPressed;               /* 0x2ea818 a key went down since it opened */
static uint8_t         s_bDescPressed;              /* 0x2ea819 */
static UI_BUTTON_GRAPH s_CategoryGraph;             /* 0x2ea820 */
static UI_BUTTON_GRAPH s_Graph;                     /* 0x2ea838 */

/* ---- the goods ------------------------------------------------------------------ */

/* 0x17aad0 size 296: nTask NPCTASK_WEAPON or _ARMOUR */
static void UIStore_CreateItemClassArray(int64_t nTask)
{
    const int nCategory = nTask != NPCTASK_WEAPON;
    int i, nCount = 0;

    UIStore_ui8ItemClassArrayCount = 0;
    for (i = 0; i < ITEMCLASSBASE_nRecordCount; i++) {
        if (ITEMCLASSBASE_GET(i)->nStoreCategory == nCategory)
            UIStore_ui8ItemClassArrayCount++;
    }
    UIStore_pItemClassArray = MEM_Malloc(UIStore_ui8ItemClassArrayCount);
    for (i = 0; i < ITEMCLASSBASE_nRecordCount; i++) {
        if (ITEMCLASSBASE_GET(i)->nStoreCategory == nCategory)
            UIStore_pItemClassArray[nCount++] = (uint8_t)i;
    }
}

/* 0x17abf8 size 48 */
void UIStore_FreeItemClassArray(void)
{
    if (UIStore_pItemClassArray != NULL) {
        MEM_Free(UIStore_pItemClassArray);
        UIStore_pItemClassArray = NULL;
    }
}

/* 0x17aa74 size 92 */
void UIStore_SetBuyType(void)
{
    if ((NPCTASKLIST_nSelectedID >= NPCTASK_GOODS && NPCTASKLIST_nSelectedID <= NPCTASK_RANDOM_HERO) ||
        NPCTASKLIST_nSelectedID == NPCTASK_MATERIALS) { /* PORT */
        UIStore_ui8BuyType = UISTORE_LIST;
    } else if (NPCTASKLIST_nSelectedID == NPCTASK_WEAPON || NPCTASKLIST_nSelectedID == NPCTASK_ARMOUR) {
        UIStore_ui8BuyType = UISTORE_CLASSES;
        UIStore_CreateItemClassArray(NPCTASKLIST_nSelectedID);
    }
}

static void UIStore_MakeSaleList(int nItemClass) /* inlined, name invented */
{
    DEALSYSTEM_UnloadSale();
    DEALSYSTEM_MakeSaleList(UINpc_pGameStateNpc->nID, NPCTASKLIST_nSelectedID, nItemClass);
}

/* 0x17b624 size 140: nothing calls it */
void UIStore_MakeFirstSaleList(void)
{
    if (UIStore_ui8BuyType == UISTORE_LIST)
        UIStore_MakeSaleList(-1);
    else if (UIStore_ui8BuyType == UISTORE_CLASSES)
        UIStore_MakeSaleList(UIStore_pItemClassArray[0]);
}

/* 0x17b6b0 size 84 */
static void UIStore_ResetBuyItemGroupControl(void)
{
    int i;

    for (i = 0; i < ControlObject_GetCount(s_pBuyItemGroup); i++)
        ControlItem_SetItem(ControlObject_GetChild(s_pBuyItemGroup, (unsigned)i), NULL);
}

/* PORT: as many rows as there are goods, but at least four. Four are in the place
 * that they have in the original; more of them get all the height there is. */
static void UIStore_LayOutGoods(void)
{
    const int nCount = DEALSYSTEM_GetSaleCount();
    const int nRows = nCount <= BUY_ITEM_COUNT ? BUY_ITEM_COUNT / 4 : (nCount + 3) / 4;
    const int bScroll = nRows > BUY_ITEM_COUNT / 4;
    const int64_t nContent = nRows * GOODS_STEP - 9 + 2 * GOODS_BORDER;
    const int64_t nHeight = bScroll ? 0x178 : nContent;
    CONTROLSCROLL *pScroll;
    int i;

    if (s_pGoodsScroll == NULL)
        return;
    for (i = 0; i < ControlObject_GetCount(s_pBuyItemGroup); i++)
        ControlObject_SetActive(ControlObject_GetChild(s_pBuyItemGroup, (unsigned)i), i < nRows * 4);
    ControlObject_SetRect(s_pGoodsScroll, 0x24 - GOODS_BORDER, bScroll ? 0x1e : 0x50 - GOODS_BORDER,
                          0x143 + 2 * GOODS_BORDER, nHeight);
    ControlObject_SetRect(s_pBuyItemGroup, 0, ControlObject_GetRelativePoint(s_pBuyItemGroup).nY,
                          0x143 + 2 * GOODS_BORDER, nContent);
    ControlScroll_SetOption(s_pGoodsScroll, nContent, GOODS_STEP);
    ControlScroll_SetMinVariation(s_pGoodsScroll, 12);
    ControlScroll_SetBarData(s_pGoodsScroll, 0x143 + 2 * GOODS_BORDER + 6, 0, nHeight);
    ControlScroll_SetBarDrawType(s_pGoodsScroll, 0, 0);
    pScroll = ControlObject_GetData(s_pGoodsScroll);
    if (!bScroll)
        ControlScroll_ResetResultPoint(s_pGoodsScroll);
    else /* a row may have gone */
        SHOPUI_SetScrollPosition(s_pGoodsScroll, pScroll->nPos);
}

/* 0x17b704 size 188 */
static void UIStore_UpdateBuyItemGroupControl(void)
{
    const int nSale = DEALSYSTEM_GetSaleCount();
    int i;

    UIStore_ResetBuyItemGroupControl();
    for (i = 0; i < nSale && i < ControlObject_GetCount(s_pBuyItemGroup); i++)
        ControlItem_SetItem(ControlObject_GetChild(s_pBuyItemGroup, (unsigned)i), DEALSYSTEM_pSaleList[i].pItem);
    UIStore_LayOutGoods(); /* PORT */
}

/* ---- buying and selling ------------------------------------------------------------ */

static ITEM *UIStore_GetCursorItem(const ControlObject *pGroup) /* inlined, name invented */
{
    return ControlItem_GetItem(ControlObject_GetCursor(pGroup));
}

/* 0x17ca44 size 388: nPrice: of all pieces */
static void UIStore_BuyItem(intptr_t nPrice)
{
    int nText = TEXTDATA_FAILED;
    ITEM *pItem;

    if (INVEN_GetMoney() < nPrice) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_MONEY, UIPOPUPMSG_BANNER, NULL, 0);
        return;
    }
    pItem = UIStore_GetCursorItem(s_pBuyItemGroup);
    if (DEALSYSTEM_IsFairy(pItem)) { /* PORT: not into the bags */
        INVEN_MinusMoney(nPrice);
        DEALSYSTEM_SellFairy();
        UIStore_UpdateBuyItemGroupControl();
        UIPopupMsg_CreateOK("The Gold Fairy joins you!", UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, NULL, 0);
        return;
    } else if (pItem != NULL) {
        const int bStatic = DEALSYSTEM_FindStatic(pItem) != NULL;

        if (!bStatic) {
            pItem = ITEMSYSTEM_CopyAsNewUID(pItem);
            if (pItem != NULL && ITEMDATABASE_IsStack(ITEM_GetID(pItem)))
                ITEM_SetCount(pItem, (int)UIInputItemCount_i32InputCount);
        }
        if (pItem != NULL && !INVEN_FindSaveSlot(pItem, NULL)) {
            if (!bStatic)
                ITEMPOOL_Free(pItem);
            nText = TEXTDATA_NO_ROOM;
        } else if (pItem != NULL && INVEN_SaveItem(pItem)) {
            INVEN_MinusMoney(nPrice);
            if (bStatic)
                DEALSYSTEM_ClearItem(pItem);
            UIStore_UpdateBuyItemGroupControl();
            INVENPANEL_RefreshItems(&s_Inven);
            /* A stack may have been added to another one; its freed ITEM is still
             * in the pool then, and is not equipment */
            if (ITEM_IsRealBroken(pItem)) { /* the price was for the repair */
                ITEM_SetCount(pItem, ITEM_CONDITION_OK);
                SAVE_Save();
            }
            nText = TEXTDATA_BOUGHT;
        }
    }
    UIPopupMsg_CreateOKFromTextData(nText, UIPOPUPMSG_BANNER, NULL, 0);
}

/* 0x17ca08 size 60 */
static void UIStore_BuyOKInputItemCount(ITEM *pItem, int64_t nCount)
{
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_BUY, 0, UIPOPUPMSG_BANNER_MONEY, UIStore_BuyItem, NULL,
                                       (intptr_t)(ITEM_GetBuyPrice(pItem) * nCount));
}

/* PORT: a stack, or what the money is enough for; 99 in the original */
static int64_t UIStore_GetBuyCountMax(const ITEM *pItem)
{
    const int64_t nPrice = ITEM_GetBuyPrice(pItem);
    const int64_t nCount = nPrice > 0 ? INVEN_GetMoney() / nPrice : ITEM_STACK_MAX;

    return nCount < 1 ? 1 : nCount > ITEM_STACK_MAX ? ITEM_STACK_MAX : nCount;
}

/* 0x17bdec size 200 */
static int64_t UIStore_ButtonBuyExe(ControlObject *pControl)
{
    ITEM *pItem = UIStore_GetCursorItem(s_pBuyItemGroup);

    (void)pControl;
    UIDesc_SetOff();
    if (pItem == NULL)
        return CONTROL_HANDLED;
    if (DEALSYSTEM_FindStatic(pItem) == NULL && ITEMDATABASE_IsStack(ITEM_GetID(pItem)))
        UIInputItemCount_Create(UIINPUTITEMCOUNT_BUY, pItem, 1, UIStore_GetBuyCountMax(pItem),
                                UIStore_BuyOKInputItemCount);
    else
        UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_BUY, 0, UIPOPUPMSG_BANNER_MONEY, UIStore_BuyItem, NULL,
                                           (intptr_t)ITEM_GetBuyPrice(pItem));
    return CONTROL_HANDLED;
}

/* PORT: what the price was asked for; the original sells what the cursor is on */
static ITEM *s_pSelling;

/* 0x17cc04 size 232 */
static void UIStore_SellItem(intptr_t nPrice)
{
    ITEM *pItem = s_pSelling == UIStore_GetCursorItem(s_Inven.pItemGroup) ? s_pSelling : NULL;
    int bSold = 0;

    if (pItem != NULL) {
        if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && ITEM_GetCount(pItem) > 1) {
            ITEM *pSold = ITEMSYSTEM_Divide(pItem, (int)UIInputItemCount_i32InputCount);

            bSold = pSold != NULL && pSold != pItem;
            if (bSold)
                ITEMPOOL_Free(pSold); /* PORT: the original forgets it; the pool has 300 */
        }
        if (!bSold)
            bSold = INVEN_RemoveItem(pItem);
    }
    if (bSold) {
        INVEN_AddMoney((int)nPrice);
        INVENPANEL_RefreshItems(&s_Inven);
    }
    UIPopupMsg_CreateOKFromTextData(bSold ? TEXTDATA_SOLD : TEXTDATA_FAILED, UIPOPUPMSG_BANNER, NULL, 0);
}

/* 0x17cbc8 size 60 */
static void UIStore_SellOKInputItemCount(ITEM *pItem, int64_t nCount)
{
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_SELL, 0, UIPOPUPMSG_BANNER_MONEY, UIStore_SellItem, NULL,
                                       (intptr_t)(ITEM_GetSellPrice(pItem) * nCount));
}

/* 0x17bcd8 size 276 */
static int64_t UIStore_ButtonSellExe(ControlObject *pControl)
{
    ITEM *pItem = UIDesc_IsOn() ? UIStore_GetCursorItem(s_Inven.pItemGroup) : NULL;

    (void)pControl;
    UIDesc_SetOff();
    if (pItem == NULL || pItem != UIDesc_GetData()) /* PORT: no check in the original */
        return CONTROL_HANDLED;
    s_pSelling = pItem;
    if (ITEMDATABASE_IsNoSell(ITEM_GetID(pItem)))
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_SELL, UIPOPUPMSG_BANNER, NULL, 0);
    else if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && ITEM_GetCount(pItem) > 1)
        UIInputItemCount_Create(UIINPUTITEMCOUNT_SELL, pItem, 1, ITEM_GetCount(pItem),
                                UIStore_SellOKInputItemCount);
    else
        UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_SELL, 0, UIPOPUPMSG_BANNER_MONEY, UIStore_SellItem, NULL,
                                           (intptr_t)ITEM_GetSellPrice(pItem));
    return CONTROL_HANDLED;
}

/* ---- the description --------------------------------------------------------------- */

/* 0x17bc44 size 148 */
static void UIStore_SetDescMenu(int64_t bBuy)
{
    ControlObject **ppButton = bBuy ? &s_pBuyButton : &s_pSellButton;

    UIDesc_ResetMenuGroup();
    UIDesc_AddMenuButton(ppButton, bBuy ? UIStore_ButtonBuyExe : UIStore_ButtonSellExe, 1);
    ControlButton_SetDrawID(*ppButton, 1);
    ControlButton_SetDrawSubID(*ppButton, bBuy ? 0x12 : 0x11);
    s_DescNode.pControl = *ppButton;
    UIDesc_SetMenuButtonRect();
}

/* 0x17bb84 size 192 */
static void UIStore_MakeDesc(const ControlObject *pControl, int64_t bBuy)
{
    ITEM *pItem = ControlItem_GetItem(pControl);

    if (pItem == NULL) {
        UIDesc_SetOff();
        return;
    }
    UIDesc_MakeItem(pItem, PLAYER_pActivePlayer);
    UIDesc_SetItemDescControlRect(bBuy);
    UIStore_SetDescMenu(bBuy);
}

/* ---- PORT: selling several items at once, not in the original --------------------------- */

/* "Select Items" below the inventory starts it: a touch then marks an item instead of
 * showing it, in all bags, and "Sell" sells the marked ones, stacks as a whole. */
#define SELECT_WIDTH  200
#define SELECT_HEIGHT 44
#define SELECT_GAP    12
#define SELECT_KEY    46 /* Android's key codes of R, E and F; no other keys have them */
#define COMMON_KEY    33
#define SELL_KEY      34

enum { SELECTBUTTON_START, SELECTBUTTON_CANCEL, SELECTBUTTON_COMMON, SELECTBUTTON_SELL, SELECTBUTTON_COUNT };

static ControlObject *s_apSelectButton[SELECTBUTTON_COUNT];
static int            s_bSelecting;
/* What was marked in each place. A mark only counts while that item is still there */
static const ITEM    *s_apMarked[INVEN_BAG_COUNT][INVEN_SLOT_COUNT];

static int UIStore_IsMarked(int nBag, int nSlot)
{
    return s_apMarked[nBag][nSlot] != NULL && s_apMarked[nBag][nSlot] == INVEN_pItem[nBag][nSlot];
}

/* The number of marked places, and the price of what is in them */
static int UIStore_CountMarked(int64_t *pnPrice)
{
    int64_t nPrice = 0;
    int     nCount = 0;

    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int nSlot = 0; nSlot < INVEN_GetBagSize(nBag); nSlot++) {
            const ITEM *pItem = INVEN_pItem[nBag][nSlot];

            if (!UIStore_IsMarked(nBag, nSlot))
                continue;
            nCount++;
            nPrice += ITEM_GetSellPrice(pItem) * ITEM_GetCumulateCount(pItem);
        }
    }
    if (pnPrice != NULL)
        *pnPrice = nPrice;
    return nCount;
}

static void UIStore_SetSelecting(int bOn)
{
    s_bSelecting = bOn;
    memset(s_apMarked, 0, sizeof s_apMarked);
    for (int i = 0; i < SELECTBUTTON_COUNT; i++) {
        const int bShow = (i != SELECTBUTTON_START) == bOn;

        ControlObject_SetActive(s_apSelectButton[i], bShow);
        ControlObject_SetShow(s_apSelectButton[i], bShow);
    }
    UIDesc_SetOff();
}

static void UIStore_ToggleMark(const ControlObject *pControl)
{
    const int   nSlot = (int)INVENPANEL_GetItemIndex(&s_Inven, pControl);
    const ITEM *pItem = ControlItem_GetItem(pControl);

    if (pItem == NULL || nSlot >= INVEN_SLOT_COUNT)
        return;
    if (ITEMDATABASE_IsNoSell(ITEM_GetID(pItem))) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_SELL, UIPOPUPMSG_BANNER, NULL, 0);
        return;
    }
    s_apMarked[INVEN_nBagSlotSelected][nSlot] = UIStore_IsMarked(INVEN_nBagSlotSelected, nSlot) ? NULL : pItem;
    SOUNDSYSTEM_Play(2);
}

/* Equipment without a rarity that nobody has put anything into */
static int UIStore_IsCommonGear(const ITEM *pItem)
{
    return (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP) != 0 && !ITEMDATABASE_IsNoSell(ITEM_GetID(pItem)) &&
           (ITEM_GetData(pItem)->nFlags & ITEMDATA_PRECIOUS) == 0 && ITEMSYSTEM_GetRarity(pItem) <= 0 &&
           ITEM_GetEnchantLevel(pItem) == 0 && ITEM_GetJewelCount(pItem) == 0 && !ITEM_IsChaos(pItem) &&
           ITEM_GetItemLevel(pItem) == 0;
}

/* Marks or unmarks all of it; returns how many marks changed */
static int UIStore_MarkCommon(int bMark)
{
    int nChanged = 0;

    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int nSlot = 0; nSlot < INVEN_GetBagSize(nBag); nSlot++) {
            const ITEM *pItem = INVEN_pItem[nBag][nSlot];

            if (pItem == NULL || !UIStore_IsCommonGear(pItem) || UIStore_IsMarked(nBag, nSlot) == bMark)
                continue;
            s_apMarked[nBag][nSlot] = bMark ? pItem : NULL;
            nChanged++;
        }
    }
    return nChanged;
}

/* The money comes first: when there is no room for it, everything stays */
static void UIStore_SellMarked(intptr_t nPrice)
{
    char szText[64];
    int  nSold = 0;

    if (!INVEN_AddMoney(nPrice)) {
        UIPopupMsg_CreateOK("You cannot carry that much money. Nothing was sold.", UTIL_TEXT_COPY, UIPOPUPMSG_BANNER,
                            NULL, 0);
        return;
    }
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int nSlot = 0; nSlot < INVEN_GetBagSize(nBag); nSlot++) {
            if (UIStore_IsMarked(nBag, nSlot)) {
                INVEN_RemoveItemDirect(nBag, nSlot);
                nSold++;
            }
        }
    }
    UIStore_SetSelecting(0);
    INVENPANEL_RefreshItems(&s_Inven);
    snprintf(szText, sizeof szText, nSold == 1 ? "%d item was sold." : "%d items were sold.", nSold);
    UIPopupMsg_CreateOK(szText, UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, NULL, 0);
}

static void UIStore_AskSellMarked(void)
{
    char    szText[64];
    int64_t nPrice;
    int     nCount = UIStore_CountMarked(&nPrice);

    if (nCount == 0)
        return;
    snprintf(szText, sizeof szText, nCount == 1 ? "Sell %d selected item?" : "Sell %d selected items?", nCount);
    UIPopupMsg_CreateYesNo(szText, UTIL_TEXT_COPY, 0, UIPOPUPMSG_BANNER_MONEY, UIStore_SellMarked, NULL,
                           (intptr_t)nPrice);
}

static int64_t UIStore_ButtonSelectExe(ControlObject *pButton)
{
    if (pButton == s_apSelectButton[SELECTBUTTON_SELL]) {
        UIDesc_SetOff();
        UIStore_AskSellMarked();
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(2);
    if (pButton != s_apSelectButton[SELECTBUTTON_COMMON])
        UIStore_SetSelecting(pButton == s_apSelectButton[SELECTBUTTON_START]);
    else if (UIStore_MarkCommon(1) == 0)
        UIStore_MarkCommon(0);
    return CONTROL_HANDLED;
}

/* 1: the released key was one of these */
static int UIStore_SelectKey(void)
{
    if (UIPopupMsg_bOn)
        return 0;
    if (KEY_nCode == SELECT_KEY)
        UIStore_ButtonSelectExe(s_apSelectButton[s_bSelecting ? SELECTBUTTON_CANCEL : SELECTBUTTON_START]);
    else if (!s_bSelecting)
        return 0;
    else if (KEY_nCode == COMMON_KEY)
        UIStore_ButtonSelectExe(s_apSelectButton[SELECTBUTTON_COMMON]);
    else if (KEY_nCode == SELL_KEY)
        UIStore_ButtonSelectExe(s_apSelectButton[SELECTBUTTON_SELL]);
    else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK) && !UIDesc_IsOn())
        UIStore_SetSelecting(0);
    else
        return 0;
    return 1;
}

static void UIStore_DrawSelectButton(ControlObject *pButton)
{
    static const char *const s_aszText[SELECTBUTTON_COUNT] = {"Select Items", "Cancel", "All Common", "Sell"};
    static const char s_aKey[SELECTBUTTON_COUNT] = {'R', 'R', 'E', 'F'};
    const int nMarked = UIStore_CountMarked(NULL);
    char szText[48], szCount[16] = "", szKey[8] = "";
    int i = 0;

    while (i < SELECTBUTTON_COUNT - 1 && s_apSelectButton[i] != pButton)
        i++;
    if (i == SELECTBUTTON_SELL)
        snprintf(szCount, sizeof szCount, " %d", nMarked);
    if (APP_IsGooglePlayGamesPC())
        snprintf(szKey, sizeof szKey, " (%c)", s_aKey[i]);
    snprintf(szText, sizeof szText, "%s%s%s", s_aszText[i], szCount, szKey);
    GAMEMENU_DrawTextButton(pButton, szText, i != SELECTBUTTON_SELL || nMarked > 0);
}

static void UIStore_CreateSelectControl(ControlObject *pBase, const ControlObject *pMain)
{
    const UIRECT  main = ControlObject_GetRelativeRect(pMain);
    const int64_t nRight = 0x1e4 + 0x22 + 0x143; /* of the items */

    for (int i = 0; i < SELECTBUTTON_COUNT; i++) {
        const int nFromRight = i == SELECTBUTTON_START ? 0 : SELECTBUTTON_SELL - i;

        s_apSelectButton[i] = GAMEMENU_CreateButton(
            pBase, UIStore_ButtonSelectExe, UIStore_DrawSelectButton, CONTROL_CALL_ON_RELEASE,
            main.nX + nRight - SELECT_WIDTH - nFromRight * (SELECT_WIDTH + SELECT_GAP), main.nY + 0x1af + 12,
            SELECT_WIDTH, SELECT_HEIGHT);
        ControlObject_SetFocusType(s_apSelectButton[i], 0);
    }
    UIStore_SetSelecting(0);
}

/* A tick in a corner and a green frame on what is marked; what cannot be sold is dark */
static void UIStore_DrawMarks(void)
{
    for (int i = 0; s_bSelecting && i < INVEN_GetBagSize(INVEN_nBagSlotSelected); i++) {
        const ITEM  *pItem = INVEN_pItem[INVEN_nBagSlotSelected][i];
        const UIRECT rect = ControlObject_GetAbsoluteRect(s_Inven.aItem[i].pControl);
        const int    x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;

        if (pItem != NULL && ITEMDATABASE_IsNoSell(ITEM_GetID(pItem)))
            GRPX_FillRectRGBAlpha(x, y, w, h, 0, 0, 0, 60);
        if (!UIStore_IsMarked(INVEN_nBagSlotSelected, i))
            continue;
        GRPX_FillRectRGBAlpha(x, y, w, h, 0x60, 0xe0, 0x30, 25);
        GRPX_FillRectRGBAlpha(x, y, w, 3, 0x8c, 0xf0, 0x40, 100);
        GRPX_FillRectRGBAlpha(x, y + h - 3, w, 3, 0x8c, 0xf0, 0x40, 100);
        GRPX_FillRectRGBAlpha(x, y + 3, 3, h - 6, 0x8c, 0xf0, 0x40, 100);
        GRPX_FillRectRGBAlpha(x + w - 3, y + 3, 3, h - 6, 0x8c, 0xf0, 0x40, 100);
        GRPX_FillRectRGBAlpha(x + w - 30, y + 3, 27, 27, 0x18, 0x50, 0x10, 100);
        for (int k = 0; k < 18; k++) /* down for six columns, then up */
            GRPX_FillRectRGBAlpha(x + w - 26 + k, y + (k < 6 ? 14 + k : 25 - k), 2, 5, 0xff, 0xff, 0xff, 100);
    }
}

/* ---- controls ------------------------------------------------------------------------ */

/* What both kinds of items do (the two functions are the same but for bBuy) */
static int64_t UIStore_ItemEvent(ControlObject *pControl, int64_t nEvent, int64_t bBuy)
{
    switch (nEvent) {
    case CONTROL_EVENT_PRESS: /* with the keys a second press opens it, with a touch the first */
        if (KEY_usingInputCategory == 0 && !UIDesc_IsOn())
            UIStore_MakeDesc(pControl, bBuy);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        if (KEY_usingInputCategory == 0)
            UIDesc_SetOff();
        else
            UIStore_MakeDesc(pControl, bBuy);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* PORT: goods that scroll. A touch goes on to the scroll area, as that of a button does
 * (ControlButton_ControlEventProc), and shows the description if nothing moved. */
static int64_t UIStore_TouchGoods(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint)
{
    const UIRECT view = ControlObject_GetAbsoluteRect(s_pGoodsScroll);

    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        if (!Rect_IncludePointRelative(&view, pPoint->nX, pPoint->nY))
            return CONTROL_NOT_HANDLED;
        ControlScroll_EventProcPressed(s_pGoodsScroll, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        if (!Rect_IncludePointRelative(&view, pPoint->nX, pPoint->nY))
            return CONTROL_NOT_HANDLED;
        ControlScroll_EventProcReleased(s_pGoodsScroll, pPoint->nX, pPoint->nY);
        if (ControlScroll_GetState(s_pGoodsScroll) == CONTROLSCROLL_IDLE &&
            ControlObject_GetCursor(s_pBuyItemGroup) == pControl)
            UIStore_MakeDesc(pControl, 1);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVING:
        ControlScroll_EventProcMovePointer(s_pGoodsScroll, pPoint->nX + TouchHandle_GetControlOffset()->nX,
                                           pPoint->nY + TouchHandle_GetControlOffset()->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEEND:
        ControlScroll_EventProcReleased(s_pGoodsScroll, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        if (!Rect_IncludePointRelative(&view, pPoint->nX, pPoint->nY))
            return CONTROL_NOT_HANDLED;
        UIDesc_SetOff();
        return CONTROL_HANDLED;
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x17b460 size 152 */
static int64_t UIStore_BuyItemControlEventProc(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                                               void *pParam)
{
    (void)pParam;
    if (s_pGoodsScroll != NULL && KEY_usingInputCategory != 0 && pPoint != NULL) /* PORT */
        return UIStore_TouchGoods(pControl, nEvent, pPoint);
    return UIStore_ItemEvent(pControl, nEvent, 1);
}

/* 0x17b4f8 size 152 */
static int64_t UIStore_InvenItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                                 const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pPoint;
    (void)pParam;
    if (s_bSelecting) { /* PORT: with a touch only when it ends, as it may come without a FOCUS */
        if (nEvent == CONTROL_EVENT_FOCUS)
            UIDesc_SetOff(); /* of the goods */
        if (nEvent == (KEY_usingInputCategory == 0 ? CONTROL_EVENT_PRESS : CONTROL_EVENT_RELEASE))
            UIStore_ToggleMark(pControl);
        return nEvent == CONTROL_EVENT_PRESS || nEvent == CONTROL_EVENT_FOCUS || nEvent == CONTROL_EVENT_RELEASE ||
                       nEvent == CONTROL_EVENT_UNFOCUS
                   ? CONTROL_HANDLED
                   : CONTROL_NOT_HANDLED;
    }
    return UIStore_ItemEvent(pControl, nEvent, 0);
}

/* 0x17b590 size 144 */
static int64_t UIStore_InvenBagControlEventProc(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                                                void *pParam)
{
    int nBag;

    (void)pPoint;
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_RELEASE:
        nBag = (int)INVENPANEL_GetBagIndex(&s_Inven, pControl);
        if (INVEN_GetBagSize(nBag) > 0 && nBag != INVEN_nBagSlotSelected) {
            UIDesc_SetOff(); /* PORT: another finger may hold its button */
            INVEN_nBagSlotSelected = nBag;
            INVENPANEL_RefreshItems(&s_Inven);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        UIDesc_SetOff();
        return CONTROL_HANDLED;
    case CONTROL_EVENT_PRESS:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x17b2d4 size 128 */
static int64_t UIStore_ButtonCategoryExe(ControlObject *pControl)
{
    (void)pControl;
    UIStore_ui8SelectedItemClass = ControlObject_GetCursorIndex(s_pCategoryGroup);
    UIStore_MakeSaleList(UIStore_pItemClassArray[UIStore_ui8SelectedItemClass]);
    UIStore_UpdateBuyItemGroupControl();
    ControlObject_DeleteCursor(s_pBuyItemGroup);
    UIDesc_SetOff();
    return CONTROL_HANDLED;
}

/* 0x17b354 size 268 */
static void UIStore_ButtonCategoryDraw(ControlObject *pControl)
{
    /* 0xb36a8 and 0xb3730: image and loc of each class; the selected picture follows.
     * PORT: the last weapon class and the last armour class are one after the other
     * in memory; a list longer than nine does not exist */
    static const uint8_t aWeapon[][2] = {
        { 0x4d, 0 },  { 0x4d, 4 },  { 0x4d, 12 }, { 0x4d, 8 }, { 0x4d, 16 },
        { 0x4d, 24 }, { 0x4d, 20 }, { 0x4d, 2 },  { 0x4d, 6 }
    };
    static const uint8_t aArmour[][2] = {
        { 0x4d, 10 }, { 0x4d, 14 }, { 0x4d, 18 }, { 0x4e, 0 }, { 0x4d, 22 },
        { 0x4e, 2 },  { 0x4e, 4 },  { 0x4e, 6 },  { 0x4d, 26 }
    };
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pCategoryGroup);
    const uint8_t (*pList)[2] = NPCTASKLIST_nSelectedID == NPCTASK_ARMOUR ? aArmour : aWeapon;
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    if (nIndex < 0 || nIndex >= (int64_t)(sizeof aWeapon / sizeof aWeapon[0]))
        return;
    MENU_DrawLoc(pList[nIndex][0], pList[nIndex][1] + (nIndex == UIStore_ui8SelectedItemClass), (int)rect.nX,
                 (int)rect.nY, GRPX_ALIGN_LEFT, 1);
}

/* 0x17b284 size 80 */
static void UIStore_BuyCategoryScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    int i;

    (void)pControl;
    (void)nPosition;
    for (i = 0; i < ControlObject_GetCount(s_pCategoryGroup); i++)
        ControlButton_Draw(ControlObject_GetChild(s_pCategoryGroup, (unsigned)i));
}

static void UIStore_GoodsScrollDraw(ControlObject *pControl, int64_t nPosition);

static void UIStore_CreateCategories(void) /* part of CreateMain, name invented */
{
    const int64_t nHeight = (int64_t)UIStore_ui8ItemClassArrayCount * CATEGORY_HEIGHT;
    int i;

    s_pCategoryScroll = ControlScroll_Create(s_pBuyGroup, CONTROLSCROLL_VERTICAL, UIStore_BuyCategoryScrollDraw);
    ControlObject_SetRect(s_pCategoryScroll, 10, 10, CATEGORY_WIDTH, 0x19c);
    ControlScroll_SetOption(s_pCategoryScroll, nHeight, CATEGORY_HEIGHT);
    ControlScroll_SetMinVariation(s_pCategoryScroll, 12);
    ControlScroll_SetBarData(s_pCategoryScroll, 0x55, 0, 0x19c);
    ControlScroll_SetBarDrawType(s_pCategoryScroll, 0, 0);
    s_pCategoryGroup = UI_CreateGroupBaseControl(s_pCategoryScroll, 0, 0, CATEGORY_WIDTH, nHeight);
    ControlScroll_SetTargetGroup(s_pCategoryScroll, s_pCategoryGroup);
    for (i = 0; i < CATEGORY_MAX; i++) {
        ControlObject *pButton = NULL;

        if (i < UIStore_ui8ItemClassArrayCount) {
            pButton = ControlButton_Create(s_pCategoryGroup, UIStore_ButtonCategoryExe);
            ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
            ControlObject_SetRect(pButton, 0, i * CATEGORY_HEIGHT, CATEGORY_WIDTH, CATEGORY_HEIGHT);
            ControlButton_SetDrawProc(pButton, UIStore_ButtonCategoryDraw);
            ControlButton_SetScrollControl(pButton, s_pCategoryScroll);
        }
        s_aCategoryNode[i].pControl = pButton;
    }
}

/* PORT: the goods' items may move, which SHOPUI_CreateItemGrid does not allow */
static void UIStore_CreateGoods(void)
{
    int i;

    s_pGoodsScroll = ControlScroll_Create(s_pBuyGroup, CONTROLSCROLL_VERTICAL, UIStore_GoodsScrollDraw);
    s_pBuyItemGroup = UI_CreateGroupBaseControl(s_pGoodsScroll, 0, 0, 0, 0); /* UIStore_LayOutGoods */
    ControlScroll_SetTargetGroup(s_pGoodsScroll, s_pBuyItemGroup);
    for (i = 0; i < GOODS_MAX; i++) {
        s_aBuyNode[i].pControl =
            ControlItem_Create(s_pBuyItemGroup, GOODS_BORDER + i % 4 * GOODS_STEP,
                               GOODS_BORDER + i / 4 * GOODS_STEP, UIStore_BuyItemControlEventProc);
        TouchHandle_UnuseControlEventOn(s_aBuyNode[i].pControl);
    }
}

/* 0x17ac28 size 1628 */
void UIStore_CreateMain(ControlObject *pMain)
{
    s_pMain = pMain;
    s_pGoodsScroll = NULL;
    if (UIStore_ui8BuyType == UISTORE_LIST) {
        s_pBuyGroup = UI_CreateGroupBaseControl(pMain, 0x55, 0, 0x18b, 0x1af);
        UIStore_CreateGoods(); /* PORT: 16 items at 0x24, 0x50 */
    } else if (UIStore_ui8BuyType == UISTORE_CLASSES) {
        s_pBuyGroup = UI_CreateGroupBaseControl(pMain, 0x12, 0, 0x1ce, 0x1af);
        UIStore_CreateCategories();
        s_pBuyItemGroup = UI_CreateGroupBaseControl(s_pBuyGroup, 0x75, 0x56, 0x143, 0x143);
        SHOPUI_CreateItemGrid(s_pBuyItemGroup, s_aBuyNode, UIStore_BuyItemControlEventProc);
    }
    INVENPANEL_Create(&s_Inven, pMain, UIStore_InvenItemControlEventProc, UIStore_InvenBagControlEventProc);
}

/* ---- arrow keys ------------------------------------------------------------------------ */

/* 0x17d164 size 128 */
static void UIStore_OnEnterCategoryNode(UI_BUTTON_NODE *pNode)
{
    if (pNode == NULL || pNode->pControl == NULL)
        return;
    SHOPUI_OnEnterNode(pNode);
    SHOPUI_AdjustScrollPosition(s_pCategoryScroll, pNode->pControl);
}

/* PORT: the goods scroll along with the cursor */
static void UIStore_OnEnterItemNode(UI_BUTTON_NODE *pNode)
{
    SHOPUI_OnEnterNode(pNode);
    if (s_pGoodsScroll != NULL && pNode >= s_aBuyNode && pNode < s_aBuyNode + GOODS_MAX)
        SHOPUI_AdjustScrollPosition(s_pGoodsScroll, pNode->pControl);
}

/* PORT: the rows below the fourth, beside the last ones of the inventory */
static void UIStore_LinkMoreGoods(void)
{
    const int nRows = (DEALSYSTEM_GetSaleCount() + 3) / 4;
    int i;

    if (s_pGoodsScroll == NULL || nRows <= BUY_ITEM_COUNT / 4)
        return;
    for (i = BUY_ITEM_COUNT; i < nRows * 4; i++) {
        if (i % 4 < 3)
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_aBuyNode[i], &s_aBuyNode[i + 1]);
        else
            UI_BUTTON_NODE_LinkNodeToRight(&s_aBuyNode[i], &s_Inven.aItem[12]);
        if (i % 4 == 0)
            UI_BUTTON_NODE_LinkNodeToLeft(&s_Inven.aBag[INVEN_BAG_COUNT - 1], &s_aBuyNode[i]);
    }
    for (i = BUY_ITEM_COUNT - 4; i < nRows * 4; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aBuyNode[i], &s_aBuyNode[(i + 4) % (nRows * 4)]);
}

/* 0x17d3b8 size 748 */
static void UIStore_InitGraph(void)
{
    int i;

    s_Graph.pCurrent = &s_aBuyNode[0];
    s_Graph.fpOnSelect = UIStore_OnEnterItemNode; /* PORT: SHOPUI_OnEnterNode */
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode;
    for (i = 0; i < BUY_ITEM_COUNT; i++) { /* two grids side by side */
        const int nRow = i / 4 * 4;

        if (i % 4 < 3) {
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_aBuyNode[i], &s_aBuyNode[i + 1]);
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_Inven.aItem[i], &s_Inven.aItem[i + 1]);
        } else {
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_aBuyNode[i], &s_Inven.aItem[nRow]);
        }
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aBuyNode[i], &s_aBuyNode[(i + 4) % BUY_ITEM_COUNT]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_Inven.aItem[i], &s_Inven.aItem[(i + 4) % INVEN_SLOT_COUNT]);
    }
    INVENPANEL_LinkBags(&s_Inven);
    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        if (i < 4)
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_Inven.aBag[i], &s_aBuyNode[i * 4]);
        else
            UI_BUTTON_NODE_LinkNodeToRight(&s_Inven.aBag[i], &s_aBuyNode[12]);
    }
    UIStore_LinkMoreGoods(); /* PORT */
    SHOPUI_OnEnterNode(s_Graph.pCurrent);

    s_CategoryGraph.pCurrent = &s_aCategoryNode[0];
    s_CategoryGraph.fpOnSelect = UIStore_OnEnterCategoryNode;
    s_CategoryGraph.fpOnDeselect = SHOPUI_OnExitNode;
    for (i = 0; i < CATEGORY_MAX - 1 && s_aCategoryNode[i + 1].pControl != NULL; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aCategoryNode[i], &s_aCategoryNode[i + 1]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aCategoryNode[i], &s_aCategoryNode[0]);
    UIStore_OnEnterCategoryNode(s_CategoryGraph.pCurrent);
    SHOPUI_ClickSelected(&s_CategoryGraph);
}

/* 0x17ced0 size 476 */
void UIStore_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    s_bKeyPressed = 1;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        UI_BUTTON_GRAPH_MoveSkipInactive(&s_Graph, UI_BUTTON_GRAPH_MoveLeft);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        UI_BUTTON_GRAPH_MoveSkipInactive(&s_Graph, UI_BUTTON_GRAPH_MoveRight);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
        UI_BUTTON_GRAPH_MoveSkipInactive(&s_Graph, UI_BUTTON_GRAPH_MoveUp);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
        UI_BUTTON_GRAPH_MoveSkipInactive(&s_Graph, UI_BUTTON_GRAPH_MoveDown);
    } else {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB)) {
            UI_BUTTON_GRAPH_MoveDown(&s_CategoryGraph);
            SHOPUI_ClickSelected(&s_CategoryGraph);
        }
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB)) {
            UI_BUTTON_GRAPH_MoveUp(&s_CategoryGraph);
            SHOPUI_ClickSelected(&s_CategoryGraph);
        }
        if (UIDesc_IsOn()) {
            if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
                s_bDescPressed = 1;
                UI_BUTTON_NODE_PressNode(&s_DescNode);
            }
            if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_UP))
                UIDesc_ScrollKeyEvent(0);
            if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_DOWN))
                UIDesc_ScrollKeyEvent(1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            s_bDescPressed = 0;
            SHOPUI_ClickSelected(&s_Graph);
        }
    }
}

/* 0x17d0ac size 184 */
void UIStore_ReleaseButtonEvent(void)
{
    if (!s_bKeyPressed || !KEY_bReleased)
        return;
    if (UIDesc_IsOn()) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK) && s_bDescPressed)
            UI_BUTTON_NODE_ReleaseNode(&s_DescNode);
        if (GAMEMENU_IsCloseKey())
            UIDesc_SetOff();
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
    }
}

/* ---- the screen ---------------------------------------------------------------------------- */

/* 0x17beb4 size 232 */
void UIStore_Enter(void)
{
    UIStore_ResetBuyItemGroupControl();
    if (UIStore_ui8BuyType == UISTORE_LIST) {
        UIStore_MakeFirstSaleList();
        UIStore_UpdateBuyItemGroupControl();
        ControlScroll_ResetResultPoint(s_pGoodsScroll); /* PORT */
    } else if (UIStore_ui8BuyType == UISTORE_CLASSES) {
        UIStore_ui8SelectedItemClass = -1;
        ControlScroll_ResetResultPoint(s_pCategoryScroll);
    }
    INVEN_nBagSlotSelected = 0;
    INVENPANEL_RefreshBags(&s_Inven);
    INVENPANEL_RefreshItems(&s_Inven);
    UIDesc_SetOff();
    UIInputItemCount_Free();
    UIStore_InitGraph();
    s_bKeyPressed = 0;
    s_bDescPressed = 0;
}

/* 0x17bf9c size 32 */
void UIStore_Process(void)
{
    if (UIStore_ui8BuyType == UISTORE_CLASSES)
        ControlScroll_Process(s_pCategoryScroll);
    else if (s_pGoodsScroll != NULL) /* PORT */
        ControlScroll_Process(s_pGoodsScroll);
}

/* 0x17ccec size 484 */
void UIStore_Terminate(void)
{
    memset(&s_CategoryGraph, 0, sizeof s_CategoryGraph);
    memset(s_aCategoryNode, 0, sizeof s_aCategoryNode);
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aBuyNode, 0, sizeof s_aBuyNode);
    memset(s_Inven.aItem, 0, sizeof s_Inven.aItem);
    memset(s_Inven.aBag, 0, sizeof s_Inven.aBag);
}

/* 0x17c3f8 size 128: without the marks ControlItem_Draw adds */
static void UIStore_DrawRarityShopItem(const ControlObject *pControl)
{
    const ITEM *pItem = ControlItem_GetItem(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    if (pItem != NULL)
        ITEM_DrawPorting(pItem, (int)rect.nX, (int)rect.nY, 0, 1);
}

/* 0x17c244 size 436 */
static void UIStore_DrawBuyItemGroup(void)
{
    int i;

    for (i = 0; i < ControlObject_GetCount(s_pBuyItemGroup); i++) {
        ControlObject *pItem = ControlObject_GetChild(s_pBuyItemGroup, (unsigned)i);
        const UIRECT rect = ControlObject_GetAbsoluteRect(pItem);

        if (ControlObject_GetActive(pItem) != CONTROL_ACTIVE_ON) /* PORT: a row without goods */
            break;
        MENU_DrawLoc(IMAGE_FRAME, 0x29, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        if (NPCTASKLIST_nSelectedID == NPCTASK_BROKEN)
            UIStore_DrawRarityShopItem(pItem);
        else
            ControlItem_Draw(pItem);
    }
    if (ControlObject_GetCursor(s_pMain) == s_pBuyGroup && ControlObject_GetCursor(s_pBuyItemGroup) != NULL)
        SHOPUI_DrawItemCursor(ControlObject_GetCursor(s_pBuyItemGroup));
}

static void UIStore_GoodsScrollDraw(ControlObject *pControl, int64_t nPosition) /* PORT */
{
    (void)pControl;
    (void)nPosition;
    UIStore_DrawBuyItemGroup();
}

/* 0x17bfbc size 648 */
void UIStore_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pBuyGroup);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    int nTitleX;

    UI_DrawBorderRect(x, y, rect.nW, rect.nH);
    if (UIStore_ui8BuyType == UISTORE_CLASSES) {
        ControlScroll_Draw(s_pCategoryScroll);
        MENU_DrawLoc(IMAGE_LIST, 0xb, x, y, GRPX_ALIGN_LEFT, 1);
        MENU_DrawLoc(IMAGE_LIST, 0xf, x, y + (int)rect.nH - 0x18, GRPX_ALIGN_LEFT, 1);
        MENU_DrawLoc(IMAGE_LIST, 3, x + 0x5d, y + 10, GRPX_ALIGN_LEFT, 1);
        UI_DrawTextBackground(x + 0x75, y + 0x29, 0x143);
        if (UIStore_ui8SelectedItemClass >= 0) {
            const int nClass = UIStore_pItemClassArray[UIStore_ui8SelectedItemClass];

            SHOPUI_SetTextColor();
            GRPX_DrawStringWithFont(MEMORYTEXT_GetText(ITEMCLASSBASE_GET(nClass)->nNameText), x + 0x116, y + 0x2b,
                                    GRPX_ALIGN_CENTER, 1);
        }
        nTitleX = x + 0x83;
    } else {
        nTitleX = x + (int)((rect.nW - 0x120) / 2);
    }
    MENU_DrawLoc(IMAGE_WINDOW, 7, nTitleX, y - 0x23, GRPX_ALIGN_LEFT, 1);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(CHAR_GetName(UINpc_pGameStateNpc), nTitleX + 0x90,
                            y - (int)(GRPX_GetFontHeight(1) / 2) + 6, GRPX_ALIGN_CENTER, 1);
    if (s_pGoodsScroll != NULL) /* PORT */
        ControlScroll_Draw(s_pGoodsScroll);
    else
        UIStore_DrawBuyItemGroup();
    INVENPANEL_DrawBackground(&s_Inven);
    INVENPANEL_DrawItems(&s_Inven, 1);
    UIStore_DrawMarks(); /* PORT */
    INVENPANEL_DrawBags(&s_Inven);
    for (int i = 0; i < SELECTBUTTON_COUNT; i++) { /* PORT */
        if (ControlObject_GetActive(s_apSelectButton[i]) == CONTROL_ACTIVE_ON)
            ControlButton_Draw(s_apSelectButton[i]);
    }
}

/* ---- the scene ------------------------------------------------------------------------------- */

static ControlObject *s_pSceneBase;      /* 0x304610 */
static ControlObject *s_pSceneBack;      /* 0x304618 */
static ControlObject *s_pSceneItemCount; /* 0x304620 */

/* 0x207594 size 32 */
static int64_t Store_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    return CONTROL_HANDLED;
}

/* 0x2074d0 size 196. UIStore_SetSceneSubControl (0x17b620 size 4) does nothing. */
void Scene_Init_POPUP_SC_STORE(void)
{
    ControlObject *pSub, *pMain;

    UI_SetRefreshLCDFlag(1);
    s_pSceneBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pSceneBack = ControlButton_Create(s_pSceneBase, Store_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pSceneBack);
    s_pSceneItemCount = UIInputItemCount_CreateBaseControl(s_pSceneBase);
    pSub = UIGameMenu_CreateSubControl(s_pSceneBase);
    ControlObject_SetAnchor(pSub, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    UIDesc_CreateControl(pSub, UIDESC_ITEM_STORE);
    pMain = UIGameMenu_CreateMainControl(s_pSceneBase);
    ControlObject_SetAnchor(pMain, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    UIStore_SetBuyType();
    UIStore_CreateMain(pMain);
    UIStore_CreateSelectControl(s_pSceneBase, pMain); /* PORT */
    UIStore_Enter();
    IMGSYS_UnitLoad(IMGSYS_UI_SHOPICON_001);
    IMGSYS_UnitLoad(IMGSYS_UI_SHOPICON_002);
}

/* 0x207908 size 180 */
static void Scene_Draw_POPUP_SC_STORE(void)
{
    SHOPUI_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pSceneBack);
    UIStore_Draw();
    UIDesc_Draw();
    UIInputItemCount_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x2075b4 size 32 */
void Scene_Process_POPUP_SC_STORE(void)
{
    UIStore_Process();
    UIDesc_Process();
    Scene_Draw_POPUP_SC_STORE();
}

/* 0x2075d4 size 80 */
void Scene_Terminate_POPUP_SC_STORE(void)
{
    UIStore_Terminate();
    s_bSelecting = 0; /* PORT */
    memset(s_apMarked, 0, sizeof s_apMarked);
    UIInputItemCount_Terminate();
    UIStore_FreeItemClassArray();
    DEALSYSTEM_UnloadSale();
    TouchHandle_DeleteControl(s_pSceneBase);
    UIPlayPorting_bDrawFlag = 1;
    IMGSYS_UnitUnload(IMGSYS_UI_SHOPICON_001);
    IMGSYS_UnitUnload(IMGSYS_UI_SHOPICON_002);
}

/* 0x207820 size 88 */
static void Scene_Event_KeyPress_POPUP_SC_STORE(void)
{
    if (!KEY_bPressed)
        return;
    if (KEY_usingInputCategory == 0) {
        if (UIInputItemCount_IsOn())
            UIInputItemCount_PressButtonEvent();
        else
            UIStore_PressButtonEvent();
    }
    KEY_bPressed = 0;
}

/* 0x207878 size 144 */
static void Scene_Event_KeyRelease_POPUP_SC_STORE(void)
{
    if (!KEY_bReleased)
        return;
    if (!UIInputItemCount_IsOn() && UIStore_SelectKey()) { /* PORT */
        KEY_ResetReleased();
        return;
    }
    if (!UIInputItemCount_IsOn() && !UIDesc_IsOn() && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    if (KEY_usingInputCategory == 0) {
        if (UIInputItemCount_IsOn())
            UIInputItemCount_ReleaseButtonEvent();
        else
            UIStore_ReleaseButtonEvent();
    }
    KEY_ResetReleased();
}

/* 0x207624 size 508: while the item count is asked for, touches go only to it;
 * with a touch screen keys then do nothing (the event is handed to it) and with
 * keys only releases of a touch reach it (that of the simulated ones) */
int64_t Scene_Event_POPUP_SC_STORE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (UIInputItemCount_IsOn() && (KEY_usingInputCategory != 0 || nType == CONTROL_INPUT_RELEASE)) {
        TouchHandle_Event(s_pSceneItemCount, nType, (const void *)nParam, NULL);
        return 0;
    }
    switch (nType) {
    case CONTROL_INPUT_KEYPRESS:
        Scene_Event_KeyPress_POPUP_SC_STORE();
        break;
    case CONTROL_INPUT_KEYRELEASE:
        Scene_Event_KeyRelease_POPUP_SC_STORE();
        break;
    case CONTROL_INPUT_PRESS:
    case CONTROL_INPUT_RELEASE:
    case CONTROL_INPUT_MOVE:
        if (!UIInputItemCount_IsOn())
            TouchHandle_Event(s_pSceneBase, nType, (const void *)nParam, NULL);
        break;
    default:
        break;
    }
    return 0;
}

/* 0x2079bc size 28 */
void Scene_Resume_POPUP_SC_STORE(void)
{
    UI_SetRefreshLCDFlag(1);
}
