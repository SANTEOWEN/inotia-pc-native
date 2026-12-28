/* dealsystem.c - DEALSYSTEM: the goods of the shops (dealsystem.h). */
#include "game/shop/dealsystem.h"

#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/materialseller.h"
#include "game/sys/cal.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"

#define SALE_EMPTY 1u /* DEALSALE.nFlags */

/* DROPINFOBASE rows for the random goods */
#define DROPINFO_SHOP      8
#define DROPINFO_SHOP_HERO 9

#define ITEMMAKE_TRIES   100 /* the item makers fail now and then */
#define GRADEKIND_BROKEN 7   /* ITEMSYSTEM_GenerateGrade */
#define GRADE_UNIQUE     10
#define BROKEN_CONDITION 50

DEALSALE   DEALSYSTEM_pSaleList[DEALSYSTEM_SALE_MAX];     /* 0x2eadb0 */
DEALSTATIC DEALSYSTEM_pStaticList[DEALSYSTEM_STATIC_MAX]; /* 0x2eb0b8 */
uint8_t    DEALSYSTEM_nStaticCount;                       /* 0x2eb1b8 */

static int DEALSALE_IsEmpty(const DEALSALE *pSale) /* inlined, name invented */
{
    return (pSale->nFlags & SALE_EMPTY) != 0;
}

/* 0x001a7d68 size 16 */
void DEALSALE_Initialize(DEALSALE *pSale)
{
    pSale->nFlags |= SALE_EMPTY;
    pSale->pItem = NULL;
}

/* 0x001a7d78 size 40 */
int DEALSYSTEM_GetSaleCount(void)
{
    int nCount = DEALSYSTEM_SALE_MAX;

    while (nCount > 0 && DEALSALE_IsEmpty(&DEALSYSTEM_pSaleList[nCount - 1]))
        nCount--;
    return nCount;
}

/* 0x001a7da0 size 60 */
int DEALSYSTEM_AddSaleDirect(ITEM *pItem, unsigned nSale)
{
    if (nSale >= DEALSYSTEM_SALE_MAX || !DEALSALE_IsEmpty(&DEALSYSTEM_pSaleList[nSale]))
        return 0;
    DEALSYSTEM_pSaleList[nSale].nFlags &= ~(uint64_t)SALE_EMPTY;
    DEALSYSTEM_pSaleList[nSale].pItem = pItem;
    return 1;
}

/* 0x001a7ddc size 40 */
int DEALSYSTEM_FindEmptySaleSlot(void)
{
    int i;

    for (i = 0; i < DEALSYSTEM_SALE_MAX; i++) {
        if (DEALSALE_IsEmpty(&DEALSYSTEM_pSaleList[i]))
            return i;
    }
    return -1;
}

/* 0x001a7e04 size 152 */
DEALSALE *DEALSYSTEM_FindSaleByID(const ITEM *pItem)
{
    int i;

    for (i = 0; pItem != NULL && i < DEALSYSTEM_SALE_MAX; i++) {
        DEALSALE *pSale = &DEALSYSTEM_pSaleList[i];

        if (!DEALSALE_IsEmpty(pSale) && ITEM_GetID(pSale->pItem) == ITEM_GetID(pItem))
            return pSale;
    }
    return NULL;
}

/* 0x001a7e9c size 76 */
DEALSALE *DEALSYSTEM_FindSale(const ITEM *pItem)
{
    int i;

    for (i = 0; pItem != NULL && i < DEALSYSTEM_SALE_MAX; i++) {
        DEALSALE *pSale = &DEALSYSTEM_pSaleList[i];

        if (!DEALSALE_IsEmpty(pSale) && pSale->pItem == pItem)
            return pSale;
    }
    return NULL;
}

/* 0x001a7ee8 size 80 */
int DEALSYSTEM_AddSale(ITEM *pItem)
{
    const int nSale = DEALSYSTEM_FindEmptySaleSlot();

    return DEALSYSTEM_AddSaleDirect(pItem, (unsigned)nSale) ? nSale : -1;
}

/* 0x001a7f38 size 128 : the original also hands over the level of the active
 * player, which ITEMSYSTEM_CreatePerfectItem does not take */
