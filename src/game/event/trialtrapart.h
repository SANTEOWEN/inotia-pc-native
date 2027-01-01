/* trialtrapart.h - PORT: the pictures of the traps of a trial. Written by tools/elements/traps.js. */
#ifndef INOTIA_GAME_EVENT_TRIALTRAPART_H
#define INOTIA_GAME_EVENT_TRIALTRAPART_H

#include <stdint.h>

#define TRIALTRAPART_W 256
#define TRIALTRAPART_H 240

enum { TRIALTRAPART_MARK, TRIALTRAPART_SPIKE, TRIALTRAPART_JET, TRIALTRAPART_JAWS, TRIALTRAPART_BLADES, TRIALTRAPART_BALL,
       TRIALTRAPART_RAM, TRIALTRAPART_COUNT };

typedef struct TRIALTRAPART_PART {
    uint8_t  nX, nY;
    uint8_t  nW, nH;
    uint8_t  nOriginX, nOriginY;
    uint8_t  nFrames; /* beside each other */
} TRIALTRAPART_PART;

extern const TRIALTRAPART_PART TRIALTRAPART_aPart[TRIALTRAPART_COUNT];
/* 'a' nothing, 'b'..'h' the colours of the element from dark to light, 'i' the line around, 'j'..'n' steel,
 * 'o' a hole, 'p' a glint */
extern const char TRIALTRAPART_aPixel[TRIALTRAPART_H][TRIALTRAPART_W + 1];

#endif
