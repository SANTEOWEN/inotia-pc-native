/* uiequip.c - the second tab of the menu: the equipment of a party member and
 * the bags. An item is chosen for its description, whose buttons do things with
 * it, or dragged onto the character, a slot, another item or a bag.
 *
 * With keys (KEY_usingInputCategory 0) an item is "held" with OK instead of
 * dragged: s_pMoving is then the slot it came from. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/hud/hud_extern.h"
#include "game/hud/instantmsg.h"
#include "game/item/item.h"
#include "game/item/item_extern.h"
#include "game/menu/gamemenu.h"
#include "game/menu/wardrobemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/flurry.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"

#define IMAGE IMGSYS_UI_003
#define LEFT  GRPX_ALIGN_LEFT

#define QUEST_BAG 5 /* the last one; only for quest items */
#define ITEMCLASS_ID_BAG 0x1f /* ITEMCLASSBASE row */

#define ITEMID_PARTYSKILL 0x3e /* used at once, but only where saving works */
#define ITEMID_DICE_FIRST 0x34
#define DICE_COUNT        5

#define TEXTDATA_CANNOT_SAVE 0x25

#define TEXT_FREE 2 /* a UTIL_TEXT_OWNED bit: the popup frees the text (name invented) */

#define SYMBOL_JOINED 0x76

enum { /* s_nDescFrom: what is described (names invented) */
    DESC_EQUIP = 0,
    DESC_BAG   = 1,
    DESC_ITEM  = 2
};

/* s_aNode (names invented) */
enum {
    NODE_EQUIP     = 0,
    NODE_ITEM      = NODE_EQUIP + CHAR_EQUIP_COUNT,
    NODE_BAG       = NODE_ITEM + INVEN_SLOT_COUNT,
    NODE_CHARACTER = NODE_BAG + INVEN_BAG_COUNT,
    NODE_DICE      = NODE_CHARACTER + 1,
    NODE_COUNT     = NODE_DICE + 3
};

/* On the screen: where a slot is, its picture when empty (IMGSYS_UI_005) and
 * the CHAR.pEquip slot it shows. 0xb31ec, 0xb3214, 0xb321e */
static const struct {
    int16_t nX, nY;
    uint8_t nLoc;
    uint8_t nSlot;
} s_aEquipSlot[CHAR_EQUIP_COUNT] = {
    {214, 160, 2, 0}, {297, 160, 3, 7}, {131, 201, 4, 8}, {380, 201, 4, 9},  {131, 284, 7, 3},
    {380, 284, 8, 2}, {131, 367, 5, 5}, {380, 367, 6, 6}, {214, 409, 9, 1},  {297, 409, 10, 4}};

static ControlObject  *s_pMain;                /* 0x2e2e68 */
static ControlObject  *s_pPartyGroup;          /* 0x2e2e70 */
static ControlObject  *s_apParty[PARTY_MAX];   /* 0x2e2e78 */
static UI_BUTTON_NODE  s_aPartyNode[PARTY_MAX]; /* 0x2e2e90 */
static ControlObject  *s_pEquipGroup;          /* 0x2e2f08 */
static UI_BUTTON_NODE  s_aNode[NODE_COUNT];    /* 0x2e2f10 */
static ControlObject  *s_pCharacter;           /* 0x2e34b0 */
static ControlObject  *s_pInvenGroup;          /* 0x2e34b8 */
static ControlObject  *s_pItemGroup;           /* 0x2e34c0 */
static ControlObject  *s_pBagGroup;            /* 0x2e34c8 */
static uint8_t         s_nBag;                 /* 0x2e34d0 the one shown */
static ControlObject  *s_pMoving;              /* 0x2e34d8 */
static UI_BUTTON_GRAPH s_Graph;                /* 0x2e34e0 */
static uint8_t         s_nDescFrom;            /* 0x2e34f8 DESC_* */
static uint8_t         s_bHold;                /* 0x2e34f9 OK is held down */
static ControlObject  *s_pUnequip;             /* 0x2e3500 */
static ControlObject  *s_pDestroy;             /* 0x2e3508 */
static UI_BUTTON_NODE  s_aMenuNode[3];         /* 0x2e3510 buttons of the description by key */
static ControlObject  *s_pAction;              /* 0x2e3588.. what the item is good for */
static ControlObject  *s_pShortcut;            /* 0x2e3598.. */
static UI_BUTTON_NODE *s_pRestoreNode;         /* 0x2e35d0 */

/* scene */
static ControlObject *s_pBase;      /* 0x3041f0 */
static ControlObject *s_pBack;      /* 0x3041f8 */
static ControlObject *s_pMenuGroup; /* 0x304200 */
static ControlObject *s_pRollDice;  /* 0x304208 */
static ControlObject *s_pSub;       /* 0x304210 */
static ControlObject *s_pSort;      /* PORT: "Sort All", below the bags */
static ControlObject *s_pSortBag;   /* PORT: "Sort Bag", beside it: the bag that is open */
static ControlObject *s_pLook;      /* PORT: "Look", below the equipment */

/* Name invented: the sound of an item put somewhere */
static void PlayItemSound(const ITEM *pItem)
{
    SOUNDSYSTEM_Play(ITEM_GetClass(pItem)->nHitSound);
}

/* Name invented: most actions need a game that can be saved */
static int CheckSave(void)
{
    if (SAVE_IsOK())
        return 1;
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_CANNOT_SAVE, 0, NULL, 0);
    return 0;
}

/* Name invented: what the buttons of the description are about, when it is in a bag, and where.
 * PORT: the original's buttons took the cursor's place of the bag that is open. With more fingers
 * another bag can be opened while a button is held; EQUIP then emptied a place there and left the
 * bag it had put on in its old place as well, and DESTROY destroyed something else. Now it is the
 * described item or, when the description is gone, nothing. */
static ITEM *FindChosenItem(uint8_t *pnSlot)
{
    ITEM *pItem = UIDesc_GetData();

    return UIDesc_IsOn() && s_nDescFrom == DESC_ITEM && pItem != NULL && INVEN_FindItemSlot(pItem, pnSlot) ? pItem
                                                                                                           : NULL;
}

/* Name invented */
static ITEM *GetChosenItem(void)
{
    uint8_t nSlot;

    return FindChosenItem(&nSlot);
}

/* ---- groups ------------------------------------------------------------------------- */

/* 0x157934 size 396 */
void UIEquip_CreatePartyControl(ControlObject *pMain)
{
    s_pMain = pMain;
    s_pPartyGroup = UI_CreateGroupBaseControl(pMain, 8, 0x31, GAMEMENU_PARTY_BUTTON_W, 0x154);
    for (int i = 0; i < PARTY_MAX; i++)
        s_aPartyNode[i].pControl = s_apParty[i] = GAMEMENU_CreateButton(
            s_pPartyGroup, UIEquip_ButtonPartyExe, UIEquip_DrawPartyButton, CONTROL_CALL_ON_PRESS, 0,
            i * GAMEMENU_PARTY_BUTTON_H, GAMEMENU_PARTY_BUTTON_W, GAMEMENU_PARTY_BUTTON_H);
}

/* 0x157c70 size 368: worn items cannot be dragged */
void UIEquip_CreateEquipControl(ControlObject *pMain)
{
    s_pEquipGroup = UI_CreateGroupBaseControl(pMain, 0x55, 0, 0x199, 0x1af);
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        ControlObject *pSlot = ControlItem_Create(s_pEquipGroup, s_aEquipSlot[i].nX - 0x55,
                                                  s_aEquipSlot[i].nY - 0x85,
                                                  UIEquip_EquipControlEventProc);

        if (KEY_usingInputCategory != 0)
            TouchHandle_UnuseControlEventMove(pSlot);
        s_aNode[NODE_EQUIP + i].pControl = pSlot;
    }
    s_pCharacter = ControlObject_AddControlObject(s_pEquipGroup, 0, 0, 3, UIEquip_CharacterEvent);
    ControlObject_SetControlProc(s_pCharacter, UIEquip_CharacterControlEvent);
    ControlObject_SetFocusType(s_pCharacter, 0);
    ControlObject_SetRect(s_pCharacter, 0x81, 0x6e, 0x9d, 0x9d);
    if (KEY_usingInputCategory != 0)
        TouchHandle_UnuseControlEventSelect(s_pCharacter);
    TouchHandle_UnuseControlEventMove(s_pCharacter);
    TouchHandle_UnuseControlEventFocus(s_pCharacter);
    TouchHandle_UnuseControlEventMovePointer(s_pCharacter);
    s_aNode[NODE_CHARACTER].pControl = s_pCharacter;
}

/* 0x1583a8 size 460 */
void UIEquip_CreateInvenControl(ControlObject *pMain)
{
    int64_t y = 0;

    s_pInvenGroup = UI_CreateGroupBaseControl(pMain, 0x1f0, 0, 0x18b, 0x1af);
    s_pItemGroup = UI_CreateGroupBaseControl(s_pInvenGroup, 0x22, 0x1b, 0x143, 0x143);
    for (int i = 0; i < INVEN_SLOT_COUNT; i++)
        s_aNode[NODE_ITEM + i].pControl = ControlItem_Create(
            s_pItemGroup, i % 4 * 0x53, i / 4 * 0x53, UIEquip_InvenItemControlEventProc);
    s_pBagGroup = UI_CreateGroupBaseControl(s_pInvenGroup, 0x185, 0xc, 0x39, 0x18c);
    for (int i = 0; i < INVEN_BAG_COUNT; i++) {
        ControlObject *pBag =
            ControlItem_Create(s_pBagGroup, 0, y, UIEquip_InvenBagControlEventProc);

        ControlObject_SetRect(pBag, 0, y, 0x39, 0x39);
        if (KEY_usingInputCategory != 0)
            TouchHandle_UnuseControlEventMove(pBag);
        s_aNode[NODE_BAG + i].pControl = pBag;
        /* (sic) 0x46 for the first and those from the fourth on */
        y += i == 0 || i > 3 ? 0x46 : 0x45;
    }
}

