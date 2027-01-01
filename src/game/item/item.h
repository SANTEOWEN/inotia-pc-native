/* item.h - items and where they are kept: ITEM, its options (ITEMOPT), the
 * inventory (INVEN), items on the map (MAPITEM, ITEMLOC, drop animation and
 * pick-up texts) and ITEMSYSTEM, which makes and changes them.
 *
 * An item is a row of ITEMDATABASE plus an ITEM, 0x28 bytes from ITEMPOOL. */
#ifndef INOTIA_GAME_ITEM_ITEM_H
#define INOTIA_GAME_ITEM_ITEM_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/ui/container.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

/* ---- ITEMOPT: one option of an item, 0x10 bytes from ITEMOPTPOOL ---------- */
enum { /* ITEMOPT.nInfo bits 13-15 */
    ITEMOPT_KIND_ITEM  = 0, /* rolled, fixed for the item, or a book's skill */
    ITEMOPT_KIND_JEWEL = 1, /* from a jewel put into a socket */
    ITEMOPT_KIND_2     = 2  /* has a colour of its own in UIDesc_AddOption; PORT: armortrait.h, nothing else makes it */
};

typedef struct ITEMOPT {
    uint16_t        nInfo;  /* +0 bits 0-6: ITEMOPTINFOBASE id; bits 13-15: ITEMOPT_KIND_* */
    int16_t         nValue; /* +2 for option 36 the SKILLTRAINBASE id */
    uint8_t         unk_4[4];
    struct ITEMOPT *pNext;  /* +8 */
} ITEMOPT;

#define ITEMOPT_ID_SKILL 36 /* the only option of a skill book */

/* ---- ITEM ----------------------------------------------------------------- */
#define ITEM_MONEY        0   /* the item id of gold; nValue is the amount */
#define ITEM_STACK_MAX    999 /* PORT: 99 in the original */
#define ITEM_CONDITION_OK 100 /* equipment: ITEM_GetCount below it = broken */
#define ITEM_GRADE_NORMAL 2   /* ITEMGRADEBASE row without a name of its own */
#define ITEM_GRADE_COUNT  15

enum { /* ITEM.nEnchant bits 0-1 */
    ITEM_CHAOS_HIGH = 1, /* red name (ITEMSYSTEM_MakeChaos with bHigh) */
    ITEM_CHAOS      = 2, /* orange name */
    ITEM_CHAOS_MASK = 3
};

typedef struct ITEM {
    uint64_t nUID;      /* +0 APPINFO_AllocateItemUID */
    uint16_t nInfo;     /* +8 bits 2-5: ITEMGRADEBASE id; bits 6-15: ITEMDATABASE id;
                         * PORT: bits 0-1, never used before, are its bits 10 and 11 */
    uint8_t  unk_a[6];
    int64_t  nValue;    /* +0x10 depends on the item; all but gold keep 32 bits.
                         *   gold       the amount
                         *   all others bits 25-31: count when stackable, condition when
                         *              equipment (100, below: broken)
                         *   equipment  bits 0-7: chaos level (signed),
                         *              bits 8-15: chaos rate in percent
                         *   jewel      bits 0-10: option value, bits 11-17: level,
                         *              bits 18-23: ITEMOPTINFOBASE id
                         *   bag        bits 0-24: number of slots (ITEMSTATICBASE)
                         *   mercenary  bits 0-7: CHARCLASSBASE id
                         *   seal */
    uint8_t  nMagicRate; /* +0x18 weapons: magic damage in percent of the damage */
    uint8_t  nSocket;    /* +0x19 bits 0-3: jewels in sockets; bits 4-7: sockets */
    uint16_t nEnchant;   /* +0x1a bits 0-1: ITEM_CHAOS_*; bits 2-5: enchants left;
                          *       bits 6-10: enchant level; bits 11-15: ITEMENCHANTBASE id + 1 */
    uint8_t  nPoolFlags; /* +0x1c bit 0: in use (ITEMPOOL) */
    uint8_t  unk_1d[3];
    ITEMOPT *pOption;    /* +0x20 list */
} ITEM;

/* ---- the inventory: 5 bags and the quest bag, each up to 16 items --------- */
#define INVEN_BAG_COUNT  6
#define INVEN_SLOT_COUNT 16
#define INVEN_BAG_QUEST  5 /* takes only items whose class has ITEMCLASS_QUEST */

/* A slot as one byte (INVEN_FindItemSlot, INVEN_FindSaveSlot) */
#define INVEN_SLOT(nBag, nSlot)  ((uint8_t)((nBag) << 5 | ((nSlot) & 0x1f)))
#define INVEN_SLOT_BAG(nInvSlot) ((nInvSlot) >> 5)
#define INVEN_SLOT_POS(nInvSlot) ((nInvSlot) & 0x1f)

extern ITEM   *INVEN_pBagSlot[INVEN_BAG_COUNT]; /* the bag items; NULL: no such bag */
extern ITEM   *INVEN_pItem[INVEN_BAG_COUNT][INVEN_SLOT_COUNT];
extern int64_t INVEN_nMoney; /* checked against SV_Gold*: use INVEN_GetMoney */
extern int     INVEN_nBagSlotSelected;

/* ---- items on the map ----------------------------------------------------- */
#define MAPITEMSYSTEM_POOL_SIZE 32

