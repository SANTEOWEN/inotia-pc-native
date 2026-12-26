/* itemsystem_make.c - the part of ITEMSYSTEM_* that makes items: creation, copies,
 * random grades, sockets and options, and the pickers for drops and shops. */
#include <stddef.h>

#include "game/core/appinfo.h"
#include "game/item/item.h"
#include "game/item/item_extern.h"
#include "game/item/mixsystem.h"
#include "game/sys/cal.h"
#include "game/sys/math.h"

enum { /* EXPRESSBASE rows */
    EXPRESS_SOCKET_CHANCE = 0xc,
    EXPRESS_DROP_COUNT    = 0x13, /* monster level, item level */
    EXPRESS_ENCHANT_COUNT = 0x17
};

#define OPTINFO_NEVER 2 /* ITEMOPTINFOBASE.nFlags */
#define GROUPSKILL_LEGENDSWORD 0x7a

#define GRADE_FIRST_FIXED 10 /* grades from here on come only with their items */
#define GRADE_UNIQUE      10
#define GRADE_EPIC_LAST   14
#define RARITY_UNIQUE     3
#define RARITY_EPIC       4

/* ---- creation ------------------------------------------------------------------- */
/* n is what a formula gave; half of it to all of it */
static int RandomFromHalf(int n)
{
    int nLow = n >> 1;

    if (n < 2)
        nLow = n = 1;
    return MATH_GetRandom(nLow, n);
}

static void AddStaticOptions(ITEM *pItem, int nItemID)
{
    int nLevel = ITEM_GetAbilityLevel(pItem);
    int i;

    for (i = 0; i < ITEMSTATICOPTBASE_nRecordCount; i++) {
        const ITEMSTATICOPTBASE_Record *pOption = ITEMSTATICOPTBASE_GET(i);
        int nValue;

        if (pOption->nItemID != nItemID)
            continue;
        nValue = CAL_CalculateText(ITEMOPTINFOBASE_GET(pOption->nOptionID)->nValueExpr, &nLevel, 1);
        if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_TWOHANDED)
            nValue = nValue * 180 / 100;
        if (nValue < 1)
            nValue = 1;
        nValue = MATH_GetRandom(nValue * pOption->nValue1 / 100 + nValue,
                                nValue * pOption->nValue2 / 100 + nValue);
        ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, pOption->nOptionID, nValue);
    }
}

static void RollSealClass(ITEM *pItem)
{
    ITEM_SetValueBits(pItem, 7, 0, MATH_GetRandom(0, CHARCLASSBASE_nRecordCount - 1));
}

/* 0x1ba11c size 1588 */
ITEM *ITEMSYSTEM_CreateItem(int nItemID)
{
    const ITEMDATABASE_Record  *pData;
    const ITEMCLASSBASE_Record *pClass;
    ITEM *pItem;
    int   nValue;

    if (nItemID < 0 || nItemID >= ITEMDATABASE_nRecordCount)
        return NULL;
    pItem = ITEMPOOL_Allocate();
    if (pItem == NULL)
        return NULL;
    pItem->nUID = APPINFO_AllocateItemUID();
    pItem->nInfo = (uint16_t)UTIL_SetBitValue(pItem->nInfo, 15, 6, nItemID);
    pData = ITEMDATABASE_GET(nItemID);
    pClass = ITEMDATA_GetClass(pData);

    nValue = ITEMSTATICBASE_FindValue(nItemID);
    if (nValue != 0)
        ITEM_SetValueBits(pItem, 24, 0, nValue);
    if (pClass->nFlags & ITEMCLASS_EQUIP) {
        ITEM_SetCount(pItem, ITEM_CONDITION_OK);
        if (pClass->nFlags & ITEMCLASS_WEAPON) {
            int nRate = MATH_GetRandom(pClass->nMagicRateMin, pClass->nMagicRateMax);

            nRate += MATH_GetRandom(pClass->nMagicRateMin, pClass->nMagicRateMax);
            pItem->nMagicRate = (uint8_t)(nRate >> 1);
        }
        ITEMSYSTEM_ApplyGrade(pItem, -1);
        ITEMSYSTEM_ApplyDurability(pItem);
    } else {
        ITEM_SetGrade(pItem, ITEM_GRADE_NORMAL);
    }
    if (ITEMSYSTEM_IsMercenarySeal(nItemID))
        RollSealClass(pItem);
    if (nItemID == ITEMID_SKILLBOOK && !ITEMSYSTEM_MakeSkillBook(pItem)) {
        ITEMPOOL_Free(pItem);
        return NULL;
    }
    if (pData->nFlags & ITEMDATA_FIXEDOPTION)
        AddStaticOptions(pItem, nItemID);
    if (pData->nFlags & ITEMDATA_STACK)
        ITEM_SetCount(pItem, 1);
    return pItem;
}

