/* spr.c - SPR_* (non-drawing part), FIG_Create, SNAPAL_*, SNAFRAME_*,
 * SNAANI_*, MANI_*, COSTUME_*, COSTUMEPARTS_*. */
#include "game/core/spr.h"

#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/mem.h"

#define SPR_HEADER_SIZE 10 /* version-2 sprite header, docs/formats.md 3.2 */

/* Reads palette entry nIndex (GRP_nBPP bytes) as an int, like the original's
 * memcpy into a zeroed local. */
static int SPR_ReadColor(const void *pPalette, int nIndex)
{
    int nColor = 0;
    memcpy(&nColor, (const uint8_t *)pPalette + (intptr_t)GRP_nBPP * nIndex, (size_t)GRP_nBPP);
    return nColor;
}

/* 0x001e25dc size 32 */
void SPR_Initialize(SPR *pSpr)
{
    if (pSpr == NULL)
        return;
    pSpr->nColors = 0;
    pSpr->nWidth = 0;
    pSpr->nHeight = 0;
    pSpr->nOriginX = 0;
    pSpr->nOriginY = 0;
    pSpr->pBasePalette = NULL;
    pSpr->pPixels = NULL;
    pSpr->pPalette = NULL;
    pSpr->bOwnPalette = 1;
}

/* 0x001e25fc size 196 */
int SPR_FindTransparentIndex(const void *pPalette, int nColors)
{
    int i;

    if (pPalette == NULL)
        return 0;
    for (i = 0; i < nColors; i++)
        if (SPR_ReadColor(pPalette, i) == COLOR_nValue[COLOR_KEY])
            return i;
    return -1;
}

/* 0x001e26c0 size 36 */
void SPR_AssignPalette(SPR *pSpr, const SNAPAL *pPal)
{
    if (pSpr == NULL || pPal == NULL)
        return;
    pSpr->nColors = (uint8_t)pPal->nColors;
    pSpr->pPalette = pPal->pColors;
    pSpr->pBasePalette = pPal->pColors;
    pSpr->nTransparent = pPal->nTransparent;
}

/* 0x001e26e4 size 620 */
int SPR_Create(SPR *pSpr, const uint8_t *pData, int nSize)
{
    const uint8_t *p = pData;
    uint8_t *pBuffer;
    int nPixelSize;

    if (pSpr == NULL || pData == NULL)
        return 0;
    if (pData[0] & SPR_FLAG_FIG)
        return FIG_Create(pSpr, pData);

    pSpr->bOwnPalette = 1;
    pSpr->nFlags = MEM_ReadUint8_S(&p);
    pSpr->nWidth = MEM_ReadUint16_S(&p);
    pSpr->nHeight = MEM_ReadUint16_S(&p);
    pSpr->nOriginX = MEM_ReadInt16_S(&p);
    pSpr->nOriginY = MEM_ReadInt16_S(&p);
    pSpr->nColors = MEM_ReadUint8_S(&p);
    pSpr->nTransparent = SPR_NO_TRANSPARENT;

    if (!(pSpr->nFlags & SPR_FLAG_PALETTED)) {
        /* direct colour: the rest of the entry is RGB565, converted whole */
        pBuffer = (uint8_t *)MEM_Malloc((size_t)GRP_nBPP * (size_t)(nSize >> 1));
        if (pBuffer == NULL)
            goto fail;
        GRP_procConvertPalette(pBuffer, p, nSize >> 1);
        pSpr->pPixels = pBuffer;
        return 1;
    }

    pSpr->nColors++; /* stored as count-1; 0xff wraps to 0 = 256 */
    if (!(pSpr->nFlags & SPR_FLAG_EXT_PALETTE)) {
        pBuffer = (uint8_t *)MEM_Malloc((size_t)GRP_nBPP * SPR_COLOR_COUNT(pSpr));
        if (pBuffer == NULL)
            goto fail;
        GRP_procConvertPalette(pBuffer, p, SPR_COLOR_COUNT(pSpr));
        pSpr->pPalette = pBuffer;
        pSpr->pBasePalette = pBuffer;
        MEM_Skip_S(&p, SPR_COLOR_COUNT(pSpr) * 2);
        if (pSpr->nFlags & SPR_FLAG_TRANSPARENT)
            pSpr->nTransparent =
                (uint8_t)SPR_FindTransparentIndex(pSpr->pPalette, SPR_COLOR_COUNT(pSpr));
    } else {
        if (pSpr->nFlags & SPR_FLAG_TRANSPARENT)
            pSpr->nTransparent = 0;
        pSpr->bOwnPalette = 0;
    }
    nPixelSize = nSize - (int)(p - pData);
    pBuffer = (uint8_t *)MEM_Malloc((size_t)nPixelSize);
    if (pBuffer == NULL)
        goto fail;
    MEM_Read_S(pBuffer, &p, nPixelSize);
    pSpr->pPixels = pBuffer;
    return 1;

fail:
    SPR_Destroy(pSpr);
    return 0;
}

