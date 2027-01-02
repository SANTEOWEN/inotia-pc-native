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
struct UTILBOX;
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

/* PORT: the highest level, also that equipment may ask for. The original takes 105 for
 * both, from CONSTBASE rows 0 and 13. */
#define CHAR_LEVEL_MAX 120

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

/* CHAR.nControl */
enum {
    CHAR_CONTROL_PLAYER = 0,
    CHAR_CONTROL_AI     = 1,
    CHAR_CONTROL_EVENT  = 2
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
    CHAR_ATTR_DEFENSE_RATE         = 0x12, /* added to 1000 */
    CHAR_ATTR_WEAPON_BLOCK_RATE    = 0x13,
    CHAR_ATTR_SHIELD_BLOCK_RATE    = 0x14,
    CHAR_ATTR_ATTACK_SPEED         = 0x15, /* 1000 = normal */
    CHAR_ATTR_HP_REGEN             = 0x1c,
    CHAR_ATTR_MP_REGEN             = 0x1d,
    CHAR_ATTR_MAX_HP               = 0x1e,
    CHAR_ATTR_MAX_MP               = 0x1f,
    CHAR_ATTR_MANA_COST_RATE       = 0x20, /* 1000 = normal; less 0x53 */
    CHAR_ATTR_HP_ABSORB            = 0x21,
    CHAR_ATTR_LEFT_DAMAGE_RATE     = 0x34, /* second weapon: Assassin and Warrior */
    CHAR_ATTR_CHAIN_RATE           = 0x42,
    CHAR_ATTR_MULTISHOT_COUNT      = 0x43, /* of Multiple Shot */
    CHAR_ATTR_ACT_RANGE            = 0x4b, /* added to ACTDATABASE nRange */
    CHAR_ATTR_MANA_COST_CUT        = 0x53,
    CHAR_ATTR_AGGRO_REDUCTION      = 0x54,
    CHAR_ATTR_MOVE_SPEED           = 0x5b, /* pixels per frame */
    CHAR_ATTR_ITEM_CHANCE          = 0x5c, /* per mille more drops for the party */
    CHAR_ATTR_ATTACK_FRAME         = 0x5d, /* frames of the default attack */
    CHAR_ATTR_COOLTIME_RATE        = 0x5f, /* 1000 = normal */
    CHAR_ATTR_BEST_DAMAGE          = 0x71, /* the better of physical and magic damage */
    CHAR_ATTR_EXPERIENCE_RATE      = 0x72, /* percent more for the whole party */
    CHAR_ATTR_COUNT                = 0x73
};

/* CHAR.pEquip slots */
#define CHAR_EQUIP_BODY    3
#define CHAR_EQUIP_WEAPON  5
#define CHAR_EQUIP_OFFHAND 6 /* shield or second weapon */
#define CHAR_EQUIP_RING    8
#define CHAR_EQUIP_RING2   9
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
#define CHAR_FLAG_SKILL  0x01 /* a skill has begun and not struck yet */
#define CHAR_FLAG_COMBAT 0x04
/* CHAR.nDisplayFlags */
#define CHAR_DISPLAYFLAG_HELMET 0x02 /* CHAR_SetShowHelmet; bits 4..7: quality of a mercenary, 15 none */
/* CHAR.nTownFlags */
#define CHAR_TOWNFLAG_HARD 0x08 /* monster of a hard map */
#define CHAR_TOWNFLAG_LEFT 0x80 /* the blow in progress is that of the second weapon (or a doubled one) */
#define CHAR_TOWNFLAG_TOWN 0x02 /* town map: the unarmed stand and walk (ACT 1 and 3) */

/* A learned action or skill. Nodes of ACTPOOL, listed in CHAR.pActList. */
typedef struct ACT {
    uint16_t    nID;         /* +0 ACTDATABASE row */
    uint8_t     nLevel;      /* +2 */
    int16_t     nAnimation;  /* +4 ANIMATIONDEFINEBASE row, -1 none, -2 not looked up */
    uint8_t     nFrameCount; /* +6 frames of that animation */
    uint8_t     nUsage;      /* +7 how readily the AI uses it: 0 never, 1, 2 often */
    uint8_t     unk_8[8];    /* +8 [0] and [1] are set to 0 */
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
    int16_t           nBuffID;   /* +6 the buff that brought it, -1 none */
    struct CHAR      *pCaster;   /* +8 */
    struct CHARSTATE *pNext;     /* +0x10 */
} CHARSTATE;
CHAR_STATIC_ASSERT(offsetof(CHARSTATE, pNext) == 0x10);
/* CHARSTATE.nID, those with a special meaning in the code (names invented) */
enum {
    CHARSTATE_SLEEP    = 2,  /* ends when hurt */
    CHARSTATE_STUN     = 3,
    CHARSTATE_FEAR     = 4,  /* runs about */
    CHARSTATE_HIDDEN   = 5,  /* no target for the other side */
    CHARSTATE_SILENCE  = 6,  /* no skills */
    CHARSTATE_SUMMONED = 7,  /* pCaster is the summoner */
    CHARSTATE_NO_CHASE = 12, /* fights only who comes near */
    CHARSTATE_FORCED   = 13, /* must attack pCaster */
    CHARSTATE_IMMUNE   = 14, /* takes no damage */
    CHARSTATE_PROVOKED = 18, /* hates nobody but pCaster (CHAR_Taunt) */
    CHARSTATE_COUNT    = 19
};
#define CHARSTATE_BIT(nState) (1ull << (nState))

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
    uint8_t  nParam2;    /* +4 MONSKILLBASE */
    int8_t   nRepeat;    /* +5 0 = once per life, -1 = never */
    uint8_t  bUse;       /* +6 */
    uint8_t  unk_7;
} MONSTERSKILL;
#define MONSTERAI_SKILL_COUNT 7

