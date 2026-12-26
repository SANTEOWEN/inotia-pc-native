/* selectmode.h - PORT: the choice between Normal and Master Mode for a new game, over the
 * scene that chooses the class. Nothing of it is in the original; mastermode.h has the rules. */
#ifndef INOTIA_GAME_MENU_SELECTMODE_H
#define INOTIA_GAME_MENU_SELECTMODE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern uint8_t MAINMENU_bMasterMode; /* what the next new game will be */

void SELECTMODE_Create(void (*pfnStart)(void)); /* closed; pfnStart: the choice is made */
void SELECTMODE_Destroy(void);
void SELECTMODE_Open(void);
int  SELECTMODE_IsOpen(void);
void SELECTMODE_Draw(void); /* between GRPX_Start and GRPX_End */
void SELECTMODE_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

/* Also for the other steps before a new game */
void SELECTMODE_FillCard(int x, int y, int w, int h, const uint8_t *aTop, const uint8_t *aBottom, int nAlpha);
void SELECTMODE_DrawText(const char *szText, int x, int y, int nAlign, int nFont, unsigned nColor); /* RGB */

#ifdef __cplusplus
}
#endif
#endif