/* 0x1ba750 size 248 */
void ITEMSYSTEM_ApplyGrade(ITEM *pItem, int nKind)
{
    int nGrade = ITEM_GRADE_NORMAL;

    if (pItem == NULL)
        return;
    if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP) {
        nGrade = ITEM_GetData(pItem)->nGrade;
        if (nGrade < 0 || nGrade >= ITEM_GRADE_COUNT)
            nGrade = ITEMSYSTEM_GenerateGrade(nKind);
    }
    ITEM_SetGrade(pItem, nGrade);
}

/* 0x1ba848 size 520: The name is the original's: once this was the durability */
void ITEMSYSTEM_ApplyDurability(ITEM *pItem)
{
    const ITEMDATABASE_Record *pData;
    int nCount;

    if (pItem == NULL || !(ITEM_GetClass(pItem)->nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)))
        return;
    pData = ITEM_GetData(pItem);
    if (pData->nFlags & ITEMDATA_PRECIOUS) {
        nCount = pData->nGrade == GRADE_EPIC_LAST ? 15 : 12;
    } else {
        int nLevel = pData->nLevel;
        int nMax = CAL_CalculateExpress(EXPRESS_ENCHANT_COUNT, &nLevel, 1);

        nCount = MATH_GetRandom(1, nMax);
        nCount += MATH_GetRandom(1, nMax) + 1;
    }
    pItem->nEnchant = (uint16_t)UTIL_SetBitValue(pItem->nEnchant, 5, 2, nCount);
}

/* 0x1baa70 size 348 */
int ITEMSYSTEM_MakeSkillBook(ITEM *pItem)
{
    int anRow[128];
    int nCount = 0;
    int i;

    if (pItem == NULL)
        return 0;
    for (i = 0; i < SKILLTRAINBASE_nRecordCount && nCount < 128; i++) {
        if (SKILLTRAINBASE_GET(i)->nMaxLevel != 0)
            anRow[nCount++] = i;
    }
    if (nCount == 0)
        return 0;
    return ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, ITEMOPT_ID_SKILL,
                            anRow[MATH_GetRandom(0, nCount - 1)]);
}

/* 0x1babcc size 236 */
ITEM *ITEMSYSTEM_CreatePerfectItem(int nItemID)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(nItemID);

    if (pItem == NULL)
        return NULL;
    if (ITEMSYSTEM_IsJewel(nItemID)) {
        if (!ITEMSYSTEM_MakeJewel(pItem)) {
            ITEMPOOL_Free(pItem);
            return NULL;
        }
    } else if (ITEMSYSTEM_IsMercenarySeal(nItemID)) {
        RollSealClass(pItem);
    }
    return pItem;
}

static int IsJewelOption(const ITEMOPTINFOBASE_Record *pInfo, int nLevel)
{
    return !(pInfo->nFlags & OPTINFO_NEVER) && pInfo->nMinLevel <= nLevel &&
           (pInfo->nKind == 0 || pInfo->nKind == 1);
}

/* 0x1bacc8 size 820 */
int ITEMSYSTEM_MakeJewel(ITEM *pItem)
{
    const ITEMDATABASE_Record *pData;
    int nLevel, nCount = 0, nPick, i;

    if (pItem == NULL) /* PORT: the original reads address 8 */
        return 0;
    pData = ITEM_GetData(pItem);
    nLevel = MATH_GetRandom(pData->nLevel, pData->nLevelMax);
    for (i = 0; i < ITEMOPTINFOBASE_nRecordCount; i++) {
        if (IsJewelOption(ITEMOPTINFOBASE_GET(i), nLevel))
            nCount++;
    }
    if (nCount == 0)
        return 0;
    nPick = MATH_GetRandom(0, nCount - 1);
    for (i = 0; i < ITEMOPTINFOBASE_nRecordCount; i++) {
        if (IsJewelOption(ITEMOPTINFOBASE_GET(i), nLevel) && nPick-- == 0)
            break;
    }
    ITEM_SetValueBits(pItem, 23, 18, i);
    ITEM_SetValueBits(pItem, 17, 11, nLevel);
    ITEM_SetValueBits(pItem, 10, 0, ITEMSYSTEM_GetJewelOptionValue(i, nLevel));
    return 1;
}

