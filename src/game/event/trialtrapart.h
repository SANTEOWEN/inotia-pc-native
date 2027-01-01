/* trialtrapart.h - PORT: the pictures of the traps of a trial. Written by tools/elements/traps.js. */
#ifndef INOTIA_GAME_EVENT_TRIALTRAPART_H
#define INOTIA_GAME_EVENT_TRIALTRAPART_H

#include <stdint.h>

#define TRIALTRAPART_W 256
#define TRIALTRAPART_H 280

/* The first five come out of the ground, each element has one of them */
enum { TRIALTRAPART_FLAME, TRIALTRAPART_CRYSTAL, TRIALTRAPART_BOLT, TRIALTRAPART_SPLASH, TRIALTRAPART_TWIST,
       TRIALTRAPART_MARK, TRIALTRAPART_SPIKES, TRIALTRAPART_BALL, TRIALTRAPART_COUNT };

typedef struct TRIALTRAPART_PART {
    uint8_t  nX;
    uint16_t nY;
    uint8_t  nW, nH;
    uint8_t  nOriginX, nOriginY;
    uint8_t  nFrames; /* beside each other, in the next row where the sheet ends */
} TRIALTRAPART_PART;

extern const TRIALTRAPART_PART TRIALTRAPART_aPart[TRIALTRAPART_COUNT];
/* 'a' nothing, 'b'..'h' the colours of the element from dark to light, 'i' the line around, 'j'..'m' steel, 'n', 'o' holes */
extern const char TRIALTRAPART_aPixel[TRIALTRAPART_H][TRIALTRAPART_W + 1];

#endif
