/* itemsystem.c - ITEMSYSTEM_*: what can be done with items (enchanting, jewels,
 * chaos, using them) and what an item id is. Making items: itemsystem_make.c. */
#include <stddef.h>

#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/item/item.h"
#include "game/char/teleport.h"
#include "game/char/element.h"
#include "game/event/trial.h"
#include "game/item/armortrait.h"
#include "game/item/item_extern.h"
#include "game/item/mixsystem.h"
#include "game/sys/achievements.h"
#include "game/sys/cal.h"
#include "game/sys/color.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"

enum { /* EXPRESSBASE rows */
    EXPRESS_LEGENDSWORD_CHANCE = 0x14, /* stat, map level; percent */
    EXPRESS_ENCHANT_DOUBLE     = 0x15, /* chance per mille by the new level */
    EXPRESS_ENCHANT_EXTRA      = 0x16,
    EXPRESS_CHAOS_LEVEL        = 0x18, /* dice from, to; lowest, highest */
    EXPRESS_CHAOS_LEVEL_HIGH   = 0x1c
};
enum { /* CONSTBASE rows */
    CONST_CHAOS_RATE      = 5, /* dice from, to; lowest, highest */
    CONST_CHAOS_RATE_HIGH = 9
};
enum { /* TEXTDATABASE rows */
    TEXTDATA_SWORD_UNIQUE     = 0,
    TEXTDATA_SWORDMASTER      = 1,
    TEXTDATA_SWORD_FAILED     = 2,
    TEXTDATA_SWORD_WEAPON     = 3,
    TEXTDATA_INVENTORY_FULL   = 5,
    TEXTDATA_NO_ROOM_FOR_PACK = 6,
    TEXTDATA_CANNOT_USE       = 0xc,
    TEXTDATA_ENCHANT_DOUBLE   = 0x3a
};

#define ENCHANT_MAX_LEVEL  30
#define MONSTER_SWORDMASTER 0x60
#define SOUND_GOT_ITEM     8

static int InRange(int nItemID, int nFirst, int nCount)
{
    return nItemID >= nFirst && nItemID < nFirst + nCount;
}

static int IsWeaponOrArmour(const ITEM *pItem)
{
    return (ITEM_GetClass(pItem)->nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)) != 0;
}

static int IsUnchangeable(const ITEM *pItem)
{
    return (ITEM_GetData(pItem)->nClassMask & ITEMDATA_NOCHANGE) != 0;
}

/* ---- setup -------------------------------------------------------------------- */
/* 0x1b9f10 size 204 */
void ITEMSYSTEM_Initialize(void)
{
    ITEMPOOL_Initialize();
    ITEMOPTPOOL_Initialize();
    MIXSYSTEM_Initialize();
}

/* 0x1b9fdc size 228 */
void ITEMSYSTEM_Create(void)
{
    ITEMPOOL_Create();
    ITEMOPTPOOL_Create();
    MIXSYSTEM_Create();
    ITEMLOCSYSTEM_Create();
    TELEPORT_Create();   /* PORT */
    ELEMENT_CreateOptions(); /* PORT */
    TRIAL_CreateItems();     /* PORT */
    ARMORTRAIT_Create();     /* PORT: the last */
}

/* 0x1ba0c0 size 92 */
void ITEMSYSTEM_Destroy(void)
{
    ARMORTRAIT_Destroy(); /* PORT: the first */
    TRIAL_DestroyItems(); /* PORT */
    ELEMENT_DestroyOptions(); /* PORT */
    TELEPORT_Destroy();   /* PORT */
    ITEMLOCSYSTEM_Destroy();
    MIXSYSTEM_Destroy();
    ITEMOPTPOOL_Destroy();
    ITEMPOOL_Destroy();
}

/* ---- tables ------------------------------------------------------------------- */
/* 0x1b7b54 size 60 */
int ITEMSYSTEM_GetAbilityLevel(int nItemID)
{
    return ITEMDATABASE_GET(nItemID)->nLevel;
}

/* 0x1b7c84 size 60 */
int ITEMSYSTEM_GetEquipLevel(int nItemID)
{
    return ITEMDATABASE_GET(nItemID)->nLevel;
}

