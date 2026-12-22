/* snasys_draw.h - SNASYS_Draw*: drawing the frames, animations and manis of
 * an SNA pack. Entries (nFrame, nAnimation, nMani, nSprite, nPalette) are
 * global pack indices, loaded on first use; nKey is a position inside an
 * animation. nAlpha is an opacity in percent. */
#ifndef INOTIA_GAME_DRAW_SNASYS_DRAW_H
#define INOTIA_GAME_DRAW_SNASYS_DRAW_H

#include "game/core/snasys.h"

#ifdef __cplusplus
extern "C" {
#endif

int  SNASYS_ApplyFrameFilter(const SNAFRAMELAYER *pLayer, int nFilters);
void SNASYS_DrawFrameAsPalette(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha,
                               const SNAPAL *pPal);
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha);
void SNASYS_DrawFrameTransmit(int nPack, int nFrame, int x, int y, int16_t nRotate, int nAlpha,
                              const SNAPAL *pPal);
void SNASYS_DrawAnimationTransmit(int nPack, int nAnimation, int nKey, int x, int y, int nRotate,
                                  const SNAPAL *pPal);
void SNASYS_DrawAnimationAsPaletteID(int nPack, int nAnimation, int nKey, int x, int y,
                                     int bMirror, int nPalette);
void SNASYS_DrawAnimationAsSpriteID(int nPack, int nAnimation, int nKey, int x, int y,
                                    int nPalette, int nSprite);
void SNASYS_DrawAnimationAsSprite(int nPack, int nAnimation, int nKey, int x, int y,
                                  const SNAPAL *pPal, SPR *pSprite);
void SNASYS_DrawFrameAsSprite(int nPack, int nFrame, int x, int y, int nAlpha, const SNAPAL *pPal,
                              SPR *pSprite);
void SNASYS_DrawMani(int nPack, int nMani, int nScene, int x, int y);

#ifdef __cplusplus
}
#endif
#endif
