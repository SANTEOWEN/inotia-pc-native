/* trialart.h - PORT: pictures of the materials of the elemental trials and of armour. */
#ifndef INOTIA_GAME_EVENT_TRIALART_H
#define INOTIA_GAME_EVENT_TRIALART_H

#include <stdint.h>

#include "game/sgl/grpx.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    TRIALICON_EMBER,
    TRIALICON_CORE,
    TRIALICON_RUNE,
    TRIALICON_HEART,     /* for the higher levels, not given yet */
    TRIALICON_MATERIALS, /* of the monsters, from ELEMENT_FREEZE on, and then as many of the bosses */
    TRIALICON_ARMOR = TRIALICON_MATERIALS + 24, /* the materials of item/armortrait.h */
    TRIALICON_TRAITS = TRIALICON_ARMOR + 12,    /* and its attributes; these have no model on the ground */
    TRIALICON_COUNT = TRIALICON_TRAITS + 8
};

/* Models on the ground: the materials by their TRIALICON_*, and the gem that heals */
#define TRIALDROP_GEM  TRIALICON_TRAITS
#define TRIALART_DROPS (TRIALDROP_GEM + 1)

#define TRIALART_SIZE   32
#define TRIALART_DROP   16 /* the models on the ground */
#define TRIALART_COLORS 239

extern const uint8_t TRIALART_aColor[TRIALART_COLORS][3]; /* 0 is clear */
extern const uint8_t TRIALART_aIcon[TRIALICON_COUNT][TRIALART_SIZE][TRIALART_SIZE];
extern const uint8_t TRIALART_aDrop[TRIALART_DROPS][TRIALART_DROP][TRIALART_DROP];

void TRIALICON_Draw(int nIcon, int x, int y, int nAlign, int nAlpha); /* 64 pixels wide */
struct SPR *TRIALICON_GetDropSprite(int nDrop); /* for SPR_Draw; NULL: none */

#ifdef __cplusplus
}
#endif
#endif