/* 0x159034, 0x15c64c, 0x15c650 size 4 each */
void UIEquip_SetSceneSubControl(ControlObject *pSub)
{
    (void)pSub;
}
void UIEquip_SetBaseControl(ControlObject *pBase)
{
    (void)pBase;
}
void UIEquip_SetRollDiceControl(ControlObject *pControl)
{
    (void)pControl;
}

/* PORT: the buttons that put all bags or the open one in order, not in the original */
#define SORT_KEY      46 /* Android's key code of R; no other key has it */
#define SORT_KEY_NAME "R"
#define SORT_BAG_KEY      48 /* Android's key code of T; no other key has it */
#define SORT_BAG_KEY_NAME "T"
#define SORT_WIDTH    180
#define SORT_HEIGHT   44
#define SORT_GAP      8

static int64_t UIEquip_Sort(int bAll)
{
    if (UIRollDice_IsOn())
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIEquip_ResetSettingWhenUsingKey(); /* what was described or held is elsewhere now */
    TouchHandle_ResetMovingControl();
    if (bAll)
        INVEN_SortAll();
    else
        INVEN_SortBag(INVEN_nBagSlotSelected);
    UIEquip_RefreshItemArea();
    if (KEY_usingInputCategory != 0)
        ControlObject_DeleteCursor(s_pItemGroup);
    return CONTROL_HANDLED;
}

static int64_t UIEquip_ButtonSortExe(ControlObject *pButton)
{
    (void)pButton;
    return UIEquip_Sort(1);
}

static int64_t UIEquip_ButtonSortBagExe(ControlObject *pButton)
{
    (void)pButton;
    return UIEquip_Sort(0);
}

static void UIEquip_DrawSortButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Sort All (" SORT_KEY_NAME ")" : "Sort All", 1);
}

static void UIEquip_DrawSortBagButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Sort Bag (" SORT_BAG_KEY_NAME ")" : "Sort Bag", 1);
}

static void UIEquip_CreateSortControl(ControlObject *pBase, ControlObject *pMain)
{
    const UIRECT main = ControlObject_GetRelativeRect(pMain);

    s_pSort = GAMEMENU_CreateButton(pBase, UIEquip_ButtonSortExe, UIEquip_DrawSortButton, CONTROL_CALL_ON_RELEASE,
                                    0x1f0 + 0x22 + 0x143 - SORT_WIDTH, main.nY + 0x1af + 12, SORT_WIDTH, SORT_HEIGHT);
    ControlObject_SetFocusType(s_pSort, 0);
    s_pSortBag = GAMEMENU_CreateButton(pBase, UIEquip_ButtonSortBagExe, UIEquip_DrawSortBagButton,
                                       CONTROL_CALL_ON_RELEASE, 0x1f0 + 0x22 + 0x143 - 2 * SORT_WIDTH - SORT_GAP,
                                       main.nY + 0x1af + 12, SORT_WIDTH, SORT_HEIGHT);
    ControlObject_SetFocusType(s_pSortBag, 0);
}

/* PORT: the button that opens the hero's look and wardrobe, not in the original */
#define LOOK_KEY 40 /* Android's key code of L; no other key has it */

static int64_t UIEquip_ButtonLookExe(ControlObject *pButton)
{
    (void)pButton;
    if (UIRollDice_IsOn())
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIEquip_ResetSettingWhenUsingKey();
    TouchHandle_ResetMovingControl();
    WARDROBEMENU_Open(PLAYER_pMainPlayer);
    return CONTROL_HANDLED;
}

static void UIEquip_DrawLookButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Wardrobe (L)" : "Wardrobe", 1);
}

static void UIEquip_CreateLookControl(ControlObject *pBase, ControlObject *pMain)
{
    const UIRECT main = ControlObject_GetRelativeRect(pMain);

    s_pLook = GAMEMENU_CreateButton(pBase, UIEquip_ButtonLookExe, UIEquip_DrawLookButton, CONTROL_CALL_ON_RELEASE,
                                    0x55 + (0x199 - SORT_WIDTH) / 2, main.nY + 0x1af + 12, SORT_WIDTH, SORT_HEIGHT);
    ControlObject_SetFocusType(s_pLook, 0);
}

/* ---- filling the slots ------------------------------------------------------------------ */

/* 0x15a948 size 120.
 * PORT: the original asks for each child of the group, the character's own
 * control (the eleventh) as well, for which it reads past the table and writes
 * over a control without item data. */
void UIEquip_UpdateCharEquip(void)
{
    CHAR *pChar = PARTY_GetMenuCharacter();

    for (unsigned i = 0; i < CHAR_EQUIP_COUNT; i++)
        ControlItem_SetItem(ControlObject_GetChild(s_pEquipGroup, i),
                            CHAR_GetEquipItem(pChar, s_aEquipSlot[i].nSlot));
}

/* 0x15a9c0 size 152 */
void UIEquip_RefreshBagArea(void)
{
    for (unsigned i = 0; i < INVEN_BAG_COUNT; i++)
        ControlItem_SetItem(ControlObject_GetChild(s_pBagGroup, i), INVEN_pBagSlot[i]);
}

/* 0x15aa58 size 180 */
void UIEquip_RefreshItemArea(void)
{
    int nSize = INVEN_GetBagSize(INVEN_nBagSlotSelected);

    for (int i = 0; i < INVEN_SLOT_COUNT; i++) {
        ControlObject *pSlot = ControlObject_GetChild(s_pItemGroup, (unsigned)i);

        ControlObject_SetActive(pSlot, i < nSize);
        ControlObject_SetShow(pSlot, i < nSize);
        /* PORT: the places a smaller bag does not have kept the items of the bag before */
        ControlItem_SetItem(pSlot, i < nSize ? INVEN_pItem[INVEN_nBagSlotSelected][i] : NULL);
    }
}

/* 0x15a894 size 180: a member may have joined by now */
void UIEquip_SetPartyButton(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        int bMember = PARTY_GetMember(i) != NULL;

        ControlObject_SetActive(s_apParty[i], bMember);
        ControlObject_SetShow(s_apParty[i], bMember);
    }
    ControlObject_SetCursor(s_pPartyGroup, PARTY_nMenuIndex);
}

/* 0x159258 size 436 */
int UIEquip_GetItemSlotIndex(ControlObject *pControl)
{
    int64_t nIndex = UI_GetChildIndex(pControl, s_pItemGroup);

    return nIndex >= 0 && nIndex < INVEN_SLOT_COUNT ? (int)nIndex : INVEN_SLOT_COUNT;
}

/* 0x15a7d0 size 196 */
int UIEquip_GetBagSlotIndex(ControlObject *pControl)
{
    int64_t nIndex = UI_GetChildIndex(pControl, s_pBagGroup);

    return nIndex >= 0 && nIndex < INVEN_BAG_COUNT ? (int)nIndex : INVEN_BAG_COUNT;
}

/* Name invented: the item of a dragged slot and the place in the bags it leaves.
 * PORT: the original does not look whether it is still there. */
static ITEM *GetDragged(ControlObject *pFrom, uint8_t *pnSlot)
{
    ITEM *pItem = ControlItem_GetItem(pFrom);

    return pItem != NULL && INVEN_FindItemSlot(pItem, pnSlot) ? pItem : NULL;
}

/* ---- the description ----------------------------------------------------------------------- */

/* 0x15a528 size 80 */
void UIEquip_MakeDesc(ControlObject *pControl, int64_t nSide)
{
    ITEM *pItem = ControlItem_GetItem(pControl);

    if (pItem == NULL) {
        UIDesc_SetOff();
        return;
    }
    UIDesc_MakeItem(pItem, PARTY_GetMenuCharacter());
    UIDesc_SetItemDescControlRect(nSide);
    UIEquip_SetDescMenu(pItem);
}

/* Name invented: a slot was pressed: the description, unless one is there */
static void ShowDesc(ControlObject *pControl, int nFrom, int64_t nSide)
{
    if (KEY_usingInputCategory == 0 && s_pMoving != NULL)
        return;
    if (UIDesc_IsOn())
        return;
    if (KEY_usingInputCategory == 0)
        s_nDescFrom = (uint8_t)nFrom; /* PORT: the original sets it also when another one stays */
    UIEquip_MakeDesc(pControl, nSide);
}

/* Name invented: a slot was selected */
static void FocusDesc(ControlObject *pControl, int nFrom, int64_t nSide)
{
    if (KEY_usingInputCategory != 0) {
        s_nDescFrom = (uint8_t)nFrom;
        UIEquip_MakeDesc(pControl, nSide);
    } else {
        UIDesc_SetOff();
    }
}

/* Name invented: a button of the description; the text is loc nSub of the
 * button pictures */
static void AddMenuButton(ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute, int bActive,
                          int nSub)
{
    UIDesc_AddMenuButton(ppButton, fpExecute, bActive);
    ControlButton_SetDrawID(*ppButton, 0);
    ControlButton_SetDrawSubID(*ppButton, nSub);
}

/* locs of the buttons (names invented) */
#define BUTTON_EQUIP          0xb
#define BUTTON_UNEQUIP        0xc
#define BUTTON_USE            0xe
#define BUTTON_DESTROY        0xf
#define BUTTON_SHORTCUT       0x11
#define BUTTON_REMOVESHORTCUT 0x12