typedef struct MAPITEM { /* 0x20 bytes */
    ITEM    *pItem;  /* +0 */
    int16_t  nX;     /* +8 map pixels */
    int16_t  nY;     /* +0xa */
    uint8_t  unk_c[4];
    uint64_t nTime;  /* +0x10 g_nGlobalCoolTimeCount when it was put down */
    uint8_t  nFlags; /* +0x18 bit 1: the player stood on it; cleared when put down */
    uint8_t  unk_19[7];
} MAPITEM;

/* The names of the items around the player */
#define MAPITEMMSG_MAX      12
#define MAPITEMMSG_NAMESIZE 48

typedef struct MAPITEMMSG { /* 0x2c0 bytes */
    uint8_t  nCount;   /* +0 */
    uint8_t  nWidth;   /* +1 of the widest name */
    int16_t  nX;       /* +2 map pixels */
    int16_t  nY;       /* +4 */
    uint8_t  unk_6[2];
    ITEM    *apItem[MAPITEMMSG_MAX];                     /* +8 */
    char     aszName[MAPITEMMSG_MAX][MAPITEMMSG_NAMESIZE]; /* +0x68 */
    uint16_t anTime[MAPITEMMSG_MAX]; /* +0x2a8 frames left to show it */
} MAPITEMMSG;

/* A text rising where an item was picked up */
#define MAPITEM_PICKUPMSG_MAX 32

enum { /* MAPITEMPICKUPMSG.nType */
    PICKUPMSG_ON_CHAR = 3, /* above the character's head */
    PICKUPMSG_LIST    = 4  /* one below the other, from the bottom of the screen */
};

typedef struct MAPITEMPICKUPMSG { /* 0x78 bytes */
    ITEM          *pItem;   /* +0 */
    int16_t        nX;      /* +8 */
    int16_t        nY;      /* +0xa */
    int16_t        nLeft;   /* +0xc nX to use with nAlign 2 */
    int16_t        nOffset; /* +0xe */
    int            nTime;   /* +0x10 frames left, -1 = free */
    uint8_t        bMoney;  /* +0x14 PORT: pItem is gold and ours to free (padding in the original) */
    struct CHAR   *pChar;   /* +0x18 who picked it up */
    uint8_t        nAlign;  /* +0x20 0 and 1: beside pChar; 2: nLeft */
    uint8_t        nType;   /* +0x21 PICKUPMSG_* */
    char           szName[MAPITEMMSG_NAMESIZE]; /* +0x22 */
    LINKEDLISTITEM sLink;   /* +0x58 */
} MAPITEMPICKUPMSG;

/* An item falling out of a box: becomes a MAPITEM when the animation ends */
#define MAPITEM_DROP_MAX 32

typedef struct MAPITEMDROP { /* 0x38 bytes */
    ITEM          *pItem;      /* +0 */
    int16_t        nX;         /* +8 where the animation is drawn */
    int16_t        nY;         /* +0xa */
    int16_t        nItemX;     /* +0xc where the item will lie */
    int16_t        nItemY;     /* +0xe */
    int            nAnimation; /* +0x10 in SNA pack 7 */
    int            nTime;      /* +0x14 frames left, -1 = free */
    LINKEDLISTITEM sLink;      /* +0x18 */
} MAPITEMDROP;

/* Items left on other maps */
#define ITEMLOCSYSTEM_POOL_SIZE 32

typedef struct ITEMLOC { /* 0x18 bytes */
    uint16_t nMapID; /* +0 0xffff = none */
    uint8_t  unk_2[6];
    ITEM    *pItem;  /* +8 */
    int16_t  nX;     /* +0x10 */
    int16_t  nY;     /* +0x12 */
    uint8_t  unk_14[4];
} ITEMLOC;

#define ITEMPOOL_SIZE    300
#define ITEMOPTPOOL_SIZE 2048 /* PORT: 1024 in the original, whose list of the slots loads 12 characters, not 18 */

/* The structs hold pointers, so the offsets are those of a 64-bit build. */
#if UINTPTR_MAX > 0xffffffffu
static_assert(sizeof(ITEMOPT) == 0x10 && offsetof(ITEMOPT, pNext) == 8, "ITEMOPT");
static_assert(sizeof(ITEM) == 0x28, "ITEM");
static_assert(offsetof(ITEM, nInfo) == 8, "ITEM.nInfo");
static_assert(offsetof(ITEM, nValue) == 0x10, "ITEM.nValue");
static_assert(offsetof(ITEM, nMagicRate) == 0x18, "ITEM.nMagicRate");
static_assert(offsetof(ITEM, nSocket) == 0x19, "ITEM.nSocket");
static_assert(offsetof(ITEM, nEnchant) == 0x1a, "ITEM.nEnchant");
static_assert(offsetof(ITEM, nPoolFlags) == 0x1c, "ITEM.nPoolFlags");
static_assert(offsetof(ITEM, pOption) == 0x20, "ITEM.pOption");
static_assert(sizeof(MAPITEM) == 0x20 && offsetof(MAPITEM, nTime) == 0x10, "MAPITEM");
static_assert(sizeof(MAPITEMMSG) == 0x2c0 && offsetof(MAPITEMMSG, aszName) == 0x68, "MAPITEMMSG");
static_assert(offsetof(MAPITEMMSG, anTime) == 0x2a8, "MAPITEMMSG.anTime");
static_assert(sizeof(MAPITEMPICKUPMSG) == 0x78, "MAPITEMPICKUPMSG");
static_assert(offsetof(MAPITEMPICKUPMSG, sLink) == 0x58, "MAPITEMPICKUPMSG.sLink");
static_assert(sizeof(MAPITEMDROP) == 0x38 && offsetof(MAPITEMDROP, sLink) == 0x18, "MAPITEMDROP");
static_assert(sizeof(ITEMLOC) == 0x18 && offsetof(ITEMLOC, nX) == 0x10, "ITEMLOC");
#endif

