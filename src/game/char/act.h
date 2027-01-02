/* act.h - what the code knows about rows of ACTDATABASE and BUFFDATABASE. The pools
 * and lists are in game/item/act.h and buff.h, the formulas in game/sys/cal.h. */
#ifndef INOTIA_GAME_CHAR_ACT_H
#define INOTIA_GAME_CHAR_ACT_H

#include "game/char/char.h"
#include "game/data/tables.h"
#include "game/item/act.h"
#include "game/item/buff.h"
#include "game/sys/cal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ACT.nAnimation */
#define ACT_ANIMATION_NONE    (-1)
#define ACT_ANIMATION_UNKNOWN (-2)

/* ACTDATABASE rows every character has */
enum {
    ACT_STAND      = 0,
    ACT_STAND_TOWN = 1, /* weapon put away */
    ACT_WALK       = 2,
    ACT_WALK_TOWN  = 3,
    ACT_DIE        = 4
};

/* ACTDATABASE nType: whom it is for (also nType of CHAR_MakeTargetList) */
enum {
    ACT_TARGET_SELF   = 1,
    ACT_TARGET_ENEMY  = 2, /* the one it is started on */
    ACT_TARGET_AREA   = 3, /* everybody around a place */
    ACT_TARGET_HEAL   = 4, /* the weakest friend */
    ACT_TARGET_PARTY  = 5,
    ACT_TARGET_NEAR   = 6, /* the best enemy around */
    ACT_TARGET_AROUND = 7,
    ACT_TARGET_PICK   = 9, /* around an enemy that is chosen first */
    ACT_TARGET_SUMMON = 10, /* its own summoned monsters */
    ACT_TARGET_AREA2  = 11, /* like 3; for a projectile that has arrived in a circle */
    ACT_TARGET_OTHERS = 12, /* the party without itself */
    ACT_TARGET_OWN    = 13  /* like 1 */
};
/* ACTDATABASE nTarget: what follows it */
enum {
    ACT_NEXT_SAME    = 0, /* fight on after a fight, else stand */
    ACT_NEXT_AGAIN   = 1,
    ACT_NEXT_STAND   = 2,
    ACT_NEXT_ATTACK  = 3
};
enum { /* more ACTDATABASE rows */
    ACT_COMBO2        = 6, /* second and third blow of the default attack */
    ACT_COMBO3        = 7,
    ACT_DOUBLE_ATTACK = 0x13,
    ACT_WHIST         = 0x29,
    ACT_CHAIN_ATTACK  = 0x70, /* by the chance CHAR_ATTR_CHAIN_RATE */
    ACT_FALL          = 0x74  /* mercenaries die with it */
};

/* ACTDATABASE nFlags */
enum {
    ACT_FLAG_ATTACK  = 0x01, /* default attack */
    ACT_FLAG_SKILL   = 0x02, /* goes into the shortcut bar, has a cool time */
    ACT_FLAG_PASSIVE = 0x04,
    ACT_FLAG_REVEAL  = 0x08, /* one who is hidden shows up with it */
    ACT_FLAG_SHAKE   = 0x10  /* shakes the map */
};

enum { /* BUFFDATABASE rows with a meaning in the code (names invented) */
    BUFF_DEMON_SHIELD = 0x03, /* Demon's Shield: who blocks, parries or evades with it gets the next one */
    BUFF_DEMON_MANA   = 0x04, /* his mana comes back faster */
    BUFF_WHIST  = 0x11,
    BUFF_FROZEN = 0x4e, /* CHAR_Process does nothing else; heals three times the level per tick */
    BUFF_DOOM   = 0x50, /* kills when it ends */
    BUFF_BOMB   = 0x55
};

/* EFFECTINFOBASE rows */
#define EFFECT_MANA       0xc1  /* rises from who gets mana */
#define EFFECT_MANA_CROSS 0x10d /* the cross of Prayer of Recovery, in blue */

/* ACTUNITBASE nType (CHAR_ProcessActUnit); nAttr is its nBuffID */
enum {
    ACTUNIT_DAMAGE       = 0,
    ACTUNIT_MAGIC_DAMAGE = 1,
    ACTUNIT_BUFF         = 2,  /* gives the target the buff nBuffID */
    ACTUNIT_STATE        = 3,  /* a CHARSTATE */
    ACTUNIT_ATTR         = 4,  /* passive: changes the attribute nBuffID */
    ACTUNIT_HEAL         = 5,
    ACTUNIT_SUMMON       = 8,  /* a monster */
    ACTUNIT_SET_ATTR     = 10,
    ACTUNIT_RESET_ATTR   = 11,
    ACTUNIT_COOLTIME     = 12, /* a skill of the target is ready again */
    ACTUNIT_STAT         = 14, /* passive: changes the stat nBuffID */
    ACTUNIT_ACTION       = 15, /* makes the target do something */
    ACTUNIT_MANA_DRAIN   = 16,
    ACTUNIT_TAUNT        = 18
};

#ifdef __cplusplus
}
#endif
#endif