/* 0x1b9434 size 176 */
const char *ITEMSYSTEM_GetSimpleNameEx(int nItemID, int bBroken)
{
    const ITEMDATABASE_Record *pData;

    if (nItemID < 0 || nItemID >= ITEMDATABASE_nRecordCount)
        return NULL;
    pData = ITEMDATABASE_GET(nItemID);
    return MEMORYTEXT_GetText(bBroken ? ITEMDATA_GetClass(pData)->nNameText : pData->nNameText);
}

/* 0x1b94e4 size 88 */
const char *ITEMSYSTEM_GetSimpleName(int nItemID)
{
    return ITEMSYSTEM_GetSimpleNameEx(nItemID, 0);
}

/* 0x1b953c size 280 */
int ITEMSYSTEM_GetColorAsGrade(const ITEM *pItem)
{
    if (!(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP))
        return COLOR_nValue[0];
    if (pItem->nEnchant & ITEM_CHAOS_HIGH)
        return COLOR_nValue[9];
    if (pItem->nEnchant & ITEM_CHAOS)
        return COLOR_nValue[7];
    switch (ITEMSYSTEM_GetRarity(pItem)) {
    case 1:
        return COLOR_nValue[28];
    case 2:
        return COLOR_nValue[3];
    case 3:
        return COLOR_nValue[4];
    case 4:
        return COLOR_nValue[5];
    default:
        return COLOR_nValue[0];
    }
}

/* 0x1b9654 size 84 */
int ITEMSYSTEM_GetRarity(const ITEM *pItem)
{
    return ITEM_GetGradeData(pItem)->nRarity;
}

/* 0x1bcbec size 140 */
int ITEMSYSTEM_IsFixedRarityGrade(int nItemID, int nRarity)
{
    int nGrade = ITEMDATABASE_GET(nItemID)->nGrade;

    return nGrade >= 0 && nGrade < ITEM_GRADE_COUNT && ITEMGRADEBASE_GET(nGrade)->nRarity == nRarity;
}

/* 0x1be34c size 132 */
int ITEMSYSTEM_FindInRecover(int nItemID)
{
    int i;

    for (i = 0; i < ITEMRECOVERBASE_nRecordCount; i++) {
        if (ITEMRECOVERBASE_GET(i)->nItemID == nItemID)
            return i;
    }
    return -1;
}

/* 0x1be3d0 size 132 */
int ITEMSYSTEM_FindInBuff(int nItemID)
{
    int i;

    for (i = 0; i < ITEMBUFFBASE_nRecordCount; i++) {
        if (ITEMBUFFBASE_GET(i)->nItemID == nItemID)
            return i;
    }
    return -1;
}

/* 0x1be77c size 132 */
int ITEMSYSTEM_FindDescID(int nItemID)
{
    int i;

    for (i = 0; i < ITEMDESCBASE_nRecordCount; i++) {
        if (ITEMDESCBASE_GET(i)->nItemID == nItemID)
            return i;
    }
    return -1;
}

/* ---- kinds of item id --------------------------------------------------------- */
/* 0x1baa50 size 32 */
int ITEMSYSTEM_IsMercenarySeal(int nItemID)
{
    return InRange(nItemID, ITEMID_SEAL_FIRST, 9) || InRange(nItemID, ITEMID_HEROSEAL_FIRST, 6);
}

/* 0x1bacb8 size 16 */
int ITEMSYSTEM_IsJewel(int nItemID)
{
    return InRange(nItemID, ITEMID_JEWEL_FIRST, 5);
}

/* 0x1bdc74 size 32 */
int ITEMSYSTEM_IsEnchantScroll(int nItemID)
{
    return ITEMSYSTEM_IsWeaponEnchantScroll(nItemID) || ITEMSYSTEM_IsDefenseEnchantScroll(nItemID);
}

/* 0x1be9a8 size 28 */
int ITEMSYSTEM_IsWeaponEnchantScroll(int nItemID)
{
    return InRange(nItemID, ITEMID_ENCHANT_WEAPON_FIRST, 5) || nItemID == ITEMID_ENCHANT_WEAPON_CASH;
}

/* 0x1be9c4 size 28 */
int ITEMSYSTEM_IsDefenseEnchantScroll(int nItemID)
{
    return InRange(nItemID, ITEMID_ENCHANT_ARMOUR_FIRST, 5) || nItemID == ITEMID_ENCHANT_ARMOUR_CASH;
}

