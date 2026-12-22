/* spr_draw.c - SPR_Draw*, FIG_Draw, FRAMELAYER_*: see spr_draw.h.
 *
 * The original repeats the whole pixel loop for each combination of 2- or
 * 4-byte pixels, filter or no filter and rotation. Here the loops share
 * SPR_PlotPixel, and the rotating functions share SPR_DrawTransformed: with
 * a scale of 100 the loops of SPR_DrawEx visit the same source pixels as those
 * of SPR_DrawFlipRotate, and those the same as SPR_DrawRotate for nFlip 0. */
#include "game/draw/spr_draw.h"

#include <stddef.h>
#include <string.h>

#include "game/draw/draw_extern.h"
#include "game/sgl/grp.h"

/* A sprite set up for drawing: unpacking parameters and effective palette. */
typedef struct SPRSOURCE {
    const uint8_t    *pPixels;
    const uint8_t    *pPalette;
    int               nBits;        /* per pixel */
    int               nStride;      /* bits per row, rows are byte aligned */
    int               nMask;
    int               nShift;       /* of the first pixel of a byte */
    int               nTransparent;
    int               bDirect;      /* 16-bit pixels, no filter */
    GRP_COPYPIXEL_FUNC procCopy;
} SPRSOURCE;

static int SPR_OpenSource(SPRSOURCE *pSource, const SPR *pSpr)
{
    int nColors = SPR_COLOR_COUNT(pSpr);

    /* PORT: the original read through a NULL palette when an external one
     * was never assigned. */
    if (pSpr->pPalette == NULL || pSpr->pPixels == NULL)
        return 0;
    GRP_GetMaskAndShift((unsigned)nColors, &pSource->nMask, &pSource->nShift);
    pSource->nBits = 8 - pSource->nShift;
    pSource->nStride = (pSource->nBits * pSpr->nWidth + 7) & ~7;
    pSource->pPixels = pSpr->pPixels;
    pSource->pPalette = (const uint8_t *)pSpr->pPalette;
    pSource->nTransparent = pSpr->nTransparent;
    if (GRP_nColorToneCount != 0) {
        GRP_ApplyColorTone(GRP_pExtraPalette, pSpr->pPalette, nColors);
        pSource->pPalette = GRP_pExtraPalette;
    }
    if (GRP_nFilterCount != 0)
        GRP_MakeFilter();
    pSource->bDirect = GRP_nBPP == 2 && GRP_nFilterCount == 0;
    pSource->procCopy = GRP_GetCopyPixelFunction();
    return 1;
}

static inline void SPR_PlotIndex(const SPRSOURCE *pSource, uint8_t *pDst, int nIndex)
{
    if (nIndex == pSource->nTransparent)
        return;
    if (pSource->bDirect)
        *(uint16_t *)(void *)pDst = ((const uint16_t *)(const void *)pSource->pPalette)[nIndex];
    else
        pSource->procCopy(pDst, pSource->pPalette + (ptrdiff_t)GRP_nBPP * nIndex);
}

/* Draws source pixel (u, v) at pDst. */
static inline void SPR_PlotPixel(const SPRSOURCE *pSource, uint8_t *pDst, int u, int v)
{
    int nBitX = pSource->nBits * u;
    int nByte = pSource->pPixels[(nBitX + pSource->nStride * v) >> 3];

    SPR_PlotIndex(pSource, pDst, (nByte >> (pSource->nShift - (nBitX & 7))) & pSource->nMask);
}