struct CHAR;
typedef int (*MONSTERAI_CombatProc)(struct CHAR *pChar, int nMoment, ACT **ppAct);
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
    uint8_t  nCombo;      /* +8 which of the three blows of the default attack */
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
    uint8_t  bActStart;          /* +0x29c pAction was set in this frame */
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
    int16_t  nGenSlot;           /* +0x2f8 GENSYSTEM slot of a monster; written only */
    uint8_t  nControl;           /* +0x2fa CHAR_CONTROL_* */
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

/* The functions are in char_*.c. Unless noted, "Is..." and "Can..." return 1
 * or 0 and the others 1 when they did something. */

/* ---- basic accessors ----------------------------------------------------- */
void     CHAR_Initialize(CHAR *pChar);
void     CHAR_Destroy(CHAR *pChar);
void     CHAR_SetDefaultInfo(CHAR *pChar);
void     CHAR_SetSituation(CHAR *pChar, int nState);
int      CHAR_IsNormalDying(CHAR *pChar);
struct ITEM *CHAR_GetEquipItem(const CHAR *pChar, int nSlot);
void     CHAR_SetEquipItem(CHAR *pChar, int nSlot, struct ITEM *pItem);
void     CHAR_ResetEquipItem(CHAR *pChar, int nSlot);
void     CHAR_RemoveEquipItemAll(CHAR *pChar);
int      CHAR_GetExperience(const CHAR *pChar);
void     CHAR_SetExperience(CHAR *pChar, int nExperience);
int      CHAR_GetNextExperience(CHAR *pChar);
void     CHAR_SetNextExperience(CHAR *pChar, int nExperience);
int      CHAR_GetSkillPoint(const CHAR *pChar);
void     CHAR_SetSkillPoint(CHAR *pChar, int nPoint);
int      CHAR_GetStatusPoint(const CHAR *pChar);
void     CHAR_SetStatusPoint(CHAR *pChar, int nPoint);
const char *CHAR_GetName(const CHAR *pChar);
void     CHAR_SetName(CHAR *pChar, char *szName);
int      CHAR_GetMap(const CHAR *pChar);
void     CHAR_SetMap(CHAR *pChar, int nMapID);
int      CHAR_GetShortcutType(const CHAR *pChar, int nIndex);
void     CHAR_SetShortcutType(CHAR *pChar, int nIndex, int nType);
int      CHAR_GetShortcutID(const CHAR *pChar, int nIndex);
void     CHAR_SetShortcutID(CHAR *pChar, int nIndex, int nID);
int      CHAR_AddShortcut(CHAR *pChar, int nType, int nID);
int      CHAR_IsSkillOpen(const CHAR *pChar, int nIndex);
void     CHAR_SetSkillOpenOn(CHAR *pChar, int nIndex);
void     CHAR_SetSkillOpenOff(CHAR *pChar, int nIndex);
int      CHAR_IsSkillOpenAll(const CHAR *pChar);
void     CHAR_OpenAllSkill(CHAR *pChar);
void     CHAR_CloseAllSkill(CHAR *pChar);
int      CHAR_GetSkillUsage(const CHAR *pChar);
void     CHAR_SetSkillUsage(CHAR *pChar, int nUsage);
int      CHAR_GetAutoAttack(const CHAR *pChar);
void     CHAR_SetAutoAttack(CHAR *pChar, int nAutoAttack);
int      CHAR_GetActGrade(CHAR *pChar, int nActID);
int      CHAR_SetActGrade(CHAR *pChar, int nActID, int nGrade);
int      CHAR_GetActMaxLevel(CHAR *pChar, int nActID);
int      CHAR_SetActMaxLevel(CHAR *pChar, int nActID, int nLevel);
void     CHAR_InitAIRepeatCount(CHAR *pChar);
void     CHAR_AddAIRepeatCount(CHAR *pChar, int nIndex);
int      CHAR_GetAIRepeatCount(const CHAR *pChar, int nIndex);
void     CHAR_SetLifeValueForTest(CHAR *pChar, int nType, int nLife);
int      CHAR_IsMercenary(const CHAR *pChar);
int      CHAR_GetPartyIndex(const CHAR *pChar); /* -1: not in the party */
int      CHAR_IsInPartyGroup(CHAR *pChar);      /* in the party or summoned by a member */
int      CHAR_IsActivePlayerGroup(CHAR *pChar);
int      CHAR_IsSpecialNPC(const CHAR *pChar);
int      CHAR_IsSiegeBase(const CHAR *pChar);
int      CHAR_IsSiegeGateKeeper(const CHAR *pChar);
int      CHAR_GetInfoState(CHAR *pChar);
void     CHAR_SetInfoState(CHAR *pChar, int nInfoState);
void     CHAR_UpdateInfoState(CHAR *pChar);
int      CHAR_GetInfoStateFromQuest(CHAR *pChar, int nQuestID);
void     CHAR_SetOnWater(CHAR *pChar, int bOnWater);
void     CHAR_SetWaitCoord(CHAR *pChar, int nDirection);

