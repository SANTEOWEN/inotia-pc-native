/* item.c - ITEM_*, ITEMDATA_*, ITEMDATABASE_*: what an item is worth. Drawing
 * is in item_draw.c. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/item/item.h"
#include "game/char/char.h"
#include "game/char/fairy.h"
#include "game/event/materialseller.h"
#include "game/event/npc.h"
#include "game/item/item_extern.h"
#include "game/shop/dealsystem.h"
#include "game/sys/cal.h"
#include "game/sys/memorytext.h"

enum { /* EXPRESSBASE rows */
    EXPRESS_PRICE_SELL   = 0xf,
    EXPRESS_PRICE_WEAPON = 0x10, /* damage, level */
    EXPRESS_PRICE_ARMOUR = 0x11, /* defense, level */
    EXPRESS_PRICE_OTHER  = 0x12  /* number of options, level */
};

enum { /* SYMBOLBASE rows */
    SYMBOL_BROKEN          = 0x47,
    SYMBOL_NONE            = 0x4f,
    SYMBOL_SPEED_FASTEST   = 0x69, /* up to 7 frames, then one row per frame.. */
    SYMBOL_SPEED_SLOWEST   = 0x6f  /* ..13 and more */
};

enum { /* MERCENARYGROUPSKILLBASE rows */
    GROUPSKILL_SELL = 0x7b, /* 3% more */
    GROUPSKILL_BUY  = 0x83  /* 2% less */
};

static const char *GetSymbolText(int nSymbol)
{
    return MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText);
}

/* ---- ITEMDATA --------------------------------------------------------------- */
/* 0x1b7444 size 148 */
int ITEMSTATICBASE_FindValue(int nItemID)
{
    int i;

    for (i = 0; i < ITEMSTATICBASE_nRecordCount; i++) {
        if (ITEMSTATICBASE_GET(i)->nItemID == nItemID)
            return ITEMSTATICBASE_GET(i)->nValue;
    }
    return 0;
}

#define ITEMCLASSID_QUEST 0x22
#define ITEMCLASSID_ACCESSORY 0x11 /* ..0x13 */
#define ITEMCLASSID_RECOVER 0x16   /* ..0x17: buff items */

/* 0x1b75a8 size 68 */
int ITEMDATA_IsNoSell(const ITEMDATABASE_Record *pData)
{
    return pData->nItemClass == ITEMCLASSID_QUEST || (pData->nFlags & ITEMDATA_NOSELL) != 0;
}

/* 0x1b75ec size 40 */
int ITEMDATA_IsAccessory(const ITEMDATABASE_Record *pData)
{
    return pData->nItemClass >= ITEMCLASSID_ACCESSORY && pData->nItemClass < ITEMCLASSID_ACCESSORY + 3;
}

/* 0x1b7614 size 36 */
int ITEMDATA_IsUse(const ITEMDATABASE_Record *pData)
{
    return (pData->nItemClass & ~1) == ITEMCLASSID_RECOVER;
}

/* 0x1b7638 size 96 */
int ITEMDATABASE_IsNoSell(int nItemID)
{
    return ITEMDATA_IsNoSell(ITEMDATABASE_GET(nItemID));
}

/* PORT: besides what the table lets stack also mercenary emblems, lamps and boxes. They
 * are all alike: the class that is rolled for an emblem (ITEM.nValue bits 0-7) is never
 * looked at, MERCENARYSYSTEM_MakeMercenary goes by the item id. Not so jewels, skill
 * books and bags. */
int ITEMDATABASE_IsStack(int nItemID)
{
    return (ITEMDATABASE_GET(nItemID)->nFlags & ITEMDATA_STACK) != 0 || ITEMSYSTEM_IsMercenarySeal(nItemID) ||
           nItemID == ITEMID_LAMP || ITEMSYSTEM_IsItemBox(nItemID);
}

/* 0x1b7698 size 72 */
int ITEMDATABASE_IsAccessory(int nItemID)
{
    return ITEMDATA_IsAccessory(ITEMDATABASE_GET(nItemID));
}

/* 0x1b76e0 size 88 */
int ITEMDATABASE_IsUse(int nItemID)
{
    return ITEMSYSTEM_IsReviveScroll(nItemID) || ITEMDATA_IsUse(ITEMDATABASE_GET(nItemID));
}

/* ---- ITEM --------------------------------------------------------------------- */
static int ITEM_HasClass(const ITEM *pItem, int nClassFlag)
{
    return (ITEM_GetClass(pItem)->nFlags & nClassFlag) != 0;
}

/* 0x1b78f8 size 180 */
int ITEM_IsRealEquip(const ITEM *pItem)
{
    return pItem != NULL && ITEM_HasClass(pItem, ITEMCLASS_EQUIP) &&
           ITEM_GetCount(pItem) >= ITEM_CONDITION_OK;
}

