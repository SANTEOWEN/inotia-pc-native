/* monsystem.h - MONSYSTEM: what a monster leaves behind. */
#ifndef INOTIA_GAME_MONSTER_MONSYSTEM_H
#define INOTIA_GAME_MONSTER_MONSYSTEM_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

void MONSYSTEM_Create(void);
void MONSYSTEM_Destroy(void);
/* PORT: percent of the original, in both modes: how much one heap of coins holds, and how often one falls */
#define MONSYSTEM_MONEY_RATE   200
#define MONSYSTEM_MONEY_CHANCE 150
int  MONSYSTEM_GetMoney(CHAR *pChar); /* at least 1 */
int  MONSYSTEM_GetQuestItemDropRate(int nMonster, int nItemID); /* percent, 0: it has none */
int  MONSYSTEM_SummonBoss(void); /* does nothing, 0 */

#ifdef __cplusplus
}
#endif
#endif
