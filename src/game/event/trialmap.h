/* trialmap.h - PORT: a new arena for each elemental trial. It is built from the tiles of the
 * game, in the format of an m<N>.dat file (docs/formats.md section 7), so that MAP_Load reads it like
 * any other. All names are invented. */
#ifndef INOTIA_GAME_EVENT_TRIALMAP_H
#define INOTIA_GAME_EVENT_TRIALMAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TRIALMAP_W 60 /* cells; the largest map of the original has 55 x 57 */
#define TRIALMAP_H 56

/* Where the party comes to and where the woman in black stands; there is always room */
#define TRIALMAP_START_X  (TRIALMAP_W / 2)
#define TRIALMAP_START_Y  (TRIALMAP_H / 2)
#define TRIALMAP_KEEPER_X (TRIALMAP_START_X - 4) /* not beside them: the big button would talk to her */
#define TRIALMAP_KEEPER_Y (TRIALMAP_START_Y - 3)

enum { TRIALGROUND_DESERT, TRIALGROUND_FOREST, TRIALGROUND_CAVE, TRIALGROUND_COUNT };

enum {
    TRIALSHAPE_OPEN,     /* hills wherever there is room */
    TRIALSHAPE_WINDING,  /* two long walls, one from each side */
    TRIALSHAPE_CHAMBERS, /* two walls across the map with gates in them */
    TRIALSHAPE_RING,     /* a wall around the middle */
    TRIALSHAPE_LAKES,
    TRIALSHAPE_PILLARS,  /* many small hills */
    TRIALSHAPE_LANES,    /* long hills from the north to the south */
    TRIALSHAPE_COUNT
};

/* pDesert: the contents of m381.dat, for its darker sand. The same seed gives the same map. MEM_Malloc memory or
 * NULL */
uint8_t *TRIALMAP_Build(const uint8_t *pDesert, int nDesertSize, int nGround, int nShape, uint32_t nSeed, int *pnSize);

/* The cell is the free one right below a straight wall of the map that was made last */
int TRIALMAP_IsWallFoot(int nX, int nY);
int TRIALMAP_IsWater(int nX, int nY);
int TRIALMAP_HasPlant(int nX, int nY); /* or a rock: something that stands in the way and hides what is behind it */

#ifdef __cplusplus
}
#endif
#endif
