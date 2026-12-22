/* spr_draw.h - the sprite blitter: SPR_Draw*, FIG_Draw and FRAMELAYER_*.
 *
 * Everything here draws into the GRP frame buffer, relative to the display
 * area and cut to the clip rectangle. (x, y) is where the sprite's origin
 * (hot spot) lands. The current GRP colour tones are applied to the palette
 * and the current GRP filters to every pixel written. */
#ifndef INOTIA_GAME_DRAW_SPR_DRAW_H
#define INOTIA_GAME_DRAW_SPR_DRAW_H

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* nFlip bits. A mirrored sprite keeps its origin pixel at (x, y). */
#define SPR_FLIP_X 0x01
#define SPR_FLIP_Y 0x02

void SPR_Draw(const SPR *pSpr, int x, int y);
void SPR_DrawFlip(const SPR *pSpr, int x, int y, int nFlip);
void SPR_DrawRotate(const SPR *pSpr, int x, int y, int nAngle);
void SPR_DrawFlipRotate(const SPR *pSpr, int x, int y, int nFlip, int nAngle);
void SPR_DrawScale(const SPR *pSpr, int x, int y, int nScale);
void SPR_DrawEx(const SPR *pSpr, int x, int y, int nFlip, int nAngle, int nScale);
void SPR_DrawPattern(const SPR *pSpr, int x, int y, int nWidth, int nHeight);

void FIG_Draw(const SPR *pSpr, int x, int y);

void FRAMELAYER_Draw(const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y);
void FRAMELAYER_DrawEx(const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y, int bMirror);

#ifdef __cplusplus
}
#endif
#endif
