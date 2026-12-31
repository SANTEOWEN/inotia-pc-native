/* firetalent.h - PORT: the talents of Fire. Weapons with the option Fire set off a burst around the
 * target; the talents make more of it. They belong to the player and count for everybody in the party
 * who has such a weapon. Points come from the elemental trial (event/trial.h). Nothing here is in the
 * original. */
#ifndef INOTIA_GAME_CHAR_FIRETALENT_H
#define INOTIA_GAME_CHAR_FIRETALENT_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* in the order of the save file */
    FIRETALENT_KINDLE, /* bursts more often */
    FIRETALENT_WIDE,   /* larger bursts */
    FIRETALENT_BURN,   /* whom a burst hits goes on burning */
    FIRETALENT_FUEL,   /* more damage to those who burn */
    FIRETALENT_CHAIN,  /* a kill may set off another burst */
    FIRETALENT_COUNT
};
#define FIRETALENT_RANKS 3

typedef struct FIRETALENTINFO {
    const char *szName;
    const char *szText;    /* with %s for the value of a rank */
    const char *aszValue[FIRETALENT_RANKS];
    int         nNeed;     /* the talent that must have a rank before, -1 none */
} FIRETALENTINFO;

const FIRETALENTINFO *FIRETALENT_GetInfo(int nTalent);
int  FIRETALENT_GetRank(int nTalent);
int  FIRETALENT_GetPoints(void); /* not spent */
void FIRETALENT_AddPoints(int nPoints);
int  FIRETALENT_IsOpen(int nTalent); /* the one before it is learned */
int  FIRETALENT_CanLearn(int nTalent);
int  FIRETALENT_Learn(int nTalent); /* 0: not possible */
void FIRETALENT_Reset(void);        /* gives all points back */

void FIRETALENT_Initialize(void); /* a new game */
#define FIRETALENT_SAVE_MAGIC 0x5446 /* "FT" */
int  FIRETALENT_Save(uint8_t *p);
void FIRETALENT_Load(const uint8_t *pBlock); /* NULL: an older save */

/* ---- in a fight ---- */
int  FIRETALENT_GetBurstChance(const CHAR *pChar); /* per mille, more than the weapon gives */
int  FIRETALENT_GetBurstReach(const CHAR *pChar); /* cells */
void FIRETALENT_OnBurst(CHAR *pChar, int nX, int nY); /* the picture */
void FIRETALENT_OnBurstHit(CHAR *pChar, CHAR *pTarget, int nNormal); /* nNormal: damage of a usual blow */
int  FIRETALENT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage);
void FIRETALENT_OnKill(CHAR *pChar, const CHAR *pTarget);
void FIRETALENT_Forget(const CHAR *pChar); /* it dies or goes away; NULL: everybody */
void FIRETALENT_Process(void);             /* once a frame of the game */

#ifdef __cplusplus
}
#endif
#endif