/* 0x1bc67c size 148 */
int ITEMSYSTEM_GetJewelOptionValue(int nOptionID, int nLevel)
{
    return RandomFromHalf(
        CAL_CalculateText(ITEMOPTINFOBASE_GET(nOptionID)->nValueExpr, &nLevel, 1));
}

/* 0x1bb37c size 44 */
ITEM *ITEMSYSTEM_MakeMoney(int64_t nMoney)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(ITEM_MONEY);

    if (pItem != NULL)
        pItem->nValue = nMoney;
    return pItem;
}

/* PORT: does the item teach the recipe of this ITEMMIXLINKBASE row, and is it new? */
static int IsNewRecipe(int nRow, int nItemID)
{
    const ITEMMIXLINKBASE_Record *pLink = ITEMMIXLINKBASE_GET(nRow);

    return pLink->nItemID == nItemID && !MIXSYSTEM_IsInRecipeBook(pLink->nRecipeID);
}

/* PORT: a scroll that has nothing left to teach */
int ITEMSYSTEM_IsSpentRecipe(int nItemID)
{
    int bRecipe = 0;

    for (int i = 0; i < ITEMMIXLINKBASE_nRecordCount; i++) {
        if (IsNewRecipe(i, nItemID))
            return 0;
        bRecipe |= ITEMMIXLINKBASE_GET(i)->nItemID == nItemID;
    }
    return bRecipe;
}

/* 0x1baffc size 272. PORT: one that the player does not know yet, -1 when there is none;
 * the original picks among all, so that a scroll often taught nothing. */
int ITEMSYSTEM_DecideRecipeID(int nItemID)
{
    int nCount = 0, nPick, i;

    for (i = 0; i < ITEMMIXLINKBASE_nRecordCount; i++) {
        if (IsNewRecipe(i, nItemID))
            nCount++;
    }
    if (nCount == 0)
        return -1;
    nPick = MATH_GetRandom(0, nCount - 1);
    for (i = 0; i < ITEMMIXLINKBASE_nRecordCount; i++) {
        if (IsNewRecipe(i, nItemID) && nPick-- == 0)
            return ITEMMIXLINKBASE_GET(i)->nRecipeID;
    }
    return -1;
}

/* ---- copies ---------------------------------------------------------------------- */
/* 0x1bb23c size 320 */
ITEM *ITEMSYSTEM_Copy(const ITEM *pItem)
{
    const ITEMOPT *pOption;
    ITEM *pCopy;

    if (pItem == NULL)
        return NULL;
    pCopy = ITEMPOOL_Allocate();
    if (pCopy == NULL)
        return NULL;
    *pCopy = *pItem;
    pCopy->pOption = NULL;
    for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        ITEMOPT *pNew = ITEMOPTPOOL_Allocate();

        if (pNew == NULL) {
            /* PORT: the original frees pItem here, which its caller still has */
            ITEMPOOL_Free(pCopy);
            return NULL;
        }
        *pNew = *pOption;
        ITEMOPTPOOL_AddTail(&pCopy->pOption, pNew);
    }
    return pCopy;
}

/* 0x1bb208 size 52 */
ITEM *ITEMSYSTEM_CopyAsNewUID(const ITEM *pItem)
{
    ITEM *pCopy = ITEMSYSTEM_Copy(pItem);

    if (pCopy != NULL)
        pCopy->nUID = APPINFO_AllocateItemUID();
    return pCopy;
}

/* 0x1bb10c size 252 */
ITEM *ITEMSYSTEM_Divide(ITEM *pItem, int nCount)
{
    ITEM *pCopy;

    if (pItem == NULL || nCount < 0 || !(ITEM_GetData(pItem)->nFlags & ITEMDATA_STACK) ||
        ITEM_GetCount(pItem) <= nCount)
        return NULL;
    pCopy = ITEMSYSTEM_CopyAsNewUID(pItem);
    if (pCopy != NULL) {
        ITEM_SetCount(pItem, ITEM_GetCount(pItem) - nCount);
        ITEM_SetCount(pCopy, nCount);
    }
    return pCopy;
}

