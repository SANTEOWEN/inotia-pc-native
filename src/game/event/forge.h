/* forge.h - PORT: the smith of the original at his anvil, as a picture in a window. He hammers all the time, and hard
 * once he has something to do. */
#ifndef INOTIA_GAME_EVENT_FORGE_H
#define INOTIA_GAME_EVENT_FORGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* The size of it all; in a smaller window the sides are cut off */
#define FORGE_W 560
#define FORGE_H 248

enum { FORGE_NOTHING, FORGE_BLOW, FORGE_LAST_BLOW };

void FORGE_Reset(void);
void FORGE_Work(void); /* three blows from now on */
int  FORGE_IsWorking(void);
int  FORGE_Process(void); /* once a frame; what has just happened at work */
/* nX, nY: gets where the piece on the anvil is, may be NULL */
void FORGE_Draw(int x, int y, int w, int h, int *pnX, int *pnY);

#ifdef __cplusplus
}
#endif
#endif
