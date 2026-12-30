/* fairy.h - PORT: the fairies, small companions that float beside the hero. Nothing of it is in
 * the original.
 *
 * There are six, each earned in another way and each with one small bonus while it is out. One at
 * most is out. All of them collect things and give potions as well (autoassist.h), the way the
 * player has set it for this hero. What a hero has is in the save file; what the green, pink, violet and red one ask for is counted for all heroes
 * together (achievements.h), so all of them get these four. */
#ifndef INOTIA_GAME_CHAR_FAIRY_H
#define INOTIA_GAME_CHAR_FAIRY_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* In the order of the save file: new ones only at the end */
enum {
    FAIRY_NONE = -1,
    FAIRY_BLUE = 0, /* restores mana; a quest */
    FAIRY_GREEN,    /* more things drop; FAIRY_KILLS monsters */
    FAIRY_GOLD,     /* more money; for sale */
    FAIRY_PINK,     /* restores life; the end of the story */
    FAIRY_VIOLET,   /* more experience; FAIRY_ACHIEVEMENTS achievements */
    FAIRY_RED,      /* more damage; bosses in Master Mode */
    FAIRY_COUNT
};

#define FAIRY_KILLS        2000
#define FAIRY_ACHIEVEMENTS 15
#define FAIRY_RED_CHANCE   5  /* percent, from each boss in Master Mode */
#define FAIRY_RED_BOSSES   20 /* so many bring it for certain */
#define FAIRY_PRICE        150000

typedef struct FAIRYINFO {
    const char *szName;
    const char *szBonus;
    const char *szSource; /* how to get it */
} FAIRYINFO;

const FAIRYINFO *FAIRY_GetInfo(int nFairy);

void FAIRY_Initialize(void); /* a new game: none */
int  FAIRY_Has(int nFairy);
int  FAIRY_GetCount(void);
int  FAIRY_Give(int nFairy); /* with a message; the first one comes out. 0: it was there */
int  FAIRY_GetActive(void);  /* FAIRY_NONE */
void FAIRY_SetActive(int nFairy);
/* What all of them do, chosen in fairymenu.c: collect things (at first they do), and the potion they
 * give, an item or FAIRY_POTION_AUTO, which takes the one that fits best */
#define FAIRY_POTION_AUTO 0
int  FAIRY_IsLooting(void);
void FAIRY_SetLooting(int bOn);
int  FAIRY_GetPotion(void);
void FAIRY_SetPotion(int nItemID); /* what heals nobody: FAIRY_POTION_AUTO */
int  FAIRY_GetNextPotion(int nStep); /* 1 or -1 from the one now, round and round */
/* How far the hero is, 0..*pnGoal; *pnGoal is 1 for what is not counted */
int  FAIRY_GetProgress(int nFairy, int *pnGoal);
/* Gives what has been reached: after loading, saving and what counts */
void FAIRY_Check(void);
void FAIRY_OnKill(const CHAR *pDead); /* after the achievements have counted it */

/* ---- the bonuses */
int FAIRY_GetDamage(CHAR *pChar, const CHAR *pTarget, int nDamage);
int FAIRY_GetExperience(int nExperience);
int FAIRY_GetMoney(int nMoney);
int FAIRY_GetItemChance(void); /* per mille more */

/* ---- on the map */
/* It stays with the hero of the player, whoever is played. Once per frame of the game: */
void FAIRY_Process(void);
void FAIRY_Draw(void);    /* above the characters */
/* It flies to a thing on the ground. Returns the frames until it is there, 0 when none is out. */
int  FAIRY_Fetch(int nX, int nY);
int  FAIRY_GetPosition(int *pnX, int *pnY); /* as it is seen, map pixels; 0: none is out */

/* ---- a block of the save file, savegame.c. pBlock: the whole block or NULL */
#define FAIRY_SAVE_MAGIC 0x5946 /* "FY" */
int  FAIRY_Save(uint8_t *p); /* returns the size */
void FAIRY_Load(const uint8_t *pBlock);

#ifdef __cplusplus
}
#endif
#endif
