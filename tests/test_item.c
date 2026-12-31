/*
 * Items on the original tables (src/game/item): creation of all of them, names and prices,
 * grades, options, enchanting, jewels, chaos, drops, the inventory, items on the map, recipes,
 * the BUFF and ACT pools and the texts of the description box.
 *
 * Usage: test_item --data <output of assetx --raw> [--frames n] [--screenshot file]
 * Exit 77 (skip) when the data is not there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/charsystem.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/draw/imgsys.h"
#include "game/draw/effect.h"
#include "game/char/act.h"
#include "game/item/act.h"
#include "game/item/acttrans.h"
#include "game/item/buff.h"
#include "game/item/item.h"
#include "game/shop/dealsystem.h"
#include "game/item/item_extern.h"
#include "game/item/mixsystem.h"
#include "game/menu/gamemenu.h"
#include "game/sgl/sgl.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/clet.h"
#include "game/sys/cal.h"
#include "game/sys/color.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uidesc.h"
#include "platform/platform.h"
#include "test_platform.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

static int s_nItem; /* for the message */
#define CHECK_ITEM(cond)                                                  \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: item %d: CHECK failed: %s\n", __FILE__, __LINE__, s_nItem, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

static CHAR s_sHero;

/* ---- pools ------------------------------------------------------------------------ */
static int free_items(void)
{
    int nFree = 0;
    int i;

    for (i = 0; i < ITEMPOOL_SIZE; i++)
        nFree += !(ITEMPOOL_pPool[i].nPoolFlags & 1);
    return nFree;
}

static int free_options(void)
{
    const ITEMOPT *p;
    int nFree = 0;

    for (p = ITEMOPTPOOL_pListPool; p != NULL; p = p->pNext)
        nFree++;
    return nFree;
}

#define CHECK_POOLS_FULL() \
    CHECK(free_items() == ITEMPOOL_SIZE && free_options() == ITEMOPTPOOL_SIZE)

/* ---- CAL ----------------------------------------------------------------------------- */
static void test_cal(void)
{
    int anArg[3] = { 7, 3, -2 };

    CHECK(CAL_Calculate("2 3 +", anArg, 0) == 5);
    CHECK(CAL_Calculate("a b *", anArg, 2) == 21);
    CHECK(CAL_Calculate("a b - 10 *", anArg, 2) == 40);
    CHECK(CAL_Calculate("a b /", anArg, 2) == 2);
    CHECK(CAL_Calculate("a b %", anArg, 2) == 1);
    CHECK(CAL_Calculate("a 0 /", anArg, 2) == 0);
    CHECK(CAL_Calculate("c 5 +", anArg, 3) == 3);
}

/* ---- all items ------------------------------------------------------------------------- */
static const char *text(int nID)
{
    const char *sz = MEMORYTEXT_GetText(nID);

    return sz != NULL ? sz : "";
}

static void check_options(const ITEM *pItem)
{
    const ITEMOPT *pOption;

    for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const ITEMOPTINFOBASE_Record *pInfo;
        int nLevel = ITEM_GetAbilityLevel(pItem);
        int bTwoHanded = (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_TWOHANDED) != 0;
        int nValue;

        CHECK_ITEM(ITEMOPT_GetID(pOption) < ITEMOPTINFOBASE_nRecordCount);
        pInfo = ITEMOPTINFOBASE_GET(ITEMOPT_GetID(pOption));
        if (ITEMOPT_GetID(pOption) == ITEMOPT_ID_SKILL) {
            CHECK_ITEM(pInfo->nKind == 2);
            CHECK_ITEM(pOption->nValue >= 0 && pOption->nValue < SKILLTRAINBASE_nRecordCount);
            CHECK_ITEM(SKILLTRAINBASE_GET(pOption->nValue)->nMaxLevel > 0);
            continue;
        }
        nValue = CAL_CalculateText(pInfo->nValueExpr, &nLevel, 1);
        if (ITEM_GetData(pItem)->nFlags & ITEMDATA_FIXEDOPTION) {
            int i, nLow = 0, nHigh = 0;

            if (bTwoHanded)
                nValue = nValue * 180 / 100;
            if (nValue < 1)
                nValue = 1;
            for (i = 0; i < ITEMSTATICOPTBASE_nRecordCount; i++) {
                const ITEMSTATICOPTBASE_Record *p = ITEMSTATICOPTBASE_GET(i);

                if (p->nItemID == ITEM_GetID(pItem) && p->nOptionID == ITEMOPT_GetID(pOption)) {
                    nLow = nValue + nValue * p->nValue1 / 100;
                    nHigh = nValue + nValue * p->nValue2 / 100;
                }
            }
            CHECK_ITEM(pOption->nValue >= nLow && pOption->nValue <= nHigh);
            continue;
        }
        /* rolled: down to half of the worst multiple */
        if (bTwoHanded)
            nValue = nValue * 180 / 100;
        CHECK_ITEM(!(pInfo->nFlags & 2));
        CHECK_ITEM(pInfo->nMinLevel <= nLevel);
        CHECK_ITEM(pInfo->nItemClassMask >> ITEM_GetData(pItem)->nItemClass & 1);
        CHECK_ITEM(pOption->nValue >= 1 && pOption->nValue <= (nValue < 1 ? 1 : nValue));
    }
}

static void check_equip(const ITEM *pItem)
{
    const ITEMDATABASE_Record  *pData = ITEM_GetData(pItem);
    const ITEMCLASSBASE_Record *pClass = ITEM_GetClass(pItem);
    const ITEMGRADEBASE_Record *pGrade = ITEM_GetGradeData(pItem);
    int nGrade = ITEM_GetGrade(pItem);

    CHECK_ITEM(ITEM_IsRealEquip(pItem) && !ITEM_IsRealBroken(pItem));
    CHECK_ITEM(nGrade >= 0 && nGrade < ITEM_GRADE_COUNT);
    CHECK_ITEM(pData->nGrade < 0 ? pGrade->nRarity <= 4 : nGrade == pData->nGrade);
    CHECK_ITEM(ITEM_GetEnchantLevel(pItem) == 0 && !ITEM_IsChaos(pItem));
    CHECK_ITEM(ITEM_GetEquipLevel(pItem) == (pData->nLevel < 0 ? 0 : pData->nLevel));
    if (pClass->nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR)) {
        if (pData->nFlags & ITEMDATA_PRECIOUS)
            CHECK_ITEM(ITEM_GetEnchantLeft(pItem) == (pData->nGrade == 14 ? 15 : 12));
        else
            CHECK_ITEM(ITEM_GetEnchantLeft(pItem) >= 3 && ITEM_GetEnchantLeft(pItem) <= 15);
    }
    if (pClass->nFlags & ITEMCLASS_WEAPON) {
        CHECK_ITEM(ITEM_GetDamage(pItem) > 0);
        CHECK_ITEM(pItem->nMagicRate >= pClass->nMagicRateMin &&
                   pItem->nMagicRate <= pClass->nMagicRateMax);
        CHECK_ITEM(ITEM_GetDefense(pItem) == 0);
    } else if (pClass->nFlags & ITEMCLASS_ARMOUR) {
        CHECK_ITEM(ITEM_GetDefense(pItem) > 0);
        CHECK_ITEM(ITEM_GetDamage(pItem) == 0);
    } else {
        CHECK_ITEM(ITEMDATA_IsAccessory(pData));
    }
}

static void check_name(const ITEM *pItem)
{
    const ITEMDATABASE_Record *pData = ITEM_GetData(pItem);
    char szName[256], szExpect[256];
    const char *szGrade = "";
    int nFlags = ITEM_GetClass(pItem)->nFlags;

    CHECK_ITEM(pData->nNameText != 0 && MEMORYTEXT_GetText(pData->nNameText) != NULL);
    CHECK_ITEM(strcmp(ITEMSYSTEM_GetSimpleName(s_nItem), text(pData->nNameText)) == 0);
    if (ITEM_GetGrade(pItem) != ITEM_GRADE_NORMAL && (nFlags & ITEMCLASS_WEAPON))
        szGrade = text(ITEM_GetGradeData(pItem)->nNameText);
    else if (ITEM_GetGrade(pItem) != ITEM_GRADE_NORMAL && (nFlags & ITEMCLASS_ARMOUR))
        szGrade = text(ITEM_GetGradeData(pItem)->nPrefixText);
    snprintf(szExpect, sizeof(szExpect), "%s%s%s", szGrade, *szGrade ? " " : "",
             text(pData->nNameText));
    CHECK_ITEM(ITEM_GetName(pItem, szName) == szName);
    CHECK_ITEM(strcmp(szName, szExpect) == 0);
}

static void check_price(const ITEM *pItem)
{
    const ITEMDATABASE_Record *pData = ITEM_GetData(pItem);
    int64_t nPrice = ITEM_GetPrice(pItem);

    if (!(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP))
        CHECK_ITEM(nPrice == (int64_t)pData->nPrice);
    else if (pData->nFlags & ITEMDATA_NOSELL)
        CHECK_ITEM(nPrice == 0);
    else if (pData->nFlags & ITEMDATA_PRECIOUS)
        CHECK_ITEM(nPrice > 30000 && nPrice % 8 == 30000 % 8);
    else
        CHECK_ITEM(nPrice > 0);
    CHECK_ITEM(ITEM_GetSellPrice(pItem) <= nPrice);
    if (DEALSYSTEM_GetOfflinePrice(s_nItem) > 0)
        nPrice = DEALSYSTEM_GetOfflinePrice(s_nItem);
    CHECK_ITEM(ITEM_GetBuyPrice(pItem) == nPrice); /* no merchant near */
}

static int balanced_text(const char *sz)
{
    for (; *sz != '\0'; sz++) {
        if ((unsigned char)*sz < 0x20 && *sz != '\n')
            return 0;
        if (*sz == '$' && sz[1] == '\0')
            return 0;
    }
    return 1;
}