/* Name invented: how an item of the bag that cannot be worn is used, or NULL */
static CONTROL_EXECUTEPROC GetUseProc(int nItemID)
{
    if (ITEMSYSTEM_IsMercenarySeal(nItemID))
        return UIEquip_ButtonUseMercenarySealExe;
    if (ITEMSYSTEM_IsDice(nItemID))
        return UIEquip_ButtonRollDiceExe;
    if (ITEMSYSTEM_IsUseAfterConfirm(nItemID))
        return UIEquip_ButtonUseAfterConfirmExe;
    if ((ITEMDATABASE_GET(nItemID)->nClassMask & ITEMDATA_RECIPE) || nItemID == ITEMID_PARTYSKILL ||
        ITEMSYSTEM_IsPackItem(nItemID))
        return UIEquip_ButtonUseExe;
    if (ITEMSYSTEM_IsSealed(nItemID))
        return UIEquip_ButtonReleaseSealedExe;
    if (ITEMSYSTEM_IsItemBox(nItemID))
        return UIEquip_ButtonOpenBoxExe;
    return NULL;
}

/* 0x15ab0c size 1144: the buttons below the description */
void UIEquip_SetDescMenu(ITEM *pItem)
{
    int nItemID;

    UIDesc_ResetMenuGroup();
    for (int i = 0; i < 3; i++)
        s_aMenuNode[i].pControl = NULL;
    switch (s_nDescFrom) {
    case DESC_BAG:
        if (INVEN_nBagSlotSelected != 0 && INVEN_nBagSlotSelected != QUEST_BAG) {
            AddMenuButton(&s_pUnequip, UIEquip_ButtonUnequipExe, 1, BUTTON_UNEQUIP);
            s_aMenuNode[0].pControl = s_pUnequip;
        }
        break;
    case DESC_EQUIP:
        AddMenuButton(&s_pUnequip, UIEquip_ButtonUnequipExe, 1, BUTTON_UNEQUIP);
        AddMenuButton(&s_pDestroy, UIEquip_ButtonDestroyExe, 1, BUTTON_DESTROY);
        s_aMenuNode[0].pControl = s_pUnequip;
        s_aMenuNode[2].pControl = s_pDestroy;
        break;
    default:
        nItemID = ITEM_GetID(pItem);
        if (ITEM_IsRealEquip(pItem) || ITEM_GetData(pItem)->nItemClass == ITEMCLASS_ID_BAG) {
            int bCan = !ITEM_IsRealEquip(pItem) || CHAR_CanEquipItem(PARTY_GetMenuCharacter(), pItem);

            AddMenuButton(&s_pAction, UIEquip_ButtonEquipExe, bCan, BUTTON_EQUIP);
            s_aMenuNode[0].pControl = s_pAction;
        } else if (ITEMSYSTEM_IsShortcutUse(nItemID)) {
            AddMenuButton(&s_pAction, UIEquip_ButtonUseExe, 1, BUTTON_USE);
            if (PLAYER_FindShortcut(CHAR_SHORTCUT_ITEM, nItemID) == -1)
                AddMenuButton(&s_pShortcut, UIEquip_ButtonShortCutExe, 1, BUTTON_SHORTCUT);
            else
                AddMenuButton(&s_pShortcut, UIEquip_ButtonRemoveShortCutExe, 1,
                              BUTTON_REMOVESHORTCUT);
            s_aMenuNode[0].pControl = s_pAction;
            s_aMenuNode[1].pControl = s_pShortcut;
        } else {
            CONTROL_EXECUTEPROC fpUse = GetUseProc(nItemID);

            if (fpUse != NULL) {
                AddMenuButton(&s_pAction, fpUse, 1, BUTTON_USE);
                s_aMenuNode[0].pControl = s_pAction;
            }
        }
        AddMenuButton(&s_pDestroy, UIEquip_ButtonDestroyExe,
                      !(ITEMDATABASE_GET(nItemID)->nClassMask & 0x40), BUTTON_DESTROY);
        s_aMenuNode[2].pControl = s_pDestroy;
        break;
    }
    UIDesc_SetMenuButtonRect();
}

/* ---- dropping one item on another ----------------------------------------------------------- */

/* 0x15a578 size 176 */
int UIEquip_IsApplyStuff(ITEM *pItem, ITEM *pStuff)
{
    int nStuffID = ITEM_GetID(pStuff);

    if (ITEMSYSTEM_IsEnchantScroll(nStuffID))
        return ITEMSYSTEM_IsEnchantable(pItem, pStuff);
    if (ITEMSYSTEM_IsJewel(nStuffID))
        return ITEMSYSTEM_CanPutJewel(pItem);
    if (ITEMSYSTEM_IsRestoreChaos(nStuffID))
        return ITEMSYSTEM_CanRestoreChaos(pItem);
    return 0;
}

/* 0x15a628 size 424 */
void UIEquip_ApplyStuff(ITEM *pItem, ITEM *pStuff)
{
    int nStuffID = ITEM_GetID(pStuff);
    int nText;

    if (ITEMSYSTEM_IsEnchantScroll(nStuffID)) {
        int nResult = ITEMSYSTEM_EnchantItem(pItem, nStuffID);

        Flurry_EventItemEnchant();
        switch (nResult) {
        case 0:
            goto used;
        case 2:
            nText = 0x3d;
            break;
        case 3:
            nText = 0x3c;
            break;
        case 4:
            nText = 0x3b;
            break;
        case 5:
            nText = 0x3e;
            break;
        case 6:
            nText = 0x3f;
            break;
        case 8:
            UIPopupMsg_CreateOK(GetCharStringFromPlist("ingame", "ALERT_ENCHANT_MAX_EXCEED",
                                                       (unsigned)GetConfigLanguage()),
                                UTIL_TEXT_COPY, 0, NULL, 0);
            return;
        default:
            return;
        }
    } else if (ITEMSYSTEM_IsJewel(nStuffID)) {
        switch (ITEMSYSTEM_PutJewel(pItem, pStuff)) {
        case 0:
            goto used;
        case 2:
            nText = 0x81;
            break;
        case 3:
            nText = 0x80;
            break;
        default:
            return;
        }
    } else {
        if (ITEMSYSTEM_IsRestoreChaos(nStuffID) && ITEMSYSTEM_RestoreChaos(pItem))
            goto used;
        return;
    }
    UIPopupMsg_CreateOKFromTextData(nText, 0, NULL, 0);
    return;

used:
    SOUNDSYSTEM_Play(10);
    INVEN_ConsumeItem(pStuff);
    SAVE_Save();
}

/* Name invented: the item of pFrom dropped on a worn one */
static void DropOnEquip(ControlObject *pSlot, ControlObject *pFrom)
{
    uint8_t nFrom;
    ITEM   *pStuff = GetDragged(pFrom, &nFrom);
    ITEM   *pItem = ControlItem_GetItem(pSlot);

    if (pStuff == NULL || pItem == NULL || !UIEquip_IsApplyStuff(pItem, pStuff) || !CheckSave())
        return;
    UIEquip_ApplyStuff(pItem, pStuff);
    UIEquip_UpdateCharEquip();
    UIEquip_RefreshItemArea();
    TouchHandle_SetCursor(s_pEquipGroup, pSlot);
}

/* Name invented: ... on a slot of the bag: used on the item there, or the two
 * change places */
static void DropOnItem(ControlObject *pSlot, ControlObject *pFrom)
{
    uint8_t nFrom;
    ITEM   *pItem = GetDragged(pFrom, &nFrom);
    int     nSlot = UIEquip_GetItemSlotIndex(pSlot);
    ITEM   *pOther;

    if (pItem == NULL || nSlot >= INVEN_GetBagSize(s_nBag))
        return;
    pOther = INVEN_pItem[s_nBag][nSlot];
    if (pOther == pItem)
        return;
    if (pOther != NULL && UIEquip_IsApplyStuff(pOther, pItem)) {
        if (!CheckSave())
            return;
        UIEquip_ApplyStuff(pOther, pItem);
    } else {
        INVEN_pItem[s_nBag][nSlot] = NULL;
        if (!INVEN_MoveItem(pItem, ITEM_GetCumulateCount(pItem), s_nBag, nSlot)) {
            INVEN_pItem[s_nBag][nSlot] = pOther; /* PORT: the original loses pOther here */
            return;
        }
        PlayItemSound(pItem);
        if (pOther != NULL)
            INVEN_pItem[INVEN_SLOT_BAG(nFrom)][INVEN_SLOT_POS(nFrom)] = pOther;
    }
    UIEquip_RefreshItemArea();
    TouchHandle_SetCursor(s_pItemGroup, pSlot);
}

/* Name invented: ... on a bag: goes into it. A bag on a free place becomes the
 * bag there. */
static void DropOnBag(int nBag, ControlObject *pFrom)
{
    uint8_t nFrom;
    ITEM   *pItem = GetDragged(pFrom, &nFrom);

    if (nBag >= QUEST_BAG || nBag == s_nBag || pItem == NULL || !ControlItem_GetMoving(pFrom))
        return;
    if (INVEN_GetBagSize(nBag) > 0 && !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_QUEST)) {
        if (!INVEN_SaveItemOnEmpty(pItem, nBag))
            return;
        PlayItemSound(pItem);
    } else {
        if (ITEM_GetData(pItem)->nItemClass != ITEMCLASS_ID_BAG)
            return;
        PlayItemSound(pItem);
        INVEN_pBagSlot[nBag] = pItem;
    }
    INVEN_pItem[INVEN_SLOT_BAG(nFrom)][INVEN_SLOT_POS(nFrom)] = NULL;
    UIEquip_RefreshBagArea();
    UIEquip_RefreshItemArea();
}

