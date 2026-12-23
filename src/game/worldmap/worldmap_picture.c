/* worldmap_picture.c - see worldmap_picture.h. Nothing here is in the original. */
#include "game/worldmap/worldmap_picture.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"

#define PIXEL_BYTES 4 /* RGBA */

static const SPR   *s_pSprite;
static int          s_nSprite;
static int          s_nLeft, s_nTop; /* of the picture, where the sprites' origins are (0, 0) */
static int          s_nWidth, s_nHeight;
static uint8_t     *s_pPixels;       /* used by the texture until it is deleted */
static SGL_Texture *s_pTexture;
static int          s_nGlowSprite = -1; /* the sprite in the texture below */
static uint8_t     *s_pGlowPixels;
static SGL_Texture *s_pGlowTexture;

/* The palette index of a pixel, or -1 where the sprite is transparent */
static int GetIndex(const SPR *pSpr, int u, int v)
{
    int nMask, nShift;
    int nBits, nStride, nBit, nIndex;

    GRP_GetMaskAndShift((unsigned)SPR_COLOR_COUNT(pSpr), &nMask, &nShift);
    nBits = 8 - nShift;
    nStride = (nBits * pSpr->nWidth + 7) & ~7; /* rows are byte aligned */
    nBit = nBits * u;
    nIndex = (pSpr->pPixels[(nBit + nStride * v) >> 3] >> (nShift - (nBit & 7))) & nMask;
    return nIndex == pSpr->nTransparent ? -1 : nIndex;
}

/* Eleven of the sprites are white lines that separate the groups. They all lie at x = 0,
 * which the original keeps out of its window (it draws at nLeft - 3). */
static int IsDrawable(const SPR *pSpr)
{
    return pSpr->nWidth > 1 && pSpr->pPixels != NULL && pSpr->pPalette != NULL && !(pSpr->nFlags & SPR_FLAG_FIG);
}

/* Draws a sprite at (x, y) of a picture with rows of nRowBytes */
static void PutSprite(const SPR *pSpr, uint8_t *pDst, int nRowBytes, int x, int y)
{
    const uint8_t *pPalette = pSpr->pPalette;

    for (int v = 0; v < pSpr->nHeight; v++) {
        uint8_t *p = pDst + (ptrdiff_t)(y + v) * nRowBytes + (ptrdiff_t)x * PIXEL_BYTES;

        for (int u = 0; u < pSpr->nWidth; u++, p += PIXEL_BYTES) {
            const int nIndex = GetIndex(pSpr, u, v);
            uint32_t  nPixel = 0;
            int       r, g, b;

            if (nIndex < 0) {
                continue;
            }
            memcpy(&nPixel, pPalette + (ptrdiff_t)nIndex * GRP_nBPP, (size_t)(GRP_nBPP == 2 ? 2 : 4));
            GRP_procGetRGBFromPixel(nPixel, &r, &g, &b);
            p[0] = (uint8_t)r;
            p[1] = (uint8_t)g;
            p[2] = (uint8_t)b;
            p[3] = 0xff;
        }
    }
}

static void DestroyGlow(void)
{
    if (s_pGlowTexture != NULL) {
        SGL_DeleteTexture(s_pGlowTexture);
        s_pGlowTexture = NULL;
    }
    if (s_pGlowPixels != NULL) {
        MEM_Free(s_pGlowPixels);
        s_pGlowPixels = NULL;
    }
    s_nGlowSprite = -1;
}

void WORLDMAPPICTURE_Destroy(void)
{
    DestroyGlow();
    if (s_pTexture != NULL) {
        SGL_DeleteTexture(s_pTexture);
        s_pTexture = NULL;
    }
    if (s_pPixels != NULL) {
        MEM_Free(s_pPixels);
        s_pPixels = NULL;
    }
    s_pSprite = NULL;
    s_nSprite = 0;
    s_nWidth = 0;
    s_nHeight = 0;
}

