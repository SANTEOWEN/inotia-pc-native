/* element.h - PORT: the thirteen elements. A weapon can have one; then some of its blows set off what the
 * element does. Each has a tree of talents with three branches. They belong to the player and count for
 * everybody in the party who has such a weapon. Points, materials and recipes come from the trial of the
 * element (event/trial.h). Six elements are options of the original, seven are new; all names and talents
 * are invented. */
#ifndef INOTIA_GAME_CHAR_ELEMENT_H
#define INOTIA_GAME_CHAR_ELEMENT_H

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h"
#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* in the order of the save file and, one higher, of WEAPONFX_* */
    ELEMENT_FIRE, ELEMENT_FREEZE, ELEMENT_WIND, ELEMENT_DIVINE, ELEMENT_DARKNESS, ELEMENT_POISON, ELEMENT_CALM,
    ELEMENT_BLOOD, ELEMENT_LIGHTNING, ELEMENT_MOON, ELEMENT_SOUL, ELEMENT_NATURE, ELEMENT_HELL, ELEMENT_COUNT
};

/* What a talent does. nValue is percent where nothing else is said. "It": what the element sets off */
enum {
    ELEMENTKIND_CHANCE,   /* it comes more often */
    ELEMENTKIND_POWER,    /* it does more damage */
    ELEMENTKIND_REACH,    /* cells more around the target */
    ELEMENTKIND_SPLASH,   /* of a usual blow, for those beside the target */
    ELEMENTKIND_JUMP,     /* so many more enemies */
    ELEMENTKIND_DOT,      /* of a usual blow, each second as long as the mark is there */
    ELEMENTKIND_TIME,     /* seconds more for the mark */
    ELEMENTKIND_EXPOSE,   /* more damage to those with the mark */
    ELEMENTKIND_WEAKEN,   /* those with the mark do less */
    ELEMENTKIND_STUN,     /* chance */
    ELEMENTKIND_LEECH,    /* of its damage heals */
    ELEMENTKIND_LIFEKILL, /* of the life, for each kill */
    ELEMENTKIND_MANA,     /* of the mana, each time */
    ELEMENTKIND_MANAKILL,
    ELEMENTKIND_CHAIN,    /* chance: a kill sets it off */
    ELEMENTKIND_CRIT,     /* chance: double damage */
    ELEMENTKIND_TWICE,    /* chance: a second time */
    ELEMENTKIND_NOVA,     /* each time after so many blows */
    ELEMENTKIND_GUARD,    /* less damage */
    ELEMENTKIND_SHIELD,   /* less damage for some seconds afterwards */
    ELEMENTKIND_THORNS,   /* of a usual blow for who hits */
    ELEMENTKIND_SURVIVE,  /* seconds until it works again */
    ELEMENTKIND_PARTY,    /* of the life, for everybody */
    ELEMENTKIND_REGEN,    /* of the life, every 5 seconds */
    ELEMENTKIND_RAGE,     /* more damage below half of the life */
    ELEMENTKIND_EXECUTE,  /* ... to those who are nearly dead */
    ELEMENTKIND_OPENER,   /* ... to those who are unhurt */
    ELEMENTKIND_BOSS,
    ELEMENTKIND_MIGHT,    /* ... always */
    ELEMENTKIND_SPREAD,   /* 1: the mark goes on to others when its bearer falls */
    ELEMENTKIND_COUNT
};

#define ELEMENT_BRANCHES 3
#define ELEMENT_NODES    6 /* of a branch: 1, 2, 2 and 1 on its four rings */
#define ELEMENT_TALENTS  (ELEMENT_BRANCHES * ELEMENT_NODES)
#define ELEMENT_RINGS    4
#define ELEMENT_POINTS   30 /* so many in all; a whole tree would need 42 */

typedef struct ELEMENTTALENT {
    const char *szName;
    uint8_t     nKind;
    uint8_t     nStep; /* the value of a rank */
} ELEMENTTALENT;

typedef struct ELEMENTMONSTER {
    const char *szName;
    uint16_t    nLook;    /* the row of MONDATABASE that it is a copy of */
    int16_t     nPalette; /* another one than that has, ELEMENT_OWN_PALETTE none */
    uint8_t     bTint;    /* in the colours of the element */
} ELEMENTMONSTER;
#define ELEMENT_OWN_PALETTE (-2)

