/* worldmap_picture.c - see worldmap_picture.h. Nothing here is in the original. */
#include "game/worldmap/worldmap_picture.h"

#include <stddef.h>
#include <string.h>

#include "game/sgl/grpx.h"
#include "game/sgl/image_decode.h"
#include "platform/cs/cs.h"
#include "game/worldmap/worldmapbuilder.h"

#include "worldmap_png.h" /* made by CMake from worldmap.png */

#define TEXELS      WORLDMAPPICTURE_TEXELS
#define PIXEL_BYTES 4 /* RGBA */
#define GLOW_RADIUS 19
#define MARK_RADIUS 17 /* of a cell: the round mark, then the rings that spread from it */
#define MARK_SIZE   (2 * MARK_RADIUS + 1)
#define MARK_RINGS  5
#define MARK_STEPS  8 /* without a ring in the last ones */

/* The marks in the picture, by nSprite */
static const struct {
    int16_t nX, nY;
} s_aPlace[WORLDMAP_SPRITE_COUNT] = {
    [0] = { 42, 177 }, [1] = { 25, 232 }, [2] = { 88, 212 }, [3] = { 47, 276 }, [4] = { 49, 330 },
    [5] = { 110, 267 }, [6] = { 136, 238 }, [7] = { 133, 195 }, [8] = { 97, 308 },
    [9] = { 100, 347 }, [11] = { 96, 383 }, [12] = { 82, 400 }, [14] = { 164, 459 },
    [15] = { 204, 446 }, [16] = { 211, 413 }, [17] = { 244, 410 }, [18] = { 191, 462 },
    [19] = { 227, 447 }, [20] = { 242, 478 }, [22] = { 218, 484 }, [23] = { 179, 479 },
    [24] = { 154, 427 }, [25] = { 158, 373 }, [26] = { 193, 279 }, [27] = { 197, 314 },
    [28] = { 179, 343 }, [29] = { 206, 340 }, [30] = { 234, 346 }, [31] = { 255, 335 },
    [33] = { 242, 305 }, [34] = { 198, 376 }, [35] = { 218, 384 }, [36] = { 263, 384 },
    [37] = { 290, 379 }, [38] = { 277, 335 }, [39] = { 304, 344 }, [40] = { 372, 320 },
    [41] = { 363, 328 }, [42] = { 346, 376 }, [44] = { 378, 380 }, [45] = { 335, 280 },
    [46] = { 290, 255 }, [47] = { 268, 235 }, [48] = { 243, 230 }, [49] = { 303, 227 },
    [50] = { 301, 191 }, [51] = { 336, 192 }, [52] = { 373, 159 }, [53] = { 361, 201 },
    [55] = { 304, 157 }, [56] = { 331, 143 }, [57] = { 252, 182 }, [58] = { 269, 140 },
    [59] = { 295, 126 }, [60] = { 322, 112 }, [61] = { 277, 87 }, [62] = { 332, 76 },
    [63] = { 354, 44 }, [64] = { 215, 143 }, [66] = { 233, 128 }, [67] = { 237, 112 },
    [68] = { 188, 131 }, [69] = { 213, 97 }, [70] = { 226, 83 }, [71] = { 195, 78 },
    [72] = { 214, 28 }, [73] = { 175, 89 }, [74] = { 144, 90 }, [75] = { 151, 108 },
};

typedef struct WORLDMAPIMAGE {
    uint8_t     *pPixels; /* used by the texture until it is deleted */
    SGL_Texture *pTexture;
    int          nWidth, nHeight; /* in pixels of the picture */
} WORLDMAPIMAGE;

static WORLDMAPIMAGE s_Picture, s_Mark, s_Glow;
static int           s_nGlowSprite = -1; /* the area in s_Glow */

static void DestroyImage(WORLDMAPIMAGE *pImage)
{
    if (pImage->pTexture != NULL) {
        SGL_DeleteTexture(pImage->pTexture);
    }
    if (pImage->pPixels != NULL) {
        CS_knlFree(pImage->pPixels);
    }
    memset(pImage, 0, sizeof *pImage);
}

/* Empty pixels; the texture follows when they are painted. Not from the pool of MEM_Malloc: it has
 * 8 MB, and a map with its monsters leaves less than the 3.2 MB this picture takes. */
