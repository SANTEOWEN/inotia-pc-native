/* char.h - the CHAR structure (hero, party members, NPCs and monsters) and
 * the types that hang off it. This is the only definition; everybody includes
 * this file.
 *
 * Layout: from the field accesses of CHAR_*, CHARSYSTEM_*, MONSTERAI_*,
 * SAVE_* and EVTSYSTEM_*. unk_<off> has no evidence yet. Offsets are those of
 * the arm64 original and hold on every 64-bit target. */
#ifndef INOTIA_GAME_CHAR_CHAR_H
#define INOTIA_GAME_CHAR_CHAR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#define CHAR_STATIC_ASSERT(cond) static_assert(cond, #cond)
#else
#define CHAR_STATIC_ASSERT(cond) _Static_assert(cond, #cond)
#endif

struct ITEM;
struct EFFECT;
struct CHAR;

/* CHAR.nState (CHAR_SetSituation) */
enum {
    CHAR_STATE_FREE     = 0, /* pool slot not in use */
    CHAR_STATE_NORMAL   = 1,
    CHAR_STATE_DYING    = 2,
    CHAR_STATE_DEAD     = 3,
    CHAR_STATE_FADE_IN  = 4,
    CHAR_STATE_FADE_OUT = 5,
    CHAR_STATE_6        = 6,
    CHAR_STATE_VANISH   = 7, /* fades out as well */
    CHAR_STATE_EVENT    = 8, /* PARTY_IncludeEvent, EVTSYSTEM */
    CHAR_STATE_REVIVE   = 9
};

/* CHAR.nType */
enum {
    CHAR_TYPE_PLAYER  = 0, /* nID unused, nClass is the CHARCLASSBASE row */
    CHAR_TYPE_MONSTER = 1, /* nID = MONDATABASE row */
    CHAR_TYPE_NPC     = 2  /* nID = NPCINFOBASE row */
};

/* CHAR.nTeam (CHAR_IsFriendly, CHAR_IsHostile) */
enum {
    CHAR_TEAM_PARTY   = 0,
    CHAR_TEAM_ENEMY   = 1,
    CHAR_TEAM_NEUTRAL = 2
};

/* CHARCLASSBASE rows */
enum {
    CHAR_CLASS_BLACKKNIGHT = 0,
    CHAR_CLASS_ASSASSIN    = 1,
    CHAR_CLASS_WARLOCK     = 2,
    CHAR_CLASS_PRIEST      = 3,
    CHAR_CLASS_RANGER      = 4,
    CHAR_CLASS_WARRIOR     = 5,
    CHAR_CLASS_COUNT       = 6
};

/* STATUSINFOBASE rows */
enum {
    CHAR_STAT_STR   = 0,
    CHAR_STAT_DEX   = 1,
    CHAR_STAT_VIT   = 2,
    CHAR_STAT_INT   = 3,
    CHAR_STAT_MEN   = 4,
    CHAR_STAT_COUNT = 5
};

/* Attribute ids (CHAR_GetAttr). Named where ITEMOPTINFOBASE or the reading
 * code says what they are; rates are per mille. */
