/* materialseller.c - see materialseller.h. */
#include "game/event/materialseller.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/event/npc.h"
#include "game/shop/dealsystem.h"
#include "game/sys/memorytext.h"

#define LOOK_NPC 203 /* NPCINFOBASE, a dwarf of the mines */

enum { TABLE_INFO, TABLE_FUNC, TABLE_LINK, TABLE_DESC, TABLE_COUNT };

static EXTRATABLE s_aTable[TABLE_COUNT];
static int s_nID = -1;

/* ---- the NPC ------------------------------------------------------------------------- */

void MATERIALSELLER_Destroy(void)
{
    for (int i = 0; i < TABLE_COUNT; i++) {
        EXTRATABLE_RemoveRow(&s_aTable[i]);
    }
    s_nID = -1;
}

void MATERIALSELLER_Create(void)
{
    NPCINFOBASE_Record *pInfo;
    NPCFUNCBASE_Record *pFunc;
    NPCFUNCLINKBASE_Record *pLink;
    NPCDESCBASE_Record *pDesc;

    MATERIALSELLER_Destroy();
    if (NPCFUNCBASE_nRecordCount != NPCFUNC_MATERIALS || NPCINFOBASE_nRecordCount <= LOOK_NPC) {
        return; /* the data of another version */
    }
    pInfo = EXTRATABLE_ADD(&s_aTable[TABLE_INFO], NPCINFOBASE);
    pFunc = EXTRATABLE_ADD(&s_aTable[TABLE_FUNC], NPCFUNCBASE);
    pLink = EXTRATABLE_ADD(&s_aTable[TABLE_LINK], NPCFUNCLINKBASE);
    pDesc = EXTRATABLE_ADD(&s_aTable[TABLE_DESC], NPCDESCBASE);
    if (pInfo == NULL || pFunc == NULL || pLink == NULL || pDesc == NULL) {
        MATERIALSELLER_Destroy();
        return;
    }
    s_nID = NPCINFOBASE_nRecordCount - 1;
    *pInfo = *NPCINFOBASE_GET(LOOK_NPC);
    pInfo->nNameText = MEMORYTEXT_MATERIAL_NAME;
    pInfo->nMinimapIcon = 0; /* a mark, like the other dealers */
    pFunc->nNameText = MEMORYTEXT_MATERIAL_SHOP;
    pFunc->nPriceRate = 100;
    pLink->nNpcID = (uint16_t)s_nID;
    pLink->nFuncID = NPCFUNC_MATERIALS;
    pDesc->nNpcID = (uint16_t)s_nID;
    pDesc->nDescText = MEMORYTEXT_MATERIAL_TALK;
}

int MATERIALSELLER_GetID(void)
{
    return s_nID;
}

/* ---- where --------------------------------------------------------------------------- */

typedef struct SELLERPLACE {
    uint16_t nMapID;
    uint8_t  nCX, nCY; /* a cell near the merchandise dealer that is no way through */
} SELLERPLACE;

static const SELLERPLACE s_aPlace[] = {
    {0, 6, 19},    /* Shadow Tribe's Camp */
    {20, 26, 22},  /* Shadow Hall */
    {27, 12, 25},  /* Inside Arnen Castle */
    {28, 2, 24},   /* Northwest side of Arnen Castle */
    {40, 8, 8},    /* Merchandise Store of Berkel Capital */
    {44, 34, 8},   /* Hakan Desert 3 */
    {47, 24, 5},   /* Goblin's Lair 2 */
    {56, 13, 8},   /* Goblins Store */
    {63, 13, 8},   /* Kamuran Village */
    {67, 4, 20},   /* Dwarf Village */
    {93, 17, 15},  /* Pendrik Village */
    {125, 17, 11}, /* Steel Orc Village */
    {136, 16, 28}, /* Bone Orc District 2 */
    {172, 27, 15}, /* Eternal World 1 */
    {185, 8, 21},  /* Rinoen Village */
    {190, 10, 10}, /* Deponin Dealers Union */
    {211, 27, 5},  /* Eldorn Forest 2 */
    {214, 20, 33}, /* Piolren Meadows 7 */
    {224, 11, 14}, /* Piolren Meadows 4 */
    {228, 14, 24}, /* Snow Fey Village */
    {252, 37, 10}, /* Snowfield 2 */
    {265, 7, 19},  /* Drow's Soul District 1 */
    {296, 8, 14},  /* Room of Patience */
    {308, 9, 14},  /* Road of Crusade */
    {323, 13, 9},  /* Mist Village Store */
};