/* 0x1b79ac size 180 */
int ITEM_IsRealBroken(const ITEM *pItem)
{
    return pItem != NULL && ITEM_HasClass(pItem, ITEMCLASS_EQUIP) &&
           ITEM_GetCount(pItem) < ITEM_CONDITION_OK;
}

/* 0x1b7a60 size 244 */
int ITEM_GetAbilityLevel(const ITEM *pItem)
{
    /* the original asks whether it is broken and does the same either way */
    if (pItem == NULL)
        return 0;
    if (ITEM_HasClass(pItem, ITEMCLASS_EQUIP) && ITEM_GetItemLevel(pItem) > 0) /* PORT: offline */
        return ITEM_GetItemLevel(pItem);
    return ITEM_GetData(pItem)->nLevel;
}

/* 0x1b7b90 size 244 */
int ITEM_GetEquipLevel(const ITEM *pItem)
{
    int nLevel;

    if (pItem == NULL)
        return 0;
    nLevel = ITEM_GetAbilityLevel(pItem); /* PORT: offline, that of ITEMDATABASE */
    if (ITEM_IsChaos(pItem)) {
        int nChaos = nLevel + ITEM_GetChaosLevel(pItem);

        /* chaos cannot lift an item above level 100 */
        nLevel = nLevel <= 100 && nChaos > 100 ? 100 : nChaos;
    }
    if (nLevel < 0)
        return 0;
    return nLevel > CHAR_LEVEL_MAX ? CHAR_LEVEL_MAX : nLevel; /* PORT: 105 in the original */
}

/* 0x1b7cc0 size 56 */
int ITEM_GetChaosLevel(const ITEM *pItem)
{
    return ITEM_IsChaos(pItem) ? (int8_t)ITEM_GetValueBits(pItem, 7, 0) : 0;
}

/* 0x1b7cf8 size 36 */
int ITEM_GetChaosValueRate(const ITEM *pItem)
{
    return ITEM_IsChaos(pItem) ? ITEM_GetValueBits(pItem, 15, 8) : 100;
}

/* Damage and defense: percentage of the value at the item's level, plus the value
 * at the level with the grade's bonus */
static int ITEM_CalculateAbility(const ITEM *pItem, int nExprText)
{
    const ITEMGRADEBASE_Record *pGrade = ITEM_GetGradeData(pItem);
    int nLevel = ITEM_GetAbilityLevel(pItem); /* PORT: offline, that of ITEMDATABASE */
    int nGradeLevel = nLevel + pGrade->nLevelBonus;
    int nValue;

    if (nGradeLevel < 1)
        nGradeLevel = 1;
    nValue = CAL_CalculateText(nExprText, &nLevel, 1) * pGrade->nPercentBonus / 100 +
             CAL_CalculateText(nExprText, &nGradeLevel, 1);
    if (ITEM_GetCount(pItem) >= ITEM_CONDITION_OK) {
        nValue = ITEMSYSTEM_ApplyEnchantValue(nValue, pItem);
        nValue = ITEMSYSTEM_ApplyChaosValue(nValue, ITEM_GetChaosValueRate(pItem));
        if (nValue < 1)
            nValue = 1;
    }
    return nValue;
}

/* 0x1b7d1c size 716 */
int ITEM_GetDamage(const ITEM *pItem)
{
    if (pItem == NULL || !ITEM_HasClass(pItem, ITEMCLASS_WEAPON))
        return 0;
    return ITEM_CalculateAbility(pItem, ITEM_GetClass(pItem)->nDamageExpr);
}

/* 0x1b8114 size 64 */
int ITEM_GetMagicDamage(const ITEM *pItem)
{
    return ITEM_GetDamage(pItem) * pItem->nMagicRate / 100;
}

/* 0x1b8154 size 716 */
int ITEM_GetDefense(const ITEM *pItem)
{
    if (pItem == NULL || !ITEM_HasClass(pItem, ITEMCLASS_ARMOUR))
        return 0;
    return ITEM_CalculateAbility(pItem, ITEM_GetClass(pItem)->nDefenseExpr);
}

/* 0x1b8420 size 236 */
int ITEM_GetAttackFrame(const ITEM *pItem)
{
    if (pItem == NULL || !ITEM_HasClass(pItem, ITEMCLASS_WEAPON))
        return -1;
    return ITEM_GetClass(pItem)->nAttackFrame;
}

/* 0x1b850c size 112 */
const char *ITEM_GetAttackFrameDesc(const ITEM *pItem)
{
    int nFrame = ITEM_GetAttackFrame(pItem);

    if (nFrame < 0)
        return GetSymbolText(SYMBOL_NONE);
    if (nFrame <= 7)
        return GetSymbolText(SYMBOL_SPEED_FASTEST);
    if (nFrame >= 13)
        return GetSymbolText(SYMBOL_SPEED_SLOWEST);
    return GetSymbolText(SYMBOL_SPEED_FASTEST + nFrame - 7);
}

