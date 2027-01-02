/* herolook.c - see herolook.h.
 *
 * A character is drawn from pieces for each costume part. Part 0 is the face with the hair below
 * and behind it, part 2 the hair on top or a hat, part 12 a crown or mask over the hair. The pieces
 * of a hair style belong together. Every sprite has a small palette of its own, but all of them
 * have the same colours for skin, and those of a hair style the same for its hair; so colours are
 * replaced by value, not by index. */
#include "game/char/herolook.h"

#include <stddef.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"

#define PART_FACE       0
#define PART_BODY       1
#define PART_HEAD       2
#define PART_CLOAK      3
#define PART_BODY_FRONT 11
#define PART_CROWN      12

#define SLOT_HEAD  0
#define SLOT_CLOAK 2

/* NPCINFOBASE and MONDATABASE rows who are the hero, or the hero's double */
#define NPC_HERO_CHILD   141
#define NPC_HERO_MEMORY  143
#define NPC_HERO_FINAL   619
#define MON_DOPPELGANGER 355

#define RAMP_MAX 11

typedef struct HAIRSTYLE {
    const char *szName;
    uint8_t     nFace;     /* pieces of part 0 and 2 */
    uint8_t     nHair;
    uint8_t     nHatFace;  /* of part 0 below a hat */
    uint16_t    aRamp[RAMP_MAX + 1]; /* the hair, RGB 565, ends with 0 */
    uint16_t    aEye[4];
} HAIRSTYLE;

static const HAIRSTYLE s_aHair[] = {
    {"Original", 5, 27, 5, {0x4a2a, 0x5aed, 0x6b6e, 0x9452, 0xb536, 0xde79, 0xffbe}, {0x214c, 0x5358}},
    {"Tousled", 6, 28, 6, {0x3164, 0x4188, 0x5a08, 0x72a7, 0x9349, 0xa3ec}, {0}},
    {"Swept", 4, 26, 15, {0x2041, 0x38a2, 0x58e3, 0x70c3, 0x88e4, 0xa8c3, 0xba04}, {0x214c}},
    {"Spiky", 15, 37, 15, {0x3883, 0x5082, 0x7000, 0x9020, 0xa8e1, 0xd205}, {0x328b, 0x4d59}},
    {"Flame", 19, 41, 19, {0x2820, 0x4041, 0x6041, 0x7882, 0x9882, 0xa8a2, 0xb8a2}, {0x0291}},
    {"Ponytail", 18, 40, 18, {0x20e3, 0x3986, 0x5228, 0x6aea, 0x8bee, 0xacf1}, {0x214c}},
    {"Layered", 21, 43, 21, {0x58c3, 0x9120, 0xba63, 0xe3c7, 0xfcaa}, {0x2a80, 0x5d01}},
    {"Classic", 0, 22, 0,
     {0x81c5, 0x9266, 0x9ac6, 0x9ac7, 0xab07, 0xcc29, 0xdcca, 0xfe0b, 0xfeed, 0xff90, 0xfffc}, {0x214c, 0x5358}},
    {"Long", 3, 25, 3, {0x2883, 0x30e2, 0x4122, 0x5982, 0x7203, 0x9ac4}, {0x1909, 0x4296}},
    {"Straight", 13, 35, 13, {0x3945, 0x59c7, 0x6a29, 0x7aab, 0x932c, 0xbc2f, 0xd553}, {0x2931, 0x399a}},
    {"Bob", 9, 31, 9, {0x20e8, 0x314a, 0x414d, 0x49af, 0x5a12, 0x7256, 0x9b1a, 0xc41e}, {0x988e, 0xf0b6}},
    {"Flared", 16, 38, 16, {0x2142, 0x4265, 0x6368, 0x7c0a, 0x952c, 0xb5ee, 0xceb3, 0xdf39}, {0}},
    {"Pigtails", 14, 36, 14, {0x6148, 0x796a, 0x99ab, 0xc28e, 0xe391, 0xec93, 0xf5b6, 0xff5d}, {0x32cc, 0x6dda}},
    {"Buns", 17, 39, 17, {0x4122, 0x4144, 0x6205, 0x82c8, 0xb3ea, 0xcca8, 0xed6c, 0xfecf, 0xff97}, {0x1a50, 0x4d5d}},
    {"Elven", 7, 29, 7,
     {0x61e4, 0x82a7, 0xa389, 0xb42a, 0xcccd, 0xee31, 0xff33, 0xffb7, 0xfff9, 0xffff}, {0x42f0, 0x549a}},
};
#define HAIR_COUNT ((int)(sizeof s_aHair / sizeof s_aHair[0]))

typedef struct HAIRCOLOR {
    const char *szName;
    uint8_t     aStop[3][3]; /* shadow, middle, light; RGB */
} HAIRCOLOR;