int DEALSYSTEM_AddSaleAsItemID(int nItemID)
{
    ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(nItemID);
    int nSale;

    if (pItem == NULL)
        return -1;
    nSale = DEALSYSTEM_AddSale(pItem);
    if (nSale < 0)
        ITEMPOOL_Free(pItem);
    return nSale;
}

/* ---- the rows of DEALINFOBASE (all part of MakeSale, names invented) ------------ */

/* Puts pItem up for sale and keeps it for nNPCID. 0: no room, pItem is freed */
static int DEALSYSTEM_AddSaleStatic(ITEM *pItem, int nNPCID)
{
    const int nSale = DEALSYSTEM_AddSale(pItem);

    if (nSale >= 0) {
        if (DEALSYSTEM_AddStatic(pItem, nNPCID, nSale))
            return 1;
        DEALSALE_Initialize(&DEALSYSTEM_pSaleList[nSale]);
    }
    ITEMPOOL_Free(pItem);
    return 0;
}

/* All equipment of the class whose level lies in the range */
static int DEALSYSTEM_MakeSaleLevel(const DEALINFOBASE_Record *pDeal, int nTask, int nItemClass)
{
    int nClassFlag, i;

    if (nTask == NPCTASK_WEAPON)
        nClassFlag = ITEMCLASS_WEAPON;
    else if (nTask == NPCTASK_ARMOUR)
        nClassFlag = ITEMCLASS_ARMOUR;
    else
        return 1;
    for (i = 0; i < ITEMDATABASE_nRecordCount; i++) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(i);

        if ((pData->nClassMask & ITEMDATA_NOSHOP) != 0 || pData->nLevel < pDeal->nValue4 ||
            pData->nLevel > pDeal->nValue6 || pData->nItemClass != nItemClass ||
            (ITEMDATA_GetClass(pData)->nFlags & nClassFlag) == 0)
            continue;
        if (DEALSYSTEM_AddSaleAsItemID(i) < 0)
            return 0;
    }
    return 1;
}

/* An item of one kind of drop, or NULL */
static ITEM *DEALSYSTEM_MakeDrop(int nDropInfo, int nKind, int nLevel, int nRange)
{
    const int nMin = nLevel - nRange / 2 < 2 ? 1 : nLevel - nRange / 2;
    ITEM *pItem = NULL;
    int nTry;

    for (nTry = 0; pItem == NULL && nTry < ITEMMAKE_TRIES; nTry++) {
        switch (nKind) {
        case 1:
            pItem = ITEMSYSTEM_MakeItem(nDropInfo, 0, nLevel);
            break;
        case 2:
            pItem = ITEMSYSTEM_MakeEquipEx(nMin, nLevel + nRange / 2, -1, 0);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            pItem = ITEMSYSTEM_MakeItem(nDropInfo, nKind - 1, nLevel);
            break;
        case 9:
            pItem = ITEMSYSTEM_MakeUnique(nLevel);
            break;
        case 10:
            pItem = ITEMSYSTEM_MakeEpic(nLevel);
            break;
        default:
            return NULL;
        }
    }
    if (nKind == 2 && pItem != NULL)
        ITEMSYSTEM_ApplySocket(pItem);
    return pItem;
}

/* The chance of one kind of drop in 1/10000; 0 for those a shop does not have */
static int DEALSYSTEM_GetDropRate(const DROPINFOBASE_Record *pDrop, int nKind, int nLevel)
{
    if (nKind >= 1 && nKind <= 6)
        return pDrop->nRate[nKind];
    if (nKind == 9 || nKind == 10)
        return CAL_Calculate(MEMORYTEXT_GetText_E(pDrop->nRateExpr[nKind - 9]), &nLevel, 1);
    return 0;
}

