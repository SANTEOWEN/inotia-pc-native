/* mappalette.c - palettes of tiles and map features, see mappalette.h. */
#include "game/draw/mappalette.h"

#include <stddef.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/event/trial.h"

PALETTEGROUP MAPPALETTE_pTileGroup[MAPPALETTE_TILE_GROUPS];         /* 0x2ff740 */
SNAPAL       MAPPALETTE_pTilePalette[MAPPALETTE_TILE_GROUPS];       /* 0x2ff7c0 */
PALETTEGROUP MAPPALETTE_pFeatureGroup[MAPPALETTE_FEATURE_GROUPS];   /* 0x2ff840 */
SNAPAL       MAPPALETTE_pFeaturePalette[MAPPALETTE_FEATURE_GROUPS]; /* 0x2ff8d0 */

/* 0x001e1e24 size 12 */
void PALETTEGROUP_Initialize(PALETTEGROUP *pGroup)
{
    pGroup->nCount = 0;
    pGroup->pEntry = NULL;
}

/* 0x001e1e30 size 220 */
int PALETTEGROUP_Load(PALETTEGROUP *pGroup, int hFile, int nEntry)
{
    uint8_t *pData = NULL;
    int nSize = 0;

    if (SNASYS_LoadData(hFile, nEntry, &pData, &nSize)) {
        unsigned nCount = MEM_ReadUint16(pData);

        if (nCount != 0) {
            uint16_t *pEntry = (uint16_t *)MEM_Malloc(nCount * sizeof *pEntry);

            if (pEntry != NULL) {
                memcpy(pEntry, pData + 2, nCount * sizeof *pEntry);
                MEM_Free(pData);
                pGroup->nCount = (uint16_t)nCount;
                pGroup->pEntry = pEntry;
                return 1;
            }
        }
    }
    if (pData != NULL)
        MEM_Free(pData);
    return 0;
}

/* 0x001e1f0c size 48 */
void PALETTEGROUP_Destroy(PALETTEGROUP *pGroup)
{
    if (pGroup->pEntry != NULL)
        MEM_Free(pGroup->pEntry);
    PALETTEGROUP_Initialize(pGroup);
}

/* 0x001e1f3c size 48 */
int PALETTEGROUP_IsInclude(const PALETTEGROUP *pGroup, int nEntry)
{
    int i;

    for (i = 0; i < pGroup->nCount; i++) {
        if (pGroup->pEntry[i] == nEntry)
            return 1;
    }
    return 0;
}

/* 0x001e1f6c size 12 */
void PALETTE_Initialize(SNAPAL *pPal)
{
    pPal->nColors = 0;
    pPal->pColors = NULL;
}

/* 0x001e1f78 size 232
 * Entry: u8 number of colours - 1 (0 = invalid), then RGB565 colours. */
int PALETTE_Load(SNAPAL *pPal, int hFile, int nEntry)
{
    uint8_t *pData = NULL;
    int nSize = 0;

    if (SNASYS_LoadData(hFile, nEntry, &pData, &nSize) && pData[0] != 0) {
        int nColors = pData[0] + 1;
        void *pColors = MEM_Malloc((size_t)GRP_nBPP * (size_t)nColors);

        if (pColors != NULL) {
            GRP_procConvertPalette(pColors, pData + 1, nColors);
            MEM_Free(pData);
            pPal->nColors = (uint16_t)nColors;
            pPal->pColors = pColors;
            return 1;
        }
    }
    if (pData != NULL)
        MEM_Free(pData);
    return 0;
}

/* 0x001e2060 size 48 */
void PALETTE_Destroy(SNAPAL *pPal)
{
    if (pPal->pColors != NULL)
        MEM_Free(pPal->pColors);
    PALETTE_Initialize(pPal);
}

/* 0x001c77ec size 16 */
PALETTEGROUP *MAPPALETTE_GetTileGroup(int nGroup)
{
    return &MAPPALETTE_pTileGroup[nGroup];
}

/* 0x001c77fc size 16 */
const SNAPAL *MAPPALETTE_GetTilePalette(int nGroup)
{
    return &MAPPALETTE_pTilePalette[nGroup];
}

/* 0x001c780c size 16 */
PALETTEGROUP *MAPPALETTE_GetFeatureGroup(int nGroup)
{
    return &MAPPALETTE_pFeatureGroup[nGroup];
}

/* 0x001c781c size 16 */
const SNAPAL *MAPPALETTE_GetFeaturePalette(int nGroup)
{
    return &MAPPALETTE_pFeaturePalette[nGroup];
}

/* 0x001c782c size 456
 * The group lists sit right before the first palette of each file, which row
 * 0 of MAPCOLORBASE names. */