/* ---- grade, sockets, options --------------------------------------------------------- */
static int GetRarityWeight(int nKind, int nRarity)
{
    const ITEMRARITYGRADEBASE_Record *pRarity = ITEMRARITYGRADEBASE_GET(nRarity);

    switch (nKind) {
    case 4:
        return pRarity->nWeight7;
    case 6:
        return pRarity->nWeight11;
    case 7:
        return pRarity->nWeight9;
    default:
        return pRarity->nWeight3;
    }
}

static int GetGradeWeight(int nKind, int nGrade)
{
    const ITEMGRADEBASE_Record *pGrade = ITEMGRADEBASE_GET(nGrade);

    switch (nKind) {
    case 4:
        return pGrade->nWeight9;
    case 6:
        return pGrade->nWeight11;
    default:
        return pGrade->nWeight7;
    }
}

/* A grade of the rarity (inlined, name invented) */
static int RollGrade(int nKind, int nRarity)
{
    const int nRandom = MATH_GetRandom(0, 999);
    int nSum = 0;
    int i;

    for (i = 0; i < ITEMGRADEBASE_nRecordCount; i++) {
        if (ITEMGRADEBASE_GET(i)->nRarity != nRarity)
            continue;
        nSum += GetGradeWeight(nKind, i);
        if (nRandom < nSum)
            return i;
    }
    return ITEM_GRADE_NORMAL;
}

int ITEMSYSTEM_GenerateGradeOfRarity(int nRarity)
{
    return RollGrade(0, nRarity);
}

/* 0x1bbdac size 1212 */
int ITEMSYSTEM_GenerateGrade(int nKind)
{
    int nRandom = MATH_GetRandom(0, 999);
    int nRarity = 0;
    int nSum = 0;

    if (nKind != 0 && nKind != 4 && nKind != 6 && nKind != 7)
        return ITEM_GRADE_NORMAL;

    /* A sum that equals nRandom also ends the search, one row further. */
    while (nSum < nRandom && nRarity < ITEMRARITYGRADEBASE_nRecordCount) {
        nSum += GetRarityWeight(nKind, nRarity);
        if (nKind == 6 && MERCENARYGROUPSKILLSYSTEM_CheckCondition(GROUPSKILL_LEGENDSWORD, 0)) {
            if (nRarity == 0)
                nSum -= 50;
            else if (nRarity == RARITY_UNIQUE)
                nSum += 30;
        }
        if (nRandom < nSum)
            break;
        nRarity++;
    }
    return RollGrade(nKind, nRarity);
}

/* Chance in percent of 1, 2, 3 and 4 sockets (0xad7e0) */
static const int s_anSocketChance[4] = { 35, 30, 20, 15 };

static void RollSocket(ITEM *pItem, int nMax)
{
    int nRandom = MATH_GetRandom(0, 99);
    int nSum = 0;
    int i;

    for (i = 0; i < nMax && i < 4; i++) {
        nSum += s_anSocketChance[i];
        if (nRandom < nSum) {
            pItem->nSocket = (uint8_t)UTIL_SetBitValue(pItem->nSocket, 7, 4, i + 1);
            return;
        }
    }
}

/* 0x1bc268 size 392 */
void ITEMSYSTEM_ApplySocket(ITEM *pItem)
{
    int nRandom;

    if (pItem == NULL)
        return;
    nRandom = MATH_GetRandom(0, 99);
    if (nRandom < CAL_CalculateExpress(EXPRESS_SOCKET_CHANCE, NULL, 0))
        RollSocket(pItem, ITEMRARITYGRADEBASE_GET(ITEMSYSTEM_GetRarity(pItem))->nSocketCount);
}

/* 0x1bc3f0 size 344 */
int ITEMSYSTEM_ApplySocketForMixure(ITEM *pItem)
{
    int nRarity;

    if (pItem == NULL)
        return 0;
    nRarity = ITEMSYSTEM_GetRarity(pItem);
    if (nRarity == 0)
        RollSocket(pItem, ITEMRARITYGRADEBASE_GET(nRarity)->nSocketCountMix);
    else
        pItem->nSocket = (uint8_t)UTIL_SetBitValue(pItem->nSocket, 7, 4, 1);
    return 1;
}