static const HAIRCOLOR s_aHairColor[] = {
    {"Original", {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}},
    {"Silver", {{74, 69, 82}, {160, 150, 172}, {255, 246, 247}}},
    {"Black", {{18, 18, 26}, {48, 48, 62}, {118, 122, 144}}},
    {"Brown", {{44, 24, 14}, {106, 62, 30}, {188, 128, 74}}},
    {"Blond", {{120, 66, 24}, {222, 160, 62}, {255, 240, 160}}},
    {"Ginger", {{92, 28, 8}, {206, 92, 32}, {255, 178, 98}}},
    {"Red", {{52, 8, 10}, {158, 22, 22}, {238, 92, 66}}},
    {"Pink", {{104, 32, 70}, {222, 94, 136}, {255, 212, 224}}},
    {"Violet", {{40, 26, 78}, {108, 66, 172}, {202, 154, 246}}},
    {"Blue", {{12, 30, 76}, {38, 98, 184}, {138, 206, 252}}},
    {"Teal", {{8, 52, 58}, {32, 138, 136}, {150, 232, 212}}},
    {"Green", {{26, 48, 20}, {92, 140, 56}, {204, 226, 142}}},
};

typedef struct TONE {
    const char *szName;
    uint16_t    aRate[3]; /* percent of red, green and blue */
} TONE;

static const TONE s_aSkin[] = {
    {"Fair", {100, 100, 100}},  {"Pale", {101, 106, 111}},  {"Rosy", {101, 93, 95}}, {"Golden", {97, 91, 78}},
    {"Tanned", {88, 75, 65}},   {"Brown", {71, 56, 48}},    {"Dark", {50, 38, 34}},  {"Drow", {72, 70, 98}},
};

typedef struct EYECOLOR {
    const char *szName;
    uint8_t     aStop[2][3]; /* RGB, dark and light */
} EYECOLOR;

static const EYECOLOR s_aEyes[] = {
    {"Original", {{0, 0, 0}, {0, 0, 0}}},          {"Blue", {{28, 42, 104}, {80, 108, 204}}},
    {"Sky", {{24, 92, 140}, {90, 198, 248}}},      {"Green", {{24, 82, 20}, {92, 178, 44}}},
    {"Amber", {{122, 62, 8}, {240, 172, 40}}},     {"Red", {{110, 8, 12}, {228, 44, 40}}},
    {"Violet", {{74, 24, 120}, {168, 92, 228}}},   {"Grey", {{58, 62, 74}, {146, 152, 166}}},
};

/* Clothes of the people of the game; nFront: the piece of part 11 */
static const struct {
    const char *szName;
    int8_t      nPiece;
    int8_t      nFront;
    int16_t     nPalette;
} s_aClothes[] = {
    /* their numbers are in the save files: new ones go to the end */
    {"Original", 19, 19, -1},     {"Traveller", 33, 33, -1},       {"Dark coat", 35, 35, -1},
    {"Forester", 31, 31, -1},     {"Scholar", 30, 30, -1},         {"Adventurer", 29, 29, -1},
    {"White dress", 18, 18, -1},  {"Rose dress", 27, 27, -1},      {"Apron", 28, 28, -1},
    {"Night robe", 0, 0, -1},     {"Plum robe", 0, 0, 4336},       {"Sand coat", 1, 1, -1},
    {"Amber coat", 1, 1, 4338},   {"Sky coat", 1, 1, 4339},        {"Mauve silk", 2, 2, 4340},
    {"Golden silk", 2, 2, 4341},  {"Blue ball gown", 3, 3, 4342},  {"Mint ball gown", 3, 3, 4343},
    {"Gilded robe", 4, 4, 4344},  {"Scarlet robe", 4, 4, 4345},    {"Azure robe", 4, 4, 4346},
    {"Crimson mage", 5, 5, -1},   {"Emerald mage", 5, 5, 4348},    {"Violet mage", 5, 5, 4349},
    {"Blue tunic", 6, 6, -1},     {"Orange tunic", 6, 6, 4354},    {"Linen tunic", 6, 6, 4355},
    {"Leather", 7, 7, -1},        {"Silver leather", 7, 7, 4357},  {"Violet leather", 7, 7, 4358},
    {"Cream garb", 9, 9, 4361},   {"Red garb", 9, 9, 4362},        {"Sky garb", 9, 9, 4363},
    {"Red long coat", 10, 10, 4364}, {"Teal long coat", 10, 10, 4365}, {"Grey long coat", 10, 10, 4366},
    {"Night dress", 24, 24, -1},  {"Moss dress", 24, 24, 4394},    {"Blue forester", 31, 31, 4390},
    {"Ivory gown", 32, 32, -1},   {"Ivory dress", 32, 3, -1},      {"Dancer", 33, 33, 4370},
    {"Olive coat", 35, 35, 4352},
};

