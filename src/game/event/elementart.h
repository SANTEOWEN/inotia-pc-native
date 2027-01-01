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
#define ELEMENTSIGN_COUNT   (ELEMENTSIGN_TALK + 1)

#define ELEMENTART_SIZE 24
/* A pixel: 0 clear, 1..7 the colours of the element (WEAPONFXART_aColor), 8 the dark line around, 9..15 aMetal */
#define ELEMENTART_LINE  8
#define ELEMENTART_METAL 9

extern const uint8_t ELEMENTART_aMetal[7][3];
extern const uint8_t ELEMENTART_aLetter[26][7]; /* A..Z, 5 pixels wide, the highest bit is left */
extern const uint8_t ELEMENTART_aSign[ELEMENTSIGN_COUNT][ELEMENTART_SIZE][ELEMENTART_SIZE];

/* RGB of a pixel that is not clear */
const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel);

/* Textures, 48 pixels wide. nGrey: 1 for something that cannot be learned yet */
#define ELEMENTICON_SIZE 48
void ELEMENTICON_DrawElement(int nElement, int x, int y, int nAlpha);
/* Only the sign, without a ground: of an element, or the bubble for ELEMENT_COUNT; and the ring behind one of them */
void ELEMENTICON_DrawSign(int nSign, int nMidX, int nMidY);
void ELEMENTICON_DrawRing(int nMidX, int nMidY);
void ELEMENTICON_DrawTalent(int nElement, int nTalent, int x, int y, int bGrey); /* one element at a time */
/* The wheel behind the talents, around nMidX, nMidY */
#define ELEMENTWHEEL_RADIUS 310
#define ELEMENTWHEEL_HUB    50
void ELEMENTICON_DrawWheel(int nElement, int nMidX, int nMidY);

#ifdef __cplusplus
}
#endif
#endif
