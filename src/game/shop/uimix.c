/* uimix.c - UIMix_*: the item combinations of an NPC (uimix.h) and the scene MIX.
 * The recipes, their materials and results are MIXSYSTEM's (item/mixsystem.h). */
#include "game/shop/uimix.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/item/mixsystem.h"
#include "game/menu/menu.h"
#include "game/shop/money.h"
#include "game/shop/shop_extern.h"
#include "game/shop/shopui.h"
#include "game/state/state_extern.h"
#include "game/sys/cal.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/uidesc.h"
#include "game/ui/uiporting.h"

#define RECIPE_HEIGHT    0x38
#define RECIPE_WIDTH     0x141
#define RECIPE_LIST_VIEW 0x150 /* the height of six */
#define RECIPE_MAX       113
#define STUFF_MAX        4
#define JEWEL_COUNT      3
#define BUTTON_WIDTH     0xcd
#define BUTTON_HEIGHT    0x40
#define COLOR_TEXT       0xff9ecbe2 /* 0xAABBGGRR, the beige of SHOPUI_SetTextColor */
#define COLOR_MISSING    0xff0000ff

enum { /* the tabs MIXSYSTEM_CreateRecipeList takes: RECIPEBASE nFlags bits (names invented) */
    RECIPETAB_CHAOS  = 1,
    RECIPETAB_POTION = 2,
    RECIPETAB_JEWEL  = 3
};

enum { /* TEXTDATABASE rows */
    TEXTDATA_NO_ROOM     = 5,
    TEXTDATA_NO_MONEY    = 0xa,
    TEXTDATA_ASK         = 0x12,
    TEXTDATA_NO_STUFF    = 0x5e,
    TEXTDATA_NO_ITEM     = 0x60,
    TEXTDATA_NOT_JEWEL   = 0x61,
    TEXTDATA_WRONG_JEWEL = 0x62,
    TEXTDATA_JEWEL_USED  = 0x63,
    TEXTDATA_NOT_EQUIP   = 0x64,
    TEXTDATA_HAS_SOCKET  = 0x65,
    TEXTDATA_NOT_ARMED   = 0x66,
    TEXTDATA_HIGH_CHAOS  = 0x67,
    TEXTDATA_NO_CHAOS    = 0x68,
    TEXTDATA_CHAOS_LIMIT = 0x69,
    TEXTDATA_DONE        = 0x6a,
    TEXTDATA_JEWEL_DESC  = 0xa6 /* "Combine 3 %s to produce a %s" */
};
#define SYMBOL_MENU 0x92 /* SYMBOLBASE row of the first kind */

enum { /* s_aNode and what follows it in the original: one array of 150 at 0x2e4c38 */
    NODE_MENU   = 0,
    NODE_OPEN   = 5,
    NODE_MIX    = 6,
    NODE_GEM    = 7,
    NODE_RESULT = 8,
    NODE_DOWN   = 9,
    NODE_UP     = 10,
    NODE_STUFF  = 11,
    NODE_OWN_COUNT = 15,
    NODE_ITEM   = NODE_OWN_COUNT,               /* s_Inven.aItem */
    NODE_BAG    = NODE_ITEM + INVEN_SLOT_COUNT, /* s_Inven.aBag */
    NODE_NONE   = 0xff
};

enum { /* what UIMix_MakeDesc describes */
    DESC_RESULT = 0,
    DESC_STUFF  = 1,
    DESC_ITEM   = 2
};

static uint8_t        s_nState;       /* 0x2e4bd0 */
static ControlObject *s_pMenu;        /* 0x2e4bd8 */
static ControlObject *s_pMain;        /* 0x2e4be0 */
static uint8_t        s_nType;        /* 0x2e4be8 */
static ControlObject *s_pMixButton;   /* 0x2e4bf0 */
static ControlObject *s_pGemButton;   /* 0x2e4bf8 */
static ControlObject *s_pBase;        /* 0x2e4c00 */
static ControlObject *s_pMenuGroup;   /* 0x2e4c08 */
static ControlObject *s_apMenuButton[UIMIX_TYPE_COUNT]; /* 0x2e4c10 */
static UI_BUTTON_NODE s_aNode[NODE_OWN_COUNT];          /* 0x2e4c38 */
static INVENPANEL     s_Inven;        /* 0x2e4e90 the nodes, 0x2e63f0 the groups */
static UI_BUTTON_NODE s_aRecipeNode[RECIPE_MAX];        /* 0x2e5200 */
static ControlObject *s_pSub;         /* 0x2e63a8 */
static ControlObject *s_pOpenButton;  /* 0x2e63b0 */
static ControlObject *s_pRecipeScroll; /* 0x2e63b8 */
static ControlObject *s_pRecipeGroup; /* 0x2e63c0 */
static ControlObject *s_pResult;      /* 0x2e63c8 */
static ControlObject *s_pCountGroup;  /* 0x2e63d0 */
static ControlObject *s_pDownButton;  /* 0x2e63d8 */
static ControlObject *s_pUpButton;    /* 0x2e63e0 */
static ControlObject *s_pStuffGroup;  /* 0x2e63e8 */
static MIXSTUFFSLOT  *s_pStuff;       /* 0x2e6408 */
static int64_t        s_nStuffCount;  /* 0x2e6410 */
static int64_t        s_nRecipe;      /* 0x2e6418 RECIPEBASE row */
static int64_t        s_nCost;        /* 0x2e6420 */
static int64_t        s_nCountMax;    /* 0x2e6428 how often the materials suffice */
static int64_t        s_nCount;       /* 0x2e6430 */
static UI_BUTTON_NODE s_DescNode;     /* 0x2e6438 the button of the description */
static ControlObject *s_pSelectButton; /* 0x2e6460 */
static int64_t        s_aSelected[UIMIX_TYPE_COUNT]; /* 0x2e6468 the place in the list of each kind */
static uint8_t        s_bKeyPressed;  /* 0x2e6490 a key went down since it opened */
static uint8_t        s_bDescPressed; /* 0x2e6491 */
static uint8_t        s_bOnItem;      /* 0x2e6492 the key cursor is on something with a description */
static uint8_t        s_bListByKey;   /* 0x2e6493 the recipe list was opened with the keys */
static UI_BUTTON_GRAPH s_Graph;       /* 0x2e6498 */
static int64_t        s_nStuffSelected; /* 0x2e64b0 -1: none */
static int            s_nMenuSelected = -1; /* 0x2d72c4 the last one the keys chose */

static void UIMix_OnEnterNode(UI_BUTTON_NODE *pNode);

/* ---- helpers (names invented) ------------------------------------------------- */

static UI_BUTTON_NODE *Node(int nNode)
{
    if (nNode >= NODE_BAG)
        return &s_Inven.aBag[nNode - NODE_BAG];
    if (nNode >= NODE_ITEM)
        return &s_Inven.aItem[nNode - NODE_ITEM];
    return &s_aNode[nNode];
}

static void SetVisible(ControlObject *pControl, int bVisible)
{
    ControlObject_SetActive(pControl, bVisible);
    ControlObject_SetShow(pControl, bVisible);
}

static void SelectNode(UI_BUTTON_NODE *pNode)
{
    s_Graph.pCurrent = pNode;
    UIMix_OnEnterNode(pNode);
}

static int IsKeyCursorOn(const ControlObject *pControl)
{
    return KEY_usingInputCategory == 0 && s_Graph.pCurrent != NULL && s_Graph.pCurrent->pControl == pControl;
}

/* The player has learned no recipe: that kind then shows nothing */
static int IsBookEmpty(void)
{
    return s_nType == UIMIX_BOOK && MIXSYSTEM_nRecipeListCount == 0;
}

static ITEM *GetStuffItem(int64_t nIndex)
{
    return ControlItem_GetItem(ControlObject_GetChild(s_pStuffGroup, (unsigned)nIndex));
}

static const char *GetItemName(int nItemID)
{
    return MEMORYTEXT_GetText(ITEMDATABASE_GET(nItemID)->nNameText);
}

static void ShowMessage(int nText)
{
    UIPopupMsg_CreateOKFromTextData(nText, 0, NULL, 0);
}

/* ---- state ------------------------------------------------------------------------ */

/* 0x164190 size 76 */
void UIMix_SetState(int nState)
{
    s_nState = (uint8_t)nState;
    ControlObject_SetActive(s_pMenu, nState != UIMIX_MAIN);
    ControlObject_SetActive(s_pMain, nState == UIMIX_MAIN);
}