/* ---- stats and attributes ------------------------------------------------ */
int      CHAR_GetStat(CHAR *pChar, int nStat);
int      CHAR_GetStatBase(const CHAR *pChar, int nStat);
int      CHAR_GetStatMain(const CHAR *pChar, int nStat);
int      CHAR_GetStatBonus(const CHAR *pChar, int nStat);
int      CHAR_GetStatSub(CHAR *pChar, int nStat);
int      CHAR_GetStatWithoutBase(CHAR *pChar, int nStat);
void     CHAR_SetStatBase(CHAR *pChar, int nStat, int nValue);
void     CHAR_SetStatMain(CHAR *pChar, int nStat, int nValue);
void     CHAR_SetStatBonus(CHAR *pChar, int nStat, int nValue);
void     CHAR_SetStatSub(CHAR *pChar, int nStat, int nValue);
int      CHAR_IsCalculateStatusOn(const CHAR *pChar, int nStat);
void     CHAR_SetCalculateStatusOn(CHAR *pChar, int nStat);
void     CHAR_SetCalculateStatusOff(CHAR *pChar, int nStat);
void     CHAR_CalculateStatus(CHAR *pChar, int nStat);
void     CHAR_CalculateStatusFromEquip(CHAR *pChar, int nStat);
void     CHAR_CalculateStatusFromEquipDetail(CHAR *pChar, int nStat, struct ITEM *pItem);
void     CHAR_CalculateStatusFromSkill(CHAR *pChar, int nStat);
void     CHAR_CalculateStatusFromSkillDetail(CHAR *pChar, int nStat, ACT *pAct);
void     CHAR_CalculateStatusFromBuff(CHAR *pChar, int nStat);
void     CHAR_CalculateStatusFromBuffDetail(CHAR *pChar, int nStat, BUFF *pBuff);

int      CHAR_GetAttr(CHAR *pChar, int nAttr);
int      CHAR_GetAttrEx(CHAR *pChar, int nAttr, int nKind);
int      CHAR_IsAttrUpdated(const CHAR *pChar, int nAttr);
void     CHAR_SetAttrUpdated(CHAR *pChar, int nAttr);
void     CHAR_ResetAttrUpdated(CHAR *pChar, int nAttr);
void     CHAR_ResetAttrUpdatedAll(CHAR *pChar);
void     CHAR_SetAttribute(CHAR *pChar, int nAttr, int nValue);
void     CHAR_ResetAttrFromStat(CHAR *pChar, int nStat);
void     CHAR_ResetAttrFromActData(CHAR *pChar, const uint8_t *pActData);
void     CHAR_ResetAttributeFromCharState(CHAR *pChar, int nCharState);
void     CHAR_UpdateAttr(CHAR *pChar, int nAttr);
void     CHAR_UpdateAttrFromEquip(CHAR *pChar, int nAttr, int nSlot);
void     CHAR_UpdateAttrFromEquipOpt(CHAR *pChar, int nAttr, int nSlot);
void     CHAR_UpdateAttrFromStat(CHAR *pChar, int nAttr);
void     CHAR_UpdateAttrFromActID(CHAR *pChar, int nAttr, int nActID, int nActLevel);
void     CHAR_UpdateAttrFromSkill(CHAR *pChar, int nAttr);
void     CHAR_UpdateAttrFromMercenaryGroupSkill(CHAR *pChar, int nAttr);
void     CHAR_UpdateAttrFromBuff(CHAR *pChar, int nAttr);
void     CHAR_UpdateAttrFromMonster(CHAR *pChar, int nAttr);
int      CHAR_GetAttrFromSummonMonster(CHAR *pChar, int nAttr, int nValue);
int      CHAR_GetAttrFromControlMonster(CHAR *pChar, int nAttr, int nValue);
int      CHAR_GetAttrFromNetworkMine(CHAR *pChar, int nAttr, int nValue);
int      CHAR_GetAttrFromDifficultyMap(CHAR *pChar, int nAttr, int nValue);
int      CHAR_GetAttrFromGateKeeper(CHAR *pChar, int nAttr, int nValue);
int      CHAR_CheckCondition(CHAR *pChar, int nCondition); /* CONDITIONBASE row */
int      CHAR_GetSight(CHAR *pChar); /* map cells */
int      CHAR_GetNormalDamage(CHAR *pChar);
int      CHAR_GetNormalMagicDamage(CHAR *pChar);
int      CHAR_GetBestNormalDamage(CHAR *pChar);
int      CHAR_GetPhysicalDamage(CHAR *pChar);
int      CHAR_GetMagicalDamage(CHAR *pChar);
int      CHAR_GetLeftDamage(CHAR *pChar, int nDamage);
int      CHAR_GetDisplayDamageReduceRate(CHAR *pChar);
int      CHAR_GetNormalEvasionRate1000(CHAR *pChar);
int      CHAR_GetNormalHitRate1000(CHAR *pChar);
void     CHAR_SetEvasionLimit(int *pnRate);

