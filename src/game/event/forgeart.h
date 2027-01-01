/* forgeart.h - PORT: the forge in the window for armour and the sparks in it, drawn with Codixel. */
#ifndef INOTIA_GAME_EVENT_FORGEART_H
#define INOTIA_GAME_EVENT_FORGEART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FORGEART_W      280
#define FORGEART_H      160
#define FORGEART_COLORS 88

/* The room, and below it the flames for the mouth of the furnace and the flash of a blow */
#define FORGEART_ROOM_H  124
#define FORGEART_FLAME   30
#define FORGEART_FLAME_X(nFrame) (32 * (nFrame))
#define FORGEART_FLAME_Y 126
#define FORGEART_FLAMES  4
#define FORGEART_FLASH_W 48
#define FORGEART_FLASH_H 34
#define FORGEART_FLASH_X(nFrame) (130 + 50 * (nFrame))
#define FORGEART_FLASH_Y 125
#define FORGEART_FLASHES 3

extern const uint8_t FORGEART_aColor[FORGEART_COLORS][3];
/* A letter for each pixel; its place in szKey is the colour, the first one is clear */
extern const char FORGEART_szKey[];
extern const char FORGEART_aPixel[FORGEART_H][FORGEART_W + 1];

#ifdef __cplusplus
}
#endif
#endif