/* 0x1becd4 size 12 */
int ITEMSYSTEM_IsRestoreChaos(int nItemID)
{
    return nItemID == ITEMID_RESTORE_CHAOS;
}

/* 0x1bece0 size 16 */
int ITEMSYSTEM_IsSealed(int nItemID)
{
    return InRange(nItemID, ITEMID_SEALED_FIRST, 6);
}

/* 0x1becf0 size 16 */
int ITEMSYSTEM_IsDice(int nItemID)
{
    return InRange(nItemID, ITEMID_DICE_FIRST, 5);
}

/* 0x1bed00 size 28 */
int ITEMSYSTEM_IsMercenaryHeroSeal(int nItemID)
{
    return InRange(nItemID, ITEMID_HEROSEAL_FIRST, 6) || nItemID == 0x31;
}

/* 0x1bed1c size 12 */
int ITEMSYSTEM_IsSuperPotion(int nItemID)
{
    return nItemID == ITEMID_SUPER_POTION;
}

/* 0x1bed28 size 36 */
int ITEMSYSTEM_IsUseAfterConfirm(int nItemID)
{
    return InRange(nItemID, 0x39d, 2) || nItemID == ITEMID_SKILLBOOK || nItemID == ITEMID_SUPER_POTION;
}

/* 0x1bed4c size 12 */
int ITEMSYSTEM_IsSkillBook(int nItemID)
{
    return nItemID == ITEMID_SKILLBOOK;
}

/* 0x1bed58 size 16 */
int ITEMSYSTEM_IsReviveScroll(int nItemID)
{
    return InRange(nItemID, ITEMID_REVIVE_FIRST, 2);
}

/* 0x1bed68 size 128 */
int ITEMSYSTEM_IsShortcutUse(int nItemID)
{
    const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(nItemID);

    return (pData->nClassMask & ITEMDATA_USABLE) || (pData->nFlags & ITEMDATA_SHORTCUT) ||
           ITEMSYSTEM_IsReviveScroll(nItemID) || TELEPORT_IsScroll(nItemID); /* PORT: the last */
}

/* 0x1bede8 size 16 */
int ITEMSYSTEM_IsItemBox(int nItemID)
{
    return InRange(nItemID, ITEMID_BOX_FIRST, 3);
}

/* 0x1bf0d4 size 136 */
int ITEMSYSTEM_IsPackItem(int nItemID)
{
    int i;

    for (i = 0; i < ITEMPACKBASE_nRecordCount; i++) {
        if (ITEMPACKBASE_GET(i)->nPackItemID == nItemID)
            return 1;
    }
    return 0;
}

/* ---- enchanting --------------------------------------------------------------- */
/* 0x1b7fe8 size 268 */
int ITEMSYSTEM_ApplyEnchantValue(int nValue, const ITEM *pItem)
{
    int nRow = UTIL_GetBitValue(pItem->nEnchant, 15, 11) - 1;
    const ITEMENCHANTBASE_Record *pEnchant;
    int nLevel;

    if (nRow < 0 || nRow >= ITEMENCHANTBASE_nRecordCount)
        return nValue;
    pEnchant = ITEMENCHANTBASE_GET(nRow);
    nLevel = ITEM_GetEnchantLevel(pItem);
    nValue += nLevel * pEnchant->nValue;
    if (nLevel >= pEnchant->nOverLevel)
        nValue += pEnchant->nValueOver * (nLevel - pEnchant->nOverLevel + 1);
    return nValue;
}

/* 0x1b80f4 size 32 */
int ITEMSYSTEM_ApplyChaosValue(int nValue, int nRate)
{
    return nRate * nValue / 100;
}

/* The scrolls that may follow each other on one item: a kind with its cash
 * counterpart, or the same ITEMENCHANTBASE row */
static int IsSameEnchant(int nOldRow, int nNewRow)
{
    int nOld = ITEMENCHANTBASE_GET(nOldRow)->nItemID;
    int nNew = ITEMENCHANTBASE_GET(nNewRow)->nItemID;

    if (nOld == 0x13 || nOld == ITEMID_ENCHANT_WEAPON_CASH)
        return nNew == 0x13 || nNew == ITEMID_ENCHANT_WEAPON_CASH;
    if (nOld == 0x18 || nOld == ITEMID_ENCHANT_ARMOUR_CASH)
        return nNew == 0x18 || nNew == ITEMID_ENCHANT_ARMOUR_CASH;
    return nOldRow == nNewRow;
}