#define COUNT(a) ((int)(sizeof(a) / sizeof(a)[0]))

/* Skin, in every sprite with some; the second row only on faces */
static const uint16_t s_aSkinColor[] = {0x79e8, 0xc40e, 0xdd32, 0xfef9, 0xff79};
static const uint16_t s_aFaceColor[] = {0x8208, 0x9b0b, 0x930a, 0xa34b, 0xa2ab, 0xfeb8, 0xf6da, 0xee78, 0xffbd, 0xffde};
#define SKIN_MIDDLE 0xdd32 /* no palette with skin is without these two */
#define SKIN_SHADOW 0xc40e
#define PIECE_BARE_BACK 18 /* but this one, from behind */

/* ---- the state ---------------------------------------------------------------------- */

#define ITEM_MAX 1024

static HEROLOOK s_Look;
static HEROLOOK s_NewLook;             /* of the next new game */
static uint8_t  s_aCollected[ITEM_MAX / 8];
static const HEROLOOK *s_pPreview;     /* while HEROLOOK_DrawPreview draws s_PreviewChar */
static CHAR     s_PreviewChar;
static int      s_bPreviewWeapon;
static int      s_nPreviewCostume;     /* CHARACTERCOSTUMEBASE row with the weapons, or -1 */

void HEROLOOK_Initialize(void)
{
    memset(&s_Look, 0, sizeof s_Look);
    memset(s_aCollected, 0, sizeof s_aCollected);
}

const HEROLOOK *HEROLOOK_Get(void)
{
    return &s_Look;
}

/* Which of the three an item is for, or -1 */
static int herolook_GetWear(int nItemID)
{
    int nClass;

    if (nItemID <= 0 || nItemID >= ITEMDATABASE_nRecordCount || nItemID >= ITEM_MAX) {
        return -1;
    }
    nClass = ITEMDATABASE_GET(nItemID)->nItemClass;
    if ((CHARACTERCOSTUMEGROUPBASE_GET(PART_HEAD)->nItemClassMask |
         CHARACTERCOSTUMEGROUPBASE_GET(PART_CROWN)->nItemClassMask) >> nClass & 1) {
        return HEROLOOK_HEAD;
    }
    if (CHARACTERCOSTUMEGROUPBASE_GET(PART_BODY)->nItemClassMask >> nClass & 1) {
        return HEROLOOK_BODY;
    }
    return CHARACTERCOSTUMEGROUPBASE_GET(PART_CLOAK)->nItemClassMask >> nClass & 1 ? HEROLOOK_CLOAK : -1;
}

/* A look from a file may have numbers that do not exist */
static void herolook_Correct(HEROLOOK *pLook)
{
    for (int i = 0; i < HEROLOOK_STYLE_COUNT; i++) {
        if (pLook->aStyle[i] >= HEROLOOK_GetStyleCount(i)) {
            pLook->aStyle[i] = 0;
        }
    }
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        if (pLook->anWear[i] != HEROLOOK_HIDDEN && herolook_GetWear(pLook->anWear[i]) != i) {
            pLook->anWear[i] = HEROLOOK_AS_WORN;
        }
    }
}

void HEROLOOK_Set(const HEROLOOK *pLook)
{
    s_Look = *pLook;
    herolook_Correct(&s_Look);
}

void HEROLOOK_SetForNewGame(const HEROLOOK *pLook)
{
    if (pLook != NULL) {
        s_NewLook = *pLook;
    } else {
        memset(&s_NewLook, 0, sizeof s_NewLook);
    }
}

void HEROLOOK_GetForNewGame(HEROLOOK *pLook)
{
    *pLook = s_NewLook;
}

void HEROLOOK_StartNewGame(void)
{
    HEROLOOK_Set(&s_NewLook);
    HEROLOOK_SetForNewGame(NULL);
}

/* ---- what can be chosen --------------------------------------------------------------- */

int HEROLOOK_GetStyleCount(int nStyle)
{
    switch (nStyle) {
    case HEROLOOK_HAIR:
        return HAIR_COUNT;
    case HEROLOOK_HAIR_COLOR:
        return COUNT(s_aHairColor);
    case HEROLOOK_SKIN:
        return COUNT(s_aSkin);
    case HEROLOOK_EYES:
        return COUNT(s_aEyes);
    case HEROLOOK_CLOTHES:
        return COUNT(s_aClothes);
    default:
        return 0;
    }
}