/* 0x1641dc size 12 */
uint8_t UIMix_GetState(void)
{
    return s_nState;
}

/* 0x164290 size 228 */
static void UIMix_ResetActiveControl(uint64_t nType)
{
    /* kinds past the last: 1, 1, 1, 0 */
    SetVisible(s_pOpenButton, nType != UIMIX_SOCKET);
    ControlObject_SetActive(s_pResult, nType != UIMIX_JEWEL);
    ControlObject_SetActive(s_pCountGroup, nType == UIMIX_POTION || nType >= UIMIX_TYPE_COUNT);
    SetVisible(s_pGemButton, nType == UIMIX_CHAOS || nType == UIMIX_BOOK);
    SetVisible(s_pRecipeScroll, 0);
    UIDesc_SetOff();
}

/* 0x1641e8 size 168 */
void UIMix_SetType(int64_t nType)
{
    s_nType = (uint8_t)nType;
    UIMix_ResetActiveControl((uint64_t)nType);
    if (nType == UIMIX_CHAOS || nType == UIMIX_BOOK) {
        ControlObject_SetRect(s_pMixButton, 0x26, 0x188, BUTTON_WIDTH, BUTTON_HEIGHT);
        ControlObject_SetRect(s_pGemButton, 0x102, 0x188, BUTTON_WIDTH, BUTTON_HEIGHT);
    } else {
        ControlObject_SetRect(s_pMixButton, 0x94, 0x188, BUTTON_WIDTH, BUTTON_HEIGHT);
    }
}

/* 0x164374 size 12 */
uint8_t UIMix_GetType(void)
{
    return s_nType;
}

/* 0x1664ac size 468: counts the materials of the chosen recipe */
static void UIMix_InitMixingState(void)
{
    if (s_pStuff != NULL) {
        MEM_Free(s_pStuff);
        s_pStuff = NULL;
        s_nStuffCount = 0;
    }
    if (s_nType == UIMIX_JEWEL)
        s_nStuffCount = JEWEL_COUNT;
    else if (IsBookEmpty())
        s_nStuffCount = 0;
    else
        s_nStuffCount = RECIPEBASE_GET(s_nRecipe)->nStuffCount;
    if (s_nStuffCount == 0) { /* PORT: allocates nothing and then fills it in with an old recipe */
        s_nCost = s_nCountMax = s_nCount = 0;
        return;
    }
    s_pStuff = (MIXSTUFFSLOT *)MEM_Malloc((size_t)s_nStuffCount * sizeof(MIXSTUFFSLOT));
    if (s_pStuff == NULL) {
        s_nStuffCount = 0;
        return;
    }
    memset(s_pStuff, 0, (size_t)s_nStuffCount * sizeof(MIXSTUFFSLOT)); /* PORT: the jewels use one of three */
    MIXSYSTEM_MakeStuffSlot((int)s_nRecipe, s_pStuff);
    s_nCost = 0;
    if (s_nType == UIMIX_JEWEL) {
        s_nCountMax = 0;
        s_nCost = CAL_Calculate(MEMORYTEXT_GetText_E(RECIPEBASE_GET(s_nRecipe)->nCostExpr), NULL, 1);
        return;
    }
    s_nCountMax = MIXSYSTEM_GetResultItemCount((int)s_nRecipe, s_pStuff);
    if (s_nType == UIMIX_POTION)
        s_nCount = s_nCountMax > 0;
    else if (s_nType != UIMIX_CHAOS)
        s_nCount = 1;
}

/* 0x166680 size 340: lines up the places of the materials and empties them */
static void UIMix_ResetStuffItemControl(void)
{
    static const int64_t aStep[STUFF_MAX] = { 74, 186, 124, 102 };      /* 0xade78 */
    static const int64_t aOffset[STUFF_MAX] = { -37, -130, -161, -190 }; /* 0xadf38 */
    const int bKnown = s_nStuffCount >= 1 && s_nStuffCount <= STUFF_MAX;
    int64_t x = ControlObject_GetRelativeRect(s_pStuffGroup).nW / 2 + (bKnown ? aOffset[s_nStuffCount - 1] : 0);
    int i;

    for (i = 0; i < ControlObject_GetCount(s_pStuffGroup); i++) {
        ControlObject *pItem = ControlObject_GetChild(s_pStuffGroup, (unsigned)i);

        SetVisible(pItem, i < s_nStuffCount);
        if (i < s_nStuffCount) {
            ControlObject_SetRect(pItem, x, 0, 0x4a, 0x4a);
            x += bKnown ? aStep[s_nStuffCount - 1] : 0;
        }
        ControlItem_SetItem(pItem, NULL);
    }
    ControlObject_DeleteCursor(s_pStuffGroup);
}

/* ---- the list of the recipes --------------------------------------------------------- */

/* 0x166414 size 68 */
void UIMix_SetOnRecipeListControl(void)
{
    SetVisible(s_pRecipeScroll, 1);
    ControlScroll_ResetResultPoint(s_pRecipeScroll);
    ControlObject_DeleteCursor(s_pRecipeGroup);
}

/* 0x166458 size 48 */
void UIMix_SetOffRecipeListControl(void)
{
    SetVisible(s_pRecipeScroll, 0);
}

/* 0x166488 size 36 */
int UIMix_IsOnRecipeListControl(void)
{
    return ControlObject_GetActive(s_pRecipeScroll) == CONTROL_ACTIVE_ON;
}

/* 0x1651e4 size 216 */
static int64_t UIMix_ButtonRecipeListOpenExe(ControlObject *pControl)
{
    (void)pControl;
    if (UIMix_IsOnRecipeListControl()) {
        UIMix_SetOffRecipeListControl();
        s_bListByKey = 0;
    } else {
        UIMix_SetOnRecipeListControl();
        if (KEY_usingInputCategory == 0 && s_aRecipeNode[0].pControl != NULL) {
            s_bListByKey = 1;
            SelectNode(&s_aRecipeNode[0]);
        }
    }
    UIDesc_SetOff();
    ControlObject_DeleteCursor(s_pStuffGroup);
    ControlObject_DeleteCursor(s_Inven.pItemGroup);
    return 1;
}

/* 0x1652bc size 308 */
static void UIMix_ButtonRecipeListOpenDraw(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    MENU_DrawLoc(IMAGE_LIST, UIMix_IsOnRecipeListControl() ? 8 : 9, (int)rect.nX - 10, (int)rect.nY - 10,
                 GRPX_ALIGN_LEFT, 1);
    if (IsKeyCursorOn(pControl))
        MENU_DrawLoc(IMAGE_FRAME, 0x27, (int)rect.nX - 12, (int)rect.nY - 12, GRPX_ALIGN_LEFT, 2);
}

static void UIMix_SetGraphByType(int64_t nType);

/* 0x16614c size 212 */
static int64_t UIMix_ButtonRecipeExe(ControlObject *pControl)
{
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pRecipeGroup);

    if (nIndex < 0 || nIndex >= MIXSYSTEM_nRecipeListCount) /* PORT: not checked */
        return 1;
    s_aSelected[s_nType] = nIndex;
    s_nRecipe = MIXSYSTEM_pRecipeList[nIndex];
    UIMix_InitMixingState();
    ControlItem_SetItem(s_pResult, NULL);
    UIMix_ResetStuffItemControl();
    s_nStuffSelected = -1;
    UIMix_SetOffRecipeListControl();
    UIMix_SetGraphByType(s_nType);
    if (KEY_usingInputCategory == 0 && s_bListByKey) {
        s_bListByKey = 0;
        SelectNode(&s_aNode[NODE_OPEN]);
    }
    return 1;
}

/* 0x166220 size 500 */
static void UIMix_ButtonRecipeDraw(ControlObject *pControl)
{
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pRecipeGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const char *szName;

    MENU_DrawLoc(IMAGE_LIST, ControlObject_GetCursor(s_pRecipeGroup) == pControl ? 0x19 : 0x18, (int)rect.nX,
                 (int)rect.nY, GRPX_ALIGN_LEFT, 1);
    if (nIndex < 0 || nIndex >= MIXSYSTEM_nRecipeListCount) /* PORT: not checked */
        return;
    SHOPUI_SetTextColor();
    szName = MEMORYTEXT_GetText(RECIPEBASE_GET(MIXSYSTEM_pRecipeList[nIndex])->nNameText);
    GRPX_DrawStringWithFont(szName,
                            (int)(rect.nX + rect.nW / 2) -
                                GRPX_GetTextWidthWithFont(szName, (int)strlen(szName), 1) / 2,
                            (int)(rect.nY + rect.nH / 2 - GRPX_GetFontHeight(1) / 2), GRPX_ALIGN_LEFT, 1);
}