/* nValue6 times the first kind of drop whose chance comes up, perhaps none */
static int DEALSYSTEM_MakeSaleRandom(const DEALINFOBASE_Record *pDeal, int nNPCID, int nTask)
{
    int nDropInfo, nLevel, i;

    if (nTask == NPCTASK_RANDOM_HERO) {
        nDropInfo = DROPINFO_SHOP_HERO;
        nLevel = PLAYER_pMainPlayer->nLevel;
    } else if (nTask == NPCTASK_RANDOM) {
        nDropInfo = DROPINFO_SHOP;
        nLevel = MAPINFOBASE_GET(MAP_nID)->nLevel;
    } else {
        return 0;
    }
    for (i = 0; i < pDeal->nValue6; i++) {
        int nKind;

        for (nKind = 0; nKind < 12; nKind++) {
            const int nRoll = MATH_GetRandom(0, 9999);
            ITEM *pItem;

            if (nRoll >= DEALSYSTEM_GetDropRate(DROPINFOBASE_GET(nDropInfo), nKind, nLevel))
                continue;
            pItem = DEALSYSTEM_MakeDrop(nDropInfo, nKind, nLevel, pDeal->nValue4);
            if (pItem == NULL)
                continue;
            if (!DEALSYSTEM_AddSaleStatic(pItem, nNPCID))
                return 0;
            break;
        }
    }
    return 1;
}

static int DEALSYSTEM_MakeSaleBroken(const DEALINFOBASE_Record *pDeal, int nNPCID)
{
    const int nHero = PLAYER_pMainPlayer->nLevel;
    const int nLow = (nHero < 6 ? 6 : nHero) - 5;
    int nLevel, nMin, nMax, i;

    nLevel = MATH_GetRandom(nLow, nHero + 5);
    nLevel = (nLevel + MATH_GetRandom(nLow, nHero + 5)) / 2;
    nMin = (nLevel < 6 ? 6 : nLevel) - 5;
    nMax = nLevel + 2 > nMin ? nLevel + 2 : nMin;
    for (i = 0; i < pDeal->nValue6; i++) {
        const int nGrade = ITEMSYSTEM_GenerateGrade(GRADEKIND_BROKEN);
        ITEM *pItem;

        if (nGrade == GRADE_UNIQUE) {
            pItem = ITEMSYSTEM_MakeUnique(nMax);
        } else {
            pItem = ITEMSYSTEM_MakeEquipEx(nMin, nMax, nGrade, GRADEKIND_BROKEN);
            if (pItem != NULL)
                ITEMSYSTEM_ApplySocket(pItem);
        }
        if (pItem == NULL)
            continue;
        ITEM_SetCount(pItem, BROKEN_CONDITION);
        if (!DEALSYSTEM_AddSaleStatic(pItem, nNPCID))
            return 0;
    }
    return 1;
}

/* PORT: offline. What merchandise dealers have besides the rows of DEALINFOBASE: the
 * largest bag, the scrolls and potions that were sold for gems, and the emblem that only
 * fell from monsters. nPrice 0: that of ITEMDATABASE; two have none there, and the elixir,
 * a skill point, and the emblem, a mercenary, would be cheap. */
typedef struct OFFLINEGOODS {
    uint16_t nItemID;
    uint16_t nPrice;
} OFFLINEGOODS;

static const OFFLINEGOODS s_aOfflineGoods[] = {
    { 4, 0 },       /* infinity bag, 16 places */
    { 13, 0 },      /* life potion (XL) */
    { 14, 0 },      /* elixir */
    { 15, 20000 },  /* supreme elixir */
    { 946, 0 },     /* sp. weapon enhance scroll */
    { 947, 0 },     /* sp. armour enhance scroll */
    { 20, 0 },      /* chaos weapon scroll */
    { 25, 0 },      /* chaos armour scroll */
    { 1010, 3000 }, /* potential boost scroll */
    { 1011, 5000 }, /* EXP amplification scroll */
    { 48, 5000 }    /* divine mercenary emblem */
};
#define OFFLINEGOODS_COUNT ((int)(sizeof s_aOfflineGoods / sizeof s_aOfflineGoods[0]))

#define ITEM_OF_FAIRY 4 /* any that does not stack and is no equipment */

static int s_bMerchandise; /* what is for sale: NPCTASK_GOODS */

int DEALSYSTEM_IsMerchandise(void)
{
    return s_bMerchandise;
}

static const ITEM *s_pFairy; /* the one in the list */
static int s_bMaterialShop;  /* the list is that of the materials dealer */

