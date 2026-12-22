/*
 * game.dat record layouts (EXCELDATA tables).
 *
 * game.dat holds 100 fixed-size record tables. EXCELDATA_Create loads table N into the
 * <NAME>BASE_pData / _nRecordCount / _nRecordSize triple (EXCELDATA_CreateGameData(N, ...)).
 * pData points straight into the loaded game.dat image, so records are packed and unaligned:
 * the original reads every field with MEM_ReadUint8/Int16/... at pData + idx * nRecordSize + off.
 * The structs below describe those records; read them through <NAME>BASE_GET(idx).
 *
 * Field names come from the code that reads the field (see docs/tables.md for the evidence
 * and a confidence per field). unk_<off> = no evidence yet. All multi-byte fields are
 * little-endian, as is every target platform.
 */
#ifndef INOTIA_GAME_DATA_TABLES_H
#define INOTIA_GAME_DATA_TABLES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#define TABLES_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#else
#define TABLES_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#endif

/* Number of tables in game.dat. */
#define EXCELDATA_TABLE_COUNT 100

/* Table index passed to EXCELDATA_CreateGameData for each BASE. */
enum EXCELDATA_TABLE {
    EXCELDATA_TABLE_CHARCLASS = 0,
    EXCELDATA_TABLE_STATUSINFO = 1,
    EXCELDATA_TABLE_STATUSASSIGN = 2,
    EXCELDATA_TABLE_STATUSDICE = 3,
    EXCELDATA_TABLE_ATTRINIT = 4,
    EXCELDATA_TABLE_PORTRAIT = 5,
    EXCELDATA_TABLE_PORTRAITCLASS = 6,
    EXCELDATA_TABLE_CHARACTERSTATE = 7,
    EXCELDATA_TABLE_CHARACTERSTATECHANGE = 8,
    EXCELDATA_TABLE_CONDITION = 9,
    EXCELDATA_TABLE_EXPRESS = 10,
    EXCELDATA_TABLE_CONST = 11,
    EXCELDATA_TABLE_STATUS = 12,
    EXCELDATA_TABLE_ITEMDATA = 13,
    EXCELDATA_TABLE_ITEMCLASS = 14,
    EXCELDATA_TABLE_ITEMMIXLINK = 15,
    EXCELDATA_TABLE_MANAGEM = 16,
    EXCELDATA_TABLE_ITEMRARITYGRADE = 17,
    EXCELDATA_TABLE_ITEMGRADE = 18,
    EXCELDATA_TABLE_ITEMENCHANT = 19,
    EXCELDATA_TABLE_ITEMSTATIC = 20,
    EXCELDATA_TABLE_ITEMRECOVER = 21,
    EXCELDATA_TABLE_ITEMBUFF = 22,
    EXCELDATA_TABLE_ITEMOPTINFO = 23,
    EXCELDATA_TABLE_ITEMSTATICOPT = 24,
    EXCELDATA_TABLE_DEALINFO = 25,
    EXCELDATA_TABLE_RECIPE = 26,
    EXCELDATA_TABLE_MIXTURE = 27,
    EXCELDATA_TABLE_ACTDATA = 28,
    EXCELDATA_TABLE_ACTUNIT = 29,
    EXCELDATA_TABLE_ACTTRANSMIT = 30,
    EXCELDATA_TABLE_BUFFDATA = 31,
    EXCELDATA_TABLE_BUFFUNIT = 32,
    EXCELDATA_TABLE_ACTTRANSMIT_ADD = 33,
    EXCELDATA_TABLE_SKILLDESC = 34,
    EXCELDATA_TABLE_SKILLTRAINPOINT = 35,
    EXCELDATA_TABLE_SKILLTRAIN = 36,
    EXCELDATA_TABLE_CHARACTERCOSTUMEGROUP = 37,
    EXCELDATA_TABLE_CHARACTERCOSTUME = 38,
    EXCELDATA_TABLE_CHARACTERCOSTUMEPALETTE = 39,
    EXCELDATA_TABLE_IMAGEFILE = 40,
    EXCELDATA_TABLE_ANIMATIONAREA = 41,
    EXCELDATA_TABLE_ANIMATIONTYPE = 42,
    EXCELDATA_TABLE_ANIMATIONDEFINE = 43,
    EXCELDATA_TABLE_MONSTERCOSTUME = 44,
    EXCELDATA_TABLE_MONSKILLTYPE = 45,
    EXCELDATA_TABLE_MONSKILL = 46,
    EXCELDATA_TABLE_MONDATA = 47,
    EXCELDATA_TABLE_MONAIINFO = 48,
    EXCELDATA_TABLE_QUESTDROP = 49,
    EXCELDATA_TABLE_NPCFUNC = 50,
    EXCELDATA_TABLE_NPCINFO = 51,
    EXCELDATA_TABLE_NPCFUNCLINK = 52,
    EXCELDATA_TABLE_NPCDESC = 53,
    EXCELDATA_TABLE_NPCABILITY = 54,
    EXCELDATA_TABLE_NPCCOSTUME = 55,
    EXCELDATA_TABLE_MAPFEATUREINFO = 56,
    EXCELDATA_TABLE_MAPCOLOR = 57,
    EXCELDATA_TABLE_MAPINFO = 58,
    EXCELDATA_TABLE_EVTINFO = 59,
    EXCELDATA_TABLE_EVTCOND = 60,
    EXCELDATA_TABLE_EVTCMD = 61,
    EXCELDATA_TABLE_EFFECTINFO = 62,
    EXCELDATA_TABLE_CHOICE = 63,
    EXCELDATA_TABLE_QUESTGROUP = 64,
    EXCELDATA_TABLE_QUESTINFO = 65,
    EXCELDATA_TABLE_QUESTLINK = 66,
    EXCELDATA_TABLE_QUESTCOMPLETE = 67,
    EXCELDATA_TABLE_QUESTOBJECTCHANGE = 68,
    EXCELDATA_TABLE_QUESTPREPARE = 69,
    EXCELDATA_TABLE_QUESTREWARD = 70,
    EXCELDATA_TABLE_QUESTGEN = 71,
    EXCELDATA_TABLE_SYMBOL = 72,
    EXCELDATA_TABLE_TEXTDATA = 73,
    EXCELDATA_TABLE_TIP = 74,
    EXCELDATA_TABLE_MONSTERDROP = 75,
    EXCELDATA_TABLE_OPENITEMBOX = 76,
    EXCELDATA_TABLE_DROPINFO = 77,
    EXCELDATA_TABLE_DROPDETAILINFO = 78,
    EXCELDATA_TABLE_DROPEVT = 79,
    EXCELDATA_TABLE_SOUNDINFO = 80,
    EXCELDATA_TABLE_HELPTEXT = 81,
    EXCELDATA_TABLE_MAXLEVEL = 82,
    EXCELDATA_TABLE_INSTALL = 83,
    EXCELDATA_TABLE_CASHITEMGROUP = 84,
    EXCELDATA_TABLE_CASHITEM = 85,
    EXCELDATA_TABLE_ITEMPACK = 86,
    EXCELDATA_TABLE_PORTALINFO = 87,
    EXCELDATA_TABLE_ITEMDESC = 88,
    EXCELDATA_TABLE_COLORRATE = 89,
    EXCELDATA_TABLE_COLORRATEDATA = 90,
    EXCELDATA_TABLE_MERCENARYINFO = 91,
    EXCELDATA_TABLE_MERCENARYSKILL = 92,
    EXCELDATA_TABLE_MERCENARYGROUPSKILL = 93,
    EXCELDATA_TABLE_CHEATCHAR = 94,
    EXCELDATA_TABLE_CHEATCHARITEM = 95,
    EXCELDATA_TABLE_SOUNDEFFECT = 96,
    EXCELDATA_TABLE_SOUNDBGM = 97,
    EXCELDATA_TABLE_CHARGEDITEM = 98,
    EXCELDATA_TABLE_CHARGEDITEMPRODUCT = 99,
};

#pragma pack(push, 1)

/* table 0: character class (6 player classes), 20 bytes (6 records in v1.4.2) */
typedef struct CHARCLASSBASE_Record {
    uint16_t nNameText;                  /* +0 class name */
    uint16_t nDescText;                  /* +2 class description */
    uint8_t nStatBase[5];                /* +4 starting value of stats 0..4 */
    uint8_t unk_9;                       /* +9 always 0 */
    uint8_t nStatusAssignStart;          /* +10 first STATUSASSIGNBASE row used per level-up */
    uint8_t nStatusAssignCount;          /* +11 number of STATUSASSIGNBASE rows */
    int16_t nStartItem1;                 /* +12 ITEMDATABASE id created at character creation, -1 none */
    int16_t nStartItem2;                 /* +14 second starting item, -1 none */
    int16_t nStartAct;                   /* +16 ACTDATABASE id learned at creation, -1 none */
    uint16_t nNpcInfoID;                 /* +18 NPCINFOBASE id produced for the class-select preview */
} CHARCLASSBASE_Record;

/* table 1: stat names, 6 bytes (6 records in v1.4.2) */
typedef struct STATUSINFOBASE_Record {
    uint16_t nShortText;                 /* +0 short stat name */
    uint16_t nNameText;                  /* +2 stat name */
    uint16_t nDescText;                  /* +4 stat description text */
} STATUSINFOBASE_Record;

/* table 2: stat assignment per level, 2 bytes (30 records in v1.4.2) */
typedef struct STATUSASSIGNBASE_Record {
    int8_t nStat;                        /* +0 stat index */
    uint8_t nPattern;                    /* +1 row of the 5-step increment table DAT_000b3936 */
} STATUSASSIGNBASE_Record;

/* table 3: stat dice, 24 bytes (30 records in v1.4.2) Rows are grouped 6 per stat-roll mode (STATUSDICE_Roll uses 5 rows from DAT_000b3d54[mode]). */
typedef struct STATUSDICEBASE_Record {
    uint32_t nDice[6];                   /* +0 per-class dice value; STATUSDICE_Roll picks the u32 at byte offset ... */
} STATUSDICEBASE_Record;

/* table 4: default attribute values, 4 bytes (22 records in v1.4.2) */
typedef struct ATTRINITBASE_Record {
    uint8_t nAttr;                       /* +0 attribute index */
    uint8_t nCharTypeMask;               /* +1 bit per character type */
    int16_t nValue;                      /* +2 default value */
} ATTRINITBASE_Record;

/* table 5: portrait, 10 bytes (27 records in v1.4.2) */
typedef struct PORTRAITBASE_Record {
    uint8_t nCharType;                   /* +0 character type matched against CHAR +9 */
    uint16_t nCharID;                    /* +1 NPCINFO/MONDATA id matched against CHAR +10 */
    int8_t nDialogFace;                  /* +3 read by EVTSYSTEM_DrawDialog */
    uint8_t unk_4[3];                    /* +4 same value as +3 in all rows */
    uint8_t nImageSmall;                 /* +7 portrait image id for draw mode 0 */
    uint8_t nImageMedium;                /* +8 portrait image id for mode 1 */
    uint8_t nImageLarge;                 /* +9 portrait image id for mode 3 */
} PORTRAITBASE_Record;

/* table 6: class portrait, 3 bytes (6 records in v1.4.2) */
typedef struct PORTRAITCLASSBASE_Record {
    uint8_t nClass;                      /* +0 class index matched */
    uint8_t nImageMode1;                 /* +1 image id for mode 1 */
    uint8_t nImageMode3;                 /* +2 image id for mode 3 */
} PORTRAITCLASSBASE_Record;

/* table 7: character state (stun, poison, ...), 6 bytes (20 records in v1.4.2) */
typedef struct CHARACTERSTATEBASE_Record {
    int16_t nEffectID;                   /* +0 EFFECTINFOBASE id drawn on the character, -1 none */
    uint8_t nChangeCount;                /* +2 number of CHARACTERSTATECHANGEBASE rows */
    uint8_t nChangeStart;                /* +3 first CHARACTERSTATECHANGEBASE row */
    uint8_t nFlags;                      /* +4 bit0: checked by CHAR_SetCharState; bit1: removable debuff */
    uint8_t unk_5;                       /* +5 no reader found */
} CHARACTERSTATEBASE_Record;

/* table 8: character state attribute change, 1 bytes (9 records in v1.4.2) */
typedef struct CHARACTERSTATECHANGEBASE_Record {
    uint8_t nAttr;                       /* +0 attribute index re-evaluated when the state changes */
} CHARACTERSTATECHANGEBASE_Record;

/* table 9: condition, 5 bytes (38 records in v1.4.2) */
typedef struct CONDITIONBASE_Record {
    int8_t nType;                        /* +0 condition type switch */
    uint32_t nValue;                     /* +1 type-dependent value/bitmask */
} CONDITIONBASE_Record;

/* table 10: expression, 2 bytes (36 records in v1.4.2) */
typedef struct EXPRESSBASE_Record {
    uint16_t nExpr;                      /* +0 formula */
} EXPRESSBASE_Record;

/* table 11: constant, 2 bytes (14 records in v1.4.2) */
typedef struct CONSTBASE_Record {
    int16_t nValue;                      /* +0 game constant; row index is the constant id */
} CONSTBASE_Record;

/* table 12: stat -> attribute contribution, 6 bytes (19 records in v1.4.2) */
typedef struct STATUSBASE_Record {
    uint8_t nStat;                       /* +0 bits0-6: stat index; bit7: applied at level init */
    uint8_t nAttr;                       /* +1 attribute index updated */
    uint8_t nCalcOp;                     /* +2 UTIL_Calculate operator */
    uint16_t nExpr;                      /* +3 formula */
    uint8_t nCondition;                  /* +5 CONDITIONBASE id */
} STATUSBASE_Record;