/* 0x16590c size 100 */
static void UIMix_RecipeListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    int i;

    (void)pControl;
    (void)nPosition;
    if (!UIMix_IsOnRecipeListControl())
        return;
    for (i = 0; i < ControlObject_GetCount(s_pRecipeGroup); i++)
        ControlButton_Draw(ControlObject_GetChild(s_pRecipeGroup, (unsigned)i));
}

/* 0x165f54 size 504 */
static void UIMix_CreateRecipeGroupControl(void)
{
    const int nCount = MIXSYSTEM_nRecipeListCount;
    const int64_t nHeight = (int64_t)nCount * RECIPE_HEIGHT;
    int i;

    if (s_pRecipeGroup != NULL) {
        /* the old group itself stays, empty; the original keeps the nodes of the old
         * buttons too when the new list is empty. PORT: they are cleared */
        ControlObject_DeleteChild(s_pRecipeGroup);
        s_pRecipeGroup = NULL;
        memset(s_aRecipeNode, 0, sizeof s_aRecipeNode);
    }
    if (nCount == 0)
        return;
    ControlObject_SetRect(s_pRecipeScroll, 0x5a, 0x27, RECIPE_WIDTH,
                          nHeight < RECIPE_LIST_VIEW ? nHeight : RECIPE_LIST_VIEW);
    s_pRecipeGroup = UI_CreateGroupBaseControl(s_pRecipeScroll, 0, 0, RECIPE_WIDTH, nHeight);
    for (i = 0; i < RECIPE_MAX; i++) {
        ControlObject *pButton = NULL;

        if (i < nCount) {
            pButton = ControlButton_Create(s_pRecipeGroup, UIMix_ButtonRecipeExe);
            ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
            ControlObject_SetRect(pButton, 0, (int64_t)i * RECIPE_HEIGHT, RECIPE_WIDTH, RECIPE_HEIGHT);
            ControlButton_SetDrawProc(pButton, UIMix_ButtonRecipeDraw);
            ControlButton_SetScrollControl(pButton, s_pRecipeScroll);
        }
        s_aRecipeNode[i].pControl = pButton;
    }
    ControlScroll_SetOption(s_pRecipeScroll, nHeight, RECIPE_HEIGHT);
    ControlScroll_SetMinVariation(s_pRecipeScroll, 12);
    ControlScroll_SetTargetGroup(s_pRecipeScroll, s_pRecipeGroup);
}

/* ---- descriptions --------------------------------------------------------------------- */

/* 0x168bc0 size 116: inlined where it is used */
static int UIMix_FindJewelUpgradeStuff(const ITEM *pItem)
{
    int64_t i;

    for (i = 0; i < s_nStuffCount; i++) {
        if (GetStuffItem(i) == pItem)
            return 1;
    }
    return 0;
}

/* 0x166dcc size 608: the item of the inventory under the cursor becomes a jewel to
 * combine or the piece of equipment to work on */
static int64_t UIMix_ButtonInvenItemSelectExe(ControlObject *pControl)
{
    const ControlObject *pCursor = ControlObject_GetCursor(s_Inven.pItemGroup);
    ITEM *pItem = pCursor != NULL ? ControlItem_GetItem(pCursor) : NULL; /* PORT: no cursor is not checked */
    int nText = 0;
    int nLevel;

    (void)pControl;
    UIDesc_SetOff();
    if (pItem == NULL)
        return 1;
    switch (s_nType) {
    case UIMIX_JEWEL:
        if (!ITEMSYSTEM_IsJewel(ITEM_GetID(pItem))) {
            nText = TEXTDATA_NOT_JEWEL;
        } else if (s_pStuff == NULL || ITEM_GetID(pItem) != s_pStuff[0].nItemID) {
            nText = TEXTDATA_WRONG_JEWEL;
        } else if (UIMix_FindJewelUpgradeStuff(pItem)) {
            nText = TEXTDATA_JEWEL_USED;
        } else if (s_nStuffSelected >= 0) {
            ControlItem_SetItem(ControlObject_GetChild(s_pStuffGroup, (unsigned)s_nStuffSelected), pItem);
        }
        break;
    case UIMIX_SOCKET:
        switch (MIXSYSTEM_CheckMixture((int)s_nRecipe, pItem)) {
        case MIXCHECK_NOT_EQUIP:  nText = TEXTDATA_NOT_EQUIP; break;
        case MIXCHECK_HAS_SOCKET: nText = TEXTDATA_HAS_SOCKET; break;
        default:                  ControlItem_SetItem(s_pResult, pItem); break;
        }
        break;
    case UIMIX_CHAOS:
        switch (MIXSYSTEM_CheckMixture((int)s_nRecipe, pItem)) { /* 0xb3518 */
        case MIXCHECK_NOT_ARMED:   nText = TEXTDATA_NOT_ARMED; break;
        case MIXCHECK_NO_CHAOS:    nText = TEXTDATA_NO_CHAOS; break;
        case MIXCHECK_HIGH_CHAOS:  nText = TEXTDATA_HIGH_CHAOS; break;
        case MIXCHECK_CHAOS_LIMIT: nText = TEXTDATA_CHAOS_LIMIT; break;
        default:
            ControlItem_SetItem(s_pResult, pItem);
            nLevel = ITEMSYSTEM_GetAbilityLevel(ITEM_GetID(pItem));
            s_nCost = CAL_CalculateText(RECIPEBASE_GET(s_nRecipe)->nCostExpr, &nLevel, 1);
            break;
        }
        break;
    default:
        break;
    }
    if (nText != 0)
        ShowMessage(nText);
    return 1;
}

/* 0x166d4c size 128 */
static void UIMix_SetDescMenu(int64_t nKind)
{
    UIDesc_ResetMenuGroup();
    s_DescNode.pControl = NULL;
    if (nKind == DESC_ITEM && s_nType >= UIMIX_JEWEL && s_nType <= UIMIX_CHAOS) {
        UIDesc_AddMenuButton(&s_pSelectButton, UIMix_ButtonInvenItemSelectExe, 1);
        ControlButton_SetDrawID(s_pSelectButton, 3);
        ControlButton_SetDrawSubID(s_pSelectButton, 4);
        s_DescNode.pControl = s_pSelectButton;
    }
    UIDesc_SetMenuButtonRect();
}

/* 0x166b98 size 436 */
static void UIMix_MakeDesc(const ControlObject *pControl, int64_t nKind)
{
    ITEM *pItem = NULL;
    int nItemID = -1;
    int64_t nIndex;

    switch (nKind) {
    case DESC_ITEM:
        pItem = ControlItem_GetItem(pControl);
        break;
    case DESC_STUFF:
        if (s_nType == UIMIX_JEWEL) {
            pItem = ControlItem_GetItem(pControl);
        } else {
            nIndex = UI_GetChildIndex(pControl, s_pStuffGroup);
            if (nIndex < 0 || nIndex >= s_nStuffCount) /* PORT: not checked */
                return;
            nItemID = s_pStuff[nIndex].nItemID;
        }
        break;
    case DESC_RESULT:
        if (s_nType == UIMIX_SOCKET || s_nType == UIMIX_CHAOS)
            pItem = ControlItem_GetItem(pControl);
        else if (s_nType == UIMIX_JEWEL || IsBookEmpty())
            return;
        else
            nItemID = RECIPEBASE_GET(s_nRecipe)->nResultItem;
        break;
    default:
        return;
    }
    if (nItemID >= 0) {
        UIDesc_MakeItemByID(nItemID, PLAYER_pMainPlayer);
    } else if (pItem != NULL) {
        UIDesc_MakeItem(pItem, PLAYER_pMainPlayer);
    } else {
        UIDesc_SetOff();
        return;
    }
    UIDesc_SetMixDescControlRect(nKind != DESC_ITEM);
    UIMix_SetDescMenu(nKind);
}

/* ---- the buttons of a recipe ------------------------------------------------------------ */