/* 0x1bc548 size 308 */
int ITEMSYSTEM_MakeOption(ITEM *pItem)
{
    int nCount;

    if (pItem == NULL)
        return 0;
    if (ITEM_GetData(pItem)->nFlags & ITEMDATA_FIXEDOPTION)
        return 1;
    nCount = ITEMRARITYGRADEBASE_GET(ITEMSYSTEM_GetRarity(pItem))->nOptionCount;
    if (ITEMDATA_IsAccessory(ITEM_GetData(pItem)))
        nCount++;
    return nCount == 0 || ITEMSYSTEM_MakeOptionEx(pItem, nCount, -1);
}

/* 0x1bd4bc size 420 */
int ITEMSYSTEM_GetOptionValue(int nOptionID, int nLevel, int nMultiple, const ITEM *pItem)
{
    int nValue;

    if (nOptionID < 0 || nMultiple < 1 || nOptionID >= ITEMOPTINFOBASE_nRecordCount)
        return 0;
    nValue = CAL_CalculateText(ITEMOPTINFOBASE_GET(nOptionID)->nValueExpr, &nLevel, 1);
    if (nMultiple > 1)
        nValue = nValue * (110 - 10 * nMultiple) / 100;
    if (pItem != NULL && (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_TWOHANDED))
        nValue = nValue * 180 / 100;
    return RandomFromHalf(nValue);
}

#define OPTION_CANDIDATE_MAX 48
#define OPTION_ROLL_MAX      8 /* PORT: the original has no check for the 8 its arrays hold */

/* 0x1bd0b0 size 1036 */
int ITEMSYSTEM_MakeOptionEx(ITEM *pItem, int nCount, int nLevel)
{
    int16_t anCandidate[OPTION_CANDIDATE_MAX];
    int     anOption[OPTION_ROLL_MAX];
    int     anMultiple[OPTION_ROLL_MAX];
    int     nCandidates = 0;
    int     nClass, i, j;

    if (pItem == NULL || nCount < 1)
        return 0;
    if (nLevel < 0)
        nLevel = ITEM_GetAbilityLevel(pItem);
    nClass = ITEM_GetData(pItem)->nItemClass & 0x1f;
    for (i = 0; i < ITEMOPTINFOBASE_nRecordCount && nCandidates < OPTION_CANDIDATE_MAX; i++) {
        const ITEMOPTINFOBASE_Record *pInfo = ITEMOPTINFOBASE_GET(i);

        if (!(pInfo->nFlags & OPTINFO_NEVER) && pInfo->nMinLevel <= nLevel &&
            (pInfo->nItemClassMask >> nClass & 1) &&
            CAL_CalculateText(pInfo->nValueExpr, &nLevel, 1) > 0)
            anCandidate[nCandidates++] = (int16_t)i;
    }
    if (nCount > nCandidates)
        nCount = nCandidates;
    if (nCount > OPTION_ROLL_MAX)
        nCount = OPTION_ROLL_MAX;
    if (nCount < 1)
        return 1;

    if (nLevel < 51 || MATH_GetRandom(1, 100) < 61) {
        /* all different */
        for (i = 0; i < nCount; i++) {
            do {
                anOption[i] = anCandidate[MATH_GetRandom(0, nCandidates - 1)];
                for (j = 0; j < i && anOption[j] != anOption[i]; j++)
                    ;
            } while (j < i);
            anMultiple[i] = 1;
        }
    } else {
        /* the same may come again; the earlier ones then lose 10% each time, and
         * as they all go to one option of the item, the last one counts */
        for (i = 0; i < nCount; i++) {
            anOption[i] = anCandidate[MATH_GetRandom(0, nCandidates - 1)];
            anMultiple[i] = 1;
            for (j = 0; j < i; j++) {
                if (anOption[j] == anOption[i])
                    anMultiple[j]++;
            }
        }
    }
    for (i = 0; i < nCount; i++)
        ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, anOption[i],
                         ITEMSYSTEM_GetOptionValue(anOption[i], nLevel, anMultiple[i], pItem));
    return 1;
}

/* ---- random equipment ------------------------------------------------------------------ */
/* 0x1bb3a8 size 164 */
void ITEMSYSTEM_GetEquipMinLevel(int nLevel, int *pnMin, int *pnMax)
{
    int nLow = nLevel < 10 ? 1 : nLevel * 3 / 5;
    int nMiddle = MATH_GetRandom(nLow, nLevel);

    nMiddle = (nMiddle + MATH_GetRandom(nLow, nLevel)) / 2;
    *pnMin = MATH_Max(nMiddle, 6) - 5;
    *pnMax = MATH_Max(nMiddle + 2, *pnMin);
}