/* ---- bit fields ------------------------------------------------------------
 * The original has these inline everywhere (UTIL_GetBitValue(pItem->nInfo, 15, 6)),
 * so it had macros for them; the names here are invented. */
static inline int ITEM_GetID(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nInfo, 15, 6) | (pItem->nInfo & 3) << 10; /* PORT: the second part */
}
#define ITEM_ID_LIMIT 4096 /* PORT: 1024 in the original */
static inline void ITEM_SetID(ITEM *pItem, int nItemID) /* PORT */
{
    pItem->nInfo = (uint16_t)(UTIL_SetBitValue(pItem->nInfo, 15, 6, nItemID & 0x3ff) & ~3);
    pItem->nInfo = (uint16_t)(pItem->nInfo | nItemID >> 10);
}
static inline int ITEM_GetGrade(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nInfo, 5, 2);
}
static inline void ITEM_SetGrade(ITEM *pItem, int nGrade)
{
    pItem->nInfo = (uint16_t)UTIL_SetBitValue(pItem->nInfo, 5, 2, nGrade);
}
/* A field of nValue; writing one drops the upper 32 bits, as in the original. */
static inline int ITEM_GetValueBits(const ITEM *pItem, int nHighBit, int nLowBit)
{
    return UTIL_GetBitValue((int)pItem->nValue, nHighBit, nLowBit);
}
static inline void ITEM_SetValueBits(ITEM *pItem, int nHighBit, int nLowBit, int nField)
{
    pItem->nValue = UTIL_SetBitValue((int)pItem->nValue, nHighBit, nLowBit, nField);
}
/* Stack count, or the condition of equipment. ITEM_GetCumulateCount answers 1
 * for what does not stack. PORT: the 7 bits of the original are too few for
 * ITEM_STACK_MAX; the upper 3 of a stack are in bits 24..22, which are 0 in
 * every stack of an older save. */
int ITEMDATABASE_IsStack(int nItemID); /* PORT: ITEMDATA_STACK, and more that stacks here */
static inline int ITEM_GetCount(const ITEM *pItem)
{
    const int nCount = ITEM_GetValueBits(pItem, 31, 25);

    return ITEMDATABASE_IsStack(ITEM_GetID(pItem)) ? ITEM_GetValueBits(pItem, 24, 22) << 7 | nCount : nCount;
}
static inline void ITEM_SetCount(ITEM *pItem, int nCount)
{
    if (ITEMDATABASE_IsStack(ITEM_GetID(pItem)))
        ITEM_SetValueBits(pItem, 24, 22, nCount >> 7);
    ITEM_SetValueBits(pItem, 31, 25, nCount & 0x7f);
}
static inline int ITEM_GetBagSlotCount(const ITEM *pBag)
{
    return ITEM_GetValueBits(pBag, 24, 0);
}
/* PORT: offline. The level of equipment made by ITEMSYSTEM_MakeShopGear, 0 for all
 * other things: their level is in ITEMDATABASE. The chaos values are in bits 15..0. */
static inline int ITEM_GetItemLevel(const ITEM *pItem)
{
    return ITEM_GetValueBits(pItem, 22, 16);
}
static inline void ITEM_SetItemLevel(ITEM *pItem, int nLevel)
{
    ITEM_SetValueBits(pItem, 22, 16, nLevel);
}
static inline int ITEM_GetSocketCount(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nSocket, 7, 4);
}
static inline int ITEM_GetJewelCount(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nSocket, 3, 0);
}
static inline int ITEM_GetEnchantLeft(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nEnchant, 5, 2);
}
static inline int ITEM_GetEnchantLevel(const ITEM *pItem)
{
    return UTIL_GetBitValue(pItem->nEnchant, 10, 6);
}
static inline int ITEM_IsChaos(const ITEM *pItem)
{
    return (pItem->nEnchant & ITEM_CHAOS_MASK) != 0;
}
static inline int ITEMOPT_GetID(const ITEMOPT *pOption)
{
    return UTIL_GetBitValue(pOption->nInfo, 6, 0);
}
static inline int ITEMOPT_GetKind(const ITEMOPT *pOption)
{
    return UTIL_GetBitValue(pOption->nInfo, 15, 13);
}

/* ---- what the tables say about an item (names invented) ------------------- */
enum { /* ITEMCLASSBASE_Record.nFlags */
    ITEMCLASS_EQUIP     = 1,    /* worn or wielded; has a condition */
    ITEMCLASS_WEAPON    = 2,
    ITEMCLASS_ARMOUR    = 4,
    ITEMCLASS_QUEST     = 8,    /* goes to the quest bag */
    ITEMCLASS_TWOHANDED = 0x10  /* options are worth 180% */
};
enum { /* ITEMDATABASE_Record.nFlags */
    ITEMDATA_STACK       = 1,    /* ask ITEMDATABASE_IsStack */
    ITEMDATA_FIXEDOPTION = 2,    /* options from ITEMSTATICOPTBASE, none rolled */
    ITEMDATA_PRECIOUS    = 4,    /* eight times the price; fixed number of enchants */
    ITEMDATA_NOSELL      = 8,
    ITEMDATA_SHORTCUT    = 0x20  /* can be put on the shortcut bar */
};
enum { /* ITEMDATABASE_Record.nClassMask */
    ITEMDATA_USABLE   = 1,
    ITEMDATA_RECIPE   = 2,
    ITEMDATA_NODROP   = 8,    /* never picked by the random item makers */
    ITEMDATA_NOCHANGE = 0x10, /* no enchant, jewel, grade or option change; cannot be worn */
    ITEMDATA_NOSHOP   = 0x20  /* not in the shops that list all of a level */
};

