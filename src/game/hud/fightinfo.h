/* fightinfo.h - PORT: the life bar with numbers of the target, at the top of the
 * screen, and the experience that rises from a killed enemy. Not in the original,
 * which has also a bar of 16x2 pixels over the target; all names invented. */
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
#define FIGHTINFO_BAR_HEIGHT 22
/* A round bar with "450/450" in it */
void FIGHTINFO_DrawLifeBar(int64_t nLife, int64_t nMax, int nCenterX, int y, int nWidth);
/* White with a dark edge, around the middle */
void FIGHTINFO_DrawNumbers(const char *szText, int nMidX, int nMidY);
void FIGHTINFO_DrawNote(const char *szText, int nCenterX, int y); /* a line below the bar */

#ifdef __cplusplus
}
#endif
#endif