const char *HEROLOOK_GetStyleName(int nStyle, int nIndex)
{
    if (nIndex < 0 || nIndex >= HEROLOOK_GetStyleCount(nStyle)) {
        return "";
    }
    switch (nStyle) {
    case HEROLOOK_HAIR:
        return s_aHair[nIndex].szName;
    case HEROLOOK_HAIR_COLOR:
        return s_aHairColor[nIndex].szName;
    case HEROLOOK_SKIN:
        return s_aSkin[nIndex].szName;
    case HEROLOOK_EYES:
        return s_aEyes[nIndex].szName;
    default:
        return s_aClothes[nIndex].szName;
    }
}

static int herolook_Clamp(int n)
{
    return n < 0 ? 0 : n > 255 ? 255 : n;
}

/* ---- the wardrobe ------------------------------------------------------------------------ */

void HEROLOOK_Collect(int nItemID)
{
    if (herolook_GetWear(nItemID) >= 0) {
        s_aCollected[nItemID / 8] |= (uint8_t)(1 << nItemID % 8);
    }
}

int HEROLOOK_IsCollected(int nItemID)
{
    return nItemID > 0 && nItemID < ITEM_MAX && (s_aCollected[nItemID / 8] >> nItemID % 8 & 1);
}

void HEROLOOK_CollectOwned(void)
{
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int i = 0; i < INVEN_SLOT_COUNT; i++) {
            if (INVEN_pItem[nBag][i] != NULL) {
                HEROLOOK_Collect(ITEM_GetID(INVEN_pItem[nBag][i]));
            }
        }
    }
    for (int i = 0; PLAYER_pMainPlayer != NULL && i < CHAR_EQUIP_COUNT; i++) {
        const ITEM *pItem = CHAR_GetEquipItem(PLAYER_pMainPlayer, i);

        if (pItem != NULL) {
            HEROLOOK_Collect(ITEM_GetID(pItem));
        }
    }
}

/* Is a piece of this item class for costume part nPart? */
static int herolook_IsForPart(const ITEMDATABASE_Record *pData, int nPart)
{
    return CHARACTERCOSTUMEGROUPBASE_GET(nPart)->nItemClassMask >> pData->nItemClass & 1;
}

static int herolook_IsSameLook(const ITEMDATABASE_Record *pA, const ITEMDATABASE_Record *pB)
{
    return pA->nCostumePiece == pB->nCostumePiece && pA->nCostumePiece2 == pB->nCostumePiece2 &&
           pA->nCostumePalette == pB->nCostumePalette &&
           herolook_IsForPart(pA, PART_CROWN) == herolook_IsForPart(pB, PART_CROWN);
}

int HEROLOOK_GetWardrobe(int nWear, int16_t *pnItemID, int nMax)
{
    int nCount = 0;

    for (int i = 1; i < ITEMDATABASE_nRecordCount && i < ITEM_MAX && nCount < nMax; i++) {
        int bKnown = 0;

        if (!HEROLOOK_IsCollected(i) || herolook_GetWear(i) != nWear) {
            continue;
        }
        for (int k = 0; k < nCount && !bKnown; k++) {
            bKnown = herolook_IsSameLook(ITEMDATABASE_GET(i), ITEMDATABASE_GET(pnItemID[k]));
        }
        if (!bKnown) {
            pnItemID[nCount++] = (int16_t)i;
        }
    }
    return nCount;
}

/* ---- the pieces ------------------------------------------------------------------------ */

int HEROLOOK_IsHero(const struct CHAR *pChar)
{
    switch (pChar->nType) {
    case CHAR_TYPE_PLAYER: /* only the hero and s_PreviewChar are of this type */
        return 1;
    case CHAR_TYPE_MONSTER:
        return pChar->nID == MON_DOPPELGANGER;
    case CHAR_TYPE_NPC:
        return pChar->nID == NPC_HERO_CHILD || pChar->nID == NPC_HERO_MEMORY || pChar->nID == NPC_HERO_FINAL;
    default:
        return 0;
    }
}

static const HEROLOOK *herolook_GetFor(const struct CHAR *pChar)
{
    return pChar == &s_PreviewChar && s_pPreview != NULL ? s_pPreview : &s_Look;
}

int HEROLOOK_GetShownItem(const struct CHAR *pChar, const HEROLOOK *pLook, int nWear)
{
    static const uint8_t aSlot[HEROLOOK_WEAR_COUNT] = {SLOT_HEAD, CHAR_EQUIP_BODY, SLOT_CLOAK};
    const int nShown = pLook->anWear[nWear];
    const ITEM *pItem;

    if (nShown != HEROLOOK_AS_WORN) {
        return nShown;
    }
    pItem = CHAR_GetEquipItem((CHAR *)pChar, aSlot[nWear]);
    return pItem != NULL ? ITEM_GetID(pItem) : HEROLOOK_HIDDEN;
}

