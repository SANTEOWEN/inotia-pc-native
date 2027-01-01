/* mixsystem.c - MIXSYSTEM_*: see mixsystem.h. */
#include "game/item/mixsystem.h"

#include <string.h>

#include "game/core/mem.h"
#include "game/char/element.h"
#include "game/event/trial.h"
#include "game/item/item_extern.h"
#include "game/sys/cal.h"
#include "game/sys/flurry.h"

#define CONST_CHAOS_RATE_MAX      8 /* CONSTBASE rows */
#define CONST_CHAOS_HIGH_RATE_MAX 0xc

int64_t *MIXSYSTEM_pRecipeList;
int      MIXSYSTEM_nRecipeListCount;
uint8_t *MIXSYSTEM_pRecipeBook;

static int IsRecipe(int nRecipe)
{
    return nRecipe >= 0 && nRecipe < RECIPEBASE_nRecordCount;
}

static int CountTab(int nTab)
{
    int nCount = 0;
    int i;

    for (i = 0; i < RECIPEBASE_nRecordCount; i++)
        nCount += RECIPEBASE_GET(i)->nFlags >> nTab & 1;
    return nCount;
}

/* PORT: the first recipe of the book. The original counts from the end of the table, but that of trial.h
 * comes behind them */
static int GetBookStart(void)
{
    int i = 0;

    while (i < RECIPEBASE_nRecordCount && !(RECIPEBASE_GET(i)->nFlags & RECIPE_BOOK))
        i++;
    return i;
}

/* 0x1cdbc8 size 1600 */
int MIXSYSTEM_CalcRecipeListCount(int nTab)
{
    int nCount = 0;
    int i;

    if (nTab != MIXSYSTEM_TAB_BOOK)
        return MIXSYSTEM_GetRecipeCount(nTab);
    for (i = 0; i < MIXSYSTEM_GetRecipeBookSize() * 8; i++)
        nCount += MIXSYSTEM_pRecipeBook[i >> 3] >> (i & 7) & 1;
    return nCount;
}

/* 0x1ce208 size 656 */
void MIXSYSTEM_MakeRecipeList(int nTab, int nCategory, int64_t *pList, int nMax)
{
    int nCount = 0;
    int i;

    if (nTab == MIXSYSTEM_TAB_BOOK) {
        int nFirst = GetBookStart();

        for (i = 0; i < MIXSYSTEM_GetRecipeBookSize() * 8 && nCount < nMax; i++) {
            if (MIXSYSTEM_pRecipeBook[i >> 3] >> (i & 7) & 1)
                pList[nCount++] = nFirst + i;
        }
        return;
    }
    for (i = 0; i < RECIPEBASE_nRecordCount && nCount < nMax; i++) {
        const RECIPEBASE_Record *pRecipe = RECIPEBASE_GET(i);

        if ((nTab == MIXSYSTEM_TAB_ALL || (pRecipe->nFlags >> nTab & 1)) &&
            pRecipe->nCategory <= nCategory)
            pList[nCount++] = i;
    }
}

/* 0x1ce498 size 160 */
int MIXSYSTEM_GetRecipeCount(int nTab)
{
    return nTab == MIXSYSTEM_TAB_ALL ? RECIPEBASE_nRecordCount : CountTab(nTab);
}

/* 0x1ce538 size 168: The count takes no notice of nCategory: the rows it leaves out are garbage at the
 * end of the list in the original. PORT: they are -1. */
int MIXSYSTEM_CreateRecipeList(int nTab, int nCategory)
{
    int i;

    if (RECIPEBASE_nRecordCount == 0)
        return 0;
    if (MIXSYSTEM_pRecipeList != NULL) {
        MEM_Free(MIXSYSTEM_pRecipeList);
        MIXSYSTEM_pRecipeList = NULL;
        MIXSYSTEM_nRecipeListCount = 0;
    }
    MIXSYSTEM_nRecipeListCount = MIXSYSTEM_CalcRecipeListCount(nTab);
    if (MIXSYSTEM_nRecipeListCount < 1)
        return 0;
    MIXSYSTEM_pRecipeList =
        (int64_t *)MEM_Malloc((size_t)MIXSYSTEM_nRecipeListCount * sizeof(int64_t));
    if (MIXSYSTEM_pRecipeList == NULL)
        return 0;
    for (i = 0; i < MIXSYSTEM_nRecipeListCount; i++)
        MIXSYSTEM_pRecipeList[i] = -1;
    MIXSYSTEM_MakeRecipeList(nTab, nCategory, MIXSYSTEM_pRecipeList, MIXSYSTEM_nRecipeListCount);
    return 1;
}

