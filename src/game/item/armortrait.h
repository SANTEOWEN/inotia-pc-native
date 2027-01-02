/* armortrait.h - PORT: the attributes that the armour sellers put onto armour. A piece holds one, of level 1 to 5;
 * how high it can go depends on the level of the piece. It costs gold and materials that monsters of about that level
 * drop, a material of its own for each kind of piece, which comes from two parts of the world, from level 4 on also
 * the sigils of bosses, and for the last one the cores of the elemental trials. What several pieces have adds up. Nothing here is in the original. */
#ifndef INOTIA_GAME_ITEM_ARMORTRAIT_H
#define INOTIA_GAME_ITEM_ARMORTRAIT_H

#include <stddef.h>

#include "game/char/char.h"
#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* saves hold these numbers */
    ARMORTRAIT_STONE,  /* less damage */
    ARMORTRAIT_HEART,  /* more life */
    ARMORTRAIT_MEND,   /* heals all the time */
    ARMORTRAIT_THORNS, /* damage to who hits */
    ARMORTRAIT_WARD,   /* less damage from bosses */
    ARMORTRAIT_STAND,  /* less damage below 30% of the life */
    ARMORTRAIT_GEM,    /* gems give more */
    ARMORTRAIT_FOCUS,  /* skills are ready sooner */
    ARMORTRAIT_COUNT
};

#define ARMORTRAIT_LEVELS     5
#define ARMORTRAIT_TIERS      5 /* kinds of material, for each 20 levels of the armour */
#define ARMORTRAIT_TIER_STEP  20
#define ARMORTRAIT_SIGIL      ARMORTRAIT_TIERS /* the material of the bosses */
#define ARMORTRAIT_PIECE      (ARMORTRAIT_SIGIL + 1) /* and on: those of ARMORPIECE_* */
#define ARMORTRAIT_MATERIALS  (ARMORTRAIT_PIECE + ARMORPIECE_COUNT)
#define ARMORTRAIT_STUFF      4 /* kinds of material for one level */

enum { /* saves hold items in this order: new ones only at the end */
    ARMORPIECE_HELM,
    ARMORPIECE_GLOVES,
    ARMORPIECE_CLOAK,
    ARMORPIECE_BODY,
    ARMORPIECE_SHOES,
    ARMORPIECE_SHIELD,
    ARMORPIECE_COUNT
};

typedef struct ARMORTRAIT {
    const char *szName;
    const char *szText;
    uint8_t     nStep;    /* per mille for each level */
    uint16_t    nMax;     /* ... of all pieces together */
    uint8_t     nElement; /* whose core the last level takes */
} ARMORTRAIT;

typedef struct ARMORTRAITCOST {
    int nGold;
    int nStuff; /* so many of these: */
    struct {
        int nItemID, nCount;
    } aStuff[ARMORTRAIT_STUFF];
} ARMORTRAITCOST;

const ARMORTRAIT *ARMORTRAIT_GetInfo(int nTrait);
const char *ARMORTRAIT_GetText(int nText); /* behind MEMORYTEXT_ARMOR; NULL: no such text */

/* ---- rows, once the tables are loaded ---- */
void ARMORTRAIT_Create(void); /* after those of trial.h */
void ARMORTRAIT_Destroy(void);
void ARMORTRAIT_CreateTask(void); /* what the sellers offer */
void ARMORTRAIT_DestroyTask(void);

int  ARMORTRAIT_GetItemID(int nMaterial); /* ITEMDATABASE, -1 none */
int  ARMORTRAIT_GetItemIcon(int nItemID); /* TRIALICON_*, -1: not one of these */

/* ---- pieces ---- */
int  ARMORTRAIT_IsArmor(const ITEM *pItem);          /* it can have one */
int  ARMORTRAIT_FromItem(const ITEM *pItem, int *pnLevel); /* -1 none; pnLevel may be NULL */
int  ARMORTRAIT_GetMaxLevel(const ITEM *pItem);
int  ARMORTRAIT_GetPiece(const ITEM *pItem); /* ARMORPIECE_*, -1: no armour */
int  ARMORTRAIT_GetPieceOfMap(int nMapID);   /* whose material the monsters there have, -1 none */
const char *ARMORTRAIT_GetPlaces(int nPiece); /* in a few words */
int  ARMORTRAIT_GetTier(int nLevel); /* 0..ARMORTRAIT_TIERS - 1, for armour and for monsters */
/* The level that pItem would get next; the first one when it has another attribute */
int  ARMORTRAIT_GetNextLevel(const ITEM *pItem, int nTrait);
int  ARMORTRAIT_GetCost(const ITEM *pItem, int nTrait, ARMORTRAITCOST *pCost); /* 0: no level is left */
int  ARMORTRAIT_CanPay(const ARMORTRAITCOST *pCost);
int  ARMORTRAIT_Put(ITEM *pItem, int nTrait, int nLevel); /* without paying */
int  ARMORTRAIT_Enhance(ITEM *pItem, int nTrait); /* 0: not possible */

/* ---- at work ---- */
int  ARMORTRAIT_GetValue(const CHAR *pChar, int nTrait); /* per mille, of all that it wears */
void ARMORTRAIT_ChangeAttr(CHAR *pChar, int nAttr);
void ARMORTRAIT_ResetAttr(CHAR *pChar); /* it wears something else */
int  ARMORTRAIT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage);
void ARMORTRAIT_OnHurt(CHAR *pTarget, CHAR *pChar);
void ARMORTRAIT_OnGem(int nLife, int nMana, int bRate); /* what a gem gives; bRate: nMana is percent, as nLife */
void ARMORTRAIT_OnDrop(const CHAR *pMonster);
void ARMORTRAIT_Process(void); /* once a frame of the game */

#ifdef __cplusplus
}
#endif
#endif