/* 0x1b857c size 8 */
int ITEM_GetOptionValue(const ITEM *pItem, const ITEMOPT *pOption)
{
    (void)pItem;
    return pOption->nValue;
}

/* 0x1b8584 size 76 */
void ITEM_Initialize(ITEM *pItem)
{
    pItem->nUID = 0;
    pItem->nInfo = 0;
    pItem->pOption = NULL;
    pItem->nMagicRate = 0;
    pItem->nSocket = 0;
    pItem->nEnchant = 0;
    pItem->nValue = 0;
    ITEM_SetValueBits(pItem, 15, 8, 100); /* chaos rate */
}

/* 0x1b85d0 size 376 */
int ITEM_AddOptionEx(ITEM *pItem, int nKind, int nOptionID, int nValue)
{
    ITEMOPT *pOption = NULL;
    int      bNew;

    if (pItem == NULL || nOptionID < 0)
        return 0;
    if (nKind == ITEMOPT_KIND_ITEM) {
        /* this also finds the option of a jewel with the same id */
        for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
            if (ITEMOPT_GetID(pOption) == nOptionID)
                break;
        }
    }
    bNew = pOption == NULL;
    if (bNew) {
        pOption = ITEMOPTPOOL_Allocate();
        if (pOption == NULL)
            return 0;
    }
    pOption->nInfo = (uint16_t)UTIL_SetBitValue(pOption->nInfo, 15, 13, nKind);
    pOption->nInfo = (uint16_t)UTIL_SetBitValue(pOption->nInfo, 6, 0, nOptionID);
    pOption->nValue = (int16_t)nValue;
    if (bNew)
        ITEMOPTPOOL_AddTail(&pItem->pOption, pOption);
    return 1;
}

/* 0x1b8748 size 36 */
int ITEM_GetOptionCount(const ITEM *pItem)
{
    const ITEMOPT *pOption;
    int            nCount = 0;

    for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext)
        nCount++;
    return nCount;
}

/* 0x1b876c size 120 */
int ITEM_GetCumulateCount(const ITEM *pItem)
{
    if (pItem == NULL)
        return 0;
    return ITEMDATABASE_IsStack(ITEM_GetID(pItem)) ? ITEM_GetCount(pItem) : 1;
}

/* 0x1b87e4 size 284 */
int ITEM_GetIconImage(const ITEM *pItem)
{
    if (pItem == NULL)
        return 0;
    return ITEM_IsRealBroken(pItem) ? ITEM_GetClass(pItem)->nIconImage : ITEM_GetData(pItem)->nIcon;
}

/* The bound of the original's sprintf calls is what its callers pass. */
#define ITEM_NAME_SIZE 256

/* 0x1b90bc size 888 */
char *ITEM_GetName(const ITEM *pItem, char *szOut)
{
    const char *szGrade = NULL;
    int         nEnchant = 0;
    int         nLength = 0;

    if (pItem == NULL || szOut == NULL)
        return szOut;
    if (DEALSYSTEM_IsFairy(pItem)) { /* PORT */
        snprintf(szOut, ITEM_NAME_SIZE, "%s", FAIRY_GetInfo(FAIRY_GOLD)->szName);
        return szOut;
    }
    if (ITEM_IsRealBroken(pItem)) {
        snprintf(szOut, ITEM_NAME_SIZE, "%s%s", MEMORYTEXT_GetText(ITEM_GetClass(pItem)->nNameText),
                 GetSymbolText(SYMBOL_BROKEN));
        return szOut;
    }
    if (ITEM_HasClass(pItem, ITEMCLASS_EQUIP) &&
        ITEM_HasClass(pItem, ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)) {
        if (ITEM_GetGrade(pItem) != ITEM_GRADE_NORMAL) {
            const ITEMGRADEBASE_Record *pGrade = ITEM_GetGradeData(pItem);

            szGrade = MEMORYTEXT_GetText(ITEM_HasClass(pItem, ITEMCLASS_WEAPON) ? pGrade->nNameText
                                                                                : pGrade->nPrefixText);
        }
        nEnchant = ITEM_GetEnchantLevel(pItem);
    }
    if (szGrade != NULL && szGrade[0] != '\0')
        nLength = snprintf(szOut, ITEM_NAME_SIZE, "%s ", szGrade);
    nLength += snprintf(szOut + nLength, (size_t)(ITEM_NAME_SIZE - nLength), "%s",
                        MEMORYTEXT_GetText(ITEM_GetData(pItem)->nNameText));
    if (nEnchant > 0)
        snprintf(szOut + nLength, (size_t)(ITEM_NAME_SIZE - nLength), "+%d", nEnchant);
    return szOut;
}