int MAPPALETTE_CreateGroup(void)
{
    const MAPCOLORBASE_Record *pColor = MAPCOLORBASE_GET(0);
    int hFile;
    int i;

    hFile = FILE_Open("i_tile.dat", 1, 1);
    if (hFile < 0)
        return 0;
    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++)
        PALETTEGROUP_Load(&MAPPALETTE_pTileGroup[i], hFile,
                          pColor->nTilePalette[0] - MAPPALETTE_TILE_GROUPS + i);
    FILE_Close(hFile);

    hFile = FILE_Open("i_mapfeature.dat", 1, 1);
    if (hFile < 0)
        return 0;
    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++)
        PALETTEGROUP_Load(&MAPPALETTE_pFeatureGroup[i], hFile,
                          pColor->nFeaturePalette[0] - MAPPALETTE_FEATURE_GROUPS + i);
    FILE_Close(hFile);
    return 1;
}

/* 0x001c79f4 size 172 */
void MAPPALETTE_DestroyGroup(void)
{
    int i;

    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++)
        PALETTEGROUP_Destroy(&MAPPALETTE_pTileGroup[i]);
    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++)
        PALETTEGROUP_Destroy(&MAPPALETTE_pFeatureGroup[i]);
}

/* 0x001c7aa0 size 256 */
int MAPPALETTE_GetTileGroupID(int nTile)
{
    int i;

    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++) {
        if (PALETTEGROUP_IsInclude(&MAPPALETTE_pTileGroup[i], nTile))
            return i;
    }
    return -1;
}

/* 0x001c7ba0 size 284 */
int MAPPALETTE_GetFeatureGroupID(int nFeature)
{
    int i;

    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++) {
        if (PALETTEGROUP_IsInclude(&MAPPALETTE_pFeatureGroup[i], nFeature))
            return i;
    }
    return -1;
}

/* 0x001c7cbc size 92 */
void MAPPALETTE_InitializeTilePalette(void)
{
    int i;

    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++)
        PALETTE_Initialize(&MAPPALETTE_pTilePalette[i]);
}

/* 0x001c7d18 size 100 */
void MAPPALETTE_InitializeFeaturePalette(void)
{
    int i;

    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++)
        PALETTE_Initialize(&MAPPALETTE_pFeaturePalette[i]);
}

/* 0x001c7d7c size 172 */
void MAPPALETTE_Initialize(void)
{
    MAPPALETTE_InitializeTilePalette();
    MAPPALETTE_InitializeFeaturePalette();
}

/* 0x001c7e28 size 472 */
int MAPPALETTE_LoadTilePalette(int nMapID)
{
    const MAPCOLORBASE_Record *pColor = MAPCOLORBASE_GET(TRIAL_GetMapColor(nMapID, MAPINFOBASE_GET(nMapID)->nMapColor)); /* PORT */
    int hFile = FILE_Open("i_tile.dat", 1, 1);
    int i;

    if (hFile < 0)
        return 0;
    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++) {
        int nEntry = pColor->nTilePalette[i];

        if (nEntry >= 0)
            PALETTE_Load(&MAPPALETTE_pTilePalette[i], hFile, nEntry);
    }
    FILE_Close(hFile);
    return 1;
}

/* 0x001c8000 size 552 */
int MAPPALETTE_LoadFeaturePalette(int nMapID)
{
    /* QUIRK: groups 1 to 4 take their palette from a different column than
     * their number. */
    static const uint8_t aColumn[MAPPALETTE_FEATURE_GROUPS] = { 0, 2, 4, 1, 3, 5, 6, 7, 8 };
    const MAPCOLORBASE_Record *pColor = MAPCOLORBASE_GET(TRIAL_GetMapColor(nMapID, MAPINFOBASE_GET(nMapID)->nMapColor)); /* PORT */
    int hFile = FILE_Open("i_mapfeature.dat", 1, 1);
    int i;

    if (hFile < 0)
        return 0;
    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++) {
        int nEntry = pColor->nFeaturePalette[aColumn[i]];

        if (nEntry >= 0 && !PALETTE_Load(&MAPPALETTE_pFeaturePalette[i], hFile, nEntry)) {
            FILE_Close(hFile); /* PORT: the original leaks the handle here */
            return 0;
        }
    }
    FILE_Close(hFile);
    return 1;
}

/* 0x001c8228 size 92 */
void MAPPALETTE_DestroyTilePalette(void)
{
    int i;

    for (i = 0; i < MAPPALETTE_TILE_GROUPS; i++)
        PALETTE_Destroy(&MAPPALETTE_pTilePalette[i]);
}

/* 0x001c8284 size 100 */
void MAPPALETTE_DestroyFeaturePalette(void)
{
    int i;

    for (i = 0; i < MAPPALETTE_FEATURE_GROUPS; i++)
        PALETTE_Destroy(&MAPPALETTE_pFeaturePalette[i]);
}

/* 0x001c82e8 size 172 */
void MAPPALETTE_DestroyPalette(void)
{
    MAPPALETTE_DestroyTilePalette();
    MAPPALETTE_DestroyFeaturePalette();
}