/* Name invented: ... on the character: puts it on */
static void DropOnCharacter(ControlObject *pFrom)
{
    uint8_t nFrom;
    ITEM   *pItem = GetDragged(pFrom, &nFrom);

    if (pItem == NULL ||
        !CHAR_EquipItemFromInven(PARTY_GetMenuCharacter(), INVEN_SLOT_BAG(nFrom), INVEN_SLOT_POS(nFrom)))
        return;
    PlayItemSound(pItem);
    UIEquip_UpdateCharEquip();
    UIEquip_RefreshItemArea();
}

/* ---- events of the slots ----------------------------------------------------------------------- */

/* 0x157de0 size 824 */
int64_t UIEquip_EquipControlEventProc(ControlObject *pControl, int64_t nEvent,
                                      const TOUCHPOINT *pPoint, void *pParam)
{
    const TOUCHDROP *pDrop = pParam;

    (void)pPoint;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        ShowDesc(pControl, DESC_EQUIP, 1);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        if (KEY_usingInputCategory == 0) {
            if (s_pMoving != NULL) {
                DropOnEquip(pControl, s_pMoving);
                ContorlItem_SetMoving(s_pMoving, 0);
            }
            s_pMoving = NULL;
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_DROP:
        DropOnEquip(pControl, pDrop->pSource);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVEEND:
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEON:
        if (!ControlItem_GetOn(pControl))
            ContorlItem_SetOn(pControl, 1);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEOUT:
        ContorlItem_SetOn(pControl, 0);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVING:
    case CONTROL_EVENT_UNFOCUS:
        if (KEY_usingInputCategory != 0 || s_bHold)
            return nEvent == CONTROL_EVENT_UNFOCUS;
        ShowDesc(pControl, DESC_EQUIP, 1);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_FOCUS:
        FocusDesc(pControl, DESC_EQUIP, 1);
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x158118 size 4 */
int64_t UIEquip_CharacterEvent(ControlObject *pControl, int64_t nInput, const void *pParam,
                               void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x15811c size 652 */
int64_t UIEquip_CharacterControlEvent(ControlObject *pControl, int64_t nEvent,
                                      const TOUCHPOINT *pPoint, void *pParam)
{
    const TOUCHDROP *pDrop = pParam;

    (void)pControl;
    (void)pPoint;
    switch (nEvent) {
    case CONTROL_EVENT_RELEASE:
        if (KEY_usingInputCategory == 0) {
            if (s_pMoving != NULL) {
                ContorlItem_SetMoving(s_pMoving, 0);
                DropOnCharacter(s_pMoving);
            }
            s_pMoving = NULL;
        }
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_DROP:
        if (KEY_usingInputCategory != 0)
            DropOnCharacter(pDrop->pSource);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVEON:
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEOUT:
        return KEY_usingInputCategory == 0;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x158574 size 1392 */
int64_t UIEquip_InvenItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                          const TOUCHPOINT *pPoint, void *pParam)
{
    const TOUCHDROP *pDrop = pParam;

    (void)pPoint;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        ShowDesc(pControl, DESC_ITEM, 0);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        ContorlItem_SetMoving(pControl, 0);
        if (KEY_usingInputCategory != 0)
            return CONTROL_HANDLED;
        if (s_pMoving != NULL && s_pMoving != pControl) {
            ContorlItem_SetMoving(s_pMoving, 0);
            DropOnItem(pControl, s_pMoving);
        }
        s_pMoving = NULL;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_DROP:
        DropOnItem(pControl, pDrop->pSource);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVEEND:
        ContorlItem_SetMoving(pControl, 0);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEON:
        if (!ControlItem_GetOn(pControl))
            ContorlItem_SetOn(pControl, 1);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEOUT:
        ContorlItem_SetOn(pControl, 0);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVING:
        if (KEY_usingInputCategory != 0 || s_pMoving != NULL)
            return CONTROL_HANDLED;
        if (s_bHold) {
            ControlObject *pMoving = TouchHandle_GetMovingControl();

            if (pMoving != NULL && TouchHandle_IsControlEventMove(pMoving) &&
                !ControlItem_GetMoving(pMoving)) {
                ContorlItem_SetMoving(pMoving, 1);
                UIDesc_SetOff();
                s_pMoving = pMoving;
            }
            return CONTROL_HANDLED;
        }
        ShowDesc(pControl, DESC_ITEM, 0);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_FOCUS:
        FocusDesc(pControl, DESC_ITEM, 0);
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x158ae4 size 1360: a bag is opened, and described when it is open already */
int64_t UIEquip_InvenBagControlEventProc(ControlObject *pControl, int64_t nEvent,
                                         const TOUCHPOINT *pPoint, void *pParam)
{
    const TOUCHDROP *pDrop = pParam;
    int nBag;

    (void)pPoint;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
    case CONTROL_EVENT_MOVEEND:
    case CONTROL_EVENT_MOVEON:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        UIDesc_SetOff();
        return CONTROL_HANDLED;
    case CONTROL_EVENT_DROP:
        DropOnBag(UIEquip_GetBagSlotIndex(pControl), pDrop->pSource);
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_RELEASE:
        nBag = UIEquip_GetBagSlotIndex(pControl);
        if (KEY_usingInputCategory == 0 && s_pMoving != NULL) {
            DropOnBag(nBag, s_pMoving);
            ContorlItem_SetMoving(s_pMoving, 0);
            s_pMoving = NULL;
            return CONTROL_HANDLED;
        }
        if (INVEN_GetBagSize(nBag) < 1)
            return CONTROL_HANDLED;
        SOUNDSYSTEM_Play(0x11);
        if (nBag != INVEN_nBagSlotSelected) {
            /* PORT: what another finger or OK holds, and the description, belong to the old bag */
            UIEquip_ResetSettingWhenUsingKey();
            TouchHandle_ResetMovingControl();
            INVEN_nBagSlotSelected = nBag;
            s_nBag = (uint8_t)nBag;
            UIEquip_RefreshItemArea();
            return CONTROL_HANDLED;
        }
        s_nDescFrom = DESC_BAG;
        UIEquip_MakeDesc(pControl, 0);
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* ---- buttons ------------------------------------------------------------------------------------- */

/* 0x157ac0 size 196 */
int64_t UIEquip_ButtonPartyExe(ControlObject *pButton)
{
    int64_t nIndex = ControlObject_GetCursorIndex(s_pPartyGroup);

    (void)pButton;
    SOUNDSYSTEM_Play(1);
    UIDesc_SetOff();
    if (nIndex != PARTY_nMenuIndex) {
        PARTY_SetMenuIndex((int)nIndex);
        UIEquip_UpdateCharEquip();
        ControlObject_DeleteCursor(s_pEquipGroup);
        PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
    }
    return CONTROL_HANDLED;
}

/* Name invented: a bag goes back into the bags.
 * PORT: it is the described one, not the cursor's, and never the first or the one for quest items;
 * the place for it is looked for in the other bags only, as it was lost when there was none. */
static int UnequipBag(ITEM *pItem)
{
    int     nBag = 1;
    uint8_t nSlot;

    while (nBag < QUEST_BAG && INVEN_pBagSlot[nBag] != pItem)
        nBag++;
    if (nBag == QUEST_BAG)
        return 0;
    if (!INVEN_IsEmptyBag(nBag))
        return 7;
    INVEN_pBagSlot[nBag] = NULL;
    if (!INVEN_FindSaveSlot(pItem, &nSlot)) {
        INVEN_pBagSlot[nBag] = pItem;
        return 6;
    }
    PlayItemSound(pItem);
    INVEN_SaveItem(pItem);
    s_nBag = INVEN_SLOT_BAG(nSlot);
    INVEN_nBagSlotSelected = s_nBag;
    UIEquip_RefreshItemArea();
    UIEquip_RefreshBagArea();
    return 0;
}

/* Name invented.
 * PORT: the described item, not the cursor's */
static int UnequipItem(ITEM *pItem)
{
    CHAR *pChar = PARTY_GetMenuCharacter();
    int   nSlot = CHAR_FindSlotInEquip(pChar, pItem);

    if (nSlot < 0)
        return 0;
    if (CHAR_IsSpecialNPC(pChar))
        UnlockAchievement("CgkI18jg34wPEAIQGQ");
    if (!CHAR_CanUnequipItem(pChar, pItem))
        return 0x7c;
    if (!CHAR_UnequipItemToInven(pChar, nSlot))
        return 0x4d;
    PlayItemSound(pItem);
    UIEquip_UpdateCharEquip();
    UIEquip_RefreshItemArea();
    return 0;
}

/* 0x15af84 size 652 */
int64_t UIEquip_ButtonUnequipExe(ControlObject *pButton)
{
    int   nText = 0; /* TEXTDATABASE: why not */
    ITEM *pItem = UIDesc_GetData();

    (void)pButton;
    if (!UIDesc_IsOn() || pItem == NULL) /* PORT: closed while the button was held */
        return CONTROL_HANDLED;
    UIDesc_SetOff();
    if (s_nDescFrom == DESC_BAG)
        nText = UnequipBag(pItem);
    else if (s_nDescFrom == DESC_EQUIP)
        nText = UnequipItem(pItem);
    if (nText != 0)
        UIPopupMsg_CreateOKFromTextData(nText, 0, NULL, 0);
    return CONTROL_HANDLED;
}

/* 0x15b210 size 64.
 * PORT: the question is about the described item, not about the cursor's place when it is answered */
int64_t UIEquip_ButtonDestroyExe(ControlObject *pButton)
{
    void *pItem = UIDesc_GetData();

    (void)pButton;
    if (!UIDesc_IsOn() || pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    UIPopupMsg_CreateYesNoFromTextData(0x7f, 0, 0, UIEquip_OKDestroyItem, NULL, (intptr_t)pItem);
    return CONTROL_HANDLED;
}

/* 0x15b8fc size 248 */
void UIEquip_OKDestroyItem(intptr_t nParam)
{
    ITEM   *pItem = (ITEM *)nParam;
    CHAR   *pChar = PARTY_GetMenuCharacter();
    uint8_t nFrom;
    int     nSlot;

    if (pItem == NULL)
        return;
    if (INVEN_FindItemSlot(pItem, &nFrom)) {
        INVEN_RemoveItemDirect(INVEN_SLOT_BAG(nFrom), INVEN_SLOT_POS(nFrom));
        UIEquip_RefreshItemArea();
    } else if ((nSlot = CHAR_FindSlotInEquip(pChar, pItem)) >= 0) {
        CHAR_ResetEquipItem(pChar, nSlot);
        ITEMPOOL_Free(pItem);
        UIEquip_UpdateCharEquip();
    }
}

/* 0x15b250 size 568 */
int64_t UIEquip_ButtonEquipExe(ControlObject *pButton)
{
    uint8_t nFrom;
    ITEM   *pItem = FindChosenItem(&nFrom);

    (void)pButton;
    UIDesc_SetOff();
    if (pItem == NULL)
        return CONTROL_HANDLED;
    if (ITEM_GetData(pItem)->nItemClass == ITEMCLASS_ID_BAG) {
        int nBag = 1;

        while (nBag < QUEST_BAG && INVEN_GetBagSize(nBag) != 0)
            nBag++;
        if (nBag == QUEST_BAG) {
            UIPopupMsg_CreateOKFromTextData(6, 0, NULL, 0);
            return CONTROL_HANDLED;
        }
        INVEN_pBagSlot[nBag] = pItem;
        PlayItemSound(pItem);
        INVEN_pItem[INVEN_SLOT_BAG(nFrom)][INVEN_SLOT_POS(nFrom)] = NULL;
        UIEquip_RefreshItemArea();
        UIEquip_RefreshBagArea();
    } else if (CHAR_EquipItemFromInven(PARTY_GetMenuCharacter(), INVEN_SLOT_BAG(nFrom), INVEN_SLOT_POS(nFrom))) {
        PlayItemSound(pItem);
        UIEquip_RefreshItemArea();
        UIEquip_UpdateCharEquip();
    } else {
        UIPopupMsg_CreateOKFromTextData(0x1c, 0, NULL, 0);
    }
    return CONTROL_HANDLED;
}

/* 0x15b488 size 140 */
int64_t UIEquip_ButtonUseExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();

    (void)pButton;
    UIDesc_SetOff();
    if (pItem == NULL)
        return CONTROL_HANDLED;
    if (ITEM_GetID(pItem) == ITEMID_PARTYSKILL && !CheckSave())
        return CONTROL_HANDLED;
    if (CHAR_UseItemEx(PARTY_GetMenuCharacter(), pItem, 0))
        UIEquip_RefreshItemArea();
    return CONTROL_HANDLED;
}

/* 0x15b514 size 100 */
int64_t UIEquip_ButtonRemoveShortCutExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();

    (void)pButton;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    PLAYER_RemoveShortcutAll(PARTY_GetMenuCharacter(), CHAR_SHORTCUT_ITEM, ITEM_GetID(pItem));
    return CONTROL_HANDLED;
}

/* 0x15b578 size 60 */
int64_t UIEquip_ButtonShortCutExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();

    (void)pButton;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    UIShortcutMenu_Create(SHORTCUTMENU_ITEM, pItem);
    return CONTROL_HANDLED;
}

/* 0x15b5b4 size 272 */
int64_t UIEquip_ButtonUseMercenarySealExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();
    CHAR *pChar;

    (void)pButton;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    if (!CheckSave())
        return CONTROL_HANDLED;
    if (!MERCENARYSYSTEM_IsEmptyManagerSlot()) {
        UIPopupMsg_CreateOKFromTextData(0x17, 0, NULL, 0);
        return CONTROL_HANDLED;
    }
    pChar = MERCENARYSYSTEM_MakeMercenary(pItem);
    if (pChar == NULL) {
        UIPopupMsg_CreateOKFromTextData(0xc, 0, NULL, 0);
        return CONTROL_HANDLED;
    }
    UIEquip_RefreshItemArea();
    UIPopupMsg_CreateOKFromTextData(0x18, 0, NULL, 0);
    if (PARTY_GetSize() < PARTY_MAX) {
        MERCENARYSYSTEM_IncludeParty(pChar);
        INSTANTMSGSYSTEM_Add(INSTANTMSG_BALLOON, GAMEMENU_GetSymbol(SYMBOL_JOINED), 0, 0, 0, 20, 0,
                             pChar);
        UIEquip_SetPartyButton();
    }
    return CONTROL_HANDLED;
}

/* 0x15b6c4 size 172 */
int64_t UIEquip_ButtonRollDiceExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();
    int   nType;

    (void)pButton;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    if (!CheckSave())
        return CONTROL_HANDLED;
    nType = ITEM_GetID(pItem) - ITEMID_DICE_FIRST;
    if (nType >= 0 && nType < DICE_COUNT)
        STATUSDICE_nType = (uint8_t)nType;
    UIRollDice_Create();
    s_pRestoreNode = s_Graph.pCurrent;
    s_Graph.pCurrent = &s_aNode[NODE_DICE];
    UIEquip_OnEnterEquipElemNode(s_Graph.pCurrent);
    return CONTROL_HANDLED;
}

/* 0x15b770 size 116 */
int64_t UIEquip_ButtonUseAfterConfirmExe(ControlObject *pButton)
{
    ITEM *pItem = GetChosenItem();

    (void)pButton;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    if (CheckSave())
        UIEquip_ConfirmUseItem(PARTY_GetMenuCharacter(), pItem);
    return CONTROL_HANDLED;
}

/* Name invented: a sealed item or a box turns into something else */
static void ExchangeItem(int (*fpExchange)(int nItemID))
{
    ITEM *pItem = GetChosenItem();

    if (pItem == NULL)
        return;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    if (CheckSave() && fpExchange(ITEM_GetID(pItem))) {
        INVEN_ConsumeItem(pItem);
        SAVE_Save();
        UIEquip_RefreshItemArea();
    }
}

/* 0x15b7e4 size 140 */
int64_t UIEquip_ButtonReleaseSealedExe(ControlObject *pButton)
{
    (void)pButton;
    ExchangeItem(ITEMSYSTEM_ReleaseSealed);
    return CONTROL_HANDLED;
}

/* 0x15b870 size 140 */
int64_t UIEquip_ButtonOpenBoxExe(ControlObject *pButton)
{
    (void)pButton;
    ExchangeItem(ITEMSYSTEM_OpenItemBox);
    return CONTROL_HANDLED;
}

/* 0x15b9f4 size 468: "really use it on ...?" */
void UIEquip_ConfirmUseItem(CHAR *pChar, ITEM *pItem)
{
    int   bHero = pChar->nMercenarySlot == CHARSYSTEM_nHeroMercenarySlot;
    int   nText;
    char *szText;

    if (pItem == NULL || !ITEMSYSTEM_IsUseAfterConfirm(ITEM_GetID(pItem)) ||
        (szText = MEM_Malloc(0x80)) == NULL) {
        UIPopupMsg_CreateOKFromTextData(0xc, 0, NULL, 0);
        return;
    }
    switch (ITEM_GetID(pItem)) {
    case 0xf: /* these three are for the hero */
        nText = bHero ? 0x33 : -1;
        break;
    case 0x39d:
        nText = bHero ? 0x2e : -1;
        break;
    case 0x39e:
        nText = bHero ? 0x2d : -1;
        break;
    case 0x33:
        nText = 0x32;
        break;
    default:
        nText = 0x40;
        break;
    }
    if (nText < 0) {
        MEM_Free(szText); /* PORT: the original forgets it */
        UIPopupMsg_CreateOKFromTextData(0x37, 0, NULL, 0);
        return;
    }
    /* PORT: cut to the size of the buffer. The text may name both, the
     * character and the class, or none. */
    snprintf(szText, 0x80, MEMORYTEXT_GetText(TEXTDATABASE_GET(nText)->nText), CHAR_GetName(pChar),
             MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText));
    UIPopupMsg_CreateYesNo(szText, TEXT_FREE, 0, 0, UIEquip_OKConfrimUseItem, NULL,
                           (intptr_t)pItem);
}

/* 0x15bbc8 size 136 */
void UIEquip_OKConfrimUseItem(intptr_t nParam)
{
    ITEM   *pItem = (ITEM *)nParam;
    uint8_t nSlot;

    if (pItem != NULL && INVEN_FindItemSlot(pItem, &nSlot) &&
        CHAR_UseItemEx(PARTY_GetMenuCharacter(), pItem, 0))
        UIEquip_RefreshItemArea();
}

/* ---- keys -------------------------------------------------------------------------------------------- */

/* 0x159138 size 136.
 * PORT: a node without a control is skipped before it is used. */
void UIEquip_OnEnterEquipElemNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    UIDesc_SetOff();
    if (pNode == NULL || pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || ControlObject_GetFocusType(pNode->pControl) == 0 ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return;
    TouchHandle_SetCursor(pParent, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    if (ControlObject_GetUserType(pNode->pControl) == CONTROL_USERTYPE_BUTTON)
        ControlButton_SetState(pNode->pControl, CONTROLBUTTON_PRESSED);
}

/* 0x15c260 size 96 */
void UIEquip_OnExitEquipElemNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode->pControl == NULL)
        return;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent != NULL && ControlObject_GetFocusType(pNode->pControl) != 0 &&
        ControlObject_GetActive(pParent) == CONTROL_ACTIVE_ON)
        TouchHandle_SetCursor(pParent, NULL);
}

