/* fairyart.h - PORT: the pictures of the fairies, painted by the program. */
#ifndef INOTIA_GAME_CHAR_FAIRYART_H
#define INOTIA_GAME_CHAR_FAIRYART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FAIRYART_SIZE   31
#define FAIRYART_MID_X  15 /* the middle of the body */
#define FAIRYART_MID_Y  15
#define FAIRYART_FRAMES 4 /* of the wings */

typedef uint8_t FAIRYPICTURE[FAIRYART_SIZE][FAIRYART_SIZE][4]; /* RGBA */

const FAIRYPICTURE *FAIRYART_Get(int nFairy, int nFrame);

#ifdef __cplusplus
}
#endif
#endif
