/* mixsystem.h - MIXSYSTEM: making items after a recipe (RECIPEBASE, MIXTUREBASE)
 * and the book of the recipes the player has learned. */
#ifndef INOTIA_GAME_ITEM_MIXSYSTEM_H
#define INOTIA_GAME_ITEM_MIXSYSTEM_H

#include <stdint.h>

#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* RECIPEBASE_Record.nFlags; the tabs of the recipe list are bit numbers */
    RECIPE_NEED_EQUIP = 1,   /* works on a piece of equipment */
    RECIPE_BOOK       = 0x20 /* must be learned; these are the last rows of the table */
};
#define MIXSYSTEM_TAB_ALL  0
#define MIXSYSTEM_TAB_BOOK 5

enum { /* recipes with code of their own */
    RECIPE_CHAOS      = 0,
    RECIPE_CHAOS_HIGH = 1,
    RECIPE_SOCKET     = 0x10
};

enum { /* MIXSYSTEM_CheckMixture */
    MIXCHECK_OK          = 0,
    MIXCHECK_NO_EQUIP    = 2,
    MIXCHECK_NOT_ARMED   = 3, /* neither weapon nor armour */
    MIXCHECK_NOT_EQUIP   = 4,
    MIXCHECK_HAS_SOCKET  = 5,
    MIXCHECK_NO_CHAOS    = 6, /* high chaos needs a chaos item */
    MIXCHECK_HIGH_CHAOS  = 7,
    MIXCHECK_CHAOS_LIMIT = 8,
    MIXCHECK_NOT_WEAPON  = 9, /* PORT: these two of trial.h */
    MIXCHECK_HAS_ELEMENT = 10
};

/* One material of a recipe, 16 bytes */
typedef struct MIXSTUFFSLOT {
    int32_t  nItemID; /* +0 -1 = empty */
    uint16_t nHave;   /* +4 in the inventory */
    uint16_t nNeed;   /* +6 */
    uint64_t unk_8;   /* +8 set to 0 */
} MIXSTUFFSLOT;

extern int64_t *MIXSYSTEM_pRecipeList; /* RECIPEBASE rows */
extern int      MIXSYSTEM_nRecipeListCount;
extern uint8_t *MIXSYSTEM_pRecipeBook; /* a bit for each RECIPE_BOOK row */

int  MIXSYSTEM_CalcRecipeListCount(int nTab); /* of the book: the learned ones */
void MIXSYSTEM_MakeRecipeList(int nTab, int nCategory, int64_t *pList, int nMax);
int  MIXSYSTEM_GetRecipeCount(int nTab); /* learned or not */
int  MIXSYSTEM_CreateRecipeList(int nTab, int nCategory); /* 0: it would be empty */
int  MIXSYSTEM_IsNeedEuip(int nRecipe); /* spelled so in the original */
/* How often the materials suffice, up to 99 */
int  MIXSYSTEM_GetResultItemCount(int nRecipe, const MIXSTUFFSLOT *pSlot);
int64_t MIXSYSTEM_GetCost(int nRecipe, const ITEM *pItem); /* -1: pItem is missing */
int  MIXSYSTEM_CheckMixture(int nRecipe, const ITEM *pItem); /* MIXCHECK_* */
/* Changes *ppItem, or makes a new item there. 0 = done, 1 = failed */
int  MIXSYSTEM_MakeItem(int nRecipe, ITEM **ppItem);
int  MIXSYSTEM_GetStuffItem(int nRecipe, int nIndex); /* -1: no such material */
int  MIXSYSTEM_GetStuffCount(int nRecipe, int nIndex);
void MIXSYSTEM_MakeStuffSlot(int nRecipe, MIXSTUFFSLOT *pSlot);
void MIXSYSTEM_UseStuff(int nRecipe, const MIXSTUFFSLOT *pSlot);
int  MIXSYSTEM_GetRecipeBookSize(void); /* bytes */
void MIXSYSTEM_Initialize(void);
void MIXSYSTEM_Create(void);
void MIXSYSTEM_Destroy(void);
int  MIXSYSTEM_IsInRecipeBook(int nRecipe); /* PORT */
int  MIXSYSTEM_AddRecipeBook(int nRecipe); /* 0: not one for the book, or known */

#ifdef __cplusplus
}
#endif
#endif
