/* bosssolo.h - PORT: slower bosses for who fights without companions, in both modes. Nothing here is
 * in the original.
 *
 * A boss walks a pixel faster for each level it has above the hero, up to the speed of the hero
 * himself, and in Master Mode a little more: nobody could step away from it. Some also strike every
 * 10 to 13 frames, where most take 15. With a party they change between targets; alone the hero gets
 * all of it. So the fast ones are held back to a speed that others have too, and the slow ones, the
 * life and the damage stay as they are. */
#ifndef INOTIA_GAME_CHAR_BOSSSOLO_H
#define INOTIA_GAME_CHAR_BOSSSOLO_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BOSSSOLO_MOVE_MAX   6  /* pixels in a frame; the hero has 8 */
#define BOSSSOLO_ATTACK_MIN 15 /* frames from one blow to the next: a second */

/* Both give the value back as it is unless pChar is a boss against a party of one. Who is dead still
 * counts as a companion, as for the life and the damage of monsters (PARTY_GetSize). */
int BOSSSOLO_GetMoveSpeed(const CHAR *pChar, int nSpeed);
int BOSSSOLO_GetAttackFrame(const CHAR *pChar, int nFrames);

#ifdef __cplusplus
}
#endif
#endif
