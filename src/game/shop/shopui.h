/* shopui.h - what the screens of this directory have in common. The original has
 * a copy of each of these in every screen (UIStore_OnEnterNode, UIMix_OnEnterNode,
 * UIMerc_..., UIHelp_..., UIInputItemCount_...); the names here are invented. */
#ifndef INOTIA_GAME_SHOP_SHOPUI_H
#define INOTIA_GAME_SHOP_SHOPUI_H

#include "game/draw/imgsys.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/ui/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* KEYSET_nData rows of the shop screens (names invented) */
    KEYSET_DESC_DOWN  = 12,
    KEYSET_DESC_UP    = 13 /* gamemenu.h has more */
};

/* The pictures most of the frames come from */
#define IMAGE_FRAME  IMGSYS_UI_003 /* 0xf */
#define IMAGE_WINDOW IMGSYS_UI_007 /* 0x13 */
#define IMAGE_LIST   IMGSYS_UI_008 /* 0x14 */

/* ---- arrow keys ------------------------------------------------------------- */
void SHOPUI_OnEnterNode(UI_BUTTON_NODE *pNode); /* makes it the cursor of its group */
void SHOPUI_OnExitNode(UI_BUTTON_NODE *pNode);
void SHOPUI_AdjustScrollPosition(ControlObject *pScroll, const ControlObject *pControl);
void SHOPUI_SetScrollPosition(ControlObject *pScroll, int64_t nPos);
/* A press and a release of the selected button at once */
void SHOPUI_ClickSelected(const UI_BUTTON_GRAPH *pGraph);
/* PORT: new, for stacks up to ITEM_STACK_MAX. Called every frame with the arrows beside a count:
 * the new count, which runs faster and faster as long as one of them is held down. */
int64_t SHOPUI_HoldCount(const ControlObject *pDown, const ControlObject *pUp, int64_t nCount, int64_t nMax);
int SHOPUI_WasHeld(void); /* the arrow that is let go has been held: no further step */

/* ---- drawing ------------------------------------------------------------------ */
void SHOPUI_DrawBackground(void); /* the darkened game, from the saved screen when it can */
void SHOPUI_SetTextColor(void);   /* the beige of titles and values */
void SHOPUI_DrawItemCursor(const ControlObject *pItem);

/* ---- the inventory on the right: a bag of 4 x 4 items and the bags beside it --- */
typedef struct INVENPANEL {
    ControlObject *pRoot; /* the screen; its cursor tells which side is in use */
    ControlObject *pGroup;
    ControlObject *pItemGroup;
    ControlObject *pBagGroup;
    UI_BUTTON_NODE aItem[INVEN_SLOT_COUNT];
    UI_BUTTON_NODE aBag[INVEN_BAG_COUNT];
} INVENPANEL;

void INVENPANEL_Create(INVENPANEL *pPanel, ControlObject *pRoot, CONTROL_CONTROLPROC fpItem,
                       CONTROL_CONTROLPROC fpBag);
/* Items in 4 rows and columns, a step of 0x53 apart; pNode[16] gets the controls */
ControlObject *SHOPUI_CreateItem(ControlObject *pParent, int64_t x, int64_t y, CONTROL_CONTROLPROC fpItem);
void SHOPUI_CreateItemGrid(ControlObject *pGroup, UI_BUTTON_NODE *pNode, CONTROL_CONTROLPROC fpItem);
void INVENPANEL_RefreshBags(INVENPANEL *pPanel);
void INVENPANEL_RefreshItems(INVENPANEL *pPanel); /* of the bag INVEN_nBagSlotSelected */
int64_t INVENPANEL_GetBagIndex(const INVENPANEL *pPanel, const ControlObject *pControl);
int64_t INVENPANEL_GetItemIndex(const INVENPANEL *pPanel, const ControlObject *pControl);
/* The arrows among the bags and from the last column of items to them; the items
 * are linked by the screen */
void INVENPANEL_LinkBags(INVENPANEL *pPanel);
void INVENPANEL_DrawBackground(const INVENPANEL *pPanel);
/* bCheckRoot: the item cursor shows only while pRoot's cursor is on the panel */
void INVENPANEL_DrawItems(const INVENPANEL *pPanel, int bCheckRoot);
void INVENPANEL_DrawBags(const INVENPANEL *pPanel);

#ifdef __cplusplus
}
#endif
#endif
