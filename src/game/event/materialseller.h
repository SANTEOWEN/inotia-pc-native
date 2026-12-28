/* materialseller.h - PORT: a dealer that the original does not have. The Materials Dealer stands beside the
 * merchandise dealers and sells what the Fusion Machine needs: materials, the smallest jewel, and the
 * recipes that quests give. The rows for the NPC come behind those of the tables. All names are
 * invented.
 *
 * Nothing of this is in the save file: the dealer comes with the map. */
#ifndef INOTIA_GAME_EVENT_MATERIALSELLER_H
#define INOTIA_GAME_EVENT_MATERIALSELLER_H

#include <stdint.h>

#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Once the tables are loaded */
void MATERIALSELLER_Create(void);
void MATERIALSELLER_Destroy(void); /* the tables as they were */
int  MATERIALSELLER_GetID(void);   /* the row in NPCINFOBASE, -1 without MATERIALSELLER_Create */

/* The dealer comes to the map if a merchandise dealer is there */
void MATERIALSELLER_OnMapLoad(void);
/* Puts the goods into the list of DEALSYSTEM, without recipes that have nothing left to teach */
void MATERIALSELLER_AddGoods(void);
/* What an item in that list costs, 0 for all others: elsewhere the same material has the price of that
 * shop */
int64_t MATERIALSELLER_GetPrice(const ITEM *pItem);

#ifdef __cplusplus
}
#endif
#endif