void     CHAR_InitializeFromLevel(CHAR *pChar, int nLevel);
void     CHAR_InitializeFromSkill(CHAR *pChar, int nActID);
void     CHAR_InitializeFromEquip(CHAR *pChar, struct ITEM *pItem, int nSlot);
void     CHAR_InitializeFromBuff(CHAR *pChar, BUFF *pBuff, int bOn);
void     CHAR_InitializeStatus(CHAR *pChar);
void     CHAR_InitializeSkill(CHAR *pChar);
int      CHAR_SetLevel(CHAR *pChar, int nLevel);
void     CHAR_AddExperience(CHAR *pChar, int nExperience, int bShow);

/* ---- learned actions ----------------------------------------------------- */
ACT     *CHAR_FindAction(CHAR *pChar, int nActID);
ACT     *CHAR_FindActionSure(CHAR *pChar, int nActID); /* learns it when missing */
ACT     *CHAR_FindActionForce(CHAR *pChar, int nActID);
ACT     *CHAR_LearnAction(CHAR *pChar, int nActID, int nLevel);
ACT     *CHAR_LearnActionDirect(CHAR *pChar, int nActID, int nLevel);
int      CHAR_LearnMonSkillSheet(CHAR *pChar, int nSheet, int nLevel);
int      CHAR_AddAction(CHAR *pChar, ACT *pAct);
int      CHAR_UpdateActionInfo(CHAR *pChar, ACT *pAct);
void     CHAR_UpdateActionInfoAll(CHAR *pChar);
int      CHAR_FindAnimationDefine(CHAR *pChar, int nActID);
int      CHAR_MakeDefaultAttack(CHAR *pChar);
ACT     *CHAR_GetDefaultAttack(const CHAR *pChar);
int      CHAR_IsDefaultAttack(CHAR *pChar, ACT *pAct);
int      CHAR_IsDoubleAttackOn(CHAR *pChar);
int      CHAR_HaveWeaponInHands(CHAR *pChar);
int      CHAR_GetNeededLevelForSkill(CHAR *pChar, int nActID, int nActLevel);
int64_t  CHAR_GetActionCoolTime(CHAR *pChar, ACT *pAct);
void     CHAR_SetActionCoolTimeAll(CHAR *pChar, int nSecond);
void     CHAR_InitCoolTime(CHAR *pChar);

/* ---- looks --------------------------------------------------------------- */
void     CHAR_MakeDisplayInfo(CHAR *pChar);
int      CHAR_GetDisplayType(CHAR *pChar);
int      CHAR_GetDisplayInfo(CHAR *pChar);
int      CHAR_GetAnimationType(const CHAR *pChar);
int      CHAR_GetPaletteID(const CHAR *pChar);
void     CHAR_SetAreaType(CHAR *pChar);
int      CHAR_GetAreaType(const CHAR *pChar);
int      CHAR_GetCostumeItemClass(CHAR *pChar, int nSlot);
int      CHAR_CalculateCostumePieceIndex(CHAR *pChar, int nPart, int *pnPalette);
int      CHAR_GetCostumePieceIndex(const CHAR *pChar, int nPart);
int      CHAR_GetCostumePaletteID(const CHAR *pChar, int nPart);
void     CHAR_UpdateCostumePieceIndex(CHAR *pChar);
void     CHAR_SetShowHelmet(CHAR *pChar, int bShow);
void     CHAR_UpdateTownAsMap(CHAR *pChar);
int      CHAR_GetFaceOffset(CHAR *pChar, int *pnX, int *pnY);
int      CHAR_GetAnimationFrame(CHAR *pChar); /* -1: the action is over */
int      CHAR_IsAlpha(CHAR *pChar);
int      CHAR_IsDrawShadow(CHAR *pChar);
void     CHAR_Draw(CHAR *pChar, int x, int y);
void     CHAR_DrawEx(CHAR *pChar, int x, int y, int nDirection, int nAnimation, int nFrame);
void     CHAR_DrawDefault(CHAR *pChar, int x, int y);
void     CHAR_DrawStand(CHAR *pChar, int x, int y);
void     CHAR_DrawFace(CHAR *pChar, int x, int y, int bStill);
void     CHAR_DrawRevive(CHAR *pChar, int x, int y, int nFrame);
void     CHAR_DrawDying(CHAR *pChar, int x, int y, int nFrame);
void     CHAR_SetColorRate(int nColorRate, int nFrame);
void     CHAR_RemoveColorRate(void);
int      CHAR_ApplyColorRate(CHAR *pChar);
void     CHAR_SetToxicFilter(int nFrame);
void     CHAR_RemoveToxicFilter(void);
void     CHAR_SetBloodFilter(int nFrame);
void     CHAR_RemoveBloodFilter(void);
void     CHAR_SetDestructionFilter(int nFrame);
void     CHAR_RemoveDestructionFilter(void);
void     CHAR_SetInternalDarknessFilter(int nFrame);
void     CHAR_RemoveInternalDarknessFilter(void);
int      CHAR_GetTargetColor(CHAR *pChar, CHAR *pTarget);