enum {
    CHAR_ATTR_CRITICAL_RATE        = 0x00,
    CHAR_ATTR_CRITICAL_RESIST      = 0x01,
    CHAR_ATTR_CRITICAL_DMG_RESIST  = 0x02,
    CHAR_ATTR_CRITICAL_DMG         = 0x03,
    CHAR_ATTR_DAMAGE               = 0x04, /* physical */
    CHAR_ATTR_DAMAGE_RATE          = 0x05, /* added to 1000 */
    CHAR_ATTR_DAMAGE_RESIST        = 0x07,
    CHAR_ATTR_MAGIC_DAMAGE         = 0x08,
    CHAR_ATTR_MAGIC_DAMAGE_RATE    = 0x09, /* added to 1000 */
    CHAR_ATTR_MAGIC_RESIST         = 0x0b,
    CHAR_ATTR_EVASION_RATE         = 0x0c,
    CHAR_ATTR_EVASION              = 0x0d, /* one per DEX */
    CHAR_ATTR_HIT_RATE             = 0x0e,
    CHAR_ATTR_HIT                  = 0x0f, /* 4 per DEX or MEN */
    CHAR_ATTR_SIGHT                = 0x10, /* map cells */
    CHAR_ATTR_DEFENSE              = 0x11,
    CHAR_ATTR_WEAPON_BLOCK_RATE    = 0x13,
    CHAR_ATTR_SHIELD_BLOCK_RATE    = 0x14,
    CHAR_ATTR_ATTACK_SPEED         = 0x15, /* 1000 = normal */
    CHAR_ATTR_HP_REGEN             = 0x1c,
    CHAR_ATTR_MP_REGEN             = 0x1d,
    CHAR_ATTR_MAX_HP               = 0x1e,
    CHAR_ATTR_MAX_MP               = 0x1f,
    CHAR_ATTR_HP_ABSORB            = 0x21,
    CHAR_ATTR_ACT_RANGE            = 0x4b, /* added to ACTDATABASE nRange */
    CHAR_ATTR_AGGRO_REDUCTION      = 0x54,
    CHAR_ATTR_MOVE_SPEED           = 0x5b, /* pixels per frame */
    CHAR_ATTR_ATTACK_FRAME         = 0x5d, /* frames of the default attack */
    CHAR_ATTR_COOLTIME_RATE        = 0x5f, /* 1000 = normal */
    CHAR_ATTR_BEST_DAMAGE          = 0x71, /* the better of physical and magic damage */
    CHAR_ATTR_COUNT                = 0x73
};

/* CHAR.pEquip slots */
#define CHAR_EQUIP_WEAPON  5
#define CHAR_EQUIP_OFFHAND 6 /* shield or second weapon */
#define CHAR_EQUIP_COUNT   10

#define CHAR_SHORTCUT_COUNT 12
/* CHAR.aShortcutType */
enum {
    CHAR_SHORTCUT_NONE = 0,
    CHAR_SHORTCUT_ACT  = 1, /* ID = ACTDATABASE row */
    CHAR_SHORTCUT_ITEM = 2  /* ID = ITEMDATABASE row */
};

#define CHAR_COSTUME_PARTS  16 /* CHARACTERCOSTUMEGROUPBASE rows */
#define CHAR_NAME_SIZE      16
#define CHARSYSTEM_POOL_SIZE 100

/* CHAR.nDisplayType (CHAR_MakeDisplayInfo) */
#define CHAR_DISPLAY_UNKNOWN (-2) /* not worked out yet */
#define CHAR_DISPLAY_AREA    0    /* i_npc animation; nAreaType is an ANIMATIONAREABASE row */
#define CHAR_DISPLAY_ONEVIEW 1    /* one view, mirrored when facing right */
#define CHAR_DISPLAY_PALETTE 2    /* views per direction, whole-sprite palette from the monster/NPC row */
#define CHAR_DISPLAY_COSTUME 4    /* built from i_player costume parts; nDisplayInfo is its CHARACTERCOSTUMEBASE row */

/* CHAR.nFlags */
#define CHAR_FLAG_COMBAT 0x04
/* CHAR.nDisplayFlags */
#define CHAR_DISPLAYFLAG_HELMET 0x02 /* CHAR_SetShowHelmet; bits 2..4: MERCENARY/CHAR info, 3 bits, 7 at start */
/* CHAR.nTownFlags */
#define CHAR_TOWNFLAG_TOWN 0x02 /* town map: the unarmed stand and walk (ACT 1 and 3) */

