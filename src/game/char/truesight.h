/* truesight.h - PORT: bosses can see who is hidden (the skill Whist, CHARSTATE_HIDDEN) for a short
 * time. Nothing here is in the original, where nobody sees a hidden one.
 *
 * While a boss fights, or somebody of the party is near enough to be seen, it casts true sight now
 * and then, at a random moment. A small eye appears above the head, and when it is there in full, the
 * boss sees who is hidden, until the eye goes away. In between Whist works as against anybody. */
#ifndef INOTIA_GAME_CHAR_TRUESIGHT_H
#define INOTIA_GAME_CHAR_TRUESIGHT_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* In frames of the game, 15 a second */
#define TRUESIGHT_FIRST_MIN (5 * 15) /* from the beginning of a fight to the first cast */
#define TRUESIGHT_FIRST_MAX (15 * 15)
#define TRUESIGHT_CAST      8 /* the eye appears */
#define TRUESIGHT_TIME      (4 * 15)
#define TRUESIGHT_BREAK_MIN (12 * 15) /* from the end to the next cast */
#define TRUESIGHT_BREAK_MAX (20 * 15)

/* How far it finds who is hidden: 6 tiles. Bosses see as few as 2 without it when the hero
 * has a higher level, and one who hides could leave with a few steps. In the unit of CHAR_ATTR_SIGHT, 8 pixels */
#define TRUESIGHT_RANGE 12

void TRUESIGHT_Reset(const CHAR *pChar); /* a new character in this place of the pool */
void TRUESIGHT_Process(CHAR *pChar);     /* each frame */
int  TRUESIGHT_IsOn(const CHAR *pChar);  /* it sees who is hidden */
int  TRUESIGHT_GetSight(CHAR *pChar, const CHAR *pTarget); /* how far pChar sees pTarget */
int  TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho);
void TRUESIGHT_Draw(CHAR *pChar, int x, int y); /* x, y: as CHAR_Draw */

#ifdef __cplusplus
}
#endif
#endif
