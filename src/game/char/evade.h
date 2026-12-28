/* evade.h - PORT: a monster that is hit by somebody it cannot get at (on high ground, behind
 * water) runs out of reach, not in the original. There it only stood below or stepped to and
 * fro, and could be shot without any danger. */
#ifndef INOTIA_GAME_CHAR_EVADE_H
#define INOTIA_GAME_CHAR_EVADE_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EVADE_FRAMES (10 * 15) /* so long after the last blow it stays away, then it forgets */
#define EVADE_LEASH  40        /* steps of 8 pixels from home; one that is farther away gets no farther */

void EVADE_Reset(const CHAR *pChar);   /* a new character in this place of the pool */
void EVADE_SetHome(const CHAR *pChar); /* the first call counts: where it has appeared */
void EVADE_OnHit(CHAR *pChar, CHAR *pTarget); /* pChar has hurt pTarget */
int  EVADE_IsHurt(const CHAR *pChar);  /* not long ago, by an enemy */
int  EVADE_Process(CHAR *pChar);       /* found no way to its target; 0: nothing to run from */

#ifdef __cplusplus
}
#endif
#endif
