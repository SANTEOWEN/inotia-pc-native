/* heroface.c - see heroface.h. The pictures of the UI are textures, so the pixels of the software
 * renderer are made one, once for each look. */
#include "game/menu/heroface.h"

#include <stddef.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/herolook.h"
#include "game/char/player.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/math.h"

#define FACE_PIXELS  24 /* of the hero, in each direction; more when the hair is tall */
#define ROUND_PIXELS 26 /* the same in the circle, whose lower part is behind the bars of life */
#define FACE_BOTTOM  (HEROSNAP_FEET_Y - 13) /* the line below the shoulders */
#define FACE_SIZE    240
#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define FACE_COUNT   32 /* more than are on one screen: all save slots have 3 each */

/* The costume parts in the picture of somebody other than the hero */
static const uint8_t s_aPart[] = {0, 1, 2, 3, 11, 12};
#define PART_COUNT ((int)(sizeof s_aPart / sizeof s_aPart[0]))

typedef struct FACEKEY { /* what a picture depends on; compared as a whole, so clear it first */
    int16_t aCostume[2 * PART_COUNT]; /* pieces and palettes; all 0 for the hero */
    HEROLOOK look; /* of the hero; anWear: HEROLOOK_GetShownItem */
    int8_t  nClass;                       /* of the hero, or -1: somebody else */
    uint8_t bRound, bGrey;
} FACEKEY;

typedef struct HEROFACE {
    SGL_Texture *pTexture; /* NULL: not used yet */
    FACEKEY      key;
    unsigned     nUsed; /* the order in which they were drawn */
    uint8_t      aPixel[TEXTURE_SIZE][TEXTURE_SIZE][4];
} HEROFACE;

static HEROFACE s_aFace[FACE_COUNT];
static unsigned s_nDrawn;

/* The highest line with hair in it: some styles are taller than others */
static int heroface_FindTop(const HEROSNAP *pSnap)
{
    for (int y = 0; y < HEROSNAP_H; y++) {
        for (int x = 0; x < HEROSNAP_W; x++) {
            if (pSnap->aSolid[y][x]) {
                return y;
            }
        }
    }
    return 0;
}

static void heroface_Paint(HEROFACE *pFace, const HEROSNAP *pSnap)
{
    const int nMin = pFace->key.bRound ? ROUND_PIXELS : FACE_PIXELS;
    const int nTop = MATH_Max(0, MATH_Min(heroface_FindTop(pSnap) + (pFace->key.bRound ? 1 : -1), HEROSNAP_H - nMin));
    const int nPixels = MATH_Max(nMin, FACE_BOTTOM + (pFace->key.bRound ? 3 : 0) - nTop);

    memset(pFace->aPixel, 0, sizeof pFace->aPixel);
    for (int y = 0; y < FACE_SIZE; y++) {
        for (int x = 0; x < FACE_SIZE; x++) {
            const int nRow = nTop + y * nPixels / FACE_SIZE;
            const int nColumn = HEROSNAP_FEET_X - nPixels / 2 + x * nPixels / FACE_SIZE;
            const int nX = 2 * x + 1 - FACE_SIZE, nY = 2 * y + 1 - FACE_SIZE;
            const unsigned nColor = pSnap->aColor[nRow][nColumn];
            uint8_t *pPixel = pFace->aPixel[y][x];

            if (!pSnap->aSolid[nRow][nColumn] || (pFace->key.bRound && nX * nX + nY * nY > FACE_SIZE * FACE_SIZE)) {
                continue;
            }
            pPixel[0] = (uint8_t)((nColor >> 11) * 255 / 31);
            pPixel[1] = (uint8_t)((nColor >> 5 & 63) * 255 / 63);
            pPixel[2] = (uint8_t)((nColor & 31) * 255 / 31);
            pPixel[3] = 255;
            if (pFace->key.bGrey) {
                pPixel[0] = pPixel[1] = pPixel[2] = (uint8_t)((pPixel[0] * 30 + pPixel[1] * 59 + pPixel[2] * 11) / 130);
            }
        }
    }
}