static inline const ITEMDATABASE_Record *ITEM_GetData(const ITEM *pItem)
{
    return ITEMDATABASE_GET(ITEM_GetID(pItem));
}
static inline const ITEMCLASSBASE_Record *ITEMDATA_GetClass(const ITEMDATABASE_Record *pData)
{
    return ITEMCLASSBASE_GET(pData->nItemClass);
}
static inline const ITEMCLASSBASE_Record *ITEM_GetClass(const ITEM *pItem)
{
    return ITEMDATA_GetClass(ITEM_GetData(pItem));
}
static inline const ITEMGRADEBASE_Record *ITEM_GetGradeData(const ITEM *pItem)
{
    return ITEMGRADEBASE_GET(ITEM_GetGrade(pItem));
}

/* ---- ITEM (item.c, item_draw.c) ------------------------------------------- */
int  ITEM_IsRealEquip(const ITEM *pItem);  /* equipment that is not broken */
int  ITEM_IsRealBroken(const ITEM *pItem);
int  ITEM_GetAbilityLevel(const ITEM *pItem); /* 0 for NULL */
int  ITEM_GetEquipLevel(const ITEM *pItem);   /* with the chaos level, 0..CONSTBASE 13 */
int  ITEM_GetChaosLevel(const ITEM *pItem);
int  ITEM_GetChaosValueRate(const ITEM *pItem); /* percent; 100 for normal items */
int  ITEM_GetDamage(const ITEM *pItem);       /* 0 when not a weapon */
int  ITEM_GetMagicDamage(const ITEM *pItem);
int  ITEM_GetDefense(const ITEM *pItem);      /* 0 when not armour */
int  ITEM_GetAttackFrame(const ITEM *pItem);  /* -1 when not a weapon */
const char *ITEM_GetAttackFrameDesc(const ITEM *pItem);
int  ITEM_GetOptionValue(const ITEM *pItem, const ITEMOPT *pOption);
void ITEM_Initialize(ITEM *pItem);
/* nKind: ITEMOPT_KIND_*. A rolled option (kind 0) replaces the one with the same id. */
int  ITEM_AddOptionEx(ITEM *pItem, int nKind, int nOptionID, int nValue);
int  ITEM_GetOptionCount(const ITEM *pItem);
int  ITEM_GetCumulateCount(const ITEM *pItem); /* 1 for what does not stack */
int  ITEM_GetIconImage(const ITEM *pItem);     /* that of the class when broken */
void ITEM_DrawDropped(const ITEM *pItem, int x, int y);
struct SPR *ITEM_GetOwnDropSprite(const ITEM *pItem); /* PORT: NULL: one of the original */
void ITEM_Draw(const ITEM *pItem, int x, int y);
void ITEM_DrawEx(const ITEM *pItem, int x, int y, int bCount);
/* From the GRPX icon sheets; nAlpha: percent */
void ITEM_DrawPorting(const ITEM *pItem, int x, int y, int nAlpha, int bCount);
void ITEM_DrawByIDPorting(int nItemID, int x, int y, int nAlpha, int bCount, int nCount);
char *ITEM_GetName(const ITEM *pItem, char *szOut); /* 256 bytes; returns szOut */
int64_t ITEM_GetPrice(const ITEM *pItem);
int64_t ITEM_GetBuyPrice(const ITEM *pItem);  /* at PLAYER_pNearNPC; repairing when broken */
int64_t ITEM_GetSellPrice(const ITEM *pItem);
int  ITEM_GetRepairPrice(const ITEM *pItem);  /* always 50 */

void ITEMDATA_Draw(const ITEMDATABASE_Record *pData, int x, int y);
int  ITEMDATA_IsNoSell(const ITEMDATABASE_Record *pData);
int  ITEMDATA_IsAccessory(const ITEMDATABASE_Record *pData);
int  ITEMDATA_IsUse(const ITEMDATABASE_Record *pData); /* recovery or buff item */
int  ITEMDATABASE_IsNoSell(int nItemID);
int  ITEMDATABASE_IsAccessory(int nItemID);
int  ITEMDATABASE_IsUse(int nItemID); /* the revive scrolls too */
int  ITEMSTATICBASE_FindValue(int nItemID); /* 0 when it has none */

/* ---- pools (itempool.c) ---------------------------------------------------- */
extern ITEMOPT *ITEMOPTPOOL_pPool;
extern ITEMOPT *ITEMOPTPOOL_pListPool; /* free nodes */
extern ITEM    *ITEMPOOL_pPool;

void     ITEMOPT_Initialize(ITEMOPT *pOption);
void     ITEMOPTPOOL_AddHead(ITEMOPT **ppList, ITEMOPT *pOption);
void     ITEMOPTPOOL_AddTail(ITEMOPT **ppList, ITEMOPT *pOption);
ITEMOPT *ITEMOPTPOOL_PopHead(ITEMOPT **ppList);
void     ITEMOPTPOOL_Initialize(void);
void     ITEMOPTPOOL_Create(void);
void     ITEMOPTPOOL_Destroy(void);
ITEMOPT *ITEMOPTPOOL_Allocate(void);
void     ITEMOPTPOOL_Free(ITEMOPT *pOption);
void     ITEMOPTPOOL_FreeList(ITEMOPT *pList);
void     ITEMPOOL_Initialize(void);
void     ITEMPOOL_Create(void);
void     ITEMPOOL_Destroy(void);
ITEM    *ITEMPOOL_Allocate(void);
void     ITEMPOOL_Free(ITEM *pItem); /* with its options */

