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

#define TRIALART_SIZE   32
#define TRIALART_DROP   16 /* the models on the ground */
#define TRIALART_COLORS 44

extern const uint8_t TRIALART_aColor[TRIALART_COLORS][3]; /* 0 is clear */
extern const uint8_t TRIALART_aIcon[TRIALICON_COUNT][TRIALART_SIZE][TRIALART_SIZE];
extern const uint8_t TRIALART_aDrop[TRIALICON_TALENTS][TRIALART_DROP][TRIALART_DROP];

/* 64 pixels wide. nGrey: 1 for something that is not learned yet */
void TRIALICON_Draw(int nIcon, int x, int y, int nAlign, int nAlpha, int bGrey);
/* A material on the ground of the map. x, y as for SPR_Draw */
void TRIALICON_DrawDropped(int nIcon, int x, int y);

#ifdef __cplusplus
}
#endif
#endif