/* What is shown in an equipment slot, or NULL */
static const ITEMDATABASE_Record *herolook_GetShown(const struct CHAR *pChar, int nWear)
{
    const int nItemID = HEROLOOK_GetShownItem(pChar, herolook_GetFor(pChar), nWear);

    return nItemID != HEROLOOK_HIDDEN ? ITEMDATABASE_GET(nItemID) : NULL;
}

static void herolook_SetPart(struct CHAR *pChar, int nPart, int nPiece, int nPalette)
{
    pChar->aCostumePiece[nPart] = (int8_t)nPiece;
    pChar->aCostumePalette[nPart] = (int16_t)nPalette;
}

void HEROLOOK_Dress(struct CHAR *pChar)
{
    const HEROLOOK *pLook = herolook_GetFor(pChar);
    const HAIRSTYLE *pHair = &s_aHair[pLook->aStyle[HEROLOOK_HAIR]];
    const ITEMDATABASE_Record *pData;

    herolook_SetPart(pChar, PART_FACE, pHair->nFace, -1);
    herolook_SetPart(pChar, PART_HEAD, pHair->nHair, -1);
    if (pChar->nType != CHAR_TYPE_PLAYER) {
        return; /* the hero's doubles wear what the story gives them */
    }

    herolook_SetPart(pChar, PART_CROWN, -1, -1);
    pData = herolook_GetShown(pChar, HEROLOOK_HEAD);
    if (pData != NULL && herolook_IsForPart(pData, PART_HEAD)) {
        herolook_SetPart(pChar, PART_FACE, pHair->nHatFace, -1);
        herolook_SetPart(pChar, PART_HEAD, pData->nCostumePiece, pData->nCostumePalette);
    } else if (pData != NULL && herolook_IsForPart(pData, PART_CROWN)) {
        herolook_SetPart(pChar, PART_CROWN, pData->nCostumePiece, pData->nCostumePalette);
    }

    pData = herolook_GetShown(pChar, HEROLOOK_BODY);
    if (pData != NULL && herolook_IsForPart(pData, PART_BODY)) {
        herolook_SetPart(pChar, PART_BODY, pData->nCostumePiece, pData->nCostumePalette);
        herolook_SetPart(pChar, PART_BODY_FRONT, pData->nCostumePiece2, pData->nCostumePalette);
    } else {
        const int nClothes = pLook->aStyle[HEROLOOK_CLOTHES];

        herolook_SetPart(pChar, PART_BODY, s_aClothes[nClothes].nPiece, s_aClothes[nClothes].nPalette);
        herolook_SetPart(pChar, PART_BODY_FRONT, s_aClothes[nClothes].nFront, s_aClothes[nClothes].nPalette);
    }

    pData = herolook_GetShown(pChar, HEROLOOK_CLOAK);
    if (pData != NULL && herolook_IsForPart(pData, PART_CLOAK)) {
        herolook_SetPart(pChar, PART_CLOAK, pData->nCostumePiece, pData->nCostumePalette);
    } else {
        herolook_SetPart(pChar, PART_CLOAK, -1, -1);
    }

    if (pChar == &s_PreviewChar && (!s_bPreviewWeapon || s_nPreviewCostume >= 0)) {
        for (int i = PART_CLOAK + 1; i < CHAR_COSTUME_PARTS; i++) {
            if (i != PART_BODY_FRONT && i != PART_CROWN) {
                herolook_SetPart(
                    pChar, i, s_bPreviewWeapon ? CHARACTERCOSTUMEBASE_GET(s_nPreviewCostume)->nPiece[i] : -1, -1);
            }
        }
    }
}

/* ---- the colours ------------------------------------------------------------------------- */

static int herolook_Find(const uint16_t *pColor, int nCount, unsigned nColor)
{
    for (int i = 0; i < nCount && pColor[i] != 0; i++) {
        if (pColor[i] == nColor) {
            return i;
        }
    }
    return -1;
}

static void herolook_GetRGB565(unsigned nColor, int *pRGB)
{
    pRGB[0] = (int)(nColor >> 11) * 255 / 31;
    pRGB[1] = (int)(nColor >> 5 & 63) * 255 / 63;
    pRGB[2] = (int)(nColor & 31) * 255 / 31;
}

static int herolook_GetLight(unsigned nColor)
{
    int aRGB[3];

    herolook_GetRGB565(nColor, aRGB);
    return (aRGB[0] * 30 + aRGB[1] * 59 + aRGB[2] * 11) / 100;
}

