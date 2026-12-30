/* bossparry.h - PORT: bosses announce blows that the player can parry. In Master Mode they are the ones
 * that bring a stun, burn or poison. Nothing here is in the original.
 *
 * Every few seconds a boss winds up for its usual attack: it stands with its weapon back for
 * BOSSPARRY_WARN and the screen shows what is coming. The blow that ends this is the one that brings
 * it, so that the warning ends when it lands. Who has stepped out of its reach by then is not hit
 * (not from what flies). A parry in time breaks the stun off and leaves the boss open for a while:
 * it does nothing, takes more damage, and the first blow of the character the player steers is
 * critical. That is no CHARSTATE_STUN, to which the great bosses are immune.
 *
 * The skills of its own that stun (Shin's landshake, Cornette's stun attack, the hammer of Tindalrose
 * and others) are announced and parried in the same way, each time one is used. Here an ordinary
 * monster with such a skill counts too: the Dark Warrior.
 *
 * In Normal Mode a blow brings nothing with it, so that the mode is not harder than it was: what is
 * announced there is a usual blow, always one that can be parried, and as often as the random stuns
 * of Master Mode, so that a boss is not off guard more often either. */
#ifndef INOTIA_GAME_CHAR_BOSSPARRY_H
#define INOTIA_GAME_CHAR_BOSSPARRY_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* In frames of the game, 15 a second */
#define BOSSPARRY_WARN     15
#define BOSSPARRY_OPEN     45
#define BOSSPARRY_COOLTIME 75 /* after a parry at the wrong time. With 45, who only hammers the button parried 4 of 10 */
#define BOSSPARRY_DAMAGE   50 /* percent more while it is open */

enum { BOSSBLOW_STUN, BOSSBLOW_BURN, BOSSBLOW_POISON, BOSSBLOW_COUNT };

typedef struct BOSSPARRY {
    int16_t nWait;     /* frames until it winds up the next time */
    int16_t nWarn;     /* frames until the blow lands */
    int16_t nFlight;   /* it has struck; what it has sent out may take so long */
    int16_t nOpen;     /* parried: frames left */
    int16_t nParried;  /* frames since then, for the picture */
    uint8_t nBlow;     /* BOSSBLOW_* */
    uint8_t bStarted;
    uint8_t bWarns;
    uint8_t bStruck;
    uint8_t bLate;     /* its attack strikes in its first frame: that is put off */
    uint8_t bCounter;  /* parried, and the player has not hit it yet */
    uint8_t bSkill;    /* it winds up for a skill that stuns by itself */
    uint8_t bAround;   /* and that one hits everybody around it */
    CHAR   *pTarget;
} BOSSPARRY;

void BOSSPARRY_Reset(const CHAR *pChar);
int  BOSSPARRY_Process(CHAR *pChar); /* each frame. 1: it does nothing in this one */
int  BOSSPARRY_OnStrike(CHAR *pChar); /* the frame in which its action strikes. 1: into the air */
int  BOSSPARRY_Take(CHAR *pChar, const CHAR *pTarget); /* a blow hurt: the BOSSBLOW_* it brings or -1 */
int  BOSSPARRY_Press(void); /* the player parries. 1: in time */
int  BOSSPARRY_GetCoolTime(void); /* frames until the button works again */
int  BOSSPARRY_GetMissed(void);   /* frames since a parry that came to nothing */
int  BOSSPARRY_IsFight(void); /* a boss fights: the button is there */
/* A blow is about to be thrown. 1: it is the first one of the player after a parry, a critical one */
int  BOSSPARRY_TakeCounter(const CHAR *pChar, const CHAR *pTarget);
int  BOSSPARRY_HasStunSkill(const CHAR *pChar);
int  BOSSPARRY_CanWarn(const CHAR *pChar); /* 0: it has no attack to wind up for */
int  BOSSPARRY_GetDamage(const CHAR *pTarget, int nDamage);
const BOSSPARRY *BOSSPARRY_Get(const CHAR *pChar); /* NULL: nothing to show */

#ifdef __cplusplus
}
#endif
#endif