/* 0x15c654 size 32 */
void UIEquip_RestoreCurNode(void)
{
    if (s_pRestoreNode == NULL)
        return;
    s_Graph.pCurrent = s_pRestoreNode;
    s_pRestoreNode = NULL;
    UIEquip_OnEnterEquipElemNode(s_Graph.pCurrent);
}

/* 0x15c2c0 size 908 */
void UIEquip_InitGraph(void)
{
    enum { UPDOWN, LEFTRIGHT, TOUP, TODOWN, TOLEFT, TORIGHT };
    static const uint8_t s_aLink[][3] = {
        /* the ring of worn items around the character */
        {LEFTRIGHT, 2, 0}, {LEFTRIGHT, 0, 1}, {LEFTRIGHT, 1, 3}, {LEFTRIGHT, 6, 8},
        {LEFTRIGHT, 8, 9}, {LEFTRIGHT, 9, 7}, {LEFTRIGHT, 4, NODE_CHARACTER},
        {LEFTRIGHT, NODE_CHARACTER, 5}, {UPDOWN, 0, NODE_CHARACTER}, {UPDOWN, NODE_CHARACTER, 8},
        {TODOWN, 1, NODE_CHARACTER}, {TOUP, NODE_CHARACTER, 9}, {UPDOWN, 8, 0}, {UPDOWN, 9, 1},
        {UPDOWN, 2, 4}, {UPDOWN, 4, 6}, {UPDOWN, 6, 2}, {UPDOWN, 3, 5}, {UPDOWN, 5, 7},
        {UPDOWN, 7, 3},
        /* worn items, bag, bags and back around */
        {LEFTRIGHT, 3, NODE_ITEM}, {LEFTRIGHT, 5, NODE_ITEM + 4}, {LEFTRIGHT, 7, NODE_ITEM + 8},
        {TOLEFT, 7, NODE_ITEM + 12}, {LEFTRIGHT, NODE_BAG, 2}, {LEFTRIGHT, NODE_BAG + 1, 4},
        {LEFTRIGHT, NODE_BAG + 2, 6}, {TORIGHT, NODE_BAG + 3, 6}, {TORIGHT, NODE_BAG + 4, 6},
        {TORIGHT, NODE_BAG + 5, 6}, {LEFTRIGHT, NODE_ITEM + 3, NODE_BAG},
        {LEFTRIGHT, NODE_ITEM + 7, NODE_BAG + 1}, {LEFTRIGHT, NODE_ITEM + 11, NODE_BAG + 2},
        {LEFTRIGHT, NODE_ITEM + 15, NODE_BAG + 3}, {TOLEFT, NODE_ITEM + 15, NODE_BAG + 4},
        {TOLEFT, NODE_ITEM + 15, NODE_BAG + 5},
        /* the buttons of the dice */
        {UPDOWN, NODE_DICE, NODE_DICE + 1}, {UPDOWN, NODE_DICE + 1, NODE_DICE},
        {TOUP, NODE_DICE, NODE_DICE + 2}, {TODOWN, NODE_DICE + 2, NODE_DICE},
        {LEFTRIGHT, NODE_DICE + 1, NODE_DICE + 2}, {LEFTRIGHT, NODE_DICE + 2, NODE_DICE + 1},
    };

    s_Graph.pCurrent = &s_aNode[NODE_ITEM];
    s_Graph.fpOnSelect = UIEquip_OnEnterEquipElemNode;
    s_Graph.fpOnDeselect = UIEquip_OnExitEquipElemNode;
    for (int i = 0; i < INVEN_SLOT_COUNT; i++) {
        UI_BUTTON_NODE *pNode = &s_aNode[NODE_ITEM + i];

        if (i % 4 != 3)
            UI_BUTTON_NODE_LinkNodeLeftRight(pNode, pNode + 1);
        UI_BUTTON_NODE_LinkNodeUpDown(pNode, &s_aNode[NODE_ITEM + (i + 4) % INVEN_SLOT_COUNT]);
    }
    for (int i = 0; i < INVEN_BAG_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_BAG + i],
                                      &s_aNode[NODE_BAG + (i + 1) % INVEN_BAG_COUNT]);
    for (size_t i = 0; i < sizeof s_aLink / sizeof s_aLink[0]; i++) {
        UI_BUTTON_NODE *pA = &s_aNode[s_aLink[i][1]];
        UI_BUTTON_NODE *pB = &s_aNode[s_aLink[i][2]];

        switch (s_aLink[i][0]) {
        case UPDOWN:
            UI_BUTTON_NODE_LinkNodeUpDown(pA, pB);
            break;
        case LEFTRIGHT:
            UI_BUTTON_NODE_LinkNodeLeftRight(pA, pB);
            break;
        case TOUP:
            UI_BUTTON_NODE_LinkNodeToUp(pA, pB);
            break;
        case TODOWN:
            UI_BUTTON_NODE_LinkNodeToDown(pA, pB);
            break;
        case TOLEFT:
            UI_BUTTON_NODE_LinkNodeToLeft(pA, pB);
            break;
        default:
            UI_BUTTON_NODE_LinkNodeToRight(pA, pB);
            break;
        }
    }
}

