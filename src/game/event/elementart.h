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
extern const uint8_t ELEMENTART_aSign[ELEMENTSIGN_COUNT][ELEMENTART_SIZE][ELEMENTART_SIZE];

/* RGB of a pixel that is not clear */
const uint8_t *ELEMENTART_GetColor(int nElement, int nPixel);

/* The pieces of the trees that the talents hang on. A pixel as above, or from 16 on TALENTART's dark ground */
enum {
    TALENTART_PLACE_LEARNED, TALENTART_PLACE_OPEN, TALENTART_PLACE_CLOSED, /* in the order of TALENTSTATE_* */
    TALENTART_LARGE_LEARNED, TALENTART_LARGE_OPEN, TALENTART_LARGE_CLOSED,
    TALENTART_GEM_LIT, TALENTART_GEM_FULL, TALENTART_GEM_EMPTY,
    TALENTART_BRACKET, TALENTART_TITLE, TALENTART_CIRCLE, TALENTART_COUNT
};
enum { TALENTSTATE_LEARNED, TALENTSTATE_OPEN, TALENTSTATE_CLOSED };

#define TALENTART_SIZE   128
#define TALENTART_GROUND 16

typedef struct TALENTART_PART {
    uint8_t x, y, w, h;
} TALENTART_PART;

extern const TALENTART_PART TALENTART_aPart[TALENTART_COUNT];
extern const uint8_t TALENTART_aPixel[TALENTART_SIZE][TALENTART_SIZE];

/* All are drawn around nMidX, nMidY, and twice as large as the art is. nElement: one at a time */
#define ELEMENTICON_SIZE 48
/* The sign of an element, or the bubble for ELEMENT_COUNT */
void ELEMENTICON_DrawSign(int nSign, int nMidX, int nMidY);
void ELEMENTICON_DrawTalent(int nElement, int nTalent, int nMidX, int nMidY, int bDim);
void ELEMENTICON_DrawPart(int nElement, int nPart, int nMidX, int nMidY);
/* In the corners of a rectangle, around what is chosen */
void ELEMENTICON_DrawBrackets(int nElement, int x, int y, int w, int h);
void ELEMENTICON_DrawCircle(int nElement, int nMidX, int nMidY);

#ifdef __cplusplus
}
#endif
#endif