static int CreateImage(WORLDMAPIMAGE *pImage, int nWidth, int nHeight)
{
    const size_t nSize = (size_t)nWidth * (size_t)nHeight * TEXELS * TEXELS * PIXEL_BYTES;

    pImage->pPixels = CS_knlAlloc(nSize);
    if (pImage->pPixels == NULL) {
        return 0;
    }
    memset(pImage->pPixels, 0, nSize);
    pImage->nWidth = nWidth;
    pImage->nHeight = nHeight;
    return 1;
}

static void CreateTexture(WORLDMAPIMAGE *pImage)
{
    pImage->pTexture = SGL_CreateTextureFromMem((unsigned)(pImage->nWidth * TEXELS),
                                                (unsigned)(pImage->nHeight * TEXELS), pImage->pPixels);
}

static void PutPixel(WORLDMAPIMAGE *pImage, int x, int y, const uint8_t *pRGB)
{
    for (int v = 0; v < TEXELS; v++) {
        for (int u = 0; u < TEXELS; u++) {
            uint8_t *p = pImage->pPixels +
                         (ptrdiff_t)((y * TEXELS + v) * pImage->nWidth * TEXELS + x * TEXELS + u) * PIXEL_BYTES;

            memcpy(p, pRGB, 3);
            p[3] = 0xff;
        }
    }
}

/* nWidth pixels of an image from column nLeft on */
static void DrawImage(const WORLDMAPIMAGE *pImage, int nLeft, int nWidth, int x, int y, int nMode, int nAlpha,
                      int nScale)
{
    const intptr_t nOldScale = GRPX_Scale;

    if (pImage->pTexture == NULL) {
        return;
    }
    GRPX_Scale = nScale / TEXELS;
    GRPX_DrawPartEx(pImage->pTexture, x, y, nLeft * TEXELS, 0, nWidth * TEXELS, pImage->nHeight * TEXELS,
                    0, 0, GRPX_ALIGN_LEFT, nMode, nAlpha);
    GRPX_Scale = nOldScale;
}

void WORLDMAPPICTURE_Destroy(void)
{
    DestroyImage(&s_Glow);
    DestroyImage(&s_Mark);
    DestroyImage(&s_Picture);
    s_nGlowSprite = -1;
}

/* The color of the mark at (u, v) from its middle; NULL outside */
static const uint8_t *GetMarkColor(int u, int v)
{
    static const uint8_t anOutline[3] = { 26, 20, 46 }, anRim[3] = { 255, 248, 226 }, anBlue[3] = { 30, 138, 240 },
                         anDark[3] = { 18, 82, 184 }, anShine[3] = { 196, 242, 255 };
    const int nFar = u * u + v * v;

    if (nFar > 68) {
        return NULL;
    }
    if (nFar > 45) {
        return anOutline;
    }
    if (nFar > 24) {
        return anRim;
    }
    if ((u + 2) * (u + 2) + (v + 2) * (v + 2) <= 2) {
        return anShine;
    }
    return u + v > 3 ? anDark : anBlue;
}

/* The color of a ring; the wider ones have gaps */
static const uint8_t *GetRingColor(int nRing, int u, int v)
{
    static const uint8_t anLight[3] = { 150, 232, 255 }, anEdge[3] = { 24, 104, 200 };
    const int nFar = u * u + v * v;
    const int nRadius = 9 + 2 * nRing;
    const int bGap = ((u + v) & 1) != 0;

    if (nFar > nRadius * (nRadius + 1) || nFar <= (nRadius - 2) * (nRadius - 1) ||
        (bGap && nRing == MARK_RINGS - 1)) {
        return NULL;
    }
    if (nFar > nRadius * (nRadius - 1)) {
        return anEdge;
    }
    return bGap && nRing >= 3 ? NULL : anLight;
}

static int CreateMark(void)
{
    if (!CreateImage(&s_Mark, MARK_SIZE * (1 + MARK_RINGS), MARK_SIZE)) {
        return 0;
    }
    for (int i = 0; i <= MARK_RINGS; i++) {
        for (int v = -MARK_RADIUS; v <= MARK_RADIUS; v++) {
            for (int u = -MARK_RADIUS; u <= MARK_RADIUS; u++) {
                const uint8_t *pRGB = i == 0 ? GetMarkColor(u, v) : GetRingColor(i - 1, u, v);

                if (pRGB != NULL) {
                    PutPixel(&s_Mark, i * MARK_SIZE + u + MARK_RADIUS, v + MARK_RADIUS, pRGB);
                }
            }
        }
    }
    CreateTexture(&s_Mark);
    return 1;
}