static void SetEnchantLevel(ITEM *pItem, int nLevel)
{
    pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 10, 6, nLevel);
}

/* 0x1bd660 size 1556 */
int ITEMSYSTEM_EnchantItem(ITEM *pItem, int nScrollID)
{
    int bExtra = nScrollID == ITEMID_ENCHANT_WEAPON_EXTRA || nScrollID == ITEMID_ENCHANT_ARMOUR_EXTRA;
    int nLevel, nMaxLevel, nChance;

    if (pItem == NULL || !IsWeaponOrArmour(pItem) || !ITEMSYSTEM_IsEnchantScroll(nScrollID))
        return ITEMENCHANT_IMPOSSIBLE;
    nLevel = ITEM_GetEnchantLevel(pItem);
    nMaxLevel = ITEMDATABASE_GET(nScrollID)->nLevelMax;
    if (nMaxLevel > 0 && nMaxLevel < ITEM_GetAbilityLevel(pItem))
        return ITEMENCHANT_LEVEL;
    if (bExtra) {
        if (nLevel == 0)
            return ITEMENCHANT_NOT_ENCHANTED;
        if (ITEM_GetEnchantLeft(pItem) > 0)
            return ITEMENCHANT_STILL_LEFT;
        if (nLevel >= ENCHANT_MAX_LEVEL)
            return ITEMENCHANT_MAX_LEVEL;
    } else {
        int nClass = ITEM_GetData(pItem)->nItemClass & 0x1f;
        int nRow;

        if (ITEM_GetEnchantLeft(pItem) < 1)
            return ITEMENCHANT_NONE_LEFT;
        if (nLevel >= ENCHANT_MAX_LEVEL)
            return ITEMENCHANT_MAX_LEVEL;
        for (nRow = 0; nRow < ITEMENCHANTBASE_nRecordCount; nRow++) {
            const ITEMENCHANTBASE_Record *pEnchant = ITEMENCHANTBASE_GET(nRow);

            if (pEnchant->nItemID == nScrollID && (pEnchant->nItemClassMask >> nClass & 1))
                break;
        }
        if (nRow >= ITEMENCHANTBASE_nRecordCount)
            return ITEMENCHANT_WRONG_SCROLL;
        if (nLevel == 0)
            pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 15, 11, nRow + 1);
        else if (!IsSameEnchant(UTIL_GetBitValue(pItem->nEnchant, 15, 11) - 1, nRow))
            return ITEMENCHANT_MIXED;
    }

    if (bExtra && MATH_GetRandom(1, 998) >= CAL_CalculateExpress(EXPRESS_ENCHANT_EXTRA, &nLevel, 1)) {
        nLevel--; /* failed */
        SetEnchantLevel(pItem, nLevel);
    } else {
        nLevel++;
        SetEnchantLevel(pItem, nLevel);
        nChance = CAL_CalculateExpress(EXPRESS_ENCHANT_DOUBLE, &nLevel, 1);
        if (nScrollID == ITEMID_ENCHANT_WEAPON_CASH || nScrollID == ITEMID_ENCHANT_ARMOUR_CASH)
            nChance += 300;
        if (MATH_GetRandom(1, 998) < nChance) {
            nLevel++;
            SetEnchantLevel(pItem, nLevel);
            UIPopupMsg_CreateOKFromTextData(TEXTDATA_ENCHANT_DOUBLE, 0, NULL, 0);
        }
    }
    if (nLevel >= 8)
        UnlockAchievement("CgkI18jg34wPEAIQFQ");
    if (nLevel >= 12)
        UnlockAchievement("CgkI18jg34wPEAIQFg");
    if (!bExtra)
        pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 5, 2, ITEM_GetEnchantLeft(pItem) - 1);
    return ITEMENCHANT_OK;
}