/* 0x1ce5e0 size 92 */
int MIXSYSTEM_IsNeedEuip(int nRecipe)
{
    return IsRecipe(nRecipe) && (RECIPEBASE_GET(nRecipe)->nFlags & RECIPE_NEED_EQUIP);
}

/* 0x1ce63c size 256 */
int MIXSYSTEM_GetResultItemCount(int nRecipe, const MIXSTUFFSLOT *pSlot)
{
    int nCount = 0;
    int i;

    for (i = 0; i < RECIPEBASE_GET(nRecipe)->nStuffCount; i++) {
        int nTimes;

        if (pSlot[i].nNeed == 0)
            continue;
        nTimes = pSlot[i].nHave / pSlot[i].nNeed;
        if (nTimes == 0)
            return 0;
        if (nCount == 0 || nTimes < nCount)
            nCount = nTimes;
    }
    if (MIXSYSTEM_IsNeedEuip(nRecipe) && nCount != 0)
        nCount = 1;
    return nCount > ITEM_STACK_MAX ? ITEM_STACK_MAX : nCount;
}

/* 0x1ce73c size 236 */
int64_t MIXSYSTEM_GetCost(int nRecipe, const ITEM *pItem)
{
    int nLevel = 0;

    if (!IsRecipe(nRecipe))
        return -1;
    if (MIXSYSTEM_IsNeedEuip(nRecipe)) {
        if (pItem == NULL)
            return -1;
        nLevel = ITEM_GetAbilityLevel(pItem);
    }
    return CAL_CalculateText(RECIPEBASE_GET(nRecipe)->nCostExpr, &nLevel, 1);
}

/* 0x1ce828 size 800 */
int MIXSYSTEM_CheckMixture(int nRecipe, const ITEM *pItem)
{
    int nFlags;

    if (!MIXSYSTEM_IsNeedEuip(nRecipe))
        return MIXCHECK_OK;
    if (pItem == NULL)
        return MIXCHECK_NO_EQUIP;
    nFlags = ITEM_GetClass(pItem)->nFlags;
    if (TRIAL_GetRecipeElement(nRecipe) >= 0) /* PORT */
        return !(nFlags & ITEMCLASS_WEAPON) ? MIXCHECK_NOT_WEAPON : ELEMENT_FromItem(pItem) >= 0 ? MIXCHECK_HAS_ELEMENT : MIXCHECK_OK;
    switch (nRecipe) {
    case RECIPE_SOCKET:
        if (!(nFlags & ITEMCLASS_EQUIP))
            return MIXCHECK_NOT_EQUIP;
        return ITEM_GetSocketCount(pItem) > 0 ? MIXCHECK_HAS_SOCKET : MIXCHECK_OK;
    case RECIPE_CHAOS_HIGH:
        if (!(nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)))
            return MIXCHECK_NOT_ARMED;
        if (!(pItem->nEnchant & ITEM_CHAOS))
            return MIXCHECK_NO_CHAOS;
        if (!(pItem->nEnchant & ITEM_CHAOS_HIGH))
            return MIXCHECK_OK;
        return ITEM_GetChaosValueRate(pItem) >= CONSTBASE_GET(CONST_CHAOS_HIGH_RATE_MAX)->nValue
                   ? MIXCHECK_CHAOS_LIMIT
                   : MIXCHECK_OK;
    case RECIPE_CHAOS:
        if (!(nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)))
            return MIXCHECK_NOT_ARMED;
        if (pItem->nEnchant & ITEM_CHAOS_HIGH)
            return MIXCHECK_HIGH_CHAOS;
        return ITEM_GetChaosValueRate(pItem) >= CONSTBASE_GET(CONST_CHAOS_RATE_MAX)->nValue
                   ? MIXCHECK_CHAOS_LIMIT
                   : MIXCHECK_OK;
    default:
        return MIXCHECK_OK;
    }
}

/* 0x1ceb48 size 268 */
int MIXSYSTEM_MakeItem(int nRecipe, ITEM **ppItem)
{
    if (MIXSYSTEM_IsNeedEuip(nRecipe)) {
        int bDone = 1;

        if (TRIAL_GetRecipeElement(nRecipe) >= 0) /* PORT */
            bDone = TRIAL_MakeWeapon(*ppItem, TRIAL_GetRecipeElement(nRecipe));
        else if (nRecipe == RECIPE_SOCKET)
            bDone = ITEMSYSTEM_ApplySocketForMixure(*ppItem);
        else if (nRecipe == RECIPE_CHAOS || nRecipe == RECIPE_CHAOS_HIGH)
            bDone = ITEMSYSTEM_MakeChaos(*ppItem, nRecipe == RECIPE_CHAOS_HIGH);
        if (!bDone)
            return 1;
    } else {
        ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(RECIPEBASE_GET(nRecipe)->nResultItem);

        if (pItem == NULL)
            return 1;
        *ppItem = pItem;
    }
    Flurry_EventItemMix();
    return 0;
}

