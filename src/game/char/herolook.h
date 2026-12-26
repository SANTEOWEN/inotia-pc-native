/* herolook.h - PORT: how the player wants the hero to look: hair, skin, eyes, the clothes below
 * the armour, and a wardrobe that shows other pieces than those worn, or none. Nothing of it is
 * in the original, and it changes no attribute. Only pictures of the game are used: hair and
 * faces of its people, in other colours. */
#ifndef INOTIA_GAME_CHAR_HEROLOOK_H
#define INOTIA_GAME_CHAR_HEROLOOK_H

#include <stdint.h>

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

enum { /* HEROLOOK.aStyle; 0 always is the look of the original */
    HEROLOOK_HAIR = 0,
    HEROLOOK_HAIR_COLOR,
    HEROLOOK_SKIN,
    HEROLOOK_EYES,
    HEROLOOK_CLOTHES,
    HEROLOOK_PORTRAIT, /* the painted face */
    HEROLOOK_STYLE_COUNT
};

enum { /* HEROLOOK.anWear */
    HEROLOOK_HEAD = 0,
    HEROLOOK_BODY,
    HEROLOOK_CLOAK,
    HEROLOOK_WEAR_COUNT
};

#define HEROLOOK_AS_WORN 0
#define HEROLOOK_HIDDEN  (-1)

typedef struct HEROLOOK {
    uint8_t aStyle[HEROLOOK_STYLE_COUNT];
    int16_t anWear[HEROLOOK_WEAR_COUNT]; /* ITEMDATABASE row that is shown, or HEROLOOK_AS_WORN, _HIDDEN */
} HEROLOOK;

void            HEROLOOK_Initialize(void); /* the look of the original, an empty wardrobe */
const HEROLOOK *HEROLOOK_Get(void);
void            HEROLOOK_Set(const HEROLOOK *pLook);
void            HEROLOOK_SetForNewGame(const HEROLOOK *pLook); /* NULL: that of the original */
void            HEROLOOK_GetForNewGame(HEROLOOK *pLook);
void            HEROLOOK_StartNewGame(void);                   /* takes it over */

/* What can be chosen */
int         HEROLOOK_GetStyleCount(int nStyle);
const char *HEROLOOK_GetStyleName(int nStyle, int nIndex);

/* The wardrobe has every piece the hero has owned. */
void HEROLOOK_Collect(int nItemID);  /* any item; others than these pieces are ignored */
void HEROLOOK_CollectOwned(void);    /* what is in the bags and what the hero wears */
int  HEROLOOK_IsCollected(int nItemID);
int  HEROLOOK_GetWardrobe(int nWear, int16_t *pnItemID, int nMax); /* one item for each look; their number */

/* The class whose painted portrait the hero has instead of his own, -1: none. It is one of the
 * mercenaries' portraits, which stand for a class. */
int HEROLOOK_GetPortraitClass(const struct CHAR *pChar);
int HEROLOOK_GetPortraitClassOfStyle(int nIndex);

/* Drawing: the hero, and the people of the story who are the hero */
int         HEROLOOK_IsHero(const struct CHAR *pChar);
void        HEROLOOK_Dress(struct CHAR *pChar); /* after CHAR_UpdateCostumePieceIndex */
const void *HEROLOOK_GetPalette(const struct CHAR *pChar, int nPart, const SPR *pSpr, const void *pColors);
/* Somebody with another look, the hero or one of the class selection */
void        HEROLOOK_DrawPreview(const struct CHAR *pChar, const HEROLOOK *pLook, int x, int y, int nDirection,
                                 int nAction, int nFrame, int bWeapon);

/* In the save file; the number of bytes. Load looks for the block in what follows the last block
 * of the original, so other additions may stand before it; without one the look is the original's. */
#define HEROLOOK_SAVE_SIZE 150
int  HEROLOOK_Save(uint8_t *p);
void HEROLOOK_Load(const uint8_t *p, int nSize);
int  HEROLOOK_GetPortraitClassInSave(const uint8_t *p, int nSize); /* as HEROLOOK_GetPortraitClass */

#ifdef __cplusplus
}
#endif
#endif