/* 0x1be800 size 424 */
int ITEMSYSTEM_IsEnchantable(const ITEM *pItem, const ITEM *pScroll)
{
    int nScrollID;

    if (pItem == NULL || pScroll == NULL || IsUnchangeable(pItem))
        return 0;
    nScrollID = ITEM_GetID(pScroll);
    if (ITEMSYSTEM_IsWeaponEnchantScroll(nScrollID)) {
        if (!(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_WEAPON))
            return 0;
    } else if (ITEMSYSTEM_IsDefenseEnchantScroll(nScrollID)) {
        if (!(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_ARMOUR))
            return 0;
    } else {
        return 0;
    }
    return ITEM_GetCount(pItem) >= ITEM_CONDITION_OK;
}

/* ---- jewels -------------------------------------------------------------------- */
/* 0x1be14c size 512 */
int ITEMSYSTEM_PutJewel(ITEM *pItem, const ITEM *pJewel)
{
    int nJewels;

    if (pItem == NULL || pJewel == NULL || !ITEMSYSTEM_IsJewel(ITEM_GetID(pJewel)) ||
        !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP))
        return ITEMJEWEL_WRONG;
    nJewels = ITEM_GetJewelCount(pItem);
    if (nJewels >= ITEM_GetSocketCount(pItem))
        return ITEMJEWEL_NO_SOCKET;
    if (!ITEM_AddOptionEx(pItem, ITEMOPT_KIND_JEWEL, ITEM_GetValueBits(pJewel, 23, 18),
                          ITEM_GetValueBits(pJewel, 10, 0)))
        return ITEMJEWEL_ERROR;
    pItem->nSocket = (uint8_t)UTIL_SetBitValue(pItem->nSocket, 3, 0, nJewels + 1);
    ACHIEVEMENTS_Unlock(ACHIEVEMENT_JEWEL); /* PORT */
    return ITEMJEWEL_OK;
}

/* 0x1bf5bc size 232 */
int ITEMSYSTEM_CanPutJewel(const ITEM *pItem)
{
    return ITEM_IsRealEquip(pItem) && !IsUnchangeable(pItem);
}

/* ---- chaos --------------------------------------------------------------------- */
static int Clamp(int nValue, int nMin, int nMax)
{
    if (nValue < nMin)
        return nMin;
    return nValue > nMax ? nMax : nValue;
}

/* 0x1bdc94 size 1208 */
int ITEMSYSTEM_MakeChaos(ITEM *pItem, int bHigh)
{
    int nConst = bHigh ? CONST_CHAOS_RATE_HIGH : CONST_CHAOS_RATE;
    int nExpress = bHigh ? EXPRESS_CHAOS_LEVEL_HIGH : EXPRESS_CHAOS_LEVEL;
    int nLevel, nValue, i;
    int anRate[4], anLevel[4];

    if (pItem == NULL || !IsWeaponOrArmour(pItem))
        return 0;
    nLevel = ITEM_GetAbilityLevel(pItem); /* PORT: offline, that of ITEMDATABASE */
    for (i = 0; i < 4; i++) {
        anRate[i] = CONSTBASE_GET(nConst + i)->nValue;
        anLevel[i] = CAL_CalculateExpress(nExpress + i, &nLevel, 1);
    }
    pItem->nEnchant |= bHigh ? ITEM_CHAOS_HIGH : ITEM_CHAOS;

    nValue = ITEM_GetChaosValueRate(pItem) + UTIL_PlayDice(anRate[0], anRate[1], 2);
    ITEM_SetValueBits(pItem, 15, 8, Clamp(nValue, anRate[2], anRate[3]));
    nValue = UTIL_PlayDice(anLevel[0], anLevel[1], 2);
    ITEM_SetValueBits(pItem, 7, 0, Clamp(nValue, anLevel[2], anLevel[3]));
    return 1;
}

/* 0x1bfa78 size 188 */
int ITEMSYSTEM_CanRestoreChaos(const ITEM *pItem)
{
    return ITEM_IsRealEquip(pItem) && ITEM_IsChaos(pItem);
}

/* 0x1bfb34 size 120 */
int ITEMSYSTEM_RestoreChaos(ITEM *pItem)
{
    if (!ITEMSYSTEM_CanRestoreChaos(pItem))
        return 0;
    pItem->nEnchant &= (uint16_t)~ITEM_CHAOS_MASK;
    ITEM_SetValueBits(pItem, 15, 8, 100);
    ITEM_SetValueBits(pItem, 7, 0, 0);
    return 1;
}