/* The keys of the description's buttons: OK and the KEYSET rows of the fifth and
 * the sixth shortcut (names invented) */
static const uint8_t s_aMenuKey[3] = {KEYSET_OK, KEYSET_SHORTCUT + 4, KEYSET_SHORTCUT + 5};
#define KEYSET_DESC_DOWN  0xc
#define KEYSET_DESC_UP    0xd

/* 0x15be04 size 636 */
void UIEquip_PressButtonEvent(void)
{
    static const struct {
        int                 nKey;
        UI_BUTTON_GRAPHMOVE fpMove;
    } s_aMove[] = {{KEYSET_LEFT, UI_BUTTON_GRAPH_MoveLeft},
                   {KEYSET_RIGHT, UI_BUTTON_GRAPH_MoveRight},
                   {KEYSET_UP, UI_BUTTON_GRAPH_MoveUp},
                   {KEYSET_DOWN, UI_BUTTON_GRAPH_MoveDown}};

    if (!KEY_bPressed)
        return;
    for (int i = 0; i < 4; i++) {
        if (KEYSET_HasCodeImpl(KEY_nCode, s_aMove[i].nKey)) {
            UI_BUTTON_GRAPH_MoveSkipInactive(&s_Graph, s_aMove[i].fpMove);
            return;
        }
    }
    if (UIRollDice_IsOn()) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
            UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
        return;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER)) {
        int nSize = PARTY_GetSize();

        UI_BUTTON_NODE_PressNode(
            &s_aPartyNode[nSize != 0 ? (PARTY_nMenuIndex + 1) % nSize : PARTY_nMenuIndex + 1]);
        SOUNDSYSTEM_Play(1);
        UIDesc_SetOff();
        s_bHold = 0;
        s_pMoving = NULL;
        TouchHandle_ResetMovingControl();
    }
    if (!UIDesc_IsOn() || s_bHold) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
            s_bHold = 1;
        }
        return;
    }
    TouchHandle_ResetMovingControl();
    for (int i = 0; i < 3; i++)
        if (KEYSET_HasCodeImpl(KEY_nCode, s_aMenuKey[i]) && s_aMenuNode[i].pControl != NULL)
            UI_BUTTON_NODE_PressNode(&s_aMenuNode[i]);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_UP))
        UIDesc_ScrollKeyEvent(0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_DOWN))
        UIDesc_ScrollKeyEvent(1);
}

/* 0x15c080 size 480 */
void UIEquip_ReleaseButtonEvent(void)
{
    int bOK;

    if (!KEY_bReleased)
        return;
    bOK = KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK);
    if (UIRollDice_IsOn()) {
        if (bOK)
            UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
        return;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER)) {
        UI_BUTTON_NODE_ReleaseNode(&s_aPartyNode[PARTY_nMenuIndex]);
        return;
    }
    if (!UIDesc_IsOn()) {
        if (bOK && (s_Graph.pCurrent != &s_aNode[NODE_CHARACTER] || s_pMoving != NULL)) {
            UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
            s_bHold = 0;
        }
    } else if (s_bHold) {
        if (bOK)
            s_bHold = 0;
    } else {
        for (int i = 0; i < 3; i++)
            if (KEYSET_HasCodeImpl(KEY_nCode, s_aMenuKey[i]) && s_aMenuNode[i].pControl != NULL)
                UI_BUTTON_NODE_ReleaseNode(&s_aMenuNode[i]);
        if (GAMEMENU_IsCloseKey())
            UIDesc_SetOff();
    }
}

/* 0x15c674 size 36 */
void UIEquip_ResetSettingWhenUsingKey(void)
{
    UIDesc_SetOff();
    s_pMoving = NULL;
    s_bHold = 0;
}

/* ---- the life of the tab -------------------------------------------------------------------------------- */

