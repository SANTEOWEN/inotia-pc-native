/* herolookmenu.h - PORT: the screen of a new game, between the class and the mode, where the player
 * makes the hero (herolook.h). Nothing of it is in the original. */
#ifndef INOTIA_GAME_MENU_HEROLOOKMENU_H
#define INOTIA_GAME_MENU_HEROLOOKMENU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

void HEROLOOKMENU_Create(void); /* by the scene, closed */
void HEROLOOKMENU_Destroy(void);
/* pfnDone: "Next" was pressed. Going back leaves everything as it was. */
void HEROLOOKMENU_Open(const struct CHAR *pChar, void (*pfnDone)(void));
int  HEROLOOKMENU_IsOpen(void);
void HEROLOOKMENU_Draw(void); /* everything, outside of GRPX_Start and GRPX_End */
void HEROLOOKMENU_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

#ifdef __cplusplus
}
#endif
#endif
