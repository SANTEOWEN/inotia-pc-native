/* hud_extern.h - what the on-screen display and the game menu use whose owners
 * have no header yet. hud_fallback.c holds a stand-in for each. */
#ifndef INOTIA_GAME_HUD_EXTERN_H
#define INOTIA_GAME_HUD_EXTERN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the lessons for new players ---- */
int  TutorialDescription(void);  /* draws the text of lesson tutorialstate; 1: there is one */
void TutorialSkillButtonDraw(int x, int y);
int  Tutorialpotioncheck(void);  /* 1: a potion is on the shown shortcuts */

#ifdef __cplusplus
}
#endif
#endif