/* ---- ITEMLOC (itemloc.c) --------------------------------------------------- */
extern ITEMLOC *ITEMLOCSYSTEM_pPool;
extern int16_t  ITEMLOCSYSTEM_nCount;

void ITEMLOC_Initialize(ITEMLOC *pLoc);
void ITEMLOC_Copy(const ITEMLOC *pSrc, ITEMLOC *pDst);
void ITEMLOCSYSTEM_Initialize(void);
void ITEMLOCSYSTEM_Create(void);
void ITEMLOCSYSTEM_Destroy(void);
int  ITEMLOCSYSTEM_AllocateSlot(void); /* -1 when full */
void ITEMLOCSYSTEM_CopySlot(int nSrc, int nDst);
int  ITEMLOCSYSTEM_RemoveAll(void);
int  ITEMLOCSYSTEM_Find(const MAPITEM *pMapItem); /* by item UID, -1 none */
int  ITEMLOCSYSTEM_Add(const MAPITEM *pMapItem, int nMapID);
void ITEMLOCSYSTEM_Save(void);       /* the items on this map */
void ITEMLOCSYSTEM_Load(int nMapID); /* puts them back; forgets those of all other maps */

/* ---- ITEMSYSTEM (itemsystem.c; making items: itemsystem_make.c) ------------ */
enum { /* fixed item ids */
    ITEMID_SUPER_POTION         = 0xf,
    ITEMID_ENCHANT_WEAPON_FIRST = 0x10, /* ..0x14; 0x14 for used up equipment */
    ITEMID_ENCHANT_WEAPON_EXTRA = 0x14,
    ITEMID_ENCHANT_ARMOUR_FIRST = 0x15, /* ..0x19 */
    ITEMID_ENCHANT_ARMOUR_EXTRA = 0x19,
    ITEMID_LAMP                 = 0x3e, /* a merchant comes (name invented) */
    ITEMID_REVIVE_FIRST         = 0x1a, /* ..0x1b */
    ITEMID_JEWEL_FIRST          = 0x1c, /* ..0x20 */
    ITEMID_SEAL_FIRST           = 0x2a, /* ..0x32 */
    ITEMID_SKILLBOOK            = 0x33,
    ITEMID_DICE_FIRST           = 0x34, /* ..0x38 */
    ITEMID_HEROSEAL_FIRST       = 0x3a0, /* ..0x3a5 */
    ITEMID_SEALED_FIRST         = 0x3a6, /* ..0x3ab: skill books, one id per class */
    ITEMID_RESTORE_CHAOS        = 0x3b0,
    ITEMID_ENCHANT_WEAPON_CASH  = 0x3b2, /* better chance of a second level (name invented) */
    ITEMID_ENCHANT_ARMOUR_CASH  = 0x3b3,
    ITEMID_BOX_FIRST            = 0x3ef  /* ..0x3f1 */
};
enum { /* ITEMSYSTEM_MakeEquipDetail nType */
    ITEMMAKE_WEAPON    = 0,
    ITEMMAKE_ARMOUR    = 1,
    ITEMMAKE_ACCESSORY = 2
};
enum { /* ITEMSYSTEM_EnchantItem */
    ITEMENCHANT_OK            = 0,
    ITEMENCHANT_WRONG_SCROLL  = 1, /* not for this item class */
    ITEMENCHANT_MIXED         = 2, /* enchanted with another scroll before */
    ITEMENCHANT_NONE_LEFT     = 3,
    ITEMENCHANT_LEVEL         = 4, /* the item's level is above the scroll's */
    ITEMENCHANT_NOT_ENCHANTED = 5, /* the EXTRA scrolls need an enchanted item */
    ITEMENCHANT_STILL_LEFT    = 6, /* and one without enchants left */
    ITEMENCHANT_IMPOSSIBLE    = 7,
    ITEMENCHANT_MAX_LEVEL     = 8
};
enum { /* ITEMSYSTEM_PutJewel */
    ITEMJEWEL_OK        = 0,
    ITEMJEWEL_ERROR     = 1,
    ITEMJEWEL_NO_SOCKET = 2,
    ITEMJEWEL_WRONG     = 3
};

/* ITEMRECOVERBASE nType */
enum {
    ITEMRECOVER_HP          = 1,
    ITEMRECOVER_MP          = 2,
    ITEMRECOVER_HP_RATE     = 4, /* everything */
    ITEMRECOVER_MP_RATE     = 8,
    ITEMRECOVER_NO_COOLTIME = 0x10
};

