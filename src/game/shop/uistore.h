/* uistore.h - UIStore_*: buying from an NPC and selling to them. UINpc_pGameStateNpc
 * and NPCTASKLIST_nSelectedID (NPCTASK_*) say what is for sale. */
#ifndef INOTIA_GAME_SHOP_UISTORE_H
#define INOTIA_GAME_SHOP_UISTORE_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* UIStore_ui8BuyType (names invented) */
    UISTORE_CLASSES = 0, /* weapons or armour, with a list of the item classes */
    UISTORE_LIST    = 1  /* one page of goods */
};

extern uint8_t  UIStore_ui8BuyType;
extern uint8_t  UIStore_ui8ItemClassArrayCount;
extern uint8_t *UIStore_pItemClassArray;      /* ITEMCLASSBASE rows */
extern int64_t  UIStore_ui8SelectedItemClass; /* index in it, -1 none; 8 bytes in spite of its name */

void UIStore_SetBuyType(void);
void UIStore_FreeItemClassArray(void);
void UIStore_CreateMain(ControlObject *pMain);
void UIStore_Enter(void);
void UIStore_MakeFirstSaleList(void);
void UIStore_Process(void);
void UIStore_Draw(void);
void UIStore_PressButtonEvent(void);
void UIStore_ReleaseButtonEvent(void);
void UIStore_Terminate(void);

#ifdef __cplusplus
}
#endif
#endif
