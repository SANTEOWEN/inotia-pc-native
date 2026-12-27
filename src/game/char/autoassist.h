/* autoassist.h - PORT: what every fairy that is out does by itself (fairy.h), not in the original:
 * it collects what lies near the hero, and gives the hero a healing potion when somebody in the
 * party is low on life. */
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