/* A learned action or skill. Nodes of ACTPOOL, listed in CHAR.pActList. */
typedef struct ACT {
    uint16_t    nID;         /* +0 ACTDATABASE row */
    uint8_t     nLevel;      /* +2 */
    int16_t     nAnimation;  /* +4 ANIMATIONDEFINEBASE row, -1 none, -2 not looked up */
    uint8_t     nFrameCount; /* +6 frames of that animation */
    uint8_t     unk_7[9];    /* +7 [0] is set to 1, [1] and [2] to 0 */
    uint64_t    nNextTime;   /* +0x10 g_nGlobalCoolTimeCount at which it is ready again */
    struct ACT *pNext;       /* +0x18 */
} ACT;
CHAR_STATIC_ASSERT(offsetof(ACT, nNextTime) == 0x10);
CHAR_STATIC_ASSERT(sizeof(ACT) == 0x20);

/* An active buff. Nodes of BUFFPOOL, listed in CHAR.pBuffList. */
typedef struct BUFF {
    uint16_t       nID;       /* +0 BUFFDATABASE row */
    int16_t        nDuration; /* +2 frames */
    int16_t        nFrame;    /* +4 */
    int32_t        nLevel;    /* +8 */
    uint8_t        nStack;    /* +0xc */
    struct CHAR   *pCaster;   /* +0x10 */
    struct EFFECT *pEffect;   /* +0x18 */
    struct BUFF   *pNext;     /* +0x20 */
} BUFF;
CHAR_STATIC_ASSERT(offsetof(BUFF, pNext) == 0x20);

/* An active state (stun, poison, ...). Nodes of CHARSTATEPOOL, listed in
 * CHAR.pStateList; CHAR.nStateMask has the bit of each. */
typedef struct CHARSTATE {
    uint8_t           nID;       /* +0 CHARACTERSTATEBASE row */
    int16_t           nDuration; /* +2 frames */
    int16_t           nFrame;    /* +4 */
    int16_t           unk_6;     /* +6 -1 at first */
    struct CHAR      *pCaster;   /* +8 */
    struct CHARSTATE *pNext;     /* +0x10 */
} CHARSTATE;
CHAR_STATIC_ASSERT(offsetof(CHARSTATE, pNext) == 0x10);
#define CHARSTATE_SUMMONED 7 /* pCaster is the summoner */

/* One step of a path, in 8-pixel units. Nodes of PATHPOOL, listed in
 * CHAR.pPath. */
typedef struct PATH {
    int16_t      nX;
    int16_t      nY;
    struct PATH *pNext; /* +8 */
} PATH;
CHAR_STATIC_ASSERT(offsetof(PATH, pNext) == 8);

/* Where a character is heading. */
typedef struct CHARDEST {
    uint8_t bTarget;   /* +0 1: follows CHAR.pTarget, 0: a fixed place */
    int16_t nX;        /* +2 pixels */
    int16_t nY;        /* +4 */
    uint8_t nDistance; /* +6 stop this close */
} CHARDEST;

/* A skill of a monster (MONSKILLBASE row unpacked by MONSTERAI_Init). */
typedef struct MONSTERSKILL {
    uint8_t  unk_0;      /* +0 cleared */
    uint8_t  nAIType;    /* +1 MONSKILLBASE nAIType, 0xff = unused entry */
    uint16_t nActID;     /* +2 */
    uint8_t  aParam[3];  /* +4 MONSKILLBASE nParam2..nParam4 */
    uint8_t  unk_7;
} MONSTERSKILL;
#define MONSTERAI_SKILL_COUNT 7

struct CHAR;
typedef int (*MONSTERAI_CombatProc)(struct CHAR *pChar);
typedef void (*CHAR_MoveProc)(struct CHAR *pChar);

/* AI part of a character (MONSTERAI_Init clears it). */
typedef struct CHARAI {
    uint8_t              bCombat;      /* +0x358 */
    uint8_t              nSkillCount;  /* +0x359 */
    MONSTERAI_CombatProc pfnCombat;    /* +0x360 monsters: CHAR_ProcessNormalAIOnCombat */
    MONSTERSKILL         aSkill[MONSTERAI_SKILL_COUNT]; /* +0x368 */
    uint8_t              nUsage;       /* +0x3a0 bits 0..3 skill usage, 4..7 auto attack */
    int8_t               nSkillStart;  /* +0x3a1 MONSKILLBASE row, negative none */
    int32_t              nLifeMark;    /* +0x3a4 life when last checked */
    int32_t              nCombatTime;  /* +0x3a8 CS_knlCurrentTime when combat began */
    int32_t              aRepeat[7];   /* +0x3ac CHAR_AddAIRepeatCount */
} CHARAI;