/* ---- prices ------------------------------------------------------------------- */
static int ITEM_GetPriceExpress(const ITEM *pItem)
{
    if (ITEM_HasClass(pItem, ITEMCLASS_WEAPON))
        return EXPRESS_PRICE_WEAPON;
    if (ITEM_HasClass(pItem, ITEMCLASS_ARMOUR))
        return EXPRESS_PRICE_ARMOUR;
    return EXPRESS_PRICE_OTHER;
}

/* 0x1b96a8 size 620 */
int64_t ITEM_GetPrice(const ITEM *pItem)
{
    const ITEMDATABASE_Record *pData;
    int     anParam[2];
    int     nExpress;
    int64_t nPrice;

    if (pItem == NULL)
        return 0;
    pData = ITEM_GetData(pItem);
    if (!ITEM_HasClass(pItem, ITEMCLASS_EQUIP))
        return pData->nPrice;
    if (pData->nFlags & ITEMDATA_NOSELL)
        return 0;
    nExpress = ITEM_GetPriceExpress(pItem);
    if (nExpress == EXPRESS_PRICE_WEAPON)
        anParam[0] = ITEM_GetDamage(pItem);
    else if (nExpress == EXPRESS_PRICE_ARMOUR)
        anParam[0] = ITEM_GetDefense(pItem);
    else
        anParam[0] = ITEM_GetOptionCount(pItem);
    anParam[1] = ITEM_GetAbilityLevel(pItem);
    nPrice = CAL_CalculateExpress(nExpress, anParam, 2);
    if ((pData->nFlags & ITEMDATA_PRECIOUS) && ITEM_GetItemLevel(pItem) == 0) /* PORT: offline, second check */
        nPrice = nPrice * 8 + 30000;
    return nPrice;
}

/* 0x1b9914 size 808 */
int64_t ITEM_GetBuyPrice(const ITEM *pItem)
{
    int64_t nPrice = ITEM_GetPrice(pItem);

    if (DEALSYSTEM_IsFairy(pItem)) /* PORT */
        return FAIRY_PRICE;
    if (pItem != NULL && DEALSYSTEM_GetOfflinePrice(ITEM_GetID(pItem)) > 0) /* PORT: offline */
        nPrice = DEALSYSTEM_GetOfflinePrice(ITEM_GetID(pItem));
    if (MATERIALSELLER_GetPrice(pItem) > 0) /* PORT */
        nPrice = MATERIALSELLER_GetPrice(pItem);
    if (ITEM_IsRealBroken(pItem)) {
        /* what is inside is a surprise: the price goes by the hero's level */
        const ITEMCLASSBASE_Record *pClass = ITEM_GetClass(pItem);
        int nLevel = PLAYER_pMainPlayer->nLevel;
        int nExpress = ITEM_GetPriceExpress(pItem);
        int anParam[2];

        if (nExpress == EXPRESS_PRICE_WEAPON)
            anParam[0] = CAL_CalculateText(pClass->nDamageExpr, &nLevel, 1);
        else if (nExpress == EXPRESS_PRICE_ARMOUR)
            anParam[0] = CAL_CalculateText(pClass->nDefenseExpr, &nLevel, 1);
        else
            anParam[0] = 1;
        anParam[1] = nLevel;
        nPrice = (int64_t)CAL_CalculateExpress(nExpress, anParam, 2) * 2;
    } else if (PLAYER_pNearNPC != NULL && PLAYER_pNearNPC->nType == CHAR_TYPE_NPC) {
        int nFunc = NPCSYSTEM_GetFuncID(PLAYER_pNearNPC->nID);

        if (nFunc >= 0)
            nPrice = nPrice * NPCFUNCBASE_GET(nFunc)->nPriceRate / 100;
    }
    if (DEALSYSTEM_IsMerchandise()) /* PORT: at half the price; ITEM_GetSellPrice is 2/11 of it */
        nPrice = (nPrice + 1) / 2;
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(GROUPSKILL_BUY, 0))
        nPrice -= nPrice / 2 / 25;
    return nPrice;
}

/* 0x1b9c3c size 204 */
int64_t ITEM_GetSellPrice(const ITEM *pItem)
{
    int nPrice = (int)ITEM_GetPrice(pItem);

    if (nPrice == 0)
        return 0;
    nPrice = CAL_CalculateExpress(EXPRESS_PRICE_SELL, &nPrice, 1);
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(GROUPSKILL_SELL, 0))
        nPrice += nPrice * 3 / 100;
    return nPrice;
}

/* 0x1b9d08 size 8 */
int ITEM_GetRepairPrice(const ITEM *pItem)
{
    (void)pItem;
    return 50;
}
