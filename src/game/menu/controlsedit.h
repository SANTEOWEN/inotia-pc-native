/* controlsedit.h - PORT: "Edit controls": the player moves the controls of the play screen and
 * changes their size (hud/controllayout.h). Opened from the settings and from the system tab of the
 * game's menu, whose scenes draw what is behind it. Nothing of it is in the original. */
#ifndef INOTIA_GAME_MENU_CONTROLSEDIT_H
#define INOTIA_GAME_MENU_CONTROLSEDIT_H

#include <stdint.h>

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

void CONTROLSEDIT_Create(void); /* by the scene, closed */
void CONTROLSEDIT_Destroy(void);
void CONTROLSEDIT_Open(void); /* "Done" and the back key save, "Cancel" does not */
int  CONTROLSEDIT_IsOpen(void);
void CONTROLSEDIT_Draw(void); /* between GRPX_Start and GRPX_End */
void CONTROLSEDIT_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

/* The buttons, for the tests */
int64_t CONTROLSEDIT_ButtonCancelExe(ControlObject *pControl);
int64_t CONTROLSEDIT_ButtonResetExe(ControlObject *pControl);
int64_t CONTROLSEDIT_ButtonDoneExe(ControlObject *pControl);
int64_t CONTROLSEDIT_ButtonMinusExe(ControlObject *pControl);
int64_t CONTROLSEDIT_ButtonPlusExe(ControlObject *pControl);

#ifdef __cplusplus
}
#endif
#endif