/* 0x168c34 size 616 */
static void UIMix_StartMix(intptr_t nParam)
{
    ITEM *pItem = NULL;
    int64_t i;

    (void)nParam;
    switch (s_nType) {
    case UIMIX_JEWEL:
        if (MIXSYSTEM_MakeItem((int)s_nRecipe, &pItem) != 0)
            return;
        if (!INVEN_SaveItem(pItem)) {
            ITEMPOOL_Free(pItem);
            ShowMessage(TEXTDATA_NO_ROOM);
            return;
        }
        for (i = 0; i < ControlObject_GetCount(s_pStuffGroup); i++) {
            if (GetStuffItem(i) != NULL)
                INVEN_RemoveItem(GetStuffItem(i));
        }
        INVEN_MinusMoney(s_nCost);
        SAVE_Save();
        UIMix_InitMixingState();
        UIMix_ResetStuffItemControl();
        break;
    case UIMIX_SOCKET:
    case UIMIX_CHAOS:
        pItem = ControlItem_GetItem(s_pResult);
        if (MIXSYSTEM_MakeItem((int)s_nRecipe, &pItem) != 0)
            return;
        MIXSYSTEM_UseStuff((int)s_nRecipe, s_pStuff);
        INVEN_MinusMoney(s_nCost);
        SAVE_Save();
        UIMix_InitMixingState();
        ControlItem_SetItem(s_pResult, NULL);
        break;
    case UIMIX_POTION:
    case UIMIX_BOOK:
        if (MIXSYSTEM_MakeItem((int)s_nRecipe, &pItem) != 0)
            return;
        if ((ITEMDATABASE_GET(ITEM_GetID(pItem))->nFlags & ITEMDATA_STACK) && s_nCount > 1)
            ITEM_SetCount(pItem, (int)s_nCount);
        if (!INVEN_SaveItem(pItem)) {
            ITEMPOOL_Free(pItem);
            ShowMessage(TEXTDATA_NO_ROOM);
            return;
        }
        for (i = 0; i < s_nCount; i++)
            MIXSYSTEM_UseStuff((int)s_nRecipe, s_pStuff);
        SAVE_Save(); /* the cost, 1 in the table, is neither shown nor taken */
        UIMix_InitMixingState();
        break;
    default:
        return;
    }
    INVENPANEL_RefreshItems(&s_Inven);
    SOUNDSYSTEM_Play(9);
    ShowMessage(TEXTDATA_DONE);
}

/* 0x1653f0 size 292 */
static int64_t UIMix_ButtonMixingExe(ControlObject *pControl)
{
    int64_t i;

    (void)pControl;
    UIDesc_SetOff();
    if ((s_nType == UIMIX_SOCKET || s_nType == UIMIX_CHAOS) && ControlItem_GetItem(s_pResult) == NULL) {
        ShowMessage(TEXTDATA_NO_ITEM);
        return 1;
    }
    if (IsBookEmpty())
        return 1;
    if (s_nCountMax == 0) {
        for (i = 0; s_nType == UIMIX_JEWEL && i < s_nStuffCount && GetStuffItem(i) != NULL; i++)
            ;
        if (s_nType != UIMIX_JEWEL || i < s_nStuffCount) {
            ShowMessage(TEXTDATA_NO_STUFF);
            return 1;
        }
    }
    if (s_nCost > 0 && INVEN_GetMoney() < s_nCost) {
        ShowMessage(TEXTDATA_NO_MONEY);
        return 1;
    }
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_ASK, 0, 0, UIMix_StartMix, NULL, 0);
    return 1;
}

/* 0x1656bc size 280: mixes for gems without materials. PORT: there are no
 * purchases, so it does nothing and UIMix_MixGem{Next,UIInApp,End}Process are left out */
static int64_t UIMix_ButtonMixingGemExe(ControlObject *pControl)
{
    (void)pControl;
    return 1;
}

static void DrawMixButton(const ControlObject *pControl, int nLoc)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nImage = (int)UI_GetButtonImgGroup(3);

    MENU_DrawLoc(nImage, nLoc, (int)rect.nX - 12, (int)rect.nY - 9, GRPX_ALIGN_LEFT, 1);
    if (ControlObject_GetActive(pControl) != CONTROL_ACTIVE_ON)
        return;
    if (MENU_IsPressed(pControl) || IsKeyCursorOn(pControl))
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), (int)rect.nX - 12, (int)rect.nY - 9, IMGSYS_GetLoc(nImage, 0),
                      GRPX_ALIGN_LEFT, 2, MENU_IsPressed(pControl) ? 0 : 0x32);
}

/* 0x165514 size 424 */
static void UIMix_ButtonDrawMixing(ControlObject *pControl)
{
    DrawMixButton(pControl, ControlObject_GetActive(pControl) == CONTROL_ACTIVE_ON ? 3 : 5);
}

/* 0x1657d4 size 312 */
static void UIMix_ButtonDrawMixingGem(ControlObject *pControl)
{
    DrawMixButton(pControl, 9);
}

/* 0x165a48 size 48: goes round, 1 .. s_nCountMax */
static int64_t UIMix_ButtonDownExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nCountMax > 0)
        s_nCount = s_nCount > 1 ? s_nCount - 1 : s_nCountMax;
    return 1;
}

/* 0x165bb4 size 48 */
static int64_t UIMix_ButtonUpExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nCountMax > 0)
        s_nCount = s_nCount < s_nCountMax ? s_nCount + 1 : 1;
    return 1;
}

static void DrawArrowPart(const UIRECT *pRect, int nLoc, int nMode, int nAlpha, int bRight)
{
    if (bRight)
        GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_FRAME), (int)(pRect->nX + pRect->nW), (int)pRect->nY,
                          IMGSYS_GetLoc(IMAGE_FRAME, nLoc), GRPX_ALIGN_LEFT, nMode, nAlpha, 0);
    else
        GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), (int)pRect->nX, (int)pRect->nY,
                      IMGSYS_GetLoc(IMAGE_FRAME, nLoc), GRPX_ALIGN_LEFT, nMode, nAlpha);
}

static void DrawArrow(const ControlObject *pControl, int bRight)
{
    const int bOn = ((const CONTROLBUTTON *)ControlObject_GetData(pControl))->bOn;
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    DrawArrowPart(&rect, 0x24, 1, bOn ? 0 : 0x50, bRight);
    if (bOn && MENU_IsPressed(pControl))
        DrawArrowPart(&rect, 0x25, 2, 0, bRight);
    else if (IsKeyCursorOn(pControl))
        DrawArrowPart(&rect, 0x25, 2, 0x32, bRight);
}

/* 0x165a78 size 316 */
static void UIMix_ButtonDownDraw(ControlObject *pControl)
{
    DrawArrow(pControl, 0);
}

/* 0x165be4 size 328 */
static void UIMix_ButtonUpDraw(ControlObject *pControl)
{
    DrawArrow(pControl, 1);
}

/* ---- the places of items ------------------------------------------------------------------ */

/* The common part of the result's and the materials' event procs: is it time for
 * the description? -1: the event is not known */
static int SlotEvent(ControlObject *pControl, int64_t nEvent)
{
    const int bTouch = KEY_usingInputCategory != 0;

    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        return !bTouch && !UIDesc_IsOn();
    case CONTROL_EVENT_FOCUS:
    case CONTROL_EVENT_UNFOCUS:
        if (bTouch)
            ContorlItem_SetFocus(pControl, nEvent == CONTROL_EVENT_FOCUS);
        else
            UIDesc_SetOff();
        return bTouch && nEvent == CONTROL_EVENT_FOCUS;
    case CONTROL_EVENT_RELEASE:
        return 0;
    default:
        return -1;
    }
}

/* 0x165970 size 216 */
static int64_t UIMix_ResultItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                                const TOUCHPOINT *pPoint, void *pParam)
{
    const int nResult = SlotEvent(pControl, nEvent);

    (void)pPoint;
    (void)pParam;
    if (nResult > 0) {
        UIMix_MakeDesc(pControl, DESC_RESULT);
        ControlObject_DeleteCursor(s_pStuffGroup);
        ControlObject_DeleteCursor(s_Inven.pItemGroup);
    }
    return nResult < 0 ? CONTROL_NOT_HANDLED : CONTROL_HANDLED;
}

