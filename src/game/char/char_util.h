/* char_util.h - what the original repeats inline all over src/game/char. The
 * names are invented. */
#ifndef INOTIA_GAME_CHAR_CHAR_UTIL_H
#define INOTIA_GAME_CHAR_CHAR_UTIL_H

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"

#define ITEMCLASS_ONEHANDED 0x20 /* ITEMCLASSBASE nFlags, with those of item.h */

/* Rows of EXPRESSBASE */
enum {
    EXPRESS_NEXT_EXP_HERO    = 0,    /* level */
    EXPRESS_MAX_HP           = 1,    /* level */
    EXPRESS_NEXT_EXP_OTHER   = 2,    /* level */
    EXPRESS_KILL_EXP         = 3,
    EXPRESS_STATUS_POINT     = 4,    /* old level, new level */
    EXPRESS_SKILL_POINT      = 5,    /* old level, new level */
    EXPRESS_PARTY_MONSTER_HP = 6,    /* value, party size */
    EXPRESS_PARTY_MONSTER_DAMAGE = 7,
    EXPRESS_DAMAGE_REDUCE    = 8,    /* defense, level */
    EXPRESS_HP_REGEN         = 9,    /* level */
    EXPRESS_LEVEL_ABOVE      = 0xa,  /* level, level of the target: better hits */
    EXPRESS_LEVEL_BELOW      = 0xb,
    EXPRESS_DROP_CHANCE      = 0xd,  /* chance, level, level of the hero */
    EXPRESS_REST_COST        = 0x21, /* living members, level of the hero */
    EXPRESS_HEAL_ORDER       = 0x22, /* defense, level, fights, percent of life */
    EXPRESS_SKILL_LEVEL      = 0x23
};

static inline int EXPRESS_Calculate(int nRow, const int *aValue, int nCount)
{
    return CAL_Calculate(MEMORYTEXT_GetText_E(EXPRESSBASE_GET(nRow)->nExpr), aValue, nCount);
}

/* PORT: char_buff.c */
int CHAR_GetBuffUnitValue(const CHAR *pChar, const BUFF *pBuff, const BUFFUNITBASE_Record *pUnit);

/* ITEMCLASSBASE row of what is in the slot, -1 nothing */
static inline int CHAR_GetEquipClassID(const CHAR *pChar, int nSlot)
{
    const ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);

    return pItem != NULL ? ITEM_GetData(pItem)->nItemClass : -1;
}

static inline int CHAR_IsAttrPositive(CHAR *pChar, int nAttr)
{
    return CHAR_GetAttr(pChar, nAttr) > 0;
}

/* An attribute that is a chance per mille */
static inline int CHAR_RollAttr(CHAR *pChar, int nAttr)
{
    int nChance = CHAR_GetAttr(pChar, nAttr);

    return nChance > 0 && MATH_GetRandom(1, 999) < nChance;
}

/* Warlock and Priest hit with magic */
static inline int CHAR_IsMagicClass(const CHAR *pChar)
{
    return (pChar->nClass & 0xfe) == CHAR_CLASS_WARLOCK;
}

/* Those who carry costumes have an armed and an unarmed stand and walk. */
static inline int CHAR_GetTownActID(CHAR *pChar, int nActID)
{
    if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_COSTUME) {
        int bTown = (pChar->nTownFlags & CHAR_TOWNFLAG_TOWN) != 0;

        if (nActID == ACT_STAND || nActID == ACT_STAND_TOWN) {
            return bTown ? ACT_STAND_TOWN : ACT_STAND;
        }
        if (nActID == ACT_WALK || nActID == ACT_WALK_TOWN) {
            return bTown ? ACT_WALK_TOWN : ACT_WALK;
        }
    }
    return nActID;
}

/* no turning and no walking: gates, chests, big plants */
#define MONSTER_DRAWFLAG_PEACEFUL 0x01 /* fights only when it is hit */
#define MONSTER_DRAWFLAG_FIXED 0x02
#define MONSTER_DRAWFLAG_NO_SPLASH 0x200

static inline int CHAR_IsFixed(const CHAR *pChar)
{
    return pChar->nType == CHAR_TYPE_MONSTER &&
           (MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_DRAWFLAG_FIXED) != 0;
}

/* CHARSTATEs that keep one from walking: bits 0, 2, 3 and 8 */
#define CHAR_STATEMASK_NOMOVE 0x10dull

/* (nDirection + n) % 4 */
static inline int CHAR_TurnDirection(int nDirection, int n)
{
    return (nDirection + n) & 3;
}

/* The hero's values are checked against a hidden copy before they are read or
 * changed; a mismatch ends the program. */
void CHAR_CheckSecure(const CHAR *pChar);

#endif
