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

/* Drawing: the hero, and the people of the story who are the hero */
int         HEROLOOK_IsHero(const struct CHAR *pChar);
/* ITEMDATABASE row of the piece that is seen on the hero with this look, or HEROLOOK_HIDDEN: none */
int         HEROLOOK_GetShownItem(const struct CHAR *pChar, const HEROLOOK *pLook, int nWear);
void        HEROLOOK_Dress(struct CHAR *pChar); /* after CHAR_UpdateCostumePieceIndex */
const void *HEROLOOK_GetPalette(const struct CHAR *pChar, int nPart, const SPR *pSpr, const void *pColors);
/* Somebody with another look, the hero or one of the class selection */
void        HEROLOOK_DrawPreview(const struct CHAR *pChar, const HEROLOOK *pLook, int x, int y, int nDirection,
                                 int nAction, int nFrame, int bWeapon);

/* The same as pixels, to be put anywhere in any size; 0: nothing was drawn */
#define HEROSNAP_W      72
#define HEROSNAP_H      80
#define HEROSNAP_FEET_X 36
#define HEROSNAP_FEET_Y 66
typedef struct HEROSNAP {
    uint16_t aColor[HEROSNAP_H][HEROSNAP_W]; /* RGB 565 */
    uint8_t  aSolid[HEROSNAP_H][HEROSNAP_W]; /* 0: nothing is there */
} HEROSNAP;
int HEROLOOK_Snap(const struct CHAR *pChar, const HEROLOOK *pLook, int nDirection, int nAction, int nFrame,
                  int bWeapon, HEROSNAP *pSnap);
/* The same of anybody made of costume parts, seen from the front, with what he wears but without weapons */
int HEROLOOK_SnapAsWorn(const struct CHAR *pChar, HEROSNAP *pSnap);

/* In the save file; the number of bytes. Load looks for the block in what follows the last block
 * of the original, so other additions may stand before it; without one the look is the original's. */
#define HEROLOOK_SAVE_SIZE 150
int  HEROLOOK_Save(uint8_t *p);
void HEROLOOK_Load(const uint8_t *p, int nSize);
void HEROLOOK_LoadLook(const uint8_t *p, int nSize, HEROLOOK *pLook); /* of a file that is not the running game */

#ifdef __cplusplus
}
#endif
#endif
