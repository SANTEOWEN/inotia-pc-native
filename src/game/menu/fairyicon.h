/* fairyicon.h - PORT: the fairies (fairy.h) as pictures in menus. */
#ifndef INOTIA_GAME_MENU_FAIRYICON_H
#define INOTIA_GAME_MENU_FAIRYICON_H

#ifdef __cplusplus
extern "C" {
#endif

/* Within GRPX_Start and GRPX_End. The middle, and the side of the square around it in UI units;
 * nAlpha: transparency in percent. The wings beat. */
void FAIRYICON_Draw(int nFairy, int nMidX, int nMidY, int nSize, int nAlpha);

#ifdef __cplusplus
}
#endif
#endif