static void check_description(ITEM *pItem)
{
    const char *szDesc;
    int nDesc = ITEMSYSTEM_FindDescID(s_nItem);

    UIDesc_MakeItem(pItem, &s_sHero);
    szDesc = UIDesc_GetText();
    CHECK_ITEM(strlen(szDesc) < 1000 && balanced_text(szDesc));
    if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP) {
        int bFits = ITEM_GetClass(pItem)->nClassMask >> s_sHero.nClass & 1;

        CHECK_ITEM(strncmp(szDesc, bFits ? "$B" : "$R", 2) == 0);
        CHECK_ITEM(strstr(szDesc, text(ITEM_GetClass(pItem)->nNameText)) == szDesc + 2);
    }
    if (nDesc >= 0)
        CHECK_ITEM(strstr(szDesc, text(ITEMDESCBASE_GET(nDesc)->nDescText)) != NULL);
    if (pItem->pOption != NULL && ITEMOPT_GetID(pItem->pOption) != ITEMOPT_ID_SKILL)
        CHECK_ITEM(strstr(szDesc, text(ITEMOPTINFOBASE_GET(ITEMOPT_GetID(pItem->pOption))->nNameText)));
    UIDesc_MakeItemByID(s_nItem, NULL);
    CHECK_ITEM(balanced_text(UIDesc_GetText()));
}

/* Every skill at each level: both texts complete, and the next level's names it. */
static void test_skill_descriptions(void)
{
    CHAR *pMain = PLAYER_pMainPlayer;
    int   nNext = 0, nBroken = 0;

    PLAYER_pMainPlayer = &s_sHero;
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        const SKILLDESCBASE_Record  *pDesc =
            SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pTrain->nActID));
        const char *szName = text(ACTDATABASE_GET(pTrain->nActID)->nNameText);

        for (int nLevel = 0; nLevel <= pTrain->nMaxLevel; nLevel++) {
            SKILLINFO info = { .nFlags = SKILLINFO_VALID, .nActID = pTrain->nActID,
                               .nLevel = (uint8_t)nLevel };
            char szLevel[16];

            if (nLevel == pTrain->nMaxLevel)
                info.nFlags |= SKILLINFO_MAXED;
            UIDesc_MakeSkill(&info, &s_sHero);
            CHECK((strstr(UIDesc_GetText(), "while hidden: $S+1.5%$B") != NULL) == (pTrain->nActID == ACT_WHIST));
            if (pTrain->nActID == ACT_WHIST && nLevel == 1)
                printf("%s\n", UIDesc_GetText());
            CHECK(strncmp(UIDesc_GetText(), szName, strlen(szName)) == 0);
            CHECK(strlen(UIDesc_GetText()) < 511 && balanced_text(UIDesc_GetText()));
            if (nLevel == pTrain->nMaxLevel) {
                CHECK(UIDesc_GetNextText()[0] == '\0');
                continue;
            }
            snprintf(szLevel, sizeof szLevel, " %d)&N", nLevel + 1);
            CHECK(strncmp(UIDesc_GetNextText(), szName, strlen(szName)) == 0);
            CHECK(strstr(UIDesc_GetNextText(), szLevel) != NULL);
            CHECK(strlen(UIDesc_GetNextText()) < 511 && balanced_text(UIDesc_GetNextText()));
            nNext++;
        }
        for (int k = 0; k < 3; k++) {
            const char *szLabel = text(pDesc->nAbilityText[k]);
            int nBreak = UISkill_GetLabelBreak(szLabel);

            if (nBreak == 0)
                continue;
            nBroken++;
            CHECK(szLabel[nBreak - 1] == ' ');
            CHECK(UISkill_GetLabelBreak(szLabel + nBreak) == 0); /* two lines are enough */
        }
    }
    PLAYER_pMainPlayer = pMain;
    UIDesc_SetOff();
    printf("skills: %d next levels, %d labels in two lines\n", nNext, nBroken);
    CHECK(nNext > 0);
}

static void test_all_items(void)
{
    int nRound;
    int nDescriptions = 0;

    for (nRound = 0; nRound < 20; nRound++) {
        for (s_nItem = 0; s_nItem < ITEMDATABASE_nRecordCount; s_nItem++) {
            ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(s_nItem);
            const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(s_nItem);

            CHECK_ITEM(pItem != NULL);
            if (pItem == NULL)
                continue;
            CHECK_ITEM(ITEM_GetID(pItem) == s_nItem && pItem->nUID != 0);
            if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP)
                check_equip(pItem);
            else
                CHECK_ITEM(ITEM_GetGrade(pItem) == ITEM_GRADE_NORMAL);
            if (ITEMDATABASE_IsStack(s_nItem))
                CHECK_ITEM(ITEM_GetCumulateCount(pItem) == 1 && ITEM_GetCount(pItem) == 1);
            if (ITEMSYSTEM_IsMercenarySeal(s_nItem))
                CHECK_ITEM(ITEM_GetValueBits(pItem, 7, 0) < CHARCLASSBASE_nRecordCount);
            if (ITEMSYSTEM_IsJewel(s_nItem)) {
                int nLevel = ITEM_GetValueBits(pItem, 17, 11);

                CHECK_ITEM(ITEM_GetValueBits(pItem, 23, 18) < ITEMOPTINFOBASE_nRecordCount);
                CHECK_ITEM(nLevel >= pData->nLevel && nLevel <= pData->nLevelMax);
                CHECK_ITEM(ITEM_GetValueBits(pItem, 10, 0) > 0);
            }
            if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP)
                CHECK_ITEM(ITEMSYSTEM_MakeOption(pItem));
            check_options(pItem);
            check_name(pItem);
            check_price(pItem);
            if (nRound < 2) {
                check_description(pItem);
                nDescriptions++;
            }
            ITEMPOOL_Free(pItem);
        }
    }
    CHECK(ITEMSYSTEM_CreateItem(-1) == NULL && ITEMSYSTEM_CreateItem(ITEMDATABASE_nRecordCount) == NULL);
    CHECK_POOLS_FULL();
    printf("items: %d created %d times, %d descriptions\n", ITEMDATABASE_nRecordCount, nRound,
           nDescriptions);
}

/* ---- random items ------------------------------------------------------------------------ */
static int find_item(int nClassFlag, int nMinLevel)
{
    int i;

    for (i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        const ITEMDATABASE_Record *p = ITEMDATABASE_GET(i);

        if ((ITEMDATA_GetClass(p)->nFlags & nClassFlag) == nClassFlag && p->nLevel >= nMinLevel &&
            p->nGrade < 0 && !(p->nClassMask & (ITEMDATA_NOCHANGE | ITEMDATA_NODROP)) &&
            !(p->nFlags & (ITEMDATA_FIXEDOPTION | ITEMDATA_PRECIOUS)))
            return i;
    }
    CHECK(!"find_item");
    return 0;
}

static void test_random_items(void)
{
    int anRarity[5] = { 0 };
    int nMade = 0, nDrops = 0;
    int nLevel, nKind, i;
    ITEM *pItem;

    for (nKind = -1; nKind <= 7; nKind++) {
        for (i = 0; i < 2000; i++) {
            int nGrade = ITEMSYSTEM_GenerateGrade(nKind);

            CHECK(nGrade >= 0 && nGrade < ITEM_GRADE_COUNT);
            /* 0x1bbdac: only 0 (shops, worn equipment), 4, 6 and 7 are rolled */
            if (nKind != 0 && nKind != 4 && nKind != 6 && nKind != 7)
                CHECK(nGrade == ITEM_GRADE_NORMAL);
            if (nKind == 0 && nGrade >= 0 && nGrade < ITEM_GRADE_COUNT)
                anRarity[ITEMGRADEBASE_GET(nGrade)->nRarity]++;
        }
    }
    /* the weights are per mille; 2000 rolls */
    for (i = 0; i < ITEMRARITYGRADEBASE_nRecordCount && i < 3; i++)
        CHECK(abs(anRarity[i] - 2 * ITEMRARITYGRADEBASE_GET(i)->nWeight3) < 150);

    for (nLevel = 1; nLevel <= 100; nLevel++) {
        for (i = 0; i < 20; i++) {
            pItem = ITEMSYSTEM_MakeEquip(nLevel, -1, 0);
            if (pItem == NULL)
                continue;
            nMade++;
            s_nItem = ITEM_GetID(pItem);
            CHECK_ITEM(ITEM_GetData(pItem)->nDropLevel <= nLevel + 2);
            CHECK_ITEM(!(ITEM_GetData(pItem)->nClassMask & ITEMDATA_NODROP));
            check_options(pItem);
            CHECK_ITEM(ITEM_GetOptionCount(pItem) <=
                       ITEMRARITYGRADEBASE_GET(ITEMSYSTEM_GetRarity(pItem))->nOptionCount + 1 ||
                       (ITEM_GetData(pItem)->nFlags & ITEMDATA_FIXEDOPTION));
            ITEMSYSTEM_ApplySocket(pItem);
            CHECK_ITEM(ITEM_GetSocketCount(pItem) <= 4);
            ITEMPOOL_Free(pItem);
        }
        pItem = ITEMSYSTEM_MakeUnique(nLevel);
        if (pItem != NULL) {
            CHECK(ITEMSYSTEM_GetRarity(pItem) == 3 && ITEM_GetGrade(pItem) == 10);
            ITEMPOOL_Free(pItem);
        }
        pItem = ITEMSYSTEM_MakeEpic(nLevel);
        if (pItem != NULL) {
            CHECK(ITEMSYSTEM_GetRarity(pItem) == 4);
            ITEMPOOL_Free(pItem);
        }
    }
    CHECK(nMade > 1500);
    CHECK(ITEMSYSTEM_MakeEquipDetail(ITEMMAKE_WEAPON, 1, 10, 12, -1) == NULL);
    CHECK(ITEMSYSTEM_MakeEquipDetail(ITEMMAKE_WEAPON, 10, 1, 1, -1) == NULL);

    for (i = 0; i < DROPINFOBASE_nRecordCount; i++) {
        int j;

        for (j = 0; j < 200; j++) {
            nLevel = MATH_GetRandom(1, 100);
            pItem = j & 1 ? ITEMSYSTEM_MakeMisc(i, nLevel)
                          : ITEMSYSTEM_MakeItem(i, MATH_GetRandom(0, 5), nLevel);
            if (pItem != NULL) {
                nDrops++;
                CHECK(ITEM_GetData(pItem)->nDropLevel <= nLevel);
                CHECK(ITEM_GetCount(pItem) <= ITEM_STACK_MAX ||
                      !ITEMDATABASE_IsStack(ITEM_GetID(pItem)));
                ITEMPOOL_Free(pItem);
            }
        }
    }
    CHECK(nDrops > 100);
    for (i = 0; i < MONSTERDROPBASE_nRecordCount; i++) {
        pItem = ITEMSYSTEM_MakeFixedItem(MONSTERDROPBASE_GET(i)->nMonsterID);
        if (pItem != NULL)
            ITEMPOOL_Free(pItem);
    }
    CHECK_POOLS_FULL();
    printf("random: %d equipment, %d drops\n", nMade, nDrops);
}

