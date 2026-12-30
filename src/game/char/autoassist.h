/* autoassist.h - PORT: what every fairy that is out does by itself (fairy.h), not in the original:
 * it collects what lies near the hero, unless the player has turned that off, and gives the hero a
 * healing potion when somebody in the party is low on life. A potion that the player has chosen is
 * the only one it takes: who wants to keep the others must not find them gone. When there is none
 * left, it says so. */
#ifndef INOTIA_GAME_CHAR_AUTOASSIST_H
#define INOTIA_GAME_CHAR_AUTOASSIST_H

#ifdef __cplusplus
extern "C" {
#endif

#define AUTOASSIST_POTION_PERCENT 50 /* a potion below so much of the life */

void AUTOASSIST_Process(void); /* each frame of play */

#ifdef __cplusplus
}
#endif
#endif