/* PORT: no monster of the original is above this level, and ordinary equipment ends at 100.
 * For the bosses that BOSSRESCALE lifts to 120 more of the draws would find nothing. */
#define EQUIP_SOURCE_LEVEL_MAX 107

/* 0x1bb44c size 200 */
ITEM *ITEMSYSTEM_MakeEquip(int nLevel, int nGrade, int nKind)
{
    int nMin, nMax;

    if (nLevel > EQUIP_SOURCE_LEVEL_MAX)
        nLevel = EQUIP_SOURCE_LEVEL_MAX;
    ITEMSYSTEM_GetEquipMinLevel(nLevel, &nMin, &nMax);
    return ITEMSYSTEM_MakeEquipEx(nMin, nMax, nGrade, nKind);
}

/* 0x1bb514 size 96 */
ITEM *ITEMSYSTEM_MakeEquipEx(int nMinLevel, int nMaxLevel, int nGrade, int nKind)
{
    int nRandom = MATH_GetRandom(0, 99);
    int nType = nRandom < 20 ? ITEMMAKE_WEAPON : nRandom < 70 ? ITEMMAKE_ARMOUR : ITEMMAKE_ACCESSORY;

    return ITEMSYSTEM_MakeEquipDetail(nType, nMinLevel, nMaxLevel, nGrade, nKind);
}

#define EQUIP_CANDIDATE_MAX 64

/* 0x1bb574 size 912 */
ITEM *ITEMSYSTEM_MakeEquipDetail(int nType, int nMinLevel, int nMaxLevel, int nGrade, int nKind)
{
    uint16_t anCandidate[EQUIP_CANDIDATE_MAX];
    int      nCandidates = 0;
    int      i;
    ITEM    *pItem;

    if (nMaxLevel < 1 || nMinLevel < 1 || nMaxLevel < nMinLevel ||
        (nGrade >= GRADE_FIRST_FIXED && nGrade < ITEM_GRADE_COUNT))
        return NULL;
    for (i = 0; i < ITEMDATABASE_nRecordCount && nCandidates < EQUIP_CANDIDATE_MAX; i++) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(i);
        int bFits;

        if (pData->nDropLevel < nMinLevel || pData->nDropLevel > nMaxLevel ||
            pData->nGrade >= GRADE_FIRST_FIXED || (pData->nClassMask & ITEMDATA_NODROP))
            continue;
        switch (nType) {
        case ITEMMAKE_WEAPON:
            bFits = (ITEMDATA_GetClass(pData)->nFlags & ITEMCLASS_WEAPON) != 0;
            break;
        case ITEMMAKE_ARMOUR:
            bFits = (ITEMDATA_GetClass(pData)->nFlags & ITEMCLASS_ARMOUR) != 0;
            break;
        case ITEMMAKE_ACCESSORY:
            bFits = ITEMDATA_IsAccessory(pData);
            break;
        default:
            bFits = 0;
            break;
        }
        if (bFits)
            anCandidate[nCandidates++] = (uint16_t)i;
    }
    if (nCandidates == 0)
        return NULL;
    pItem = ITEMSYSTEM_CreateItem(anCandidate[MATH_GetRandom(0, nCandidates - 1)]);
    if (pItem == NULL) /* PORT: the original crashes when the pool is used up */
        return NULL;
    if (nGrade >= 0)
        ITEM_SetGrade(pItem, nGrade);
    else if (nKind >= 0)
        ITEMSYSTEM_ApplyGrade(pItem, nKind);
    else
        ITEM_SetGrade(pItem, ITEM_GRADE_NORMAL);
    ITEMSYSTEM_MakeOption(pItem);
    return pItem;
}

/* An item whose fixed grade has this rarity, not above nLevel */
static int IsRarityItem(int nItemID, int nRarity, int nLevel)
{
    const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(nItemID);

    if (!ITEMSYSTEM_IsFixedRarityGrade(nItemID, nRarity) || (pData->nClassMask & ITEMDATA_NODROP))
        return 0;
    if (ITEMDATA_GetClass(pData)->nFlags & ITEMCLASS_EQUIP)
        return pData->nLevel <= nLevel;
    return pData->nDropLevel <= nLevel;
}