/* offline: ITEMSYSTEM_MakeShopGear. Its things must be better than the average drop
 * of the same monster and worse than the same thing when it was bought. */
static int item_power(const ITEM *pItem)
{
    return ITEM_GetDamage(pItem) + ITEM_GetDefense(pItem);
}

static void test_shop_gear(void)
{
    static const int aLevel[] = { 1, 5, 10, 25, 40, 60, 80, 100, 110, 120 };
    int abMade[1018] = { 0 };
    int nMade = 0;

    for (size_t n = 0; n < sizeof aLevel / sizeof aLevel[0]; n++) {
        const int nLevel = aLevel[n];
        double fPower = 0, fBought = 0, fOption = 0, fBoughtOption = 0, fEnchant = 0, fPrice = 0;
        double fPlain = 0;
        int nPlain = 0, nOptions = 0, nBoughtOptions = 0;

        for (int i = 0; i < 2000; i++) {
            ITEM *pItem = ITEMSYSTEM_MakeShopGear(nLevel);
            ITEM *pBought, *pPlain;
            char szName[256];
            int nItemLevel;

            CHECK(pItem != NULL);
            if (pItem == NULL)
                return;
            s_nItem = ITEM_GetID(pItem);
            abMade[s_nItem] = 1;
            nItemLevel = ITEM_GetItemLevel(pItem);
            CHECK_ITEM(ITEMSYSTEM_IsShopGear(s_nItem));
            CHECK_ITEM(nItemLevel >= 1 && nItemLevel <= nLevel + 5);
            CHECK_ITEM(ITEM_GetEquipLevel(pItem) == (nItemLevel > 120 ? 120 : nItemLevel) || nItemLevel > 100);
            CHECK_ITEM(ITEM_GetData(pItem)->nLevel <= nItemLevel);
            CHECK_ITEM(ITEMSYSTEM_GetRarity(pItem) == 1 || ITEMSYSTEM_GetRarity(pItem) == 2); /* not unique, not epic */
            CHECK_ITEM(ITEM_GetOptionCount(pItem) >= 1 && ITEM_GetOptionCount(pItem) <= 3);
            CHECK_ITEM(ITEM_GetEnchantLeft(pItem) >= 3 && ITEM_GetEnchantLeft(pItem) <= 13);
            CHECK_ITEM(ITEM_GetSellPrice(pItem) > 0);
            CHECK_ITEM(ITEM_GetName(pItem, szName) == szName);
            check_description(pItem);

            pBought = ITEMSYSTEM_CreateItem(s_nItem);
            ITEM_SetItemLevel(pBought, nItemLevel); /* the same level, for a fair comparison */
            CHECK_ITEM(item_power(pItem) <= item_power(pBought));
            fPower += item_power(pItem);
            fBought += item_power(pBought);
            for (const ITEMOPT *p = pItem->pOption; p != NULL; p = p->pNext, nOptions++)
                fOption += p->nValue;
            for (const ITEMOPT *p = pBought->pOption; p != NULL; p = p->pNext, nBoughtOptions++)
                fBoughtOption += p->nValue;
            fEnchant += ITEM_GetEnchantLeft(pItem);
            fPrice += (double)ITEM_GetSellPrice(pItem);

            /* saved with the item: in the value that is written as 32 bits */
            CHECK_ITEM(((uint32_t)pItem->nValue >> 16 & 0x7f) == (uint32_t)nItemLevel);
            ITEMSYSTEM_MakeChaos(pItem, 1);
            CHECK_ITEM(ITEM_GetItemLevel(pItem) == nItemLevel && ITEM_GetCount(pItem) == ITEM_CONDITION_OK);
            nMade++;

            pPlain = ITEMSYSTEM_MakeEquip(nLevel, -1, 0);
            if (pPlain != NULL && !ITEMDATA_IsAccessory(ITEM_GetData(pPlain))) {
                fPlain += (double)item_power(pPlain) / item_power(pItem);
                nPlain++;
            }
            if (pPlain != NULL)
                ITEMPOOL_Free(pPlain);
            ITEMPOOL_Free(pBought);
            ITEMPOOL_Free(pItem);
        }
        CHECK(fPower < fBought);
        CHECK(nPlain > 0);
        printf("shop gear, monster %3d: power %.0f%% of a bought one, %.1f options (bought %.1f), %.1f enchants, sells for %.0f\n",
               nLevel, 100 * fPower / fBought, nOptions / 2000.0, nBoughtOptions / 2000.0, fEnchant / 2000, fPrice / 2000);
    }
    for (int i = 0; i < 1018; i++) {
        if (ITEMSYSTEM_IsShopGear(i) && !abMade[i])
            printf("not made: %d\n", i);
        CHECK(ITEMSYSTEM_IsShopGear(i) == abMade[i]);
    }
    CHECK_POOLS_FULL();
}

/* ---- changing equipment --------------------------------------------------------------------- */
static void test_enchant(void)
{
    ITEM *pItem;
    int   nWeapon = find_item(ITEMCLASS_WEAPON, 20);
    int   nArmour = find_item(ITEMCLASS_ARMOUR, 20);
    int   nScroll = 0, nLeft, nDamage, nLevel, i, nResult;
    char  szName[256], szLevel[16];

    pItem = ITEMSYSTEM_CreateItem(nWeapon);
    CHECK(ITEMSYSTEM_EnchantItem(pItem, ITEMID_ENCHANT_WEAPON_EXTRA) == ITEMENCHANT_NOT_ENCHANTED ||
          ITEMSYSTEM_EnchantItem(pItem, ITEMID_ENCHANT_WEAPON_EXTRA) == ITEMENCHANT_LEVEL);
    CHECK(ITEMSYSTEM_EnchantItem(pItem, ITEMID_SKILLBOOK) == ITEMENCHANT_IMPOSSIBLE);
    CHECK(ITEMSYSTEM_EnchantItem(NULL, 0x10) == ITEMENCHANT_IMPOSSIBLE);
    for (i = ITEMID_ENCHANT_ARMOUR_FIRST; i < ITEMID_ENCHANT_ARMOUR_EXTRA; i++) {
        nResult = ITEMSYSTEM_EnchantItem(pItem, i);
        CHECK(nResult == ITEMENCHANT_WRONG_SCROLL || nResult == ITEMENCHANT_LEVEL);
    }
    nDamage = ITEM_GetDamage(pItem);
    nLeft = ITEM_GetEnchantLeft(pItem);
    for (i = ITEMID_ENCHANT_WEAPON_FIRST; i < ITEMID_ENCHANT_WEAPON_EXTRA; i++) {
        if (ITEMSYSTEM_EnchantItem(pItem, i) == ITEMENCHANT_OK) {
            nScroll = i;
            break;
        }
    }
    CHECK(nScroll != 0);
    nLevel = ITEM_GetEnchantLevel(pItem);
    CHECK(nLevel == 1 || nLevel == 2);
    CHECK(ITEM_GetEnchantLeft(pItem) == nLeft - 1);
    CHECK(ITEM_GetDamage(pItem) > nDamage);
    snprintf(szLevel, sizeof(szLevel), "+%d", nLevel);
    CHECK(strstr(ITEM_GetName(pItem, szName), szLevel) != NULL);
    while (ITEM_GetEnchantLeft(pItem) > 0)
        CHECK(ITEMSYSTEM_EnchantItem(pItem, nScroll) == ITEMENCHANT_OK);
    CHECK(ITEMSYSTEM_EnchantItem(pItem, nScroll) == ITEMENCHANT_NONE_LEFT);
    nLevel = ITEM_GetEnchantLevel(pItem);
    CHECK(nLevel >= nLeft && nLevel <= 2 * nLeft);
    for (i = 0; i < 200; i++) {
        nResult = ITEMSYSTEM_EnchantItem(pItem, ITEMID_ENCHANT_WEAPON_EXTRA);
        CHECK(nResult == ITEMENCHANT_OK || nResult == ITEMENCHANT_NOT_ENCHANTED ||
              nResult == ITEMENCHANT_MAX_LEVEL || nResult == ITEMENCHANT_LEVEL);
        CHECK(ITEM_GetEnchantLevel(pItem) <= 31);
    }
    ITEMPOOL_Free(pItem);

    pItem = ITEMSYSTEM_CreateItem(nArmour);
    CHECK(ITEMSYSTEM_CanUpgradeGrade(pItem) == (ITEM_GetGrade(pItem) < 11));
    CHECK(ITEMSYSTEM_CanChangeOption(pItem) && ITEMSYSTEM_CanPutJewel(pItem));
    CHECK(!ITEMSYSTEM_CanRestoreChaos(pItem));
    ITEM_SetCount(pItem, 99); /* broken */
    CHECK(ITEM_IsRealBroken(pItem) && !ITEMSYSTEM_CanChangeOption(pItem) &&
          !ITEMSYSTEM_CanPutJewel(pItem) && ITEM_GetRepairPrice(pItem) == 50);
    CHECK(ITEM_GetBuyPrice(pItem) > 0);
    CHECK(strncmp(ITEM_GetName(pItem, szName), text(ITEM_GetClass(pItem)->nNameText),
                  strlen(text(ITEM_GetClass(pItem)->nNameText))) == 0);
    UIDesc_MakeItem(pItem, NULL);
    CHECK(UIDesc_GetText()[0] == '\0');
    ITEMPOOL_Free(pItem);
    CHECK_POOLS_FULL();
}

