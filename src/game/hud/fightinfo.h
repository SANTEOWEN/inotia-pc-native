/* fightinfo.h - PORT: life bars with numbers over the enemies, and the experience
 * that rises from a killed one. Not in the original, which has a bar of 16x2 pixels
 * over the target only; all names invented. */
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
/* A bar with "450/450" in it; wider than nMinWidth if the numbers need it */
void FIGHTINFO_DrawLifeBar(int64_t nLife, int64_t nMax, int nCenterX, int y, int nMinWidth);

#ifdef __cplusplus
}
#endif
#endif