/* 0x001e2a94 size 88 */
void SPR_Destroy(SPR *pSpr)
{
    if (pSpr == NULL)
        return;
    if (pSpr->bOwnPalette && pSpr->pPalette != NULL)
        MEM_Free(pSpr->pPalette);
    if (pSpr->pPixels != NULL)
        MEM_Free(pSpr->pPixels);
    SPR_Initialize(pSpr);
}

/* 0x001e2aec size 12 */
void SPR_SetPalette(SPR *pSpr, void *pPalette)
{
    if (pSpr != NULL)
        pSpr->pPalette = pPalette;
}

/* 0x001e2af8 size 16 */
void SPR_ResetPalette(SPR *pSpr)
{
    if (pSpr != NULL)
        pSpr->pPalette = pSpr->pBasePalette;
}

/* 0x001e9a14 size 232
 * Returns the colour at (x, y), or the palette index when there is no
 * palette. Rows are byte aligned, pixels packed MSB first. */
int SPR_GetPixel(const SPR *pSpr, int x, int y)
{
    int nMask;
    int nShift;
    int nBits;
    int nBitX;
    int nStride;
    int nIndex;

    GRP_GetMaskAndShift(SPR_COLOR_COUNT(pSpr), &nMask, &nShift);
    nBits = 8 - nShift;
    nBitX = nBits * x;
    nStride = (nBits * pSpr->nWidth + 7) & ~7;
    nIndex = (pSpr->pPixels[(nBitX + nStride * y) >> 3] >> (nShift - (nBitX & 7))) & nMask;
    if (pSpr->pPalette == NULL)
        return nIndex;
    return SPR_ReadColor(pSpr->pPalette, nIndex);
}

/* 0x001e9c00 size 244
 * Index of nColor in the palette. The second empty (0) entry found is taken
 * for the colour when it is not there yet; -1 when the palette is full. */
int SPR_GetPaletteIndex(SPR *pSpr, int nColor)
{
    int bSeenEmpty = 0;
    int nColors = SPR_COLOR_COUNT(pSpr);
    int i;

    for (i = 0; i < nColors; i++) {
        int nEntry = SPR_ReadColor(pSpr->pPalette, i);
        if (nEntry == nColor)
            return i;
        if (nEntry == 0) {
            if (bSeenEmpty) {
                memcpy((uint8_t *)pSpr->pPalette + (intptr_t)GRP_nBPP * i, &nColor,
                       (size_t)GRP_nBPP);
                return i;
            }
            bSeenEmpty = 1;
        }
    }
    return -1;
}

/* 0x001e9cf4 size 280
 * A blank 8-bit sprite to draw into with SPR_SetPixel/SPR_FillRect. */
int SPR_CreateFromMemory(SPR *pSpr, int nWidth, int nHeight)
{
    size_t nPaletteSize = (size_t)GRP_nBPP * 256;
    uint8_t *pPalette;
    uint8_t *pPixels;
    int nKey;

    pPalette = (uint8_t *)MEM_Malloc(nPaletteSize);
    if (pPalette == NULL)
        return 0;
    memset(pPalette, 0, nPaletteSize);
    pPixels = (uint8_t *)MEM_Malloc((size_t)(nHeight * nWidth));
    if (pPixels == NULL) {
        MEM_Free(pPalette);
        return 0;
    }
    memset(pPixels, 0, (size_t)(nHeight * nWidth));
    pSpr->nWidth = (uint16_t)nWidth;
    pSpr->nHeight = (uint16_t)nHeight;
    pSpr->nOriginX = 0;
    pSpr->nOriginY = 0;
    pSpr->nFlags = SPR_FLAG_TRANSPARENT | SPR_FLAG_PALETTED;
    pSpr->nColors = 0xff;
    pSpr->nTransparent = 0;
    pSpr->bOwnPalette = 1;
    pSpr->pPalette = pPalette;
    pSpr->pBasePalette = pPalette;
    pSpr->pPixels = pPixels;
    nKey = GRP_procGetPixelFromRGB(0x20, 0x90, 0x20); /* the colour key, slot 0 */
    memcpy(pPalette, &nKey, (size_t)GRP_nBPP);
    return 1;
}

