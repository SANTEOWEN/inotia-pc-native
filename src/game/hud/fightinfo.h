/* fightinfo.h - PORT: numbers and notes on the bars (lifebar.h), and the experience that
 * rises from a killed enemy. Not in the original; all names invented. */
#ifndef INOTIA_GAME_HUD_FIGHTINFO_H
#define INOTIA_GAME_HUD_FIGHTINFO_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

void FIGHTINFO_Reset(void); /* the map changes */
void FIGHTINFO_AddExperience(CHAR *pDead, int nExperience);
void FIGHTINFO_Process(void); /* once a frame of the game */
void FIGHTINFO_Draw(void);    /* below the on-screen display */
/* White with a dark edge, around the middle */
void FIGHTINFO_DrawNumbers(const char *szText, int nMidX, int nMidY);
void FIGHTINFO_DrawNote(const char *szText, int nCenterX, int y); /* a line below the bar */
void FIGHTINFO_DrawClock(const char *szText, int nCenterX, int y, int bShort); /* larger; bShort: red */

#ifdef __cplusplus
}
#endif
#endif
