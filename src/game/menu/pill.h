/* pill.h - PORT: a plain button with round ends, for the windows that are not in the original. */
#ifndef INOTIA_GAME_MENU_PILL_H
#define INOTIA_GAME_MENU_PILL_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PILL_H 48 /* what is seen of it; the control may be higher */

/* bMain: the one that matters is filled, another one has only its edge */
void PILL_Draw(ControlObject *pControl, const char *szText, int bEnabled, int bMain);

#ifdef __cplusplus
}
#endif
#endif