static void test_jewel_chaos(void)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(find_item(ITEMCLASS_WEAPON, 20));
    ITEM *pJewel = ITEMSYSTEM_CreatePerfectItem(ITEMID_JEWEL_FIRST);
    ITEM *pCopy;
    int   nRate = 100, nJewels = 0;
    const ITEMOPT *pOption;
    int   i;

    CHECK(ITEMSYSTEM_PutJewel(pItem, pJewel) == ITEMJEWEL_NO_SOCKET);
    CHECK(ITEMSYSTEM_PutJewel(pItem, pItem) == ITEMJEWEL_WRONG);
    pItem->nSocket = 2 << 4;
    CHECK(ITEMSYSTEM_PutJewel(pItem, pJewel) == ITEMJEWEL_OK);
    CHECK(ITEMSYSTEM_PutJewel(pItem, pJewel) == ITEMJEWEL_OK);
    CHECK(ITEMSYSTEM_PutJewel(pItem, pJewel) == ITEMJEWEL_NO_SOCKET);
    CHECK(ITEM_GetJewelCount(pItem) == 2 && ITEM_GetSocketCount(pItem) == 2);
    CHECK(ITEM_GetOptionCount(pItem) == 2);
    UIDesc_MakeItem(pItem, &s_sHero);
    CHECK(strstr(UIDesc_GetText(), text(ITEMOPTINFOBASE_GET(ITEM_GetValueBits(pJewel, 23, 18))->nNameText)));

    /* new options; of the jewels the first stays */
    CHECK(ITEMSYSTEM_ChangeOption(pItem));
    for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext)
        nJewels += ITEMOPT_GetKind(pOption) == ITEMOPT_KIND_JEWEL;
    CHECK(nJewels == 1 && ITEM_GetOptionCount(pItem) >= 2);

    pCopy = ITEMSYSTEM_CopyAsNewUID(pItem);
    CHECK(pCopy != NULL && pCopy->nUID != pItem->nUID && pCopy->nInfo == pItem->nInfo);
    CHECK(ITEM_GetOptionCount(pCopy) == ITEM_GetOptionCount(pItem) && pCopy->pOption != pItem->pOption);
    ITEMPOOL_Free(pCopy);

    CHECK(MIXSYSTEM_CheckMixture(RECIPE_CHAOS_HIGH, pItem) == MIXCHECK_NO_CHAOS);
    for (i = 0; i < 5000 && MIXSYSTEM_CheckMixture(RECIPE_CHAOS, pItem) == MIXCHECK_OK; i++) {
        ITEM *pMixed = pItem;

        CHECK(MIXSYSTEM_MakeItem(RECIPE_CHAOS, &pMixed) == 0 && pMixed == pItem);
        CHECK(ITEM_IsChaos(pItem));
        nRate = ITEM_GetChaosValueRate(pItem);
        CHECK(nRate >= CONSTBASE_GET(7)->nValue && nRate <= CONSTBASE_GET(8)->nValue);
    }
    CHECK(i < 5000 && MIXSYSTEM_CheckMixture(RECIPE_CHAOS, pItem) == MIXCHECK_CHAOS_LIMIT);
    CHECK(ITEMSYSTEM_GetColorAsGrade(pItem) == COLOR_nValue[7]);
    CHECK(MIXSYSTEM_CheckMixture(RECIPE_CHAOS_HIGH, pItem) == MIXCHECK_OK);
    CHECK(ITEMSYSTEM_MakeChaos(pItem, 1));
    CHECK(MIXSYSTEM_CheckMixture(RECIPE_CHAOS, pItem) == MIXCHECK_HIGH_CHAOS);
    CHECK(ITEM_GetEquipLevel(pItem) >= 0 && ITEM_GetEquipLevel(pItem) <= 120);
    CHECK(ITEMSYSTEM_RestoreChaos(pItem));
    CHECK(!ITEM_IsChaos(pItem) && ITEM_GetChaosValueRate(pItem) == 100 && ITEM_IsRealEquip(pItem));

    ITEMPOOL_Free(pItem);
    ITEMPOOL_Free(pJewel);
    CHECK_POOLS_FULL();
}

/* ---- inventory ---------------------------------------------------------------------------------- */
static int find_bag(void)
{
    int i;

    for (i = 0; i < ITEMSTATICBASE_nRecordCount; i++) {
        int nSize = ITEMSTATICBASE_GET(i)->nValue;

        if (nSize == INVEN_SLOT_COUNT)
            return ITEMSTATICBASE_GET(i)->nItemID;
    }
    return ITEMSTATICBASE_GET(0)->nItemID;
}

static void clear_inventory(void)
{
    int i, j;

    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        for (j = 0; j < INVEN_SLOT_COUNT; j++)
            INVEN_RemoveItemDirect(i, j);
        if (INVEN_pBagSlot[i] != NULL)
            ITEMPOOL_Free(INVEN_pBagSlot[i]);
        INVEN_pBagSlot[i] = NULL;
    }
}

static int find_stack_item(int bQuest)
{
    int i;

    for (i = 1; i < ITEMDATABASE_nRecordCount; i++) {
        const ITEMDATABASE_Record *p = ITEMDATABASE_GET(i);

        if ((p->nFlags & ITEMDATA_STACK) &&
            ((ITEMDATA_GetClass(p)->nFlags & ITEMCLASS_QUEST) != 0) == bQuest)
            return i;
    }
    return -1;
}

static void test_inventory(void)
{
    int     nStack = find_stack_item(0);
    int     nSword = find_item(ITEMCLASS_WEAPON, 1);
    int     nBag = find_bag();
    int     nSize, nIndex, i;
    ITEM   *pItem, *apList[8];
    uint8_t nSlot, anSlot[8];

    INVEN_Initialize();
    CHECK(INVEN_GetEmptyBagSlot() == 0 && INVEN_GetBagSize(0) == 0);
    pItem = ITEMSYSTEM_CreateItem(nStack);
    CHECK(!INVEN_SaveItem(pItem)); /* no bag yet */
    ITEMPOOL_Free(pItem);
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[1] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(nBag);
    nSize = INVEN_GetBagSize(0);
    CHECK(nSize > 0 && nSize <= INVEN_SLOT_COUNT);
    CHECK(INVEN_GetEmptyBagSlot() == 2 && INVEN_IsEmptyBag(0) && !INVEN_IsEmptyBag(3));
    CHECK(INVEN_IsHavingEmptySlot(2 * nSize, 0) && !INVEN_IsHavingEmptySlot(2 * nSize + 1, 0));
    CHECK(INVEN_IsHavingEmptySlot(nSize, 1) && !INVEN_IsHavingEmptySlot(nSize + 1, 1));

    /* gold */
    CHECK(INVEN_AddMoney(1000) && INVEN_GetMoney() == 1000);
    CHECK(!INVEN_MinusMoney(1001) && INVEN_MinusMoney(1) && INVEN_GetMoney() == 999);
    CHECK(!INVEN_AddMoney(INT64_C(0xffffffff)) && INVEN_GetMoney() == 999);
    pItem = ITEMSYSTEM_MakeMoney(INT64_C(0x7fffffff));
    CHECK(INVEN_SaveItem(pItem) && INVEN_GetMoney() == INT64_C(0x7fffffff) + 999);
    ITEMPOOL_Free(pItem);
    INVEN_SetMoney(5);
    CHECK(INVEN_SaveItemData(ITEM_MONEY, 6) && INVEN_GetMoney() == 11);

    /* stacks */
    CHECK(INVEN_CalculateEmptySlotCountForSave(nStack, ITEM_STACK_MAX + 1) == 2);
    CHECK(INVEN_CalculateEmptySlotCountForSave(nSword, 3) == 3);
    CHECK(INVEN_SaveItemData(nStack, 960) && INVEN_GetItemCount(nStack) == 960);
    CHECK(INVEN_SaveItemData(nStack, 30) && INVEN_GetItemCount(nStack) == 990);
    pItem = INVEN_FindItem(nStack);
    CHECK(pItem == INVEN_pItem[0][0] && ITEM_GetCount(pItem) == 990 && INVEN_pItem[0][1] == NULL);
    CHECK(INVEN_CheckSaveInNotEmptySlot(nStack, 9) && !INVEN_CheckSaveInNotEmptySlot(nStack, 10));
    CHECK(INVEN_SaveItemData(nStack, 20)); /* does not fit on it: a stack of its own */
    CHECK(ITEM_GetCount(INVEN_pItem[0][0]) == 990 && ITEM_GetCount(INVEN_pItem[0][1]) == 20);
    CHECK(INVEN_MakeItemList(nStack, apList, 0, 8) == 2 && apList[0] == INVEN_pItem[0][0] &&
          apList[1] == INVEN_pItem[0][1] && apList[2] == NULL);

    /* split, join, move */
    CHECK(INVEN_MoveItem(pItem, 40, 1, 3));
    CHECK(ITEM_GetCount(pItem) == 950 && ITEM_GetCount(INVEN_pItem[1][3]) == 40);
    CHECK(INVEN_pItem[1][3]->nUID != pItem->nUID);
    CHECK(!INVEN_MoveItem(pItem, 951, 1, 4));
    CHECK(!INVEN_MoveItem(pItem, 10, INVEN_BAG_QUEST, 0));
    CHECK(INVEN_MoveItem(INVEN_pItem[1][3], 40, 0, 1)); /* 20 + 40 */
    CHECK(INVEN_pItem[1][3] == NULL && ITEM_GetCount(INVEN_pItem[0][1]) == 60);
    CHECK(INVEN_MoveItem(INVEN_pItem[0][1], 60, 0, 0)); /* 950 + 49, 11 stay */
    CHECK(ITEM_GetCount(INVEN_pItem[0][0]) == ITEM_STACK_MAX && ITEM_GetCount(INVEN_pItem[0][1]) == 11);
    CHECK(INVEN_MoveItem(INVEN_pItem[0][1], 11, 1, 0) && INVEN_pItem[0][1] == NULL);
    CHECK(INVEN_FindItemSlot(INVEN_pItem[1][0], &nSlot) && nSlot == INVEN_SLOT(1, 0));
    CHECK(INVEN_GetItemCount(nStack) == 1010);

    nIndex = 0;
    CHECK(INVEN_GetNeededSaveSlotEx(nStack, 1000, anSlot, 8, &nIndex, NULL, 0));
    CHECK(nIndex == 2 && anSlot[0] == INVEN_SLOT(1, 0) && anSlot[1] == INVEN_SLOT(0, 1));

    INVEN_RemoveItemData(nStack, 1000);
    CHECK(INVEN_GetItemCount(nStack) == 10 && INVEN_pItem[0][0] == NULL);
    pItem = INVEN_FindItem(nStack);
    INVEN_ConsumeItem(pItem);
    CHECK(INVEN_GetItemCount(nStack) == 9);
    INVEN_RemoveItemData(nStack, -1);
    CHECK(!INVEN_HaveItem(nStack) && INVEN_IsEmptyBag(1));

    /* full: nothing stays of what does not fit */
    CHECK(INVEN_SaveItemData(nSword, 2 * nSize - 1));
    CHECK(INVEN_GetItemCount(nSword) == 2 * nSize - 1);
    CHECK(!INVEN_SaveItemData(nStack, 1500) && INVEN_GetItemCount(nStack) == 0);
    pItem = INVEN_pItem[0][0];
    CHECK(INVEN_MoveItem(pItem, 1, 1, nSize - 1) && INVEN_pItem[1][nSize - 1] == pItem);
    INVEN_ConsumeItem(pItem);
    CHECK(INVEN_GetItemCount(nSword) == 2 * nSize - 2);
    CHECK(INVEN_RemoveItem(INVEN_pItem[0][1]) && !INVEN_HaveItem(-1));

    i = find_stack_item(1);
    if (i >= 0) {
        CHECK(INVEN_SaveItemData(i, 3) && INVEN_pItem[INVEN_BAG_QUEST][0] != NULL);
        CHECK(INVEN_GetItemCount(i) == 3);
    }
    clear_inventory();
    CHECK_POOLS_FULL();
}

