/* mapfeature.c - trees, houses and the like on a map, see mapfeature.h. */
#include "game/draw/mapfeature.h"

#include <stddef.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/mappalette.h"
#include "game/sgl/grp.h"

SPR            *MAPFEATURESYSTEM_pSprite;                        /* 0x2ff510 */
MAPFEATURE     *MAPFEATURESYSTEM_pPool;                          /* 0x2ff518 */
uint16_t        MAPFEATURESYSTEM_nPoolSize;                      /* 0x2ff520 */
uint16_t        MAPFEATURESYSTEM_nFeatureSize;                   /* 0x2ff522 */
MAPFEATURELAYER MAPFEATURESYSTEM_pLayer[MAPFEATURE_LAYER_COUNT]; /* 0x2ff524 */
uint16_t        MAPFEATURESYSTEM_pFeatureID[256];                /* 0x2ff53c */

/* MAPFEATUREINFOBASE_Record.nFilter bits */
#define MAPFEATURE_FILTER_MULTIPLY   0x01
#define MAPFEATURE_FILTER_SCREEN     0x02
#define MAPFEATURE_FILTER_COLORDODGE 0x04
#define MAPFEATURE_FILTER_ADD        0x08

/* 0x001c7114 size 104
 * QUIRK: a feature with an alpha (nFilterParam) but no filter bit would keep
 * its alpha applied; no v1.4.2 record is like that. */
void MAPFEATURE_RemoveFilter(const MAPFEATURE *pFeature, int nFilters)
{
    if (nFilters > 0 && MAPFEATUREINFOBASE_GET(pFeature->nID)->nFilter != 0)
        GRP_RemoveFilterEx(nFilters);
}

/* 0x001c717c size 204
 * Returns the number of filters added, for MAPFEATURE_RemoveFilter. */
int MAPFEATURE_ApplyFIlter(const MAPFEATURE *pFeature)
{
    const MAPFEATUREINFOBASE_Record *pInfo = MAPFEATUREINFOBASE_GET(pFeature->nID);
    int nFilters = 0;

    if (pInfo->nFilter & MAPFEATURE_FILTER_MULTIPLY) {
        GRP_AddFilter(GRP_FILTER_MULTIPLY);
        nFilters++;
    }
    if (pInfo->nFilter & MAPFEATURE_FILTER_SCREEN) {
        GRP_AddFilter(GRP_FILTER_SCREEN);
        nFilters++;
    }
    if (pInfo->nFilter & MAPFEATURE_FILTER_COLORDODGE) {
        GRP_AddFilter(GRP_FILTER_COLORDODGE);
        nFilters++;
    }
    if (pInfo->nFilter & MAPFEATURE_FILTER_ADD) {
        GRP_AddFilter(GRP_FILTER_ADD);
        nFilters++;
    }
    if (pInfo->nFilterParam != 0) {
        GRP_AddAlpha(pInfo->nFilterParam);
        nFilters++;
    }
    return nFilters;
}

/* 0x001c7248 size 32 */
SPR *MAPFEATURE_GetSprite(const MAPFEATURE *pFeature)
{
    return &MAPFEATURESYSTEM_pSprite[pFeature->nSprite];
}

/* 0x001c7268 size 144
 * aRect: left, top, right, bottom of the feature's area if it stood at x, y */
void MAPFEATURE_GetAreaRect(const MAPFEATURE *pFeature, int16_t x, int16_t y, int16_t aRect[4])
{
    const MAPFEATUREINFOBASE_Record *pInfo = MAPFEATUREINFOBASE_GET(pFeature->nID);

    aRect[0] = (int16_t)(x - pInfo->nArea[0]);
    aRect[2] = (int16_t)(x + pInfo->nArea[1]);
    aRect[1] = (int16_t)(y - pInfo->nArea[2]);
    aRect[3] = (int16_t)(y + pInfo->nArea[3]);
}

/* 0x001c72f8 size 16 */
void MAPFEATURELAYER_Initialize(MAPFEATURELAYER *pLayer)
{
    if (pLayer != NULL) {
        pLayer->nFirst = 0;
        pLayer->nAdded = 0;
        pLayer->nCount = 0;
    }
}

/* 0x001c7308 size 84 */
int MAPFEATURESYSTEM_Create(int nCount)
{
    MAPFEATURESYSTEM_pPool = (MAPFEATURE *)MEM_Malloc((size_t)nCount * sizeof(MAPFEATURE));
    if (MAPFEATURESYSTEM_pPool == NULL)
        return 0;
    MAPFEATURESYSTEM_nFeatureSize = 0;
    MAPFEATURESYSTEM_nPoolSize = (uint16_t)nCount;
    return 1;
}

/* 0x001c735c size 152 */
void MAPFEATURESYSTEM_Destroy(void)
{
    MAPFEATURESYSTEM_Unload();
    if (MAPFEATURESYSTEM_pPool != NULL) {
        MEM_Free(MAPFEATURESYSTEM_pPool);
        MAPFEATURESYSTEM_pPool = NULL;
    }
    MAPFEATURESYSTEM_nPoolSize = 0;
}

/* 0x001c73f4 size 80
 * The layers share the pool, one after the other. */
