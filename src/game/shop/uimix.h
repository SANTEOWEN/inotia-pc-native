/* uimix.h - UIMix_*: the item combinations of an NPC, scene MIX. A list of five
 * kinds, then the recipe on the left and the inventory on the right. */
#ifndef INOTIA_GAME_SHOP_UIMIX_H
#define INOTIA_GAME_SHOP_UIMIX_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* UIMix_GetState (names invented) */
    UIMIX_MENU = 0, /* the list of the kinds */
    UIMIX_MAIN = 1
};

enum { /* UIMix_GetType (names invented); also the row in the list */
    UIMIX_POTION = 0, /* as many as wanted at once */
    UIMIX_JEWEL  = 1, /* three jewels of the inventory, chosen one by one, become a better one */
    UIMIX_SOCKET = 2, /* a socket for a piece of equipment */
    UIMIX_CHAOS  = 3, /* a weapon or a piece of armour gets chaos values */
    UIMIX_BOOK   = 4, /* the recipes learned from scrolls */
    UIMIX_TYPE_COUNT
};

void    UIMix_SetState(int nState);
uint8_t UIMix_GetState(void);
void    UIMix_SetType(int64_t nType);
uint8_t UIMix_GetType(void);
void    UIMix_CreateMainControl(ControlObject *pBase);
void    UIMix_SetOnRecipeListControl(void);
void    UIMix_SetOffRecipeListControl(void);
int     UIMix_IsOnRecipeListControl(void);
void    UIMix_Enter(void);
void    UIMix_Exit(void);
void    UIMix_Process(void);
void    UIMix_Draw(void);
void    UIMix_Back(void); /* from the recipe to the list, from the list out */
void    UIMix_PressButtonEvent(void);
void    UIMix_ReleaseButtonEvent(void);
void    UIMix_Terminate(void);

#ifdef __cplusplus
}
#endif
#endif
