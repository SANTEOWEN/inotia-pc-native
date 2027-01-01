/* trialart.h - PORT: pictures of the elemental trial: its materials and the talents of Fire. */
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
    TRIALICON_HEART,   /* for the higher levels, not given yet */
    TRIALICON_TALENTS, /* the first of FIRETALENT_COUNT */
    TRIALICON_COUNT = TRIALICON_TALENTS + 5
};

/* Models on the ground: the materials by their TRIALICON_*, and the gem that heals */
#define TRIALDROP_GEM  TRIALICON_TALENTS
#define TRIALART_DROPS (TRIALDROP_GEM + 1)

#define TRIALART_SIZE   32
#define TRIALART_DROP   16 /* the models on the ground */
#define TRIALART_COLORS 52

extern const uint8_t TRIALART_aColor[TRIALART_COLORS][3]; /* 0 is clear */
extern const uint8_t TRIALART_aIcon[TRIALICON_COUNT][TRIALART_SIZE][TRIALART_SIZE];
extern const uint8_t TRIALART_aDrop[TRIALART_DROPS][TRIALART_DROP][TRIALART_DROP];

/* 64 pixels wide. nGrey: 1 for something that is not learned yet */
void TRIALICON_Draw(int nIcon, int x, int y, int nAlign, int nAlpha, int bGrey);
struct SPR *TRIALICON_GetDropSprite(int nDrop); /* for SPR_Draw; NULL: none */

#ifdef __cplusplus
}
#endif
#endif
