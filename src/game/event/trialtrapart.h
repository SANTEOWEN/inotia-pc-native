/* trialtrapart.h - PORT: the pictures of the traps of a trial. Written by tools/elements/traps.js. */
#ifndef INOTIA_GAME_EVENT_TRIALTRAPART_H
#define INOTIA_GAME_EVENT_TRIALTRAPART_H

#include <stdint.h>

#define TRIALTRAPART_W 520
#define TRIALTRAPART_H 300

enum { TRIALTRAPART_SPIKE, TRIALTRAPART_JAWS, TRIALTRAPART_BLADES, TRIALTRAPART_BALL, TRIALTRAPART_RAM, TRIALTRAPART_JET,
       TRIALTRAPART_MARK, TRIALTRAPART_MARK2, TRIALTRAPART_COUNT };

typedef struct TRIALTRAPART_PART {
    uint16_t nX, nY;
    uint8_t  nW, nH;
    uint8_t  nOriginX, nOriginY;
    uint8_t  nFrames; /* beside each other */
} TRIALTRAPART_PART;

/* What a pixel is: the place of its character in TRIALTRAPART_szKey. 0 nothing; then the seven colours of the element
 * from dark to light, as they are, half of them, and seven strengths of its light; shadows; and the colours below */
#define TRIALTRAPART_SOLID  1
#define TRIALTRAPART_HALF   8
#define TRIALTRAPART_LIGHT  15
#define TRIALTRAPART_SHADOW 22
#define TRIALTRAPART_COLOR  26
#define TRIALTRAPART_COLORS 64

extern const TRIALTRAPART_PART TRIALTRAPART_aPart[TRIALTRAPART_COUNT];
extern const uint8_t TRIALTRAPART_aColor[TRIALTRAPART_COLORS][3];
extern const char TRIALTRAPART_szKey[];
extern const char TRIALTRAPART_aPixel[TRIALTRAPART_H][TRIALTRAPART_W + 1];

#endif
