/* patchnotes.h - PORT: the window with the patch notes. Opened from the settings, whose scene
 * draws what is behind it: with the notes of this version and the ones before (patch-notes.txt),
 * or, on Android, with those of a newer version and a button to install it. Nothing of it is in
 * the original. */
#ifndef INOTIA_GAME_MENU_PATCHNOTES_H
#define INOTIA_GAME_MENU_PATCHNOTES_H

#include <stdint.h>

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

void PATCHNOTES_Create(void); /* by the scene, closed */
void PATCHNOTES_Destroy(void);
void PATCHNOTES_Open(void);   /* the notes that came with the game */
const char *PATCHNOTES_GetVersion(void); /* of the game: "1.27" */
/* Opens by itself when plat_take_update_offer has something */
void PATCHNOTES_Process(void);
int  PATCHNOTES_IsOpen(void);
int  PATCHNOTES_IsOffer(void); /* open, and with a version to install */
void PATCHNOTES_Draw(void);    /* between GRPX_Start and GRPX_End */
void PATCHNOTES_Event(int64_t nType, intptr_t nParam); /* gets all events while open */

/* The buttons, for the tests */
int64_t PATCHNOTES_ButtonCloseExe(ControlObject *pControl);
int64_t PATCHNOTES_ButtonUpdateExe(ControlObject *pControl);

#ifdef __cplusplus
}
#endif
#endif
