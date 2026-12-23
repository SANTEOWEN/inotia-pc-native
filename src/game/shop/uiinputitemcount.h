/* uiinputitemcount.h - UIInputItemCount_*: how many of a stack? Used by the store
 * and the equipment screen, which hang its controls into their own. */
#ifndef INOTIA_GAME_SHOP_UIINPUTITEMCOUNT_H
#define INOTIA_GAME_SHOP_UIINPUTITEMCOUNT_H

#include "game/item/item.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* UIInputItemCount_i32Type; others show the price 0 or the last one */
    UIINPUTITEMCOUNT_BUY  = 0,
    UIINPUTITEMCOUNT_SELL = 1
};

typedef void (*UIINPUTITEMCOUNT_PROC)(ITEM *pItem, int64_t nCount);

extern int64_t UIInputItemCount_i32Type; /* 8 bytes in spite of the names */
extern ITEM   *UIInputItemCount_pItem;
extern int64_t UIInputItemCount_i32InputCount;
extern int64_t UIInputItemCount_i32TotalCount;
extern int64_t UIInputItemCount_i32Price;
extern UIINPUTITEMCOUNT_PROC UIInputItemCount_fpPressOK;

ControlObject *UIInputItemCount_CreateBaseControl(ControlObject *pParent);
/* Shows it. nTotal: the largest count; after it comes 1 again */
void UIInputItemCount_Create(int64_t nType, ITEM *pItem, int64_t nCount, int64_t nTotal,
                             UIINPUTITEMCOUNT_PROC fpPressOK);
void UIInputItemCount_Free(void); /* hides it */
int  UIInputItemCount_IsOn(void);
void UIInputItemCount_SetPrice(void);
void UIInputItemCount_Draw(void);
void UIInputItemCount_PressButtonEvent(void);
void UIInputItemCount_ReleaseButtonEvent(void);
void UIInputItemCount_Terminate(void);

#ifdef __cplusplus
}
#endif
#endif
