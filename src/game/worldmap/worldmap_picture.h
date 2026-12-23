/* worldmap_picture.h - PORT: the picture of the world as textures.
 *
 * The original draws the 94 sprites of i_worldmap.dat into the software frame
 * buffer, through a window of 220 x 198 pixels. That buffer is 320 pixels high and
 * the picture 385, so the whole of it can only be shown as a texture. */
#ifndef INOTIA_GAME_WORLDMAP_WORLDMAP_PICTURE_H
#define INOTIA_GAME_WORLDMAP_WORLDMAP_PICTURE_H

#include <stdint.h>

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Places are pixels of the picture, from its upper left corner. */
int  WORLDMAPPICTURE_Create(const SPR *pSprite, int nCount); /* 0: no memory or empty */
void WORLDMAPPICTURE_Destroy(void);
int  WORLDMAPPICTURE_GetWidth(void);
int  WORLDMAPPICTURE_GetHeight(void);
/* RGBA, WORLDMAPPICTURE_GetWidth() * 4 bytes per row */
const uint8_t *WORLDMAPPICTURE_GetPixels(void);
/* The middle of a sprite; 0 when there is none */
int  WORLDMAPPICTURE_GetCenter(int nSprite, int *pnX, int *pnY);
/* Whether the sprite covers (x, y) */
int  WORLDMAPPICTURE_HasPixel(int nSprite, int x, int y);

/* Drawing with GRPX, between GRPX_Start and GRPX_End; nScale in percent */
void WORLDMAPPICTURE_Draw(int x, int y, int nScale);
/* One sprite as light over the picture; nStrength in percent */
void WORLDMAPPICTURE_DrawGlow(int nSprite, int x, int y, int nScale, int nStrength);

#ifdef __cplusplus
}
#endif
#endif