static ITEM *CreateRarityItem(int nRarity, int nLevel)
{
    int nCount = 0, nPick, i;

    for (i = 0; i < ITEMDATABASE_nRecordCount; i++)
        nCount += IsRarityItem(i, nRarity, nLevel);
    if (nCount == 0)
        return NULL;
    nPick = MATH_GetRandom(0, nCount - 1);
    for (i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        if (IsRarityItem(i, nRarity, nLevel) && nPick-- == 0)
            break;
    }
    return ITEMSYSTEM_CreateItem(i);
}

/* 0x1bc91c size 720 */
ITEM *ITEMSYSTEM_MakeUnique(int nLevel)
{
    ITEM *pItem = CreateRarityItem(RARITY_UNIQUE, nLevel);

    if (pItem != NULL) {
        ITEM_SetGrade(pItem, GRADE_UNIQUE);
        ITEMSYSTEM_MakeOption(pItem);
    }
    return pItem;
}

/* 0x1bcc78 size 740 */
ITEM *ITEMSYSTEM_MakeEpic(int nLevel)
{
    ITEM *pItem = CreateRarityItem(RARITY_EPIC, nLevel);

    if (pItem != NULL) {
        ITEM_SetGrade(pItem, ITEM_GetData(pItem)->nGrade);
        ITEMSYSTEM_MakeOption(pItem);
    }
    return pItem;
}

/* ---- DROPINFOBASE lists ------------------------------------------------------------------- */
enum { /* DROPDETAILINFOBASE.nFlags */
    DROPDETAIL_GROUP_FIRST = 1, /* a group: of its rows the first one the level allows */
    DROPDETAIL_GROUP_LAST  = 2,
    DROPDETAIL_COUNT       = 4, /* a stack */
    DROPDETAIL_GROUP       = 8
};

static int GetDetailLevel(const DROPDETAILINFOBASE_Record *pDetail)
{
    return ITEMDATABASE_GET(pDetail->nItemID)->nDropLevel;
}

/* 0x1bb904 size 864 */
ITEM *ITEMSYSTEM_MakeItem(int nDropInfo, int nKind, int nLevel)
{
    int nEnd, nRandom, nSum = 0, i;

    if (nDropInfo < 0 || nDropInfo >= DROPINFOBASE_nRecordCount)
        return NULL;
    i = DROPINFOBASE_GET(nDropInfo)->nDetailStart;
    nEnd = i + DROPINFOBASE_GET(nDropInfo)->nDetailCount;
    nRandom = MATH_GetRandom(0, 9999);
    for (; i < nEnd; i++) {
        const DROPDETAILINFOBASE_Record *pDetail = DROPDETAILINFOBASE_GET(i);
        ITEM *pItem;

        if (pDetail->nKind != nKind)
            continue;
        if (pDetail->nFlags & DROPDETAIL_GROUP) {
            if (!(pDetail->nFlags & DROPDETAIL_GROUP_FIRST))
                continue;
            while (i < nEnd && GetDetailLevel(DROPDETAILINFOBASE_GET(i)) > nLevel &&
                   !(DROPDETAILINFOBASE_GET(i)->nFlags & DROPDETAIL_GROUP_LAST))
                i++;
        }
        nSum += pDetail->nWeight; /* the group's weight stands in its first row */
        if (nRandom >= nSum)
            continue;
        if (i >= nEnd) /* PORT: the original looks at the row behind the list */
            return NULL;
        pDetail = DROPDETAILINFOBASE_GET(i);
        if (GetDetailLevel(pDetail) > nLevel)
            return NULL;
        pItem = ITEMSYSTEM_CreatePerfectItem(pDetail->nItemID);
        if (pItem != NULL && (pDetail->nFlags & DROPDETAIL_COUNT) &&
            (ITEM_GetData(pItem)->nFlags & ITEMDATA_STACK)) {
            int anParam[2];

            anParam[0] = nLevel;
            anParam[1] = GetDetailLevel(pDetail);
            ITEM_SetCount(pItem, CAL_CalculateExpress(EXPRESS_DROP_COUNT, anParam, 2));
        }
        return pItem;
    }
    return NULL;
}

/* 0x1bc710 size 524: As ITEMSYSTEM_MakeItem, but for all kinds and with every row of a group weighed
 * until one fits the level */
