/* wardrobemenu.h - PORT: opened from the equipment: which helmet, armor and cloak the hero is seen
 * with, whatever is worn (herolook.h). The hero stands in a row with himself in all the pieces that
 * were ever found. Nothing of it is in the original. */
#ifndef INOTIA_GAME_MENU_WARDROBEMENU_H
#define INOTIA_GAME_MENU_WARDROBEMENU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

void WARDROBEMENU_Create(void); /* by the scene, closed */
void WARDROBEMENU_Destroy(void);
void WARDROBEMENU_Open(const struct CHAR *pChar); /* "Done" changes the hero, going back does not */
int  WARDROBEMENU_IsOpen(void);
void WARDROBEMENU_Draw(void); /* everything, outside of GRPX_Start and GRPX_End */
void WARDROBEMENU_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

#ifdef __cplusplus
}
#endif
#endif
