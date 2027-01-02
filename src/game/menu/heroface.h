/* heroface.h - PORT: the heads of the party as their portraits, as they are in the game, with what they wear.
 * The hero's is as the player made it, and what the wardrobe shows or hides counts. */
#ifndef INOTIA_GAME_MENU_HEROFACE_H
#define INOTIA_GAME_MENU_HEROFACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;
struct HEROLOOK;

/* Within GRPX_Start and GRPX_End, a square with nSize of a side; bRound: only the circle in it; bGrey:
 * for the dead; nAlpha as in GRPX_DrawPart. pLook: of a save slot, or NULL: that of the running game.
 * 0: there is no picture (the sprites are not loaded), and nothing was drawn. */
int HEROFACE_Draw(const struct CHAR *pHero, const struct HEROLOOK *pLook, int x, int y, int nSize, int bRound, int bGrey,
                  int nAlpha);
/* The same of anybody in the party, the hero too; 0 also for those who are not made of costume parts */
int HEROFACE_DrawMember(const struct CHAR *pChar, int x, int y, int nSize, int bRound, int bGrey, int nAlpha);

#ifdef __cplusplus
}
#endif
#endif