/* How light a colour of the hair is among the others, onto the three of the new colour */
static void herolook_ColorHair(const uint16_t *pRamp, unsigned nColor, const HAIRCOLOR *pNew, int *pRGB)
{
    const int nDark = herolook_GetLight(pRamp[0]);
    int nLight = nDark;
    int n;

    for (int i = 1; i <= RAMP_MAX && pRamp[i] != 0; i++) {
        const int nThis = herolook_GetLight(pRamp[i]);

        nLight = nThis > nLight ? nThis : nLight;
    }
    n = nLight == nDark ? 100 : (herolook_GetLight(nColor) - nDark) * 200 / (nLight - nDark);
    n = n < 0 ? 0 : n > 200 ? 200 : n;
    for (int k = 0; k < 3; k++) {
        const uint8_t(*pStop)[3] = &pNew->aStop[n / 100 > 1 ? 1 : n / 100];
        const int nPart = n - (n / 100 > 1 ? 1 : n / 100) * 100;

        pRGB[k] = pStop[0][k] + (pStop[1][k] - pStop[0][k]) * nPart / 100;
    }
}

/* Is the skin of this palette skin, or a part of clothes in one of its colours? */
static int herolook_HasSkin(const uint16_t *pColors, int nColors)
{
    int bMiddle = 0, bShadow = 0;

    for (int i = 0; i < nColors; i++) {
        bMiddle |= pColors[i] == SKIN_MIDDLE;
        bShadow |= pColors[i] == SKIN_SHADOW;
    }
    return bMiddle && bShadow;
}

/* The colours a sprite of the hero has instead of pColors, or NULL: the same ones */
const void *HEROLOOK_GetPalette(const struct CHAR *pChar, int nPart, const SPR *pSpr, const void *pColors)
{
    static uint16_t s_aColor[256];
    const uint16_t *pSource = (const uint16_t *)pColors;
    const HEROLOOK *pLook = herolook_GetFor(pChar);
    const HAIRSTYLE *pHair = &s_aHair[pLook->aStyle[HEROLOOK_HAIR]];
    const int bHair = pChar->aCostumePiece[PART_HEAD] == pHair->nHair && nPart == PART_HEAD;
    const int bFace = nPart == PART_FACE;
    const int bBody = nPart == PART_BODY || nPart == PART_BODY_FRONT;
    const uint16_t *pRamp = pHair->aRamp;
    int nColors, bSkin;

    if ((!bHair && !bFace && !bBody) || pSpr == NULL || pSource == NULL || GRP_nBPP != 2) {
        return NULL;
    }
    if (pLook->aStyle[HEROLOOK_HAIR_COLOR] == 0 && pLook->aStyle[HEROLOOK_SKIN] == 0 &&
        pLook->aStyle[HEROLOOK_EYES] == 0) {
        return NULL;
    }
    if (bFace && pChar->aCostumePiece[PART_FACE] != pHair->nFace) { /* the face of another style, below a hat */
        for (int i = 0; i < HAIR_COUNT; i++) {
            if (s_aHair[i].nFace == pHair->nHatFace) {
                pHair = &s_aHair[i];
                break;
            }
        }
        pRamp = pHair->aRamp;
    }
    nColors = SPR_COLOR_COUNT(pSpr);
    bSkin = pLook->aStyle[HEROLOOK_SKIN] != 0 &&
            (!bBody || pChar->aCostumePiece[nPart] == PIECE_BARE_BACK || herolook_HasSkin(pSource, nColors));
    for (int i = 0; i < nColors; i++) {
        const unsigned nColor = pSource[i];
        int aRGB[3];

        s_aColor[i] = (uint16_t)nColor;
        if (i == pSpr->nTransparent) {
            continue;
        }
        if (!bBody && herolook_Find(pRamp, RAMP_MAX, nColor) >= 0) {
            if (pLook->aStyle[HEROLOOK_HAIR_COLOR] == 0) {
                continue;
            }
            herolook_ColorHair(pRamp, nColor, &s_aHairColor[pLook->aStyle[HEROLOOK_HAIR_COLOR]], aRGB);
        } else if (bFace && pLook->aStyle[HEROLOOK_EYES] != 0 && herolook_Find(pHair->aEye, 4, nColor) >= 0) {
            const uint8_t *pNew =
                s_aEyes[pLook->aStyle[HEROLOOK_EYES]].aStop[herolook_Find(pHair->aEye, 4, nColor) > 0];

            for (int k = 0; k < 3; k++) {
                aRGB[k] = pNew[k];
            }
        } else if (bSkin && (herolook_Find(s_aSkinColor, COUNT(s_aSkinColor), nColor) >= 0 ||
                             (!bBody && herolook_Find(s_aFaceColor, COUNT(s_aFaceColor), nColor) >= 0))) {
            herolook_GetRGB565(nColor, aRGB);
            for (int k = 0; k < 3; k++) {
                aRGB[k] = herolook_Clamp(aRGB[k] * s_aSkin[pLook->aStyle[HEROLOOK_SKIN]].aRate[k] / 100);
            }
        } else {
            continue;
        }
        s_aColor[i] = (uint16_t)GRP_GetPixelFromRGB_565(aRGB[0], aRGB[1], aRGB[2]);
    }
    return s_aColor;
}