/* 0x159038 size 256 */
void UIEquip_Enter(void)
{
    UIEquip_SetPartyButton();
    UIEquip_UpdateCharEquip();
    s_nBag = 0;
    INVEN_nBagSlotSelected = 0;
    UIEquip_RefreshBagArea();
    UIEquip_RefreshItemArea();
    UIDesc_SetOff();
    UIRollDice_Free(0);
    PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
    for (int i = 0; i < 3; i++)
        s_aNode[NODE_DICE + i].pControl = UIRollDice_Buttons[i];
    UIEquip_InitGraph();
    if (KEY_usingInputCategory == 0 && s_aNode[NODE_ITEM].pControl != NULL)
        UIEquip_OnEnterEquipElemNode(&s_aNode[NODE_ITEM]);
}

/* 0x1591c0 size 152: a pressed item sticks to the finger after 5 pixels */
void UIEquip_Process(void)
{
    ControlObject    *pMoving = TouchHandle_GetMovingControl();
    const TOUCHPOINT *pOffset;

    if (pMoving == NULL || KEY_usingInputCategory == 0 ||
        !TouchHandle_IsControlEventMove(pMoving) || ControlItem_GetMoving(pMoving))
        return;
    pOffset = TouchHandle_GetControlOffset();
    if (MATH_Abs((int)pOffset->nX) > 5 || MATH_Abs((int)pOffset->nY) > 5) {
        ContorlItem_SetMoving(pMoving, 1);
        UIDesc_SetOff();
    }
}

/* 0x15bc50 size 436 */
void UIEquip_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
    s_pMoving = NULL;
    s_bHold = 0;
    s_pRestoreNode = NULL;
}

/* ---- drawing ------------------------------------------------------------------------------------------------ */

/* 0x157b84 size 236 */
void UIEquip_DrawPartyButton(ControlObject *pButton)
{
    GAMEMENU_DrawPartyButton(pButton, s_pPartyGroup);
}

/* 0x159500 size 952: a frame, darkened but for the place of the character */
void UIEquip_DrawEquipBackground(int x, int y, int w, int h, int bCorners)
{
    SGL_Texture *pImage = IMGSYS_GetGroup(IMAGE);

    MENU_DrawLoc(IMAGE, 0xf, x, y, LEFT, 1);
    MENU_DrawLoc(IMAGE, 0x10, x + w - 0x18, y, LEFT, 1);
    MENU_DrawLoc(IMAGE, 0x11, x, y + h - 0x18, LEFT, 1);
    MENU_DrawLoc(IMAGE, 0x12, x + w - 0x18, y + h - 0x18, LEFT, 1);
    GRPX_DrawPartEx(pImage, x + 0x18, y, 2, 2, w - 0x30, 0x18, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + 0x18, y + h - 1, 2, 2, w - 0x30, 0x18, 0, 0, 0, 1, 0, 1);
    GRPX_DrawPartEx(pImage, x, y + 0x18, 2, 0x1d, 0x18, h - 0x30, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + w - 1, y + 0x18, 2, 0x1d, 0x18, h - 0x30, 0, 0, 0, 1, 0, 0);
    GRPX_FillRectAlpha(x + 0x18, y + 0x18, w - 0x30, 0x56, 0xff000000, 60);
    GRPX_FillRectAlpha(x + 0x18, y + 0x10b, w - 0x30, h - 0x123, 0xff000000, 60);
    GRPX_FillRectAlpha(x + 0x18, y + 0x6e, 0x69, 0x9d, 0xff000000, 60);
    GRPX_FillRectAlpha(x + 0x11e, y + 0x6e, w - 0x136, 0x9d, 0xff000000, 60);
    if (bCorners)
        GAMEMENU_DrawCorners(x - 2, y - 2, x + 0x172, y + 0x188);
}

/* Name invented: a slot, brighter under a dragged item, with what is in it */
static void DrawSlot(ControlObject *pSlot, int x, int y)
{
    MENU_DrawLoc(IMAGE, 0x29, x, y, LEFT, 1);
    if (pSlot == TouchHandle_GetMoveOnControl())
        MENU_DrawLoc(IMAGE, 0x29, x, y, LEFT, 1);
    ControlItem_Draw(pSlot);
}

/* 0x1598b8 size 660 */
void UIEquip_DrawEquip(void)
{
    UIRECT      rect;
    ControlObject *pCursor;
    const CHAR *pChar = PARTY_GetMenuCharacter();
    char        szText[64];

    for (unsigned i = 0; i < CHAR_EQUIP_COUNT; i++) {
        ControlObject *pSlot = ControlObject_GetChild(s_pEquipGroup, i);

        rect = ControlObject_GetAbsoluteRect(pSlot);
        DrawSlot(pSlot, (int)rect.nX, (int)rect.nY);
        if (ControlItem_GetItem(pSlot) == NULL)
            MENU_DrawLoc(IMGSYS_UI_005, s_aEquipSlot[i].nLoc, (int)rect.nX + 0xd,
                         (int)rect.nY + 0xd, LEFT, 1);
    }
    if (ControlObject_GetCursor(s_pMain) == s_pEquipGroup &&
        (pCursor = ControlObject_GetCursor(s_pEquipGroup)) != NULL) {
        rect = ControlObject_GetAbsoluteRect(pCursor);
        MENU_DrawLoc(IMAGE, 0x27, (int)rect.nX - 5, (int)rect.nY - 5, LEFT, 2);
    }
    rect = ControlObject_GetAbsoluteRect(s_pEquipGroup);
    UI_DrawTextBackground((int)rect.nX + 0x2e, (int)rect.nY + 0x170, 0x143);
    snprintf(szText, sizeof szText, "Lv. %d %s", pChar->nLevel, /* 0x159b4c size 164 */
             MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText));
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    GRPX_DrawStringWithFont(szText, (int)(rect.nX + rect.nW / 2), (int)rect.nY + 0x177,
                            GRPX_ALIGN_CENTER, 0);
}

/* 0x159bf0 size 260 */
void UIEquip_DrawInvenBackground(void)
{
    UIRECT rect;

    for (int i = INVEN_BAG_COUNT - 1; i >= 0; i--) {
        rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pBagGroup, (unsigned)i));
        MENU_DrawLoc(IMAGE, 0x14, (int)rect.nX - 5, (int)rect.nY - 0xc, LEFT, 1);
    }
    rect = ControlObject_GetAbsoluteRect(s_pInvenGroup);
    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    UI_DrawTextBackground((int)rect.nX + 0x22, (int)rect.nY + 0x170, 0x143);
    MONEY_DrawWithUnit(INVEN_GetMoney(), (int)rect.nX + 0x22, (int)rect.nY + 0x16d);
}

/* Name invented: is the group the cursor's? Then its chosen control */
static ControlObject *GetInvenCursor(ControlObject *pGroup)
{
    if (ControlObject_GetCursor(s_pMain) != s_pInvenGroup ||
        ControlObject_GetCursor(s_pInvenGroup) != pGroup)
        return NULL;
    return ControlObject_GetCursor(pGroup);
}

/* 0x159cf4 size 708. ITEM_DrawPorting sets t_inappitemcheck when it draws the
 * item the tutorial points at. */
void UIEquip_DrawInvenItem(void)
{
    int            nSize = INVEN_GetBagSize(INVEN_nBagSlotSelected);
    ControlObject *pCursor;

    t_inappitemcheck = 0;
    for (int i = 0; i < nSize; i++) {
        ControlObject *pSlot = ControlObject_GetChild(s_pItemGroup, (unsigned)i);
        UIRECT         rect = ControlObject_GetAbsoluteRect(pSlot);

        DrawSlot(pSlot, (int)rect.nX, (int)rect.nY);
    }
    pCursor = GetInvenCursor(s_pItemGroup);
    if (pCursor != NULL) {
        UIRECT rect = ControlObject_GetAbsoluteRect(pCursor);

        /* 0x229f88 size 84: TCompareCoordinate, within 5 pixels */
        if (t_inappitemcheck && tutorialstate == 0xc && rect.nX - 5 <= tutorial_tempX &&
            tutorial_tempX <= rect.nX + 5 && rect.nY - 5 <= tutorial_tempY &&
            tutorial_tempY <= rect.nY + 5) {
            tutorialstate = Tutorialgetstate();
            t_inappitemsaveinfo = 1;
        }
        MENU_DrawLoc(IMAGE, 0x27, (int)rect.nX - 5, (int)rect.nY - 5, LEFT, 2);
    }
    if (tutorialdraw && tutorialstate == 0xc && t_inappitemcheck && g_nGlobalFrame % 10 < 4)
        MENU_DrawLoc(IMAGE, 0x27, (int)tutorial_tempX - 5, (int)tutorial_tempY - 5, LEFT, 2);
}

/* 0x159fb8 size 792 */
void UIEquip_DrawInvenBag(void)
{
    for (int i = 0; i < INVEN_BAG_COUNT; i++) {
        UIRECT rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pBagGroup, (unsigned)i));
        int    x = (int)rect.nX, y = (int)rect.nY;
        int    nIcon = i == QUEST_BAG ? 10 : 6;
        ControlObject *pCursor;

        if (i != 0 && i != QUEST_BAG && INVEN_GetBagSize(i) <= 0) {
            GAMEMENU_DrawAlpha(IMAGE, 9, x + 5, y + 5, LEFT, 1, 40); /* no bag */
            continue;
        }
        if (i == INVEN_nBagSlotSelected) {
            MENU_DrawLoc(IMAGE, 0x13, x - 5, y - 0xc, LEFT, 1);
            if (i == 0)
                MENU_DrawLoc(IMAGE, 0x15, x - 0x13, y - 0xc, LEFT, 1);
            else if (i == QUEST_BAG)
                MENU_DrawLoc(IMAGE, 0x1f, x - 0x13, y + 0x26, LEFT, 1);
            MENU_DrawLoc(IMAGE, nIcon, x + 5, y + 5, LEFT, 1);
        } else {
            GAMEMENU_DrawAlpha(IMAGE, nIcon, x + 5, y + 5, LEFT, 1, 40);
        }
        if (KEY_usingInputCategory == 0 && (pCursor = GetInvenCursor(s_pBagGroup)) != NULL) {
            rect = ControlObject_GetAbsoluteRect(pCursor);
            MENU_DrawLoc(IMAGE, 0x27, (int)rect.nX - 0xc, (int)rect.nY - 0xc, LEFT, 2);
        }
    }
}