/* ---- actions ------------------------------------------------------------- */
void     CHAR_SetAction(CHAR *pChar, ACT *pAct, CHAR *pTarget);
void     CHAR_SetActionID(CHAR *pChar, int nActID, CHAR *pTarget);
void     CHAR_SetActionForEvent(CHAR *pChar, ACT *pAct);
void     CHAR_SetNextAction(CHAR *pChar, ACT *pAct, CHAR *pTarget);
void     CHAR_SetFrameNum(CHAR *pChar, int nFrame);
void     CHAR_SetActionNextTime(CHAR *pChar, ACT *pAct);
int      CHAR_BeginAction(CHAR *pChar, ACT *pAct, CHAR *pTarget);
int      CHAR_BeginActionID(CHAR *pChar, int nActID, CHAR *pTarget);
int      CHAR_StartAction(CHAR *pChar, ACT *pAct);
int      CHAR_StartActionEx(CHAR *pChar, ACT *pAct, int bNear);
int      CHAR_StartActionID(CHAR *pChar, int nActID);
int      CHAR_StartActionNext(CHAR *pChar);
int      CHAR_ActionAI(CHAR *pChar, CHAR *pTarget);
int      CHAR_IsActionWalk(CHAR *pChar, const ACT *pAct);
int      CHAR_IsCurrentActionWalk(CHAR *pChar);
int      CHAR_IsCurrentActionStand(CHAR *pChar);
int      CHAR_IsSkillOn(CHAR *pChar);
enum { /* CHAR_GetActionState */
    CHAR_ACTSTATE_OK          = 0,
    CHAR_ACTSTATE_NO_MANA     = 1,
    CHAR_ACTSTATE_COOLTIME    = 2,
    CHAR_ACTSTATE_SILENCE     = 3,
    CHAR_ACTSTATE_CONDITION   = 4, /* ACTDATABASE nCondition is not met */
    CHAR_ACTSTATE_CONDITION15 = 5,
    CHAR_ACTSTATE_CONDITION36 = 6,
    CHAR_ACTSTATE_NONE        = 7
};
int      CHAR_GetActionState(CHAR *pChar, ACT *pAct, int bCheckMana);
int      CHAR_GetActDistance(CHAR *pChar, const ACT *pAct);
int      CHAR_ProcessShortcut(CHAR *pChar, int nKeyCode);
int      CHAR_UseItemEx(CHAR *pChar, struct ITEM *pItem, int bCheck);
struct ITEM *CHAR_FindHealingPotion(CHAR *pChar, int nLife); /* PORT: in the bags, for so much life; or NULL */
void     CHAR_Process(CHAR *pChar);
void     CHAR_ProcessAction(CHAR *pChar);
int      CHAR_ProcessActionDirect(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nActID, int nLevel);
int      CHAR_ProcessActUnit(CHAR *pChar, CHAR *pTarget, int nActID, int nType, int nAttr, int nCalcOp,
                             int nValue1, int nValue2, int nStatValue); /* 0: missed */
struct ACTTRANS;
int      CHAR_ProcessActionDirectByActTrans(struct ACTTRANS *pTrans);
void     CHAR_ProcessDying(CHAR *pChar);
void     CHAR_ProcessAIDying(CHAR *pChar);

