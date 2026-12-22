# game.dat tables

`game.dat` (see `docs/formats.md` §4) holds 100 tables of fixed-size packed little-endian records.
`EXCELDATA_Create` loads table *N* into the globals `<NAME>BASE_pData`, `<NAME>BASE_nRecordCount` (u16) and
`<NAME>BASE_nRecordSize` (u8) by calling `EXCELDATA_CreateGameData(N, &pData, &nRecordCount, &nRecordSize)` for
N = 0..99 in order; `pData` points into the loaded file. The C layouts are in `src/game/data/tables.h`.

How the layouts were recovered: every `MEM_Read*` of `pData + idx*nRecordSize + off` in the Ghidra pseudo-C was
collected per table (offset, width, reading function); widths not read by any code were taken from the data
(e.g. `0xffff` runs, values that resolve to text ids). Every layout was checked against the v1.4.2 data: fields
tile the record exactly, and every field named `*Text` resolves into `memorytext_en`, every `*Expr` into
`memorytext_e` (RPN formulas for `CAL_Calculate`, or file names).

Confidence: **high** = read by named code whose use makes the meaning clear; **medium** = read by code, meaning
inferred; **low** = width/meaning from data only (no reader); **unknown** = `unk_<off>`.

Record counts are from the v1.4.2 data. Text ids: `Text` = `MEMORYTEXT_GetText` (language file), `Expr` =
`MEMORYTEXT_GetText_E` (`memorytext_e.dat`). `nAttrXX` = value for CHAR attribute id 0xXX (the int array at
CHAR +0x24 + 4*id); attribute names where known come from the `ITEMOPTINFOBASE` kind-1 rows (0 Critical Rate,
1 Critical Resistance, 2 Critical Damage Resistance, 11 Magic Damage Resistance, 12 Evasion Rate, 14 Hit rate,
29 MP Regeneration, ...). "No reader found" means the field-access scan found no `MEM_Read*` of it; reads
through computed offsets can still exist.

Totals: 407 fields named, 63 `unk_`; confidence high 352, medium 55, low 53, unknown 10.

Tables no decompiled code reads (only `EXCELDATA_Create` touches their globals): 16 `MANAGEMBASE`, 39 `CHARACTERCOSTUMEPALETTEBASE`, 45 `MONSKILLTYPEBASE`, 82 `MAXLEVELBASE`, 84 `CASHITEMGROUPBASE`, 85 `CASHITEMBASE`, 87 `PORTALINFOBASE`, 94 `CHEATCHARBASE`, 95 `CHEATCHARITEMBASE`.

## Index