int WORLDMAPPICTURE_Create(void)
{
    DECODE_BITMAP  bitmap;
    const uint8_t *pRGB;
    int            bDone;

    WORLDMAPPICTURE_Destroy();
    if (!DecodePNG(&bitmap, WORLDMAP_PNG, (int)sizeof WORLDMAP_PNG) || bitmap.hPixels == NULL) {
        return 0;
    }
    pRGB = CS_GETDPTR(bitmap.hPixels); /* 24 bits per pixel */
    bDone = CreateImage(&s_Picture, bitmap.biWidth, bitmap.biHeight);
    for (int i = 0; bDone && i < bitmap.biWidth * bitmap.biHeight; i++) {
        PutPixel(&s_Picture, i % bitmap.biWidth, i / bitmap.biWidth, pRGB + (ptrdiff_t)i * 3);
    }
    CS_knlFree(bitmap.hPixels);
    if (!bDone || !CreateMark()) {
        WORLDMAPPICTURE_Destroy();
        return 0;
    }
    CreateTexture(&s_Picture);
    return 1;
}

int WORLDMAPPICTURE_GetWidth(void)
{
    return s_Picture.nWidth;
}

int WORLDMAPPICTURE_GetHeight(void)
{
    return s_Picture.nHeight;
}

const uint8_t *WORLDMAPPICTURE_GetPixels(void)
{
    return s_Picture.pPixels;
}

int WORLDMAPPICTURE_GetPlace(int nSprite, int *pnX, int *pnY)
{
    if (nSprite < 0 || nSprite >= WORLDMAP_SPRITE_COUNT || s_aPlace[nSprite].nX == 0) {
        return 0;
    }
    *pnX = s_aPlace[nSprite].nX;
    *pnY = s_aPlace[nSprite].nY;
    return 1;
}

void WORLDMAPPICTURE_Draw(int x, int y, int nScale)
{
    DrawImage(&s_Picture, 0, s_Picture.nWidth, x, y, 1, 0, nScale);
}

/* The picture in a circle around the place, with every other pixel left out at its edge */
static void CreateGlow(int nSprite)
{
    int nX, nY;

    DestroyImage(&s_Glow);
    s_nGlowSprite = nSprite;
    if (!WORLDMAPPICTURE_GetPlace(nSprite, &nX, &nY) ||
        !CreateImage(&s_Glow, 2 * GLOW_RADIUS + 1, 2 * GLOW_RADIUS + 1)) {
        return;
    }
    for (int v = -GLOW_RADIUS; v <= GLOW_RADIUS; v++) {
        for (int u = -GLOW_RADIUS; u <= GLOW_RADIUS; u++) {
            const int nFar = u * u + v * v;
            const int x = nX + u, y = nY + v;
            const ptrdiff_t nPixel = (ptrdiff_t)(y * s_Picture.nWidth * TEXELS + x) * TEXELS;

            if (x < 0 || y < 0 || x >= s_Picture.nWidth || y >= s_Picture.nHeight ||
                nFar > GLOW_RADIUS * GLOW_RADIUS ||
                (nFar > (GLOW_RADIUS - 3) * (GLOW_RADIUS - 3) && ((u + v) & 1) != 0)) {
                continue;
            }
            PutPixel(&s_Glow, u + GLOW_RADIUS, v + GLOW_RADIUS, s_Picture.pPixels + nPixel * PIXEL_BYTES);
        }
    }
    CreateTexture(&s_Glow);
}

void WORLDMAPPICTURE_DrawGlow(int nSprite, int x, int y, int nScale, int nStrength)
{
    int nX, nY;

    if (s_Picture.pPixels == NULL || !WORLDMAPPICTURE_GetPlace(nSprite, &nX, &nY)) {
        return;
    }
    if (nSprite != s_nGlowSprite) {
        CreateGlow(nSprite);
    }
    DrawImage(&s_Glow, 0, s_Glow.nWidth, x + (nX - GLOW_RADIUS) * nScale / 100,
              y + (nY - GLOW_RADIUS) * nScale / 100, 2, 100 - nStrength, nScale);
}

void WORLDMAPPICTURE_DrawMark(int x, int y, int nScale, int nStep)
{
    const int nRing = nStep % MARK_STEPS;

    x -= MARK_SIZE * nScale / 200;
    y -= MARK_SIZE * nScale / 200;
    if (nRing >= 0 && nRing < MARK_RINGS) {
        DrawImage(&s_Mark, (1 + nRing) * MARK_SIZE, MARK_SIZE, x, y, 1, 0, nScale);
    }
    DrawImage(&s_Mark, 0, MARK_SIZE, x, y, 1, 0, nScale);
}