/* table 13: item, 23 bytes (1018 records in v1.4.2) */
typedef struct ITEMDATABASE_Record {
    uint16_t nNameText;                  /* +0 item name */
    uint8_t nItemClass;                  /* +2 ITEMCLASSBASE id */
    int8_t nLevel;                       /* +3 item level, -1 none; input to damage/defense formulas */
    int8_t nLevelMax;                    /* +4 upper bound of a random level range with +3 */
    int8_t nDropLevel;                   /* +5 minimum level for drop/sale selection */
    uint8_t nFlags;                      /* +6 ITEMDATA_STACK.. (item.h) */
    uint8_t nClassMask;                  /* +7 ITEMDATA_USABLE.. (item.h); not a class mask */
    uint16_t nIcon;                      /* +8 icon sprite in SNA pack 1 */
    uint16_t nDropSprite;                /* +10 sprite id when lying on the map */
    uint32_t nPrice;                     /* +12 base price */
    int8_t nCostumePiece;                /* +16 costume piece index when equipped */
    int8_t nCostumePiece2;               /* +17 costume piece index for costume part 11 */
    int8_t nGrade;                       /* +18 fixed ITEMGRADEBASE id, -1 random */
    int16_t nCostumePalette;             /* +19 palette id for the costume piece, -1 none */
    int16_t nIconPalette;                /* +21 palette id for the icon sprite, -1 none */
} ITEMDATABASE_Record;

/* table 14: item class, 31 bytes (36 records in v1.4.2) */
typedef struct ITEMCLASSBASE_Record {
    uint16_t nNameText;                  /* +0 class name */
    uint8_t nFlags;                      /* +2 ITEMCLASS_* (item.h) */
    uint8_t nStoreCategory;              /* +3 store tab filter */
    uint8_t nEquipSlot;                  /* +4 equipment slot */
    uint8_t nClassMask;                  /* +5 bit per character class allowed to equip */
    uint16_t nIconImage;                 /* +6 icon image id */
    uint8_t unk_8;                       /* +8 0xff mostly; no reader found */
    uint16_t nDamageExpr;                /* +9 damage formula */
    uint8_t nMagicRateMin;               /* +11 weapons: ITEM.nMagicRate at creation, lowest */
    uint8_t nMagicRateMax;               /* +12 highest */
    uint8_t nAttackFrame;                /* +13 attack animation frame */
    int16_t nHitRate;                    /* +14 added to attribute 14 */
    int16_t nCriticalRate;               /* +16 added to attribute 0 */
    int16_t nHitSound;                   /* +18 sound id played on hit/equip */
    int16_t nAttr34;                     /* +20 added to attribute 52 */
    uint16_t nDefenseExpr;               /* +22 defense formula */
    int16_t nAttr09;                     /* +24 added to attribute 9 */
    int16_t nAttr1FRate;                 /* +26 attribute 31 */
    uint8_t nMPRegen;                    /* +28 added to attribute 29 */
    int16_t nDefaultAct;                 /* +29 ACTDATABASE id of the default attack, -1 none */
} ITEMCLASSBASE_Record;

/* table 15: item -> recipe link, 4 bytes (52 records in v1.4.2) */
typedef struct ITEMMIXLINKBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    uint16_t nRecipeID;                  /* +2 RECIPEBASE id returned */
} ITEMMIXLINKBASE_Record;

/* table 16: mana gem (unused by code), 3 bytes (3 records in v1.4.2) No code reads MANAGEMBASE_*. */
typedef struct MANAGEMBASE_Record {
    uint16_t unk_0;                      /* +0 1, 110, 400: looks like a threshold/amount */
    uint8_t unk_2;                       /* +2 6, 7, 9 */
} MANAGEMBASE_Record;

/* table 17: item rarity grade, 15 bytes (5 records in v1.4.2) Row index = rarity (ITEMGRADEBASE +4). */
typedef struct ITEMRARITYGRADEBASE_Record {
    uint8_t nSocketCount;                /* +0 sockets */
    uint8_t nSocketCountMix;             /* +1 sockets for mixed items */
    uint8_t nOptionCount;                /* +2 random options */
    uint16_t nWeight3;                   /* +3 random weight summed by ITEMSYSTEM_GenerateGrade, kinds 1, 2, 3, 5 */
    uint16_t unk_5;                      /* +5 weight-like value, no reader found */
    uint16_t nWeight7;                   /* +7 random weight summed by ITEMSYSTEM_GenerateGrade */
    uint16_t nWeight9;                   /* +9 random weight */
    uint16_t nWeight11;                  /* +11 random weight */
    uint16_t nBoxWeight;                 /* +13 random weight for item boxes */
} ITEMRARITYGRADEBASE_Record;

/* table 18: item grade, 13 bytes (15 records in v1.4.2) */
typedef struct ITEMGRADEBASE_Record {
    uint16_t nNameText;                  /* +0 text id */
    uint16_t nPrefixText;                /* +2 grade name prefix */
    int8_t nRarity;                      /* +4 ITEMRARITYGRADEBASE row */
    int8_t nLevelBonus;                  /* +5 added to item level in damage/defense */
    int8_t nPercentBonus;                /* +6 percent bonus on damage/defense */
    uint16_t nWeight7;                   /* +7 random weight */
    uint16_t nWeight9;                   /* +9 random weight */
    uint16_t nWeight11;                  /* +11 random weight */
} ITEMGRADEBASE_Record;

/* table 19: item enchant, 9 bytes (32 records in v1.4.2) */
typedef struct ITEMENCHANTBASE_Record {
    int16_t nItemID;                     /* +0 enchant material item matched */
    uint32_t nItemClassMask;             /* +2 bitmask over item classes the row applies to */
    uint8_t nValue;                      /* +6 value multiplier per level */
    uint8_t nOverLevel;                  /* +7 from this level on nValueOver counts too */
    uint8_t nValueOver;                  /* +8 added once more for each level from nOverLevel on */
} ITEMENCHANTBASE_Record;

/* table 20: item static value, 4 bytes (4 records in v1.4.2) */
typedef struct ITEMSTATICBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    uint16_t nValue;                     /* +2 value stored in item bits 0-24 at creation */
} ITEMSTATICBASE_Record;

/* table 21: recovery item, 9 bytes (6 records in v1.4.2) */
typedef struct ITEMRECOVERBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    uint8_t nType;                       /* +2 recovery type switch */
    int16_t nEffectID;                   /* +3 effect shown on use */
    uint16_t nExpr;                      /* +5 amount formula */
    uint16_t nExpr2;                     /* +7 second amount formula */
} ITEMRECOVERBASE_Record;

/* table 22: buff item, 3 bytes (6 records in v1.4.2) */
typedef struct ITEMBUFFBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    uint8_t nBuffID;                     /* +2 BUFFDATABASE id created on use */
} ITEMBUFFBASE_Record;

/* table 23: item option, 12 bytes (37 records in v1.4.2) */
typedef struct ITEMOPTINFOBASE_Record {
    uint16_t nNameText;                  /* +0 option name */
    int8_t nKind;                        /* +2 0: flag option */
    int8_t nAttr;                        /* +3 attribute index / flag bit */
    uint16_t nValueExpr;                 /* +4 value formula */
    uint8_t nMinLevel;                   /* +6 read by ITEMSYSTEM_MakeJewel/MakeOptionEx */
    uint8_t nFlags;                      /* +7 bit0: value is per mille; bit1: never rolled */
    uint32_t nItemClassMask;             /* +8 bit per item class the option may roll on */
} ITEMOPTINFOBASE_Record;

/* table 24: item fixed option, 5 bytes (1409 records in v1.4.2) */
typedef struct ITEMSTATICOPTBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    int8_t nOptionID;                    /* +2 ITEMOPTINFOBASE id */
    int8_t nValue1;                      /* +3 percent added to the value, lowest */
    int8_t nValue2;                      /* +4 highest */
} ITEMSTATICOPTBASE_Record;

/* table 25: store sale, 8 bytes (78 records in v1.4.2) Row index = NPC store id. */
typedef struct DEALINFOBASE_Record {
    uint16_t nDropInfoStart;             /* +0 read first by DEALSYSTEM_MakeSale; selects the sale list source */
    uint8_t unk_2;                       /* +2 no reader found */
    uint8_t nKind;                       /* +3 sale kind switch */
    uint16_t nValue4;                    /* +4 read by DEALSYSTEM_MakeSale */
    uint16_t nValue6;                    /* +6 read by DEALSYSTEM_MakeSale */
} DEALINFOBASE_Record;

/* table 26: mixing recipe, 12 bytes (69 records in v1.4.2) */
typedef struct RECIPEBASE_Record {
    uint16_t nNameText;                  /* +0 recipe name */
    uint16_t nResultItem;                /* +2 resulting ITEMDATABASE id */
    uint16_t nStuffStart;                /* +4 first MIXTUREBASE row */
    uint8_t nStuffCount;                 /* +6 number of MIXTUREBASE rows */
    uint8_t unk_7;                       /* +7 1 in most rows */
    uint16_t nCostExpr;                  /* +8 cost formula */
    uint8_t nCategory;                   /* +10 recipe list grouping */
    uint8_t nFlags;                      /* +11 bit0: needs equipment input */
} RECIPEBASE_Record;

/* table 27: mixing ingredient, 3 bytes (189 records in v1.4.2) */
typedef struct MIXTUREBASE_Record {
    uint16_t nItemID;                    /* +0 ingredient item */
    uint8_t nCount;                      /* +2 amount */
} MIXTUREBASE_Record;

/* table 28: action / skill, 32 bytes (192 records in v1.4.2) */
typedef struct ACTDATABASE_Record {
    uint16_t nNameText;                  /* +0 skill name */
    uint8_t nType;                       /* +2 action type switch */
    uint8_t nAIKind;                     /* +3 when a party member uses it: 0 never, 1 attack, 2 buff, 3 and 5 heal, 4 while a friend fights */
    uint8_t nTarget;                     /* +4 target kind */
    uint8_t nRange;                      /* +5 range / area kind */
    uint8_t nCondition;                  /* +6 CONDITIONBASE id */
    uint8_t nProcess;                    /* +7 0 does nothing, 1 works at once, 2 by projectiles */
    int8_t nActTransmit;                 /* +8 ACTTRANSMITBASE id, -1 none */
    uint8_t nActTransmitCount;           /* +9 projectiles emitted */
    uint8_t nIcon;                       /* +10 skill icon index */
    uint8_t nFlags;                      /* +11 ACT_FLAG_* (char/act.h) */
    uint8_t nVibration;                  /* +12 vibration strength, 0 none */
    uint16_t nManaExpr;                  /* +13 mana cost formula */
    uint16_t nCoolTime;                  /* +15 cool time */
    uint16_t nActUnitStart;              /* +17 first ACTUNITBASE row */
    uint8_t nActUnitCount;               /* +19 number of ACTUNITBASE rows */
    uint8_t unk_20[3];                   /* +20 no reader found */
    int8_t nLevelStep;                   /* +23 a SKILLTRAINBASE id (ACTSYSTEM_GetSkillParam), -1 none; the name is wrong */
    int16_t nEffect1;                    /* +24 EFFECTINFOBASE id on the caster, -1 none */
    int16_t nEffect2;                    /* +26 second EFFECTINFOBASE id, -1 none */
    int8_t nSound;                       /* +28 sound id, -1 none */
    int16_t nSkillTrain;                 /* +29 SKILLTRAINBASE id, -1 none */
    int8_t nMercenaryGroupSkill;         /* +31 mercenary group skill index, -1 none */
} ACTDATABASE_Record;

/* table 29: action unit, 21 bytes (267 records in v1.4.2) */
typedef struct ACTUNITBASE_Record {
    int8_t nType;                        /* +0 ACTUNIT_* (char/act.h) */
    uint8_t nTarget;                     /* +1 whom it works on: ACT_TARGET_* */
    uint8_t nRange;                      /* +2 how far around, in map cells */
    uint8_t nCondition;                  /* +3 CONDITIONBASE id */
    int16_t nBuffID;                     /* +4 BUFFDATABASE id when nType == 2, attribute when 4, stat when 14 */
    int8_t nCalcOp;                      /* +6 UTIL_Calculate operator */
    uint16_t nExpr1;                     /* +7 memorytext_e formula id */
    uint16_t nExpr2;                     /* +9 memorytext_e formula id */
    uint8_t nStatRate[5];                /* +11 tenths of STR, DEX, VIT, INT, MEN added to the damage */
    int16_t nEffect1;                    /* +16 EFFECTINFOBASE id on whom it works, -1 none */
    int16_t nEffect2;                    /* +18 a second one, -1 none */
    int8_t nSound;                       /* +20 when it works, -1 none */
} ACTUNITBASE_Record;

/* table 30: projectile (act transmit), 10 bytes (30 records in v1.4.2) */
typedef struct ACTTRANSMITBASE_Record {
    int8_t nMoveType;                    /* +0 movement type switch */
    uint8_t nFlags;                      /* +1 ACTTRANSMIT_FLAG_* (acttrans.h) */
    int16_t nEffectID;                   /* +2 EFFECTINFOBASE id drawn */
    uint8_t nSpeed;                      /* +4 frame at which it acts, not a speed (ACTTRANS.nHitFrame) */
    int16_t nHitEffect;                  /* +5 effect on hit, -1 none */
    uint8_t unk_7;                       /* +7 0..11 */
    int8_t nAddID;                       /* +8 ACTTRANSMIT_ADDBASE id, -1 none */
    int8_t nCountMode;                   /* +9 copies, each with the next ADD row; below 2: one */
} ACTTRANSMITBASE_Record;

/* table 31: buff, 12 bytes (93 records in v1.4.2) */
typedef struct BUFFDATABASE_Record {
    uint8_t nType;                       /* +0 buff type; switch in CHAR_ApplyDot, flags in CHAR_Process */
    uint8_t nTick;                       /* +1 read by CHAR_InitializeFromBuff, CHAR_Process */
    uint16_t nDurationExpr;              /* +2 duration formula */
    uint8_t nBuffUnitStart;              /* +4 first BUFFUNITBASE row */
    uint8_t nBuffUnitCount;              /* +5 number of BUFFUNITBASE rows */
    int16_t nEffectID;                   /* +6 EFFECTINFOBASE id drawn on the character, -1 none */
    int16_t nEffectID2;                  /* +8 second effect, -1 none */
    int16_t nIcon;                       /* +10 buff icon */
} BUFFDATABASE_Record;

