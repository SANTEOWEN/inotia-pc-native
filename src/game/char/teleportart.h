/* teleportart.h - PORT: the pictures of the teleport circle, painted by the program. */
#ifndef INOTIA_GAME_CHAR_TELEPORTART_H
#define INOTIA_GAME_CHAR_TELEPORTART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TELEPORTART_W     104
#define TELEPORTART_H     124
#define TELEPORTART_MID_X 52 /* the point under the feet */
#define TELEPORTART_MID_Y 90

/* The frames one after the other: the circle appears, turns once around, and the light takes the hero */
#define TELEPORTART_OPEN 10
#define TELEPORTART_LOOP 24
#define TELEPORTART_END  12
#define TELEPORTART_FRAMES (TELEPORTART_OPEN + TELEPORTART_LOOP + TELEPORTART_END)

enum { TELEPORTART_BLUE, TELEPORTART_YELLOW, TELEPORTART_COLOR_COUNT };

#define TELEPORTART_STEPS 8
/* How bright a pixel is, 0..TELEPORTART_STEPS - 1. 0: nothing is there */
typedef uint8_t TELEPORTPICTURE[TELEPORTART_H][TELEPORTART_W];

/* What is on the ground and behind the hero, or what is in front. Painted when it is first asked for */
const TELEPORTPICTURE *TELEPORTART_Get(int nFrame, int bFront);
/* The colour of a step, RGBA */
const uint8_t *TELEPORTART_GetColor(int nColor, int nStep);

#ifdef __cplusplus
}
#endif
#endif