typedef struct ELEMENTINFO {
    const char *szName;
    const char *szStrike; /* what it sets off */
    const char *szMarked; /* who has been hit by it is so for some seconds */
    const char *szText;
    uint8_t     nOption;  /* ITEMOPTINFOBASE */
    uint8_t     nChance;  /* per mille: what the recipe gives */
    uint16_t    nRate;    /* percent of a usual blow */
    uint8_t     nReach;   /* cells around the target, 0 only the target */
    int8_t      nBuff;    /* BUFFDATABASE, -1 none */
    uint8_t     aBase[2][2]; /* ELEMENTKIND_* and value that it has without any talent */
    const char *aszBranch[ELEMENT_BRANCHES];
    ELEMENTTALENT aTalent[ELEMENT_TALENTS];
    /* ---- its trial ---- */
    const char *aszMaterial[2][2]; /* of the monsters and of the bosses: name, description */
    ELEMENTMONSTER aMonster[4];    /* two usual ones, the bosses of the fifth and of the tenth wave */
    uint8_t     aaGround[3][3];    /* RGB, dark to light; all 0: as it is */
} ELEMENTINFO;

const ELEMENTINFO *ELEMENT_GetInfo(int nElement);

/* Texts behind those of the files, MEMORYTEXT_ELEMENTS + nElement * ELEMENTTEXT_COUNT + ... */
enum { ELEMENTTEXT_NAME, ELEMENTTEXT_RECIPE, ELEMENTTEXT_MATERIAL, /* two, and then their descriptions */
       ELEMENTTEXT_MATERIAL_DESC = ELEMENTTEXT_MATERIAL + 2, ELEMENTTEXT_MONSTER = ELEMENTTEXT_MATERIAL_DESC + 2,
       ELEMENTTEXT_COUNT = ELEMENTTEXT_MONSTER + 4 };
const char *ELEMENT_GetText(int nText); /* NULL: no such text */

/* ---- options and weapons ---- */
void ELEMENT_CreateOptions(void); /* rows for the new ones, once the tables are loaded */
void ELEMENT_DestroyOptions(void);
int  ELEMENT_FromOption(int nOptionID);  /* -1 none */
int  ELEMENT_FromItem(const ITEM *pItem); /* -1 none */
int  ELEMENT_GetChance(const CHAR *pChar, int nElement); /* per mille, of all that it wears */

/* ---- learning ---- */
int  ELEMENT_GetRing(int nTalent);    /* 0..ELEMENT_RINGS - 1 */
int  ELEMENT_GetNeed(int nRing);      /* ranks in the branch before it opens */
int  ELEMENT_GetMaxRank(int nTalent); /* 1..3 */
int  ELEMENT_GetRank(int nElement, int nTalent);
int  ELEMENT_GetSpent(int nElement, int nBranch); /* ranks; nBranch -1: all */
int  ELEMENT_GetPoints(int nElement); /* not spent */
void ELEMENT_AddPoints(int nElement, int nPoints);
int  ELEMENT_IsOpen(int nElement, int nTalent);
int  ELEMENT_CanLearn(int nElement, int nTalent);
int  ELEMENT_Learn(int nElement, int nTalent); /* 0: not possible */
void ELEMENT_Reset(int nElement);              /* gives all points back */
int  ELEMENT_GetValue(int nElement, int nKind); /* of all ranks, and what it has without them */
void ELEMENT_Describe(int nElement, int nTalent, int nRank, char *szText, size_t nSize);

void ELEMENT_Initialize(void); /* a new game */
#define ELEMENT_SAVE_MAGIC     0x5445 /* "ET" */
#define ELEMENT_SAVE_MAGIC_OLD 0x5446 /* "FT": only Fire, with five talents; its points come back */
#define ELEMENT_SAVE_SIZE      (4 + ELEMENT_COUNT * (1 + ELEMENT_TALENTS))
int  ELEMENT_Save(uint8_t *p);
void ELEMENT_Load(const uint8_t *pBlock, const uint8_t *pOld); /* NULL: an older save */

/* ---- in a fight ---- */
int  ELEMENT_OnBlow(CHAR *pChar, CHAR *pTarget, int nNormal); /* 0: no element of ours, as in the original */
int  ELEMENT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage);
void ELEMENT_OnHurt(CHAR *pTarget, CHAR *pChar); /* pChar has hit it */
void ELEMENT_OnKill(CHAR *pChar, const CHAR *pTarget);
void ELEMENT_Strike(CHAR *pChar, CHAR *pTarget, int nElement, int nNormal);
int  ELEMENT_IsMarked(const CHAR *pTarget, int nElement);
void ELEMENT_Forget(const CHAR *pChar); /* it dies or goes away; NULL: everybody */
void ELEMENT_Process(void);             /* once a frame of the game */

/* ---- what is seen of it (elementfx.c) ---- */
void ELEMENTFX_Add(int nElement, int nX, int nY, int nReach, int bSign); /* on the map */
void ELEMENTFX_AddMark(int nElement, const CHAR *pTarget); /* each frame that the mark is there */
void ELEMENTFX_Clear(void);
void ELEMENTFX_Process(void);
void ELEMENTFX_Draw(void);

#ifdef __cplusplus
}
#endif
#endif