/* table 32: buff unit, 6 bytes (178 records in v1.4.2) */
typedef struct BUFFUNITBASE_Record {
    int8_t nType;                        /* +0 0: attribute change; 1: status detail */
    int16_t nAttr;                       /* +1 attribute index */
    int8_t nCalcOp;                      /* +3 UTIL_Calculate operator / BUFFUNIT_GetValue mode */
    uint16_t nValueExpr;                 /* +4 value formula */
} BUFFUNITBASE_Record;

/* table 33: projectile add-on, 14 bytes (9 records in v1.4.2) */
typedef struct ACTTRANSMIT_ADDBASE_Record {
    int16_t unk_0;                       /* +0 small id */
    int16_t nOffsetX;                    /* +2 x offset added to the projectile position */
    int16_t nOffsetY;                    /* +4 y offset */
    uint8_t nMode;                       /* +6 placement mode switch */
    int16_t nOffsetX2;                   /* +7 added to +0x522 */
    int16_t nOffsetY2;                   /* +9 added to +0x524 */
    uint8_t nTraceSpeed;                 /* +11 read by ACTTRANS_ProcessPosition, ACTTRANS_ProcessTrace */
    int8_t nCount;                       /* +12 read by ACTTRANSSYSTEM_Make */
    int8_t nRadiateCount;                /* +13 MATH_GetRandom(0,n-1) in ACTTRANSSYSTEM_MakeRadiate */
} ACTTRANSMIT_ADDBASE_Record;

/* table 34: skill description, 24 bytes (114 records in v1.4.2) */
typedef struct SKILLDESCBASE_Record {
    uint16_t nActID;                     /* +0 ACTDATABASE id matched */
    uint16_t nDescText;                  /* +2 description */
    uint8_t nFlags4;                     /* +4 bit0 passed to UIDesc_MakeSkillAbility */
    uint8_t nFlags5;                     /* +5 bit0 passed to UIDesc_MakeSkillAbility */
    uint16_t nValueExpr[3];              /* +6 ability value formulas */
    uint16_t nAbilityText[6];            /* +12 ability label texts */
} SKILLDESCBASE_Record;

/* table 35: skill train points, 4 bytes (32 records in v1.4.2) */
typedef struct SKILLTRAINPOINTBASE_Record {
    uint8_t nNeedPoint;                  /* +0 points needed */
    uint8_t nTotalPoint;                 /* +1 accumulated points */
    uint8_t nNeedLevel;                  /* +2 level requirement */
    uint8_t unk_3;                       /* +3 like nTotalPoint, for all but the hero (CHAR.nMercenarySlot != 0) */
} SKILLTRAINPOINTBASE_Record;

/* table 36: skill train, 11 bytes (93 records in v1.4.2) */
typedef struct SKILLTRAINBASE_Record {
    int8_t nClass;                       /* +0 character class */
    uint16_t nActID;                     /* +1 ACTDATABASE id */
    uint8_t unk_3;                       /* +3 read by UISkill_MakeSkillInfo */
    uint8_t unk_4;                       /* +4 no reader found */
    uint8_t nNeedLevel;                  /* +5 base level requirement */
    uint8_t nInitLevel;                  /* +6 initial/limit level */
    uint8_t nMaxLevel;                   /* +7 max skill level */
    uint8_t nLevelStep;                  /* +8 level step per skill level */
    uint8_t nSlot;                       /* +9 skill slot in the character skill array */
    uint8_t nTrainPointStart;            /* +10 first SKILLTRAINPOINTBASE row */
} SKILLTRAINBASE_Record;

/* table 37: costume group (per costume part), 6 bytes (16 records in v1.4.2) Row index = costume part (0..15). */
typedef struct CHARACTERCOSTUMEGROUPBASE_Record {
    int8_t nEquipSlot;                   /* +0 equipment slot whose item overrides the part, -1 none */
    uint32_t nItemClassMask;             /* +1 item classes that override the part */
    uint8_t unk_5;                       /* +5 0xff */
} CHARACTERCOSTUMEGROUPBASE_Record;

/* table 38: character costume, 21 bytes (76 records in v1.4.2) */
typedef struct CHARACTERCOSTUMEBASE_Record {
    uint8_t nFlags;                      /* +0 bit0/bit1: part may be overridden by equipment */
    int8_t nPiece[16];                   /* +1 piece index per costume part 0..15, -1 none */
    int16_t nPalette;                    /* +17 palette id for part 2 */
    int16_t nPalette2;                   /* +19 palette id for parts 1 and 11 */
} CHARACTERCOSTUMEBASE_Record;

/* table 39: character costume palette (unused by code), 2 bytes (139 records in v1.4.2) No code reads CHARACTERCOSTUMEPALETTEBASE_*. */
typedef struct CHARACTERCOSTUMEPALETTEBASE_Record {
    int16_t unk_0;                       /* +0 -1 or small id */
} CHARACTERCOSTUMEPALETTEBASE_Record;

/* table 40: SNA image file, 3 bytes (15 records in v1.4.2) */
typedef struct IMAGEFILEBASE_Record {
    uint16_t nFileNameExpr;              /* +0 file name */
    uint8_t nFlags;                      /* +2 install flags */
} IMAGEFILEBASE_Record;

/* table 41: animation area, 8 bytes (75 records in v1.4.2) */
typedef struct ANIMATIONAREABASE_Record {
    uint16_t nAnimType;                  /* +0 matched by CHAR_SetAreaType */
    uint8_t nFaceX;                      /* +2 face offset x */
    uint8_t nFaceY;                      /* +3 face offset y */
    int8_t nArea[4];                     /* +4 left/right/top/bottom extents */
} ANIMATIONAREABASE_Record;

/* table 42: animation type, 9 bytes (56 records in v1.4.2) */
typedef struct ANIMATIONTYPEBASE_Record {
    uint16_t nDefineStart;               /* +0 first ANIMATIONDEFINEBASE row */
    uint8_t nDefineCount;                /* +2 number of ANIMATIONDEFINEBASE rows */
    int8_t nFaceX;                       /* +3 face offset */
    int8_t nFaceY;                       /* +4 face offset */
    int8_t nArea[4];                     /* +5 area extents */
} ANIMATIONTYPEBASE_Record;

/* table 43: animation define, 25 bytes (334 records in v1.4.2) */
typedef struct ANIMATIONDEFINEBASE_Record {
    uint16_t nAction;                    /* +0 action key matched */
    uint16_t nMask;                      /* +2 direction/state mask */
    uint16_t nAlt;                       /* +4 alternative key */
    uint8_t nSprite;                     /* +6 SNA pack */
    uint16_t nAnimation;                 /* +7 animation id */
    int8_t nHitFrame;                    /* +9 frame on which the action fires, -1 none */
    int16_t nEffect[4];                  /* +10 EFFECTSYSTEM_AddEffectEx ids per direction */
    int8_t nEffectFrame;                 /* +18 frame for the effects */
    int16_t nCasterEffect;               /* +19 effect on the caster of a skill, -1 none */
    int16_t nEffect2;                    /* +21 EFFECTSYSTEM_AddEffectEx id */
    int8_t nEffect2Frame;                /* +23 frame for nEffect2 */
    int8_t nEffect2Target;               /* +24 who gets nEffect2 (nType of CHAR_MakeTargetList) */
} ANIMATIONDEFINEBASE_Record;

/* table 44: monster costume, 6 bytes (38 records in v1.4.2) */
typedef struct MONSTERCOSTUMEBASE_Record {
    int8_t nPiece[6];                    /* +0 piece per costume part */
} MONSTERCOSTUMEBASE_Record;

/* table 45: monster skill type (unused by code), 4 bytes (1 records in v1.4.2) No code reads MONSKILLTYPEBASE_*. */
typedef struct MONSKILLTYPEBASE_Record {
    uint8_t unk_0[4];                    /* +0 single row 00 00 01 00 */
} MONSKILLTYPEBASE_Record;

/* table 46: monster skill, 5 bytes (126 records in v1.4.2) */
typedef struct MONSKILLBASE_Record {
    uint8_t nAIType;                     /* +0 copied into the monster AI slot */
    uint8_t nActID;                      /* +1 action learnt */
    uint8_t nParam2;                     /* +2 copied into the AI slot */
    uint8_t nParam3;                     /* +3 copied into the AI slot */
    uint8_t nParam4;                     /* +4 read by MONSTERAI_Init */
} MONSKILLBASE_Record;

/* table 47: monster, 39 bytes (553 records in v1.4.2) Attribute numbers are CHAR attribute ids (CHAR +0x24 + 4*id); names from ITEMOPTINFOBASE kind-1 rows. */
typedef struct MONDATABASE_Record {
    uint16_t nNameText;                  /* +0 monster name */
    uint8_t nLevel;                      /* +2 level */
    uint8_t nFlags;                      /* +3 monster flags */
    uint8_t nSoundType;                  /* +4 attack/death sound set */
    uint8_t nAttr5D;                     /* +5 value of attribute 0x5d */
    uint8_t nAttr5B;                     /* +6 value of attribute 0x5b, adjusted by level difference */
    uint32_t nAttr1E;                    /* +7 value of attribute 0x1e, x3.6 on hard maps */
    uint16_t nAttr04;                    /* +11 value of attributes 4 and 8, x1.2 on hard maps */
    uint8_t unk_13[2];                   /* +13 no reader found */
    uint8_t nAttr07;                     /* +15 attribute 7 = value*10 */
    uint8_t nMagicDamageResist;          /* +16 attribute 11 */
    uint8_t nCriticalRate;               /* +17 attribute 0 */
    uint8_t nCriticalDamageResist;       /* +18 attribute 2 */
    uint8_t nCriticalResist;             /* +19 attribute 1 */
    uint8_t nEvasionRate;                /* +20 attribute 12 */
    uint16_t nGenID;                     /* +21 read by CHARLOCSYSTEM_Load, MAP_LoadLayer */
    int8_t nDisplay;                     /* +23 read by CHAR_MakeDisplayInfo */
    uint8_t nDisplay2;                   /* +24 read by CHAR_MakeDisplayInfo */
    uint16_t nAnimType;                  /* +25 ANIMATIONTYPEBASE id */
    uint16_t nDrawFlags;                 /* +27 draw flags: shadow, alpha */
    uint8_t unk_29;                      /* +29 no reader found */
    int16_t nPalette;                    /* +30 palette id, -1 none */
    uint8_t unk_32[2];                   /* +32 no reader found */
    int8_t nMonSkillStart;               /* +34 first MONSKILLBASE row */
    int8_t nMonSkillCount;               /* +35 number of MONSKILLBASE rows */
    uint8_t nAttr10;                     /* +36 attribute 0x10, adjusted by level difference */
    int16_t nDefaultAct;                 /* +37 default attack ACT id */
} MONDATABASE_Record;

/* table 48: monster AI info, 2 bytes (13 records in v1.4.2) */
typedef struct MONAIINFOBASE_Record {
    uint8_t nCheckProgress;              /* +0 1 = condition checked */
    uint8_t unk_1;                       /* +1 0/1 */
} MONAIINFOBASE_Record;

/* table 49: quest drop, 5 bytes (139 records in v1.4.2) */
typedef struct QUESTDROPBASE_Record {
    uint16_t nMonsterID;                 /* +0 monster matched */
    uint16_t nItemID;                    /* +2 quest item matched */
    uint8_t nRate;                       /* +4 drop rate returned */
} QUESTDROPBASE_Record;

/* table 50: NPC function, 5 bytes (51 records in v1.4.2) */
typedef struct NPCFUNCBASE_Record {
    uint16_t nNameText;                  /* +0 menu text */
    int16_t nPriceRate;                  /* +2 percent applied to buy prices */
    uint8_t nFlags;                      /* +4 bit0: hidden */
} NPCFUNCBASE_Record;

/* table 51: NPC info, 10 bytes (656 records in v1.4.2) */
typedef struct NPCINFOBASE_Record {
    uint16_t nNameText;                  /* +0 NPC name */
    uint8_t nFlags;                      /* +2 NPC flags */
    int8_t nClass;                       /* +3 class / portrait type */
    uint8_t unk_4;                       /* +4 small value */
    uint16_t nAnimType;                  /* +5 ANIMATIONTYPEBASE id */
    int16_t nPalette;                    /* +7 palette id, -1 none */
    int8_t nMinimapIcon;                 /* +9 minimap marker */
} NPCINFOBASE_Record;

/* table 52: NPC function link, 3 bytes (49 records in v1.4.2) */
typedef struct NPCFUNCLINKBASE_Record {
    uint16_t nNpcID;                     /* +0 NPC matched */
    uint8_t nFuncID;                     /* +2 NPCFUNCBASE id */
} NPCFUNCLINKBASE_Record;

/* table 53: NPC description, 4 bytes (43 records in v1.4.2) */
typedef struct NPCDESCBASE_Record {
    uint16_t nNpcID;                     /* +0 NPC matched */
    uint16_t nDescText;                  /* +2 description text */
} NPCDESCBASE_Record;

/* table 54: NPC ability, 6 bytes (154 records in v1.4.2) */
typedef struct NPCABILITYBASE_Record {
    uint16_t nNpcID;                     /* +0 NPC matched */
    uint8_t nKind;                       /* +2 2: give item */
    uint8_t nIndex;                      /* +3 ability / slot index */
    uint16_t nValue;                     /* +4 item id or value */
} NPCABILITYBASE_Record;

/* table 55: NPC costume, 1 bytes (13 records in v1.4.2) */
typedef struct NPCCOSTUMEBASE_Record {
    int8_t nPiece;                       /* +0 costume piece */
} NPCCOSTUMEBASE_Record;

/* table 56: map feature info, 6 bytes (166 records in v1.4.2) */
typedef struct MAPFEATUREINFOBASE_Record {
    int8_t nArea[4];                     /* +0 left/right/top/bottom extents */
    uint8_t nFilter;                     /* +4 filter applied */
    uint8_t nFilterParam;                /* +5 filter parameter */
} MAPFEATUREINFOBASE_Record;