/* ---- movement ------------------------------------------------------------ */
void     CHAR_SetDirection(CHAR *pChar, int nDirection);
void     CHAR_SetDirectionEx(CHAR *pChar, int nDirection, int nDirection3);
void     CHAR_SetDirectionFromCoord(CHAR *pChar, int nX, int nY, int nTX, int nTY);
int      CHAR_GetDirectionForCharacter(CHAR *pChar, CHAR *pTarget);
int      CHAR_GetDistance(CHAR *pChar, CHAR *pTarget);
int      CHAR_GetFeatureBlock(CHAR *pChar);
void     CHAR_GetAreaRect(CHAR *pChar, int nX, int nY, struct UTILBOX *pBox);
int      CHAR_IsBlockedFromObject(CHAR *pChar, int nX, int nY);
int      CHAR_IsBlockedFromMapFeature(CHAR *pChar, int nX, int nY);
int      CHAR_IsNoMove(CHAR *pChar);
int      CHAR_IsSameParty(const CHAR *pChar, const CHAR *pOther); /* they walk through each other */
int      CHAR_StepApart(CHAR *pChar, CHAR *pTarget, int nReach);
int      CHAR_CanLocate(CHAR *pChar, int nX, int nY);
int      CHAR_Move(CHAR *pChar, int nDirection, int nDistance, int bForce);
int      CHAR_MoveAsBlock(CHAR *pChar);
#define CHAR_WHIST_SPEED 15 /* PORT: permille, so much faster is who is hidden by Whist */
int      CHAR_HasExtraStep(CHAR *pChar); /* PORT: walks twice as far in this frame */
int      CHAR_MoveAsPath(CHAR *pChar); /* 0: arrived or stuck */
void     CHAR_MoveOnWaitCoord(CHAR *pChar);
int      CHAR_MakeMove(CHAR *pChar, int nDirection, int nDistance);
void     CHAR_CheckOnWater(CHAR *pChar);
void     CHAR_CheckActivePlayerNear(CHAR *pChar);
void     CHAR_RemovePath(CHAR *pChar);
int      CHAR_SearchPath(CHAR *pChar, int nX, int nY, int nDistance);
int      CHAR_SearchSimplePath(CHAR *pChar, int nX, int nY, int nTX, int nTY);
int      CHAR_SearchPathAsTarget(CHAR *pChar, CHAR *pTarget, int nDistance);
int      CHAR_SearchPathAsTargetAndNotify(CHAR *pChar, CHAR *pTarget, int nDistance, CHAR_MoveProc pfnEnd);
int      CHAR_SearchPathAsLocation(CHAR *pChar, int nX, int nY, int nDistance);
int      CHAR_SearchPathAsLocationAndNotify(CHAR *pChar, int nX, int nY, int nDistance, CHAR_MoveProc pfnEnd);
int      CHAR_SearchPathAsLocationEx(CHAR *pChar, int nX, int nY, int nDistance, int bIgnoreCharacter);
int      CHAR_FindValidLocationEx(CHAR *pChar, int nDirection, int nX, int nY, const struct UTILBOX *pBox,
                                  int *pnX, int *pnY);
int      CHAR_FindCharacterLocation(CHAR *pChar, CHAR *pTarget, int nDirection, int nMin, int nMax,
                                    int *pnX, int *pnY);
int      CHAR_FindCharacterBackLocation(CHAR *pChar, CHAR *pTarget, int *pnX, int *pnY);
void     CHAR_AppearFromCharacter(CHAR *pChar, CHAR *pTarget, int nDirection, int bFar);
void     CHAR_Knockback(CHAR *pChar, CHAR *pTarget);

/* ---- targets and AI ------------------------------------------------------ */
extern int CHAR_nTargetFrame; /* frames left of the target mark's opening animation */
void     CHAR_SetTarget(CHAR *pChar, CHAR *pTarget);
int      CHAR_IsHostile(const CHAR *pChar, const CHAR *pTarget);
int      CHAR_IsFriendly(const CHAR *pChar, const CHAR *pTarget);
CHAR    *CHAR_FindPartyTarget(CHAR *pChar);
CHAR    *CHAR_FindTargetAsAI(CHAR *pChar);
CHAR    *CHAR_FindAttackCharacter(CHAR *pChar);
CHAR    *CHAR_FindBestTarget(CHAR *pChar, int nDistance);
CHAR    *CHAR_FindBestTargetByAct(CHAR *pChar, ACT *pAct);
CHAR    *CHAR_FindNextTarget(CHAR *pChar, CHAR *pTarget);
CHAR    *CHAR_FindSkillDisturbTarget(CHAR *pChar, int nDistance);
CHAR    *CHAR_SelectHealTarget(CHAR *pChar, int nDistance);
CHAR    *CHAR_GetEnemyTarget(CHAR *pChar, ACT *pAct, int bNear);
CHAR    *CHAR_LookAroundEnemy(CHAR *pChar);
int      CHAR_SetOneTarget(CHAR *pChar, int nDistance); /* 0: nobody that near */
int      CHAR_MakeTargetList(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nType, int nDistance,
                             CHAR **ppList, int nMax);