/* 0x430 bytes; CHARSYSTEM_pPool has CHARSYSTEM_POOL_SIZE of them. */
typedef struct CHAR {
    uint8_t  nState;      /* +0 CHAR_STATE_* */
    uint8_t  nStateFrame; /* +1 frames since nState was set */
    int16_t  nX;          /* +2 pixels */
    int16_t  nY;          /* +4 */
    uint8_t  nDirection;  /* +6 DIR_* */
    int8_t   nDirection3; /* +7 second direction, picks the view of three-view animations (UTIL_GetDirectionFrameEx) */
    uint8_t  unk_8;
    int8_t   nType;       /* +9 CHAR_TYPE_* */
    uint16_t nID;         /* +0xa table row for monsters and NPCs */
    uint8_t  nFlags;      /* +0xc CHAR_FLAG_* */
    int8_t   nClass;      /* +0xd CHARCLASSBASE row; 2 for NPCs, NPCABILITYBASE may change it */
    uint8_t  nLevel;      /* +0xe */
    int32_t  unk_10;      /* +0x10 0 */

    /* attributes, see CHAR_GetAttr */
    uint8_t  aAttrUpdated[16];       /* +0x14 bit per attribute: aAttr is current */
    int32_t  aAttr[CHAR_ATTR_COUNT]; /* +0x24 */
    int32_t  nLife;                  /* +0x1f0 */
    int32_t  nMana;                  /* +0x1f4 */
    struct ITEM *pEquip[CHAR_EQUIP_COUNT]; /* +0x1f8 */
    BUFF    *pBuffList;              /* +0x248 */

    /* stats: the sum of the four, see CHAR_GetStat */
    int8_t   aStatBase[CHAR_STAT_COUNT];  /* +0x250 */
    int16_t  aStatMain[CHAR_STAT_COUNT];  /* +0x256 from levels and points */
    int8_t   aStatBonus[CHAR_STAT_COUNT]; /* +0x260 */
    int16_t  aStatSub[CHAR_STAT_COUNT];   /* +0x266 from equipment, skills and buffs */
    uint8_t  nCalculateStat;              /* +0x270 bit per stat: aStatSub is out of date */

    /* what it is doing */
    struct CHAR *pTarget;        /* +0x278 */
    ACT     *pAction;            /* +0x280 current action */
    struct CHAR *pNextTarget;    /* +0x288 */
    ACT     *pNextAction;        /* +0x290 */
    int8_t   nActFrame;          /* +0x298 */
    int8_t   nAniFrame;          /* +0x299 */
    uint8_t  bActFrameNew;       /* +0x29a CHAR_SetFrameNum */
    int8_t   nActHitCount;       /* +0x29b */
    uint8_t  unk_29c;            /* +0x29c */
    ACT     *pActList;           /* +0x2a0 learned actions */
    ACT     *pDefaultAttack;     /* +0x2a8 */
    uint16_t nSkillOpen;         /* +0x2b0 bit per skill, 0xffff all */
    uint8_t  aSkillGrade[16];    /* +0x2b2 by SKILLTRAINBASE +9: bits 1..4 max level, 5..7 grade */

    uint64_t   nStateMask;       /* +0x2c8 bit per CHARSTATE */
    CHARSTATE *pStateList;       /* +0x2d0 */
    struct EFFECT *pEffectList;  /* +0x2d8 */

    /* movement */
    uint8_t  bWaitCoord;         /* +0x2e0 1: first walk to a multiple of 8 (CHAR_MoveOnWaitCoord) */
    uint8_t  bOnWater;           /* +0x2e1 half speed, drawn 3 pixels lower without a shadow */
    CHARDEST dest;               /* +0x2e2 */
    PATH    *pPath;              /* +0x2f0 */
    uint8_t  unk_2f8[2];
    uint8_t  nControl;           /* +0x2fa 0 the player steers it, 1 AI, 2 event */
    uint8_t  unk_2fb;            /* +0x2fb 0 */
    int64_t  aActParam[2];       /* +0x300 scratch of some skills (y | x << 16) */
    uint8_t  nEventState;        /* +0x310 EVTSYSTEM; 0 at first */
    uint8_t  nTeam;              /* +0x311 CHAR_TEAM_*; +2 after CHAR_Initialize */
    int8_t   nDisplayType;       /* +0x312 CHAR_DISPLAY_*; use CHAR_GetDisplayType */
    int16_t  nDisplayInfo;       /* +0x314 use CHAR_GetDisplayInfo */
    uint8_t  unk_316;            /* +0x316 0 */

    /* progress */
    int64_t  nExperience;        /* +0x318 */
    int64_t  nNextExperience;    /* +0x320 0 = not worked out */
    uint8_t  nSkillPoint;        /* +0x328 */
    uint16_t nStatusPoint;       /* +0x32a */
    uint16_t nMapID;             /* +0x32c */
    uint8_t  aShortcutType[CHAR_SHORTCUT_COUNT]; /* +0x32e */
    uint16_t aShortcutID[CHAR_SHORTCUT_COUNT];   /* +0x33a */
    int8_t   nMercenarySlot;     /* +0x352 -1 none */
    int8_t   unk_353;            /* +0x353 -1 */
    uint8_t  bActionPending;     /* +0x354 walking up to the target of pNextAction */
    uint8_t  nInfoState;         /* +0x355 mark over the head, 0 = to be worked out */

    CHARAI   ai;                 /* +0x358 */
    uint8_t  bSkillSheet;        /* +0x3c8 cleared by CHAR_LearnMonSkillSheet */
    uint8_t  unk_3c9[3];

    /* looks */
    uint8_t  nDisplayFlags;      /* +0x3cc CHAR_DISPLAYFLAG_* */
    uint8_t  bHit;               /* +0x3cd bit 0: flash once */
    int8_t   nAreaType;          /* +0x3ce ANIMATIONAREABASE or ANIMATIONTYPEBASE row, -1 none */
    int8_t   aCostumePiece[CHAR_COSTUME_PARTS];    /* +0x3cf -1 none */
    int16_t  aCostumePalette[CHAR_COSTUME_PARTS];  /* +0x3e0 -1 none */
    CHAR_MoveProc pfnMoveEnd;    /* +0x400 called when a path ends */
    uint8_t  unk_408;            /* +0x408 0xff */
    uint8_t  nAIWait;            /* +0x409 */
    struct CHAR *pForcedTarget;  /* +0x410 target of the next action, used once */
    int8_t   nColorRate;         /* +0x418 COLORRATEBASE row, -1 none */
    uint8_t  nTownFlags;         /* +0x419 CHAR_TOWNFLAG_* */
    char     szName[CHAR_NAME_SIZE]; /* +0x41a */
    uint8_t  unk_42a[6];
} CHAR;