static const CHAR *materialseller_FindMerchandiseDealer(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == CHAR_TYPE_NPC && NPCSYSTEM_GetFuncID(pChar->nID) == NPCFUNC_GOODS) {
            return pChar;
        }
    }
    return NULL;
}

void MATERIALSELLER_OnMapLoad(void)
{
    const CHAR *pDealer;
    CHAR *pSeller;

    if (s_nID < 0) {
        return;
    }
    pDealer = materialseller_FindMerchandiseDealer();
    for (size_t i = 0; pDealer != NULL && i < sizeof s_aPlace / sizeof s_aPlace[0]; i++) {
        if (s_aPlace[i].nMapID != MAP_nID) {
            continue;
        }
        pSeller = CHARSYSTEM_Produce(CHAR_TYPE_NPC, s_nID);
        if (pSeller != NULL) {
            pSeller->nX = (int16_t)(s_aPlace[i].nCX * 16 + 8);
            pSeller->nY = (int16_t)(s_aPlace[i].nCY * 16 + 8);
            CHAR_SetDirection(pSeller, pDealer->nDirection);
        }
        return;
    }
}

/* ---- the goods ------------------------------------------------------------------------ */

typedef struct SELLERGOODS {
    uint16_t nItemID;
    uint16_t nPrice;
} SELLERGOODS;

/* Common materials cost about twice what ITEMDATABASE says, which is ten times what a shop pays for
 * them; nothing that they make sells for more than it took (test_shop.c). The rare ones are dearer:
 * what they make is strong. A Transcendent Flower and 4 Dust of Death make a Supreme Elixir, a skill
 * point, so together they are not cheaper than the 10000 of the merchandise dealers. */
static const SELLERGOODS s_aGoods[] = {
    {33, 250},   /* mithril */
    {35, 180},   /* leather */
    {41, 180},   /* magic cloth */
    {36, 180},   /* bloody fur */
    {40, 180},   /* sharp claw */
    {28, 100},   /* novice jewel; the others are made of it */
    {57, 20},    /* leaf of life */
    {58, 60},    /* fruit of cause */
    {59, 180},   /* root of soul */
    {60, 600},   /* magic branch */
    {38, 600},   /* spell crystal */
    {37, 600},   /* dust of death */
    {39, 8000},  /* palpitant crystal */
    {34, 10000}, /* chaos scale */
    {61, 18000}, /* transcendent flower */
    {707, 500},  /* recipes: D armour; that for D weapons (706) comes from its quest alone */
    {708, 1500}, /* C weapon */
    {709, 1500}, /* C armour */
    {710, 3000}, /* B weapon */
    {711, 3000}, /* B armour 1 */
    {712, 3000}, /* B armour 2 */
    {713, 5000}, /* A weapon */
    {714, 8000}, /* S weapon */
    {715, 8000}, /* S armour 1 */
    {716, 8000}, /* S armour 2 */
    {717, 8000}, /* S armour 3 */
};
#define GOODS_COUNT ((int)(sizeof s_aGoods / sizeof s_aGoods[0]))

void MATERIALSELLER_AddGoods(void)
{
    for (int i = 0; i < GOODS_COUNT; i++) {
        if (!ITEMSYSTEM_IsSpentRecipe(s_aGoods[i].nItemID)) {
            DEALSYSTEM_AddSaleAsItemID(s_aGoods[i].nItemID);
        }
    }
}

int64_t MATERIALSELLER_GetPrice(const ITEM *pItem)
{
    if (!DEALSYSTEM_IsMaterialShop() || DEALSYSTEM_FindSale(pItem) == NULL) {
        return 0;
    }
    for (int i = 0; i < GOODS_COUNT; i++) {
        if (s_aGoods[i].nItemID == ITEM_GetID(pItem)) {
            return s_aGoods[i].nPrice;
        }
    }
    return 0;
}