int WORLDMAPPICTURE_Create(const SPR *pSprite, int nCount)
{
    int    nRight = 0, nBottom = 0;
    int    bAny = 0;
    size_t nSize;

    WORLDMAPPICTURE_Destroy();
    for (int i = 0; pSprite != NULL && i < nCount; i++) {
        const SPR *p = &pSprite[i];
        const int  x = -p->nOriginX;
        const int  y = -p->nOriginY;

        if (!IsDrawable(p)) {
            continue;
        }
        s_nLeft = !bAny || x < s_nLeft ? x : s_nLeft;
        s_nTop = !bAny || y < s_nTop ? y : s_nTop;
        nRight = !bAny || x + p->nWidth > nRight ? x + p->nWidth : nRight;
        nBottom = !bAny || y + p->nHeight > nBottom ? y + p->nHeight : nBottom;
        bAny = 1;
    }
    if (!bAny) {
        return 0;
    }
    nSize = (size_t)(nRight - s_nLeft) * (size_t)(nBottom - s_nTop) * PIXEL_BYTES;
    s_pPixels = MEM_Malloc(nSize);
    if (s_pPixels == NULL) {
        return 0;
    }
    memset(s_pPixels, 0, nSize);
    s_pSprite = pSprite;
    s_nSprite = nCount;
    s_nWidth = nRight - s_nLeft;
    s_nHeight = nBottom - s_nTop;
    for (int i = 0; i < nCount; i++) {
        if (IsDrawable(&pSprite[i])) {
            PutSprite(&pSprite[i], s_pPixels, s_nWidth * PIXEL_BYTES,
                      -pSprite[i].nOriginX - s_nLeft, -pSprite[i].nOriginY - s_nTop);
        }
    }
    s_pTexture = SGL_CreateTextureFromMem((unsigned)s_nWidth, (unsigned)s_nHeight, s_pPixels);
    return 1;
}

int WORLDMAPPICTURE_GetWidth(void)
{
    return s_nWidth;
}

int WORLDMAPPICTURE_GetHeight(void)
{
    return s_nHeight;
}

const uint8_t *WORLDMAPPICTURE_GetPixels(void)
{
    return s_pPixels;
}

int WORLDMAPPICTURE_GetCenter(int nSprite, int *pnX, int *pnY)
{
    if (nSprite < 0 || nSprite >= s_nSprite) {
        return 0;
    }
    *pnX = (s_pSprite[nSprite].nWidth >> 1) - s_pSprite[nSprite].nOriginX - s_nLeft;
    *pnY = (s_pSprite[nSprite].nHeight >> 1) - s_pSprite[nSprite].nOriginY - s_nTop;
    return 1;
}

int WORLDMAPPICTURE_HasPixel(int nSprite, int x, int y)
{
    const SPR *p;

    if (nSprite < 0 || nSprite >= s_nSprite || !IsDrawable(&s_pSprite[nSprite])) {
        return 0;
    }
    p = &s_pSprite[nSprite];
    x += s_nLeft + p->nOriginX;
    y += s_nTop + p->nOriginY;
    return x >= 0 && x < p->nWidth && y >= 0 && y < p->nHeight && GetIndex(p, x, y) >= 0;
}

/* A whole texture, nScale percent of its size */
static void DrawScaled(SGL_Texture *pTexture, int x, int y, int w, int h, int nMode, int nAlpha,
                       int nScale)
{
    const intptr_t nOldScale = GRPX_Scale;

    GRPX_Scale = nScale;
    GRPX_DrawPartEx(pTexture, x, y, 0, 0, w, h, 0, 0, GRPX_ALIGN_LEFT, nMode, nAlpha);
    GRPX_Scale = nOldScale;
}

void WORLDMAPPICTURE_Draw(int x, int y, int nScale)
{
    if (s_pTexture != NULL) {
        DrawScaled(s_pTexture, x, y, s_nWidth, s_nHeight, 1, 0, nScale);
    }
}

void WORLDMAPPICTURE_DrawGlow(int nSprite, int x, int y, int nScale, int nStrength)
{
    const SPR *pSpr;

    if (nSprite < 0 || nSprite >= s_nSprite || !IsDrawable(&s_pSprite[nSprite])) {
        return;
    }
    pSpr = &s_pSprite[nSprite];
    if (nSprite != s_nGlowSprite) {
        const size_t nSize = (size_t)pSpr->nWidth * pSpr->nHeight * PIXEL_BYTES;

        DestroyGlow();
        s_pGlowPixels = MEM_Malloc(nSize);
        if (s_pGlowPixels == NULL) {
            return;
        }
        memset(s_pGlowPixels, 0, nSize);
        PutSprite(pSpr, s_pGlowPixels, pSpr->nWidth * PIXEL_BYTES, 0, 0);
        s_pGlowTexture = SGL_CreateTextureFromMem(pSpr->nWidth, pSpr->nHeight, s_pGlowPixels);
        s_nGlowSprite = nSprite;
    }
    DrawScaled(s_pGlowTexture, x + (-pSpr->nOriginX - s_nLeft) * nScale / 100,
               y + (-pSpr->nOriginY - s_nTop) * nScale / 100, pSpr->nWidth, pSpr->nHeight, 2,
               100 - nStrength, nScale);
}
