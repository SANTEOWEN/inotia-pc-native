/* title_draw.h - the pieces of the title screen (STATE_DrawTitle). */
#ifndef INOTIA_GAME_DRAW_TITLE_DRAW_H
#define INOTIA_GAME_DRAW_TITLE_DRAW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 0x3061f0: frames since the title was entered. STATE_EnterTitle clears it
 * and STATE_DrawTitle counts it up before drawing; DrawClouds_Title resets
 * the clouds while it is 0. Name invented. */
extern int TITLE_nFrame;

void DrawBackground_Title(void);
void DrawVerNumber_Title(intptr_t nNumber, int x, int y);
void DrawClouds_Title(void);
void DrawTitle_Title(void);

#ifdef __cplusplus
}
#endif
#endif
