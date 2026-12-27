/* achievements.h - PORT: the achievements, kept on the device and for all heroes together.
 *
 * The original reported them to Google Play; of its own, only the IDs in the calls of
 * UnlockAchievement and AchievementOnKillEnemy are left. The titles and texts and the other
 * achievements are ours. Nothing here is written to the save files of the heroes. */
#ifndef INOTIA_GAME_SYS_ACHIEVEMENTS_H
#define INOTIA_GAME_SYS_ACHIEVEMENTS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ITEM;

/* In the order of the list, and of the bits in the file: new ones only at the end */
enum {
    ACHIEVEMENT_GRAFTON = 0,
    ACHIEVEMENT_YIRZUCH,
    ACHIEVEMENT_SANCTUM,
    ACHIEVEMENT_BORGIA,
    ACHIEVEMENT_ENDING,
    ACHIEVEMENT_LEVEL_10,
    ACHIEVEMENT_LEVEL_30,
    ACHIEVEMENT_LEVEL_50,
    ACHIEVEMENT_LEVEL_70,
    ACHIEVEMENT_LEVEL_105,
    ACHIEVEMENT_LEVEL_MAX,
    ACHIEVEMENT_KILL_100,
    ACHIEVEMENT_KILL_1000,
    ACHIEVEMENT_KILL_10000,
    ACHIEVEMENT_BOSS_1,
    ACHIEVEMENT_BOSS_10,
    ACHIEVEMENT_BOSS_50,
    ACHIEVEMENT_MASTER_BOSS,
    ACHIEVEMENT_MASTER_ENDING,
    ACHIEVEMENT_UNIQUE,
    ACHIEVEMENT_EPIC,
    ACHIEVEMENT_PREMIUM,
    ACHIEVEMENT_ENCHANT_8,
    ACHIEVEMENT_ENCHANT_12,
    ACHIEVEMENT_JEWEL,
    ACHIEVEMENT_CRAFT,
    ACHIEVEMENT_LEGEND_SWORD,
    ACHIEVEMENT_TWO_WEAPONS,
    ACHIEVEMENT_DICE,
    ACHIEVEMENT_COMPANION,
    ACHIEVEMENT_MERCENARY,
    ACHIEVEMENT_QUEST,
    ACHIEVEMENT_GOLD,
    ACHIEVEMENT_WARDROBE,
    ACHIEVEMENT_COUNT
};

enum { /* what is counted, in the order of the file: new ones only at the end */
    ACHIEVEMENTCOUNT_NONE = -1,
    ACHIEVEMENTCOUNT_KILL = 0, /* the first three: over all heroes */
    ACHIEVEMENTCOUNT_BOSS,
    ACHIEVEMENTCOUNT_CRAFT,
    ACHIEVEMENTCOUNT_LEVEL, /* the next five: the most that one hero had */
    ACHIEVEMENTCOUNT_MERCENARY,
    ACHIEVEMENTCOUNT_QUEST,
    ACHIEVEMENTCOUNT_GOLD,
    ACHIEVEMENTCOUNT_LOOK,
    ACHIEVEMENTCOUNT_MASTER_BOSS, /* over all heroes too; for the red fairy (fairy.h) */
    ACHIEVEMENTCOUNT_COUNT
};

typedef struct ACHIEVEMENT {
    const char *szTitle;
    const char *szText;
    const char *szStoreID; /* of the original, or NULL */
    int8_t      nCounter;  /* ACHIEVEMENTCOUNT_* */
    uint32_t    nGoal;     /* 1 without a counter */
    uint8_t     nImage;    /* IMGSYS_* */
    uint8_t     nLoc;
} ACHIEVEMENT;

const ACHIEVEMENT *ACHIEVEMENTS_Get(int nID);
int      ACHIEVEMENTS_IsUnlocked(int nID);
uint32_t ACHIEVEMENTS_GetProgress(int nID); /* 0..nGoal */
int      ACHIEVEMENTS_GetUnlockedCount(void);
uint32_t ACHIEVEMENTS_GetCount(int nCounter); /* ACHIEVEMENTCOUNT_* */
void     ACHIEVEMENTS_RaiseCount(int nCounter, uint32_t nCount); /* to at least nCount; into the file at once */

/* What happened */
void ACHIEVEMENTS_Unlock(int nID);
void ACHIEVEMENTS_OnItem(const struct ITEM *pItem); /* one goes into the bags */
void ACHIEVEMENTS_OnLook(void);                     /* a new one for the wardrobe */
void ACHIEVEMENTS_OnLevel(int nLevel);              /* of the hero */
void ACHIEVEMENTS_OnMoney(int64_t nMoney);
void ACHIEVEMENTS_OnCraft(void);
void ACHIEVEMENTS_OnQuestEnd(int nQuestID);
void ACHIEVEMENTS_OnEventEnd(int nEvent);
/* Whatever the running game shows to have been reached: after loading and saving */
void ACHIEVEMENTS_Check(void);

/* The file, ACHIEVEMENTS_FILE in the save folder. It is read when it is first needed and written with
 * each new achievement; the counts wait for ACHIEVEMENTS_Save. */
#define ACHIEVEMENTS_FILE "achievements.dat"
void ACHIEVEMENTS_Load(void); /* anew */
int  ACHIEVEMENTS_Save(void); /* when something changed; 0: it failed */

/* The notices still to be shown. Many at once become one with their number. */
int  ACHIEVEMENTS_TakeNotice(int *pnID, int *pnCount); /* 0: none. nCount > 1: nID is the last one */

#ifdef __cplusplus
}
#endif
#endif