/* 0x165d2c size 232 */
static int64_t UIMix_StuffItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                               const TOUCHPOINT *pPoint, void *pParam)
{
    const int nResult = SlotEvent(pControl, nEvent);

    (void)pPoint;
    (void)pParam;
    if (nResult > 0) {
        UIMix_MakeDesc(pControl, DESC_STUFF);
        s_nStuffSelected = UI_GetChildIndex(pControl, s_pStuffGroup);
        ControlObject_DeleteCursor(s_Inven.pItemGroup);
    }
    return nResult < 0 ? CONTROL_NOT_HANDLED : CONTROL_HANDLED;
}

/* 0x165e14 size 164 */
static int64_t UIMix_InvenItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                               const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pPoint;
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        if (KEY_usingInputCategory != 0 || UIDesc_IsOn())
            return CONTROL_HANDLED;
        break;
    case CONTROL_EVENT_FOCUS:
        if (KEY_usingInputCategory == 0) {
            UIDesc_SetOff();
            return CONTROL_HANDLED;
        }
        break;
    case CONTROL_EVENT_RELEASE:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
    UIMix_MakeDesc(pControl, DESC_ITEM);
    ControlObject_DeleteCursor(s_pStuffGroup);
    return CONTROL_HANDLED;
}

/* 0x165eb8 size 156 */
static int64_t UIMix_InvenBagControlEventProc(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                                              void *pParam)
{
    int nBag;

    (void)pPoint;
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_RELEASE:
        nBag = (int)INVENPANEL_GetBagIndex(&s_Inven, pControl);
        if (INVEN_GetBagSize(nBag) > 0 && nBag != INVEN_nBagSlotSelected) {
            INVEN_nBagSlotSelected = nBag;
            INVENPANEL_RefreshItems(&s_Inven);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        UIDesc_SetOff();
        ControlObject_DeleteCursor(s_pStuffGroup);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_PRESS:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* ---- the five kinds ------------------------------------------------------------------------- */

/* 0x164a14 size 1516 */
static int64_t UIMix_ButtonMenuListExe(ControlObject *pControl)
{
    const int64_t nType = UI_GetChildIndex(pControl, s_pMenuGroup);
    static const int aTab[UIMIX_TYPE_COUNT] = { RECIPETAB_POTION, RECIPETAB_JEWEL, -1, RECIPETAB_CHAOS,
                                                MIXSYSTEM_TAB_BOOK };

    if (nType < 0 || nType >= UIMIX_TYPE_COUNT) /* there are no others */
        return 1;
    UIMix_SetState(UIMIX_MAIN);
    UIMix_SetType(nType);
    if (nType == UIMIX_SOCKET) { /* one recipe */
        s_aSelected[UIMIX_SOCKET] = RECIPE_SOCKET;
        s_nRecipe = RECIPE_SOCKET;
    } else {
        MIXSYSTEM_CreateRecipeList(aTab[nType], PLAYER_pMainPlayer->nLevel);
        if (MIXSYSTEM_nRecipeListCount != 0) {
            s_nRecipe = MIXSYSTEM_pRecipeList[s_aSelected[nType]];
        } else { /* only the book can be empty */
            SetVisible(s_pOpenButton, 0);
            UIMix_SetOffRecipeListControl();
        }
        UIMix_CreateRecipeGroupControl();
    }
    UIMix_InitMixingState();
    UIMix_ResetStuffItemControl();
    if (nType == UIMIX_JEWEL)
        s_nStuffSelected = -1;
    if (nType == UIMIX_SOCKET || nType == UIMIX_CHAOS)
        ControlItem_SetItem(s_pResult, NULL);

    INVEN_nBagSlotSelected = 0;
    INVENPANEL_RefreshBags(&s_Inven);
    INVENPANEL_RefreshItems(&s_Inven);
    ControlObject_DeleteCursor(s_Inven.pItemGroup);
    UIMix_SetGraphByType(nType);
    if (KEY_usingInputCategory == 0) {
        s_nMenuSelected = (int)nType;
        SelectNode(&s_Inven.aItem[0]);
    }
    return 1;
}

/* 0x165000 size 484 */
static void UIMix_ButtonMenuListDraw(ControlObject *pControl)
{
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pMenuGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;

    if (nIndex == 0)
        MENU_DrawLoc(IMAGE_WINDOW, 3, x, y - 5, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 3, x, y + (int)rect.nH - 5, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pControl))
        GRPX_FillRectRGBAlpha(x, y + 2, (int)rect.nW, (int)rect.nH - 3, 0xff, 0x82, 0x3b, 0x1e);
    else
        GRPX_FillRectRGBAlpha(x, y + 2, (int)rect.nW, (int)rect.nH - 3, 0x59, 0x55, 0x4f, 0x14);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_MENU + nIndex)->nText),
                            x + (int)(rect.nW / 2), y + (int)(rect.nH / 2) - (int)(GRPX_GetFontHeight(1) / 2),
                            GRPX_ALIGN_CENTER, 1);
}

/* ---- the controls ----------------------------------------------------------------------------- */

static ControlObject *CreateButton(ControlObject *pParent, int nNode, int64_t x, int64_t y, int64_t w, int64_t h,
                                   CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw)
{
    ControlObject *pButton = ControlButton_Create(pParent, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, x, y, w, h);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    s_aNode[nNode].pControl = pButton;
    return pButton;
}

/* 0x164380 size 1684 */
void UIMix_CreateMainControl(ControlObject *pBase)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pBase);
    const int64_t nRowHeight = GRPX_GetFontHeight(1) + 0x29;
    int i;

    s_pBase = pBase;
    s_pMenu = UI_CreateGroupBaseControl(pBase, (rect.nW - 0x1ce) / 2 - CalcResolutionWidth(),
                                        (rect.nH - 0x1a7) / 2 - CalcResolutionHeight() + 0x14, 0x1ce, 0x1a7);
    s_pMenuGroup = UI_CreateGroupBaseControl(s_pMenu, 10, 0x37, 0x1ba, 0x157);
    for (i = 0; i < UIMIX_TYPE_COUNT; i++)
        s_apMenuButton[i] = CreateButton(s_pMenuGroup, NODE_MENU + i, 0, i * nRowHeight, 0x1ba, nRowHeight,
                                         UIMix_ButtonMenuListExe, UIMix_ButtonMenuListDraw);

    s_pMain = UIGameMenu_CreateMainControl(pBase);
    s_pSub = UIGameMenu_CreateSubControl(s_pMain); /* first in it: touches ask the description first */
    UIDesc_CreateControl(s_pSub, UIDESC_ITEM);
    /* PORT: only with keys in the original; opened by touch, the list of the kinds did
     * not close with the back key then */
    UIDesc_SetOff();
    s_pOpenButton = CreateButton(s_pMain, NODE_OPEN, 0x17d, -0x18, 0x3e, 0x3e, UIMix_ButtonRecipeListOpenExe,
                                 UIMix_ButtonRecipeListOpenDraw);
    s_pMixButton = CreateButton(s_pMain, NODE_MIX, 0, 0, 0, 0, UIMix_ButtonMixingExe, UIMix_ButtonDrawMixing);
    s_pGemButton = CreateButton(s_pMain, NODE_GEM, 0, 0, 0, 0, UIMix_ButtonMixingGemExe,
                                UIMix_ButtonDrawMixingGem);
    s_pRecipeScroll = ControlScroll_Create(s_pMain, CONTROLSCROLL_VERTICAL, UIMix_RecipeListScrollDraw);
    s_pRecipeGroup = NULL;
    s_pResult = SHOPUI_CreateItem(s_pMain, 0xd5, 0x3e, UIMix_ResultItemControlEventProc);
    s_aNode[NODE_RESULT].pControl = s_pResult;
    s_pCountGroup = UI_CreateGroupBaseControl(s_pMain, 0x66, 0x8e, 0x127, 0x3a);
    s_pDownButton = CreateButton(s_pCountGroup, NODE_DOWN, 0, 0, 0x33, 0x3a, UIMix_ButtonDownExe,
                                 UIMix_ButtonDownDraw);
    s_pUpButton = CreateButton(s_pCountGroup, NODE_UP, 0xf4, 0, 0x33, 0x3a, UIMix_ButtonUpExe,
                               UIMix_ButtonUpDraw);
    s_pStuffGroup = UI_CreateGroupBaseControl(s_pMain, 0x3c, 0xef, 0x17c, 0x4a);
    for (i = 0; i < STUFF_MAX; i++)
        s_aNode[NODE_STUFF + i].pControl =
            SHOPUI_CreateItem(s_pStuffGroup, 0, 0, UIMix_StuffItemControlEventProc);
    INVENPANEL_Create(&s_Inven, s_pMain, UIMix_InvenItemControlEventProc, UIMix_InvenBagControlEventProc);
}