/* nMode: 0 enemies, 1 friends, 2 all but neutral ones */
int      CHAR_CanCatchTarget(CHAR *pChar, CHAR *pTarget, int nMode, int nDistance, int nX, int nY);
void     CHAR_SetCombatOn(CHAR *pChar);
void     CHAR_StopCombat(CHAR *pChar);
int      CHAR_CanBeActive(CHAR *pChar);
void     CHAR_ProcessAI(CHAR *pChar);
int      CHAR_ProcessAIByType(CHAR *pChar);
int      CHAR_ProcessAITarget(CHAR *pChar);
/* nMoment: 1 the fight begins, 2 it is dying, 0 else */
void     CHAR_ProcessAIOnCombat(CHAR *pChar, int nMoment);
int      CHAR_ProcessNormalAIOnCombat(CHAR *pChar, int nMoment, ACT **ppAct); /* picks the action */
void     CHAR_Flee(CHAR *pChar, CHAR *pTarget);
void     CHAR_Follow(CHAR *pChar, CHAR *pTarget);
void     CHAR_Wander(CHAR *pChar);
void     CHAR_Taunt(CHAR *pChar, CHAR *pTarget);

/* ---- combat -------------------------------------------------------------- */
/* nHit: how a blow went */
enum {
    CHAR_HIT_NORMAL   = 0,
    CHAR_HIT_CRITICAL = 1,
    CHAR_HIT_MISS     = 4,
    CHAR_HIT_PARRY    = 6, /* with the weapon */
    CHAR_HIT_SHIELD   = 7,
    CHAR_HIT_TICK     = 8  /* a buff at work */
};
int      CHAR_AddDamage(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int bSkill);
void     CHAR_AddDamageEffect(CHAR *pChar, int nDamage, int bCritical);
int      CHAR_AddDamageByDefaultCheck(CHAR *pChar, CHAR *pTarget, int nDamage, int bPhysical);
void     CHAR_AddLife(CHAR *pChar, int nLife);
void     CHAR_AddMana(CHAR *pChar, int nMana);
int      CHAR_CalcPhysicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage);
int      CHAR_CalcMagicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage);
int      CHAR_GetCriticalDamage(CHAR *pChar, CHAR *pTarget, int nDamage);
int      CHAR_GetHitRate1000(CHAR *pChar, CHAR *pTarget);
int      CHAR_AttrAttackDamageByType(CHAR *pChar, CHAR *pTarget, int nAttr, int nDamage, int nChance);
int      CHAR_AttrAttackDamage(CHAR *pChar, CHAR *pTarget);
int      CHAR_Act_DD(CHAR *pChar, CHAR *pTarget, int nDamage, int nActID);   /* the damage done */
int      CHAR_Act_M_DD(CHAR *pChar, CHAR *pTarget, int nDamage, int nActID); /* the same with magic */
int      CHAR_Act_Heal(CHAR *pChar, CHAR *pTarget, int nValue);
int      CHAR_Act_Summon(CHAR *pChar, int nMonster, int bMore, int nActID);  /* bMore: keeps the others */
int      CHAR_Act_Action(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel);
int      CHAR_Act_State(CHAR *pChar, CHAR *pTarget, int nCharState, int nDuration, int nChance);
void     CHAR_SuccessOnMiss(CHAR *pChar, CHAR *pTarget);
int      CHAR_SuccessOnPhysicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int nActID);
int      CHAR_SuccessOnMagicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int nActID);
int      CHAR_SuccessOnShieldBlock(CHAR *pChar, CHAR *pTarget, int nDamage);
int      CHAR_AddActEffect(CHAR *pChar, CHAR *pTarget, int nEffectID);
int      CHAR_GetUsualDamage(CHAR *pChar); /* PORT: of a blow without a skill */
void     CHAR_AddEffect(CHAR *pCaster, CHAR *pChar, int nEffectID);
void     CHAR_RemoveEffect(CHAR *pChar, int nEffectID);
int      CHAR_RemoveEffectAll(CHAR *pChar);
void     CHAR_AddSound(CHAR *pChar, int nSound);
void     CHAR_AddDefaultAttackSound(CHAR *pChar, CHAR *pTarget, int nHit);