/* PORT: "Sort All": nothing is lost, stacks are joined, no gaps, twice is as once */
static void test_sort(void)
{
    ITEM *apBefore[INVEN_BAG_COUNT][INVEN_SLOT_COUNT];
    int nBag = find_bag(), nStack = find_stack_item(0);
    int nSword = 0, nSize, nGaps = 0, nQuest = find_stack_item(1);

    while (!(ITEMDATA_GetClass(ITEMDATABASE_GET(nSword))->nFlags & ITEMCLASS_WEAPON))
        nSword++;
    INVEN_Initialize();
    INVEN_SortAll(); /* no bags */
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[2] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(nBag);
    nSize = INVEN_GetBagSize(0);
    INVEN_pItem[0][1] = ITEMSYSTEM_CreateItem(nSword);
    INVEN_pItem[0][3] = ITEMSYSTEM_CreateItem(nStack);
    INVEN_pItem[2][0] = ITEMSYSTEM_CreateItem(nStack);
    INVEN_pItem[2][nSize - 1] = ITEMSYSTEM_CreateItem(nStack);
    ITEM_SetCount(INVEN_pItem[0][3], 960);
    ITEM_SetCount(INVEN_pItem[2][0], 70);
    ITEM_SetCount(INVEN_pItem[2][nSize - 1], 5);
    if (nQuest >= 0)
        INVEN_pItem[INVEN_BAG_QUEST][2] = ITEMSYSTEM_CreateItem(nQuest);
    INVEN_SortAll();
    CHECK(INVEN_GetItemCount(nStack) == 1035 && INVEN_GetItemCount(nSword) == 1);
    CHECK(INVEN_pItem[0][0] != NULL && INVEN_pItem[0][1] != NULL && INVEN_pItem[0][2] != NULL);
    for (int i = 3; i < nSize; i++)
        nGaps += INVEN_pItem[0][i] == NULL;
    CHECK(nGaps == nSize - 3 && INVEN_IsEmptyBag(2));
    if (nQuest >= 0)
        CHECK(INVEN_pItem[INVEN_BAG_QUEST][0] != NULL && INVEN_GetItemCount(nQuest) == 1);
    memcpy(apBefore, INVEN_pItem, sizeof apBefore);
    INVEN_SortAll();
    CHECK(memcmp(apBefore, INVEN_pItem, sizeof apBefore) == 0);
    clear_inventory();
    CHECK_POOLS_FULL();
}

/* PORT: "Sort Bag": as "Sort All", but the other bags stay as they are */
static void test_sort_bag(void)
{
    ITEM *apBefore[INVEN_BAG_COUNT][INVEN_SLOT_COUNT];
    const int nBag = find_bag(), nStack = find_stack_item(0), nQuest = find_stack_item(1);
    int nSword = 0, nSize, nFilled = 0;

    while (!(ITEMDATA_GetClass(ITEMDATABASE_GET(nSword))->nFlags & ITEMCLASS_WEAPON))
        nSword++;
    INVEN_Initialize();
    for (int i = -1; i <= INVEN_BAG_COUNT; i++) /* no bags, no such bag */
        INVEN_SortBag(i);
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[2] = ITEMSYSTEM_CreateItem(nBag);
    INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(nBag);
    nSize = INVEN_GetBagSize(0);
    INVEN_pItem[0][1] = ITEMSYSTEM_CreateItem(nSword);
    INVEN_pItem[0][3] = ITEMSYSTEM_CreateItem(nStack);
    INVEN_pItem[2][1] = ITEMSYSTEM_CreateItem(nSword);
    INVEN_pItem[2][3] = ITEMSYSTEM_CreateItem(nStack);
    INVEN_pItem[2][nSize - 1] = ITEMSYSTEM_CreateItem(nStack);
    ITEM_SetCount(INVEN_pItem[0][3], 9);
    ITEM_SetCount(INVEN_pItem[2][3], 960);
    ITEM_SetCount(INVEN_pItem[2][nSize - 1], 50);
    if (nQuest >= 0)
        INVEN_pItem[INVEN_BAG_QUEST][2] = ITEMSYSTEM_CreateItem(nQuest);
    memcpy(apBefore, INVEN_pItem, sizeof apBefore);
    INVEN_SortBag(1); /* no bag there */
    CHECK(memcmp(apBefore, INVEN_pItem, sizeof apBefore) == 0);
    INVEN_SortBag(2);
    CHECK(memcmp(apBefore[0], INVEN_pItem[0], sizeof apBefore[0]) == 0);
    CHECK(memcmp(apBefore[INVEN_BAG_QUEST], INVEN_pItem[INVEN_BAG_QUEST], sizeof apBefore[0]) == 0);
    for (int i = 0; i < nSize; i++)
        nFilled += INVEN_pItem[2][i] != NULL;
    CHECK(nFilled == 3 && INVEN_pItem[2][0] != NULL && INVEN_pItem[2][1] != NULL && INVEN_pItem[2][2] != NULL);
    CHECK(INVEN_GetItemCount(nStack) == 1019 && ITEM_GetCount(INVEN_pItem[0][3]) == 9);
    CHECK(INVEN_GetItemCount(nSword) == 2);
    if (nQuest >= 0) {
        INVEN_SortBag(INVEN_BAG_QUEST);
        CHECK(INVEN_pItem[INVEN_BAG_QUEST][0] == apBefore[INVEN_BAG_QUEST][2]);
        CHECK(INVEN_pItem[INVEN_BAG_QUEST][2] == NULL);
    }
    memcpy(apBefore, INVEN_pItem, sizeof apBefore);
    INVEN_SortBag(2);
    CHECK(memcmp(apBefore, INVEN_pItem, sizeof apBefore) == 0);
    clear_inventory();
    CHECK_POOLS_FULL();
}

