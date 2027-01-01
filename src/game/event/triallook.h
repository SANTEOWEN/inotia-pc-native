/* triallook.h - PORT: how the map of a trial looks. Each element has some looks: a ground (trialmap.h), one of the
 * sets of colours of the original, from its snow to its dark swamp, and how much of the colour of the element goes
 * over it. Whoever comes back finds another look and another shape. All names are invented. */
#ifndef INOTIA_GAME_EVENT_TRIALLOOK_H
#define INOTIA_GAME_EVENT_TRIALLOOK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TRIALLOOK_COUNT 4 /* of each element */

/* Before the map is built. nLook and nShape: -1 by chance, but not as it was the last time */
void TRIALLOOK_Choose(int nElement, int nLook, int nShape);
int  TRIALLOOK_GetGround(void);   /* TRIALGROUND_* */
int  TRIALLOOK_GetShape(void);    /* TRIALSHAPE_* */
int  TRIALLOOK_GetMapColor(void); /* MAPCOLORBASE */
const uint16_t *TRIALLOOK_GetTint(void); /* RGB565 for each colour of the ground, NULL: as it is */

/* A colour along a ramp of nSteps colours, by its light 0..255; nShare percent of it and the rest of nOld */
int TRIALLOOK_Mix(const uint8_t (*pRamp)[3], int nSteps, int nLight, int nChannel, int nOld, int nShare);

#ifdef __cplusplus
}
#endif
#endif
