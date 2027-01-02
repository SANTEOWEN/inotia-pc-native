/* lifebarart.h - PORT: the pictures of the life and mana bars, drawn with Codixel; made by
 * tools/lifebar/draw-lifebar.js. _FRAME: the empty bar with its ends; _FILL: what fills it, at _X and _Y of
 * the frame; HEART: the jewel of the life bar, lit, at its place in that frame. */
#ifndef INOTIA_GAME_HUD_LIFEBARART_H
#define INOTIA_GAME_HUD_LIFEBARART_H

#ifdef __cplusplus
extern "C" {
#endif

#define LIFEBARART_COLORS 40

#define LIFEBARART_FOE_FRAME_W 116
#define LIFEBARART_FOE_FRAME_H 21
#define LIFEBARART_FOE_FILL_W 90
#define LIFEBARART_FOE_FILL_H 9
#define LIFEBARART_LIFE_FRAME_W 106
#define LIFEBARART_LIFE_FRAME_H 21
#define LIFEBARART_LIFE_FILL_W 80
#define LIFEBARART_LIFE_FILL_H 9
#define LIFEBARART_MANA_FRAME_W 80
#define LIFEBARART_MANA_FRAME_H 21
#define LIFEBARART_MANA_FILL_W 54
#define LIFEBARART_MANA_FILL_H 7
#define LIFEBARART_HEART_W 11
#define LIFEBARART_HEART_H 11
#define LIFEBARART_FOE_X 15
#define LIFEBARART_FOE_Y 6
#define LIFEBARART_LIFE_X 11
#define LIFEBARART_LIFE_Y 6
#define LIFEBARART_MANA_X 11
#define LIFEBARART_MANA_Y 7
#define LIFEBARART_HEART_X 92
#define LIFEBARART_HEART_Y 5

extern const unsigned    LIFEBARART_aColor[LIFEBARART_COLORS]; /* 0xRRGGBB */
extern const char *const LIFEBARART_apFoeFrame[LIFEBARART_FOE_FRAME_H];
extern const char *const LIFEBARART_apFoeFill[LIFEBARART_FOE_FILL_H];
extern const char *const LIFEBARART_apLifeFrame[LIFEBARART_LIFE_FRAME_H];
extern const char *const LIFEBARART_apLifeFill[LIFEBARART_LIFE_FILL_H];
extern const char *const LIFEBARART_apManaFrame[LIFEBARART_MANA_FRAME_H];
extern const char *const LIFEBARART_apManaFill[LIFEBARART_MANA_FILL_H];
extern const char *const LIFEBARART_apHeart[LIFEBARART_HEART_H];

#ifdef __cplusplus
}
#endif
#endif