/* PORT: what stacks here though the table does not say so, and what must not */
static void test_more_stacks(void)
{
    static const int aAlone[] = { 1, 2, 3, 4, 28, 29, 30, 31, 32, ITEMID_SKILLBOOK }; /* bags, jewels */
    int nMore = 0;

    INVEN_Initialize();
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++)
        INVEN_pBagSlot[nBag] = ITEMSYSTEM_CreateItem(find_bag());
    for (size_t i = 0; i < sizeof aAlone / sizeof aAlone[0]; i++)
        CHECK(!ITEMDATABASE_IsStack(aAlone[i]));
    /* the upper bits of a count are free in every stack of an older save, and are saved */
    for (s_nItem = 1; s_nItem < ITEMDATABASE_nRecordCount; s_nItem++) {
        ITEM *pItem, *pLoaded = NULL;
        uint8_t aSave[256];

        if (!ITEMDATABASE_IsStack(s_nItem))
            continue;
        pItem = ITEMSYSTEM_CreatePerfectItem(s_nItem);
        CHECK_ITEM(ITEM_GetCount(pItem) == 1 && ITEM_GetValueBits(pItem, 24, 22) == 0);
        for (int n = 1; n <= ITEM_STACK_MAX; n += 77) {
            const int nOther = ITEM_GetValueBits(pItem, 21, 0);

            ITEM_SetCount(pItem, n);
            SAVE_SaveItem(aSave, pItem);
            CHECK_ITEM(SAVE_LoadItem(aSave, &pLoaded, NULL) && ITEM_GetCount(pLoaded) == n);
            CHECK_ITEM(ITEM_GetValueBits(pLoaded, 21, 0) == nOther);
            ITEMPOOL_Free(pLoaded);
        }
        ITEMPOOL_Free(pItem);
    }
    for (s_nItem = 0; s_nItem < ITEMDATABASE_nRecordCount; s_nItem++) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(s_nItem);
        ITEM *pItem, *pPart;

        if ((ITEMDATA_GetClass(pData)->nFlags & (ITEMCLASS_EQUIP | ITEMCLASS_QUEST)) || (pData->nFlags & ITEMDATA_STACK)) {
            CHECK_ITEM(ITEMDATABASE_IsStack(s_nItem) == (pData->nFlags & ITEMDATA_STACK));
            continue;
        }
        if (!ITEMDATABASE_IsStack(s_nItem))
            continue;
        nMore++;
        /* picked up one by one: one place, ITEM_STACK_MAX at most */
        CHECK_ITEM(INVEN_SaveItemData(s_nItem, ITEM_STACK_MAX - 9));
        for (int n = 0; n < 10; n++)
            CHECK_ITEM(INVEN_SaveItem(ITEMSYSTEM_CreatePerfectItem(s_nItem)));
        CHECK_ITEM(ITEM_GetCount(INVEN_pItem[0][0]) == ITEM_STACK_MAX && ITEM_GetCount(INVEN_pItem[0][1]) == 1);
        CHECK_ITEM(INVEN_pItem[0][2] == NULL && INVEN_GetItemCount(s_nItem) == ITEM_STACK_MAX + 1);
        INVEN_RemoveItemData(s_nItem, ITEM_STACK_MAX - 9); /* the first place is what goes first */
        CHECK_ITEM(INVEN_GetItemCount(s_nItem) == 10);
        /* split for the shop, move, use, sort */
        pItem = INVEN_FindItem(s_nItem);
        pPart = ITEMSYSTEM_Divide(pItem, 4);
        CHECK_ITEM(pPart != NULL && ITEM_GetCount(pPart) == 4 && INVEN_GetItemCount(s_nItem) == 6);
        ITEMPOOL_Free(pPart);
        CHECK_ITEM(INVEN_MoveItem(pItem, 2, 2, 7) && INVEN_GetItemCount(s_nItem) == 6);
        INVEN_ConsumeItem(INVEN_pItem[2][7]);
        CHECK_ITEM(ITEM_GetCount(INVEN_pItem[2][7]) == 1 && INVEN_GetItemCount(s_nItem) == 5);
        INVEN_pItem[1][3] = ITEMSYSTEM_CreateItem(s_nItem); /* single ones, as in an old save */
        INVEN_pItem[1][5] = ITEMSYSTEM_CreateItem(s_nItem);
        INVEN_SortAll();
        CHECK_ITEM(ITEM_GetCount(INVEN_pItem[0][0]) == 7 && INVEN_GetItemCount(s_nItem) == 7);
        INVEN_RemoveItemData(s_nItem, -1);
        CHECK_ITEM(INVEN_IsEmptyBag(0) && INVEN_IsEmptyBag(1) && INVEN_IsEmptyBag(2));
    }
    CHECK(nMore == 15 + 1 + 3); /* emblems, the lamp, the chests */
    CHECK(INVEN_SaveItem(ITEMSYSTEM_CreatePerfectItem(28)) && INVEN_SaveItem(ITEMSYSTEM_CreatePerfectItem(28)));
    CHECK(INVEN_pItem[0][0] != NULL && INVEN_pItem[0][1] != NULL);
    clear_inventory();
    CHECK_POOLS_FULL();
}

/* PORT: the differences to what is worn */
static void test_comparison(void)
{
    ITEM *pWorn, *pNew;
    int nWeapon = 0;

    while (!(ITEMDATA_GetClass(ITEMDATABASE_GET(nWeapon))->nFlags & ITEMCLASS_WEAPON) ||
           !(ITEMDATA_GetClass(ITEMDATABASE_GET(nWeapon))->nClassMask >> s_sHero.nClass & 1))
        nWeapon++;
    pWorn = ITEMSYSTEM_CreateItem(nWeapon);
    pNew = ITEMSYSTEM_CreateItem(nWeapon);
    ITEM_SetItemLevel(pWorn, 1);
    ITEM_SetItemLevel(pNew, 60);
    UIDesc_MakeItem(pNew, &s_sHero); /* bare hands */
    CHECK(strstr(UIDesc_GetText(), "$M(+") != NULL && strstr(UIDesc_GetText(), "$R(-") == NULL);
    s_sHero.pEquip[CHAR_EQUIP_WEAPON] = pWorn;
    UIDesc_MakeItem(pNew, &s_sHero);
    CHECK(strstr(UIDesc_GetText(), "$M(+") != NULL && strstr(UIDesc_GetText(), "Compared with ") != NULL);
    UIDesc_MakeItem(pWorn, &s_sHero); /* worn: with nothing */
    CHECK(strstr(UIDesc_GetText(), "(+") == NULL && strstr(UIDesc_GetText(), "Compared with ") == NULL);
    s_sHero.pEquip[CHAR_EQUIP_WEAPON] = pNew;
    UIDesc_MakeItem(pWorn, &s_sHero);
    CHECK(strstr(UIDesc_GetText(), "$R(-") != NULL && balanced_text(UIDesc_GetText()));
    s_sHero.pEquip[CHAR_EQUIP_WEAPON] = NULL;
    ITEMPOOL_Free(pWorn);
    ITEMPOOL_Free(pNew);
    CHECK_POOLS_FULL();
}

/* PORT: a scroll teaches a new recipe each time, then none */
static void test_recipe_scrolls(void)
{
    MIXSYSTEM_Initialize();
    CHECK(!ITEMSYSTEM_IsSpentRecipe(ITEM_MONEY));
    for (int i = 0; i < ITEMMIXLINKBASE_nRecordCount; i++) {
        const int nItemID = ITEMMIXLINKBASE_GET(i)->nItemID;
        int nLearned = 0, nRecipe;

        if (i > 0 && ITEMMIXLINKBASE_GET(i - 1)->nItemID == nItemID)
            continue;
        CHECK(!ITEMSYSTEM_IsSpentRecipe(nItemID));
        while ((nRecipe = ITEMSYSTEM_DecideRecipeID(nItemID)) >= 0 && nLearned < 100) {
            CHECK(MIXSYSTEM_AddRecipeBook(nRecipe));
            nLearned++;
        }
        CHECK(nLearned >= 3 && nLearned < 100 && ITEMSYSTEM_IsSpentRecipe(nItemID));
    }
    CHECK(MIXSYSTEM_CalcRecipeListCount(MIXSYSTEM_TAB_BOOK) == ITEMMIXLINKBASE_nRecordCount);
    MIXSYSTEM_Initialize();
}

static void test_packs(void)
{
    int i, j;
    int nBag = find_bag();

    INVEN_Initialize();
    for (i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        if (!ITEMSYSTEM_IsPackItem(i) && !ITEMSYSTEM_IsItemBox(i) && !ITEMSYSTEM_IsSealed(i))
            continue;
        CHECK(!ITEMSYSTEM_IsPackItem(i) || !ITEMSYSTEM_ProcessUnpack(i)); /* no bag */
        for (j = 0; j < 5; j++)
            INVEN_pBagSlot[j] = ITEMSYSTEM_CreateItem(nBag);
        INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(nBag);
        if (ITEMSYSTEM_IsPackItem(i)) {
            CHECK(ITEMSYSTEM_ProcessUnpack(i));
            for (j = 0; j < ITEMPACKBASE_nRecordCount; j++) {
                const ITEMPACKBASE_Record *p = ITEMPACKBASE_GET(j);

                if (p->nPackItemID == i)
                    CHECK(INVEN_GetItemCount(p->nItemID) >= p->nCount);
            }
        } else if (ITEMSYSTEM_IsItemBox(i)) {
            CHECK(ITEMSYSTEM_OpenItemBox(i) && !INVEN_IsEmptyBag(0));
        } else {
            CHECK(ITEMSYSTEM_ReleaseSealed(i) && INVEN_HaveItem(ITEMID_SKILLBOOK));
            CHECK(SKILLTRAINBASE_GET(INVEN_FindItem(ITEMID_SKILLBOOK)->pOption->nValue)->nClass ==
                  i - ITEMID_SEALED_FIRST);
        }
        clear_inventory();
    }
    CHECK_POOLS_FULL();
}

