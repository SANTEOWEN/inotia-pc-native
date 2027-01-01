/* trialmap.h - PORT: a new arena for each elemental trial. It is built from the desert tiles of the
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

/* pDesert: the contents of m381.dat, for its lake and its darker sand. The same seed gives the same
 * map. MEM_Malloc memory or NULL */
uint8_t *TRIALMAP_Build(const uint8_t *pDesert, int nDesertSize, uint32_t nSeed, int *pnSize);

#ifdef __cplusplus
}
#endif
#endif