/* 0x001e9e0c size 316 */
void SPR_SetPixel(SPR *pSpr, int x, int y, int nColor)
{
    int nIndex;

    if (x < 0 || y < 0 || x >= pSpr->nWidth || y >= pSpr->nHeight)
        return;
    nIndex = SPR_GetPaletteIndex(pSpr, nColor);
    if (nIndex >= 0)
        pSpr->pPixels[pSpr->nWidth * y + x] = (uint8_t)nIndex;
}

/* 0x001e9f48 size 388 */
void SPR_FillRect(SPR *pSpr, int x, int y, int nWidth, int nHeight, int nColor)
{
    int nRight = x + nWidth;
    int nBottom = y + nHeight;
    int nIndex;
    int i;
    int j;

    if (nRight > pSpr->nWidth)
        nRight = pSpr->nWidth;
    if (nBottom > pSpr->nHeight)
        nBottom = pSpr->nHeight;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    nIndex = SPR_GetPaletteIndex(pSpr, nColor);
    if (nIndex < 0)
        return;
    for (j = y; j < nBottom; j++)
        for (i = x; i < nRight; i++)
            pSpr->pPixels[pSpr->nWidth * j + i] = (uint8_t)nIndex;
}

/* 0x001e2950 size 324 */
int FIG_Create(SPR *pSpr, const uint8_t *pData)
{
    const uint8_t *p = pData;
    FIGDATA *pFig;
    uint8_t b, g, r;

    if (pSpr == NULL || pData == NULL)
        return 0;
    pFig = (FIGDATA *)MEM_Malloc(sizeof(FIGDATA));
    if (pFig == NULL)
        return 0;
    pSpr->nFlags = MEM_ReadUint8_S(&p);
    pFig->nType = MEM_ReadUint8_S(&p);
    pSpr->nWidth = MEM_ReadUint16_S(&p);
    pSpr->nHeight = MEM_ReadUint16_S(&p);
    pSpr->nOriginX = MEM_ReadInt16_S(&p);
    pSpr->nOriginY = MEM_ReadInt16_S(&p);
    MEM_ReadInt8_S(&p); /* unused */
    b = MEM_ReadUint8_S(&p);
    g = MEM_ReadUint8_S(&p);
    r = MEM_ReadUint8_S(&p);
    pFig->nColor1 = (uint16_t)GRP_procGetPixelFromRGB(r, g, b);
    b = MEM_ReadUint8_S(&p);
    g = MEM_ReadUint8_S(&p);
    r = MEM_ReadUint8_S(&p);
    pFig->nColor2 = (uint16_t)GRP_procGetPixelFromRGB(r, g, b);
    pSpr->pPixels = (uint8_t *)pFig;
    return 1;
}

/* 0x001e2090 size 4 */
void SNAPAL_Initialize(SNAPAL *pPal)
{
    (void)pPal;
}

/* 0x001e2094 size 136 */
int SNAPAL_Create(SNAPAL *pPal, const uint8_t *pData)
{
    uint8_t nLast = MEM_ReadUint8(pData);
    int nColors;
    void *pColors;

    if (nLast == 0)
        return 0;
    nColors = nLast + 1;
    pColors = MEM_Malloc((size_t)GRP_nBPP * (size_t)nColors);
    if (pColors == NULL)
        return 0;
    GRP_procConvertPalette(pColors, pData + 1, nColors);
    pPal->nColors = (uint16_t)nColors;
    pPal->pColors = pColors;
    return 1;
}

/* 0x001e211c size 16 */
void SNAPAL_Destroy(SNAPAL *pPal)
{
    /* the pool node is cleared by its next owner, not here */
    if (pPal->pColors != NULL)
        MEM_Free(pPal->pColors);
}

/* 0x001e1b7c size 20 */
SNAFRAMELAYER *SNAFRAME_GetLayer(const SNAFRAME *pFrame, int nLayer)
{
    return &pFrame->pLayers[nLayer];
}

