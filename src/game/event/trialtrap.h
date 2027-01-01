/* trialtrap.h - PORT: the traps of the trials, so that nobody can stand still. They sleep while no wave is on.
 *
 * Spikes lie across the narrow ways and come out again and again. The element breaks out of the ground at some
 * places, and also where the hero stands; a circle that fills shows it in time. From the third wave on balls
 * roll to and fro. A trap takes a part of the life, less from those whom the player does not lead, and never
 * the last of it. All names are invented. */
#ifndef INOTIA_GAME_EVENT_TRIALTRAP_H
#define INOTIA_GAME_EVENT_TRIALTRAP_H

#ifdef __cplusplus
extern "C" {
#endif

enum { TRIALTRAP_SPIKES, TRIALTRAP_VENT, TRIALTRAP_BALL, TRIALTRAP_KINDS };

void TRIALTRAP_Place(int nElement, int nStartX, int nStartY); /* all over the map; cells of the start, where none are */
void TRIALTRAP_Clear(void);
void TRIALTRAP_Process(int nWave); /* once a frame of the game; 0: they sleep */
void TRIALTRAP_Draw(int bAbove);   /* what lies on the ground, and then what is in front of the characters */

/* For tests */
int TRIALTRAP_GetCount(int nKind);
int TRIALTRAP_IsDangerous(int nX, int nY); /* somebody who stands there now is hurt */
void TRIALTRAP_GetPlace(int nKind, int nIndex, int *pnX, int *pnY);

#ifdef __cplusplus
}
#endif
#endif