/* ---- a preview ---------------------------------------------------------------------------- */

void HEROLOOK_DrawPreview(const struct CHAR *pChar, const HEROLOOK *pLook, int x, int y, int nDirection, int nAction,
                          int nFrame, int bWeapon)
{
    const ACT *pAct = CHAR_FindAction((CHAR *)pChar, nAction);

    if (pAct == NULL || pAct->nAnimation < 0 || pAct->nFrameCount == 0) {
        return;
    }
    s_PreviewChar = *pChar;
    s_bPreviewWeapon = bWeapon;
    s_nPreviewCostume = pChar->nType == CHAR_TYPE_NPC ? CHAR_GetDisplayInfo((CHAR *)pChar) : -1;
    s_PreviewChar.nType = CHAR_TYPE_PLAYER;
    s_PreviewChar.nDisplayType = CHAR_DISPLAY_COSTUME;
    s_PreviewChar.nDisplayInfo = 0;
    s_PreviewChar.nDirection3 = nDirection == DIR_UP ? 2 : nDirection == DIR_DOWN ? 0 : 1;
    s_pPreview = pLook;
    CHAR_DrawEx(&s_PreviewChar, x, y, nDirection, pAct->nAnimation, nFrame % pAct->nFrameCount);
    s_pPreview = NULL;
}

/* Somebody as he walks about, without weapons */
static void herolook_DrawAsWorn(const struct CHAR *pChar, int x, int y)
{
    const ACT *pAct = CHAR_FindAction((CHAR *)pChar, ACT_STAND_TOWN);

    if (pAct == NULL || pAct->nAnimation < 0 || pAct->nFrameCount == 0) {
        return;
    }
    s_PreviewChar = *pChar;
    s_PreviewChar.nDirection3 = 0;
    CHAR_UpdateCostumePieceIndex(&s_PreviewChar);
    for (int i = PART_CLOAK + 1; i < CHAR_COSTUME_PARTS; i++) {
        if (i != PART_BODY_FRONT && i != PART_CROWN) {
            herolook_SetPart(&s_PreviewChar, i, -1, -1);
        }
    }
    CHAR_DrawEx(&s_PreviewChar, x, y, DIR_DOWN, pAct->nAnimation, 0);
}

