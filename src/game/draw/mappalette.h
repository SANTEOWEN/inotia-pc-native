/* mappalette.h - PALETTE_*, PALETTEGROUP_*, MAPPALETTE_*: the palettes of
 * tiles and map features. i_tile.dat and i_mapfeature.dat hold, after their
 * sprites, one list of sprite entries per colour group and then the palettes;
 * a MAPCOLORBASE row picks one palette per group for a map. */
#ifndef INOTIA_GAME_DRAW_MAPPALETTE_H
#define INOTIA_GAME_DRAW_MAPPALETTE_H

#include <stdint.h>

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAPPALETTE_TILE_GROUPS    8
#define MAPPALETTE_FEATURE_GROUPS 9

typedef struct PALETTEGROUP {
    uint16_t  nCount;
    uint16_t *pEntry; /* sprite entries that use this group's palette */
} PALETTEGROUP;

extern PALETTEGROUP MAPPALETTE_pTileGroup[MAPPALETTE_TILE_GROUPS];
extern PALETTEGROUP MAPPALETTE_pFeatureGroup[MAPPALETTE_FEATURE_GROUPS];
extern SNAPAL       MAPPALETTE_pTilePalette[MAPPALETTE_TILE_GROUPS];
extern SNAPAL       MAPPALETTE_pFeaturePalette[MAPPALETTE_FEATURE_GROUPS];

void PALETTEGROUP_Initialize(PALETTEGROUP *pGroup);
int  PALETTEGROUP_Load(PALETTEGROUP *pGroup, int hFile, int nEntry);
void PALETTEGROUP_Destroy(PALETTEGROUP *pGroup);
int  PALETTEGROUP_IsInclude(const PALETTEGROUP *pGroup, int nEntry);

void PALETTE_Initialize(SNAPAL *pPal);
int  PALETTE_Load(SNAPAL *pPal, int hFile, int nEntry);
void PALETTE_Destroy(SNAPAL *pPal);

PALETTEGROUP *MAPPALETTE_GetTileGroup(int nGroup);
const SNAPAL *MAPPALETTE_GetTilePalette(int nGroup);
PALETTEGROUP *MAPPALETTE_GetFeatureGroup(int nGroup);
const SNAPAL *MAPPALETTE_GetFeaturePalette(int nGroup);
int  MAPPALETTE_CreateGroup(void); /* once, after EXCELDATA_Create */
void MAPPALETTE_DestroyGroup(void);
int  MAPPALETTE_GetTileGroupID(int nTile);
int  MAPPALETTE_GetFeatureGroupID(int nFeature);
void MAPPALETTE_InitializeTilePalette(void);
void MAPPALETTE_InitializeFeaturePalette(void);
void MAPPALETTE_Initialize(void);
int  MAPPALETTE_LoadTilePalette(int nMapID);
int  MAPPALETTE_LoadFeaturePalette(int nMapID);
void MAPPALETTE_DestroyTilePalette(void);
void MAPPALETTE_DestroyFeaturePalette(void);
void MAPPALETTE_DestroyPalette(void);

#ifdef __cplusplus
}
#endif
#endif