/* ---- the map --------------------------------------------------------------------------------------- */
static void test_map_items(void)
{
    int nStack = find_stack_item(0);
    int nSword = find_item(ITEMCLASS_WEAPON, 1);
    int i;

    g_nGlobalCoolTimeCount = 100;
    MAPITEMSYSTEM_CreateItem(nStack, 5, 40, 50);
    CHECK(MAPITEMSYSTEM_nCount == 1 && ITEM_GetCount(MAPITEMSYSTEM_pPool[0].pItem) == 5);
    g_nGlobalCoolTimeCount = 101;
    MAPITEMSYSTEM_CreateItem(nSword, 40, 60, 70); /* more than there is room for */
    CHECK(MAPITEMSYSTEM_nCount == MAPITEMSYSTEM_POOL_SIZE);
    for (i = 0; i < MAPITEMSYSTEM_nCount; i++)
        CHECK(ITEM_GetID(MAPITEMSYSTEM_pPool[i].pItem) == nSword);
    MAPITEMSYSTEM_RemoveItem(nSword);
    CHECK(MAPITEMSYSTEM_nCount == 0);

    MAPITEMSYSTEM_CreateItem(nStack, 5, 40, 50);
    ITEMLOCSYSTEM_Initialize();
    ITEMLOCSYSTEM_Save();
    CHECK(ITEMLOCSYSTEM_nCount == 1);
    MAPITEMSYSTEM_Unload();
    CHECK(MAPITEMSYSTEM_nCount == 0);
    ITEMLOCSYSTEM_RemoveAll();

    MAPITEMSYSTEM_IsPickupMsgOn();
    MAPITEMSYSTEM_AddPickupMsg(&s_sHero, 1, 2, 3, 20, ITEMSYSTEM_MakeMoney(12), 2, PICKUPMSG_LIST);
    CHECK(MAPITEMSYSTEM_IsPickupMsgOn());
    CHECK(MAPITEMSYSTEM_GetPickupMsgHead() == &MAPITEM_PICKUPMSG_Pool[0]);
    for (i = 0; i < 39; i++)
        MAPITEMSYSTEM_ProcessPickupMsg();
    CHECK(MAPITEMSYSTEM_IsPickupMsgOn());
    MAPITEMSYSTEM_ProcessPickupMsg();
    CHECK(!MAPITEMSYSTEM_IsPickupMsgOn());
    CHECK(MAPITEMSYSTEM_GetPickupMsgHead() == NULL);

    MAPITEMSYSTEM_AddDrop(NULL, 10, 20, 30, 40, 0, ITEMSYSTEM_CreateItem(nSword));
    for (i = 0; i < 300 && MAPITEMSYSTEM_IsDropOn(); i++)
        MAPITEMSYSTEM_ProcessDrop();
    printf("map: a drop took %d frames\n", i);
    if (i < 300)
        CHECK(MAPITEMSYSTEM_nCount == 1 && MAPITEMSYSTEM_pPool[0].nX == 30);
    else
        MAPITEMDROP_Destroy();
    MAPITEMSYSTEM_Unload();
}

/* ---- recipes ------------------------------------------------------------------------------------------- */
static void test_mix(void)
{
    MIXSTUFFSLOT asSlot[16];
    int nBook = MIXSYSTEM_GetRecipeCount(MIXSYSTEM_TAB_BOOK);
    int nBag = find_bag();
    int nLast = RECIPEBASE_nRecordCount - 1; /* the last one of a book: that of trial.h needs none */
    int nMade = 0;
    int i, j;

    INVEN_Initialize();
    CHECK(MIXSYSTEM_GetRecipeCount(MIXSYSTEM_TAB_ALL) == RECIPEBASE_nRecordCount);
    CHECK(MIXSYSTEM_CalcRecipeListCount(MIXSYSTEM_TAB_BOOK) == 0);
    CHECK(!MIXSYSTEM_CreateRecipeList(MIXSYSTEM_TAB_BOOK, 100));
    if (nBook > 0) {
        while (nLast > 0 && !(RECIPEBASE_GET(nLast)->nFlags & RECIPE_BOOK))
            nLast--;
        CHECK(!MIXSYSTEM_AddRecipeBook(0));
        CHECK(MIXSYSTEM_AddRecipeBook(nLast));
        CHECK(!MIXSYSTEM_AddRecipeBook(nLast));
        CHECK(MIXSYSTEM_CreateRecipeList(MIXSYSTEM_TAB_BOOK, 0) && MIXSYSTEM_nRecipeListCount == 1);
        CHECK(MIXSYSTEM_pRecipeList[0] == nLast);
    }
    CHECK(MIXSYSTEM_CreateRecipeList(MIXSYSTEM_TAB_ALL, 255));
    CHECK(MIXSYSTEM_nRecipeListCount == RECIPEBASE_nRecordCount && MIXSYSTEM_pRecipeList[5] == 5);
    MEM_Free(MIXSYSTEM_pRecipeList);
    MIXSYSTEM_pRecipeList = NULL;

    for (i = 0; i < RECIPEBASE_nRecordCount; i++) {
        const RECIPEBASE_Record *pRecipe = RECIPEBASE_GET(i);
        ITEM *pItem = NULL;

        if (pRecipe->nStuffCount > 16 || MIXSYSTEM_IsNeedEuip(i))
            continue;
        for (j = 0; j < INVEN_BAG_COUNT; j++)
            INVEN_pBagSlot[j] = ITEMSYSTEM_CreateItem(nBag);
        MIXSYSTEM_MakeStuffSlot(i, asSlot);
        CHECK(MIXSYSTEM_GetResultItemCount(i, asSlot) == 0);
        for (j = 0; j < pRecipe->nStuffCount; j++)
            CHECK(MIXSYSTEM_GetStuffCount(i, j) == 0 ||
                  INVEN_SaveItemData(MIXSYSTEM_GetStuffItem(i, j), MIXSYSTEM_GetStuffCount(i, j)));
        MIXSYSTEM_MakeStuffSlot(i, asSlot);
        CHECK(MIXSYSTEM_GetResultItemCount(i, asSlot) == 1);
        CHECK(MIXSYSTEM_GetCost(i, NULL) >= 0);
        CHECK(MIXSYSTEM_CheckMixture(i, NULL) == MIXCHECK_OK);
        CHECK(MIXSYSTEM_MakeItem(i, &pItem) == 0 && pItem != NULL);
        CHECK(pItem != NULL && ITEM_GetID(pItem) == pRecipe->nResultItem);
        nMade++;
        MIXSYSTEM_UseStuff(i, asSlot);
        for (j = 0; j < INVEN_BAG_COUNT; j++)
            CHECK(INVEN_IsEmptyBag(j));
        if (pItem != NULL)
            ITEMPOOL_Free(pItem);
        clear_inventory();
    }
    CHECK(MIXSYSTEM_GetCost(0, NULL) == -1);
    CHECK_POOLS_FULL();
    printf("mix: %d of %d recipes made\n", nMade, RECIPEBASE_nRecordCount);
}

/* ---- BUFF and ACT ------------------------------------------------------------------------------------------ */
static void test_buff_act(void)
{
    BUFF *pList = NULL, *pBuff;
    ACT  *pActs = NULL, *pAct;
    int   anParam[4];
    int   nCount = 0, i;

    BUFFSYSTEM_Create();
    while ((pBuff = BUFFPOOL_Allocate()) != NULL) {
        BUFFPOOL_AddHead(&pList, pBuff);
        nCount++;
    }
    CHECK(nCount == BUFFPOOL_SIZE);
    BUFFPOOL_RemoveNode(&pList, pList, pList->pNext);
    pBuff = BUFFPOOL_Allocate();
    CHECK(pBuff != NULL && BUFFPOOL_Allocate() == NULL);
    BUFFPOOL_Free(pBuff);
    BUFFPOOL_FreeList(pList);
    CHECK(BUFFSYSTEM_GetBuffParam(1207, anParam) && anParam[0] == 12 && anParam[1] == 7);
    for (i = 0; i < BUFFUNITBASE_nRecordCount; i++)
        BUFFUNIT_GetValue(BUFFUNITBASE_GET(i), 505);
    BUFFSYSTEM_Destroy();

    ACTSYSTEM_Create();
    for (nCount = 0; (pAct = ACTSYSTEM_CreateAction(nCount)) != NULL; nCount++)
        ACTPOOL_AddTail(&pActs, pAct);
    CHECK(nCount == ACTPOOL_SIZE && pActs->nID == 0 && pActs->pNext->nID == 1);
    CHECK(ACTLIST_RemoveNode(&pActs, NULL, pActs)->nID == 1 && pActs->nID == 1);
    ACTPOOL_FreeList(pActs);
    for (i = 0; i < ACTDATABASE_nRecordCount; i++) {
        int nBuff = ACTSYSTEM_FindBuffID(i);

        CHECK(nBuff >= -1 && nBuff < BUFFDATABASE_nRecordCount);
        CHECK(ACT_GetMana(&s_sHero, i, 0) == 0);
        CHECK(ACT_GetMana(&s_sHero, i, 1) >= 0);
        CHECK(ACTDATA_GetActUnit(ACTDATABASE_GET(i), ACTDATABASE_GET(i)->nActUnitCount) == NULL);
    }
    for (i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *p = SKILLTRAINBASE_GET(i);
        int nTrain = ACTDATABASE_GET(p->nActID)->nLevelStep;

        /* an act points back at its training row */
        CHECK(p->nMaxLevel == 0 || nTrain == i);
        if (p->nMaxLevel != 0)
            CHECK(ACTSYSTEM_GetSkillParam(&s_sHero, p->nActID, 1, anParam) &&
                  anParam[0] == p->nNeedLevel);
    }
    ACTSYSTEM_Destroy();
}

/* ---- projectiles ------------------------------------------------------------------------ */
static int used_trans(void)
{
    int i, n = 0;

    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++)
        n += ACTTRANSSYSTEM_nUsedInfo >> i & 1;
    return n;
}