/* 0x001e1b90 size 292 */
int SNAFRAME_Create(SNAFRAME *pFrame, const uint8_t *pData)
{
    const uint8_t *p = pData;
    uint8_t nLayers = MEM_ReadUint8_S(&p);
    int i;

    pFrame->pLayers = (SNAFRAMELAYER *)MEM_Malloc(nLayers * sizeof(SNAFRAMELAYER));
    if (pFrame->pLayers == NULL)
        return 0;
    pFrame->nLayers = nLayers;
    for (i = 0; i < pFrame->nLayers; i++) {
        SNAFRAMELAYER *pLayer = &pFrame->pLayers[i];
        pLayer->nFlags = MEM_ReadUint8_S(&p);
        pLayer->nRotate = (uint16_t)(MEM_ReadUint8_S(&p) * 10);
        pLayer->nScale = (uint8_t)(MEM_ReadUint8_S(&p) * 10);
        pLayer->nAlpha = MEM_ReadUint8_S(&p);
        pLayer->nSpriteID = MEM_ReadUint16_S(&p);
        pLayer->nX = MEM_ReadInt16_S(&p);
        pLayer->nY = MEM_ReadInt16_S(&p);
        pLayer->nFilter = MEM_ReadUint8_S(&p);
    }
    return 1;
}

/* 0x001e1cb4 size 52 */
void SNAFRAME_Destroy(SNAFRAME *pFrame)
{
    if (pFrame == NULL)
        return;
    if (pFrame->pLayers != NULL) {
        MEM_Free(pFrame->pLayers);
        pFrame->pLayers = NULL;
    }
    pFrame->nLayers = 0;
}

/* 0x001e1340 size 52 */
SNAANIFRAME *SNAANI_GetAniFrame(const SNAANI *pAni, int nFrame)
{
    if (pAni == NULL || nFrame < 0 || pAni->pFrames == NULL || nFrame >= pAni->nFrames)
        return NULL;
    return &pAni->pFrames[nFrame];
}

/* 0x001e1374 size 240 */
int SNAANI_Create(SNAANI *pAni, const uint8_t *pData)
{
    const uint8_t *p = pData;
    uint8_t nFrames = MEM_ReadUint8_S(&p);
    int i;

    pAni->pFrames = (SNAANIFRAME *)MEM_Malloc(nFrames * sizeof(SNAANIFRAME));
    if (pAni->pFrames == NULL)
        return 0;
    pAni->nFrames = nFrames;
    for (i = 0; i < pAni->nFrames; i++) {
        SNAANIFRAME *pFrame = &pAni->pFrames[i];
        pFrame->nFlags = MEM_ReadUint8_S(&p);
        pFrame->nAlpha = MEM_ReadUint8_S(&p);
        pFrame->nFrameID = MEM_ReadUint16_S(&p);
        pFrame->nX = MEM_ReadInt16_S(&p);
        pFrame->nY = MEM_ReadInt16_S(&p);
    }
    return 1;
}

/* 0x001e1464 size 52 */
void SNAANI_Destroy(SNAANI *pAni)
{
    if (pAni == NULL)
        return;
    if (pAni->pFrames != NULL) {
        MEM_Free(pAni->pFrames);
        pAni->pFrames = NULL;
    }
    pAni->nFrames = 0;
}

/* 0x001e1498 size 56 */
MANILAYER *MANISCENE_GetLayer(const MANISCENE *pScene, int nLayer)
{
    if (pScene == NULL || nLayer < 0 || pScene->pLayers == NULL || nLayer >= pScene->nLayers)
        return NULL;
    return &pScene->pLayers[nLayer];
}

/* 0x001e14d0 size 52 */
MANISCENE *MANI_GetScene(const MANI *pMani, int nScene)
{
    if (pMani == NULL || nScene < 0 || pMani->pScenes == NULL || nScene >= pMani->nScenes)
        return NULL;
    return &pMani->pScenes[nScene];
}

