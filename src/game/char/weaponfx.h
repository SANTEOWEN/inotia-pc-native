/* weaponfx.h - PORT: fire, ice, lightning ... on the weapons in the hands and on their icons.
 *
 * Nothing is kept between two frames: all follows from the tick, so there is nothing to save, load or free.
 * Order for one weapon layer: Mark, Slash, DrawUnder, the weapon itself, DrawOver. */
#ifndef INOTIA_GAME_CHAR_WEAPONFX_H
#define INOTIA_GAME_CHAR_WEAPONFX_H

#include <stdint.h>

#include "weaponfxart.h"

#define WEAPONFX_MAX     200 /* a larger picture gets none */
#define WEAPONFX_REACH   12  /* pixels an effect can go beyond the weapon */
#define WEAPONFX_TICK_MS 70

typedef struct WEAPONFX_VIEW { /* a piece of the screen around the weapon */
    uint16_t      *pLine;   /* RGB565 */
    int            nStride; /* pixels */
    int            nW, nH;
    const uint8_t *pCover;  /* nW * nH, 1 where the effect is on the weapon */
} WEAPONFX_VIEW;

/* The effect of an item, WEAPONFX_NONE when it has none of its own. pPiece: see WEAPONFXITEM, may be NULL */
int WEAPONFX_FindItem(int nItemID, int *pPiece);
/* The effect of an option, ITEMOPTINFOBASE 17..22 */
int WEAPONFX_FromOption(int nOptionID);

/* pShape: 1 where the weapon is, 2 where it is white (the string of a bow), 0 elsewhere; becomes pCover.
 * nMidX, nMidY: the origin of the sprite. nTurn: 10 degrees each, as in SNAFRAMELAYER. Returns the pixels covered */
int WEAPONFX_Mark(uint8_t *pShape, int nW, int nH, int nMidX, int nMidY, int nKind, int nSprite, int nTurn, int bFlipX, int bFlipY);
/* The same for a whole icon of nW * nH */
int WEAPONFX_MarkIcon(uint8_t *pShape, int nW, int nH, int nIconX, int nIconY, int nIconW, int nIconH, int nKind);

/* nPower: percent, 100 is a yellow grade */
void WEAPONFX_DrawUnder(const WEAPONFX_VIEW *pView, int nEffect, int nTick, int nPower);
void WEAPONFX_DrawOver(const WEAPONFX_VIEW *pView, int nEffect, int nTick, int nPower);
/* The crescent of a swing around nMidX, nMidY from one place of the weapon to the next. pCover of the view: where it is now */
void WEAPONFX_DrawSlash(const WEAPONFX_VIEW *pView, int nMidX, int nMidY, int nFromX, int nFromY, int nEffect, int nPower);

#endif