int  ITEMSYSTEM_GetAbilityLevel(int nItemID);
int  ITEMSYSTEM_GetEquipLevel(int nItemID);
int  ITEMSYSTEM_ApplyEnchantValue(int nValue, const ITEM *pItem);
int  ITEMSYSTEM_ApplyChaosValue(int nValue, int nRate);
const char *ITEMSYSTEM_GetSimpleNameEx(int nItemID, int bBroken); /* NULL: no such item */
const char *ITEMSYSTEM_GetSimpleName(int nItemID);
int  ITEMSYSTEM_GetColorAsGrade(const ITEM *pItem); /* one of COLOR_nValue */
int  ITEMSYSTEM_GetRarity(const ITEM *pItem);
void ITEMSYSTEM_Initialize(void);
void ITEMSYSTEM_Create(void);
void ITEMSYSTEM_Destroy(void);
/* Equipment gets a random grade but no options: see ITEMSYSTEM_MakeOption */
ITEM *ITEMSYSTEM_CreateItem(int nItemID);
/* nKind: who drops it, see ITEMSYSTEM_GenerateGrade; the table may fix the grade */
void ITEMSYSTEM_ApplyGrade(ITEM *pItem, int nKind);
void ITEMSYSTEM_ApplyDurability(ITEM *pItem); /* how often it can be enchanted */
int  ITEMSYSTEM_IsMercenarySeal(int nItemID);
int  ITEMSYSTEM_MakeSkillBook(ITEM *pItem);
ITEM *ITEMSYSTEM_CreatePerfectItem(int nItemID); /* jewels get their option */
int  ITEMSYSTEM_IsJewel(int nItemID);
int  ITEMSYSTEM_MakeJewel(ITEM *pItem);
int  ITEMSYSTEM_DecideRecipeID(int nItemID); /* one of ITEMMIXLINKBASE that is not known, or -1 */
int  ITEMSYSTEM_IsSpentRecipe(int nItemID); /* PORT: teaches recipes, all of them known */
ITEM *ITEMSYSTEM_Divide(ITEM *pItem, int nCount); /* takes nCount off a larger stack */
ITEM *ITEMSYSTEM_CopyAsNewUID(const ITEM *pItem);
ITEM *ITEMSYSTEM_Copy(const ITEM *pItem);
ITEM *ITEMSYSTEM_MakeMoney(int64_t nMoney);
void ITEMSYSTEM_GetEquipMinLevel(int nLevel, int *pnMin, int *pnMax);
/* nGrade: 0..9, negative = by nKind, see ITEMSYSTEM_GenerateGrade */
ITEM *ITEMSYSTEM_MakeEquip(int nLevel, int nGrade, int nKind);
ITEM *ITEMSYSTEM_MakeEquipEx(int nMinLevel, int nMaxLevel, int nGrade, int nKind);
ITEM *ITEMSYSTEM_MakeEquipDetail(int nType, int nMinLevel, int nMaxLevel, int nGrade, int nKind);
ITEM *ITEMSYSTEM_MakeItem(int nDropInfo, int nKind, int nLevel);
struct CHAR *ITEMSYSTEM_MakeMonster(int nLevel);
/* An ITEMGRADEBASE row. nKind picks the weights: 0, 4, 6 and 7 are rolled, any
 * other kind is always the normal grade */
int  ITEMSYSTEM_GenerateGrade(int nKind);
int  ITEMSYSTEM_GenerateGradeOfRarity(int nRarity); /* PORT: the second half of it, for kind 0 */
void ITEMSYSTEM_ApplySocket(ITEM *pItem);
int  ITEMSYSTEM_ApplySocketForMixure(ITEM *pItem);
int  ITEMSYSTEM_MakeOption(ITEM *pItem); /* as many as the rarity gives */
int  ITEMSYSTEM_GetJewelOptionValue(int nOptionID, int nLevel);
ITEM *ITEMSYSTEM_MakeMisc(int nDropInfo, int nLevel);
ITEM *ITEMSYSTEM_MakeUnique(int nLevel);
int  ITEMSYSTEM_IsFixedRarityGrade(int nItemID, int nRarity);
ITEM *ITEMSYSTEM_MakeEpic(int nLevel);
/* PORT: offline, itemsystem_shopgear.c: equipment that was only for sale */
ITEM *ITEMSYSTEM_MakeShopGear(int nLevel);
/* PORT: the equipment among what ITEMSYSTEM_MakeFixedItem makes */
ITEM *ITEMSYSTEM_MakeFixedEquip(int nMonsterID); /* NULL when there is none */
int  ITEMSYSTEM_HasFixedEquip(int nMonsterID);
int  ITEMSYSTEM_IsShopGear(int nItemID);
ITEM *ITEMSYSTEM_MakeFixedItem(int nMonsterID); /* MONSTERDROPBASE */
int  ITEMSYSTEM_MakeOptionEx(ITEM *pItem, int nCount, int nLevel); /* nLevel < 0: the item's */
/* nMultiple: how often the option was rolled, each after the first costs 10% */
int  ITEMSYSTEM_GetOptionValue(int nOptionID, int nLevel, int nMultiple, const ITEM *pItem);
int  ITEMSYSTEM_EnchantItem(ITEM *pItem, int nScrollID); /* ITEMENCHANT_* */
int  ITEMSYSTEM_IsEnchantScroll(int nItemID);
int  ITEMSYSTEM_MakeChaos(ITEM *pItem, int bHigh);
int  ITEMSYSTEM_PutJewel(ITEM *pItem, const ITEM *pJewel); /* ITEMJEWEL_*; keeps pJewel */
int  ITEMSYSTEM_FindInRecover(int nItemID); /* row or -1 */
int  ITEMSYSTEM_FindInBuff(int nItemID);
void ITEMSYSTEM_AppearSwordMaster(struct CHAR *pChar);
void ITEMSYSTEM_ProcessLegendSword(void);
int  ITEMSYSTEM_FindDescID(int nItemID); /* ITEMDESCBASE row or -1 */
int  ITEMSYSTEM_IsEnchantable(const ITEM *pItem, const ITEM *pScroll);
int  ITEMSYSTEM_IsWeaponEnchantScroll(int nItemID);
int  ITEMSYSTEM_IsDefenseEnchantScroll(int nItemID);
int  ITEMSYSTEM_ReleaseSealed(int nItemID); /* the book goes to the inventory */
ITEM *ITEMSYSTEM_ReleaseSealedSkillBook(int nItemID);
int  ITEMSYSTEM_IsRestoreChaos(int nItemID);
int  ITEMSYSTEM_IsSealed(int nItemID);
int  ITEMSYSTEM_IsDice(int nItemID);
int  ITEMSYSTEM_IsMercenaryHeroSeal(int nItemID);
int  ITEMSYSTEM_IsSuperPotion(int nItemID);
int  ITEMSYSTEM_IsUseAfterConfirm(int nItemID);
int  ITEMSYSTEM_IsSkillBook(int nItemID);
int  ITEMSYSTEM_IsReviveScroll(int nItemID);
int  ITEMSYSTEM_IsShortcutUse(int nItemID);
int  ITEMSYSTEM_IsItemBox(int nItemID);
int  ITEMSYSTEM_OpenItemBox(int nItemID);
int  ITEMSYSTEM_IsPackItem(int nItemID);
int  ITEMSYSTEM_ProcessUnpack(int nItemID);
int  ITEMSYSTEM_CanPutJewel(const ITEM *pItem);
int  ITEMSYSTEM_CanUpgradeGrade(const ITEM *pItem);
int  ITEMSYSTEM_CanChangeOption(const ITEM *pItem);
int  ITEMSYSTEM_ChangeOption(ITEM *pItem);
int  ITEMSYSTEM_CanRestoreChaos(const ITEM *pItem);
int  ITEMSYSTEM_RestoreChaos(ITEM *pItem);