ITEM *ITEMSYSTEM_MakeMisc(int nDropInfo, int nLevel)
{
    int nEnd, nRandom, nSum = 0, i;
    int bGroup = 0, bFound = 0;

    if (nDropInfo < 0 || nDropInfo >= DROPINFOBASE_nRecordCount)
        return NULL;
    i = DROPINFOBASE_GET(nDropInfo)->nDetailStart;
    nEnd = i + DROPINFOBASE_GET(nDropInfo)->nDetailCount;
    nRandom = MATH_GetRandom(0, 9999);
    for (; i < nEnd; i++) {
        const DROPDETAILINFOBASE_Record *pDetail = DROPDETAILINFOBASE_GET(i);

        if (!bGroup && (pDetail->nFlags & DROPDETAIL_GROUP_FIRST)) {
            bGroup = 1;
            bFound = 0;
        }
        if (!bGroup) {
            nSum += pDetail->nWeight;
        } else if (!bFound && GetDetailLevel(pDetail) <= nLevel) {
            nSum += pDetail->nWeight;
            bFound = 1;
        }
        if (nRandom < nSum)
            return GetDetailLevel(pDetail) <= nLevel ? ITEMSYSTEM_CreatePerfectItem(pDetail->nItemID)
                                                     : NULL;
        if (bGroup && (pDetail->nFlags & DROPDETAIL_GROUP_LAST))
            bGroup = 0;
    }
    return NULL;
}

/* 0x1bcf5c size 340 */
ITEM *ITEMSYSTEM_MakeFixedItem(int nMonsterID)
{
    int nRandom = MATH_GetRandom(0, 999);
    int nLevel = MONDATABASE_GET(nMonsterID)->nLevel;
    int nSum = 0;
    int i;

    for (i = 0; i < MONSTERDROPBASE_nRecordCount; i++) {
        const MONSTERDROPBASE_Record *pDrop = MONSTERDROPBASE_GET(i);

        if (pDrop->nMonsterID != nMonsterID)
            continue;
        nSum += CAL_CalculateText(pDrop->nRateExpr, &nLevel, 1);
        if (nRandom < nSum)
            return ITEMSYSTEM_CreateItem(pDrop->nItemID);
    }
    return NULL;
}

/* PORT: is it equipment that this monster drops as a DROP_FIXED? The list also has materials. */
static int IsFixedEquip(const MONSTERDROPBASE_Record *pDrop, int nMonsterID)
{
    return pDrop->nMonsterID == nMonsterID &&
           (ITEMDATA_GetClass(ITEMDATABASE_GET(pDrop->nItemID))->nFlags & ITEMCLASS_EQUIP) != 0;
}

/* PORT: one of the epic pieces of a boss, each as likely; NULL when it has none */
ITEM *ITEMSYSTEM_MakeFixedEquip(int nMonsterID)
{
    int nCount = 0;
    int nPick;

    for (int i = 0; i < MONSTERDROPBASE_nRecordCount; i++) {
        nCount += IsFixedEquip(MONSTERDROPBASE_GET(i), nMonsterID);
    }
    if (nCount == 0) {
        return NULL;
    }
    nPick = MATH_GetRandom(0, nCount - 1);
    for (int i = 0; i < MONSTERDROPBASE_nRecordCount; i++) {
        if (IsFixedEquip(MONSTERDROPBASE_GET(i), nMonsterID) && nPick-- == 0) {
            return ITEMSYSTEM_CreateItem(MONSTERDROPBASE_GET(i)->nItemID);
        }
    }
    return NULL;
}

/* PORT */
int ITEMSYSTEM_HasFixedEquip(int nMonsterID)
{
    for (int i = 0; i < MONSTERDROPBASE_nRecordCount; i++) {
        if (IsFixedEquip(MONSTERDROPBASE_GET(i), nMonsterID)) {
            return 1;
        }
    }
    return 0;
}

/* 0x1bbc64 size 328: A plain monster of nLevel to nLevel + 3 */
CHAR *ITEMSYSTEM_MakeMonster(int nLevel)
{
    int anRow[128];
    int nCount = 0;
    int i;

    nLevel = MATH_GetRandom(nLevel, nLevel + 3);
    for (i = MONDATABASE_nRecordCount - 1; i >= 0 && nCount < 128; i--) {
        const MONDATABASE_Record *pMonster = MONDATABASE_GET(i);

        if (pMonster->nFlags == 0 && pMonster->nLevel == nLevel)
            anRow[nCount++] = i;
    }
    if (nCount == 0)
        return NULL;
    return CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, anRow[MATH_GetRandom(0, nCount - 1)]);
}