/* table 57: map palette set, 34 bytes (11 records in v1.4.2) */
typedef struct MAPCOLORBASE_Record {
    int16_t nTilePalette[8];             /* +0 tile palette ids, -1 none */
    int16_t nFeaturePalette[9];          /* +16 map feature palette ids, -1 none */
} MAPCOLORBASE_Record;

/* table 58: map info, 11 bytes (416 records in v1.4.2) Row index = map id (m<N>.dat). */
typedef struct MAPINFOBASE_Record {
    uint16_t nNameText;                  /* +0 map name */
    uint8_t nFlags;                      /* +2 map flags: town, save notice, ... */
    uint8_t nMapColor;                   /* +3 MAPCOLORBASE id */
    uint8_t nBGM;                        /* +4 background music */
    uint8_t nAmbient;                    /* +5 ambient sound */
    uint8_t nLevel;                      /* +6 map level for monsters, drops, sales */
    int16_t nGenMonster;                 /* +7 monster generated, -1 none */
    uint8_t unk_9;                       /* +9 read by MAP_Load */
    uint8_t nGenTime;                    /* +10 monster regeneration time */
} MAPINFOBASE_Record;

/* table 59: event, 8 bytes (608 records in v1.4.2) */
typedef struct EVTINFOBASE_Record {
    uint16_t nCondStart;                 /* +0 first EVTCONDBASE row */
    uint8_t nCondCount;                  /* +2 number of EVTCONDBASE rows; 0 = never */
    uint16_t nCmdStart;                  /* +3 first command in eventdata.dat */
    uint16_t nCmdCount;                  /* +5 number of commands */
    uint8_t nFlags;                      /* +7 event flags */
} EVTINFOBASE_Record;

/* table 60: event condition, 7 bytes (873 records in v1.4.2) */
typedef struct EVTCONDBASE_Record {
    uint8_t nType;                       /* +0 0: map+area, 1: event state, 2: quest state mask, 3: talk ... */
    uint16_t nParam;                     /* +1 map id / expected state / mask */
    uint32_t nValue;                     /* +3 area rect packed as 4 bytes, event id, or quest id */
} EVTCONDBASE_Record;

/* table 61: event command info, 1 bytes (78 records in v1.4.2) Row index = eventdata opcode. */
typedef struct EVTCMDBASE_Record {
    uint8_t nFlags;                      /* +0 per-opcode flags */
} EVTCMDBASE_Record;

/* table 62: effect, 7 bytes (659 records in v1.4.2) */
typedef struct EFFECTINFOBASE_Record {
    int16_t nAnimation;                  /* +0 animation id */
    uint8_t nFlags;                      /* +2 bit2: only for the active player */
    int8_t nLayer;                       /* +3 draw layer passed to EFFECTSYSTEM_AddEffectWithEffectID */
    int8_t nSprite;                      /* +4 SNA pack id */
    int16_t nPalette;                    /* +5 palette id, -1 none */
} EFFECTINFOBASE_Record;

/* table 63: choice dialog, 14 bytes (37 records in v1.4.2) */
typedef struct CHOICEBASE_Record {
    uint16_t nMainText;                  /* +0 question text */
    uint16_t nItemText[6];               /* +2 answer texts */
} CHOICEBASE_Record;

/* table 64: quest group, 3 bytes (260 records in v1.4.2) */
typedef struct QUESTGROUPBASE_Record {
    uint16_t nNameText;                  /* +0 group name */
    uint8_t nFlags;                      /* +2 bit0: shown in quest menu */
} QUESTGROUPBASE_Record;

/* table 65: quest, 32 bytes (507 records in v1.4.2) */
typedef struct QUESTINFOBASE_Record {
    uint16_t nGroupID;                   /* +0 QUESTGROUPBASE id */
    uint16_t nNameText;                  /* +2 quest title */
    int16_t nPrevQuest;                  /* +4 compared in QUESTSYSTEM_GetNextQuest, NPCSYSTEM_CheckFunctionDisplay */
    int16_t nNpcID;                      /* +6 NPC that takes the quest */
    int16_t nMapLink;                    /* +8 map link target, -1 none */
    uint16_t nRewardExp;                 /* +10 experience reward */
    uint8_t nType;                       /* +12 quest type switch */
    uint8_t nFlags;                      /* +13 quest flags */
    uint16_t nBeginText;                 /* +14 begin text */
    uint16_t nText16;                    /* +16 text id */
    uint16_t nText18;                    /* +18 text id */
    uint16_t nLinkStart;                 /* +20 first QUESTLINKBASE row */
    uint8_t nLinkCount;                  /* +22 number of QUESTLINKBASE rows */
    uint16_t nCompleteStart;             /* +23 first QUESTCOMPLETEBASE row */
    uint8_t nCompleteCount;              /* +25 number of QUESTCOMPLETEBASE rows */
    uint16_t nRewardStart;               /* +26 first QUESTREWARDBASE row */
    uint8_t nRewardCount;                /* +28 number of QUESTREWARDBASE rows */
    uint16_t nPrepareStart;              /* +29 first QUESTPREPAREBASE row */
    uint8_t nPrepareCount;               /* +31 number of QUESTPREPAREBASE rows */
} QUESTINFOBASE_Record;

/* table 66: quest prerequisite, 5 bytes (100 records in v1.4.2) */
typedef struct QUESTLINKBASE_Record {
    uint16_t unk_0;                      /* +0 quest-id-like value */
    uint16_t nQuestID;                   /* +2 quest whose state is checked */
    uint8_t nState;                      /* +4 minimum state */
} QUESTLINKBASE_Record;

/* table 67: quest completion objective, 4 bytes (513 records in v1.4.2) */
typedef struct QUESTCOMPLETEBASE_Record {
    uint16_t nItemID;                    /* +0 item / target id */
    uint16_t nCount;                     /* +2 amount needed */
} QUESTCOMPLETEBASE_Record;

/* table 68: quest object change, 11 bytes (35 records in v1.4.2) */
typedef struct QUESTOBJECTCHANGEBASE_Record {
    uint16_t nQuestID;                   /* +0 quest matched */
    uint16_t nNpcID;                     /* +2 NPC matched */
    uint16_t nEventParam;                /* +4 passed to QUESTSYSTEM_OnEvent(2,..) */
    uint8_t nFlags;                      /* +6 bit0: skip CHAR_UpdateInfoState */
    uint16_t nText;                      /* +7 message text */
    uint16_t nMenuText;                  /* +9 NPC menu text */
} QUESTOBJECTCHANGEBASE_Record;

/* table 69: quest prepare item, 4 bytes (10 records in v1.4.2) */
typedef struct QUESTPREPAREBASE_Record {
    uint16_t nItemID;                    /* +0 item given at quest start */
    uint16_t nCount;                     /* +2 amount */
} QUESTPREPAREBASE_Record;

/* table 70: quest reward, 5 bytes (394 records in v1.4.2) */
typedef struct QUESTREWARDBASE_Record {
    uint16_t nItemID;                    /* +0 reward item, 0 = money */
    uint16_t nCount;                     /* +2 amount */
    uint8_t nClassMask;                  /* +4 bit per class that receives the row */
} QUESTREWARDBASE_Record;

/* table 71: quest monster/item generator, 10 bytes (263 records in v1.4.2) */
typedef struct QUESTGENBASE_Record {
    uint16_t nQuestID;                   /* +0 quest whose state enables the row */
    uint8_t nType;                       /* +2 read by QUESTSYSTEM_LoadGenInfo */
    uint16_t nItemID;                    /* +3 item created */
    uint16_t nMapID;                     /* +5 read by QUESTSYSTEM_LoadGenInfo */
    uint8_t nX;                          /* +7 tile x */
    uint8_t nY;                          /* +8 tile y */
    uint8_t nFlags;                      /* +9 packed into the generator entry */
} QUESTGENBASE_Record;

/* table 72: UI symbol text, 2 bytes (172 records in v1.4.2) */
typedef struct SYMBOLBASE_Record {
    uint16_t nText;                      /* +0 UI string; row index is a fixed symbol id */
} SYMBOLBASE_Record;

/* table 73: message text, 2 bytes (190 records in v1.4.2) */
typedef struct TEXTDATABASE_Record {
    uint16_t nText;                      /* +0 game message; row index is a fixed message id */
} TEXTDATABASE_Record;

/* table 74: loading tip, 2 bytes (27 records in v1.4.2) */
typedef struct TIPBASE_Record {
    uint16_t nText;                      /* +0 tip text */
} TIPBASE_Record;

/* table 75: fixed monster drop, 6 bytes (160 records in v1.4.2) */
typedef struct MONSTERDROPBASE_Record {
    uint16_t nMonsterID;                 /* +0 monster matched */
    uint16_t nItemID;                    /* +2 item created */
    uint16_t nRateExpr;                  /* +4 drop chance formula */
} MONSTERDROPBASE_Record;

/* table 76: item box content, 6 bytes (86 records in v1.4.2) */
typedef struct OPENITEMBOXBASE_Record {
    uint16_t nBoxItemID;                 /* +0 box item matched */
    uint16_t nItemID;                    /* +2 item that may come out */
    uint16_t nWeight;                    /* +4 random weight */
} OPENITEMBOXBASE_Record;

/* table 77: drop info, 29 bytes (10 records in v1.4.2) */
typedef struct DROPINFOBASE_Record {
    uint16_t nRate[9];                   /* +0 chance per kind of drop, see CHARSYSTEM_DropItem */
    uint16_t nRateExpr[3];               /* +18 the same as formulas of the level: unique, epic, fixed item */
    uint16_t nDetailStart;               /* +24 first DROPDETAILINFOBASE row */
    uint8_t nDetailCount;                /* +26 number of DROPDETAILINFOBASE rows */
    int16_t nMonsterID;                  /* +27 monster produced as a drop, -1 none */
} DROPINFOBASE_Record;

/* table 78: drop detail, 8 bytes (158 records in v1.4.2) */
typedef struct DROPDETAILINFOBASE_Record {
    uint16_t nKind;                      /* +0 matched against the drop kind */
    uint16_t nItemID;                    /* +2 item / item-class id */
    uint16_t nWeight;                    /* +4 random weight */
    uint8_t nFlags;                      /* +6 bit3 checked */
    uint8_t unk_7;                       /* +7 0xff */
} DROPDETAILINFOBASE_Record;

/* table 79: spring / event drop, 10 bytes (20 records in v1.4.2) */
typedef struct DROPEVTBASE_Record {
    uint8_t nType;                       /* +0 matched */
    uint16_t nID;                        /* +1 spring id matched */
    uint8_t nEffect;                     /* +3 effect switch: 0 = HP/MP rate, ... */
    uint16_t nValue;                     /* +4 effect value */
    uint16_t nRate;                      /* +6 chance */
    uint16_t nText;                      /* +8 message text */
} DROPEVTBASE_Record;

/* table 80: event sound, 5 bytes (99 records in v1.4.2) */
typedef struct SOUNDINFOBASE_Record {
    uint8_t nFlags;                      /* +0 bit0: BGM instead of SE */
    uint16_t nValue;                     /* +1 sound parameter */
    uint16_t unk_3;                      /* +3 always 0 */
} SOUNDINFOBASE_Record;

/* table 81: help text, 5 bytes (20 records in v1.4.2) */
typedef struct HELPTEXTBASE_Record {
    int8_t nFlags;                       /* +0 bit3 counted */
    uint16_t nTitleText;                 /* +1 menu label */
    uint16_t nBodyText;                  /* +3 help body */
} HELPTEXTBASE_Record;

/* table 82: max level (unused by code), 4 bytes (48 records in v1.4.2) No code reads MAXLEVELBASE_*. */
typedef struct MAXLEVELBASE_Record {
    uint8_t unk_0;                       /* +0 0..5 */
    uint8_t unk_1;                       /* +1 0..8 */
    uint16_t unk_2;                      /* +2 value or 0xffff */
} MAXLEVELBASE_Record;

/* table 83: install file list, 7 bytes (17 records in v1.4.2) */
typedef struct INSTALLBASE_Record {
    uint16_t nFileNameExpr;              /* +0 file name */
    uint32_t nSize;                      /* +2 size; matches neither packed nor unpacked size */
    uint8_t nFlags;                      /* +6 bit0: has resource wrapper */
} INSTALLBASE_Record;

/* table 84: cash item group (unused by code), 3 bytes (7 records in v1.4.2) No code reads CASHITEMGROUPBASE_*. */
typedef struct CASHITEMGROUPBASE_Record {
    uint16_t unk_0;                      /* +0 text id */
    uint8_t unk_2;                       /* +2 1..7 */
} CASHITEMGROUPBASE_Record;

/* table 85: cash item (unused by code), 8 bytes (44 records in v1.4.2) No code reads CASHITEMBASE_*. */
typedef struct CASHITEMBASE_Record {
    uint16_t unk_0;                      /* +0 item id */
    uint8_t unk_2;                       /* +2 count */
    uint32_t unk_3;                      /* +3 price */
    uint8_t unk_7;                       /* +7 group */
} CASHITEMBASE_Record;

/* table 86: item pack, 5 bytes (179 records in v1.4.2) */
typedef struct ITEMPACKBASE_Record {
    uint16_t nPackItemID;                /* +0 pack item matched */
    uint16_t nItemID;                    /* +2 item unpacked */
    uint8_t nCount;                      /* +4 amount */
} ITEMPACKBASE_Record;

/* table 87: portal info (unused by code), 5 bytes (1 records in v1.4.2) No code reads PORTALINFOBASE_*. */
typedef struct PORTALINFOBASE_Record {
    uint8_t unk_0[5];                    /* +0 single zero row */
} PORTALINFOBASE_Record;

/* table 88: item description, 4 bytes (152 records in v1.4.2) */
typedef struct ITEMDESCBASE_Record {
    uint16_t nItemID;                    /* +0 item matched */
    uint16_t nDescText;                  /* +2 description */
} ITEMDESCBASE_Record;

