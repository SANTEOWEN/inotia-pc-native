/* storyway.h - PORT: the way back to where the story goes on. Nothing of it is in the original.
 *
 * Between the parts of the world the story leads the party by scenes that happen once: it falls into a pit,
 * is taken along, wakes up somewhere else. There was no way back, and none was needed, because there was no
 * way out before the story had gone on. The Portal Scroll (teleport.h) is such a way out.
 *
 * All of it follows from the events that have happened (EVTSYSTEM_GetEventState), so it is not in the save
 * file, and it is there for games in which the party already stands on the wrong side. It changes no event. */
#ifndef INOTIA_GAME_EVENT_STORYWAY_H
#define INOTIA_GAME_EVENT_STORYWAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct STORYPLACE {
    int16_t nMapID;
    uint8_t nCX, nCY, nDirection;
} STORYPLACE;

/* Where the part of the world begins in which the story is now. nVisited: the villages, as in
 * TELEPORT_GetVisited. NULL: the party can go there without help, or by the scroll to a village of it */
const STORYPLACE *STORYWAY_Get(unsigned nVisited);

/* Once the tables are loaded */
void STORYWAY_Create(void);
/* The pits in Smugglers Secret Entrance 2 stay open while the story goes on below them */
void STORYWAY_OnMapLoad(void);
/* An event has ended. Some put the party into cells of the map where they expect it: when it did on another
 * map what they waited for, these may be in a wall. It then goes to the nearest cell where one can walk */
void STORYWAY_LeaveWalls(void);

#ifdef __cplusplus
}
#endif
#endif