CHAR_STATIC_ASSERT(offsetof(CHAR, nID) == 0xa);
CHAR_STATIC_ASSERT(offsetof(CHAR, nLevel) == 0xe);
CHAR_STATIC_ASSERT(offsetof(CHAR, aAttrUpdated) == 0x14);
CHAR_STATIC_ASSERT(offsetof(CHAR, aAttr) == 0x24);
CHAR_STATIC_ASSERT(offsetof(CHAR, nLife) == 0x1f0);
CHAR_STATIC_ASSERT(offsetof(CHAR, pEquip) == 0x1f8);
CHAR_STATIC_ASSERT(offsetof(CHAR, pBuffList) == 0x248);
CHAR_STATIC_ASSERT(offsetof(CHAR, aStatBase) == 0x250);
CHAR_STATIC_ASSERT(offsetof(CHAR, aStatMain) == 0x256);
CHAR_STATIC_ASSERT(offsetof(CHAR, aStatBonus) == 0x260);
CHAR_STATIC_ASSERT(offsetof(CHAR, aStatSub) == 0x266);
CHAR_STATIC_ASSERT(offsetof(CHAR, nCalculateStat) == 0x270);
CHAR_STATIC_ASSERT(offsetof(CHAR, pTarget) == 0x278);
CHAR_STATIC_ASSERT(offsetof(CHAR, nActFrame) == 0x298);
CHAR_STATIC_ASSERT(offsetof(CHAR, pActList) == 0x2a0);
CHAR_STATIC_ASSERT(offsetof(CHAR, nSkillOpen) == 0x2b0);
CHAR_STATIC_ASSERT(offsetof(CHAR, aSkillGrade) == 0x2b2);
CHAR_STATIC_ASSERT(offsetof(CHAR, nStateMask) == 0x2c8);
CHAR_STATIC_ASSERT(offsetof(CHAR, bWaitCoord) == 0x2e0);
CHAR_STATIC_ASSERT(offsetof(CHAR, dest) == 0x2e2);
CHAR_STATIC_ASSERT(offsetof(CHAR, dest) + offsetof(CHARDEST, nDistance) == 0x2e8);
CHAR_STATIC_ASSERT(offsetof(CHAR, pPath) == 0x2f0);
CHAR_STATIC_ASSERT(offsetof(CHAR, nControl) == 0x2fa);
CHAR_STATIC_ASSERT(offsetof(CHAR, aActParam) == 0x300);
CHAR_STATIC_ASSERT(offsetof(CHAR, nTeam) == 0x311);
CHAR_STATIC_ASSERT(offsetof(CHAR, nDisplayInfo) == 0x314);
CHAR_STATIC_ASSERT(offsetof(CHAR, nExperience) == 0x318);
CHAR_STATIC_ASSERT(offsetof(CHAR, nSkillPoint) == 0x328);
CHAR_STATIC_ASSERT(offsetof(CHAR, nMapID) == 0x32c);
CHAR_STATIC_ASSERT(offsetof(CHAR, aShortcutType) == 0x32e);
CHAR_STATIC_ASSERT(offsetof(CHAR, aShortcutID) == 0x33a);
CHAR_STATIC_ASSERT(offsetof(CHAR, nMercenarySlot) == 0x352);
CHAR_STATIC_ASSERT(offsetof(CHAR, nInfoState) == 0x355);
CHAR_STATIC_ASSERT(offsetof(CHAR, ai) == 0x358);
CHAR_STATIC_ASSERT(offsetof(CHAR, ai) + offsetof(CHARAI, aSkill) == 0x368);
CHAR_STATIC_ASSERT(offsetof(CHAR, ai) + offsetof(CHARAI, nUsage) == 0x3a0);
CHAR_STATIC_ASSERT(offsetof(CHAR, ai) + offsetof(CHARAI, aRepeat) == 0x3ac);
CHAR_STATIC_ASSERT(offsetof(CHAR, nDisplayFlags) == 0x3cc);
CHAR_STATIC_ASSERT(offsetof(CHAR, aCostumePiece) == 0x3cf);
CHAR_STATIC_ASSERT(offsetof(CHAR, aCostumePalette) == 0x3e0);
CHAR_STATIC_ASSERT(offsetof(CHAR, pfnMoveEnd) == 0x400);
CHAR_STATIC_ASSERT(offsetof(CHAR, pForcedTarget) == 0x410);
CHAR_STATIC_ASSERT(offsetof(CHAR, szName) == 0x41a);
CHAR_STATIC_ASSERT(sizeof(CHAR) == 0x430);

#ifdef __cplusplus
}
#endif
#endif