int DEALSYSTEM_IsMaterialShop(void)
{
    return s_bMaterialShop;
}

int DEALSYSTEM_IsFairy(const ITEM *pItem)
{
    return pItem != NULL && pItem == s_pFairy;
}

/* The last one, so that no gap is left */
static void DEALSYSTEM_AddFairy(void)
{
    int nSale;

    s_pFairy = NULL;
    if (FAIRY_Has(FAIRY_GOLD))
        return;
    nSale = DEALSYSTEM_AddSaleAsItemID(ITEM_OF_FAIRY);
    if (nSale >= 0)
        s_pFairy = DEALSYSTEM_pSaleList[nSale].pItem;
}

void DEALSYSTEM_SellFairy(void)
{
    DEALSALE *pSale = DEALSYSTEM_FindSale(s_pFairy);

    if (pSale != NULL) {
        ITEMPOOL_Free(pSale->pItem);
        DEALSALE_Initialize(pSale);
    }
    s_pFairy = NULL;
    FAIRY_Give(FAIRY_GOLD);
}

static void DEALSYSTEM_AddOfflineGoods(void)
{
    for (int i = 0; i < OFFLINEGOODS_COUNT; i++)
        DEALSYSTEM_AddSaleAsItemID(s_aOfflineGoods[i].nItemID);
    if (TELEPORT_GetScrollID() >= 0)
        DEALSYSTEM_AddSaleAsItemID(TELEPORT_GetScrollID());
    DEALSYSTEM_AddFairy();
}

int64_t DEALSYSTEM_GetOfflinePrice(int nItemID)
{
    for (int i = 0; i < OFFLINEGOODS_COUNT; i++) {
        if (s_aOfflineGoods[i].nItemID == nItemID)
            return s_aOfflineGoods[i].nPrice;
    }
    return 0;
}

/* 0x001a7fb8 size 2092 : 0 when the row is not for this NPC or an item could not
 * be made or had no room */
int DEALSYSTEM_MakeSale(int nNPCID, int nTask, int nRow, int bHasStatic, int nItemClass)
{
    const DEALINFOBASE_Record *pDeal = DEALINFOBASE_GET(nRow);

    if (pDeal->nNpcID != nNPCID || (bHasStatic && pDeal->nKind >= 5 && pDeal->nKind <= 8))
        return 0;
    switch (pDeal->nKind) {
    case DEALKIND_ITEM:
        return DEALSYSTEM_AddSaleAsItemID(pDeal->nValue4) >= 0;
    case DEALKIND_LEVEL:
        return DEALSYSTEM_MakeSaleLevel(pDeal, nTask, nItemClass);
    case DEALKIND_RANDOM:
        return DEALSYSTEM_MakeSaleRandom(pDeal, nNPCID, nTask);
    case DEALKIND_BROKEN:
        return DEALSYSTEM_MakeSaleBroken(pDeal, nNPCID);
    default:
        return 1;
    }
}

/* 0x001a87e4 size 68 */
int DEALSYSTEM_AddStatic(ITEM *pItem, int nNPCID, int nSale)
{
    DEALSTATIC *pStatic = &DEALSYSTEM_pStaticList[DEALSYSTEM_nStaticCount];

    if (DEALSYSTEM_nStaticCount >= DEALSYSTEM_STATIC_MAX)
        return 0;
    DEALSYSTEM_nStaticCount++;
    pStatic->pItem = pItem;
    pStatic->nNPCID = (int16_t)nNPCID;
    pStatic->nSale = (int16_t)nSale;
    return 1;
}

/* 0x001a8828 size 388 : forgets the old list; DEALSYSTEM_UnloadSale frees it.
 * PORT: a static item that was sold (pItem NULL) is left out; the original puts
 * a used place without an item into the list and the shop shows a gap. */
