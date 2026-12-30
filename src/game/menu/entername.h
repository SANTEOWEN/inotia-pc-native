/* entername.h - PORT: the player names the hero of a new game, over the scene that chooses the
 * class, or gives the hero of the running game another name. Nothing of it is in the original; heroname.h has what becomes of the name. */
#ifndef INOTIA_GAME_MENU_ENTERNAME_H
#define INOTIA_GAME_MENU_ENTERNAME_H

#include <stdint.h>

#include "game/sys/heroname.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char MAINMENU_szHeroName[HERONAME_SIZE]; /* of the next new game, "" is the usual one */

void ENTERNAME_Create(void (*pfnDone)(void)); /* closed; pfnDone: the name is chosen */
void ENTERNAME_Destroy(void);
void ENTERNAME_Open(void);
void ENTERNAME_OpenInGame(void); /* the name now; MAINMENU_szHeroName has the new one at pfnDone */
int  ENTERNAME_IsOpen(void);
void ENTERNAME_Draw(void); /* between GRPX_Start and GRPX_End */
void ENTERNAME_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

#ifdef __cplusplus
}
#endif
#endif