/* ---- the arrow keys ----------------------------------------------------------------------------- */

/* 0x16843c size 244; UIMix_OnExitNode and UIMix_AdjustScrollPosition are SHOPUI's */
static void UIMix_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode == NULL || pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || ControlObject_GetFocusType(pNode->pControl) == 0 ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return;
    SHOPUI_OnEnterNode(pNode);
    if (UIMix_IsOnRecipeListControl())
        SHOPUI_AdjustScrollPosition(s_pRecipeScroll, pNode->pControl);
    s_bOnItem = pParent == s_Inven.pItemGroup || pParent == s_Inven.pBagGroup || pParent == s_pStuffGroup ||
                pNode->pControl == s_pResult;
}

/* Which key leads where: the calls of UIMix_SetGraphByType as a table */
typedef struct LINK {
    char    cKind; /* H, V both ways; L, R, U, D: LinkNodeToLeft .. ToDown */
    uint8_t nFirst;
    uint8_t nSecond;
} LINK;

#define ITEM_ROW(n) (NODE_ITEM + 4 * (n)) /* the first of a row of the inventory */
#define BAG(n)      (NODE_BAG + (n))
#define STUFF(n)    (NODE_STUFF + (n))

static void SetLinks(const LINK *pLink, int nCount)
{
    for (; nCount-- > 0; pLink++) {
        UI_BUTTON_NODE *pFirst = Node(pLink->nFirst);
        UI_BUTTON_NODE *pSecond = Node(pLink->nSecond);

        switch (pLink->cKind) {
        case 'H': UI_BUTTON_NODE_LinkNodeLeftRight(pFirst, pSecond); break;
        case 'V': UI_BUTTON_NODE_LinkNodeUpDown(pFirst, pSecond); break;
        case 'L': UI_BUTTON_NODE_LinkNodeToLeft(pFirst, pSecond); break;
        case 'R': UI_BUTTON_NODE_LinkNodeToRight(pFirst, pSecond); break;
        case 'U': UI_BUTTON_NODE_LinkNodeToUp(pFirst, pSecond); break;
        default:  UI_BUTTON_NODE_LinkNodeToDown(pFirst, pSecond); break;
        }
    }
}
#define SET_LINKS(aLink) SetLinks(aLink, (int)(sizeof(aLink) / sizeof((aLink)[0])))

/* 0x168530 size 1680 */
static void UIMix_SetGraphByType(int64_t nType)
{
    static const LINK aPotion1[] = { /* one material */
        { 'D', NODE_DOWN, STUFF(0) }, { 'V', NODE_RESULT, STUFF(0) }, { 'D', NODE_UP, STUFF(0) },
        { 'V', STUFF(0), NODE_MIX }
    };
    static const LINK aPotion2[] = { /* two */
        { 'V', NODE_DOWN, STUFF(0) }, { 'D', NODE_RESULT, STUFF(0) }, { 'V', NODE_UP, STUFF(1) },
        { 'V', STUFF(0), NODE_MIX }, { 'D', STUFF(1), NODE_MIX }
    };
    static const LINK aJewel[] = {
        { 'H', NODE_OPEN, ITEM_ROW(0) }, { 'L', STUFF(2), ITEM_ROW(1) }, { 'H', STUFF(2), ITEM_ROW(2) },
        { 'H', NODE_MIX, ITEM_ROW(3) }, { 'H', BAG(0), NODE_OPEN }, { 'R', BAG(1), NODE_OPEN },
        { 'R', BAG(2), STUFF(0) }, { 'H', BAG(3), STUFF(0) }, { 'R', BAG(4), STUFF(0) }, { 'H', BAG(5), NODE_MIX },
        { 'H', STUFF(0), STUFF(1) }, { 'H', STUFF(1), STUFF(2) }, { 'V', NODE_OPEN, STUFF(2) },
        { 'U', NODE_OPEN, STUFF(0) }, { 'U', NODE_OPEN, STUFF(1) }, { 'V', STUFF(0), NODE_MIX },
        { 'D', STUFF(1), NODE_MIX }, { 'D', STUFF(2), NODE_MIX }, { 'V', NODE_MIX, NODE_OPEN }
    };
    static const LINK aSocket[] = {
        { 'H', NODE_RESULT, ITEM_ROW(0) }, { 'L', NODE_RESULT, ITEM_ROW(1) }, { 'H', STUFF(1), ITEM_ROW(2) },
        { 'H', NODE_MIX, ITEM_ROW(3) }, { 'H', BAG(0), NODE_RESULT }, { 'R', BAG(1), NODE_RESULT },
        { 'R', BAG(2), STUFF(0) }, { 'H', BAG(3), STUFF(0) }, { 'R', BAG(4), STUFF(0) }, { 'H', BAG(5), NODE_MIX },
        { 'V', NODE_MIX, NODE_RESULT }, { 'V', NODE_RESULT, STUFF(0) }, { 'U', NODE_RESULT, STUFF(1) },
        { 'V', STUFF(0), NODE_MIX }, { 'D', STUFF(1), NODE_MIX }, { 'H', STUFF(0), STUFF(1) }
    };
    /* chaos and the book: the same but for the last material */
    static const LINK aEquip[] = {
        { 'H', NODE_OPEN, ITEM_ROW(0) }, { 'H', NODE_RESULT, ITEM_ROW(1) }, { 'H', NODE_GEM, ITEM_ROW(3) },
        { 'H', BAG(0), NODE_RESULT }, { 'R', BAG(1), NODE_RESULT }, { 'R', BAG(2), STUFF(0) },
        { 'H', BAG(3), STUFF(0) }, { 'R', BAG(4), STUFF(0) }, { 'H', BAG(5), NODE_MIX },
        { 'D', NODE_MIX, NODE_OPEN }, { 'V', NODE_GEM, NODE_OPEN }, { 'V', NODE_OPEN, NODE_RESULT },
        { 'V', NODE_RESULT, STUFF(0) }, { 'U', NODE_RESULT, STUFF(1) }, { 'U', NODE_RESULT, STUFF(2) },
        { 'V', STUFF(0), NODE_MIX }, { 'D', STUFF(1), NODE_MIX }, { 'V', STUFF(2), NODE_GEM },
        { 'L', NODE_RESULT, NODE_OPEN }, { 'H', STUFF(0), STUFF(1) }, { 'H', STUFF(1), STUFF(2) },
        { 'H', NODE_MIX, NODE_GEM }
    };
    static const LINK aChaos[] = { { 'H', STUFF(3), ITEM_ROW(2) }, { 'U', NODE_RESULT, STUFF(3) },
                                   { 'D', STUFF(3), NODE_GEM }, { 'H', STUFF(2), STUFF(3) } };
    static const LINK aBook[] = { { 'H', STUFF(2), ITEM_ROW(2) } };
    const int nCount = (int)s_nStuffCount;
    int i;

    if (nType == UIMIX_POTION) {
        const LINK aPotion[] = {
            { 'H', NODE_OPEN, ITEM_ROW(0) }, { 'H', NODE_UP, ITEM_ROW(1) },
            { 'H', (uint8_t)(nCount < 1 ? NODE_UP : NODE_UP + nCount), ITEM_ROW(2) },
            { 'H', NODE_MIX, ITEM_ROW(3) }, { 'R', BAG(0), NODE_DOWN }, { 'R', BAG(1), NODE_DOWN },
            { 'H', BAG(2), NODE_DOWN }, { 'H', BAG(3), (uint8_t)(nCount < 1 ? NODE_DOWN : NODE_STUFF) },
            { 'R', BAG(4), STUFF(0) }, { 'H', BAG(5), NODE_MIX }, { 'L', NODE_RESULT, NODE_OPEN },
            { 'H', NODE_DOWN, NODE_RESULT }, { 'H', NODE_RESULT, NODE_UP }
        };
        static const LINK aRest[] = {
            { 'V', NODE_MIX, NODE_OPEN }, { 'V', NODE_OPEN, NODE_UP }, { 'U', NODE_OPEN, NODE_RESULT },
            { 'U', NODE_RESULT, NODE_DOWN }
        };

        SET_LINKS(aPotion);
        for (i = 0; i < nCount - 1; i++)
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_aNode[NODE_STUFF + i], &s_aNode[NODE_STUFF + i + 1]);
        SET_LINKS(aRest);
        if (nCount == 1)
            SET_LINKS(aPotion1);
        else if (nCount == 2)
            SET_LINKS(aPotion2);
    } else if (nType == UIMIX_JEWEL) {
        SET_LINKS(aJewel);
    } else if (nType == UIMIX_SOCKET) {
        SET_LINKS(aSocket);
    } else if (nType == UIMIX_CHAOS || nType == UIMIX_BOOK) {
        SET_LINKS(aEquip);
        if (nType == UIMIX_CHAOS)
            SET_LINKS(aChaos);
        else
            SET_LINKS(aBook);
    }

    if (s_aRecipeNode[0].pControl == NULL)
        return;
    for (i = 0; i < RECIPE_MAX - 1 && s_aRecipeNode[i + 1].pControl != NULL; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aRecipeNode[i], &s_aRecipeNode[i + 1]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aRecipeNode[i], &s_aRecipeNode[0]);
}

