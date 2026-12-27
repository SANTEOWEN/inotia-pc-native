/* autoassist.h - PORT: the settings "Auto Loot" and "Auto Potions", not in the original.
 * The first collects what lies near the hero, the second drinks a healing potion when
 * somebody in the party is low on life. Kept in envinfo.dat (APPENV_PLAY_*). */
#ifndef INOTIA_GAME_CHAR_AUTOASSIST_H
#define INOTIA_GAME_CHAR_AUTOASSIST_H

#ifdef __cplusplus
extern "C" {
#endif

enum { /* below which part of the life */
    AUTOASSIST_POTION_OFF   = 0,
    AUTOASSIST_POTION_30    = 1,
    AUTOASSIST_POTION_50    = 2,
    AUTOASSIST_POTION_70    = 3,
    AUTOASSIST_POTION_COUNT = 4
};

int         AUTOASSIST_IsLootOn(void);
void        AUTOASSIST_SetLoot(int bOn);
int         AUTOASSIST_GetPotion(void); /* AUTOASSIST_POTION_* */
void        AUTOASSIST_StepPotion(int nStep); /* 1 or -1 */
const char *AUTOASSIST_GetPotionText(void); /* "Off", "30%" */
void        AUTOASSIST_Process(void); /* each frame of play */

#ifdef __cplusplus
}
#endif
#endif
