/* lifebar.h - PORT: LIFEBAR_*: life and mana of the hero in two large bars beside the portraits,
 * that of an enemy, and the small bars below the portraits in the same colors. Not part of the original. */
#ifndef INOTIA_GAME_HUD_LIFEBAR_H
#define INOTIA_GAME_HUD_LIFEBAR_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Life of an enemy; y: the upper edge of the frame */
void LIFEBAR_DrawEnemy(int64_t nLife, int64_t nMax, int nMidX, int y);
/* On the right of the upper edge of the screen, beside the first portrait */
void LIFEBAR_Draw(CHAR *pChar);
/* The middle of the free place left of the mana bar */
void LIFEBAR_GetFreePlace(int *pnX, int *pnY);
int  LIFEBAR_GetBottom(void);

typedef enum LIFEBARCOLOR { LIFEBAR_LIFE, LIFEBAR_MANA, LIFEBAR_EXPERIENCE, LIFEBAR_COLORS } LIFEBARCOLOR;

/* A small one without a frame */
void LIFEBAR_DrawSmall(LIFEBARCOLOR nColor, int64_t nValue, int64_t nMax, int x, int y, int w, int h);

/* How much of w is filled: something is seen as long as there is anything left, and it is
 * full only when nothing is missing */
int LIFEBAR_GetFill(int64_t nValue, int64_t nMax, int w);

#ifdef __cplusplus
}
#endif
#endif