/* 0x1694f4 size 544 */
static void UIMix_InitGraph(void)
{
    int i;

    s_Graph.pCurrent = &s_aNode[NODE_MENU];
    s_Graph.fpOnSelect = UIMix_OnEnterNode;
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode;
    for (i = 0; i < UIMIX_TYPE_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_MENU + i], &s_aNode[NODE_MENU + (i + 1) % UIMIX_TYPE_COUNT]);
    for (i = 0; i < INVEN_SLOT_COUNT; i++) {
        if (i % 4 < 3)
            UI_BUTTON_NODE_LinkNodeLeftRight(&s_Inven.aItem[i], &s_Inven.aItem[i + 1]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_Inven.aItem[i], &s_Inven.aItem[(i + 4) % INVEN_SLOT_COUNT]);
    }
    INVENPANEL_LinkBags(&s_Inven);
    UIMix_OnEnterNode(s_Graph.pCurrent);
}

/* 0x16702c size 124 */
void UIMix_Enter(void)
{
    UIMix_SetState(UIMIX_MENU);
    memset(s_aSelected, 0, sizeof s_aSelected);
    UIMix_InitGraph();
    s_bKeyPressed = 0;
    s_bOnItem = 1;
    s_bDescPressed = 0;
    s_bListByKey = 0;
}

/* 0x1670a8 size 20 */
void UIMix_Exit(void)
{
    s_pRecipeGroup = NULL;
    s_pStuffGroup = NULL;
}

/* 0x1690c4 size 60 */
void UIMix_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
    memset(s_Inven.aItem, 0, sizeof s_Inven.aItem);
    memset(s_Inven.aBag, 0, sizeof s_Inven.aBag);
    memset(s_aRecipeNode, 0, sizeof s_aRecipeNode);
}

/* 0x1670bc size 64 */
void UIMix_Process(void)
{
    UIDesc_Process();
    if (UIMix_IsOnRecipeListControl())
        ControlScroll_Process(s_pRecipeScroll);
}

/* 0x16834c size 240 */
void UIMix_Back(void)
{
    if (s_nState == UIMIX_MAIN) {
        if (KEY_usingInputCategory == 0 && s_bListByKey) { /* only closes the list */
            SelectNode(&s_aNode[NODE_OPEN]);
            SHOPUI_ClickSelected(&s_Graph);
            return;
        }
        UIMix_SetState(UIMIX_MENU);
        if (KEY_usingInputCategory == 0)
            SelectNode(&s_aNode[NODE_MENU + (s_nMenuSelected != -1 ? s_nMenuSelected : 0)]);
    } else if (s_nState == UIMIX_MENU) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    }
}

/* 0x169100 size 428 */
void UIMix_PressButtonEvent(void)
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
    } else if (!s_bOnItem) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
            UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
    } else if (UIDesc_IsOn()) {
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

/* 0x1692ac size 224 */
void UIMix_ReleaseButtonEvent(void)
{
    if (!s_bKeyPressed || !KEY_bReleased)
        return;
    if (s_bOnItem && UIDesc_IsOn()) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK) && s_bDescPressed)
            UI_BUTTON_NODE_ReleaseNode(&s_DescNode);
        if (GAMEMENU_IsCloseKey())
            UIDesc_SetOff();
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
    }
}

/* ---- drawing -------------------------------------------------------------------------------------- */

static void DrawMenu(void) /* part of UIMix_Draw */
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pMenu);
    int i;

    /* UINpc_DrawBackground, 0x16a094 */
    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    MENU_DrawLoc(IMAGE_WINDOW, 4, (int)(rect.nX + rect.nW / 2), (int)rect.nY + 6, GRPX_ALIGN_CENTER, 1);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(CHAR_GetName(UINpc_pGameStateNpc), (int)(rect.nX + rect.nW / 2),
                            (int)rect.nY - (int)(GRPX_GetFontHeight(1) / 2) + 6, GRPX_ALIGN_CENTER, 1);
    for (i = 0; i < UIMIX_TYPE_COUNT; i++)
        ControlButton_Draw(s_apMenuButton[i]);
    if (KEY_usingInputCategory == 0 && s_Graph.pCurrent != NULL && ControlObject_GetCursor(s_pMenuGroup) != NULL) {
        const UIRECT cursor = ControlObject_GetAbsoluteRect(s_Graph.pCurrent->pControl);

        GRPX_FillRectRGBAlpha((int)cursor.nX, (int)cursor.nY + 2, (int)cursor.nW, (int)cursor.nH - 3, 0xff, 0x82,
                              0x3b, 0xf);
    }
}

static void DrawJewels(int x, int y) /* part of UIMix_Draw */
{
    const RECIPEBASE_Record *pRecipe = RECIPEBASE_GET(s_nRecipe);
    X_TEXTCTRL text;
    char szText[256]; /* PORT: 104 bytes in the original */
    int i;

    snprintf(szText, sizeof szText, MEMORYTEXT_GetText(TEXTDATABASE_GET(TEXTDATA_JEWEL_DESC)->nText),
             GetItemName(MIXTUREBASE_GET(pRecipe->nStuffStart)->nItemID), GetItemName(pRecipe->nResultItem));
    X_TEXTCTRL_InitTextControl(&text);
    X_TEXTCTRL_SetTextControl(&text, szText, 0x186, GRPX_ALIGN_LEFT, 1, COLOR_TEXT);
    X_TEXTCTRL_DrawTextControl(&text, x + 0x3c, y - (text.nHeight - (int)GRPX_GetFontHeight(1)) / 2 + 100);
    X_TEXTCTRL_DestroyTextControl(&text);

    for (i = 0; i < s_nStuffCount; i++) {
        ControlObject *pItem = ControlObject_GetChild(s_pStuffGroup, (unsigned)i);
        const UIRECT rect = ControlObject_GetAbsoluteRect(pItem);

        MENU_DrawLoc(IMAGE_FRAME, 0x29, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        if (ControlItem_GetItem(pItem) == NULL)
            MENU_DrawLoc(IMAGE_LIST, 0xd, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        else
            ControlItem_Draw(pItem);
        if (i == s_nStuffSelected)
            SHOPUI_DrawItemCursor(pItem);
        if (IsKeyCursorOn(pItem))
            GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), (int)rect.nX - 5, (int)rect.nY - 5,
                          IMGSYS_GetLoc(IMAGE_FRAME, 0x27), GRPX_ALIGN_LEFT, 2, 0x32);
    }
}

/* 0x167c64 size 364: the materials; the counts in red when there are too few */
static void UIMix_DrawStuffSlot(void)
{
    char szText[16];
    int i;

    for (i = 0; i < s_nStuffCount; i++) {
        const UIRECT rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pStuffGroup, (unsigned)i));
        const MIXSTUFFSLOT *pStuff = &s_pStuff[i];

        MENU_DrawLoc(IMAGE_FRAME, 0x29, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        ITEM_DrawByIDPorting(pStuff->nItemID, (int)rect.nX + 0x25, (int)rect.nY + 0x25, 0, 0, 0);
        snprintf(szText, sizeof szText, "%d/%d", pStuff->nHave, pStuff->nNeed);
        GRPX_SetFontColor(pStuff->nHave < pStuff->nNeed ? COLOR_MISSING : COLOR_TEXT);
        GRPX_DrawStringWithFont(szText, (int)rect.nX + 0x25, (int)rect.nY + 0x4a, GRPX_ALIGN_CENTER, 1);
    }
}