/* ---- changing grade and options ------------------------------------------------- */
/* 0x1bf6a4 size 396 */
int ITEMSYSTEM_CanUpgradeGrade(const ITEM *pItem)
{
    return ITEM_IsRealEquip(pItem) && IsWeaponOrArmour(pItem) && !IsUnchangeable(pItem) &&
           ITEM_GetGrade(pItem) < 11;
}

/* 0x1bf830 size 276 */
int ITEMSYSTEM_CanChangeOption(const ITEM *pItem)
{
    return ITEM_IsRealEquip(pItem) && !IsUnchangeable(pItem) &&
           !(ITEM_GetData(pItem)->nFlags & ITEMDATA_FIXEDOPTION);
}

/* 0x1bf944 size 308: Rolls the options again. The original keeps only the first jewel. */
int ITEMSYSTEM_ChangeOption(ITEM *pItem)
{
    const ITEMOPT *pOption;
    int nKind = ITEMOPT_KIND_ITEM, nOptionID = 0, nValue = 0;
    int nTrait, nTraitLevel; /* PORT */

    if (!ITEMSYSTEM_CanChangeOption(pItem))
        return 0;
    nTrait = ARMORTRAIT_FromItem(pItem, &nTraitLevel);
    for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        if (ITEMOPT_GetKind(pOption) == ITEMOPT_KIND_JEWEL) {
            nKind = ITEMOPT_GetKind(pOption);
            nOptionID = ITEMOPT_GetID(pOption);
            nValue = pOption->nValue;
            break;
        }
    }
    ITEMOPTPOOL_FreeList(pItem->pOption);
    pItem->pOption = NULL;
    ITEMSYSTEM_MakeOption(pItem);
    if (pItem->pOption == NULL)
        ITEMSYSTEM_MakeOptionEx(pItem, UTIL_PlayDice(1, 3, 2), -1);
    if (nKind != ITEMOPT_KIND_ITEM)
        ITEM_AddOptionEx(pItem, nKind, nOptionID, nValue);
    if (nTrait >= 0) /* PORT */
        ARMORTRAIT_Put(pItem, nTrait, nTraitLevel);
    return 1;
}

/* ---- the legendary sword ---------------------------------------------------------- */
/* 0x1be454 size 208: Nothing calls it. The original takes a struct whose +8 is the character. */
void ITEMSYSTEM_AppearSwordMaster(CHAR *pChar)
{
    CHAR *pMaster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, MONSTER_SWORDMASTER);
    int   x, y;

    if (pMaster == NULL) /* PORT: the original crashes */
        return;
    if (!CHAR_FindCharacterLocation(pChar, PLAYER_pActivePlayer, pChar->nDirection, 32, 48, &x, &y)) {
        x = pChar->nX;
        y = pChar->nY;
    }
    pMaster->nX = (int16_t)x;
    pMaster->nY = (int16_t)y;
    CHAR_SetSituation(pMaster, CHAR_STATE_FADE_IN);
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_SWORDMASTER, 0, NULL, 0);
}

