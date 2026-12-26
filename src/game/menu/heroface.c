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
#define FACE_COUNT   12

typedef struct HEROFACE {
    SGL_Texture *pTexture; /* NULL: not used yet */
    uint8_t      aStyle[HEROLOOK_STYLE_COUNT];
    int8_t       nClass;
    uint8_t      bRound, bGrey;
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
    const int nMin = pFace->bRound ? ROUND_PIXELS : FACE_PIXELS;
    const int nTop = MATH_Max(0, MATH_Min(heroface_FindTop(pSnap) + (pFace->bRound ? 1 : -1), HEROSNAP_H - nMin));
    const int nPixels = MATH_Max(nMin, FACE_BOTTOM + (pFace->bRound ? 3 : 0) - nTop);

    memset(pFace->aPixel, 0, sizeof pFace->aPixel);
    for (int y = 0; y < FACE_SIZE; y++) {
        for (int x = 0; x < FACE_SIZE; x++) {
            const int nRow = nTop + y * nPixels / FACE_SIZE;
            const int nColumn = HEROSNAP_FEET_X - nPixels / 2 + x * nPixels / FACE_SIZE;
            const int nX = 2 * x + 1 - FACE_SIZE, nY = 2 * y + 1 - FACE_SIZE;
            const unsigned nColor = pSnap->aColor[nRow][nColumn];
            uint8_t *pPixel = pFace->aPixel[y][x];

            if (!pSnap->aSolid[nRow][nColumn] || (pFace->bRound && nX * nX + nY * nY > FACE_SIZE * FACE_SIZE)) {
                continue;
            }
            pPixel[0] = (uint8_t)((nColor >> 11) * 255 / 31);
            pPixel[1] = (uint8_t)((nColor >> 5 & 63) * 255 / 63);
            pPixel[2] = (uint8_t)((nColor & 31) * 255 / 31);
            pPixel[3] = 255;
            if (pFace->bGrey) {
                pPixel[0] = pPixel[1] = pPixel[2] = (uint8_t)((pPixel[0] * 30 + pPixel[1] * 59 + pPixel[2] * 11) / 130);
            }
        }
    }
}

static const HEROFACE *heroface_Get(const struct CHAR *pHero, const uint8_t *pStyle, int bRound, int bGrey)
{
    static HEROSNAP snap;
    HEROFACE *pFace = &s_aFace[0];
    HEROLOOK look;

    if (pHero->nType != CHAR_TYPE_PLAYER && PLAYER_pMainPlayer != NULL) {
        pHero = PLAYER_pMainPlayer;
    }
    for (int i = 0; i < FACE_COUNT; i++) {
        HEROFACE *p = &s_aFace[i];

        if (p->pTexture != NULL && memcmp(p->aStyle, pStyle, sizeof p->aStyle) == 0 && p->nClass == pHero->nClass &&
            p->bRound == bRound && p->bGrey == bGrey) {
            return p;
        }
        if (pFace->pTexture != NULL && (p->pTexture == NULL || p->nUsed < pFace->nUsed)) {
            pFace = p; /* a free one, or the one that was not needed for the longest time */
        }
    }
    memcpy(look.aStyle, pStyle, sizeof look.aStyle);
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        look.anWear[i] = HEROLOOK_HIDDEN;
    }
    if (!HEROLOOK_Snap(pHero, &look, DIR_DOWN, ACT_STAND_TOWN, 0, 0, &snap)) {
        return NULL;
    }
    if (pFace->pTexture != NULL) {
        SGL_DeleteTexture(pFace->pTexture);
    }
    memcpy(pFace->aStyle, pStyle, sizeof pFace->aStyle);
    pFace->nClass = pHero->nClass;
    pFace->bRound = (uint8_t)bRound;
    pFace->bGrey = (uint8_t)bGrey;
    heroface_Paint(pFace, &snap);
    pFace->pTexture = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, pFace->aPixel);
    return pFace;
}

int HEROFACE_Draw(const struct CHAR *pHero, const uint8_t *pStyle, int x, int y, int nSize, int bRound, int bGrey,
                  int nAlpha)
{
    const HEROFACE *pFace = heroface_Get(pHero, pStyle != NULL ? pStyle : HEROLOOK_Get()->aStyle, bRound != 0, bGrey != 0);
    const intptr_t nOld = GRPX_Scale;

    if (pFace == NULL) {
        return 0;
    }
    s_aFace[pFace - s_aFace].nUsed = ++s_nDrawn;
    GRPX_Scale = (nSize * 100 + FACE_SIZE / 2) / FACE_SIZE;
    GRPX_DrawPartEx(pFace->pTexture, x, y, 0, 0, FACE_SIZE, FACE_SIZE, 0, 0, GRPX_ALIGN_LEFT, 1, nAlpha);
    GRPX_Scale = nOld;
    return 1;
}
