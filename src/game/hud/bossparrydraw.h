/* bossparrydraw.h - see bossparrydraw.c */
#ifndef INOTIA_GAME_HUD_BOSSPARRYDRAW_H
#define INOTIA_GAME_HUD_BOSSPARRYDRAW_H

#ifdef __cplusplus
extern "C" {
#endif

void BOSSPARRYPORTING_Draw(void); /* over the bosses, below the controls */
/* The button, 80 x 80 with its middle there. bSample: as in the editor of the controls */
void BOSSPARRYPORTING_DrawButton(int x, int y, int bLit, int bSample);

#ifdef __cplusplus
}
#endif
#endif