/* table 89: color rate, 2 bytes (11 records in v1.4.2) */
typedef struct COLORRATEBASE_Record {
    uint8_t nStart;                      /* +0 first COLORRATEDATABASE row */
    uint8_t nCount;                      /* +1 number of rows */
} COLORRATEBASE_Record;

/* table 90: color rate frame, 3 bytes (66 records in v1.4.2) */
typedef struct COLORRATEDATABASE_Record {
    uint8_t nRed;                        /* +0 GRP_SetColorRate r */
    uint8_t nGreen;                      /* +1 g */
    uint8_t nBlue;                       /* +2 b */
} COLORRATEDATABASE_Record;

/* table 91: mercenary, 8 bytes (47 records in v1.4.2) */
typedef struct MERCENARYINFOBASE_Record {
    uint16_t nNpcID;                     /* +0 NPCINFOBASE id */
    uint8_t nGrade;                      /* +2 0..4, the better the rarer; into CHAR.nDisplayFlags bits 4-7 */
    uint8_t nClass;                      /* +3 read by MERCENARYSYSTEM_MakeMercenary */
    uint16_t nNameText;                  /* +4 name */
    int16_t nSkillStart;                 /* +6 MERCENARYSKILLBASE start, -1 none */
} MERCENARYINFOBASE_Record;

/* table 92: mercenary skill, 4 bytes (460 records in v1.4.2) */
typedef struct MERCENARYSKILLBASE_Record {
    int16_t nMercenary;                  /* +0 mercenary matched */
    int16_t nActID;                      /* +2 ACTDATABASE id learnt */
} MERCENARYSKILLBASE_Record;

/* table 93: mercenary group skill, 3 bytes (24 records in v1.4.2) */
typedef struct MERCENARYGROUPSKILLBASE_Record {
    uint8_t nGroup;                      /* +0 group matched */
    uint16_t nActID;                     /* +1 ACT id applied */
} MERCENARYGROUPSKILLBASE_Record;

/* table 94: cheat character (unused by code), 7 bytes (30 records in v1.4.2) No code reads CHEATCHARBASE_*. */
typedef struct CHEATCHARBASE_Record {
    uint8_t unk_0;                       /* +0 class */
    uint8_t unk_1;                       /* +1 index */
    uint8_t unk_2;                       /* +2 level? */
    uint8_t unk_3[3];                    /* +3 0 */
    uint8_t unk_6;                       /* +6 40 */
} CHEATCHARBASE_Record;

/* table 95: cheat character item (unused by code), 5 bytes (240 records in v1.4.2) No code reads CHEATCHARITEMBASE_*. */
typedef struct CHEATCHARITEMBASE_Record {
    uint8_t unk_0;                       /* +0 class */
    uint8_t unk_1;                       /* +1 index */
    uint8_t unk_2;                       /* +2 slot */
    uint16_t unk_3;                      /* +3 item id */
} CHEATCHARITEMBASE_Record;

/* table 96: sound effect, 2 bytes (170 records in v1.4.2) */
typedef struct SOUNDEFFECTBASE_Record {
    uint16_t nFileNameExpr;              /* +0 file name */
} SOUNDEFFECTBASE_Record;

/* table 97: background music, 2 bytes (14 records in v1.4.2) */
typedef struct SOUNDBGMBASE_Record {
    uint16_t nFileNameExpr;              /* +0 file name */
} SOUNDBGMBASE_Record;

/* table 98: charged (in-app) item, 6 bytes (225 records in v1.4.2) */
typedef struct CHARGEDITEMBASE_Record {
    uint16_t nItemID;                    /* +0 item */
    uint8_t unk_2;                       /* +2 count */
    uint16_t nProductID;                 /* +3 store product id */
    uint8_t unk_5;                       /* +5 index */
} CHARGEDITEMBASE_Record;

/* table 99: charged item product, 5 bytes (12 records in v1.4.2) */
typedef struct CHARGEDITEMPRODUCTBASE_Record {
    uint16_t nNameText;                  /* +0 product name */
    uint8_t unk_2;                       /* +2 0 */
    uint8_t nProductID;                  /* +3 product id */
    uint8_t nIcon;                       /* +4 icon, 0xff none */
} CHARGEDITEMPRODUCTBASE_Record;

#pragma pack(pop)

