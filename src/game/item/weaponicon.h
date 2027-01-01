/* weaponicon.h - PORT: the icon of a weapon with an element burns like the weapon in the hand
 * (char/weaponfx.h). All names are invented. */
#ifndef INOTIA_GAME_ITEM_WEAPONICON_H
#define INOTIA_GAME_ITEM_WEAPONICON_H

#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

/* In place of the usual icon of 64 x 64, whose left upper corner is x, y. nEffect: WEAPONFX_*. 0: it has none */
int WEAPONICON_Draw(const ITEMDATABASE_Record *pData, int nEffect, int x, int y, int nAlpha);

#ifdef __cplusplus
}
#endif
#endif