/* 0x1be524 size 600: The hero pulls at the sword PLAYER_pNearNPC */
void ITEMSYSTEM_ProcessLegendSword(void)
{
    static const uint8_t s_anStat[3] = { CHAR_STAT_STR, CHAR_STAT_DEX, CHAR_STAT_INT };
    CHAR *pSword = PLAYER_pNearNPC;
    ITEM *pItem = NULL;
    int   anParam[2];
    int   nText = TEXTDATA_SWORD_FAILED;
    int   nLevel;

    if (!INVEN_IsHavingEmptySlot(1, 0)) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_INVENTORY_FULL, 0, NULL, 0);
        return;
    }
    if (PLAYER_pActivePlayer == NULL || pSword == NULL)
        return;
    CHAR_SetSituation(pSword, CHAR_STATE_FADE_OUT);
    nLevel = MAPINFOBASE_GET(MAP_nID)->nLevel;
    anParam[0] = CHAR_GetStat(PLAYER_pActivePlayer, s_anStat[MATH_GetRandom(1, 3) - 1]);
    anParam[1] = nLevel;
    if (MATH_GetRandom(1, 99) < CAL_CalculateExpress(EXPRESS_LEGENDSWORD_CHANCE, anParam, 2)) {
        int nGrade = ITEMSYSTEM_GenerateGrade(6);

        /* The original compares a grade with 3 as if it were a rarity. */
        if (nGrade == 3) {
            pItem = ITEMSYSTEM_MakeUnique(nLevel);
            nText = TEXTDATA_SWORD_UNIQUE;
        } else {
            int nMin, nMax;

            ITEMSYSTEM_GetEquipMinLevel(nLevel, &nMin, &nMax);
            pItem = ITEMSYSTEM_MakeEquipDetail(ITEMMAKE_WEAPON, nMin, nMax, nGrade, -1);
            if (pItem != NULL)
                ITEMSYSTEM_ApplySocket(pItem);
            nText = TEXTDATA_SWORD_WEAPON;
        }
        if (pItem == NULL)
            nText = TEXTDATA_SWORD_FAILED;
    }
    if (pItem != NULL) {
        SOUNDSYSTEM_Play(SOUND_GOT_ITEM);
        UnlockAchievement("CgkI18jg34wPEAIQGg");
        if (!INVEN_SaveItem(pItem))
            MAPITEMSYSTEM_Add(pItem, pSword->nX, pSword->nY);
    }
    UIPopupMsg_CreateOKFromTextData(nText, 0, NULL, 0);
}

/* ---- sealed books, boxes, packs ------------------------------------------------------ */
/* 0x1be9e0 size 160 */
int ITEMSYSTEM_ReleaseSealed(int nItemID)
{
    int   nText = TEXTDATA_CANNOT_USE;
    ITEM *pItem;

    if (ITEMSYSTEM_IsSealed(nItemID) && (pItem = ITEMSYSTEM_ReleaseSealedSkillBook(nItemID)) != NULL) {
        if (INVEN_SaveItem(pItem))
            return 1;
        ITEMPOOL_Free(pItem);
        nText = TEXTDATA_INVENTORY_FULL;
    }
    UIPopupMsg_CreateOKFromTextData(nText, 0, NULL, 0);
    return 0;
}

/* 0x1bea80 size 596: A skill book for one class */
ITEM *ITEMSYSTEM_ReleaseSealedSkillBook(int nItemID)
{
    int   anRow[128];
    int   nCount = 0;
    int   nClass = InRange(nItemID, ITEMID_SEALED_FIRST + 1, 5) ? nItemID - ITEMID_SEALED_FIRST : 0;
    int   i;
    ITEM *pItem;

    if (ITEMDATABASE_nRecordCount <= ITEMID_SKILLBOOK)
        return NULL;
    pItem = ITEMPOOL_Allocate();
    if (pItem == NULL)
        return NULL;
    pItem->nUID = APPINFO_AllocateItemUID();
    ITEM_SetID(pItem, ITEMID_SKILLBOOK);
    ITEM_SetGrade(pItem, ITEM_GRADE_NORMAL);
    for (i = 0; i < SKILLTRAINBASE_nRecordCount && nCount < 128; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);

        if (pTrain->nClass == nClass && pTrain->nMaxLevel != 0)
            anRow[nCount++] = i;
    }
    if (nCount > 0 && ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, ITEMOPT_ID_SKILL,
                                       anRow[MATH_GetRandom(0, nCount - 1)]))
        return pItem;
    ITEMPOOL_Free(pItem);
    return NULL;
}

/* A random grade of a random rarity, for boxes (inline in the original) */
static int GenerateBoxGrade(void)
{
    int nRandom = MATH_GetRandom(0, 999);
    int nSum = 0;
    int nRarity, nGrade, nOffset;

    /* PORT: both loops run past the table in the original when nothing fits */
    for (nRarity = 0; nRarity < ITEMRARITYGRADEBASE_nRecordCount - 1; nRarity++) {
        nSum += ITEMRARITYGRADEBASE_GET(nRarity)->nBoxWeight;
        if (nRandom < nSum)
            break;
    }
    nOffset = MATH_GetRandom(0, 2);
    for (nGrade = 0; nGrade < ITEMGRADEBASE_nRecordCount - 1; nGrade++) {
        if (ITEMGRADEBASE_GET(nGrade)->nRarity == nRarity)
            break;
    }
    return nGrade + nOffset;
}

