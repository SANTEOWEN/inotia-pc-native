/* mastermode.h - PORT: Master Mode and what counts the kills of bosses. Nothing here is
 * in the original.
 *
 * The mode is chosen with the class of the hero and kept in the save file. In it,
 * monsters have twice the life and do twice the damage (less in the trials: trial.c), see twice as far, chase longer
 * and stick to a target; they give more experience and money and drop half as many
 * things again. Strong monsters come more often, and two at a time. Bosses are a little
 * faster, and their blows may stun, burn or poison.
 *
 * In both modes, every BOSSPITY_KILLS-th kill of a boss drops its best kind of thing for
 * certain (one of its own epic pieces if it has any, else a piece of the premium equipment).
 * What drops by luck before does not touch the count: most bosses drop premium equipment at
 * every second to fourth kill, and a count that went back to 0 then looked like a bug. The
 * count is in the save file. Kills since
 * the last save are also in a small file of their own: many bosses live where the game
 * cannot be saved, and who went back to the title from there lost the kill.
 *
 * What the guaranteed drop will be, with its options, is decided before (BOSSPITY_GetSeed). Else
 * one could save before the last kill and load until the best thing falls. For the same reason
 * nothing of that kind drops by luck at the last kill. */
#ifndef INOTIA_GAME_CHAR_MASTERMODE_H
#define INOTIA_GAME_CHAR_MASTERMODE_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BOSSPITY_KILLS 10

#define MONSTER_NO_DROP 0x10 /* MONDATABASE nDrawFlags */

/* BUFF.nLevel of the burns and poisonings by bosses in Master Mode */
#define MASTERMODE_BUFF_LEVEL 9999

void MASTERMODE_Initialize(void); /* Normal Mode, no kills */
void MASTERMODE_Set(int bOn);
int  MASTERMODE_IsOn(void);
int  MASTERMODE_IsEnemy(const CHAR *pChar); /* in either mode: one of the monsters against the party */
int  MASTERMODE_IsFoe(const CHAR *pChar);  /* the mode is on and it is one of the monsters against the party */
int  MASTERMODE_IsBoss(const CHAR *pChar); /* in either mode */

int  MASTERMODE_GetLife(int nLife);
int  MASTERMODE_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage);
int  MASTERMODE_GetStrongChance(void); /* percent of the ordinary monsters that come a few levels stronger */
int  MASTERMODE_GetStrongLimit(void);  /* so many of them on the map at a time */
int  MASTERMODE_GetExperience(const CHAR *pDead, int nExperience);
int  MASTERMODE_GetMoney(const CHAR *pDead, int nMoney);
int  MASTERMODE_GetDropTimes(const CHAR *pDead); /* so often is each kind of item drawn */
int  MASTERMODE_GetQuestDropRate(int nRate);     /* percent, of what a quest wants */
int  MASTERMODE_HasExtraStep(const CHAR *pChar); /* bosses: twice as far in this frame */
int  MASTERMODE_FadeHate(const CHAR *pChar, int nHate);  /* the target is out of sight */
int  MASTERMODE_GetHateMargin(const CHAR *pChar);         /* percent: so much more must another be hated */
void MASTERMODE_StrikeByBoss(CHAR *pChar, CHAR *pTarget); /* after a blow that hurt */
void MASTERMODE_EndStrikes(const CHAR *pChar); /* it is gone: so are its burns and poison */
int  MASTERMODE_GetTickDamage(const CHAR *pChar, const BUFF *pBuff, int nDamage);

int  BOSSPITY_Count(int nMonsterID); /* one more kill. 1: this one has to drop something */
int  BOSSPITY_IsDue(const CHAR *pChar); /* the next kill is that one */
int64_t BOSSPITY_GetSeed(int nMonsterID); /* for MATH_SetRandom, to make the next guaranteed drop */
int  BOSSPITY_GetCount(int nMonsterID); /* kills without it so far */
int  BOSSPITY_IsCounted(const CHAR *pChar); /* a boss that drops things; some of the story drop nothing at all */
void BOSSPITY_Restore(void); /* after loading: the kills that were not saved */
void BOSSPITY_OnSave(void);  /* now they are */

/* The end of the last block of a save file. Load gets what lies behind the original's data. */
int  MASTERMODE_Save(uint8_t *p); /* returns the size */
void MASTERMODE_Load(const uint8_t *p, int nSize);
int  MASTERMODE_GetSaveSize(const uint8_t *p, int nSize); /* 0: it is not there */
int  MASTERMODE_IsOnInSave(const uint8_t *p, int nSize);
/* Another block of its own. Load after MASTERMODE_Load; pBlock: the whole block or NULL */
#define BOSSPITY_SAVE_MAGIC 0x4742 /* "BG" */
int  BOSSPITY_Save(uint8_t *p); /* returns the size */
void BOSSPITY_Load(const uint8_t *pBlock);

#ifdef __cplusplus
}
#endif
#endif