/* 0x15a2d0 size 600 */
void UIEquip_DrawMovingItem(void)
{
    ControlObject *pOn = TouchHandle_GetMoveOnControl();
    ControlObject *pMoving = TouchHandle_GetMovingControl();
    UIRECT         rect;

    if (pOn != NULL) {
        rect = ControlObject_GetAbsoluteRect(pOn);
        if (pOn == s_pCharacter)
            MENU_DrawLoc(IMGSYS_UI_005, 0x19, (int)(rect.nX + rect.nW / 2),
                         (int)(rect.nY + rect.nH / 2), GRPX_ALIGN_CENTER, 1);
        else if (ControlObject_GetParent(pOn) == s_pBagGroup)
            MENU_DrawLoc(IMAGE, 9, (int)rect.nX + 5, (int)rect.nY + 5, LEFT, 1);
    }
    if (KEY_usingInputCategory == 0) {
        int bCharacter = s_Graph.pCurrent == &s_aNode[NODE_CHARACTER];

        if (s_pMoving != NULL) {
            if (pMoving != NULL) {
                rect = ControlObject_GetAbsoluteRect(pMoving);
                ControlItem_DrawMovingItem(s_pMoving, (int)rect.nX, (int)rect.nY);
            } else if (bCharacter) {
                rect = ControlObject_GetAbsoluteRect(s_pCharacter);
                ControlItem_DrawMovingItem(s_pMoving, (int)rect.nX + 0x28, (int)rect.nY + 0x30);
            }
        }
        if (bCharacter) {
            rect = ControlObject_GetAbsoluteRect(s_pCharacter);
            MENU_DrawLoc(IMGSYS_UI_005, 0x19, (int)(rect.nX + rect.nW / 2),
                         (int)(rect.nY + rect.nH / 2), GRPX_ALIGN_CENTER, 1);
        }
    } else if (pMoving != NULL && TouchHandle_IsControlEventMove(pMoving) &&
               ControlItem_GetMoving(pMoving)) {
        const TOUCHPOINT *pOffset = TouchHandle_GetControlOffset();
        UIPOINT point = ControlObject_GetRelativePointFromXY(pMoving, pOffset->nX, pOffset->nY);

        ControlItem_DrawMovingItem(pMoving, (int)point.nX, (int)point.nY);
    }
}

/* 0x15940c size 244 */
void UIEquip_Draw(void)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pMain);

    GAMEMENU_DrawOtherPartyButtons(s_apParty);
    UIEquip_DrawEquipBackground((int)rect.nX + 0x55, (int)rect.nY, 0x199, (int)rect.nH, 1);
    ControlButton_Draw(s_apParty[PARTY_nMenuIndex]);
    UIEquip_DrawEquip();
    UIEquip_DrawInvenBackground();
    UIEquip_DrawInvenItem();
    UIEquip_DrawInvenBag();
    UIEquip_DrawMovingItem();
}

/* 0x2021f8 size 600: the character stands in the middle of the equipment, drawn
 * by the software renderer below the frame */
static void Scene_Draw_POPUP_SC_EQUIP(void)
{
    CHAR  *pChar = PARTY_GetMenuCharacter();
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pMain);

    GAMEMENU_DrawBackground();
    if (WARDROBEMENU_IsOpen()) { /* PORT */
        WARDROBEMENU_Draw();
        return;
    }
    GRP_AddAlpha(60);
    GRP_nColor = 0;
    GRP_FillRect(SGL_UiToWorldPosX((int)rect.nX + 0xd6), SGL_UiToWorldPosY((int)rect.nY + 0x6e),
                 SGL_UiToWorldSizeX(0x9d), SGL_UiToWorldSizeY(0x9d));
    GRP_RemoveFilter();
    if (pChar->nState == CHAR_STATE_DEAD) {
        GRP_AddColorTone(0, 0);
        GRP_AddAlpha(80);
    }
    CHAR_DrawDefault(pChar, SGL_UiToWorldPosX((int)rect.nX + 0x124),
                     SGL_UiToWorldPosY((int)rect.nY + 0xdc));
    if (pChar->nState == CHAR_STATE_DEAD) {
        GRP_RemoveColorTone();
        GRP_RemoveFilter();
    }
    GRPX_Start();
    GAMEMENU_DrawTabs(s_pBack, s_pMenuGroup);
    UIEquip_Draw();
    ControlButton_Draw(s_pSort);    /* PORT */
    ControlButton_Draw(s_pSortBag); /* PORT */
    ControlButton_Draw(s_pLook); /* PORT */
    UIDesc_Draw();
    UIRollDice_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && (tutorialstate == 0xc || tutorialstate == 9))
        TutorialMenuDescription();
    GRPX_End();
}

/* ---- the scene -------------------------------------------------------------------------------------------------- */

/* 0x201eb0 size 128 */
int64_t Equip_ButtonBackExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    if (tutorialstate == 8 || tutorialstate == 9) {
        t_levelupsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    } else if (tutorialstate == 0xc) {
        t_inappitemsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    }
    return CONTROL_HANDLED;
}

/* 0x201db4 size 252 */
void Scene_Init_POPUP_SC_EQUIP(void)
{
    ControlObject *pMain;

    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, Equip_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    s_pRollDice = UIRollDice_CreateBaseControl(s_pBase);
    s_pSub = UIGameMenu_CreateSubControl(s_pBase);
    UIEquip_SetSceneSubControl(s_pSub);
    UIDesc_CreateControl(s_pSub, UIDESC_ITEM);
    pMain = UIGameMenu_CreateMainControl(s_pBase);
    UIEquip_CreatePartyControl(pMain);
    UIEquip_CreateEquipControl(pMain);
    UIEquip_CreateInvenControl(pMain);
    UIEquip_CreateSortControl(s_pBase, pMain); /* PORT */
    UIEquip_CreateLookControl(s_pBase, pMain); /* PORT */
    WARDROBEMENU_Create();                     /* PORT */
    UIEquip_SetBaseControl(s_pBase);
    UIEquip_SetRollDiceControl(s_pRollDice);
    UIEquip_Enter();
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, GAMEMENU_EQUIP);
    if (tutorialstate == 0xb)
        tutorialstate = 0xc;
}

/* 0x201f30 size 32 */
void Scene_Process_POPUP_SC_EQUIP(void)
{
    UIEquip_Process();
    UIDesc_Process();
    Scene_Draw_POPUP_SC_EQUIP();
}

/* 0x201f50 size 72: the bar shows the steered member again */
void Scene_Terminate_POPUP_SC_EQUIP(void)
{
    UIEquip_Terminate();
    WARDROBEMENU_Destroy(); /* PORT */
    TouchHandle_DeleteControl(s_pBase);
    PLAYER_MakeShortcut(PLAYER_pActivePlayer);
    PLAYER_nShortcutIndex = (uint8_t)UIGameMenu_GetGamePlayShortcutIndex();
}

/* 0x202450 size 28 */
void Scene_Resume_POPUP_SC_EQUIP(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x202094 size 128 */
static void Scene_Event_KeyPress_POPUP_SC_EQUIP(void)
{
    if (!KEY_bPressed)
        return;
    if (!UIRollDice_IsOn() && (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB) ||
                               KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB))) {
        UIEquip_ResetSettingWhenUsingKey();
        GAMEMENU_PressTabKeys();
    }
    UIEquip_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x202114 size 228 */
static void Scene_Event_KeyRelease_POPUP_SC_EQUIP(void)
{
    if (!KEY_bReleased || GAMEMENU_ReleaseTabKeys())
        return;
    if (!UIRollDice_IsOn() && !UIDesc_IsOn() && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        Equip_ButtonBackExe(NULL);
    if (KEY_nCode == SORT_KEY && s_pMoving == NULL) /* PORT */
        UIEquip_ButtonSortExe(NULL);
    if (KEY_nCode == SORT_BAG_KEY && s_pMoving == NULL) /* PORT */
        UIEquip_ButtonSortBagExe(NULL);
    if (KEY_nCode == LOOK_KEY && s_pMoving == NULL) /* PORT */
        UIEquip_ButtonLookExe(NULL);
    UIEquip_ReleaseButtonEvent();
    KEY_bPressed = 0;
}

/* 0x201f98 size 252 */
int64_t Scene_Event_POPUP_SC_EQUIP(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    int bTouch = nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE;

    (void)nParam2;
    if (WARDROBEMENU_IsOpen()) { /* PORT */
        WARDROBEMENU_Event(nType, nParam);
        return 0;
    }
    if (UIRollDice_IsOn() && (KEY_usingInputCategory != 0 || bTouch))
        TouchHandle_Event(s_pRollDice, nType, (const void *)nParam, NULL);
    else if (bTouch)
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_EQUIP();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_EQUIP();
    return 0;
}
