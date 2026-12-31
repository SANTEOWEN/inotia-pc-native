/* weaponfxart.h - PORT: colours, cloud and tables of the weapon effects. Written by tools/weaponfx/pack.js. */
#ifndef INOTIA_GAME_CHAR_WEAPONFXART_H
#define INOTIA_GAME_CHAR_WEAPONFXART_H

#include <stdint.h>

enum { WEAPONFX_NONE, WEAPONFX_FIRE, WEAPONFX_FREEZE, WEAPONFX_WIND, WEAPONFX_DIVINE, WEAPONFX_DARKNESS,
       WEAPONFX_POISON, WEAPONFX_CALM, WEAPONFX_BLOOD, WEAPONFX_STORM, WEAPONFX_MOON, WEAPONFX_SOUL,
       WEAPONFX_NATURE, WEAPONFX_HELL, WEAPONFX_COUNT };
enum { WEAPONKIND_DAGGER, WEAPONKIND_SWORD, WEAPONKIND_AXE, WEAPONKIND_MACE, WEAPONKIND_GREAT, WEAPONKIND_GREATAXE,
       WEAPONKIND_STAFF, WEAPONKIND_BOW, WEAPONKIND_ORB, WEAPONKIND_XBOW, WEAPONKIND_COUNT };

#define WEAPONFXART_STEPS 7   /* dark to light */
#define WEAPONFXART_CLOUD 128 /* pixels, repeats */
#define WEAPONFXART_UNIT  8   /* pixels of the cloud in one unit of noise */
#define WEAPONFXART_VIEWS 7

typedef struct WEAPONFXITEM {
    uint16_t nItemID;
    uint8_t  nEffect; /* WEAPONFX_* */
    uint8_t  nPiece;  /* the costume piece that looks like the icon */
} WEAPONFXITEM;

/* From the hand to the tip in half pixels, from the origin of the sprite. nHandX == nTipX and nHandY == nTipY: no such view */
typedef struct WEAPONFXENDS {
    int8_t nHandX, nHandY, nTipX, nTipY;
} WEAPONFXENDS;

extern const uint8_t      WEAPONFXART_aColor[WEAPONFX_COUNT][WEAPONFXART_STEPS][3];
extern const uint8_t      WEAPONFXART_aCloud[WEAPONFXART_CLOUD * WEAPONFXART_CLOUD];
extern const WEAPONFXENDS WEAPONFXART_aEnds[WEAPONKIND_COUNT][WEAPONFXART_VIEWS];
extern const uint8_t      WEAPONFXART_aStart[WEAPONKIND_COUNT]; /* percent of the way where the effect begins */
extern const uint8_t      WEAPONFXART_aIconStart[WEAPONKIND_COUNT];
extern const WEAPONFXITEM WEAPONFXART_aItem[]; /* sorted by id */
extern const int          WEAPONFXART_nItems;

#endif