static void DrawResult(void) /* part of UIMix_Draw */
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pResult);
    char szCount[48];

    MENU_DrawLoc(IMAGE_LIST, 0xe, (int)rect.nX - 10, (int)rect.nY - 10, GRPX_ALIGN_LEFT, 1);
    if (s_nType == UIMIX_SOCKET || s_nType == UIMIX_CHAOS)
        ControlItem_Draw(s_pResult);
    else
        ITEM_DrawByIDPorting(RECIPEBASE_GET(s_nRecipe)->nResultItem, (int)(rect.nX + rect.nW / 2),
                             (int)(rect.nY + rect.nH / 2), 0, 0, 0);
    if (ControlItem_GetFocus(s_pResult) || IsKeyCursorOn(s_pResult))
        MENU_DrawLoc(IMAGE_LIST, 0x12, (int)rect.nX - 14, (int)rect.nY - 14, GRPX_ALIGN_LEFT, 2);
    if (s_nType == UIMIX_POTION) {
        ControlButton_Draw(s_pDownButton);
        ControlButton_Draw(s_pUpButton);
        snprintf(szCount, sizeof szCount, "%" PRId64 " / %" PRId64, s_nCount, s_nCountMax);
        SHOPUI_SetTextColor();
        GRPX_DrawStringWithFont(szCount, (int)(rect.nX + rect.nW / 2), (int)(rect.nY + rect.nH) + 0x12,
                                GRPX_ALIGN_CENTER, 3);
    }
    UIMix_DrawStuffSlot();
}

static void DrawRecipeList(void) /* part of UIMix_Draw */
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(s_pRecipeScroll);
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pRecipeScroll);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    const int nRight = x + (int)rect.nW;
    const int nMiddle = x + (int)(rect.nW / 2);
    const int nBottom = y + (int)rect.nH;

    ControlScroll_Draw(s_pRecipeScroll);
    if (!UIMix_IsOnRecipeListControl())
        return;
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_LIST), x - 10, y, 0x1f0, 2, 0xe, (int)rect.nH - 0xf, 0, 0,
                    GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(IMGSYS_GetGroup(IMAGE_LIST), nRight + 9, y, 0x1f0, 2, 0xe, (int)rect.nH - 0xf, 0, 0,
                        GRPX_ALIGN_LEFT, 1, 0, 0);
    GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_LIST), nMiddle, nBottom + 8, IMGSYS_GetLoc(IMAGE_LIST, 0),
                      GRPX_ALIGN_CENTER, 1, 0, 1);
    MENU_DrawLoc(IMAGE_LIST, 0xf, x - 10, nBottom - 0xf, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_LIST, 0x11, nRight - 0x5d, nBottom - 0xf, GRPX_ALIGN_LEFT, 1);
    if (pScroll->nContentSize > RECIPE_LIST_VIEW && pScroll->nPos != pScroll->nViewSize - pScroll->nContentSize)
        MENU_DrawLoc(IMAGE_LIST, 0xc, nMiddle, nBottom, GRPX_ALIGN_CENTER, 2); /* there is more */
}

/* 0x1670fc size 2920 */
void UIMix_Draw(void)
{
    UIRECT rect;
    int x, y;

    if (s_nState == UIMIX_MENU)
        DrawMenu();
    if (s_nState != UIMIX_MAIN)
        return;
    rect = ControlObject_GetAbsoluteRect(s_pMain);
    x = (int)rect.nX;
    y = (int)rect.nY;
    UI_DrawBorderRect(x + 0x14, y, 0x1ce, 0x1af);
    MENU_DrawLoc(IMAGE_WINDOW, 4, x + 0xfb, y + 6, GRPX_ALIGN_CENTER, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 2, x + 0xfb, y + 0xcc, GRPX_ALIGN_CENTER, 1);
    MENU_DrawLoc(IMAGE_LIST, 0x14, x + 0xfb, y + 0xd8, GRPX_ALIGN_CENTER, 1);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(IsBookEmpty() ? SYMBOLBASE_GET(SYMBOL_MENU + UIMIX_BOOK)->nText
                                                             : RECIPEBASE_GET(s_nRecipe)->nNameText),
                            x + 0xfb, y + 6 - (int)(GRPX_GetFontHeight(1) / 2), GRPX_ALIGN_CENTER, 1);
    if (s_nType == UIMIX_JEWEL) {
        DrawJewels(x, y);
    } else {
        if (!IsBookEmpty())
            DrawResult();
        if (ControlObject_GetCursor(s_pStuffGroup) != NULL)
            SHOPUI_DrawItemCursor(ControlObject_GetCursor(s_pStuffGroup));
    }
    if (s_nType == UIMIX_JEWEL || s_nType == UIMIX_CHAOS) {
        GRPX_FillRectRGBAlpha(x + 0x1e, y + 0x15c, 0x1ba, 0x24, 0x3e, 0x40, 0x3a, 0x50);
        MONEY_DrawWithUnit(s_nCost, x + 0x72, y + 0x159);
    }
    if (s_nType != UIMIX_SOCKET) {
        DrawRecipeList();
        ControlButton_Draw(s_pOpenButton);
    }
    ControlButton_Draw(s_pMixButton);
    ControlButton_Draw(s_pGemButton);
    INVENPANEL_DrawBackground(&s_Inven);
    INVENPANEL_DrawItems(&s_Inven, 0);
    INVENPANEL_DrawBags(&s_Inven);
    UIDesc_Draw();
}

/* ---- the scene ---------------------------------------------------------------------------------------- */

static ControlObject *s_pSceneBase;  /* 0x304248 */
static ControlObject *s_pSceneBack;  /* 0x304250 */
static ControlObject *s_pSceneGroup; /* 0x304258 */

/* 0x202bd4 */
static int64_t Mix_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    UIMix_Back();
    return 1;
}

/* 0x202b30 size 164 */
void Scene_Init_POPUP_SC_MIX(void)
{
    UIRECT rect;

    UI_SetRefreshLCDFlag(1);
    s_pSceneBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pSceneBack = ControlButton_Create(s_pSceneBase, Mix_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pSceneBack);
    rect = ControlObject_GetAbsoluteRect(s_pSceneBase);
    s_pSceneGroup = UI_CreateGroupBaseControl(s_pSceneBase, 0, 0, rect.nW, rect.nH);
    UIMix_CreateMainControl(s_pSceneGroup);
    UIMix_Enter();
}

/* 0x202e58 size 172 */
static void Scene_Draw_POPUP_SC_MIX(void)
{
    SHOPUI_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pSceneBack);
    UIMix_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x202bec size 176 */
void Scene_Process_POPUP_SC_MIX(void)
{
    UIMix_Process();
    Scene_Draw_POPUP_SC_MIX();
}

/* 0x202c9c size 56 */
void Scene_Terminate_POPUP_SC_MIX(void)
{
    UIMix_Terminate();
    UIMix_Exit();
    TouchHandle_DeleteControl(s_pSceneBase);
    UIPlayPorting_bDrawFlag = 1;
}

/* 0x202dac size 68 */
static void Scene_Event_KeyPress_POPUP_SC_MIX(void)
{
    if (!KEY_bPressed)
        return;
    if (KEY_usingInputCategory == 0)
        UIMix_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x202df0 size 104 */
static void Scene_Event_KeyRelease_POPUP_SC_MIX(void)
{
    if (!KEY_bReleased)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK) && !UIDesc_IsOn())
        UIMix_Back();
    if (KEY_usingInputCategory == 0)
        UIMix_ReleaseButtonEvent();
    KEY_ResetReleased();
}

/* 0x202cd4 size 216 */
int64_t Scene_Event_POPUP_SC_MIX(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    switch (nType) {
    case CONTROL_INPUT_KEYPRESS:
        Scene_Event_KeyPress_POPUP_SC_MIX();
        break;
    case CONTROL_INPUT_KEYRELEASE:
        Scene_Event_KeyRelease_POPUP_SC_MIX();
        break;
    case CONTROL_INPUT_PRESS:
    case CONTROL_INPUT_RELEASE:
    case CONTROL_INPUT_MOVE:
        TouchHandle_Event(s_pSceneBase, nType, (const void *)nParam, NULL);
        break;
    default:
        break;
    }
    return 0;
}

/* 0x202f04 size 28 */
void Scene_Resume_POPUP_SC_MIX(void)
{
    UI_SetRefreshLCDFlag(1);
}
