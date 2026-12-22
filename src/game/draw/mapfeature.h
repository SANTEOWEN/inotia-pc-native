/* mapfeature.h - MAPFEATURE*, MAPFEATURESYSTEM_*: trees, houses and the like
 * standing on a map. MAP_LoadLayer adds them, MAP_Draw* draws them. */
#ifndef INOTIA_GAME_DRAW_MAPFEATURE_H
#define INOTIA_GAME_DRAW_MAPFEATURE_H

#include <stdint.h>

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MAPFEATURESYSTEM layers */
enum {
    MAPFEATURE_LAYER_OBJECT = 0, /* sorted by y among characters and objects */
    MAPFEATURE_LAYER_SHADOW = 1, /* on the base tiles, only with shadows on */
    MAPFEATURE_LAYER_GROUND = 2, /* on the layer tiles */
    MAPFEATURE_LAYER_COUNT  = 4  /* no drawing function uses layer 3 */
};

/* 0x18 bytes */
typedef struct MAPFEATURE {
    int16_t nX;       /* +0 pixels */
    int16_t nY;       /* +2 */
    int64_t nOrder;   /* +8 drawing order, see OBJVIEW */
    uint8_t nSprite;  /* +0x10 index into MAPFEATURESYSTEM_pSprite */
    uint8_t nID;      /* +0x11 MAPFEATUREINFOBASE id = i_mapfeature.dat entry */
    uint8_t bMirror;  /* +0x12 */
} MAPFEATURE;

typedef struct MAPFEATURELAYER {
    uint16_t nFirst; /* +0 into MAPFEATURESYSTEM_pPool */
    uint16_t nAdded; /* +2 */
    uint16_t nCount; /* +4 */
} MAPFEATURELAYER;

extern MAPFEATURE     *MAPFEATURESYSTEM_pPool;
extern uint16_t        MAPFEATURESYSTEM_nPoolSize;
extern SPR            *MAPFEATURESYSTEM_pSprite; /* one per id used on the map */
extern uint16_t        MAPFEATURESYSTEM_nFeatureSize;
extern uint16_t        MAPFEATURESYSTEM_pFeatureID[256];
extern MAPFEATURELAYER MAPFEATURESYSTEM_pLayer[MAPFEATURE_LAYER_COUNT];

void MAPFEATURE_RemoveFilter(const MAPFEATURE *pFeature, int nFilters);
int  MAPFEATURE_ApplyFIlter(const MAPFEATURE *pFeature); /* (sic) */
SPR *MAPFEATURE_GetSprite(const MAPFEATURE *pFeature);
void MAPFEATURE_GetAreaRect(const MAPFEATURE *pFeature, int16_t x, int16_t y, int16_t aRect[4]);

void MAPFEATURELAYER_Initialize(MAPFEATURELAYER *pLayer);

int  MAPFEATURESYSTEM_Create(int nCount);
void MAPFEATURESYSTEM_Destroy(void);
int  MAPFEATURESYSTEM_AddLayer(int nLayer, int nCount);
int  MAPFEATURESYSTEM_Add(int nLayer, int x, int y, int nID, int bMirror);
MAPFEATURE *MAPFEATURESYSTEM_GetMapfeature(int nLayer, int nIndex);
MAPFEATURE *MAPFEATURESYSTEM_GetBeginMapfeature(int nLayer);
MAPFEATURE *MAPFEATURESYSTEM_GetEndMapfeature(int nLayer);
void MAPFEATURESYSTEM_Load(void);
void MAPFEATURESYSTEM_Unload(void);

#ifdef __cplusplus
}
#endif
#endif