/* ---- INVEN (inven.c) ------------------------------------------------------- */
void INVEN_Initialize(void); /* forgets the items, frees nothing */
int  INVEN_GetBagSize(int nBag);
int  INVEN_GetEmptyBagSlot(void); /* of 0..4; -1 none */
int  INVEN_IsEmptyBag(int nBag);  /* 0 when there is no such bag */
int  INVEN_IsHavingEmptySlot(int nCount, int bQuest);
int  INVEN_FindItemSlot(const ITEM *pItem, uint8_t *pnSlot); /* INVEN_SLOT */
int  INVEN_FindSaveSlot(const ITEM *pItem, uint8_t *pnSlot); /* a stack with room, or an empty slot */
/* Puts pItem into the slot. Returns what was there; pItem when it was added to
 * a stack (already freed if all of it fitted). */
ITEM *INVEN_SaveItemDirect(ITEM *pItem, int nBag, int nSlot);
int  INVEN_SaveItem(ITEM *pItem); /* takes pItem when it returns 1; money is only counted */
int  INVEN_AddMoney(int64_t nMoney);
int  INVEN_CheckSaveInNotEmptySlot(int nItemID, int nCount);
int  INVEN_CalculateEmptySlotCountForSave(int nItemID, int nCount);
int  INVEN_SaveItemData(int nItemID, int nCount);
void INVEN_RemoveItemData(int nItemID, int nCount); /* -1: all */
void INVEN_RemoveItemDirect(int nBag, int nSlot);
int  INVEN_RemoveItem(ITEM *pItem);
int  INVEN_GetItemCount(int nItemID);
ITEM *INVEN_FindItem(int nItemID);
int64_t INVEN_GetMoney(void);
void INVEN_SetMoney(int64_t nMoney);
int  INVEN_MinusMoney(int64_t nMoney);
void INVEN_ConsumeItem(ITEM *pItem); /* one of the stack */
int  INVEN_HaveItem(int nItemID);
/* To an empty slot or a stack of the same item; no exchange */
int  INVEN_MoveItem(ITEM *pItem, int nCount, int nBag, int nSlot);
void INVEN_SortAll(void); /* PORT: joins the stacks and puts all bags in order */
void INVEN_SortBag(int nBag); /* PORT: the same for one bag; nothing leaves it or comes in */
int  INVEN_SaveItemOnEmpty(ITEM *pItem, int nBag);
int  INVEN_MakeItemList(int nItemID, ITEM **ppList, int nStart, int nMax);
int  INVEN_ProcessDeadMercenary(void);
void INVEN_RemoveDeadMercenary(void);
int  INVEN_HaveDeadMercenary(void);
/* Slots new items would go to, as INVEN_SLOT bytes from pSlot[*pnIndex] on (either
 * may be NULL). Empty: 1 = enough; Cumulate: the items left over; FromEmptySlot:
 * takes slots of an earlier list; Needed: all three */
int  INVEN_GetEmptySaveSlotEx(int bQuest, int nCount, uint8_t *pSlot, int nMax, int *pnIndex);
int  INVEN_GetCumulateSaveSlotEx(int nItemID, int nCount, uint8_t *pSlot, int nMax, int *pnIndex);
int  INVEN_GetEmptySaveSlotFromEmptySlot(int nCount, uint8_t *pSlot, int nMax, const int *pnIndex,
                                         const uint8_t *pEmpty, int nEmpty);
int  INVEN_GetNeededSaveSlotEx(int nItemID, int nCount, uint8_t *pSlot, int nMax, int *pnIndex,
                               const uint8_t *pEmpty, int nEmpty);