static uint8_t *SPR_GetScreenPtr(int x, int y)
{
    return (uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * y + (ptrdiff_t)GRP_nBPP * x;
}

/* 0x001e2b08 size 1636 */
void SPR_Draw(const SPR *pSpr, int x, int y)
{
    SPR_DrawFlip(pSpr, x, y, 0);
}

/* 0x001e316c size 1912 */
void SPR_DrawFlip(const SPR *pSpr, int x, int y, int nFlip)
{
    SPRSOURCE source;
    uint8_t *pLine;
    int nLeft, nTop, nBX, nBY, nEX, nEY;
    int u0, v0, nStepU, nStepV;
    int i, j;

    if (pSpr == NULL)
        return;

    nLeft = GRP_nDisplayBX + x;
    nLeft -= nFlip & SPR_FLIP_X ? pSpr->nWidth - 1 - pSpr->nOriginX : pSpr->nOriginX;
    nTop = GRP_nDisplayBY + y;
    nTop -= nFlip & SPR_FLIP_Y ? pSpr->nHeight - 1 - pSpr->nOriginY : pSpr->nOriginY;
    nBX = MATH_Max(nLeft, GRP_nClipBX);
    nBY = MATH_Max(nTop, GRP_nClipBY);
    nEX = MATH_Min(nLeft + pSpr->nWidth - 1, GRP_nClipEX);
    nEY = MATH_Min(nTop + pSpr->nHeight - 1, GRP_nClipEY);
    if (nBX > nEX || nBY > nEY || !SPR_OpenSource(&source, pSpr))
        return;

    u0 = nBX - nLeft;
    v0 = nBY - nTop;
    nStepU = 1;
    nStepV = 1;
    if (nFlip & SPR_FLIP_X) {
        u0 = pSpr->nWidth - 1 - u0;
        nStepU = -1;
    }
    if (nFlip & SPR_FLIP_Y) {
        v0 = pSpr->nHeight - 1 - v0;
        nStepV = -1;
    }
    pLine = SPR_GetScreenPtr(nBX, nBY);
    for (j = 0; j <= nEY - nBY; j++) {
        uint8_t *pDst = pLine;

        for (i = 0; i <= nEX - nBX; i++) {
            SPR_PlotPixel(&source, pDst, u0 + i * nStepU, v0 + j * nStepV);
            pDst += GRP_nBPP;
        }
        pLine += GRP_nBPL;
    }
}

/* Screen distance to source distance. */
#define SPR_UNSCALE(n, nScale) ((nScale) == 100 ? (n) : (n) * 100 / (nScale))

/* Draws pSpr mirrored, then scaled by nScale percent, then turned nAngle
 * degrees clockwise about its origin. */
static void SPR_DrawTransformed(const SPR *pSpr, int x, int y, int nFlip, int nAngle, int nScale)
{
    SPRSOURCE source;
    uint8_t *pLine;
    int nWidth = pSpr->nWidth;
    int nHeight = pSpr->nHeight;
    int nOriginX = pSpr->nOriginX;
    int nOriginY = pSpr->nOriginY;
    int nScaledW, nScaledH, nScaledOX, nScaledOY;
    int cx, cy;             /* screen position of the source's (0, 0) */
    int nBX, nBY, nEX, nEY; /* screen area; the end is exclusive */
    int nCos, nSin;
    int px, py;

    if (nFlip & SPR_FLIP_X)
        nOriginX = nWidth - 1 - nOriginX;
    if (nFlip & SPR_FLIP_Y)
        nOriginY = nHeight - 1 - nOriginY;
    x += GRP_nDisplayBX;
    y += GRP_nDisplayBY;
    nScaledW = nWidth * nScale / 100;
    nScaledH = nHeight * nScale / 100;
    nScaledOX = nOriginX * nScale / 100;
    nScaledOY = nOriginY * nScale / 100;

    switch (nAngle) {
    case 0:
        nCos = 100;
        nSin = 0;
        cx = x - nScaledOX;
        cy = y - nScaledOY;
        nBX = cx;
        nBY = cy;
        nEX = cx + nScaledW;
        nEY = cy + nScaledH;
        break;
    case 90:
        nCos = 0;
        nSin = 100;
        cx = x + nScaledOY;
        cy = y - nScaledOX;
        nBX = cx - nScaledH + 1;
        nBY = cy;
        nEX = cx + 1;
        nEY = cy + nScaledW;
        break;
    case 180:
        nCos = -100;
        nSin = 0;
        cx = x + nScaledOX;
        cy = y + nScaledOY;
        nBX = cx - nScaledW + 1;
        nBY = cy - nScaledH + 1;
        nEX = cx + 1;
        nEY = cy + 1;
        break;
    case 270:
        nCos = 0;
        nSin = -100;
        cx = x - nScaledOY;
        cy = y + nScaledOX;
        nBX = cx;
        nBY = cy - nScaledW + 1;
        nEX = cx + nScaledH;
        nEY = cy + 1;
        break;
    default: {
        /* (sic) the bounding box of the four corners also takes in the
         * unrotated position, an absolute coordinate among relative ones: it
         * only makes the area larger than needed. */
        int nX0 = (x - nOriginX) * 100;
        int nY0 = (y - nOriginY) * 100;
        int nWX, nWY, nHX, nHY;

        nCos = MATH_Cos100(nAngle);
        nSin = MATH_Sin100(nAngle);
        nWX = nCos * nScaledW;
        nWY = nSin * nScaledW;
        nHX = -(nSin * nScaledH);
        nHY = nCos * nScaledH;
        cx = x - (nCos * nOriginX - nSin * nOriginY) / 100 * nScale / 100;
        cy = y - (nCos * nOriginY + nSin * nOriginX) / 100 * nScale / 100;
        nBX = cx + MATH_Min(0, MATH_Min(nX0, MATH_Min(nHX, MATH_Min(nWX + nHX, nWX)))) / 100;
        nBY = cy + MATH_Min(0, MATH_Min(nY0, MATH_Min(nHY, MATH_Min(nWY + nHY, nWY)))) / 100;
        nEX = cx + MATH_Max(nX0, MATH_Max(nHX, MATH_Max(nWX + nHX, nWX))) / 100;
        nEY = cy + MATH_Max(nY0, MATH_Max(nHY, MATH_Max(nWY + nHY, nWY))) / 100;
        break;
    }
    }

    nBX = MATH_Max(nBX, GRP_nClipBX);
    nBY = MATH_Max(nBY, GRP_nClipBY);
    nEX = MATH_Min(nEX, GRP_nClipEX + 1);
    nEY = MATH_Min(nEY, GRP_nClipEY + 1);
    if (nBX >= nEX || nBY >= nEY || !SPR_OpenSource(&source, pSpr))
        return;

    pLine = SPR_GetScreenPtr(nBX, nBY);
    for (py = nBY; py < nEY; py++) {
        /* source position of the pixel, times 100 */
        int nU = nCos * (nBX - cx) + nSin * (py - cy);
        int nV = nCos * (py - cy) - nSin * (nBX - cx);
        uint8_t *pDst = pLine;

        for (px = nBX; px < nEX; px++) {
            int u = SPR_UNSCALE(nU / 100, nScale);
            int v = SPR_UNSCALE(nV / 100, nScale);

            if (nFlip & SPR_FLIP_X)
                u = nWidth - 1 - u;
            if (nFlip & SPR_FLIP_Y)
                v = nHeight - 1 - v;
            if (u >= 0 && u < nWidth && v >= 0 && v < nHeight)
                SPR_PlotPixel(&source, pDst, u, v);
            pDst += GRP_nBPP;
            nU += nCos;
            nV -= nSin;
        }
        pLine += GRP_nBPL;
    }
}

/* 0x001e38e4 size 6724 */
void SPR_DrawRotate(const SPR *pSpr, int x, int y, int nAngle)
{
    if (pSpr != NULL)
        SPR_DrawTransformed(pSpr, x, y, 0, nAngle, 100);
}

/* 0x001e5328 size 6884 */
void SPR_DrawFlipRotate(const SPR *pSpr, int x, int y, int nFlip, int nAngle)
{
    if (pSpr != NULL)
        SPR_DrawTransformed(pSpr, x, y, nFlip, nAngle, 100);
}

/* 0x001e6e0c size 1804
 * QUIRK: a column advances by whole bytes, so only sprites of more than 16
 * colours scale properly; packed ones draw all pixels of each byte. Nothing
 * in the game calls this. */
void SPR_DrawScale(const SPR *pSpr, int x, int y, int nScale)
{
    SPRSOURCE source;
    const uint8_t *pEnd;
    uint8_t *pLine;
    int nRatio = (nScale << 8) / 100; /* 8.8 fixed point */
    int nBX, nBY, nEX, nEY;
    int u0 = 0;
    int v0 = 0;
    int i, j;

    if (pSpr == NULL || nRatio == 0) /* PORT: a zero ratio only skips the draw */
        return;
    nBX = GRP_nDisplayBX + x - (nRatio * pSpr->nOriginX >> 8);
    nBY = GRP_nDisplayBY + y - (nRatio * pSpr->nOriginY >> 8);
    nEX = MATH_Min(nBX + (nRatio * pSpr->nWidth >> 8) - 1, GRP_nClipEX);
    nEY = MATH_Min(nBY + (nRatio * pSpr->nHeight >> 8) - 1, GRP_nClipEY);
    if (nBX < GRP_nClipBX) {
        u0 = ((GRP_nClipBX - nBX) << 8) / nRatio;
        nBX = GRP_nClipBX;
    }
    if (nBY < GRP_nClipBY) {
        v0 = ((GRP_nClipBY - nBY) << 8) / nRatio;
        nBY = GRP_nClipBY;
    }
    if (nBX > nEX || nBY > nEY || !SPR_OpenSource(&source, pSpr))
        return;

    pEnd = source.pPixels + (source.nStride >> 3) * pSpr->nHeight;
    pLine = SPR_GetScreenPtr(nBX, nBY);
    for (j = 0; j <= nEY - nBY; j++) {
        int nBitX = source.nBits * u0;
        const uint8_t *pRow =
            source.pPixels + ((nBitX + source.nStride * (v0 + (j << 8) / nRatio)) >> 3);
        const uint8_t *pSrc = pRow;
        int nShift = source.nShift - (nBitX & 7);
        uint8_t *pDst = pLine;

        for (i = 0; i <= nEX - nBX; i++) {
            if (pSrc >= pEnd) /* PORT: the original read past the sprite here */
                break;
            SPR_PlotIndex(&source, pDst, (*pSrc >> nShift) & source.nMask);
            nShift -= source.nBits;
            if (nShift < 0) {
                pSrc = pRow + ((i + 1) << 8) / nRatio;
                nShift = source.nShift;
            }
            pDst += GRP_nBPP;
        }
        pLine += GRP_nBPL;
    }
}

/* 0x001e7518 size 9280 */
void SPR_DrawEx(const SPR *pSpr, int x, int y, int nFlip, int nAngle, int nScale)
{
    if (pSpr != NULL && nScale != 0)
        SPR_DrawTransformed(pSpr, x, y, nFlip, nAngle, nScale);
}

/* 0x001e9958 size 188
 * Tiles a rectangle with pSpr. Leaves the clip reset to the display area. */
void SPR_DrawPattern(const SPR *pSpr, int x, int y, int nWidth, int nHeight)
{
    int px, py;

    if (pSpr == NULL)
        return;
    GRP_SetClip(x, y, x + nWidth - 1, y + nHeight - 1);
    for (py = y; py < y + nHeight; py += pSpr->nHeight)
        for (px = x; px < x + nWidth; px += pSpr->nWidth)
            SPR_Draw(pSpr, px, py);
    GRP_ResetClip();
}

/* 0x001e9afc size 260 */
void FIG_Draw(const SPR *pSpr, int x, int y)
{
    const FIGDATA *pFig;

    if (pSpr == NULL)
        return;
    pFig = (const FIGDATA *)(const void *)pSpr->pPixels;
    x -= pSpr->nOriginX;
    y -= pSpr->nOriginY;
    if (pFig->nType == FIG_TYPE_RECT) {
        GRP_nColor = pFig->nColor1;
        if (pFig->nColor1 == pFig->nColor2) {
            GRP_FillRect(x, y, pSpr->nWidth, pSpr->nHeight);
            return;
        }
        GRP_DrawRect(x, y, pSpr->nWidth, pSpr->nHeight);
        if (pSpr->nWidth < 3 || pSpr->nHeight < 3)
            return;
        GRP_nColor = pFig->nColor2;
        GRP_FillRect(x + 1, y + 1, pSpr->nWidth - 2, pSpr->nHeight - 2);
    } else if (pFig->nType == FIG_TYPE_LINE) {
        GRP_nColor = pFig->nColor1;
        GRP_DrawLine(x, y, x + pSpr->nWidth, y + pSpr->nHeight);
    }
}

/* 0x001e19f8 size 136
 * Ignores the scale and draws no FIG sprites. */
void FRAMELAYER_Draw(const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y)
{
    int nFlip = 0;

    if (pLayer == NULL || pSpr == NULL)
        return;
    if (pLayer->nFlags & SNAFRAMELAYER_FLIP_X)
        nFlip |= SPR_FLIP_X;
    if (pLayer->nFlags & SNAFRAMELAYER_FLIP_Y)
        nFlip |= SPR_FLIP_Y;
    x += pLayer->nX;
    y += pLayer->nY;
    if (pLayer->nRotate != 0) {
        if (nFlip != 0)
            SPR_DrawFlipRotate(pSpr, x, y, nFlip, pLayer->nRotate);
        else
            SPR_DrawRotate(pSpr, x, y, pLayer->nRotate);
    } else if (nFlip != 0) {
        SPR_DrawFlip(pSpr, x, y, nFlip);
    } else {
        SPR_Draw(pSpr, x, y);
    }
}

/* 0x001e1a80 size 252
 * bMirror draws the layer as part of a horizontally mirrored frame. */
void FRAMELAYER_DrawEx(const SNAFRAMELAYER *pLayer, const SPR *pSpr, int x, int y, int bMirror)
{
    int nFlip = 0;
    int nAngle;

    if (pLayer == NULL || pSpr == NULL)
        return;
    bMirror = (uint8_t)bMirror != 0;
    x += bMirror ? -pLayer->nX : pLayer->nX;
    y += pLayer->nY;
    if (pSpr->nFlags & SPR_FLAG_FIG) {
        FIG_Draw(pSpr, x, y);
        return;
    }

    nAngle = pLayer->nRotate;
    if (bMirror && nAngle != 0)
        nAngle = 360 - nAngle;
    if (((pLayer->nFlags & SNAFRAMELAYER_FLIP_X) != 0) != bMirror)
        nFlip |= SPR_FLIP_X;
    if (pLayer->nFlags & SNAFRAMELAYER_FLIP_Y)
        nFlip |= SPR_FLIP_Y;

    if (pLayer->nScale != 100 && pLayer->nScale != 0)
        SPR_DrawEx(pSpr, x, y, nFlip, nAngle, pLayer->nScale);
    else if (nAngle != 0 && nFlip != 0)
        SPR_DrawFlipRotate(pSpr, x, y, nFlip, nAngle);
    else if (nAngle != 0)
        SPR_DrawRotate(pSpr, x, y, nAngle);
    else if (nFlip != 0)
        SPR_DrawFlip(pSpr, x, y, nFlip);
    else
        SPR_Draw(pSpr, x, y);
}