static const MIXTUREBASE_Record *GetStuff(int nRecipe, int nIndex)
{
    if (!IsRecipe(nRecipe) || nIndex < 0 || nIndex >= RECIPEBASE_GET(nRecipe)->nStuffCount)
        return NULL;
    return MIXTUREBASE_GET(RECIPEBASE_GET(nRecipe)->nStuffStart + nIndex);
}

/* 0x1cec54 size 200 */
int MIXSYSTEM_GetStuffItem(int nRecipe, int nIndex)
{
    const MIXTUREBASE_Record *pStuff = GetStuff(nRecipe, nIndex);

    return pStuff != NULL ? pStuff->nItemID : -1;
}

/* 0x1ced1c size 204 */
int MIXSYSTEM_GetStuffCount(int nRecipe, int nIndex)
{
    const MIXTUREBASE_Record *pStuff = GetStuff(nRecipe, nIndex);

    return pStuff != NULL ? pStuff->nCount : -1;
}

/* 0x1cede8 size 552 */
void MIXSYSTEM_MakeStuffSlot(int nRecipe, MIXSTUFFSLOT *pSlot)
{
    int i;

    if (!IsRecipe(nRecipe) || pSlot == NULL)
        return;
    for (i = 0; i < RECIPEBASE_GET(nRecipe)->nStuffCount; i++) {
        pSlot[i].nItemID = -1;
        pSlot[i].nHave = 0;
        pSlot[i].nNeed = 0;
        pSlot[i].unk_8 = 0;
        if (MIXSYSTEM_GetStuffCount(nRecipe, i) == 0)
            continue;
        pSlot[i].nItemID = MIXSYSTEM_GetStuffItem(nRecipe, i);
        pSlot[i].nNeed = (uint16_t)MIXSYSTEM_GetStuffCount(nRecipe, i);
        pSlot[i].nHave = (uint16_t)INVEN_GetItemCount(pSlot[i].nItemID);
    }
}

/* 0x1cf010 size 116 */
void MIXSYSTEM_UseStuff(int nRecipe, const MIXSTUFFSLOT *pSlot)
{
    int i;

    for (i = 0; i < RECIPEBASE_GET(nRecipe)->nStuffCount; i++) {
        if (pSlot[i].nNeed != 0)
            INVEN_RemoveItemData(pSlot[i].nItemID, pSlot[i].nNeed);
    }
}

/* ---- the recipe book ------------------------------------------------------------- */
/* 0x1cf084 size 140 */
int MIXSYSTEM_GetRecipeBookSize(void)
{
    return (CountTab(MIXSYSTEM_TAB_BOOK) + 7) >> 3;
}

/* 0x1cf110 size 160 */
void MIXSYSTEM_Initialize(void)
{
    if (MIXSYSTEM_pRecipeBook != NULL) /* PORT: not checked in the original */
        memset(MIXSYSTEM_pRecipeBook, 0, (size_t)MIXSYSTEM_GetRecipeBookSize());
}

/* 0x1cf1b0 size 268 */
void MIXSYSTEM_Create(void)
{
    MIXSYSTEM_pRecipeBook = (uint8_t *)MEM_Malloc((size_t)MIXSYSTEM_GetRecipeBookSize());
    MIXSYSTEM_Initialize();
}

/* 0x1cf2bc size 48 */
void MIXSYSTEM_Destroy(void)
{
    if (MIXSYSTEM_pRecipeBook != NULL) {
        MEM_Free(MIXSYSTEM_pRecipeBook);
        MIXSYSTEM_pRecipeBook = NULL;
    }
}

/* PORT */
int MIXSYSTEM_IsInRecipeBook(int nRecipe)
{
    const int nBit = nRecipe - GetBookStart();

    return MIXSYSTEM_pRecipeBook != NULL && nBit >= 0 && nBit >> 3 < MIXSYSTEM_GetRecipeBookSize() &&
           (MIXSYSTEM_pRecipeBook[nBit >> 3] >> (nBit & 7) & 1);
}

/* 0x1cf2ec size 316 */
int MIXSYSTEM_AddRecipeBook(int nRecipe)
{
    int nBit = nRecipe - GetBookStart();

    if (!(RECIPEBASE_GET(nRecipe)->nFlags & RECIPE_BOOK))
        return 0;
    if (nBit < 0 || nBit >> 3 >= MIXSYSTEM_GetRecipeBookSize() ||
        (MIXSYSTEM_pRecipeBook[nBit >> 3] >> (nBit & 7) & 1))
        return 0;
    MIXSYSTEM_pRecipeBook[nBit >> 3] |= (uint8_t)(1 << (nBit & 7));
    return 1;
}
