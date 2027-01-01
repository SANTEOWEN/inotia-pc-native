/* elementart.h - PORT: the signs of the elements and of their talents, drawn with Codixel. */
#ifndef INOTIA_GAME_EVENT_ELEMENTART_H
#define INOTIA_GAME_EVENT_ELEMENTART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* First one for each ELEMENT_*, then one for each ELEMENTKIND_* (char/element.h) */
#define ELEMENTSIGN_TALENTS 13
#define ELEMENTSIGN_TALK    (ELEMENTSIGN_TALENTS + 30)

#define ELEMENTART_SIZE   32
#define ELEMENTART_SMALL  26
#define ELEMENTART_BATTLE 24
/* A pixel: 0 clear, 1..7 the colours of the element (WEAPONFXART_aColor), 8 the dark line around, 9..15 aMetal */
#define ELEMENTART_LINE  8
#define ELEMENTART_METAL 9

extern const uint8_t ELEMENTART_aMetal[7][3];
extern const uint8_t ELEMENTART_aLetter[26][7]; /* A..Z, 5 pixels wide, the highest bit is left */
/* A letter for each pixel, 'a' for 0: the elements and the bubble alone; the elements smaller, for a fight; a talent and
 * what is behind it, round, small and large; the elements also as such a large one */
extern const char ELEMENTART_aList[ELEMENTSIGN_TALENTS + 1][ELEMENTART_SIZE][ELEMENTART_SIZE + 1];
extern const char ELEMENTART_aBattle[ELEMENTSIGN_TALENTS][ELEMENTART_BATTLE][ELEMENTART_BATTLE + 1];
extern const char ELEMENTART_aSmall[ELEMENTSIGN_TALK - ELEMENTSIGN_TALENTS][ELEMENTART_SMALL][ELEMENTART_SMALL + 1];
extern const char ELEMENTART_aLarge[ELEMENTSIGN_TALK][ELEMENTART_SIZE][ELEMENTART_SIZE + 1];

/* RGB of a pixel that is not clear */
const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel);

/* The ornaments of the wheel that the talents lie on. A pixel as above, or from 16 on bronze */
enum { WHEELART_HUB, WHEELART_STUD, WHEELART_COUNT };
#define WHEELART_W      128
#define WHEELART_H      64
#define WHEELART_BRONZE 16

typedef struct WHEELART_PART {
    uint8_t x, y, w, h;
} WHEELART_PART;

extern const uint8_t WHEELART_aBronze[6][3];
extern const WHEELART_PART WHEELART_aPart[WHEELART_COUNT];
extern const uint8_t WHEELART_aPixel[WHEELART_H][WHEELART_W];

/* All are drawn around nMidX, nMidY, and twice as large as the art is. nElement: one at a time */
/* Alone: the sign of an element, or the bubble for ELEMENT_COUNT */
void ELEMENTICON_DrawSign(int nSign, int nMidX, int nMidY);
/* Round: a talent, or the element itself for ELEMENT_TALENTS, which only is there as a large one */
void ELEMENTICON_DrawTalent(int nElement, int nTalent, int nMidX, int nMidY, int bLarge, int bDim);
#define ELEMENTWHEEL_RADIUS 312
#define ELEMENTWHEEL_RIM    280 /* where the band with the names begins */
#define ELEMENTWHEEL_HUB    50
void ELEMENTICON_DrawWheel(int nElement, int nMidX, int nMidY);

#ifdef __cplusplus
}
#endif
#endif