| # | global | records | size | content |
|---:|---|---:|---:|---|
| 0 | [`CHARCLASSBASE`](#0-charclassbase) | 6 | 20 | character class (6 player classes) |
| 1 | [`STATUSINFOBASE`](#1-statusinfobase) | 6 | 6 | stat names |
| 2 | [`STATUSASSIGNBASE`](#2-statusassignbase) | 30 | 2 | stat assignment per level |
| 3 | [`STATUSDICEBASE`](#3-statusdicebase) | 30 | 24 | stat dice |
| 4 | [`ATTRINITBASE`](#4-attrinitbase) | 22 | 4 | default attribute values |
| 5 | [`PORTRAITBASE`](#5-portraitbase) | 27 | 10 | portrait |
| 6 | [`PORTRAITCLASSBASE`](#6-portraitclassbase) | 6 | 3 | class portrait |
| 7 | [`CHARACTERSTATEBASE`](#7-characterstatebase) | 20 | 6 | character state (stun, poison, ...) |
| 8 | [`CHARACTERSTATECHANGEBASE`](#8-characterstatechangebase) | 9 | 1 | character state attribute change |
| 9 | [`CONDITIONBASE`](#9-conditionbase) | 38 | 5 | condition |
| 10 | [`EXPRESSBASE`](#10-expressbase) | 36 | 2 | expression |
| 11 | [`CONSTBASE`](#11-constbase) | 14 | 2 | constant |
| 12 | [`STATUSBASE`](#12-statusbase) | 19 | 6 | stat -> attribute contribution |
| 13 | [`ITEMDATABASE`](#13-itemdatabase) | 1018 | 23 | item |
| 14 | [`ITEMCLASSBASE`](#14-itemclassbase) | 36 | 31 | item class |
| 15 | [`ITEMMIXLINKBASE`](#15-itemmixlinkbase) | 52 | 4 | item -> recipe link |
| 16 | [`MANAGEMBASE`](#16-managembase) | 3 | 3 | mana gem (unused by code) |
| 17 | [`ITEMRARITYGRADEBASE`](#17-itemraritygradebase) | 5 | 15 | item rarity grade |
| 18 | [`ITEMGRADEBASE`](#18-itemgradebase) | 15 | 13 | item grade |
| 19 | [`ITEMENCHANTBASE`](#19-itemenchantbase) | 32 | 9 | item enchant |
| 20 | [`ITEMSTATICBASE`](#20-itemstaticbase) | 4 | 4 | item static value |
| 21 | [`ITEMRECOVERBASE`](#21-itemrecoverbase) | 6 | 9 | recovery item |
| 22 | [`ITEMBUFFBASE`](#22-itembuffbase) | 6 | 3 | buff item |
| 23 | [`ITEMOPTINFOBASE`](#23-itemoptinfobase) | 37 | 12 | item option |
| 24 | [`ITEMSTATICOPTBASE`](#24-itemstaticoptbase) | 1409 | 5 | item fixed option |
| 25 | [`DEALINFOBASE`](#25-dealinfobase) | 78 | 8 | store sale |
| 26 | [`RECIPEBASE`](#26-recipebase) | 69 | 12 | mixing recipe |
| 27 | [`MIXTUREBASE`](#27-mixturebase) | 189 | 3 | mixing ingredient |
| 28 | [`ACTDATABASE`](#28-actdatabase) | 192 | 32 | action / skill |
| 29 | [`ACTUNITBASE`](#29-actunitbase) | 267 | 21 | action unit |
| 30 | [`ACTTRANSMITBASE`](#30-acttransmitbase) | 30 | 10 | projectile (act transmit) |
| 31 | [`BUFFDATABASE`](#31-buffdatabase) | 93 | 12 | buff |
| 32 | [`BUFFUNITBASE`](#32-buffunitbase) | 178 | 6 | buff unit |
| 33 | [`ACTTRANSMIT_ADDBASE`](#33-acttransmitaddbase) | 9 | 14 | projectile add-on |
| 34 | [`SKILLDESCBASE`](#34-skilldescbase) | 114 | 24 | skill description |
| 35 | [`SKILLTRAINPOINTBASE`](#35-skilltrainpointbase) | 32 | 4 | skill train points |
| 36 | [`SKILLTRAINBASE`](#36-skilltrainbase) | 93 | 11 | skill train |
| 37 | [`CHARACTERCOSTUMEGROUPBASE`](#37-charactercostumegroupbase) | 16 | 6 | costume group (per costume part) |
| 38 | [`CHARACTERCOSTUMEBASE`](#38-charactercostumebase) | 76 | 21 | character costume |
| 39 | [`CHARACTERCOSTUMEPALETTEBASE`](#39-charactercostumepalettebase) | 139 | 2 | character costume palette (unused by code) |
| 40 | [`IMAGEFILEBASE`](#40-imagefilebase) | 15 | 3 | SNA image file |
| 41 | [`ANIMATIONAREABASE`](#41-animationareabase) | 75 | 8 | animation area |
| 42 | [`ANIMATIONTYPEBASE`](#42-animationtypebase) | 56 | 9 | animation type |
| 43 | [`ANIMATIONDEFINEBASE`](#43-animationdefinebase) | 334 | 25 | animation define |
| 44 | [`MONSTERCOSTUMEBASE`](#44-monstercostumebase) | 38 | 6 | monster costume |
| 45 | [`MONSKILLTYPEBASE`](#45-monskilltypebase) | 1 | 4 | monster skill type (unused by code) |
| 46 | [`MONSKILLBASE`](#46-monskillbase) | 126 | 5 | monster skill |
| 47 | [`MONDATABASE`](#47-mondatabase) | 553 | 39 | monster |
| 48 | [`MONAIINFOBASE`](#48-monaiinfobase) | 13 | 2 | monster AI info |
| 49 | [`QUESTDROPBASE`](#49-questdropbase) | 139 | 5 | quest drop |
| 50 | [`NPCFUNCBASE`](#50-npcfuncbase) | 51 | 5 | NPC function |
| 51 | [`NPCINFOBASE`](#51-npcinfobase) | 656 | 10 | NPC info |
| 52 | [`NPCFUNCLINKBASE`](#52-npcfunclinkbase) | 49 | 3 | NPC function link |
| 53 | [`NPCDESCBASE`](#53-npcdescbase) | 43 | 4 | NPC description |
| 54 | [`NPCABILITYBASE`](#54-npcabilitybase) | 154 | 6 | NPC ability |
| 55 | [`NPCCOSTUMEBASE`](#55-npccostumebase) | 13 | 1 | NPC costume |
| 56 | [`MAPFEATUREINFOBASE`](#56-mapfeatureinfobase) | 166 | 6 | map feature info |
| 57 | [`MAPCOLORBASE`](#57-mapcolorbase) | 11 | 34 | map palette set |
| 58 | [`MAPINFOBASE`](#58-mapinfobase) | 416 | 11 | map info |
| 59 | [`EVTINFOBASE`](#59-evtinfobase) | 608 | 8 | event |
| 60 | [`EVTCONDBASE`](#60-evtcondbase) | 873 | 7 | event condition |
| 61 | [`EVTCMDBASE`](#61-evtcmdbase) | 78 | 1 | event command info |
| 62 | [`EFFECTINFOBASE`](#62-effectinfobase) | 659 | 7 | effect |
| 63 | [`CHOICEBASE`](#63-choicebase) | 37 | 14 | choice dialog |
| 64 | [`QUESTGROUPBASE`](#64-questgroupbase) | 260 | 3 | quest group |
| 65 | [`QUESTINFOBASE`](#65-questinfobase) | 507 | 32 | quest |
| 66 | [`QUESTLINKBASE`](#66-questlinkbase) | 100 | 5 | quest prerequisite |
| 67 | [`QUESTCOMPLETEBASE`](#67-questcompletebase) | 513 | 4 | quest completion objective |
| 68 | [`QUESTOBJECTCHANGEBASE`](#68-questobjectchangebase) | 35 | 11 | quest object change |
| 69 | [`QUESTPREPAREBASE`](#69-questpreparebase) | 10 | 4 | quest prepare item |
| 70 | [`QUESTREWARDBASE`](#70-questrewardbase) | 394 | 5 | quest reward |
| 71 | [`QUESTGENBASE`](#71-questgenbase) | 263 | 10 | quest monster/item generator |
| 72 | [`SYMBOLBASE`](#72-symbolbase) | 172 | 2 | UI symbol text |
| 73 | [`TEXTDATABASE`](#73-textdatabase) | 190 | 2 | message text |
| 74 | [`TIPBASE`](#74-tipbase) | 27 | 2 | loading tip |
| 75 | [`MONSTERDROPBASE`](#75-monsterdropbase) | 160 | 6 | fixed monster drop |
| 76 | [`OPENITEMBOXBASE`](#76-openitemboxbase) | 86 | 6 | item box content |
| 77 | [`DROPINFOBASE`](#77-dropinfobase) | 10 | 29 | drop info |
| 78 | [`DROPDETAILINFOBASE`](#78-dropdetailinfobase) | 158 | 8 | drop detail |
| 79 | [`DROPEVTBASE`](#79-dropevtbase) | 20 | 10 | spring / event drop |
| 80 | [`SOUNDINFOBASE`](#80-soundinfobase) | 99 | 5 | event sound |
| 81 | [`HELPTEXTBASE`](#81-helptextbase) | 20 | 5 | help text |
| 82 | [`MAXLEVELBASE`](#82-maxlevelbase) | 48 | 4 | max level (unused by code) |
| 83 | [`INSTALLBASE`](#83-installbase) | 17 | 7 | install file list |
| 84 | [`CASHITEMGROUPBASE`](#84-cashitemgroupbase) | 7 | 3 | cash item group (unused by code) |
| 85 | [`CASHITEMBASE`](#85-cashitembase) | 44 | 8 | cash item (unused by code) |
| 86 | [`ITEMPACKBASE`](#86-itempackbase) | 179 | 5 | item pack |
| 87 | [`PORTALINFOBASE`](#87-portalinfobase) | 1 | 5 | portal info (unused by code) |
| 88 | [`ITEMDESCBASE`](#88-itemdescbase) | 152 | 4 | item description |
| 89 | [`COLORRATEBASE`](#89-colorratebase) | 11 | 2 | color rate |
| 90 | [`COLORRATEDATABASE`](#90-colorratedatabase) | 66 | 3 | color rate frame |
| 91 | [`MERCENARYINFOBASE`](#91-mercenaryinfobase) | 47 | 8 | mercenary |
| 92 | [`MERCENARYSKILLBASE`](#92-mercenaryskillbase) | 460 | 4 | mercenary skill |
| 93 | [`MERCENARYGROUPSKILLBASE`](#93-mercenarygroupskillbase) | 24 | 3 | mercenary group skill |
| 94 | [`CHEATCHARBASE`](#94-cheatcharbase) | 30 | 7 | cheat character (unused by code) |
| 95 | [`CHEATCHARITEMBASE`](#95-cheatcharitembase) | 240 | 5 | cheat character item (unused by code) |
| 96 | [`SOUNDEFFECTBASE`](#96-soundeffectbase) | 170 | 2 | sound effect |
| 97 | [`SOUNDBGMBASE`](#97-soundbgmbase) | 14 | 2 | background music |
| 98 | [`CHARGEDITEMBASE`](#98-chargeditembase) | 225 | 6 | charged (in-app) item |
| 99 | [`CHARGEDITEMPRODUCTBASE`](#99-chargeditemproductbase) | 12 | 5 | charged item product |

## 0 CHARCLASSBASE

Character class (6 player classes). 6 records × 20 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | class name (CHAR_ProcessSkillBook, SelectCharacter_DrawCharClass) |
| 2 | u16 | `nDescText` | high | class description (UIMainMenu_SetClassDesc) |
| 4 | u8[5] | `nStatBase` | high | starting value of stats 0..4 (CHARSYSTEM_Produce, MAINMENU_CreateSelectCharList: CHAR_SetStatBase(c,i,v)) |
| 9 | u8 | `unk_9` | unknown | always 0 |
| 10 | u8 | `nStatusAssignStart` | high | first STATUSASSIGNBASE row used per level-up (CHAR_InitializeFromLevel) |
| 11 | u8 | `nStatusAssignCount` | high | number of STATUSASSIGNBASE rows (CHAR_InitializeFromLevel) |
| 12 | s16 | `nStartItem1` | high | ITEMDATABASE id created at character creation, -1 none (CHARSYSTEM_Produce) |
| 14 | s16 | `nStartItem2` | high | second starting item, -1 none (CHARSYSTEM_Produce) |
| 16 | s16 | `nStartAct` | high | ACTDATABASE id learned at creation, -1 none (CHAR_LearnAction in CHARSYSTEM_Produce) |
| 18 | u16 | `nNpcInfoID` | medium | NPCINFOBASE id produced for the class-select preview (MAINMENU_CreateSelectCharList: CHARSYSTEM_Produce(2,id)) |

## 1 STATUSINFOBASE

Stat names. 6 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nShortText` | medium | short stat name (UIMainMenu_DrawAbility) |
| 2 | u16 | `nNameText` | high | stat name (Scene_Draw_POPUP_SC_CHARACTER_INFO, UIRollDice_Draw) |
| 4 | u16 | `nDescText` | low | stat description text (no reader found in the decompiled code; resolves to descriptions) |

## 2 STATUSASSIGNBASE

Stat assignment per level. 30 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nStat` | high | stat index (word index into the char stat-bonus array; CHAR_InitializeFromLevel) |
| 1 | u8 | `nPattern` | high | row of the 5-step increment table DAT_000b3936 (CHAR_InitializeFromLevel) |

## 3 STATUSDICEBASE

Stat dice. 30 records × 24 bytes. Rows are grouped 6 per stat-roll mode (STATUSDICE_Roll uses 5 rows from DAT_000b3d54[mode]).

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u32[6] | `nDice` | high | per-class dice value; STATUSDICE_Roll picks the u32 at byte offset {0,4,16,12,8,20}[class]; value%100 = dice count, value/100%100 = bonus |

## 4 ATTRINITBASE

Default attribute values. 22 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nAttr` | high | attribute index (CHARSYSTEM_GetDefaultAttributeValue) |
| 1 | u8 | `nCharTypeMask` | high | bit per character type (param_1) the row applies to |
| 2 | s16 | `nValue` | high | default value |

## 5 PORTRAITBASE

Portrait. 27 records × 10 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nCharType` | high | character type matched against CHAR +9 (1 = monster, 2 = NPC) (UIPortrait_GetPortChar) |
| 1 | u16 | `nCharID` | high | NPCINFO/MONDATA id matched against CHAR +10 (CHARSYSTEM_FindPortrait) |
| 3 | s8 | `nDialogFace` | medium | read by EVTSYSTEM_DrawDialog |
| 4 | u8[3] | `unk_4` | low | same value as +3 in all rows |
| 7 | u8 | `nImageSmall` | high | portrait image id for draw mode 0 (UIPortrait_GetPortChar, UIPortrait_DrawPort1) |
| 8 | u8 | `nImageMedium` | high | portrait image id for mode 1 (UIPortrait_DrawPort2/3, PartyButton, PlayUI) |
| 9 | u8 | `nImageLarge` | high | portrait image id for mode 3 (UIPortrait_DrawPortChar: IMGSYS_GetLoc(0x58,id)) |

## 6 PORTRAITCLASSBASE

Class portrait. 6 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nClass` | high | class index matched (UIPortrait_GetPortClass) |
| 1 | u8 | `nImageMode1` | high | image id for mode 1 (UIPortrait_GetPortClass, DrawPortPartyButton) |
| 2 | u8 | `nImageMode3` | high | image id for mode 3 (UIPortrait_DrawPortClass) |

## 7 CHARACTERSTATEBASE

Character state (stun, poison, ...). 20 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `nEffectID` | high | EFFECTINFOBASE id drawn on the character, -1 none (CHAR_Draw) |
| 2 | u8 | `nChangeCount` | high | number of CHARACTERSTATECHANGEBASE rows (CHAR_ResetAttributeFromCharState) |
| 3 | u8 | `nChangeStart` | high | first CHARACTERSTATECHANGEBASE row |
| 4 | u8 | `nFlags` | high | bit0: checked by CHAR_SetCharState; bit1: removable debuff (CHAR_RemoveDebuff) |
| 5 | u8 | `unk_5` | unknown | no reader found |

## 8 CHARACTERSTATECHANGEBASE

Character state attribute change. 9 records × 1 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nAttr` | high | attribute index re-evaluated when the state changes (CHAR_ResetAttributeFromCharState) |

## 9 CONDITIONBASE

Condition. 38 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nType` | high | condition type switch (CHAR_CheckCondition) |
| 1 | u32 | `nValue` | high | type-dependent value/bitmask (CHAR_CheckCondition) |

## 10 EXPRESSBASE

Expression. 36 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nExpr` | high | formula (memorytext_e) for CAL_Calculate; row index is a fixed formula slot (CHAR_GetNextExperience, CHAR_Act_DD, ...) |

## 11 CONSTBASE

Constant. 14 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `nValue` | high | game constant; row index is the constant id (CHAR_AddExperience row 0 = level cap, ITEM_GetEquipLevel row 13, ...) |

## 12 STATUSBASE

Stat -> attribute contribution. 19 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nStat` | high | bits0-6: stat index; bit7: applied at level init (CHAR_UpdateAttrFromStat, CHAR_InitializeFromLevel) |
| 1 | u8 | `nAttr` | high | attribute index updated (CHAR_UpdateAttrFromStat) |
| 2 | u8 | `nCalcOp` | high | UTIL_Calculate operator |
| 3 | u16 | `nExpr` | high | formula (memorytext_e) evaluated with the stat value |
| 5 | u8 | `nCondition` | high | CONDITIONBASE id (CHAR_CheckCondition) |

## 13 ITEMDATABASE

Item. 1018 records × 23 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | item name (ITEM_GetName) |
| 2 | u8 | `nItemClass` | high | ITEMCLASSBASE id (ITEM_GetDamage, CHAR_CanEquipItem, ...) |
| 3 | s8 | `nLevel` | high | item level, -1 none; input to damage/defense formulas (ITEM_GetDamage, ITEMSYSTEM_GetEquipLevel) |
| 4 | s8 | `nLevelMax` | medium | upper bound of a random level range with +3 (MATH_GetRandom in ITEMSYSTEM_EnchantItem/MakeJewel), -1 none |
| 5 | s8 | `nDropLevel` | medium | minimum level for drop/sale selection (ITEMSYSTEM_MakeItem, ITEMSYSTEM_MakeMisc) |
| 6 | u8 | `nFlags` | high | bit0: stackable (count kept in bits 25-31); bit3: cannot be sold (ITEMDATABASE_IsNoSell) |
| 7 | u8 | `nClassMask` | medium | bit per character class that may use the item (CHAR_CanEquipItem, ITEMSYSTEM_MakeUnique) |
| 8 | u16 | `nIcon` | high | icon sprite in SNA pack 1 (ITEMDATA_Draw: SNASYS_GetSprite(1,id), ITEM_DrawByIDPorting) |
| 10 | u16 | `nDropSprite` | high | sprite id when lying on the map (ITEM_DrawDropped, EFFECTSYSTEM_AddDropItem) |
| 12 | u32 | `nPrice` | high | base price (ITEM_GetPrice) |
| 16 | s8 | `nCostumePiece` | high | costume piece index when equipped (CHAR_CalculateCostumePieceIndex, parts other than 11) |
| 17 | s8 | `nCostumePiece2` | high | costume piece index for costume part 11 (CHAR_CalculateCostumePieceIndex) |
| 18 | s8 | `nGrade` | high | fixed ITEMGRADEBASE id, -1 random (ITEMSYSTEM_ApplyGrade, ITEMSYSTEM_IsFixedRarityGrade) |
| 19 | s16 | `nCostumePalette` | high | palette id for the costume piece, -1 none (CHAR_CalculateCostumePieceIndex) |
| 21 | s16 | `nIconPalette` | high | palette id for the icon sprite, -1 none (ITEMDATA_Draw: SNASYS_GetPalette(1,id)) |

## 14 ITEMCLASSBASE

Item class. 36 records × 31 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | class name (ITEM_GetName, UIStore_Draw) |
| 2 | u8 | `nFlags` | high | bit0: has durability/enchant; bit1: weapon (has damage); bit2: armour (has defense); bit6: extra attr (CHAR_UpdateAttrFromEquip, ITEM_GetDamage) |
| 3 | u8 | `nStoreCategory` | medium | store tab filter (UIStore_CreateItemClassArray) |
| 4 | u8 | `nEquipSlot` | high | equipment slot (CHAR_FindEquipSlot, CHAR_EquipItemFromInvenToSlot) |
| 5 | u8 | `nClassMask` | high | bit per character class allowed to equip (CHAR_CanEquipItem: mask >> class & 1) |
| 6 | u16 | `nIconImage` | high | icon image id (ITEM_GetIconImage) |
| 8 | u8 | `unk_8` | unknown | 0xff mostly; no reader found |
| 9 | u16 | `nDamageExpr` | high | damage formula (memorytext_e) (ITEM_GetDamage, ITEM_GetBuyPrice) |
| 11 | u8 | `nMagicRateMin` | high | weapons: lowest magic damage rate, percent of the damage (ITEMSYSTEM_CreateItem: mean of two MATH_GetRandom(+11,+12) into ITEM +0x18, read by ITEM_GetMagicDamage) |
| 12 | u8 | `nMagicRateMax` | high | highest |
| 13 | u8 | `nAttackFrame` | high | attack animation frame (ITEM_GetAttackFrame) |
| 14 | s16 | `nHitRate` | medium | added to attribute 14 (Hit rate, CHAR +0x5c) (CHAR_UpdateAttrFromEquip) |
| 16 | s16 | `nCriticalRate` | medium | added to attribute 0 (Critical Rate, CHAR +0x24) (CHAR_UpdateAttrFromEquip, UIDesc_IsItemClassOption) |
| 18 | s16 | `nHitSound` | high | sound id played on hit/equip (SOUNDSYSTEM_Play in UIEquip_*) |
| 20 | s16 | `nAttr34` | medium | added to attribute 52 (CHAR +0xf4) (CHAR_UpdateAttrFromEquip, UIDesc_IsItemClassOption) |
| 22 | u16 | `nDefenseExpr` | high | defense formula (memorytext_e) (ITEM_GetDefense, ITEM_GetBuyPrice) |
| 24 | s16 | `nAttr09` | medium | added to attribute 9 (CHAR +0x48) (CHAR_UpdateAttrFromEquip) |
| 26 | s16 | `nAttr1FRate` | medium | attribute 31 (CHAR +0xa0) = (v+1000)*base/1000 (CHAR_UpdateAttrFromEquip) |
| 28 | u8 | `nMPRegen` | medium | added to attribute 29 (MP Regeneration, CHAR +0x98) (CHAR_UpdateAttrFromEquip) |
| 29 | s16 | `nDefaultAct` | medium | ACTDATABASE id of the default attack, -1 none (CHAR_MakeDefaultAttack) |

## 15 ITEMMIXLINKBASE

Item -> recipe link. 52 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSYSTEM_DecideRecipeID) |
| 2 | u16 | `nRecipeID` | high | RECIPEBASE id returned |

## 16 MANAGEMBASE

Mana gem (unused by code). 3 records × 3 bytes. No code reads MANAGEMBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `unk_0` | low | 1, 110, 400: looks like a threshold/amount |
| 2 | u8 | `unk_2` | low | 6, 7, 9 |

## 17 ITEMRARITYGRADEBASE

Item rarity grade. 5 records × 15 bytes. Row index = rarity (ITEMGRADEBASE +4).

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nSocketCount` | high | sockets (ITEMSYSTEM_ApplySocket) |
| 1 | u8 | `nSocketCountMix` | high | sockets for mixed items (ITEMSYSTEM_ApplySocketForMixure) |
| 2 | u8 | `nOptionCount` | high | random options (ITEMSYSTEM_MakeOption) |
| 3 | u16 | `nWeight3` | high | random weight (ITEMSYSTEM_GenerateGrade, kinds 1, 2, 3, 5) |
| 5 | u16 | `unk_5` | low | weight-like value, no reader found |
| 7 | u16 | `nWeight7` | high | random weight summed by ITEMSYSTEM_GenerateGrade |
| 9 | u16 | `nWeight9` | high | random weight (ITEMSYSTEM_GenerateGrade) |
| 11 | u16 | `nWeight11` | high | random weight (ITEMSYSTEM_GenerateGrade) |
| 13 | u16 | `nBoxWeight` | high | random weight for item boxes (ITEMSYSTEM_OpenItemBox) |

## 18 ITEMGRADEBASE

Item grade. 15 records × 13 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | low | text id (consecutive with +2) |
| 2 | u16 | `nPrefixText` | high | grade name prefix (ITEM_GetName) |
| 4 | s8 | `nRarity` | high | ITEMRARITYGRADEBASE row (ITEMSYSTEM_GetRarity, ITEMSYSTEM_GetColorAsGrade) |
| 5 | s8 | `nLevelBonus` | high | added to item level in damage/defense (ITEM_GetDamage, ITEM_GetDefense) |
| 6 | s8 | `nPercentBonus` | high | percent bonus on damage/defense (ITEM_GetDamage, ITEM_GetDefense) |
| 7 | u16 | `nWeight7` | high | random weight (ITEMSYSTEM_GenerateGrade) |
| 9 | u16 | `nWeight9` | high | random weight (ITEMSYSTEM_GenerateGrade) |
| 11 | u16 | `nWeight11` | high | random weight (ITEMSYSTEM_GenerateGrade) |

## 19 ITEMENCHANTBASE

Item enchant. 32 records × 9 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `nItemID` | high | enchant material item matched (ITEMSYSTEM_EnchantItem) |
| 2 | u32 | `nItemClassMask` | medium | bitmask over item classes the row applies to (ITEMSYSTEM_EnchantItem) |
| 6 | u8 | `nValue` | high | value multiplier per level (ITEMSYSTEM_ApplyEnchantValue) |
| 7 | u8 | `nOverLevel` | high | from this level on `nValueOver` counts too (ITEMSYSTEM_ApplyEnchantValue) |
| 8 | u8 | `nValueOver` | high | multiplier above the cap (ITEMSYSTEM_ApplyEnchantValue) |

## 20 ITEMSTATICBASE

Item static value. 4 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSTATICBASE_FindValue, ITEMSYSTEM_CreateItem) |
| 2 | u16 | `nValue` | high | value stored in item bits 0-24 at creation |

## 21 ITEMRECOVERBASE

Recovery item. 6 records × 9 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSYSTEM_FindInRecover) |
| 2 | u8 | `nType` | high | recovery type switch (CHAR_UseItemEx) |
| 3 | s16 | `nEffectID` | medium | effect shown on use (CHAR_UseItemEx) |
| 5 | u16 | `nExpr` | high | amount formula (memorytext_e) (CHAR_UseItemEx) |
| 7 | u16 | `nExpr2` | high | second amount formula (memorytext_e) (CHAR_UseItemEx) |

## 22 ITEMBUFFBASE

Buff item. 6 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSYSTEM_FindInBuff) |
| 2 | u8 | `nBuffID` | high | BUFFDATABASE id created on use (CHAR_CreateBuff in CHAR_UseItemEx) |

## 23 ITEMOPTINFOBASE

Item option. 37 records × 12 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | option name (UIDesc_AddOption) |
| 2 | s8 | `nKind` | high | 0: flag option (bit +3 of CHAR +0x270); 1: attribute bonus (attr = +3); 2: skill (SKILLBOOK_GetSkillID) |
| 3 | s8 | `nAttr` | high | attribute index / flag bit (CHAR_UpdateAttrFromEquipOpt, CHAR_InitializeFromEquip) |
| 4 | u16 | `nValueExpr` | high | value formula (memorytext_e) (ITEMSYSTEM_GetOptionValue) |
| 6 | u8 | `nMinLevel` | medium | read by ITEMSYSTEM_MakeJewel/MakeOptionEx |
| 7 | u8 | `nFlags` | high | bit0: shown per mille (UIDesc_AddOption); bit1: never rolled (ITEMSYSTEM_MakeOptionEx, MakeJewel) |
| 8 | u32 | `nItemClassMask` | high | bit per item class the option may roll on (ITEMSYSTEM_MakeOptionEx) |

## 24 ITEMSTATICOPTBASE

Item fixed option. 1409 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSYSTEM_CreateItem) |
| 2 | s8 | `nOptionID` | high | ITEMOPTINFOBASE id |
| 3 | s8 | `nValue1` | medium | option parameter (ITEMSYSTEM_CreateItem) |
| 4 | s8 | `nValue2` | medium | option parameter (ITEMSYSTEM_CreateItem) |

## 25 DEALINFOBASE

Store sale. 78 records × 8 bytes. Row index = NPC store id.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nDropInfoStart` | medium | read first by DEALSYSTEM_MakeSale; selects the sale list source |
| 2 | u8 | `unk_2` | low | no reader found (3 in sample rows) |
| 3 | u8 | `nKind` | high | sale kind switch (DEALSYSTEM_MakeSale) |
| 4 | u16 | `nValue4` | high | read by DEALSYSTEM_MakeSale |
| 6 | u16 | `nValue6` | high | read by DEALSYSTEM_MakeSale |

## 26 RECIPEBASE

Mixing recipe. 69 records × 12 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | recipe name (CHAR_ProcessRecipe, UIMix_ButtonRecipeDraw) |
| 2 | u16 | `nResultItem` | high | resulting ITEMDATABASE id (MIXSYSTEM_MakeItem) |
| 4 | u16 | `nStuffStart` | high | first MIXTUREBASE row (MIXSYSTEM_GetStuffItem) |
| 6 | u8 | `nStuffCount` | high | number of MIXTUREBASE rows |
| 7 | u8 | `unk_7` | low | 1 in most rows |
| 8 | u16 | `nCostExpr` | high | cost formula (memorytext_e) (MIXSYSTEM_GetCost) |
| 10 | u8 | `nCategory` | medium | recipe list grouping (MIXSYSTEM_MakeRecipeList) |
| 11 | u8 | `nFlags` | high | bit0: needs equipment input (MIXSYSTEM_IsNeedEuip); upper bits: recipe book (MIXSYSTEM_AddRecipeBook) |

## 27 MIXTUREBASE

Mixing ingredient. 189 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | ingredient item (MIXSYSTEM_GetStuffItem) |
| 2 | u8 | `nCount` | high | amount (MIXSYSTEM_GetStuffCount) |

## 28 ACTDATABASE

Action / skill. 192 records × 32 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | skill name (UIDesc_MakeSkill, CHAR_ProcessSkillBook) |
| 2 | u8 | `nType` | high | action type switch (CHAR_ProcessAction, CHAR_SetAction) |
| 3 | u8 | `nAIKind` | high | when a party member uses it: 0 never, 1 attack, 2 buff, 3/5 heal, 4 while a friend fights (CHAR_ProcessNormalAIOnCombat) |
| 4 | u8 | `nTarget` | medium | target kind (CHAR_ProcessAI, CHAR_SetNextAction) |
| 5 | u8 | `nRange` | medium | range / area kind (CHAR_GetActDistance, CHAR_FindBestTargetByAct) |
| 6 | u8 | `nCondition` | high | CONDITIONBASE id (CHAR_GetActionState, CHAR_UpdateAttrFromActID) |
| 7 | u8 | `nProcess` | high | 0 does nothing, 1 works at once, 2 by projectiles (CHAR_ProcessAction) |
| 8 | s8 | `nActTransmit` | high | ACTTRANSMITBASE id, -1 none (ACTTRANSSYSTEM_Make) |
| 9 | u8 | `nActTransmitCount` | high | projectiles emitted (ACTTRANSSYSTEM_Make loop) |
| 10 | u8 | `nIcon` | high | skill icon index (UISkill_SkillDrawIcon, UIShortcutMenu_Draw) |
| 11 | u8 | `nFlags` | high | bit4: screen shake (MAP_SetShake); other bits read by CHAR_Act_* |
| 12 | u8 | `nVibration` | high | vibration strength, 0 none (CHAR_ProcessAction) |
| 13 | u16 | `nManaExpr` | high | mana cost formula (memorytext_e) (ACT_GetMana) |
| 15 | u16 | `nCoolTime` | high | cool time (CHAR_GetActionCoolTime, CHAR_SetActionNextTime) |
| 17 | u16 | `nActUnitStart` | high | first ACTUNITBASE row (ACTSYSTEM_FindBuffID) |
| 19 | u8 | `nActUnitCount` | high | number of ACTUNITBASE rows |
| 20 | u8[3] | `unk_20` | unknown | no reader found |
| 23 | s8 | `nLevelStep` | high | SKILLTRAINBASE id, -1 none (ACTSYSTEM_GetSkillParam); the name is wrong |
| 24 | s16 | `nEffect1` | high | EFFECTINFOBASE id on the caster, -1 none (CHAR_AddActEffect in CHAR_ProcessAction) |
| 26 | s16 | `nEffect2` | high | second EFFECTINFOBASE id, -1 none |
| 28 | s8 | `nSound` | medium | sound id, -1 none (CHAR_ProcessAction) |
| 29 | s16 | `nSkillTrain` | high | SKILLTRAINBASE id, -1 none (CHAR_GetActMaxLevel, CHAR_GetActGrade) |
| 31 | s8 | `nMercenaryGroupSkill` | high | mercenary group skill index, -1 none (MERCENARYGROUPSKILLSYSTEM_*) |

## 29 ACTUNITBASE

Action unit. 267 records × 21 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nType` | high | ACTUNIT_* of char/act.h: damage, buff, state, heal, ... (CHAR_ProcessActUnit) |
| 1 | u8 | `nTarget` | high | whom it works on, ACT_TARGET_* (CHAR_ProcessActionDirect: CHAR_MakeTargetList) |
| 2 | u8 | `nRange` | high | how far around, map cells (CHAR_ProcessActionDirect) |
| 3 | u8 | `nCondition` | high | CONDITIONBASE id (CHAR_UpdateAttrFromActID) |
| 4 | s16 | `nBuffID` | high | BUFFDATABASE id when nType == 2 (ACTSYSTEM_FindBuffID); attribute when 4, stat when 14 |
| 6 | s8 | `nCalcOp` | high | UTIL_Calculate operator (CHAR_UpdateAttrFromActID) |
| 7 | u16 | `nExpr1` | high | memorytext_e formula: operand of nCalcOp, buff level, ... (CHAR_ProcessActionDirect) |
| 9 | u16 | `nExpr2` | high | memorytext_e formula: added damage, chance of a buff, ... |
| 11 | u8[5] | `nStatRate` | high | tenths of STR, DEX, VIT, INT, MEN added to the damage (CHAR_ProcessActionDirect) |
| 16 | s16 | `nEffect1` | high | EFFECTINFOBASE id on whom it works, -1 none (CHAR_ProcessActionDirect) |
| 18 | s16 | `nEffect2` | high | a second one |
| 20 | s8 | `nSound` | high | sound when it works, -1 none |

## 30 ACTTRANSMITBASE

Projectile (act transmit). 30 records × 10 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nMoveType` | high | movement type switch (ACTTRANSSYSTEM_Make) |
| 1 | u8 | `nFlags` | high | 1: nEffectID is a sprite of pack 7, 2: turned to the destination, 4: screen filter (ACTTRANSSYSTEM_Draw) |
| 2 | s16 | `nEffectID` | high | EFFECTINFOBASE id drawn (ACTTRANSSYSTEM_Make) |
| 4 | u8 | `nSpeed` | medium | frame at which it acts, not a speed (ACTTRANS_ProcessEffect) |
| 5 | s16 | `nHitEffect` | medium | effect on hit, -1 none (ACTTRANS_ProcessAction) |
| 7 | u8 | `unk_7` | low | 0..11 |
| 8 | s8 | `nAddID` | high | ACTTRANSMIT_ADDBASE id, -1 none (ACTTRANS_ProcessTrace) |
| 9 | s8 | `nCountMode` | high | copies, each with the next ADD row; below 2: one (ACTTRANSSYSTEM_Make) |

## 31 BUFFDATABASE

Buff. 93 records × 12 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nType` | high | buff type; switch in CHAR_ApplyDot, flags in CHAR_Process |
| 1 | u8 | `nTick` | medium | read by CHAR_InitializeFromBuff, CHAR_Process |
| 2 | u16 | `nDurationExpr` | high | duration formula (memorytext_e) (CHAR_CreateBuff) |
| 4 | u8 | `nBuffUnitStart` | high | first BUFFUNITBASE row (CHAR_InitializeFromBuff) |
| 5 | u8 | `nBuffUnitCount` | high | number of BUFFUNITBASE rows |
| 6 | s16 | `nEffectID` | high | EFFECTINFOBASE id drawn on the character, -1 none (CHAR_CreateBuff, CHAR_Draw) |
| 8 | s16 | `nEffectID2` | high | second effect, -1 none (CHAR_Draw) |
| 10 | s16 | `nIcon` | high | buff icon (UIPlayPorting_DrawBuffInfo) |

## 32 BUFFUNITBASE

Buff unit. 178 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nType` | high | 0: attribute change; 1: status detail (CHAR_CalculateStatusFromBuffDetail) |
| 1 | s16 | `nAttr` | high | attribute index (CHAR_InitializeFromBuff, CHAR_InitializeColorRateByBuffID) |
| 3 | s8 | `nCalcOp` | high | UTIL_Calculate operator / BUFFUNIT_GetValue mode (CHAR_ApplyDot) |
| 4 | u16 | `nValueExpr` | high | value formula (memorytext_e) (BUFFUNIT_GetValue) |

## 33 ACTTRANSMIT_ADDBASE

Projectile add-on. 9 records × 14 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `unk_0` | low | small id |
| 2 | s16 | `nOffsetX` | high | x offset added to the projectile position (ACTTRANSSYSTEM_Make) |
| 4 | s16 | `nOffsetY` | high | y offset (ACTTRANSSYSTEM_Make) |
| 6 | u8 | `nMode` | high | placement mode switch (ACTTRANSSYSTEM_Make) |
| 7 | s16 | `nOffsetX2` | high | added to +0x522 (ACTTRANSSYSTEM_Make) |
| 9 | s16 | `nOffsetY2` | high | added to +0x524 (ACTTRANSSYSTEM_Make) |
| 11 | u8 | `nTraceSpeed` | medium | read by ACTTRANS_ProcessPosition, ACTTRANS_ProcessTrace |
| 12 | s8 | `nCount` | medium | read by ACTTRANSSYSTEM_Make |
| 13 | s8 | `nRadiateCount` | medium | MATH_GetRandom(0,n-1) in ACTTRANSSYSTEM_MakeRadiate |

## 34 SKILLDESCBASE

Skill description. 114 records × 24 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nActID` | high | ACTDATABASE id matched (ACTSYSTEM_FindDescID) |
| 2 | u16 | `nDescText` | high | description (UIDesc_MakeSkill) |
| 4 | u8 | `nFlags4` | high | bit0 passed to UIDesc_MakeSkillAbility |
| 5 | u8 | `nFlags5` | high | bit0 passed to UIDesc_MakeSkillAbility |
| 6 | u16[3] | `nValueExpr` | high | ability value formulas (memorytext_e) (UIDesc_GetSkillAbilityHeight) |
| 12 | u16[6] | `nAbilityText` | high | ability label texts (UISkill_DrawDescAbility) |

## 35 SKILLTRAINPOINTBASE

Skill train points. 32 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nNeedPoint` | high | points needed (UISkill_ButtonLearnOK) |
| 1 | u8 | `nTotalPoint` | high | accumulated points (UISkill_GetLearnedPoint) |
| 2 | u8 | `nNeedLevel` | high | level requirement (MERCENARYSYSTEM_CheckLevelForNextSkillLevel) |
| 3 | u8 | `unk_3` | medium | read by ACTSYSTEM_GetSkillParam |

## 36 SKILLTRAINBASE

Skill train. 93 records × 11 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nClass` | high | character class (ACTSYSTEM_FindTrainID) |
| 1 | u16 | `nActID` | high | ACTDATABASE id (CHAR_ProcessSkillBook, CHARSYSTEM_Produce) |
| 3 | u8 | `unk_3` | medium | read by UISkill_MakeSkillInfo |
| 4 | u8 | `unk_4` | low | no reader found |
| 5 | u8 | `nNeedLevel` | high | base level requirement (CHAR_GetNeededLevelForSkill) |
| 6 | u8 | `nInitLevel` | medium | initial/limit level (CHAR_ProcessSkillBook, MERCENARYSYSTEM_MakeMercenary) |
| 7 | u8 | `nMaxLevel` | high | max skill level (CHAR_SetActMaxLevel in CHARSYSTEM_Produce) |
| 8 | u8 | `nLevelStep` | high | level step per skill level (CHAR_GetNeededLevelForSkill) |
| 9 | u8 | `nSlot` | high | skill slot in the character skill array (+0x2b2) (CHAR_GetActMaxLevel) |
| 10 | u8 | `nTrainPointStart` | high | first SKILLTRAINPOINTBASE row (UISkill_GetLearnedPoint) |

## 37 CHARACTERCOSTUMEGROUPBASE

Costume group (per costume part). 16 records × 6 bytes. Row index = costume part (0..15).

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nEquipSlot` | high | equipment slot whose item overrides the part, -1 none (CHAR_CalculateCostumePieceIndex) |
| 1 | u32 | `nItemClassMask` | high | item classes that override the part |
| 5 | u8 | `unk_5` | low | 0xff |

## 38 CHARACTERCOSTUMEBASE

Character costume. 76 records × 21 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nFlags` | high | bit0/bit1: part may be overridden by equipment (CHAR_CalculateCostumePieceIndex) |
| 1 | s8[16] | `nPiece` | high | piece index per costume part 0..15, -1 none (CHAR_CalculateCostumePieceIndex, CHAR_GetCostumeItemClass) |
| 17 | s16 | `nPalette` | high | palette id for part 2 |
| 19 | s16 | `nPalette2` | high | palette id for parts 1 and 11 |

## 39 CHARACTERCOSTUMEPALETTEBASE

Character costume palette (unused by code). 139 records × 2 bytes. No code reads CHARACTERCOSTUMEPALETTEBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `unk_0` | low | -1 or small id |

## 40 IMAGEFILEBASE

SNA image file. 15 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nFileNameExpr` | high | file name (memorytext_e) (SNASYS_GetFileName) |
| 2 | u8 | `nFlags` | high | install flags (FILEPACK_Install) |

## 41 ANIMATIONAREABASE

Animation area. 75 records × 8 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nAnimType` | high | matched by CHAR_SetAreaType |
| 2 | u8 | `nFaceX` | high | face offset x (CHAR_GetFaceOffset) |
| 3 | u8 | `nFaceY` | high | face offset y (CHAR_GetFaceOffset) |
| 4 | s8[4] | `nArea` | high | left/right/top/bottom extents (CHAR_GetAreaRect) |

## 42 ANIMATIONTYPEBASE

Animation type. 56 records × 9 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nDefineStart` | high | first ANIMATIONDEFINEBASE row (CHAR_FindAnimationDefine) |
| 2 | u8 | `nDefineCount` | high | number of ANIMATIONDEFINEBASE rows |
| 3 | s8 | `nFaceX` | high | face offset (CHAR_GetFaceOffset) |
| 4 | s8 | `nFaceY` | high | face offset (CHAR_GetFaceOffset) |
| 5 | s8[4] | `nArea` | high | area extents (CHAR_GetAreaRect) |

## 43 ANIMATIONDEFINEBASE

Animation define. 334 records × 25 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nAction` | high | action key matched (CHAR_FindAnimationDefine) |
| 2 | u16 | `nMask` | high | direction/state mask (CHAR_FindAnimationDefine) |
| 4 | u16 | `nAlt` | high | alternative key (CHAR_FindAnimationDefine) |
| 6 | u8 | `nSprite` | high | SNA pack (CHAR_DrawEx, CHAR_AddAction) |
| 7 | u16 | `nAnimation` | high | animation id (ACT_GetAnimationID, CHAR_DrawEx) |
| 9 | s8 | `nHitFrame` | high | frame on which the action fires, -1 none (CHAR_GetAnimationFrame, CHAR_Process) |
| 10 | s16[4] | `nEffect` | high | EFFECTSYSTEM_AddEffectEx ids per direction (CHAR_Process) |
| 18 | s8 | `nEffectFrame` | high | frame for the effects (CHAR_Process) |
| 19 | s16 | `nCasterEffect` | high | effect on the caster of a skill, -1 none |
| 21 | s16 | `nEffect2` | high | EFFECTSYSTEM_AddEffectEx id (CHAR_Process) |
| 23 | s8 | `nEffect2Frame` | high | frame for nEffect2 (CHAR_Process) |
| 24 | s8 | `nEffect2Target` | high | who gets nEffect2 (target kinds of CHAR_MakeTargetList) |

## 44 MONSTERCOSTUMEBASE

Monster costume. 38 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8[6] | `nPiece` | high | piece per costume part (parts 0/1 share +0; CHAR_CalculateCostumePieceIndex) |

## 45 MONSKILLTYPEBASE

Monster skill type (unused by code). 1 records × 4 bytes. No code reads MONSKILLTYPEBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8[4] | `unk_0` | low | single row 00 00 01 00 |

## 46 MONSKILLBASE

Monster skill. 126 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nAIType` | high | copied into the monster AI slot (MONSTERAI_Init) |
| 1 | u8 | `nActID` | high | action learnt (CHAR_LearnMonSkillSheet, MONSTERAI_Init); low byte of an ACT id |
| 2 | u8 | `nParam2` | high | copied into the AI slot (MONSTERAI_Init) |
| 3 | u8 | `nParam3` | high | copied into the AI slot (MONSTERAI_Init) |
| 4 | u8 | `nParam4` | high | read by MONSTERAI_Init |

## 47 MONDATABASE

Monster. 553 records × 39 bytes. Attribute numbers are CHAR attribute ids (CHAR +0x24 + 4*id); names from ITEMOPTINFOBASE kind-1 rows.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | monster name (QUESTSYSTEM_OnEvent) |
| 2 | u8 | `nLevel` | high | level (CHARSYSTEM_GetMonsterLevel) |
| 3 | u8 | `nFlags` | high | monster flags (CHAR_SetCharState, CHAR_UpdateAttrFromMonster, CHARLOCSYSTEM_Load) |
| 4 | u8 | `nSoundType` | high | attack/death sound set (SOUNDPLAY_MonsterAttack, SOUNDPLAY_MonsterDeath) |
| 5 | u8 | `nAttr5D` | high | value of attribute 0x5d (CHAR_UpdateAttrFromMonster) |
| 6 | u8 | `nAttr5B` | high | value of attribute 0x5b, adjusted by level difference (CHAR_UpdateAttrFromMonster) |
| 7 | u32 | `nAttr1E` | high | value of attribute 0x1e, x3.6 on hard maps (CHAR_UpdateAttrFromMonster); also read by MERCENARYSYSTEM_AddExperience |
| 11 | u16 | `nAttr04` | high | value of attributes 4 and 8, x1.2 on hard maps (CHAR_UpdateAttrFromMonster) |
| 13 | u8[2] | `unk_13` | unknown | no reader found |
| 15 | u8 | `nAttr07` | high | attribute 7 = value*10 (CHAR_UpdateAttrFromMonster) |
| 16 | u8 | `nMagicDamageResist` | high | attribute 11 (Magic Damage Resistance) = value*10 (CHAR_UpdateAttrFromMonster) |
| 17 | u8 | `nCriticalRate` | high | attribute 0 (Critical Rate) = value*10 (CHAR_UpdateAttrFromMonster) |
| 18 | u8 | `nCriticalDamageResist` | high | attribute 2 (Critical Damage Resistance) = value*10 |
| 19 | u8 | `nCriticalResist` | high | attribute 1 (Critical Resistance) = value*10 |
| 20 | u8 | `nEvasionRate` | high | attribute 12 (Evasion Rate) = value*10 |
| 21 | u16 | `nGenID` | medium | read by CHARLOCSYSTEM_Load, MAP_LoadLayer (GENSYSTEM_Add) |
| 23 | s8 | `nDisplay` | medium | read by CHAR_MakeDisplayInfo |
| 24 | u8 | `nDisplay2` | medium | read by CHAR_MakeDisplayInfo |
| 25 | u16 | `nAnimType` | high | ANIMATIONTYPEBASE id (CHAR_GetAnimationType, CHAR_DrawEx); 1 = costume monster (CHAR_CalculateCostumePieceIndex) |
| 27 | u16 | `nDrawFlags` | high | draw flags: shadow, alpha (CHAR_IsDrawShadow, CHAR_IsAlpha, CHAR_Draw) |
| 29 | u8 | `unk_29` | unknown | no reader found |
| 30 | s16 | `nPalette` | high | palette id, -1 none (CHAR_GetPaletteID, CHAR_DrawEx) |
| 32 | u8[2] | `unk_32` | unknown | no reader found |
| 34 | s8 | `nMonSkillStart` | high | first MONSKILLBASE row (MONSTERAI_Init, CHAR_LearnMonSkillSheet) |
| 35 | s8 | `nMonSkillCount` | high | number of MONSKILLBASE rows |
| 36 | u8 | `nAttr10` | high | attribute 0x10, adjusted by level difference (CHAR_UpdateAttrFromMonster) |
| 37 | s16 | `nDefaultAct` | high | default attack ACT id (CHAR_MakeDefaultAttack) |

## 48 MONAIINFOBASE

Monster AI info. 13 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nCheckProgress` | high | 1 = condition checked (MONSTERAI_IsConditionProgress) |
| 1 | u8 | `unk_1` | low | 0/1 |

## 49 QUESTDROPBASE

Quest drop. 139 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nMonsterID` | high | monster matched (MONSYSTEM_GetQuestItemDropRate) |
| 2 | u16 | `nItemID` | high | quest item matched |
| 4 | u8 | `nRate` | high | drop rate returned |

## 50 NPCFUNCBASE

NPC function. 51 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | menu text (NPCSYSTEM_MakeFunctionList) |
| 2 | s16 | `nPriceRate` | high | percent applied to buy prices (ITEM_GetBuyPrice) |
| 4 | u8 | `nFlags` | high | bit0: hidden (NPCSYSTEM_CheckFunctionDisplay) |

## 51 NPCINFOBASE

NPC info. 656 records × 10 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | NPC name (NPCTASKLIST_Add, QUESTSYSTEM_MakeDetailInfo) |
| 2 | u8 | `nFlags` | high | NPC flags (CHAR_CanLocate, CHAR_CanEquipItem, CHAR_IsAlpha) |
| 3 | s8 | `nClass` | high | class / portrait type (CHARSYSTEM_Produce, EVTSYSTEM_DrawDialogName) |
| 4 | u8 | `unk_4` | low | small value |
| 5 | u16 | `nAnimType` | high | ANIMATIONTYPEBASE id (CHAR_GetAnimationType, CHAR_DrawEx); 0x2f = costume NPC (CHAR_CalculateCostumePieceIndex) |
| 7 | s16 | `nPalette` | high | palette id, -1 none (CHAR_GetPaletteID, CHAR_DrawEx) |
| 9 | s8 | `nMinimapIcon` | high | minimap marker (UIPlay_DrawMinimap) |

## 52 NPCFUNCLINKBASE

NPC function link. 49 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNpcID` | high | NPC matched (NPCSYSTEM_GetFuncID) |
| 2 | u8 | `nFuncID` | high | NPCFUNCBASE id |

## 53 NPCDESCBASE

NPC description. 43 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNpcID` | high | NPC matched (NPCSYSTEM_MakeFunctionList) |
| 2 | u16 | `nDescText` | high | description text (NPCTASKLIST_pDescText) |

## 54 NPCABILITYBASE

NPC ability. 154 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNpcID` | high | NPC matched (CHARSYSTEM_ApplyNPCInfo) |
| 2 | u8 | `nKind` | high | 2: give item (ITEMSYSTEM_CreateItem); else ability |
| 3 | u8 | `nIndex` | high | ability / slot index |
| 4 | u16 | `nValue` | high | item id or value |

## 55 NPCCOSTUMEBASE

NPC costume. 13 records × 1 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nPiece` | high | costume piece (CHAR_CalculateCostumePieceIndex) |

## 56 MAPFEATUREINFOBASE

Map feature info. 166 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8[4] | `nArea` | high | left/right/top/bottom extents (MAPFEATURE_GetAreaRect) |
| 4 | u8 | `nFilter` | high | filter applied (MAPFEATURE_ApplyFIlter, MAPFEATURE_RemoveFilter) |
| 5 | u8 | `nFilterParam` | high | filter parameter (MAPFEATURE_ApplyFIlter) |

## 57 MAPCOLORBASE

Map palette set. 11 records × 34 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16[8] | `nTilePalette` | high | tile palette ids, -1 none (MAPPALETTE_LoadTilePalette) |
| 16 | s16[9] | `nFeaturePalette` | high | map feature palette ids, -1 none (MAPPALETTE_LoadFeaturePalette) |

## 58 MAPINFOBASE

Map info. 416 records × 11 bytes. Row index = map id (m<N>.dat).

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | map name (GAMESTATE_ProcessMapChange, SAVESLOT_DrawSlotText) |
| 2 | u8 | `nFlags` | high | map flags: town, save notice, ... (CHAR_UpdateTownAsMap, MAPSYSTEM_IsSaveNotice) |
| 3 | u8 | `nMapColor` | high | MAPCOLORBASE id (MAPPALETTE_LoadTilePalette) |
| 4 | u8 | `nBGM` | high | background music (MAP_Load, SOUNDSYSTEM_Play_BGM_AMBIENT_CURRENT) |
| 5 | u8 | `nAmbient` | high | ambient sound |
| 6 | u8 | `nLevel` | high | map level for monsters, drops, sales (CHARSYSTEM_GetMonsterLevel, DEALSYSTEM_MakeSale) |
| 7 | s16 | `nGenMonster` | high | monster generated, -1 none (GENSYSTEM_ProduceMonster) |
| 9 | u8 | `unk_9` | medium | read by MAP_Load |
| 10 | u8 | `nGenTime` | high | monster regeneration time (MAP_nGenTime) |

## 59 EVTINFOBASE

Event. 608 records × 8 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nCondStart` | high | first EVTCONDBASE row (EVTSYSTEM_CheckCondition) |
| 2 | u8 | `nCondCount` | high | number of EVTCONDBASE rows; 0 = never |
| 3 | u16 | `nCmdStart` | high | first command in eventdata.dat |
| 5 | u16 | `nCmdCount` | high | number of commands |
| 7 | u8 | `nFlags` | high | event flags (EVTSYSTEM_DoCheckAllEvent, EVTSYSTEM_DoCheckLocationEvent) |

## 60 EVTCONDBASE

Event condition. 873 records × 7 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nType` | high | 0: map+area, 1: event state, 2: quest state mask, 3: talk ... (EVTSYSTEM_CheckCondition) |
| 1 | u16 | `nParam` | high | map id / expected state / mask |
| 3 | u32 | `nValue` | high | area rect packed as 4 bytes, event id, or quest id |

## 61 EVTCMDBASE

Event command info. 78 records × 1 bytes. Row index = eventdata opcode.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nFlags` | high | per-opcode flags (EVTSYSTEM_Process) |

## 62 EFFECTINFOBASE

Effect. 659 records × 7 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `nAnimation` | high | animation id (CHAR_AddActEffect, ACTTRANSSYSTEM_Make) |
| 2 | u8 | `nFlags` | high | bit2: only for the active player (CHAR_AddActEffect) |
| 3 | s8 | `nLayer` | high | draw layer passed to EFFECTSYSTEM_AddEffectWithEffectID |
| 4 | s8 | `nSprite` | high | SNA pack id (SNASYS_GetFrameSize) |
| 5 | s16 | `nPalette` | high | palette id, -1 none (SNASYS_GetPalette) |

## 63 CHOICEBASE

Choice dialog. 37 records × 14 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nMainText` | high | question text (UIChoice_Init) |
| 2 | u16[6] | `nItemText` | high | answer texts (UIChoice_Init) |

## 64 QUESTGROUPBASE

Quest group. 260 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | group name (UIQuestMenu_ButtonListDraw) |
| 2 | u8 | `nFlags` | high | bit0: shown in quest menu (UIQuestMenu_AddGroupList, NPCSYSTEM_CheckFunctionDisplay) |

## 65 QUESTINFOBASE

Quest. 507 records × 32 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nGroupID` | high | QUESTGROUPBASE id (NPCSYSTEM_MakeFunctionList) |
| 2 | u16 | `nNameText` | high | quest title (UINpcQuest_MakeTextBeginPopup) |
| 4 | s16 | `nPrevQuest` | medium | compared in QUESTSYSTEM_GetNextQuest, NPCSYSTEM_CheckFunctionDisplay |
| 6 | s16 | `nNpcID` | high | NPC that takes the quest (CHARSYSTEM_GetInfoStateFromQuest) |
| 8 | s16 | `nMapLink` | high | map link target, -1 none (MAPSYSTEM_AddQuestLinkAsQuest) |
| 10 | u16 | `nRewardExp` | high | experience reward (QUESTSYSTEM_ApplyReward) |
| 12 | u8 | `nType` | high | quest type switch (QUESTSYSTEM_CheckPrepare, QUESTSYSTEM_IsReadyToBegin) |
| 13 | u8 | `nFlags` | high | quest flags (QUESTSYSTEM_ChangeQuestState, QUESTSYSTEM_GetUserQuestSize) |
| 14 | u16 | `nBeginText` | high | begin text (UINpcQuest_MakeTextBeginPopup, QUESTSYSTEM_MakeGroupDesc) |
| 16 | u16 | `nText16` | low | text id (consecutive with +14) |
| 18 | u16 | `nText18` | low | text id (consecutive with +14) |
| 20 | u16 | `nLinkStart` | high | first QUESTLINKBASE row (QUESTSYSTEM_IsReadyToBegin) |
| 22 | u8 | `nLinkCount` | high | number of QUESTLINKBASE rows |
| 23 | u16 | `nCompleteStart` | high | first QUESTCOMPLETEBASE row (QUESTSYSTEM_IsComplete) |
| 25 | u8 | `nCompleteCount` | high | number of QUESTCOMPLETEBASE rows |
| 26 | u16 | `nRewardStart` | high | first QUESTREWARDBASE row (QUESTSYSTEM_ApplyReward) |
| 28 | u8 | `nRewardCount` | high | number of QUESTREWARDBASE rows |
| 29 | u16 | `nPrepareStart` | high | first QUESTPREPAREBASE row (QUESTSYSTEM_ApplyPrepare) |
| 31 | u8 | `nPrepareCount` | high | number of QUESTPREPAREBASE rows |

## 66 QUESTLINKBASE

Quest prerequisite. 100 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `unk_0` | low | quest-id-like value |
| 2 | u16 | `nQuestID` | high | quest whose state is checked (QUESTSYSTEM_IsReadyToBegin) |
| 4 | u8 | `nState` | high | minimum state |

## 67 QUESTCOMPLETEBASE

Quest completion objective. 513 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item / target id (QUESTSYSTEM_IsComplete, NPCTASKLIST_Add) |
| 2 | u16 | `nCount` | high | amount needed |

## 68 QUESTOBJECTCHANGEBASE

Quest object change. 35 records × 11 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nQuestID` | high | quest matched (QUESTSYSTEM_GetObjectChangeIndex) |
| 2 | u16 | `nNpcID` | high | NPC matched |
| 4 | u16 | `nEventParam` | high | passed to QUESTSYSTEM_OnEvent(2,..) (UINpc_ExeNpcTask) |
| 6 | u8 | `nFlags` | high | bit0: skip CHAR_UpdateInfoState (UINpc_ExeNpcTask) |
| 7 | u16 | `nText` | high | message text (QUESTSYSTEM_CheckQuestObjectChange) |
| 9 | u16 | `nMenuText` | high | NPC menu text (NPCSYSTEM_MakeFunctionList) |

## 69 QUESTPREPAREBASE

Quest prepare item. 10 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item given at quest start (QUESTSYSTEM_ApplyPrepare: INVEN_SaveItemData) |
| 2 | u16 | `nCount` | high | amount |

## 70 QUESTREWARDBASE

Quest reward. 394 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | reward item, 0 = money (QUESTSYSTEM_ApplyReward) |
| 2 | u16 | `nCount` | high | amount |
| 4 | u8 | `nClassMask` | high | bit per class that receives the row (QUESTSYSTEM_CheckReward) |

## 71 QUESTGENBASE

Quest monster/item generator. 263 records × 10 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nQuestID` | high | quest whose state enables the row (QUESTSYSTEM_LoadGenInfo) |
| 2 | u8 | `nType` | medium | read by QUESTSYSTEM_LoadGenInfo |
| 3 | u16 | `nItemID` | high | item created (GENSYSTEM_Process: ITEMSYSTEM_CreateItem) |
| 5 | u16 | `nMapID` | medium | read by QUESTSYSTEM_LoadGenInfo |
| 7 | u8 | `nX` | high | tile x (GENSYSTEM_Add) |
| 8 | u8 | `nY` | high | tile y (GENSYSTEM_Add) |
| 9 | u8 | `nFlags` | medium | packed into the generator entry (QUESTSYSTEM_MakeGen) |

## 72 SYMBOLBASE

UI symbol text. 172 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nText` | high | UI string; row index is a fixed symbol id (32 callers) |

## 73 TEXTDATABASE

Message text. 190 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nText` | high | game message; row index is a fixed message id (29 callers) |

## 74 TIPBASE

Loading tip. 27 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nText` | high | tip text (EVTSYSTEM_Process) |

## 75 MONSTERDROPBASE

Fixed monster drop. 160 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nMonsterID` | high | monster matched (ITEMSYSTEM_MakeFixedItem) |
| 2 | u16 | `nItemID` | high | item created |
| 4 | u16 | `nRateExpr` | high | drop chance formula (memorytext_e) |

## 76 OPENITEMBOXBASE

Item box content. 86 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nBoxItemID` | high | box item matched (ITEMSYSTEM_OpenItemBox) |
| 2 | u16 | `nItemID` | high | item that may come out |
| 4 | u16 | `nWeight` | high | random weight |

## 77 DROPINFOBASE

Drop info. 10 records × 29 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16[9] | `nRate` | high | chance per kind of drop (CHARSYSTEM_DropItem), thresholds (DEALSYSTEM_MakeSale) |
| 18 | u16[3] | `nRateExpr` | high | the same as formulas of the level: unique, epic, fixed item (CHARSYSTEM_DropItem) |
| 24 | u16 | `nDetailStart` | high | first DROPDETAILINFOBASE row (ITEMSYSTEM_MakeItem) |
| 26 | u8 | `nDetailCount` | high | number of DROPDETAILINFOBASE rows |
| 27 | s16 | `nMonsterID` | high | monster produced as a drop, -1 none (CHARSYSTEM_DropItem: CHARSYSTEM_Produce(1,id)) |

## 78 DROPDETAILINFOBASE

Drop detail. 158 records × 8 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nKind` | high | matched against the drop kind (ITEMSYSTEM_MakeItem) |
| 2 | u16 | `nItemID` | high | item / item-class id (ITEMSYSTEM_MakeItem) |
| 4 | u16 | `nWeight` | high | random weight |
| 6 | u8 | `nFlags` | high | bit3 checked (ITEMSYSTEM_MakeItem) |
| 7 | u8 | `unk_7` | low | 0xff |

## 79 DROPEVTBASE

Spring / event drop. 20 records × 10 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nType` | high | matched (CHAR_DrinkSpring) |
| 1 | u16 | `nID` | high | spring id matched |
| 3 | u8 | `nEffect` | high | effect switch: 0 = HP/MP rate, ... (CHAR_DrinkSpring) |
| 4 | u16 | `nValue` | high | effect value |
| 6 | u16 | `nRate` | high | chance |
| 8 | u16 | `nText` | high | message text (CHAR_DrinkSpring) |

## 80 SOUNDINFOBASE

Event sound. 99 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nFlags` | high | bit0: BGM instead of SE (EVTSYSTEM_Process) |
| 1 | u16 | `nValue` | low | sound parameter |
| 3 | u16 | `unk_3` | low | always 0 |

## 81 HELPTEXTBASE

Help text. 20 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s8 | `nFlags` | high | bit3 counted (UIHelp_CreateMainControl) |
| 1 | u16 | `nTitleText` | high | menu label (UIHelp_ButtonMenuListDraw) |
| 3 | u16 | `nBodyText` | high | help body (UIHelp_ButtonMenuListExe) |

## 82 MAXLEVELBASE

Max level (unused by code). 48 records × 4 bytes. No code reads MAXLEVELBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `unk_0` | low | 0..5 (class?) |
| 1 | u8 | `unk_1` | low | 0..8 |
| 2 | u16 | `unk_2` | low | value or 0xffff |

## 83 INSTALLBASE

Install file list. 17 records × 7 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nFileNameExpr` | high | file name (memorytext_e) (FILEPACK_Install) |
| 2 | u32 | `nSize` | low | size; matches neither packed nor unpacked size (docs/formats.md) |
| 6 | u8 | `nFlags` | high | bit0: has resource wrapper (RES_MoveToFilePack) |

## 84 CASHITEMGROUPBASE

Cash item group (unused by code). 7 records × 3 bytes. No code reads CASHITEMGROUPBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `unk_0` | low | text id |
| 2 | u8 | `unk_2` | low | 1..7 |

## 85 CASHITEMBASE

Cash item (unused by code). 44 records × 8 bytes. No code reads CASHITEMBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `unk_0` | low | item id |
| 2 | u8 | `unk_2` | low | count |
| 3 | u32 | `unk_3` | low | price |
| 7 | u8 | `unk_7` | low | group |

## 86 ITEMPACKBASE

Item pack. 179 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nPackItemID` | high | pack item matched (ITEMSYSTEM_IsPackItem) |
| 2 | u16 | `nItemID` | high | item unpacked (ITEMSYSTEM_ProcessUnpack) |
| 4 | u8 | `nCount` | high | amount |

## 87 PORTALINFOBASE

Portal info (unused by code). 1 records × 5 bytes. No code reads PORTALINFOBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8[5] | `unk_0` | unknown | single zero row |

## 88 ITEMDESCBASE

Item description. 152 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item matched (ITEMSYSTEM_FindDescID) |
| 2 | u16 | `nDescText` | high | description (UIDesc_MakeItem) |

## 89 COLORRATEBASE

Color rate. 11 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nStart` | high | first COLORRATEDATABASE row (CHAR_ApplyColorRate) |
| 1 | u8 | `nCount` | high | number of rows |

## 90 COLORRATEDATABASE

Color rate frame. 66 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nRed` | high | GRP_SetColorRate r (CHAR_ApplyColorRate) |
| 1 | u8 | `nGreen` | high | g |
| 2 | u8 | `nBlue` | high | b |

## 91 MERCENARYINFOBASE

Mercenary. 47 records × 8 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNpcID` | high | NPCINFOBASE id (MERCENARYSYSTEM_MakeMercenary) |
| 2 | u8 | `nGrade` | high | 0..4, the better the rarer (MERCENARYSYSTEM_MakeMercenary); stored in CHAR.nDisplayFlags bits 4-7 |
| 3 | u8 | `nClass` | medium | read by MERCENARYSYSTEM_MakeMercenary |
| 4 | u16 | `nNameText` | high | name (MERCENARYSYSTEM_MakeMercenary) |
| 6 | s16 | `nSkillStart` | medium | MERCENARYSKILLBASE start, -1 none |

## 92 MERCENARYSKILLBASE

Mercenary skill. 460 records × 4 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | s16 | `nMercenary` | medium | mercenary matched (MERCENARYSYSTEM_MakeMercenary) |
| 2 | s16 | `nActID` | high | ACTDATABASE id learnt |

## 93 MERCENARYGROUPSKILLBASE

Mercenary group skill. 24 records × 3 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `nGroup` | high | group matched (MERCENARYSYSTEM_MakeMercenary) |
| 1 | u16 | `nActID` | high | ACT id applied (CHAR_UpdateAttrFromActID) |

## 94 CHEATCHARBASE

Cheat character (unused by code). 30 records × 7 bytes. No code reads CHEATCHARBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `unk_0` | low | class |
| 1 | u8 | `unk_1` | low | index |
| 2 | u8 | `unk_2` | low | level? |
| 3 | u8[3] | `unk_3` | unknown | 0 |
| 6 | u8 | `unk_6` | low | 40 |

## 95 CHEATCHARITEMBASE

Cheat character item (unused by code). 240 records × 5 bytes. No code reads CHEATCHARITEMBASE_*.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u8 | `unk_0` | low | class |
| 1 | u8 | `unk_1` | low | index |
| 2 | u8 | `unk_2` | low | slot |
| 3 | u16 | `unk_3` | low | item id |

## 96 SOUNDEFFECTBASE

Sound effect. 170 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nFileNameExpr` | high | file name (memorytext_e) (SOUNDSYSTEM_Create) |

## 97 SOUNDBGMBASE

Background music. 14 records × 2 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nFileNameExpr` | high | file name (memorytext_e) (SOUNDSYSTEM_PlayBGM_IPHONE) |

## 98 CHARGEDITEMBASE

Charged (in-app) item. 225 records × 6 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nItemID` | high | item (NetworkStore_AddItem) |
| 2 | u8 | `unk_2` | low | count |
| 3 | u16 | `nProductID` | high | store product id (NetworkStore_GetItemID) |
| 5 | u8 | `unk_5` | low | index |

## 99 CHARGEDITEMPRODUCTBASE

Charged item product. 12 records × 5 bytes.

| off | type | field | conf | evidence / meaning |
|---:|---|---|---|---|
| 0 | u16 | `nNameText` | high | product name (UIInApp_DrawProductInfo) |
| 2 | u8 | `unk_2` | low | 0 |
| 3 | u8 | `nProductID` | high | product id (NetworkStore_GetProductID) |
| 4 | u8 | `nIcon` | high | icon, 0xff none (UIInApp_DrawProductIcon) |