/* 0x001e1504 size 364 */
int MANI_Create(MANI *pMani, const uint8_t *pData)
{
    const uint8_t *p = pData;
    uint8_t nScenes = MEM_ReadUint8_S(&p);
    int i;
    int j;

    pMani->pScenes = (MANISCENE *)MEM_Malloc(nScenes * sizeof(MANISCENE));
    if (pMani->pScenes == NULL)
        return 0;
    pMani->nScenes = nScenes;
    for (i = 0; i < pMani->nScenes; i++) {
        MANISCENE *pScene = &pMani->pScenes[i];
        uint8_t nLayers = MEM_ReadUint8_S(&p);

        pScene->pLayers = (MANILAYER *)MEM_Malloc(nLayers * sizeof(MANILAYER));
        if (pScene->pLayers == NULL)
            return 0; /* the scenes read so far leak, as in the original */
        pScene->nLayers = nLayers;
        for (j = 0; j < pScene->nLayers; j++) {
            MANILAYER *pLayer = &pScene->pLayers[j];
            pLayer->nA = MEM_ReadUint8_S(&p);
            pLayer->nB = MEM_ReadUint16_S(&p);
            pLayer->nAlpha = MEM_ReadUint8_S(&p);
            pLayer->nD = MEM_ReadUint8_S(&p);
            pLayer->nID = MEM_ReadUint16_S(&p);
            pLayer->nX = MEM_ReadInt16_S(&p);
            pLayer->nY = MEM_ReadInt16_S(&p);
        }
    }
    return 1;
}

/* 0x001e1670 size 136 */
void MANI_Destroy(MANI *pMani)
{
    int i;

    if (pMani == NULL)
        return;
    if (pMani->pScenes != NULL) {
        for (i = 0; i < pMani->nScenes; i++) {
            MANISCENE *pScene = &pMani->pScenes[i];
            if (pScene->pLayers != NULL) {
                MEM_Free(pScene->pLayers);
                pScene->pLayers = NULL;
            }
            pScene->nLayers = 0;
        }
        MEM_Free(pMani->pScenes);
        pMani->pScenes = NULL;
    }
    pMani->nScenes = 0;
}

/* 0x001e16f8 size 168 */
int COSTUMEPARTS_Create(COSTUMEPARTS *pParts, const uint8_t **ppData)
{
    uint8_t nSprites;
    int i;

    if (pParts == NULL || ppData == NULL)
        return 0;
    nSprites = MEM_ReadUint8_S(ppData);
    if (nSprites == 0) {
        pParts->pSpriteIDs = NULL;
        pParts->nSprites = 0;
        return 1;
    }
    pParts->pSpriteIDs = (uint16_t *)MEM_Malloc(nSprites * sizeof(uint16_t));
    if (pParts->pSpriteIDs == NULL)
        return 0;
    pParts->nSprites = nSprites;
    for (i = 0; i < nSprites; i++)
        pParts->pSpriteIDs[i] = MEM_ReadUint16_S(ppData);
    return 1;
}

/* 0x001e17a0 size 52 */
void COSTUMEPARTS_Destroy(COSTUMEPARTS *pParts)
{
    if (pParts == NULL)
        return;
    if (pParts->pSpriteIDs != NULL) {
        MEM_Free(pParts->pSpriteIDs);
        pParts->pSpriteIDs = NULL;
    }
    pParts->nSprites = 0;
}

/* 0x001e17d4 size 12 */
uint16_t COSTUMEPARTS_GetSpriteID(const COSTUMEPARTS *pParts, int nIndex)
{
    return pParts->pSpriteIDs[nIndex];
}

/* 0x001e17e0 size 384 */
int COSTUME_Create(COSTUME *pCostume, const uint8_t *pData)
{
    const uint8_t *p = pData;
    uint8_t nParts;
    int i;

    if (pCostume == NULL || pData == NULL)
        return 0;
    nParts = MEM_ReadUint8_S(&p);
    pCostume->pParts = (COSTUMEPARTS *)MEM_Malloc(nParts * sizeof(COSTUMEPARTS));
    if (pCostume->pParts == NULL)
        return 0;
    pCostume->nParts = nParts;
    for (i = 0; i < nParts; i++) {
        if (!COSTUMEPARTS_Create(&pCostume->pParts[i], &p)) {
            /* PORT: the original freed all nParts entries, including the
             * uninitialised ones after i; only free the parts read. */
            pCostume->nParts = (uint8_t)i;
            COSTUME_Destroy(pCostume);
            return 0;
        }
    }
    return 1;
}

/* 0x001e1960 size 12 */
COSTUMEPARTS *COSTUME_GetParts(const COSTUME *pCostume, int nPart)
{
    return &pCostume->pParts[nPart];
}

/* 0x001e196c size 140 */
void COSTUME_Destroy(COSTUME *pCostume)
{
    int i;

    if (pCostume == NULL)
        return;
    if (pCostume->pParts != NULL) {
        for (i = 0; i < pCostume->nParts; i++)
            COSTUMEPARTS_Destroy(&pCostume->pParts[i]);
        MEM_Free(pCostume->pParts);
        pCostume->pParts = NULL;
    }
    pCostume->nParts = 0;
}
