/* lifebarart.h - PORT: the pictures of the life and mana bars, drawn with Codixel
 * (tools/lifebar/draw-lifebar.js). */
#ifndef INOTIA_GAME_HUD_LIFEBARART_H
#define INOTIA_GAME_HUD_LIFEBARART_H

#ifdef __cplusplus
extern "C" {
#endif

#define LIFEBARART_COLORS 25

#define LIFEBARART_BARS_W 82 /* both frames, empty, with the heart and the star */
#define LIFEBARART_BARS_H 24
#define LIFEBARART_LIFE_W 64 /* what fills the upper one, */
#define LIFEBARART_LIFE_H 6
#define LIFEBARART_LIFE_X 3  /* and its place in it */
#define LIFEBARART_LIFE_Y 3
#define LIFEBARART_MANA_W 40
#define LIFEBARART_MANA_H 4
#define LIFEBARART_MANA_X 27
#define LIFEBARART_MANA_Y 15
#define LIFEBARART_HEART_W 15 /* the heart, lit */
#define LIFEBARART_HEART_H 13
#define LIFEBARART_HEART_X 67
#define LIFEBARART_HEART_Y 0
#define LIFEBARART_FOE_W 88 /* the frame of an enemy's, empty, with the skull */
#define LIFEBARART_FOE_H 12
#define LIFEBARART_WOUND_W 64 /* what fills it, repeated */
#define LIFEBARART_WOUND_H 4
#define LIFEBARART_WOUND_X 13
#define LIFEBARART_WOUND_Y 4
#define LIFEBARART_WOUND_ALL 72

extern const unsigned    LIFEBARART_aColor[LIFEBARART_COLORS]; /* 0xRRGGBB */
extern const char *const LIFEBARART_apBars[LIFEBARART_BARS_H];
extern const char *const LIFEBARART_apLife[LIFEBARART_LIFE_H];
extern const char *const LIFEBARART_apMana[LIFEBARART_MANA_H];
extern const char *const LIFEBARART_apHeart[LIFEBARART_HEART_H];
extern const char *const LIFEBARART_apFoe[LIFEBARART_FOE_H];
extern const char *const LIFEBARART_apWound[LIFEBARART_WOUND_H];

#ifdef __cplusplus
}
#endif
#endif
