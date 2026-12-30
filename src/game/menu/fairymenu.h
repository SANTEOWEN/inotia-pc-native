/* fairymenu.h - PORT: the screen with the fairies (POPUP_SC_FAIRIES), opened from the last tab of
 * the menu: who is there, how to get the others, which one is out, whether they collect things and
 * which potion they give. Not in the original. */
#ifndef INOTIA_GAME_MENU_FAIRYMENU_H
#define INOTIA_GAME_MENU_FAIRYMENU_H

#include <stdint.h>

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The card of a fairy: calls it, or sends it away when it is out */
int64_t FAIRYMENU_ButtonCardExe(ControlObject *pControl);
int64_t FAIRYMENU_ButtonLootExe(ControlObject *pControl);
int64_t FAIRYMENU_ButtonPotionExe(ControlObject *pControl); /* the potion before or the next one */

#ifdef __cplusplus
}
#endif
#endif
