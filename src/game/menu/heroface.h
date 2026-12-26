/* heroface.h - PORT: the head of the hero as the player made it, as the hero's portrait. It has
 * no helmet, so it stays the same whatever the hero wears. */
#ifndef INOTIA_GAME_MENU_HEROFACE_H
#define INOTIA_GAME_MENU_HEROFACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

/* Within GRPX_Start and GRPX_End, a square with nSize of a side; bRound: only the circle in it; bGrey:
 * for the dead; nAlpha as in GRPX_DrawPart. pStyle: HEROLOOK.aStyle, or NULL: that of the running game.
 * 0: there is no picture (the sprites are not loaded), and nothing was drawn. */
int HEROFACE_Draw(const struct CHAR *pHero, const uint8_t *pStyle, int x, int y, int nSize, int bRound, int bGrey,
                  int nAlpha);

#ifdef __cplusplus
}
#endif
#endif