void DEALSYSTEM_MakeSaleList(int nNPCID, int nTask, int nItemClass)
{
    int bHasStatic, i;

    for (i = 0; i < DEALSYSTEM_SALE_MAX; i++)
        DEALSALE_Initialize(&DEALSYSTEM_pSaleList[i]);
    for (i = 0; i < DEALSYSTEM_nStaticCount; i++) {
        const DEALSTATIC *pStatic = &DEALSYSTEM_pStaticList[i];

        if (pStatic->nNPCID == nNPCID)
            DEALSYSTEM_AddSaleDirect(pStatic->pItem, (uint16_t)pStatic->nSale);
    }
    bHasStatic = DEALSYSTEM_FindStaticByNPC(nNPCID);
    for (i = 0; i < DEALINFOBASE_nRecordCount; i++)
        DEALSYSTEM_MakeSale(nNPCID, nTask, i, bHasStatic, nItemClass);
    s_bMerchandise = nTask == NPCTASK_GOODS;
    s_bMaterialShop = nTask == NPCTASK_MATERIALS; /* PORT */
    if (s_bMerchandise)
        DEALSYSTEM_AddOfflineGoods(); /* PORT: offline */
    else if (s_bMaterialShop)
        MATERIALSELLER_AddGoods(); /* PORT */
}

/* 0x001a89ac size 60 */
int DEALSYSTEM_FindStaticByNPC(int nNPCID)
{
    int i;

    for (i = 0; i < DEALSYSTEM_nStaticCount; i++) {
        if (DEALSYSTEM_pStaticList[i].nNPCID == nNPCID)
            return 1;
    }
    return 0;
}

/* 0x001a89e8 size 160 */
void DEALSYSTEM_UnloadSale(void)
{
    int i;

    s_pFairy = NULL; /* PORT */
    s_bMerchandise = 0;
    s_bMaterialShop = 0;
    for (i = 0; i < DEALSYSTEM_SALE_MAX; i++) {
        DEALSALE *pSale = &DEALSYSTEM_pSaleList[i];

        if (DEALSALE_IsEmpty(pSale))
            continue;
        if (pSale->pItem != NULL && DEALSYSTEM_FindStatic(pSale->pItem) == NULL)
            ITEMPOOL_Free(pSale->pItem);
        DEALSALE_Initialize(pSale);
    }
}

/* 0x001a8a88 size 64 */
DEALSTATIC *DEALSYSTEM_FindStatic(const ITEM *pItem)
{
    int i;

    for (i = 0; pItem != NULL && i < DEALSYSTEM_nStaticCount; i++) {
        if (DEALSYSTEM_pStaticList[i].pItem == pItem)
            return &DEALSYSTEM_pStaticList[i];
    }
    return NULL;
}

/* 0x001a8ac8 size 224 */
void DEALSYSTEM_UnloadStatic(void)
{
    int i;

    DEALSYSTEM_UnloadSale();
    for (i = 0; i < DEALSYSTEM_nStaticCount; i++) {
        if (DEALSYSTEM_pStaticList[i].pItem != NULL)
            ITEMPOOL_Free(DEALSYSTEM_pStaticList[i].pItem);
        DEALSYSTEM_pStaticList[i].pItem = NULL;
    }
    DEALSYSTEM_nStaticCount = 0;
}

/* 0x001a8ba8 size 156 : leaves DEALSYSTEM_pSaleList alone.
 * PORT: all zero, that list reads as 48 used places without an item until the
 * first shop is opened; nothing looks at it before. */
void DEALSYSTEM_Initialize(void)
{
    int i;

    DEALSYSTEM_nStaticCount = 0;
    for (i = 0; i < DEALSYSTEM_STATIC_MAX; i++) {
        DEALSYSTEM_pStaticList[i].nNPCID = -1;
        DEALSYSTEM_pStaticList[i].nSale = 0;
        DEALSYSTEM_pStaticList[i].pItem = NULL;
    }
}

/* 0x001a8c44 size 160 */
void DEALSYSTEM_UnloadAll(void)
{
    DEALSYSTEM_UnloadSale();
    DEALSYSTEM_UnloadStatic();
}

/* 0x001a8ce4 size 128 */
void DEALSYSTEM_ClearItem(const ITEM *pItem)
{
    DEALSTATIC *pStatic = DEALSYSTEM_FindStatic(pItem);
    DEALSALE *pSale = DEALSYSTEM_FindSale(pItem);

    if (pStatic != NULL)
        pStatic->pItem = NULL;
    if (pSale != NULL)
        DEALSALE_Initialize(pSale);
}
