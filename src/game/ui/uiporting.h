/* uiporting.h - UIPorting_*: drawing helpers added for the touch screen version
 * (GRPX pictures instead of the software renderer's sprites). */
#ifndef INOTIA_GAME_UI_UIPORTING_H
#define INOTIA_GAME_UI_UIPORTING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void UIPorting_DrawNumber(int64_t nNumber, int x, int y, int nAlign, int nFont);
void UIPorting_DrawNumberPercent(int64_t nPercent, int x, int y, int nAlign, int nFont);
void UIPorting_DrawNumberPercent2(int64_t nPermille, int x, int y, int nAlign, int nFont);
/* A speech balloon; its tail is at the bottom left (Ex: top left). */
void UIPorting_DrawBalloonRect(int x, int y, int w, int h);
void UIPorting_DrawBalloonRectEx(int x, int y, int w, int h);
/* Gauges; bRound: with round ends, else a flat strip */
void UIPorting_DrawMonHP(int x, int y, int nValue, int nMax);
void UIPorting_DrawHP(int x, int y, int nValue, int nMax, int bRound);
void UIPorting_DrawMP(int x, int y, int nValue, int nMax, int bRound);
void UIPorting_DrawExp(int x, int y, int nValue, int nMax, int bRound);

#ifdef __cplusplus
}
#endif
#endif
