/* pill.h - PORT: parts for the windows that are not in the original, from its own pictures: the long button with round
 * ends, and the ring, the glow and the badge of a skill. */
#ifndef INOTIA_GAME_MENU_PILL_H
#define INOTIA_GAME_MENU_PILL_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The button needs this one; the window loads it */
#define PILL_IMAGE IMGSYS_UI_012
#define PILL_H     52 /* what is seen of it; the control may be higher */

/* bMain: the one that matters, another one is less bright */
void PILL_Draw(ControlObject *pControl, const char *szText, int bEnabled, int bMain);

/* The round frame of a skill, nPercent as large, and the glow around one that is chosen. What is in it is 75 wide */
void PILL_DrawRing(int nMidX, int nMidY, int nPercent, int bGlow);
/* A digit in a round badge, as the levels of the skills have it */
void PILL_DrawBadge(int nNumber, int nMidX, int nMidY);

#ifdef __cplusplus
}
#endif
#endif
