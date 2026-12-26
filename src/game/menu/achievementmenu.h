/* achievementmenu.h - PORT: the screen with the achievements, opened from the title
 * (POPUP_SC_ACHIEVEMENTS), and the notice of a new one in play. Not in the original. */
#ifndef INOTIA_GAME_MENU_ACHIEVEMENTMENU_H
#define INOTIA_GAME_MENU_ACHIEVEMENTMENU_H

#ifdef __cplusplus
extern "C" {
#endif

/* A star on a dark disc with a golden ring, as large as the gear */
void ACHIEVEMENTMENU_DrawEmblem(int nMidX, int nMidY);

/* Once in each frame of the game, between GRPX_Start and GRPX_End */
void ACHIEVEMENTMENU_DrawNotice(void);
int  ACHIEVEMENTMENU_IsNoticeShown(void);

#ifdef __cplusplus
}
#endif
#endif