/* 0x1bedf8 size 732 */
int ITEMSYSTEM_OpenItemBox(int nItemID)
{
    int   nFirst = -1, nCount = 0, nSum = 0;
    int   nRandom, nGrade, nContent = -1, i;
    ITEM *pItem;

    for (i = 0; i < OPENITEMBOXBASE_nRecordCount; i++) {
        if (OPENITEMBOXBASE_GET(i)->nBoxItemID == nItemID) {
            if (nCount == 0)
                nFirst = i;
            nCount++;
        }
    }
    nRandom = MATH_GetRandom(0, 999);
    for (i = nFirst; i < nFirst + nCount; i++) {
        nSum += OPENITEMBOXBASE_GET(i)->nWeight;
        if (nRandom < nSum) {
            nContent = OPENITEMBOXBASE_GET(i)->nItemID;
            break;
        }
    }
    if (nContent < 0) /* PORT: the original goes on with the row number as item */
        return 0;
    pItem = ITEMSYSTEM_CreateItem(nContent);
    if (pItem == NULL)
        return 0;
    nGrade = ITEMDATABASE_GET(nContent)->nGrade;
    ITEM_SetGrade(pItem, nGrade < 0 ? GenerateBoxGrade() : nGrade);
    ITEMSYSTEM_MakeOption(pItem);
    ITEMSYSTEM_ApplySocket(pItem);
    if (!INVEN_SaveItem(pItem)) {
        ITEMPOOL_Free(pItem);
        return 0;
    }
    return 1;
}

#define PACK_ITEM_MAX 20 /* single items in one pack */

/* 0x1bf15c size 1120 */
int ITEMSYSTEM_ProcessUnpack(int nItemID)
{
    ITEM *apItem[PACK_ITEM_MAX];
    int   nItems = 0, nSlots = 0;
    int   bFailed = 0;
    int   i, n;

    for (i = 0; i < ITEMPACKBASE_nRecordCount; i++) {
        const ITEMPACKBASE_Record *pPack = ITEMPACKBASE_GET(i);

        if (pPack->nPackItemID == nItemID)
            nSlots += ITEMDATABASE_IsStack(pPack->nItemID) ? 1 : pPack->nCount;
    }
    if (!INVEN_IsHavingEmptySlot(nSlots, (ITEMDATA_GetClass(ITEMDATABASE_GET(nItemID))->nFlags &
                                          ITEMCLASS_QUEST) != 0)) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_ROOM_FOR_PACK, 0, NULL, 0);
        return 0;
    }
    for (i = 0; i < ITEMPACKBASE_nRecordCount && !bFailed; i++) {
        const ITEMPACKBASE_Record *pPack = ITEMPACKBASE_GET(i);
        int bStack;

        if (pPack->nPackItemID != nItemID)
            continue;
        bStack = ITEMDATABASE_IsStack(pPack->nItemID);
        for (n = 0; n < (bStack ? 1 : pPack->nCount); n++) {
            ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(pPack->nItemID);

            if (pItem != NULL && bStack)
                ITEM_SetCount(pItem, pPack->nCount);
            if (pItem == NULL || (!bStack && nItems >= PACK_ITEM_MAX) || !INVEN_SaveItem(pItem)) {
                if (pItem != NULL)
                    ITEMPOOL_Free(pItem);
                bFailed = 1;
                break;
            }
            if (!bStack)
                apItem[nItems++] = pItem;
        }
    }
    if (!bFailed)
        return 1;

    /* take back what was put in; i is one past the row that failed */
    for (n = 0; n < i - 1; n++) {
        const ITEMPACKBASE_Record *pPack = ITEMPACKBASE_GET(n);

        if (pPack->nPackItemID == nItemID && ITEMDATABASE_IsStack(pPack->nItemID))
            INVEN_RemoveItemData(pPack->nItemID, pPack->nCount);
    }
    for (n = 0; n < nItems; n++)
        INVEN_RemoveItem(apItem[n]);
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_CANNOT_USE, 0, NULL, 0);
    return 0;
}

/* ---- DROPSYSTEM ------------------------------------------------------------------------ */
/* 0x1a8d64 size 4 */
void DROPSYSTEM_Create(void)
{
}

/* 0x1a8d68 size 4 */
void DROPSYSTEM_Destroy(void)
{
}