TABLES_STATIC_ASSERT(sizeof(CHARCLASSBASE_Record) == 20, "CHARCLASSBASE record size");
TABLES_STATIC_ASSERT(sizeof(STATUSINFOBASE_Record) == 6, "STATUSINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(STATUSASSIGNBASE_Record) == 2, "STATUSASSIGNBASE record size");
TABLES_STATIC_ASSERT(sizeof(STATUSDICEBASE_Record) == 24, "STATUSDICEBASE record size");
TABLES_STATIC_ASSERT(sizeof(ATTRINITBASE_Record) == 4, "ATTRINITBASE record size");
TABLES_STATIC_ASSERT(sizeof(PORTRAITBASE_Record) == 10, "PORTRAITBASE record size");
TABLES_STATIC_ASSERT(sizeof(PORTRAITCLASSBASE_Record) == 3, "PORTRAITCLASSBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARACTERSTATEBASE_Record) == 6, "CHARACTERSTATEBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARACTERSTATECHANGEBASE_Record) == 1, "CHARACTERSTATECHANGEBASE record size");
TABLES_STATIC_ASSERT(sizeof(CONDITIONBASE_Record) == 5, "CONDITIONBASE record size");
TABLES_STATIC_ASSERT(sizeof(EXPRESSBASE_Record) == 2, "EXPRESSBASE record size");
TABLES_STATIC_ASSERT(sizeof(CONSTBASE_Record) == 2, "CONSTBASE record size");
TABLES_STATIC_ASSERT(sizeof(STATUSBASE_Record) == 6, "STATUSBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMDATABASE_Record) == 23, "ITEMDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMCLASSBASE_Record) == 31, "ITEMCLASSBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMMIXLINKBASE_Record) == 4, "ITEMMIXLINKBASE record size");
TABLES_STATIC_ASSERT(sizeof(MANAGEMBASE_Record) == 3, "MANAGEMBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMRARITYGRADEBASE_Record) == 15, "ITEMRARITYGRADEBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMGRADEBASE_Record) == 13, "ITEMGRADEBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMENCHANTBASE_Record) == 9, "ITEMENCHANTBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMSTATICBASE_Record) == 4, "ITEMSTATICBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMRECOVERBASE_Record) == 9, "ITEMRECOVERBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMBUFFBASE_Record) == 3, "ITEMBUFFBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMOPTINFOBASE_Record) == 12, "ITEMOPTINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMSTATICOPTBASE_Record) == 5, "ITEMSTATICOPTBASE record size");
TABLES_STATIC_ASSERT(sizeof(DEALINFOBASE_Record) == 8, "DEALINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(RECIPEBASE_Record) == 12, "RECIPEBASE record size");
TABLES_STATIC_ASSERT(sizeof(MIXTUREBASE_Record) == 3, "MIXTUREBASE record size");
TABLES_STATIC_ASSERT(sizeof(ACTDATABASE_Record) == 32, "ACTDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(ACTUNITBASE_Record) == 21, "ACTUNITBASE record size");
TABLES_STATIC_ASSERT(sizeof(ACTTRANSMITBASE_Record) == 10, "ACTTRANSMITBASE record size");
TABLES_STATIC_ASSERT(sizeof(BUFFDATABASE_Record) == 12, "BUFFDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(BUFFUNITBASE_Record) == 6, "BUFFUNITBASE record size");
TABLES_STATIC_ASSERT(sizeof(ACTTRANSMIT_ADDBASE_Record) == 14, "ACTTRANSMIT_ADDBASE record size");
TABLES_STATIC_ASSERT(sizeof(SKILLDESCBASE_Record) == 24, "SKILLDESCBASE record size");
TABLES_STATIC_ASSERT(sizeof(SKILLTRAINPOINTBASE_Record) == 4, "SKILLTRAINPOINTBASE record size");
TABLES_STATIC_ASSERT(sizeof(SKILLTRAINBASE_Record) == 11, "SKILLTRAINBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARACTERCOSTUMEGROUPBASE_Record) == 6, "CHARACTERCOSTUMEGROUPBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARACTERCOSTUMEBASE_Record) == 21, "CHARACTERCOSTUMEBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARACTERCOSTUMEPALETTEBASE_Record) == 2, "CHARACTERCOSTUMEPALETTEBASE record size");
TABLES_STATIC_ASSERT(sizeof(IMAGEFILEBASE_Record) == 3, "IMAGEFILEBASE record size");
TABLES_STATIC_ASSERT(sizeof(ANIMATIONAREABASE_Record) == 8, "ANIMATIONAREABASE record size");
TABLES_STATIC_ASSERT(sizeof(ANIMATIONTYPEBASE_Record) == 9, "ANIMATIONTYPEBASE record size");
TABLES_STATIC_ASSERT(sizeof(ANIMATIONDEFINEBASE_Record) == 25, "ANIMATIONDEFINEBASE record size");
TABLES_STATIC_ASSERT(sizeof(MONSTERCOSTUMEBASE_Record) == 6, "MONSTERCOSTUMEBASE record size");
TABLES_STATIC_ASSERT(sizeof(MONSKILLTYPEBASE_Record) == 4, "MONSKILLTYPEBASE record size");
TABLES_STATIC_ASSERT(sizeof(MONSKILLBASE_Record) == 5, "MONSKILLBASE record size");
TABLES_STATIC_ASSERT(sizeof(MONDATABASE_Record) == 39, "MONDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(MONAIINFOBASE_Record) == 2, "MONAIINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTDROPBASE_Record) == 5, "QUESTDROPBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCFUNCBASE_Record) == 5, "NPCFUNCBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCINFOBASE_Record) == 10, "NPCINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCFUNCLINKBASE_Record) == 3, "NPCFUNCLINKBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCDESCBASE_Record) == 4, "NPCDESCBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCABILITYBASE_Record) == 6, "NPCABILITYBASE record size");
TABLES_STATIC_ASSERT(sizeof(NPCCOSTUMEBASE_Record) == 1, "NPCCOSTUMEBASE record size");
TABLES_STATIC_ASSERT(sizeof(MAPFEATUREINFOBASE_Record) == 6, "MAPFEATUREINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(MAPCOLORBASE_Record) == 34, "MAPCOLORBASE record size");
TABLES_STATIC_ASSERT(sizeof(MAPINFOBASE_Record) == 11, "MAPINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(EVTINFOBASE_Record) == 8, "EVTINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(EVTCONDBASE_Record) == 7, "EVTCONDBASE record size");
TABLES_STATIC_ASSERT(sizeof(EVTCMDBASE_Record) == 1, "EVTCMDBASE record size");
TABLES_STATIC_ASSERT(sizeof(EFFECTINFOBASE_Record) == 7, "EFFECTINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHOICEBASE_Record) == 14, "CHOICEBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTGROUPBASE_Record) == 3, "QUESTGROUPBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTINFOBASE_Record) == 32, "QUESTINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTLINKBASE_Record) == 5, "QUESTLINKBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTCOMPLETEBASE_Record) == 4, "QUESTCOMPLETEBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTOBJECTCHANGEBASE_Record) == 11, "QUESTOBJECTCHANGEBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTPREPAREBASE_Record) == 4, "QUESTPREPAREBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTREWARDBASE_Record) == 5, "QUESTREWARDBASE record size");
TABLES_STATIC_ASSERT(sizeof(QUESTGENBASE_Record) == 10, "QUESTGENBASE record size");
TABLES_STATIC_ASSERT(sizeof(SYMBOLBASE_Record) == 2, "SYMBOLBASE record size");
TABLES_STATIC_ASSERT(sizeof(TEXTDATABASE_Record) == 2, "TEXTDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(TIPBASE_Record) == 2, "TIPBASE record size");
TABLES_STATIC_ASSERT(sizeof(MONSTERDROPBASE_Record) == 6, "MONSTERDROPBASE record size");
TABLES_STATIC_ASSERT(sizeof(OPENITEMBOXBASE_Record) == 6, "OPENITEMBOXBASE record size");
TABLES_STATIC_ASSERT(sizeof(DROPINFOBASE_Record) == 29, "DROPINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(DROPDETAILINFOBASE_Record) == 8, "DROPDETAILINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(DROPEVTBASE_Record) == 10, "DROPEVTBASE record size");
TABLES_STATIC_ASSERT(sizeof(SOUNDINFOBASE_Record) == 5, "SOUNDINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(HELPTEXTBASE_Record) == 5, "HELPTEXTBASE record size");
TABLES_STATIC_ASSERT(sizeof(MAXLEVELBASE_Record) == 4, "MAXLEVELBASE record size");
TABLES_STATIC_ASSERT(sizeof(INSTALLBASE_Record) == 7, "INSTALLBASE record size");
TABLES_STATIC_ASSERT(sizeof(CASHITEMGROUPBASE_Record) == 3, "CASHITEMGROUPBASE record size");
TABLES_STATIC_ASSERT(sizeof(CASHITEMBASE_Record) == 8, "CASHITEMBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMPACKBASE_Record) == 5, "ITEMPACKBASE record size");
TABLES_STATIC_ASSERT(sizeof(PORTALINFOBASE_Record) == 5, "PORTALINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(ITEMDESCBASE_Record) == 4, "ITEMDESCBASE record size");
TABLES_STATIC_ASSERT(sizeof(COLORRATEBASE_Record) == 2, "COLORRATEBASE record size");
TABLES_STATIC_ASSERT(sizeof(COLORRATEDATABASE_Record) == 3, "COLORRATEDATABASE record size");
TABLES_STATIC_ASSERT(sizeof(MERCENARYINFOBASE_Record) == 8, "MERCENARYINFOBASE record size");
TABLES_STATIC_ASSERT(sizeof(MERCENARYSKILLBASE_Record) == 4, "MERCENARYSKILLBASE record size");
TABLES_STATIC_ASSERT(sizeof(MERCENARYGROUPSKILLBASE_Record) == 3, "MERCENARYGROUPSKILLBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHEATCHARBASE_Record) == 7, "CHEATCHARBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHEATCHARITEMBASE_Record) == 5, "CHEATCHARITEMBASE record size");
TABLES_STATIC_ASSERT(sizeof(SOUNDEFFECTBASE_Record) == 2, "SOUNDEFFECTBASE record size");
TABLES_STATIC_ASSERT(sizeof(SOUNDBGMBASE_Record) == 2, "SOUNDBGMBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARGEDITEMBASE_Record) == 6, "CHARGEDITEMBASE record size");
TABLES_STATIC_ASSERT(sizeof(CHARGEDITEMPRODUCTBASE_Record) == 5, "CHARGEDITEMPRODUCTBASE record size");

/* The globals EXCELDATA_CreateGameData fills (original exported names). */
extern uint8_t *CHARCLASSBASE_pData;
extern uint16_t CHARCLASSBASE_nRecordCount;
extern uint8_t CHARCLASSBASE_nRecordSize;
extern uint8_t *STATUSINFOBASE_pData;
extern uint16_t STATUSINFOBASE_nRecordCount;
extern uint8_t STATUSINFOBASE_nRecordSize;
extern uint8_t *STATUSASSIGNBASE_pData;
extern uint16_t STATUSASSIGNBASE_nRecordCount;
extern uint8_t STATUSASSIGNBASE_nRecordSize;
extern uint8_t *STATUSDICEBASE_pData;
extern uint16_t STATUSDICEBASE_nRecordCount;
extern uint8_t STATUSDICEBASE_nRecordSize;
extern uint8_t *ATTRINITBASE_pData;
extern uint16_t ATTRINITBASE_nRecordCount;
extern uint8_t ATTRINITBASE_nRecordSize;
extern uint8_t *PORTRAITBASE_pData;
extern uint16_t PORTRAITBASE_nRecordCount;
extern uint8_t PORTRAITBASE_nRecordSize;
extern uint8_t *PORTRAITCLASSBASE_pData;
extern uint16_t PORTRAITCLASSBASE_nRecordCount;
extern uint8_t PORTRAITCLASSBASE_nRecordSize;
extern uint8_t *CHARACTERSTATEBASE_pData;
extern uint16_t CHARACTERSTATEBASE_nRecordCount;
extern uint8_t CHARACTERSTATEBASE_nRecordSize;
extern uint8_t *CHARACTERSTATECHANGEBASE_pData;
extern uint16_t CHARACTERSTATECHANGEBASE_nRecordCount;
extern uint8_t CHARACTERSTATECHANGEBASE_nRecordSize;
extern uint8_t *CONDITIONBASE_pData;
extern uint16_t CONDITIONBASE_nRecordCount;
extern uint8_t CONDITIONBASE_nRecordSize;
extern uint8_t *EXPRESSBASE_pData;
extern uint16_t EXPRESSBASE_nRecordCount;
extern uint8_t EXPRESSBASE_nRecordSize;
extern uint8_t *CONSTBASE_pData;
extern uint16_t CONSTBASE_nRecordCount;
extern uint8_t CONSTBASE_nRecordSize;
extern uint8_t *STATUSBASE_pData;
extern uint16_t STATUSBASE_nRecordCount;
extern uint8_t STATUSBASE_nRecordSize;
extern uint8_t *ITEMDATABASE_pData;
extern uint16_t ITEMDATABASE_nRecordCount;
extern uint8_t ITEMDATABASE_nRecordSize;
extern uint8_t *ITEMCLASSBASE_pData;
extern uint16_t ITEMCLASSBASE_nRecordCount;
extern uint8_t ITEMCLASSBASE_nRecordSize;
extern uint8_t *ITEMMIXLINKBASE_pData;
extern uint16_t ITEMMIXLINKBASE_nRecordCount;
extern uint8_t ITEMMIXLINKBASE_nRecordSize;
extern uint8_t *MANAGEMBASE_pData;
extern uint16_t MANAGEMBASE_nRecordCount;
extern uint8_t MANAGEMBASE_nRecordSize;
extern uint8_t *ITEMRARITYGRADEBASE_pData;
extern uint16_t ITEMRARITYGRADEBASE_nRecordCount;
extern uint8_t ITEMRARITYGRADEBASE_nRecordSize;
extern uint8_t *ITEMGRADEBASE_pData;
extern uint16_t ITEMGRADEBASE_nRecordCount;
extern uint8_t ITEMGRADEBASE_nRecordSize;
extern uint8_t *ITEMENCHANTBASE_pData;
extern uint16_t ITEMENCHANTBASE_nRecordCount;
extern uint8_t ITEMENCHANTBASE_nRecordSize;
extern uint8_t *ITEMSTATICBASE_pData;
extern uint16_t ITEMSTATICBASE_nRecordCount;
extern uint8_t ITEMSTATICBASE_nRecordSize;
extern uint8_t *ITEMRECOVERBASE_pData;
extern uint16_t ITEMRECOVERBASE_nRecordCount;
extern uint8_t ITEMRECOVERBASE_nRecordSize;
extern uint8_t *ITEMBUFFBASE_pData;
extern uint16_t ITEMBUFFBASE_nRecordCount;
extern uint8_t ITEMBUFFBASE_nRecordSize;
extern uint8_t *ITEMOPTINFOBASE_pData;
extern uint16_t ITEMOPTINFOBASE_nRecordCount;
extern uint8_t ITEMOPTINFOBASE_nRecordSize;
extern uint8_t *ITEMSTATICOPTBASE_pData;
extern uint16_t ITEMSTATICOPTBASE_nRecordCount;
extern uint8_t ITEMSTATICOPTBASE_nRecordSize;
extern uint8_t *DEALINFOBASE_pData;
extern uint16_t DEALINFOBASE_nRecordCount;
extern uint8_t DEALINFOBASE_nRecordSize;
extern uint8_t *RECIPEBASE_pData;
extern uint16_t RECIPEBASE_nRecordCount;
extern uint8_t RECIPEBASE_nRecordSize;
extern uint8_t *MIXTUREBASE_pData;
extern uint16_t MIXTUREBASE_nRecordCount;
extern uint8_t MIXTUREBASE_nRecordSize;
extern uint8_t *ACTDATABASE_pData;
extern uint16_t ACTDATABASE_nRecordCount;
extern uint8_t ACTDATABASE_nRecordSize;
extern uint8_t *ACTUNITBASE_pData;
extern uint16_t ACTUNITBASE_nRecordCount;
extern uint8_t ACTUNITBASE_nRecordSize;
extern uint8_t *ACTTRANSMITBASE_pData;
extern uint16_t ACTTRANSMITBASE_nRecordCount;
extern uint8_t ACTTRANSMITBASE_nRecordSize;
extern uint8_t *BUFFDATABASE_pData;
extern uint16_t BUFFDATABASE_nRecordCount;
extern uint8_t BUFFDATABASE_nRecordSize;
extern uint8_t *BUFFUNITBASE_pData;
extern uint16_t BUFFUNITBASE_nRecordCount;
extern uint8_t BUFFUNITBASE_nRecordSize;
extern uint8_t *ACTTRANSMIT_ADDBASE_pData;
extern uint16_t ACTTRANSMIT_ADDBASE_nRecordCount;
extern uint8_t ACTTRANSMIT_ADDBASE_nRecordSize;
extern uint8_t *SKILLDESCBASE_pData;
extern uint16_t SKILLDESCBASE_nRecordCount;
extern uint8_t SKILLDESCBASE_nRecordSize;
extern uint8_t *SKILLTRAINPOINTBASE_pData;
extern uint16_t SKILLTRAINPOINTBASE_nRecordCount;
extern uint8_t SKILLTRAINPOINTBASE_nRecordSize;
extern uint8_t *SKILLTRAINBASE_pData;
extern uint16_t SKILLTRAINBASE_nRecordCount;
extern uint8_t SKILLTRAINBASE_nRecordSize;
extern uint8_t *CHARACTERCOSTUMEGROUPBASE_pData;
extern uint16_t CHARACTERCOSTUMEGROUPBASE_nRecordCount;
extern uint8_t CHARACTERCOSTUMEGROUPBASE_nRecordSize;
extern uint8_t *CHARACTERCOSTUMEBASE_pData;
extern uint16_t CHARACTERCOSTUMEBASE_nRecordCount;
extern uint8_t CHARACTERCOSTUMEBASE_nRecordSize;
extern uint8_t *CHARACTERCOSTUMEPALETTEBASE_pData;
extern uint16_t CHARACTERCOSTUMEPALETTEBASE_nRecordCount;
extern uint8_t CHARACTERCOSTUMEPALETTEBASE_nRecordSize;
extern uint8_t *IMAGEFILEBASE_pData;
extern uint16_t IMAGEFILEBASE_nRecordCount;
extern uint8_t IMAGEFILEBASE_nRecordSize;
extern uint8_t *ANIMATIONAREABASE_pData;
extern uint16_t ANIMATIONAREABASE_nRecordCount;
extern uint8_t ANIMATIONAREABASE_nRecordSize;
extern uint8_t *ANIMATIONTYPEBASE_pData;
extern uint16_t ANIMATIONTYPEBASE_nRecordCount;
extern uint8_t ANIMATIONTYPEBASE_nRecordSize;
extern uint8_t *ANIMATIONDEFINEBASE_pData;
extern uint16_t ANIMATIONDEFINEBASE_nRecordCount;
extern uint8_t ANIMATIONDEFINEBASE_nRecordSize;
extern uint8_t *MONSTERCOSTUMEBASE_pData;
extern uint16_t MONSTERCOSTUMEBASE_nRecordCount;
extern uint8_t MONSTERCOSTUMEBASE_nRecordSize;
extern uint8_t *MONSKILLTYPEBASE_pData;
extern uint16_t MONSKILLTYPEBASE_nRecordCount;
extern uint8_t MONSKILLTYPEBASE_nRecordSize;
extern uint8_t *MONSKILLBASE_pData;
extern uint16_t MONSKILLBASE_nRecordCount;
extern uint8_t MONSKILLBASE_nRecordSize;
extern uint8_t *MONDATABASE_pData;
extern uint16_t MONDATABASE_nRecordCount;
extern uint8_t MONDATABASE_nRecordSize;
extern uint8_t *MONAIINFOBASE_pData;
extern uint16_t MONAIINFOBASE_nRecordCount;
extern uint8_t MONAIINFOBASE_nRecordSize;
extern uint8_t *QUESTDROPBASE_pData;
extern uint16_t QUESTDROPBASE_nRecordCount;
extern uint8_t QUESTDROPBASE_nRecordSize;
extern uint8_t *NPCFUNCBASE_pData;
extern uint16_t NPCFUNCBASE_nRecordCount;
extern uint8_t NPCFUNCBASE_nRecordSize;
extern uint8_t *NPCINFOBASE_pData;
extern uint16_t NPCINFOBASE_nRecordCount;
extern uint8_t NPCINFOBASE_nRecordSize;
extern uint8_t *NPCFUNCLINKBASE_pData;
extern uint16_t NPCFUNCLINKBASE_nRecordCount;
extern uint8_t NPCFUNCLINKBASE_nRecordSize;
extern uint8_t *NPCDESCBASE_pData;
extern uint16_t NPCDESCBASE_nRecordCount;
extern uint8_t NPCDESCBASE_nRecordSize;
extern uint8_t *NPCABILITYBASE_pData;
extern uint16_t NPCABILITYBASE_nRecordCount;
extern uint8_t NPCABILITYBASE_nRecordSize;
extern uint8_t *NPCCOSTUMEBASE_pData;
extern uint16_t NPCCOSTUMEBASE_nRecordCount;
extern uint8_t NPCCOSTUMEBASE_nRecordSize;
extern uint8_t *MAPFEATUREINFOBASE_pData;
extern uint16_t MAPFEATUREINFOBASE_nRecordCount;
extern uint8_t MAPFEATUREINFOBASE_nRecordSize;
extern uint8_t *MAPCOLORBASE_pData;
extern uint16_t MAPCOLORBASE_nRecordCount;
extern uint8_t MAPCOLORBASE_nRecordSize;
extern uint8_t *MAPINFOBASE_pData;
extern uint16_t MAPINFOBASE_nRecordCount;
extern uint8_t MAPINFOBASE_nRecordSize;
extern uint8_t *EVTINFOBASE_pData;
extern uint16_t EVTINFOBASE_nRecordCount;
extern uint8_t EVTINFOBASE_nRecordSize;
extern uint8_t *EVTCONDBASE_pData;
extern uint16_t EVTCONDBASE_nRecordCount;
extern uint8_t EVTCONDBASE_nRecordSize;
extern uint8_t *EVTCMDBASE_pData;
extern uint16_t EVTCMDBASE_nRecordCount;
extern uint8_t EVTCMDBASE_nRecordSize;
extern uint8_t *EFFECTINFOBASE_pData;
extern uint16_t EFFECTINFOBASE_nRecordCount;
extern uint8_t EFFECTINFOBASE_nRecordSize;
extern uint8_t *CHOICEBASE_pData;
extern uint16_t CHOICEBASE_nRecordCount;
extern uint8_t CHOICEBASE_nRecordSize;
extern uint8_t *QUESTGROUPBASE_pData;
extern uint16_t QUESTGROUPBASE_nRecordCount;
extern uint8_t QUESTGROUPBASE_nRecordSize;
extern uint8_t *QUESTINFOBASE_pData;
extern uint16_t QUESTINFOBASE_nRecordCount;
extern uint8_t QUESTINFOBASE_nRecordSize;
extern uint8_t *QUESTLINKBASE_pData;
extern uint16_t QUESTLINKBASE_nRecordCount;
extern uint8_t QUESTLINKBASE_nRecordSize;
extern uint8_t *QUESTCOMPLETEBASE_pData;
extern uint16_t QUESTCOMPLETEBASE_nRecordCount;
extern uint8_t QUESTCOMPLETEBASE_nRecordSize;
extern uint8_t *QUESTOBJECTCHANGEBASE_pData;
extern uint16_t QUESTOBJECTCHANGEBASE_nRecordCount;
extern uint8_t QUESTOBJECTCHANGEBASE_nRecordSize;
extern uint8_t *QUESTPREPAREBASE_pData;
extern uint16_t QUESTPREPAREBASE_nRecordCount;
extern uint8_t QUESTPREPAREBASE_nRecordSize;
extern uint8_t *QUESTREWARDBASE_pData;
extern uint16_t QUESTREWARDBASE_nRecordCount;
extern uint8_t QUESTREWARDBASE_nRecordSize;
extern uint8_t *QUESTGENBASE_pData;
extern uint16_t QUESTGENBASE_nRecordCount;
extern uint8_t QUESTGENBASE_nRecordSize;
extern uint8_t *SYMBOLBASE_pData;
extern uint16_t SYMBOLBASE_nRecordCount;
extern uint8_t SYMBOLBASE_nRecordSize;
extern uint8_t *TEXTDATABASE_pData;
extern uint16_t TEXTDATABASE_nRecordCount;
extern uint8_t TEXTDATABASE_nRecordSize;
extern uint8_t *TIPBASE_pData;
extern uint16_t TIPBASE_nRecordCount;
extern uint8_t TIPBASE_nRecordSize;
extern uint8_t *MONSTERDROPBASE_pData;
extern uint16_t MONSTERDROPBASE_nRecordCount;
extern uint8_t MONSTERDROPBASE_nRecordSize;
extern uint8_t *OPENITEMBOXBASE_pData;
extern uint16_t OPENITEMBOXBASE_nRecordCount;
extern uint8_t OPENITEMBOXBASE_nRecordSize;
extern uint8_t *DROPINFOBASE_pData;
extern uint16_t DROPINFOBASE_nRecordCount;
extern uint8_t DROPINFOBASE_nRecordSize;
extern uint8_t *DROPDETAILINFOBASE_pData;
extern uint16_t DROPDETAILINFOBASE_nRecordCount;
extern uint8_t DROPDETAILINFOBASE_nRecordSize;
extern uint8_t *DROPEVTBASE_pData;
extern uint16_t DROPEVTBASE_nRecordCount;
extern uint8_t DROPEVTBASE_nRecordSize;
extern uint8_t *SOUNDINFOBASE_pData;
extern uint16_t SOUNDINFOBASE_nRecordCount;
extern uint8_t SOUNDINFOBASE_nRecordSize;
extern uint8_t *HELPTEXTBASE_pData;
extern uint16_t HELPTEXTBASE_nRecordCount;
extern uint8_t HELPTEXTBASE_nRecordSize;
extern uint8_t *MAXLEVELBASE_pData;
extern uint16_t MAXLEVELBASE_nRecordCount;
extern uint8_t MAXLEVELBASE_nRecordSize;
extern uint8_t *INSTALLBASE_pData;
extern uint16_t INSTALLBASE_nRecordCount;
extern uint8_t INSTALLBASE_nRecordSize;
extern uint8_t *CASHITEMGROUPBASE_pData;
extern uint16_t CASHITEMGROUPBASE_nRecordCount;
extern uint8_t CASHITEMGROUPBASE_nRecordSize;
extern uint8_t *CASHITEMBASE_pData;
extern uint16_t CASHITEMBASE_nRecordCount;
extern uint8_t CASHITEMBASE_nRecordSize;
extern uint8_t *ITEMPACKBASE_pData;
extern uint16_t ITEMPACKBASE_nRecordCount;
extern uint8_t ITEMPACKBASE_nRecordSize;
extern uint8_t *PORTALINFOBASE_pData;
extern uint16_t PORTALINFOBASE_nRecordCount;
extern uint8_t PORTALINFOBASE_nRecordSize;
extern uint8_t *ITEMDESCBASE_pData;
extern uint16_t ITEMDESCBASE_nRecordCount;
extern uint8_t ITEMDESCBASE_nRecordSize;
extern uint8_t *COLORRATEBASE_pData;
extern uint16_t COLORRATEBASE_nRecordCount;
extern uint8_t COLORRATEBASE_nRecordSize;
extern uint8_t *COLORRATEDATABASE_pData;
extern uint16_t COLORRATEDATABASE_nRecordCount;
extern uint8_t COLORRATEDATABASE_nRecordSize;
extern uint8_t *MERCENARYINFOBASE_pData;
extern uint16_t MERCENARYINFOBASE_nRecordCount;
extern uint8_t MERCENARYINFOBASE_nRecordSize;
extern uint8_t *MERCENARYSKILLBASE_pData;
extern uint16_t MERCENARYSKILLBASE_nRecordCount;
extern uint8_t MERCENARYSKILLBASE_nRecordSize;
extern uint8_t *MERCENARYGROUPSKILLBASE_pData;
extern uint16_t MERCENARYGROUPSKILLBASE_nRecordCount;
extern uint8_t MERCENARYGROUPSKILLBASE_nRecordSize;
extern uint8_t *CHEATCHARBASE_pData;
extern uint16_t CHEATCHARBASE_nRecordCount;
extern uint8_t CHEATCHARBASE_nRecordSize;
extern uint8_t *CHEATCHARITEMBASE_pData;
extern uint16_t CHEATCHARITEMBASE_nRecordCount;
extern uint8_t CHEATCHARITEMBASE_nRecordSize;
extern uint8_t *SOUNDEFFECTBASE_pData;
extern uint16_t SOUNDEFFECTBASE_nRecordCount;
extern uint8_t SOUNDEFFECTBASE_nRecordSize;
extern uint8_t *SOUNDBGMBASE_pData;
extern uint16_t SOUNDBGMBASE_nRecordCount;
extern uint8_t SOUNDBGMBASE_nRecordSize;
extern uint8_t *CHARGEDITEMBASE_pData;
extern uint16_t CHARGEDITEMBASE_nRecordCount;
extern uint8_t CHARGEDITEMBASE_nRecordSize;
extern uint8_t *CHARGEDITEMPRODUCTBASE_pData;
extern uint16_t CHARGEDITEMPRODUCTBASE_nRecordCount;
extern uint8_t CHARGEDITEMPRODUCTBASE_nRecordSize;

/* Typed record access, same stride as the original (nRecordSize from the file). */
#define CHARCLASSBASE_GET(idx) \
    ((const CHARCLASSBASE_Record *)(CHARCLASSBASE_pData + (size_t)(idx) * CHARCLASSBASE_nRecordSize))
#define STATUSINFOBASE_GET(idx) \
    ((const STATUSINFOBASE_Record *)(STATUSINFOBASE_pData + (size_t)(idx) * STATUSINFOBASE_nRecordSize))
#define STATUSASSIGNBASE_GET(idx) \
    ((const STATUSASSIGNBASE_Record *)(STATUSASSIGNBASE_pData + (size_t)(idx) * STATUSASSIGNBASE_nRecordSize))
#define STATUSDICEBASE_GET(idx) \
    ((const STATUSDICEBASE_Record *)(STATUSDICEBASE_pData + (size_t)(idx) * STATUSDICEBASE_nRecordSize))
#define ATTRINITBASE_GET(idx) \
    ((const ATTRINITBASE_Record *)(ATTRINITBASE_pData + (size_t)(idx) * ATTRINITBASE_nRecordSize))
#define PORTRAITBASE_GET(idx) \
    ((const PORTRAITBASE_Record *)(PORTRAITBASE_pData + (size_t)(idx) * PORTRAITBASE_nRecordSize))
#define PORTRAITCLASSBASE_GET(idx) \
    ((const PORTRAITCLASSBASE_Record *)(PORTRAITCLASSBASE_pData + (size_t)(idx) * PORTRAITCLASSBASE_nRecordSize))
#define CHARACTERSTATEBASE_GET(idx) \
    ((const CHARACTERSTATEBASE_Record *)(CHARACTERSTATEBASE_pData + (size_t)(idx) * CHARACTERSTATEBASE_nRecordSize))
#define CHARACTERSTATECHANGEBASE_GET(idx) \
    ((const CHARACTERSTATECHANGEBASE_Record *)(CHARACTERSTATECHANGEBASE_pData + (size_t)(idx) * CHARACTERSTATECHANGEBASE_nRecordSize))
#define CONDITIONBASE_GET(idx) \
    ((const CONDITIONBASE_Record *)(CONDITIONBASE_pData + (size_t)(idx) * CONDITIONBASE_nRecordSize))
#define EXPRESSBASE_GET(idx) \
    ((const EXPRESSBASE_Record *)(EXPRESSBASE_pData + (size_t)(idx) * EXPRESSBASE_nRecordSize))
#define CONSTBASE_GET(idx) \
    ((const CONSTBASE_Record *)(CONSTBASE_pData + (size_t)(idx) * CONSTBASE_nRecordSize))
#define STATUSBASE_GET(idx) \
    ((const STATUSBASE_Record *)(STATUSBASE_pData + (size_t)(idx) * STATUSBASE_nRecordSize))
#define ITEMDATABASE_GET(idx) \
    ((const ITEMDATABASE_Record *)(ITEMDATABASE_pData + (size_t)(idx) * ITEMDATABASE_nRecordSize))
#define ITEMCLASSBASE_GET(idx) \
    ((const ITEMCLASSBASE_Record *)(ITEMCLASSBASE_pData + (size_t)(idx) * ITEMCLASSBASE_nRecordSize))
#define ITEMMIXLINKBASE_GET(idx) \
    ((const ITEMMIXLINKBASE_Record *)(ITEMMIXLINKBASE_pData + (size_t)(idx) * ITEMMIXLINKBASE_nRecordSize))
#define MANAGEMBASE_GET(idx) \
    ((const MANAGEMBASE_Record *)(MANAGEMBASE_pData + (size_t)(idx) * MANAGEMBASE_nRecordSize))
#define ITEMRARITYGRADEBASE_GET(idx) \
    ((const ITEMRARITYGRADEBASE_Record *)(ITEMRARITYGRADEBASE_pData + (size_t)(idx) * ITEMRARITYGRADEBASE_nRecordSize))
#define ITEMGRADEBASE_GET(idx) \
    ((const ITEMGRADEBASE_Record *)(ITEMGRADEBASE_pData + (size_t)(idx) * ITEMGRADEBASE_nRecordSize))
#define ITEMENCHANTBASE_GET(idx) \
    ((const ITEMENCHANTBASE_Record *)(ITEMENCHANTBASE_pData + (size_t)(idx) * ITEMENCHANTBASE_nRecordSize))
#define ITEMSTATICBASE_GET(idx) \
    ((const ITEMSTATICBASE_Record *)(ITEMSTATICBASE_pData + (size_t)(idx) * ITEMSTATICBASE_nRecordSize))
#define ITEMRECOVERBASE_GET(idx) \
    ((const ITEMRECOVERBASE_Record *)(ITEMRECOVERBASE_pData + (size_t)(idx) * ITEMRECOVERBASE_nRecordSize))
#define ITEMBUFFBASE_GET(idx) \
    ((const ITEMBUFFBASE_Record *)(ITEMBUFFBASE_pData + (size_t)(idx) * ITEMBUFFBASE_nRecordSize))
#define ITEMOPTINFOBASE_GET(idx) \
    ((const ITEMOPTINFOBASE_Record *)(ITEMOPTINFOBASE_pData + (size_t)(idx) * ITEMOPTINFOBASE_nRecordSize))
#define ITEMSTATICOPTBASE_GET(idx) \
    ((const ITEMSTATICOPTBASE_Record *)(ITEMSTATICOPTBASE_pData + (size_t)(idx) * ITEMSTATICOPTBASE_nRecordSize))
#define DEALINFOBASE_GET(idx) \
    ((const DEALINFOBASE_Record *)(DEALINFOBASE_pData + (size_t)(idx) * DEALINFOBASE_nRecordSize))
#define RECIPEBASE_GET(idx) \
    ((const RECIPEBASE_Record *)(RECIPEBASE_pData + (size_t)(idx) * RECIPEBASE_nRecordSize))
#define MIXTUREBASE_GET(idx) \
    ((const MIXTUREBASE_Record *)(MIXTUREBASE_pData + (size_t)(idx) * MIXTUREBASE_nRecordSize))
#define ACTDATABASE_GET(idx) \
    ((const ACTDATABASE_Record *)(ACTDATABASE_pData + (size_t)(idx) * ACTDATABASE_nRecordSize))
#define ACTUNITBASE_GET(idx) \
    ((const ACTUNITBASE_Record *)(ACTUNITBASE_pData + (size_t)(idx) * ACTUNITBASE_nRecordSize))
#define ACTTRANSMITBASE_GET(idx) \
    ((const ACTTRANSMITBASE_Record *)(ACTTRANSMITBASE_pData + (size_t)(idx) * ACTTRANSMITBASE_nRecordSize))
#define BUFFDATABASE_GET(idx) \
    ((const BUFFDATABASE_Record *)(BUFFDATABASE_pData + (size_t)(idx) * BUFFDATABASE_nRecordSize))
#define BUFFUNITBASE_GET(idx) \
    ((const BUFFUNITBASE_Record *)(BUFFUNITBASE_pData + (size_t)(idx) * BUFFUNITBASE_nRecordSize))
#define ACTTRANSMIT_ADDBASE_GET(idx) \
    ((const ACTTRANSMIT_ADDBASE_Record *)(ACTTRANSMIT_ADDBASE_pData + (size_t)(idx) * ACTTRANSMIT_ADDBASE_nRecordSize))
#define SKILLDESCBASE_GET(idx) \
    ((const SKILLDESCBASE_Record *)(SKILLDESCBASE_pData + (size_t)(idx) * SKILLDESCBASE_nRecordSize))
#define SKILLTRAINPOINTBASE_GET(idx) \
    ((const SKILLTRAINPOINTBASE_Record *)(SKILLTRAINPOINTBASE_pData + (size_t)(idx) * SKILLTRAINPOINTBASE_nRecordSize))
#define SKILLTRAINBASE_GET(idx) \
    ((const SKILLTRAINBASE_Record *)(SKILLTRAINBASE_pData + (size_t)(idx) * SKILLTRAINBASE_nRecordSize))
#define CHARACTERCOSTUMEGROUPBASE_GET(idx) \
    ((const CHARACTERCOSTUMEGROUPBASE_Record *)(CHARACTERCOSTUMEGROUPBASE_pData + (size_t)(idx) * CHARACTERCOSTUMEGROUPBASE_nRecordSize))
#define CHARACTERCOSTUMEBASE_GET(idx) \
    ((const CHARACTERCOSTUMEBASE_Record *)(CHARACTERCOSTUMEBASE_pData + (size_t)(idx) * CHARACTERCOSTUMEBASE_nRecordSize))
#define CHARACTERCOSTUMEPALETTEBASE_GET(idx) \
    ((const CHARACTERCOSTUMEPALETTEBASE_Record *)(CHARACTERCOSTUMEPALETTEBASE_pData + (size_t)(idx) * CHARACTERCOSTUMEPALETTEBASE_nRecordSize))
#define IMAGEFILEBASE_GET(idx) \
    ((const IMAGEFILEBASE_Record *)(IMAGEFILEBASE_pData + (size_t)(idx) * IMAGEFILEBASE_nRecordSize))
#define ANIMATIONAREABASE_GET(idx) \
    ((const ANIMATIONAREABASE_Record *)(ANIMATIONAREABASE_pData + (size_t)(idx) * ANIMATIONAREABASE_nRecordSize))
#define ANIMATIONTYPEBASE_GET(idx) \
    ((const ANIMATIONTYPEBASE_Record *)(ANIMATIONTYPEBASE_pData + (size_t)(idx) * ANIMATIONTYPEBASE_nRecordSize))
#define ANIMATIONDEFINEBASE_GET(idx) \
    ((const ANIMATIONDEFINEBASE_Record *)(ANIMATIONDEFINEBASE_pData + (size_t)(idx) * ANIMATIONDEFINEBASE_nRecordSize))
#define MONSTERCOSTUMEBASE_GET(idx) \
    ((const MONSTERCOSTUMEBASE_Record *)(MONSTERCOSTUMEBASE_pData + (size_t)(idx) * MONSTERCOSTUMEBASE_nRecordSize))
#define MONSKILLTYPEBASE_GET(idx) \
    ((const MONSKILLTYPEBASE_Record *)(MONSKILLTYPEBASE_pData + (size_t)(idx) * MONSKILLTYPEBASE_nRecordSize))
#define MONSKILLBASE_GET(idx) \
    ((const MONSKILLBASE_Record *)(MONSKILLBASE_pData + (size_t)(idx) * MONSKILLBASE_nRecordSize))
#define MONDATABASE_GET(idx) \
    ((const MONDATABASE_Record *)(MONDATABASE_pData + (size_t)(idx) * MONDATABASE_nRecordSize))
#define MONAIINFOBASE_GET(idx) \
    ((const MONAIINFOBASE_Record *)(MONAIINFOBASE_pData + (size_t)(idx) * MONAIINFOBASE_nRecordSize))
#define QUESTDROPBASE_GET(idx) \
    ((const QUESTDROPBASE_Record *)(QUESTDROPBASE_pData + (size_t)(idx) * QUESTDROPBASE_nRecordSize))
#define NPCFUNCBASE_GET(idx) \
    ((const NPCFUNCBASE_Record *)(NPCFUNCBASE_pData + (size_t)(idx) * NPCFUNCBASE_nRecordSize))
#define NPCINFOBASE_GET(idx) \
    ((const NPCINFOBASE_Record *)(NPCINFOBASE_pData + (size_t)(idx) * NPCINFOBASE_nRecordSize))
#define NPCFUNCLINKBASE_GET(idx) \
    ((const NPCFUNCLINKBASE_Record *)(NPCFUNCLINKBASE_pData + (size_t)(idx) * NPCFUNCLINKBASE_nRecordSize))
#define NPCDESCBASE_GET(idx) \
    ((const NPCDESCBASE_Record *)(NPCDESCBASE_pData + (size_t)(idx) * NPCDESCBASE_nRecordSize))
#define NPCABILITYBASE_GET(idx) \
    ((const NPCABILITYBASE_Record *)(NPCABILITYBASE_pData + (size_t)(idx) * NPCABILITYBASE_nRecordSize))
#define NPCCOSTUMEBASE_GET(idx) \
    ((const NPCCOSTUMEBASE_Record *)(NPCCOSTUMEBASE_pData + (size_t)(idx) * NPCCOSTUMEBASE_nRecordSize))
#define MAPFEATUREINFOBASE_GET(idx) \
    ((const MAPFEATUREINFOBASE_Record *)(MAPFEATUREINFOBASE_pData + (size_t)(idx) * MAPFEATUREINFOBASE_nRecordSize))
#define MAPCOLORBASE_GET(idx) \
    ((const MAPCOLORBASE_Record *)(MAPCOLORBASE_pData + (size_t)(idx) * MAPCOLORBASE_nRecordSize))
#define MAPINFOBASE_GET(idx) \
    ((const MAPINFOBASE_Record *)(MAPINFOBASE_pData + (size_t)(idx) * MAPINFOBASE_nRecordSize))
#define EVTINFOBASE_GET(idx) \
    ((const EVTINFOBASE_Record *)(EVTINFOBASE_pData + (size_t)(idx) * EVTINFOBASE_nRecordSize))
#define EVTCONDBASE_GET(idx) \
    ((const EVTCONDBASE_Record *)(EVTCONDBASE_pData + (size_t)(idx) * EVTCONDBASE_nRecordSize))
#define EVTCMDBASE_GET(idx) \
    ((const EVTCMDBASE_Record *)(EVTCMDBASE_pData + (size_t)(idx) * EVTCMDBASE_nRecordSize))
#define EFFECTINFOBASE_GET(idx) \
    ((const EFFECTINFOBASE_Record *)(EFFECTINFOBASE_pData + (size_t)(idx) * EFFECTINFOBASE_nRecordSize))
#define CHOICEBASE_GET(idx) \
    ((const CHOICEBASE_Record *)(CHOICEBASE_pData + (size_t)(idx) * CHOICEBASE_nRecordSize))
#define QUESTGROUPBASE_GET(idx) \
    ((const QUESTGROUPBASE_Record *)(QUESTGROUPBASE_pData + (size_t)(idx) * QUESTGROUPBASE_nRecordSize))
#define QUESTINFOBASE_GET(idx) \
    ((const QUESTINFOBASE_Record *)(QUESTINFOBASE_pData + (size_t)(idx) * QUESTINFOBASE_nRecordSize))
#define QUESTLINKBASE_GET(idx) \
    ((const QUESTLINKBASE_Record *)(QUESTLINKBASE_pData + (size_t)(idx) * QUESTLINKBASE_nRecordSize))
#define QUESTCOMPLETEBASE_GET(idx) \
    ((const QUESTCOMPLETEBASE_Record *)(QUESTCOMPLETEBASE_pData + (size_t)(idx) * QUESTCOMPLETEBASE_nRecordSize))
#define QUESTOBJECTCHANGEBASE_GET(idx) \
    ((const QUESTOBJECTCHANGEBASE_Record *)(QUESTOBJECTCHANGEBASE_pData + (size_t)(idx) * QUESTOBJECTCHANGEBASE_nRecordSize))
#define QUESTPREPAREBASE_GET(idx) \
    ((const QUESTPREPAREBASE_Record *)(QUESTPREPAREBASE_pData + (size_t)(idx) * QUESTPREPAREBASE_nRecordSize))
#define QUESTREWARDBASE_GET(idx) \
    ((const QUESTREWARDBASE_Record *)(QUESTREWARDBASE_pData + (size_t)(idx) * QUESTREWARDBASE_nRecordSize))
#define QUESTGENBASE_GET(idx) \
    ((const QUESTGENBASE_Record *)(QUESTGENBASE_pData + (size_t)(idx) * QUESTGENBASE_nRecordSize))
#define SYMBOLBASE_GET(idx) \
    ((const SYMBOLBASE_Record *)(SYMBOLBASE_pData + (size_t)(idx) * SYMBOLBASE_nRecordSize))
#define TEXTDATABASE_GET(idx) \
    ((const TEXTDATABASE_Record *)(TEXTDATABASE_pData + (size_t)(idx) * TEXTDATABASE_nRecordSize))
#define TIPBASE_GET(idx) \
    ((const TIPBASE_Record *)(TIPBASE_pData + (size_t)(idx) * TIPBASE_nRecordSize))
#define MONSTERDROPBASE_GET(idx) \
    ((const MONSTERDROPBASE_Record *)(MONSTERDROPBASE_pData + (size_t)(idx) * MONSTERDROPBASE_nRecordSize))
#define OPENITEMBOXBASE_GET(idx) \
    ((const OPENITEMBOXBASE_Record *)(OPENITEMBOXBASE_pData + (size_t)(idx) * OPENITEMBOXBASE_nRecordSize))
#define DROPINFOBASE_GET(idx) \
    ((const DROPINFOBASE_Record *)(DROPINFOBASE_pData + (size_t)(idx) * DROPINFOBASE_nRecordSize))
#define DROPDETAILINFOBASE_GET(idx) \
    ((const DROPDETAILINFOBASE_Record *)(DROPDETAILINFOBASE_pData + (size_t)(idx) * DROPDETAILINFOBASE_nRecordSize))
#define DROPEVTBASE_GET(idx) \
    ((const DROPEVTBASE_Record *)(DROPEVTBASE_pData + (size_t)(idx) * DROPEVTBASE_nRecordSize))
#define SOUNDINFOBASE_GET(idx) \
    ((const SOUNDINFOBASE_Record *)(SOUNDINFOBASE_pData + (size_t)(idx) * SOUNDINFOBASE_nRecordSize))
#define HELPTEXTBASE_GET(idx) \
    ((const HELPTEXTBASE_Record *)(HELPTEXTBASE_pData + (size_t)(idx) * HELPTEXTBASE_nRecordSize))
#define MAXLEVELBASE_GET(idx) \
    ((const MAXLEVELBASE_Record *)(MAXLEVELBASE_pData + (size_t)(idx) * MAXLEVELBASE_nRecordSize))
#define INSTALLBASE_GET(idx) \
    ((const INSTALLBASE_Record *)(INSTALLBASE_pData + (size_t)(idx) * INSTALLBASE_nRecordSize))
#define CASHITEMGROUPBASE_GET(idx) \
    ((const CASHITEMGROUPBASE_Record *)(CASHITEMGROUPBASE_pData + (size_t)(idx) * CASHITEMGROUPBASE_nRecordSize))
#define CASHITEMBASE_GET(idx) \
    ((const CASHITEMBASE_Record *)(CASHITEMBASE_pData + (size_t)(idx) * CASHITEMBASE_nRecordSize))
#define ITEMPACKBASE_GET(idx) \
    ((const ITEMPACKBASE_Record *)(ITEMPACKBASE_pData + (size_t)(idx) * ITEMPACKBASE_nRecordSize))
#define PORTALINFOBASE_GET(idx) \
    ((const PORTALINFOBASE_Record *)(PORTALINFOBASE_pData + (size_t)(idx) * PORTALINFOBASE_nRecordSize))
#define ITEMDESCBASE_GET(idx) \
    ((const ITEMDESCBASE_Record *)(ITEMDESCBASE_pData + (size_t)(idx) * ITEMDESCBASE_nRecordSize))
#define COLORRATEBASE_GET(idx) \
    ((const COLORRATEBASE_Record *)(COLORRATEBASE_pData + (size_t)(idx) * COLORRATEBASE_nRecordSize))
#define COLORRATEDATABASE_GET(idx) \
    ((const COLORRATEDATABASE_Record *)(COLORRATEDATABASE_pData + (size_t)(idx) * COLORRATEDATABASE_nRecordSize))
#define MERCENARYINFOBASE_GET(idx) \
    ((const MERCENARYINFOBASE_Record *)(MERCENARYINFOBASE_pData + (size_t)(idx) * MERCENARYINFOBASE_nRecordSize))
#define MERCENARYSKILLBASE_GET(idx) \
    ((const MERCENARYSKILLBASE_Record *)(MERCENARYSKILLBASE_pData + (size_t)(idx) * MERCENARYSKILLBASE_nRecordSize))
#define MERCENARYGROUPSKILLBASE_GET(idx) \
    ((const MERCENARYGROUPSKILLBASE_Record *)(MERCENARYGROUPSKILLBASE_pData + (size_t)(idx) * MERCENARYGROUPSKILLBASE_nRecordSize))
#define CHEATCHARBASE_GET(idx) \
    ((const CHEATCHARBASE_Record *)(CHEATCHARBASE_pData + (size_t)(idx) * CHEATCHARBASE_nRecordSize))
#define CHEATCHARITEMBASE_GET(idx) \
    ((const CHEATCHARITEMBASE_Record *)(CHEATCHARITEMBASE_pData + (size_t)(idx) * CHEATCHARITEMBASE_nRecordSize))
#define SOUNDEFFECTBASE_GET(idx) \
    ((const SOUNDEFFECTBASE_Record *)(SOUNDEFFECTBASE_pData + (size_t)(idx) * SOUNDEFFECTBASE_nRecordSize))
#define SOUNDBGMBASE_GET(idx) \
    ((const SOUNDBGMBASE_Record *)(SOUNDBGMBASE_pData + (size_t)(idx) * SOUNDBGMBASE_nRecordSize))
#define CHARGEDITEMBASE_GET(idx) \
    ((const CHARGEDITEMBASE_Record *)(CHARGEDITEMBASE_pData + (size_t)(idx) * CHARGEDITEMBASE_nRecordSize))
#define CHARGEDITEMPRODUCTBASE_GET(idx) \
    ((const CHARGEDITEMPRODUCTBASE_Record *)(CHARGEDITEMPRODUCTBASE_pData + (size_t)(idx) * CHARGEDITEMPRODUCTBASE_nRecordSize))

#endif /* INOTIA_GAME_DATA_TABLES_H */
