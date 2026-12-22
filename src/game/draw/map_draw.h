/* map_draw.h - MAP_Draw* and MAP_SetFocus: the scrolling map view.
 *
 * MAP_DrawBase paints the tiles and keeps a copy of the result, so that a
 * frame without scrolling only copies it back and a scrolled one only paints
 * the strips that came into view. MAP_DrawLayer then draws what stands on the
 * map sorted by y, and MAP_DrawTopLayer the tiles above everything. */
#ifndef INOTIA_GAME_DRAW_MAP_DRAW_H
#define INOTIA_GAME_DRAW_MAP_DRAW_H

#include "game/core/map.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MAP_nPaintType */
enum {
    MAP_PAINT_ALL    = 0, /* the saved picture is useless */
    MAP_PAINT_SAVED  = 1, /* it is up to date */
    MAP_PAINT_SCROLL = 2, /* it is off by MAP_nScrollDX, MAP_nScrollDY */
    MAP_PAINT_NONE   = 3  /* a map is being loaded */
};

/* Map pixels to display pixels. The original computes the cell and the pixel
 * within it separately: BX + (x & 15) + ((x - BTX * 16) & ~15). */
#define MAP_SCREEN_X(x) (MAP_nDisplayBX + (x) - MAP_nDisplayBTX * 16)
#define MAP_SCREEN_Y(y) (MAP_nDisplayBY + (y) - MAP_nDisplayBTY * 16)

void MAP_DrawBase(void);
void MAP_DrawScroll(int dx, int dy);
/* Cells nBTX..nETX, nBTY..nETY; the first is at display position (x, y). */
void MAP_DrawPartial(int x, int y, int nBTX, int nBTY, int nETX, int nETY);
void MAP_DrawLayer(void);
void MAP_DrawTopLayer(void);
void MAP_SetFocus(int x, int y);

#ifdef __cplusplus
}
#endif
#endif