int MAPFEATURESYSTEM_AddLayer(int nLayer, int nCount)
{
    MAPFEATURELAYER *pLayer;

    if ((unsigned)nLayer >= MAPFEATURE_LAYER_COUNT)
        return 0;
    pLayer = &MAPFEATURESYSTEM_pLayer[nLayer];
    pLayer->nFirst = nLayer == 0 ? 0 : (uint16_t)(pLayer[-1].nFirst + pLayer[-1].nCount);
    pLayer->nCount = (uint16_t)nCount;
    pLayer->nAdded = 0;
    return 1;
}

/* 0x001c7444 size 176 */
int MAPFEATURESYSTEM_Add(int nLayer, int x, int y, int nID, int bMirror)
{
    MAPFEATURELAYER *pLayer = &MAPFEATURESYSTEM_pLayer[nLayer];
    MAPFEATURE *pFeature = &MAPFEATURESYSTEM_pPool[pLayer->nFirst + pLayer->nAdded];
    int nSprite;

    pLayer->nAdded++;
    for (nSprite = 0; nSprite < MAPFEATURESYSTEM_nFeatureSize; nSprite++) {
        if (MAPFEATURESYSTEM_pFeatureID[nSprite] == nID)
            break;
    }
    if (nSprite == MAPFEATURESYSTEM_nFeatureSize) {
        MAPFEATURESYSTEM_pFeatureID[nSprite] = (uint16_t)nID;
        MAPFEATURESYSTEM_nFeatureSize++;
    }
    pFeature->nX = (int16_t)x;
    pFeature->nY = (int16_t)y;
    pFeature->nID = (uint8_t)nID;
    pFeature->nSprite = (uint8_t)nSprite;
    pFeature->nOrder = (int64_t)y * 256 | 1;
    pFeature->bMirror = (uint8_t)bMirror;
    return 1;
}

/* 0x001c74f4 size 52 */
MAPFEATURE *MAPFEATURESYSTEM_GetMapfeature(int nLayer, int nIndex)
{
    return &MAPFEATURESYSTEM_pPool[MAPFEATURESYSTEM_pLayer[nLayer].nFirst + nIndex];
}

/* 0x001c7528 size 44 */
MAPFEATURE *MAPFEATURESYSTEM_GetBeginMapfeature(int nLayer)
{
    return MAPFEATURESYSTEM_pPool + MAPFEATURESYSTEM_pLayer[nLayer].nFirst;
}

/* 0x001c7554 size 60 */
MAPFEATURE *MAPFEATURESYSTEM_GetEndMapfeature(int nLayer)
{
    return MAPFEATURESYSTEM_GetBeginMapfeature(nLayer) + MAPFEATURESYSTEM_pLayer[nLayer].nCount;
}

/* 0x001c7590 size 488
 * Loads the sprites of the features MAPFEATURESYSTEM_Add has seen.
 * PORT: the original returns success; MAP_Load ignores it. */
void MAPFEATURESYSTEM_Load(void)
{
    int nCount = MAPFEATURESYSTEM_nFeatureSize;
    SPR *pSprite;
    int hFile;
    int i;

    MAPPALETTE_InitializeFeaturePalette();
    if (!MAPPALETTE_LoadFeaturePalette(MAP_nID))
        return;
    pSprite = (SPR *)MEM_Malloc((size_t)nCount * sizeof(SPR));
    if (pSprite == NULL)
        return;
    for (i = 0; i < nCount; i++)
        SPR_Initialize(&pSprite[i]);
    /* PORT: set at the end in the original, which leaks the array on failure */
    MAPFEATURESYSTEM_pSprite = pSprite;

    hFile = FILE_Open("i_mapfeature.dat", 1, 1);
    for (i = 0; i < nCount; i++) {
        int nID = MAPFEATURESYSTEM_pFeatureID[i];
        uint8_t *pData;
        int nSize;
        int nGroup;
        int bOk = SNASYS_LoadData(hFile, nID, &pData, &nSize);

        if (bOk) {
            bOk = SPR_Create(&pSprite[i], pData, nSize);
            MEM_Free(pData);
        }
        if (!bOk) {
            FILE_Close(hFile);
            MAPFEATURESYSTEM_Unload();
            return;
        }
        nGroup = MAPPALETTE_GetFeatureGroupID(nID);
        if (nGroup >= 0)
            SPR_AssignPalette(&pSprite[i], MAPPALETTE_GetFeaturePalette(nGroup));
    }
    FILE_Close(hFile);
}

/* 0x001c7778 size 116 */
void MAPFEATURESYSTEM_Unload(void)
{
    int i;

    if (MAPFEATURESYSTEM_pSprite != NULL) {
        for (i = 0; i < MAPFEATURESYSTEM_nFeatureSize; i++)
            SPR_Destroy(&MAPFEATURESYSTEM_pSprite[i]);
        MEM_Free(MAPFEATURESYSTEM_pSprite);
    }
    MAPPALETTE_DestroyFeaturePalette();
    MAPFEATURESYSTEM_pSprite = NULL;
    MAPFEATURESYSTEM_nFeatureSize = 0;
}
