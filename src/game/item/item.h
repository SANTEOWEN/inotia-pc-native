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
    ITEMOPT_KIND_2     = 2  /* has a colour of its own in UIDesc_AddOption; nothing makes it */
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
#define ITEM_STACK_MAX    99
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
    uint16_t nInfo;     /* +8 bits 2-5: ITEMGRADEBASE id; bits 6-15: ITEMDATABASE id */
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
#define ITEMOPTPOOL_SIZE 1024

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
    return UTIL_GetBitValue(pItem->nInfo, 15, 6);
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
 * for what does not stack. */
static inline int ITEM_GetCount(const ITEM *pItem)
{
    return ITEM_GetValueBits(pItem, 31, 25);
}
static inline void ITEM_SetCount(ITEM *pItem, int nCount)
{
    ITEM_SetValueBits(pItem, 31, 25, nCount);
}
static inline int ITEM_GetBagSlotCount(const ITEM *pBag)
{
    return ITEM_GetValueBits(pBag, 24, 0);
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
    ITEMDATA_STACK       = 1,
    ITEMDATA_FIXEDOPTION = 2,    /* options from ITEMSTATICOPTBASE, none rolled */
    ITEMDATA_PRECIOUS    = 4,    /* eight times the price; fixed number of enchants */
    ITEMDATA_NOSELL      = 8,
    ITEMDATA_SHORTCUT    = 0x20  /* can be put on the shortcut bar */
};
enum { /* ITEMDATABASE_Record.nClassMask */
    ITEMDATA_USABLE   = 1,
    ITEMDATA_NODROP   = 8,    /* never picked by the random item makers */
    ITEMDATA_NOCHANGE = 0x10  /* no enchant, jewel, grade or option change */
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

#ifdef __cplusplus
}
#endif
#endif