/* ---- MAPITEM (mapitem.c) --------------------------------------------------- */
extern MAPITEM         *MAPITEMSYSTEM_pPool;
extern int8_t           MAPITEMSYSTEM_nCount;
extern MAPITEMMSG       MAPITEMSYSTEM_Msg;
extern uint8_t          MAPITEMSYSTEM_bCheck; /* 0: the names around the player are out of date */
extern MAPITEMPICKUPMSG MAPITEM_PICKUPMSG_Pool[MAPITEM_PICKUPMSG_MAX];
extern LINKEDLIST       MAPITEM_PICKUPMSG_lnk;
extern int              MAPITEMPICKUPMSG_nCount;
extern MAPITEMDROP      MAPITEM_DROP_Pool[MAPITEM_DROP_MAX];
extern LINKEDLIST       MAPITEMDROP_lnk;

void MAPITEM_Initialize(MAPITEM *pMapItem);
void MAPITEM_Destroy(MAPITEM *pMapItem);
void MAPITEM_Copy(const MAPITEM *pSrc, MAPITEM *pDst);
void MAPITEMMSG_Initialize(MAPITEMMSG *pMsg);
void MAPITEMSYSTEM_Initialize(void);
void MAPITEMSYSTEM_Create(void);
void MAPITEMSYSTEM_Destroy(void);
void MAPITEMSYSTEM_Unload(void);
int  MAPITEMSYSTEM_GetOldestSlot(void);
int  MAPITEMSYSTEM_AllocateSlot(void); /* removes the oldest item when full */
int  MAPITEMSYSTEM_DestroySlot(int nSlot);
void MAPITEMSYSTEM_CopySlot(int nSrc, int nDst);
int  MAPITEMSYSTEM_RemoveSlot(int nSlot); /* keeps the item */
void MAPITEMSYSTEM_DropItem(void *pItem, int16_t x, int16_t y, void (*pCallback)(void *, int, int));
int  MAPITEMSYSTEM_Add(ITEM *pItem, int x, int y);
void MAPITEMSYSTEM_CreateItem(int nItemID, int nCount, int x, int y);
void MAPITEMSYSTEM_Draw(void);
void MAPITEMSYSTEM_RemoveItem(int nItemID); /* all of them */
int  MAPITEMSYSTEM_FindDeadMercenary(void);
void MAPITEMSYSTEM_RemoveDeadMercenary(void);
int  MAPITEMSYSTEM_AddDeadMercenary(void);
void MAPITEMSYSTEM_MakeMsg(int x, int y);
void MAPITEMSYSTEM_ProcessMsg(void);
void MAPITEMSYSTEM_DrawMsg(void);
MAPITEMPICKUPMSG *MAPITEMSYSTEM_GetPickupMsgHead(void);
MAPITEMPICKUPMSG *MAPITEMSYSTEM_GetPickupMsgTail(void);
void MAPITEMSYSTEM_CreatePickupMsg(void);
void MAPITEMSYSTEM_DestroyPickupMsg(void);
/* nOffset: PICKUPMSG_ON_CHAR added to y, PICKUPMSG_LIST the line height */
void MAPITEMSYSTEM_AddPickupMsg(struct CHAR *pChar, int x, int y, int nLeft, int nOffset,
                                ITEM *pItem, int nAlign, int nType);
void MAPITEMSYSTEM_DrawPickupMsg(void);
void MAPITEMSYSTEM_ProcessPickupMsg(void);
int  MAPITEMSYSTEM_IsPickupMsgOn(void);
MAPITEMDROP *MAPITEMSYSTEM_GetDropHead(void);
MAPITEMDROP *MAPITEMSYSTEM_GetDropTail(void);
void MAPITEMSYSTEM_CreateDrop(void);
void MAPITEMSYSTEM_DestroyDrop(void);
void MAPITEMSYSTEM_AddDrop(void *pUnused, int x, int y, int nItemX, int nItemY, int nAnimation,
                           ITEM *pItem);
void MAPITEMSYSTEM_DrawDrop(void);
void MAPITEMSYSTEM_ProcessDrop(void);
int  MAPITEMSYSTEM_IsDropOn(void);
void MAPITEMPICKUPMSG_Create(void);
void MAPITEMPICKUPMSG_Initialize(void *pMsg);
void MAPITEMPICKUPMSG_Destroy(void);
MAPITEMPICKUPMSG *MAPITEMPICKUPMSG_Allocate(void);
int  MAPITEMPICKUPMSG_Process(MAPITEMPICKUPMSG *pMsg); /* 0 = it is over */
int64_t MAPITEMPICKUPMSG_Draw(void *pMsg, void *pUnused);
void MAPITEMPICKUPMSG_IncCount(void);
void MAPITEMPICKUPMSG_DecCount(void);
int  MAPITEMPICKUPMSG_GetCount(void);
void MAPITEMPICKUPMSG_ResetCount(void);
void MAPITEMDROP_Create(void);
void MAPITEMDROP_Initialize(void *pDrop);
void MAPITEMDROP_Destroy(void);
MAPITEMDROP *MAPITEMDROP_Allocate(void);
int  MAPITEMDROP_Process(MAPITEMDROP *pDrop); /* 0 = it has landed */
int64_t MAPITEMDROP_Draw(void *pDrop, void *pUnused);

/* DROPSYSTEM: two empty functions */
void DROPSYSTEM_Create(void);
void DROPSYSTEM_Destroy(void);

#ifdef __cplusplus
}
#endif
#endif
