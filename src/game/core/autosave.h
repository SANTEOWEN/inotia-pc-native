/* autosave.h - PORT: the setting "Auto Save", not in the original (whose APPENV has a
 * byte for one that nothing asks for). While it is on the game is saved when the player
 * comes to another map, goes back to the main menu, or leaves the program, and the
 * buttons for saving are gone. */
#ifndef INOTIA_GAME_CORE_AUTOSAVE_H
#define INOTIA_GAME_CORE_AUTOSAVE_H

#ifdef __cplusplus
extern "C" {
#endif

int  AUTOSAVE_IsOn(void);
void AUTOSAVE_Set(int bOn);
void AUTOSAVE_Request(void); /* another map: saves as soon as the player can move there */
void AUTOSAVE_Cancel(void);  /* a game was loaded or left */
void AUTOSAVE_Process(void); /* each frame of play */
int  AUTOSAVE_SaveNow(void); /* 0: it is off, not allowed here, or failed */

#ifdef __cplusplus
}
#endif
#endif