/* ---- buffs and states ---------------------------------------------------- */
BUFF    *CHAR_FindBuff(CHAR *pChar, int nBuffID);
void     CHAR_AddBuff(CHAR *pChar, BUFF *pBuff);
void     CHAR_StartDemonMana(CHAR *pTarget);
void     CHAR_ShowDemonMana(CHAR *pChar);
int      CHAR_CreateBuff(CHAR *pCaster, CHAR *pChar, int nBuffID, int nLevel);
BUFF    *CHAR_RemoveBuff(CHAR *pChar, BUFF *pBuff); /* the one after it */
void     CHAR_RemoveBuffbyID(CHAR *pChar, int nBuffID);
void     CHAR_RemoveBuffAll(CHAR *pChar);
void     CHAR_CancelBuff(CHAR *pChar, BUFF *pBuff);
void     CHAR_RemoveDebuff(CHAR *pChar);
void     CHAR_RemoveBadState(CHAR *pChar);
int      CHAR_InitializeColorRateByBuffID(CHAR *pChar, int nBuffID);
void     CHAR_InitializeColorRateByRemoveBuff(CHAR *pChar, int nBuffID);
void     CHAR_ApplyDot(CHAR *pChar, BUFF *pBuff);
int      CHAR_IsInStateGroup(const CHAR *pChar, int nStateMask);
void     CHAR_CancelStateGroup(CHAR *pChar, int nStateMask);
CHARSTATE *CHAR_FindCharState(CHAR *pChar, int nCharState);
int      CHAR_SetCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration);
void     CHAR_CreateCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration);
void     CHAR_SetCharStateOn(CHAR *pChar, int nCharState);
void     CHAR_SetCharStateOff(CHAR *pChar, int nCharState);
void     CHAR_RemoveState(CHAR *pChar, int nCharState);
void     CHAR_RemoveStateAll(CHAR *pChar);
CHAR    *CHAR_FindSummoner(CHAR *pChar);
CHAR    *CHAR_GetSummoner(CHAR *pChar);

/* ---- per-skill processing (one call per frame) --------------------------- */
void     CHAR_ProcessBuffHolySacrifice(CHAR *pChar, BUFF *pBuff);
void     CHAR_ProcessBuffSpiritOfNature(CHAR *pChar, BUFF *pBuff);
void     CHAR_ProcessWheelWind(CHAR *pChar);
void     CHAR_ProcessMultiflyShoot(CHAR *pChar);
void     CHAR_ProcessDarknessAssault(CHAR *pChar);
void     CHAR_ProcessShowerHitting(CHAR *pChar);
void     CHAR_ProcessHellFire(CHAR *pChar);
void     CHAR_ProcessFingerOfPain(CHAR *pChar);
void     CHAR_ProcessSwordDancingOfDeath(CHAR *pChar);
void     CHAR_ProcessFlameStorm(CHAR *pChar);
void     CHAR_ProcessShieldBash(CHAR *pChar);
void     CHAR_ProcessMeteo(CHAR *pChar, int nActID);
void     CHAR_ProcessThunder(CHAR *pChar);
void     CHAR_ProcessDeadSpace(CHAR *pChar);
void     CHAR_ProcessShinyLight(CHAR *pChar);
void     CHAR_ProcessDoubleAttack(CHAR *pChar);
void     CHAR_ProcessShadowAttack(CHAR *pChar);

/* ---- equipment and items ------------------------------------------------- */
int      CHAR_CanUnequipItem(CHAR *pChar, struct ITEM *pItem);
int      CHAR_CanChangeEquip(CHAR *pChar);
int      CHAR_CanEquipItem(CHAR *pChar, struct ITEM *pItem);
int      CHAR_FindEquipSlot(CHAR *pChar, struct ITEM *pItem);   /* -1 none */
int      CHAR_FindSlotInEquip(CHAR *pChar, struct ITEM *pItem); /* -1 none */
int      CHAR_EquipItem(CHAR *pChar, struct ITEM *pItem);
int      CHAR_EquipItemFromInven(CHAR *pChar, int nBag, int nIndex);
int      CHAR_EquipItemFromInvenToSlot(CHAR *pChar, int nBag, int nIndex, int nSlot);
int      CHAR_EquipItemInInven(CHAR *pChar, struct ITEM *pItem);
int      CHAR_UnequipItemToInven(CHAR *pChar, int nSlot);
int      CHAR_UnequipItemToInvenSlot(CHAR *pChar, int nSlot, int nBag, int nIndex);
int      CHAR_PickManaGem(CHAR *pChar, int nRange);
int      CHAR_PickItemAll(CHAR *pChar, int nRange);
void     CHAR_PickItemAuto(CHAR *pChar, int nRange, int nMinTime, int bMana, int bLife); /* PORT: what fits, silently */
struct NOTIFIER;
void     CHAR_ActivePickupEvent(struct NOTIFIER *pNotifier);
int      CHAR_FindReviveStateInParty(CHAR *pChar);
CHAR    *CHAR_FindReviveTarget(CHAR *pChar, int *pnX, int *pnY);
int      CHAR_ProcessReviveScroll(CHAR *pChar, int nItemID);
int      CHAR_ProcessSuperPotion(CHAR *pChar);
int      CHAR_ProcessSkillBook(CHAR *pChar, struct ITEM *pItem);
int      CHAR_ProcessRecipe(int nItemID);
int      CHAR_MakeSpring(int nLevel); /* MONDATABASE row */
void     CHAR_DrinkSpring(CHAR *pChar, CHAR *pSpring);
void     CHAR_OpenTreasureBox(CHAR *pChar, CHAR *pBox);

#ifdef __cplusplus
}
#endif
#endif
