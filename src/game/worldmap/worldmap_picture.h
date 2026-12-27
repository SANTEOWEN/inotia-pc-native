/* worldmap_picture.h - PORT: the picture of the world, and the mark of the player on it.
 *
 * worldmap.png was drawn for this project. It takes nothing from i_worldmap.dat, the picture of
 * the original: only its places lie where the original has them. The names in it are set in the
 * font third_party/silver. */
#ifndef INOTIA_GAME_WORLDMAP_WORLDMAP_PICTURE_H
#define INOTIA_GAME_WORLDMAP_WORLDMAP_PICTURE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Places are pixels of the picture, from its upper left corner. An area is known by its
 * nSprite in the table of WORLDMAPBUILDER_Maker. */
int  WORLDMAPPICTURE_Create(void); /* 0: no memory */
void WORLDMAPPICTURE_Destroy(void);
int  WORLDMAPPICTURE_GetWidth(void);
int  WORLDMAPPICTURE_GetHeight(void);
/* RGBA, WORLDMAPPICTURE_TEXELS * WORLDMAPPICTURE_GetWidth() * 4 bytes per row */
const uint8_t *WORLDMAPPICTURE_GetPixels(void);
/* The place of an area; 0 when it has none */
int  WORLDMAPPICTURE_GetPlace(int nSprite, int *pnX, int *pnY);

/* A pixel of the picture is a square of so many texels: it stays sharp at sizes in between */
#define WORLDMAPPICTURE_TEXELS 2

/* Drawing with GRPX, between GRPX_Start and GRPX_End; nScale in percent, a multiple of
 * WORLDMAPPICTURE_TEXELS */
void WORLDMAPPICTURE_Draw(int x, int y, int nScale);
/* Light around the place of an area; nStrength in percent */
void WORLDMAPPICTURE_DrawGlow(int nSprite, int x, int y, int nScale, int nStrength);
/* The round mark of the player with its middle at (x, y); nStep counts up and makes rings
 * spread from it. */
#define WORLDMAPPICTURE_MARK_ALONE (-1) /* without a ring */
void WORLDMAPPICTURE_DrawMark(int x, int y, int nScale, int nStep);

#ifdef __cplusplus
}
#endif
#endif
