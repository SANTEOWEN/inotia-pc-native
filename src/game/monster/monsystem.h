/* monsystem.h - MONSYSTEM: what a monster leaves behind. */
#ifndef INOTIA_GAME_MONSTER_MONSYSTEM_H
#define INOTIA_GAME_MONSTER_MONSYSTEM_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

void MONSYSTEM_Create(void);
void MONSYSTEM_Destroy(void);
int  MONSYSTEM_GetMoney(CHAR *pChar); /* at least 1 */
int  MONSYSTEM_GetQuestItemDropRate(int nMonster, int nItemID); /* percent, 0: it has none */
int  MONSYSTEM_SummonBoss(void); /* does nothing, 0 */

#ifdef __cplusplus
}
#endif
#endif
