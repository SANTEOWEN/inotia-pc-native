/* itemsystem_shopgear.c - PORT: offline. The equipment that was only sold for gems
 * now falls from bosses (CHARSYSTEM_DropItem), with values that are rolled. Nothing here is in the
 * original.
 *
 * Bought, these things were epic from the first level on, with fixed options at
 * their best and 12 or 15 enchants. A dropped one is made like other equipment:
 * its level is near that of the monster, its grade is one of the ordinary good
 * ones and its options are random. */
#include <stddef.h>

#include "game/item/item.h"
#include "game/sys/cal.h"
#include "game/sys/math.h"

/* Twelve kinds of equipment, each with seven items for rising levels */
#define GEAR_FIRST      790
#define GEAR_KINDS      12
#define GEAR_TIERS      7
#define GEAR_CLOAK      874  /* the thirteenth kind, one item for all levels */
#define GEAR_FINAL      1012 /* one more for each of the six kinds of weapons */
#define GEAR_FINAL_LAST 1017

#define ITEMLEVEL_MAX 127 /* what the field holds */

#define GOOD_RARITY_CHANCE  30 /* percent that are of the higher rarity */
#define EXTRA_OPTION_CHANCE 25

#define EXPRESS_ENCHANT_COUNT 0x17 /* as in itemsystem_make.c */

int ITEMSYSTEM_IsShopGear(int nItemID)
{
    return (nItemID >= GEAR_FIRST && nItemID <= GEAR_CLOAK) || (nItemID >= GEAR_FINAL && nItemID <= GEAR_FINAL_LAST);
}

/* The last weapon of the same class as nItemID, -1 for armour */
static int shopgear_FindFinal(int nItemID)
{
    for (int i = GEAR_FINAL; i <= GEAR_FINAL_LAST; i++) {
        if (ITEMDATABASE_GET(i)->nItemClass == ITEMDATABASE_GET(nItemID)->nItemClass)
            return i;
    }
    return -1;
}

/* One of the kinds, in the best version that nLevel allows */
static int shopgear_Pick(int nLevel)
{
    const int nKind = MATH_GetRandom(0, GEAR_KINDS);
    const int nFirst = GEAR_FIRST + nKind * GEAR_TIERS;
    int nTier = GEAR_TIERS - 1;
    int nFinal;

    if (nKind == GEAR_KINDS)
        return GEAR_CLOAK;
    while (nTier > 0 && ITEMDATABASE_GET(nFirst + nTier)->nLevel > nLevel)
        nTier--;
    nFinal = shopgear_FindFinal(nFirst + nTier);
    if (nFinal >= 0 && ITEMDATABASE_GET(nFinal)->nLevel <= nLevel && MATH_GetRandom(0, 1))
        return nFinal;
    return nFirst + nTier;
}

/* How often it can be enchanted, as ITEMSYSTEM_ApplyDurability does it */
static void shopgear_SetEnchantCount(ITEM *pItem, int nLevel)
{
    const int nMax = CAL_CalculateExpress(EXPRESS_ENCHANT_COUNT, &nLevel, 1);
    int nCount = MATH_GetRandom(1, nMax);

    nCount += MATH_GetRandom(1, nMax) + 1;
    pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 5, 2, nCount);
}

/* nLevel: of the monster */
ITEM *ITEMSYSTEM_MakeShopGear(int nLevel)
{
    const int nRarity = MATH_GetRandom(1, 100) <= GOOD_RARITY_CHANCE ? 2 : 1;
    int nMin, nMax, nItemLevel, nCount;
    ITEM *pItem;

    ITEMSYSTEM_GetEquipMinLevel(nLevel, &nMin, &nMax);
    nItemLevel = MATH_GetRandom(nMin, nMax);
    if (nItemLevel > ITEMLEVEL_MAX)
        nItemLevel = ITEMLEVEL_MAX;
    pItem = ITEMSYSTEM_CreateItem(shopgear_Pick(nItemLevel));
    if (pItem == NULL)
        return NULL;
    ITEM_SetItemLevel(pItem, nItemLevel);
    ITEM_SetGrade(pItem, ITEMSYSTEM_GenerateGradeOfRarity(nRarity));
    shopgear_SetEnchantCount(pItem, nItemLevel);

    ITEMOPTPOOL_FreeList(pItem->pOption); /* the fixed ones */
    pItem->pOption = NULL;
    nCount = ITEMRARITYGRADEBASE_GET(nRarity)->nOptionCount;
    if (MATH_GetRandom(1, 100) <= EXTRA_OPTION_CHANCE)
        nCount++;
    ITEMSYSTEM_MakeOptionEx(pItem, nCount, nItemLevel);
    ITEMSYSTEM_ApplySocket(pItem);
    return pItem;
}
