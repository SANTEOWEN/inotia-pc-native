/* truesight.h - PORT: bosses see who is hidden (the skill Whist, CHARSTATE_HIDDEN), and a small eye
 * above the head shows it. Nothing here is in the original, where nobody sees a hidden one. */
#ifndef INOTIA_GAME_CHAR_TRUESIGHT_H
#define INOTIA_GAME_CHAR_TRUESIGHT_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

int  TRUESIGHT_Has(const CHAR *pChar); /* a boss of any rank (MASTERMODE_IsBoss) against the party */
int  TRUESIGHT_IsHiddenFrom(const CHAR *pTarget, const CHAR *pWho);
void TRUESIGHT_Draw(CHAR *pChar, int x, int y); /* x, y: as CHAR_Draw */

#ifdef __cplusplus
}
#endif
#endif