static void test_acttrans(void)
{
    /* dx, dy, angle of an animation, sprite step and quarter turn */
    static const int16_t anTurn[][5] = {
        { 100, 0, 0, 0, 270 },    { -100, 0, 180, 0, 90 },   { 0, 100, 90, 0, 0 },
        { 0, -100, 270, 0, 180 }, { 100, 40, 23, 3, 0 },     { 100, 100, 45, 2, 0 },
        { 40, 100, 68, 1, 0 },    { -100, 40, 157, 1, 90 },  { -40, 100, 112, 3, 90 },
        { -100, -40, 203, 3, 180 }, { -40, -100, 248, 1, 180 }, { 100, -40, 337, 1, 270 },
        { 100, -100, 315, 2, 270 }, { 40, -100, 292, 3, 270 }
    };
    static CHAR sTarget;
    ACTTRANS sTrans = { 0 };
    int anMoves[4] = { 0 };
    int nActs = 0, nMost = 0, nLongest = 0;
    int i, j, nDir;

    for (i = 0; i < (int)(sizeof(anTurn) / sizeof(anTurn[0])); i++) {
        ACTTRANSSYSTEM_SetRotate(&sTrans, anTurn[i][0], anTurn[i][1]);
        CHECK(sTrans.nAngle == anTurn[i][2]);
        CHECK(ACTTRANSSYSTEM_GetSpriteOffset(&sTrans, anTurn[i][0], anTurn[i][1]) == anTurn[i][3]);
        CHECK(sTrans.nAngle == anTurn[i][4]);
    }

    EFFECTSYSTEM_Create();
    CHARSYSTEM_Create(); /* the projectiles look for targets */
    HATESYSTEM_Create();
    CHARSTATEPOOL_Create();
    ACTTRANSSYSTEM_Create();
    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++)
        CHECK(ACTTRANSSYSTEM_Allocate() == i);
    CHECK(ACTTRANSSYSTEM_Allocate() == -1);
    ACTTRANSSYSTEM_Free(31);
    CHECK(ACTTRANSSYSTEM_Allocate() == 31);
    ACTTRANSSYSTEM_RemoveAll();
    CHECK(used_trans() == 0);

    sTarget.nType = 1;
    s_sHero.nX = 300;
    s_sHero.nY = 300;
    ACTTRANSSYSTEM_nTargetCount = 1;
    ACTTRANSSYSTEM_pTarget[0] = &sTarget;
    for (i = 0; i < ACTDATABASE_nRecordCount; i++) {
        const ACTDATABASE_Record *pAct = ACTDATABASE_GET(i);

        if (pAct->nActTransmit < 0 || pAct->nActTransmitCount == 0) {
            CHECK(ACTTRANSSYSTEM_Make(&s_sHero, &sTarget, i, 1) == NULL);
            continue;
        }
        nActs++;
        for (nDir = 0; nDir < 4; nDir++) {
            const ACTTRANSMITBASE_Record *pTransmit = ACTTRANSMITBASE_GET(pAct->nActTransmit);
            ACTTRANS *pTrans;
            int nFrames = 0;

            s_sHero.nDirection = (uint8_t)nDir;
            sTarget.nX = (int16_t)(s_sHero.nX + (nDir == 1 ? -130 : nDir == 3 ? 130 : 37));
            sTarget.nY = (int16_t)(s_sHero.nY + (nDir == 0 ? 110 : nDir == 2 ? -110 : -29));
            ACTTRANSSYSTEM_nCoordX[0] = sTarget.nX;
            ACTTRANSSYSTEM_nCoordY[0] = sTarget.nY;
            pTrans = ACTTRANSSYSTEM_Make(&s_sHero, &sTarget, i, 3);
            CHECK(pTrans != NULL);
            if (pTrans == NULL)
                continue;
            CHECK(pTrans == &ACTTRANSSYSTEM_pPool[0] && pTrans->nActID == i && pTrans->nActLevel == 3);
            CHECK(pTrans->nEffectID == pTransmit->nEffectID && pTrans->nMoveType == pTransmit->nMoveType);
            CHECK(used_trans() >= pAct->nActTransmitCount);
            anMoves[pTrans->nMoveType]++;
            if (used_trans() > nMost)
                nMost = used_trans();
            while (ACTTRANSSYSTEM_nUsedInfo != 0 && nFrames < 500) {
                int bDone[ACTTRANSSYSTEM_POOL_SIZE] = { 0 };

                for (j = 0; j < ACTTRANSSYSTEM_POOL_SIZE; j++)
                    bDone[j] = !(ACTTRANSSYSTEM_nUsedInfo >> j & 1) ||
                               ACTTRANSSYSTEM_pPool[j].nState == ACTTRANS_STATE_DONE;
                ACTTRANSSYSTEM_Draw();
                ACTTRANSSYSTEM_Process();
                EFFECTSYSTEM_Process();
                nFrames++;
                /* whoever moved ends exactly on its destination */
                for (j = 0; j < ACTTRANSSYSTEM_POOL_SIZE; j++) {
                    const ACTTRANS *p = &ACTTRANSSYSTEM_pPool[j];

                    if (!bDone[j] && p->nMoveType != ACTTRANS_MOVE_EFFECT)
                        CHECK(ACTTRANSSYSTEM_nUsedInfo >> j & 1);
                    if (!bDone[j] && p->nMoveType != ACTTRANS_MOVE_EFFECT &&
                        p->nState == ACTTRANS_STATE_DONE)
                        CHECK(p->nX == p->nDestX && p->nY == p->nDestY);
                }
            }
            if (nFrames > nLongest)
                nLongest = nFrames;
            CHECK(ACTTRANSSYSTEM_nUsedInfo == 0);
            ACTTRANSSYSTEM_RemoveAll();
            EFFECTSYSTEM_RemoveAll();
        }
        /* without a target nothing stays behind for the kinds that need one */
        if (ACTTRANSMITBASE_GET(pAct->nActTransmit)->nMoveType < ACTTRANS_MOVE_POSITION) {
            ACTTRANSSYSTEM_Make(&s_sHero, NULL, i, 1);
            CHECK(ACTTRANSSYSTEM_nUsedInfo == 0);
        }
        ACTTRANSSYSTEM_RemoveAll();
    }
    printf("projectiles: %d acts (%d effect, %d trace, %d position, %d target list), up to %d at once, "
           "longest %d frames\n", nActs, anMoves[0] / 4, anMoves[1] / 4, anMoves[2] / 4, anMoves[3] / 4,
           nMost, nLongest);
    CHECK(nActs > 0);
    ACTTRANSSYSTEM_nTargetCount = 0;
    ACTTRANSSYSTEM_Destroy();
    EFFECTSYSTEM_Destroy();
}

/* ---- the window: descriptions need a font; frame 1 on shows icons and a box -------------- */
static ITEM *s_apShown[4];

static int Test_Init(void *user)
{
    int w, h, i;
    ControlObject *pParent;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    if (!GRP_Initialize())
        return -1;
    GRPX_CreateFont();
    MATH_SetRandom(4);
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    CHECK(EXCELDATA_Create());
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    COLOR_Initialize();
    CHECK(SNASYS_Create());
    SNASYS_CreateGroup(1); /* icons */
    SNASYS_CreateGroup(7); /* effects */
    IMGSYS_Load();
    ITEMSYSTEM_Create();
    MAPITEMSYSTEM_Create();
    s_sHero.nType = CHAR_TYPE_PLAYER;
    s_sHero.nLevel = 30;
    PLAYER_pMainPlayer = &s_sHero;
    TouchHandle_Create();
    CHECK(InputLayer_Create() != NULL);
    pParent = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, 409, 420);
    UIDesc_Init();
    UIDesc_CreateControl(pParent, UIDESC_ITEM);

    test_cal();
    test_all_items();
    test_skill_descriptions();
    test_random_items();
    test_shop_gear();
    test_enchant();
    test_jewel_chaos();
    test_inventory();
    test_sort();
    test_sort_bag();
    test_more_stacks();
    test_comparison();
    test_recipe_scrolls();
    test_packs();
    test_map_items();
    CHECK_POOLS_FULL();
    test_mix();
    test_buff_act();
    test_acttrans();

    for (i = 0; i < 4; i++) {
        s_apShown[i] = ITEMSYSTEM_CreatePerfectItem(
            i == 3 ? find_stack_item(0) : find_item(i ? ITEMCLASS_ARMOUR : ITEMCLASS_WEAPON, 10 + 10 * i));
        ITEMSYSTEM_MakeOption(s_apShown[i]);
    }
    ITEM_SetGrade(s_apShown[0], 6);
    ITEMSYSTEM_MakeOption(s_apShown[0]);
    ITEM_SetCount(s_apShown[3], 25);
    UIDesc_MakeItem(s_apShown[0], &s_sHero);
    g_nGlobalCoolTimeCount = 5;
    MAPITEMSYSTEM_Add(ITEMSYSTEM_CreateItem(find_item(ITEMCLASS_ARMOUR, 30)), 100, 100);
    MAPITEMSYSTEM_CreateItem(find_stack_item(0), 3, 104, 104);
    MAPITEMSYSTEM_MakeMsg(100, 100);
    CHECK(MAPITEMSYSTEM_Msg.nCount == 2 && MAPITEMSYSTEM_Msg.nWidth > 20);
    return 0;
}

static void Test_Update(void *user, double dt)
{
    int i;

    (void)user;
    (void)dt;
    GRP_Clear(24, 32, 64);
    for (i = 0; i < 4; i++)
        ITEM_Draw(s_apShown[i], 300 + 40 * i, 300);
    MAPITEMSYSTEM_Draw();
    SGL_FrameBufferToScreen();
    UIDesc_Draw();
    for (i = 0; i < 4; i++)
        ITEM_DrawPorting(s_apShown[i], 560 + 90 * i, 60, 0, 1);
    ITEM_DrawByIDPorting(0x13, 600, 240, 0, 1, 7);
    MAPITEMSYSTEM_DrawMsg();
    SGL_Flush();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = { 0 };
    char  szPath[1024];
    FILE *f;
    int   nResult;

    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/game.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_item";
    app.init = Test_Init;
    app.update = Test_Update;
    nResult = plat_run(&app, &cfg);
    if (nResult == 0 && s_nFailed == 0)
        printf("item: all checks passed\n");
    return nResult != 0 ? nResult : s_nFailed != 0;
}