/* The picture for pKey, made if there is none yet; NULL: the sprites are not loaded */
static HEROFACE *heroface_Get(const struct CHAR *pChar, const FACEKEY *pKey)
{
    static HEROSNAP snap;
    HEROFACE *pFace = &s_aFace[0];
    int bDone;

    for (int i = 0; i < FACE_COUNT; i++) {
        HEROFACE *p = &s_aFace[i];

        if (p->pTexture != NULL && memcmp(&p->key, pKey, sizeof *pKey) == 0) {
            return p;
        }
        if (pFace->pTexture != NULL && (p->pTexture == NULL || p->nUsed < pFace->nUsed)) {
            pFace = p; /* a free one, or the one that was not needed for the longest time */
        }
    }
    if (pKey->nClass >= 0) {
        bDone = HEROLOOK_Snap(pChar, &pKey->look, DIR_DOWN, ACT_STAND_TOWN, 0, 0, &snap);
    } else {
        bDone = HEROLOOK_SnapAsWorn(pChar, &snap);
    }
    if (!bDone) {
        return NULL;
    }
    if (pFace->pTexture != NULL) {
        SGL_DeleteTexture(pFace->pTexture);
    }
    pFace->key = *pKey;
    heroface_Paint(pFace, &snap);
    pFace->pTexture = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, pFace->aPixel);
    return pFace;
}

static int heroface_DrawKey(const struct CHAR *pChar, const FACEKEY *pKey, int x, int y, int nSize, int nAlpha)
{
    HEROFACE *pFace = heroface_Get(pChar, pKey);
    const intptr_t nOld = GRPX_Scale;

    if (pFace == NULL) {
        return 0;
    }
    pFace->nUsed = ++s_nDrawn;
    GRPX_Scale = (nSize * 100 + FACE_SIZE / 2) / FACE_SIZE;
    GRPX_DrawPartEx(pFace->pTexture, x, y, 0, 0, FACE_SIZE, FACE_SIZE, 0, 0, GRPX_ALIGN_LEFT, 1, nAlpha);
    GRPX_Scale = nOld;
    return 1;
}

int HEROFACE_Draw(const struct CHAR *pHero, const HEROLOOK *pLook, int x, int y, int nSize, int bRound, int bGrey,
                  int nAlpha)
{
    const int bDouble = pHero->nType != CHAR_TYPE_PLAYER; /* of the story, who does not wear the hero's things */
    FACEKEY key;

    if (bDouble && PLAYER_pMainPlayer != NULL) {
        pHero = PLAYER_pMainPlayer;
    }
    if (pLook == NULL) {
        pLook = HEROLOOK_Get();
    }
    memset(&key, 0, sizeof key);
    memcpy(key.look.aStyle, pLook->aStyle, sizeof key.look.aStyle);
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        key.look.anWear[i] = (int16_t)(bDouble ? HEROLOOK_HIDDEN : HEROLOOK_GetShownItem(pHero, pLook, i));
    }
    key.nClass = pHero->nClass;
    key.bRound = bRound != 0;
    key.bGrey = bGrey != 0;
    return heroface_DrawKey(pHero, &key, x, y, nSize, nAlpha);
}

int HEROFACE_DrawMember(const struct CHAR *pChar, int x, int y, int nSize, int bRound, int bGrey, int nAlpha)
{
    FACEKEY key;

    if (HEROLOOK_IsHero(pChar)) {
        return HEROFACE_Draw(pChar, NULL, x, y, nSize, bRound, bGrey, nAlpha);
    }
    if (CHAR_GetDisplayType((CHAR *)pChar) != CHAR_DISPLAY_COSTUME) {
        return 0;
    }
    memset(&key, 0, sizeof key);
    for (int i = 0; i < PART_COUNT; i++) {
        int nPalette;

        key.aCostume[2 * i] = (int16_t)CHAR_CalculateCostumePieceIndex((CHAR *)pChar, s_aPart[i], &nPalette);
        key.aCostume[2 * i + 1] = (int16_t)nPalette;
    }
    key.nClass = -1;
    key.bRound = bRound != 0;
    key.bGrey = bGrey != 0;
    return heroface_DrawKey(pChar, &key, x, y, nSize, nAlpha);
}
