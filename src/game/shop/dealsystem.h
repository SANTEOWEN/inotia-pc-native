/* dealsystem.h - DEALSYSTEM: what an NPC has for sale. The list is made from
 * DEALINFOBASE each time a shop opens; the random goods of an NPC ("static")
 * are kept until the player leaves the map. */
#ifndef INOTIA_GAME_SHOP_DEALSYSTEM_H
#define INOTIA_GAME_SHOP_DEALSYSTEM_H

#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEALSYSTEM_SALE_MAX   48
#define DEALSYSTEM_STATIC_MAX 16

enum { /* what an NPC does; NPCFUNCBASE rows (names invented) */
    NPCTASK_WEAPON  = 1,
    NPCTASK_ARMOUR  = 2,
    NPCTASK_GOODS   = 3,
    NPCTASK_RANDOM  = 4, /* random goods by the level of the map */
    NPCTASK_BROKEN  = 5, /* broken equipment */
    NPCTASK_RANDOM_HERO = 6, /* random goods by the level of the hero */
    NPCTASK_MATERIALS = 51 /* PORT: NPCFUNC_MATERIALS, what crafting needs (materialseller.h) */
};

enum { /* DEALINFOBASE_Record.nKind (names invented) */
    DEALKIND_ITEM   = 0, /* the item nValue4 */
    DEALKIND_LEVEL  = 1, /* equipment of the levels nValue4 to nValue6 */
    DEALKIND_RANDOM = 5, /* nValue6 items; nValue4: range of the levels of equipment */
    DEALKIND_BROKEN = 8  /* nValue6 broken pieces of equipment */
};

typedef struct DEALSALE { /* 0x10 bytes */
    uint64_t nFlags;      /* +0 bit 0: empty */
    ITEM    *pItem;       /* +8 */
} DEALSALE;

typedef struct DEALSTATIC { /* 0x10 bytes */
    int16_t nNPCID;       /* +0 -1 = free */
    int16_t nSale;        /* +2 its place in DEALSYSTEM_pSaleList */
    uint8_t unk_4[4];
    ITEM   *pItem;        /* +8 NULL: sold */
} DEALSTATIC;

extern DEALSALE   DEALSYSTEM_pSaleList[DEALSYSTEM_SALE_MAX];
extern DEALSTATIC DEALSYSTEM_pStaticList[DEALSYSTEM_STATIC_MAX];
extern uint8_t    DEALSYSTEM_nStaticCount;

void DEALSALE_Initialize(DEALSALE *pSale);
int  DEALSYSTEM_GetSaleCount(void); /* up to the last used place, gaps count too */
int  DEALSYSTEM_AddSaleDirect(ITEM *pItem, unsigned nSale); /* 0: the place is taken */
int  DEALSYSTEM_FindEmptySaleSlot(void); /* -1 none */
DEALSALE *DEALSYSTEM_FindSaleByID(const ITEM *pItem); /* the same ITEMDATABASE id */
DEALSALE *DEALSYSTEM_FindSale(const ITEM *pItem);
int  DEALSYSTEM_AddSale(ITEM *pItem); /* the place, or -1 */
int  DEALSYSTEM_AddSaleAsItemID(int nItemID);
/* Adds what DEALINFOBASE row nRow says when it is about nNPCID. nTask: NPCTASK_*;
 * bHasStatic: the random goods exist already; nItemClass: for DEALKIND_LEVEL */
int  DEALSYSTEM_MakeSale(int nNPCID, int nTask, int nRow, int bHasStatic, int nItemClass);
int  DEALSYSTEM_AddStatic(ITEM *pItem, int nNPCID, int nSale);
void DEALSYSTEM_MakeSaleList(int nNPCID, int nTask, int nItemClass);
int  DEALSYSTEM_FindStaticByNPC(int nNPCID);
int64_t DEALSYSTEM_GetOfflinePrice(int nItemID); /* PORT: offline; 0: as in ITEMDATABASE */
int  DEALSYSTEM_IsMerchandise(void); /* PORT: the list is that of a merchandise dealer */
/* PORT: merchandise dealers have the gold fairy (fairy.h) until it is bought. In their list it is
 * an ITEM that nobody can get; name, picture, text and price ask for it here. */
int  DEALSYSTEM_IsFairy(const ITEM *pItem);
void DEALSYSTEM_SellFairy(void); /* it goes to the hero; the money is the caller's */
int  DEALSYSTEM_IsMaterialShop(void); /* PORT: the list is that of materialseller.h */
void DEALSYSTEM_UnloadSale(void); /* frees all but the static items */
DEALSTATIC *DEALSYSTEM_FindStatic(const ITEM *pItem);
void DEALSYSTEM_UnloadStatic(void);
void DEALSYSTEM_Initialize(void);
void DEALSYSTEM_UnloadAll(void);
void DEALSYSTEM_ClearItem(const ITEM *pItem); /* it was sold: forgets it, frees nothing */

#ifdef __cplusplus
}
#endif
#endif
