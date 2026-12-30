/* truesight.h - PORT: against bosses the skill Whist (CHARSTATE_HIDDEN) is a short escape. Nothing
 * here is in the original, where nobody sees a hidden one.
 *
 * A boss loses who hides, as any monster does, but only for TRUESIGHT_ESCAPE. Then an eye opens above
 * its head, and for TRUESIGHT_OPEN it sees who is hidden; to hide again is of no use. When the eye
 * has closed, the next one works again. Each boss has a time of its own. */
#ifndef INOTIA_GAME_CHAR_TRUESIGHT_H
#define INOTIA_GAME_CHAR_TRUESIGHT_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* In frames of the game, 15 a second */
#define TRUESIGHT_ESCAPE (3 * 15)  /* from hiding until the eye opens */
#define TRUESIGHT_OPEN   (15 * 15)
#define TRUESIGHT_FADE   8 /* the last frames of the escape: the eye appears, as a warning */

/* How far a boss looks for whom it has lost when the eye is open: 6 tiles. Bosses see as few as 2
 * without it when the hero has a higher level. In the unit of CHAR_ATTR_SIGHT, 8 pixels */
#define TRUESIGHT_RANGE 12

void TRUESIGHT_Reset(const CHAR *pChar); /* a new character in this place of the pool */
void TRUESIGHT_Process(CHAR *pChar);     /* each frame */
void TRUESIGHT_OnHide(CHAR *pChar, const CHAR *pHidden); /* pHidden hides now, and pChar is an enemy */
int  TRUESIGHT_IsOn(const CHAR *pChar);  /* the eye is open: it sees who is hidden */
int  TRUESIGHT_IsSearching(const CHAR *pChar); /* has lost somebody: it only looks to all sides */
int  TRUESIGHT_GetSight(CHAR *pChar);    /* how far it looks around */
int  TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho);
int  TRUESIGHT_GetEyeTop(CHAR *pChar); /* the upper edge of the eye, so high above where it stands */
void TRUESIGHT_Draw(CHAR *pChar, int x, int y); /* x, y: as CHAR_Draw */

#ifdef __cplusplus
}
#endif
#endif