/* pLook NULL: herolook_DrawAsWorn, and the next four do not matter */
static int herolook_Snap(const struct CHAR *pChar, const HEROLOOK *pLook, int nDirection, int nAction, int nFrame,
                         int bWeapon, HEROSNAP *pSnap)
{
    enum { W = HEROSNAP_W, H = HEROSNAP_H };
    static uint16_t aSaved[H][W];
    uint8_t *const pScreen = (uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * GRP_nDisplayBY +
                             (ptrdiff_t)GRP_nBPP * GRP_nDisplayBX;
    int nSolid = 0;

    memset(pSnap, 0, sizeof *pSnap);
    if (GRP_nBPP != 2 || GRP_nDisplayW < W || GRP_nDisplayH < H) {
        return 0;
    }
    for (int i = 0; i < H; i++) {
        memcpy(aSaved[i], pScreen + (ptrdiff_t)GRP_nBPL * i, sizeof aSaved[i]);
    }
    GRP_SetClip(0, 0, W - 1, H - 1);
    for (int nPass = 0; nPass < 2; nPass++) { /* on black and on white: what is the same is not the ground */
        for (int i = 0; i < H; i++) {
            memset(pScreen + (ptrdiff_t)GRP_nBPL * i, nPass == 0 ? 0 : 0xff, sizeof aSaved[i]);
        }
        if (pLook != NULL) {
            HEROLOOK_DrawPreview(pChar, pLook, HEROSNAP_FEET_X, HEROSNAP_FEET_Y, nDirection, nAction, nFrame, bWeapon);
        } else {
            herolook_DrawAsWorn(pChar, HEROSNAP_FEET_X, HEROSNAP_FEET_Y);
        }
        for (int i = 0; i < H; i++) {
            const uint16_t *pRow = (const uint16_t *)(const void *)(pScreen + (ptrdiff_t)GRP_nBPL * i);

            for (int k = 0; k < W; k++) {
                if (nPass == 0) {
                    pSnap->aColor[i][k] = pRow[k];
                } else {
                    pSnap->aSolid[i][k] = pRow[k] != 0xffff || pSnap->aColor[i][k] == 0xffff;
                    nSolid += pSnap->aSolid[i][k];
                }
            }
        }
    }
    GRP_ResetClip();
    for (int i = 0; i < H; i++) {
        memcpy(pScreen + (ptrdiff_t)GRP_nBPL * i, aSaved[i], sizeof aSaved[i]);
    }
    return nSolid != 0;
}

int HEROLOOK_Snap(const struct CHAR *pChar, const HEROLOOK *pLook, int nDirection, int nAction, int nFrame,
                  int bWeapon, HEROSNAP *pSnap)
{
    return herolook_Snap(pChar, pLook, nDirection, nAction, nFrame, bWeapon, pSnap);
}

int HEROLOOK_SnapAsWorn(const struct CHAR *pChar, HEROSNAP *pSnap)
{
    return CHAR_GetDisplayType((CHAR *)pChar) == CHAR_DISPLAY_COSTUME &&
           herolook_Snap(pChar, NULL, DIR_DOWN, ACT_STAND_TOWN, 0, 0, pSnap);
}

/* ---- in the save file ----------------------------------------------------------------------- */

#define SAVE_MAGIC   0x4c48 /* "HL" */
#define SAVE_VERSION 1
#define SAVE_HEADER  6 /* magic, version, size of the rest, see save_FindExtra; then the sum of the data */
#define SAVE_DATA    (HEROLOOK_STYLE_COUNT + 2 * HEROLOOK_WEAR_COUNT + 5 + ITEM_MAX / 8)

_Static_assert(SAVE_HEADER + SAVE_DATA == HEROLOOK_SAVE_SIZE, "HEROLOOK_SAVE_SIZE");
_Static_assert(2 + SAVE_DATA <= UINT8_MAX, "the size of the block");

static uint16_t herolook_GetSum(const uint8_t *p, int nSize)
{
    unsigned n = 0x1d0f;

    while (nSize-- > 0) {
        n = (n * 31 + *p++) & 0xffff;
    }
    return (uint16_t)n;
}

int HEROLOOK_Save(uint8_t *p)
{
    static const uint8_t aReserved[5] = {0};
    uint8_t *q = p + SAVE_HEADER;

    HEROLOOK_CollectOwned();
    MEM_Write_S(&q, s_Look.aStyle, HEROLOOK_STYLE_COUNT);
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        MEM_WriteUint16_S(&q, (uint16_t)s_Look.anWear[i]);
    }
    MEM_Write_S(&q, aReserved, sizeof aReserved);
    MEM_Write_S(&q, s_aCollected, sizeof s_aCollected);
    q = p;
    MEM_WriteUint16_S(&q, SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, 2 + SAVE_DATA);
    MEM_WriteUint16_S(&q, herolook_GetSum(p + SAVE_HEADER, SAVE_DATA));
    return SAVE_HEADER + SAVE_DATA;
}

/* The styles and what follows them, or NULL */
static const uint8_t *herolook_FindData(const uint8_t *p, int nSize)
{
    for (int i = 0; i + SAVE_HEADER <= nSize; i++) {
        const uint8_t *q = p + i;
        int nData, nSum;

        if (MEM_ReadUint16_S(&q) != SAVE_MAGIC || MEM_ReadUint8_S(&q) < SAVE_VERSION) {
            continue;
        }
        nData = MEM_ReadUint8_S(&q) - 2;
        nSum = MEM_ReadUint16_S(&q);
        if (nData >= SAVE_DATA && i + SAVE_HEADER + nData <= nSize && herolook_GetSum(q, nData) == nSum) {
            return q;
        }
    }
    return NULL;
}

void HEROLOOK_Load(const uint8_t *p, int nSize)
{
    const uint8_t *q = herolook_FindData(p, nSize);

    HEROLOOK_Initialize();
    if (q == NULL) {
        return;
    }
    HEROLOOK_LoadLook(p, nSize, &s_Look);
    MEM_Skip_S(&q, HEROLOOK_STYLE_COUNT + 2 * HEROLOOK_WEAR_COUNT + 5);
    MEM_Read_S(s_aCollected, &q, sizeof s_aCollected);
}

void HEROLOOK_LoadLook(const uint8_t *p, int nSize, HEROLOOK *pLook)
{
    const uint8_t *q = herolook_FindData(p, nSize);

    memset(pLook, 0, sizeof *pLook);
    if (q == NULL) {
        return;
    }
    MEM_Read_S(pLook->aStyle, &q, HEROLOOK_STYLE_COUNT);
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        pLook->anWear[i] = (int16_t)MEM_ReadUint16_S(&q);
    }
    herolook_Correct(pLook);
}
