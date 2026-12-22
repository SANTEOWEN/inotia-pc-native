/* map.h - map file loading (MAP_Load and the parts of the MAP module it
 * needs: base/layer parsing, link areas, tile sprites). Drawing and focus are
 * in game/draw/map_draw.h; the gameplay half of MAP_* belongs to the map/renderer modules.
 * File format: docs/formats.md section 7. */
#ifndef INOTIA_GAME_CORE_MAP_H
#define INOTIA_GAME_CORE_MAP_H

#include <stdint.h>

#include "game/core/spr.h"
#include "game/core/util.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAP_MAX_W          64   /* cells; rows of the cell arrays */
#define MAP_MAX_H          64
#define MAP_LAYER_DEPTH    5    /* stacked tiles per cell in MAP_nLayerTile */
#define MAP_MAX_TILES      0x200
#define MAP_MAX_LINKS      40
#define MAP_NO_TILE        (-1)

/* MAP_nBaseInfo bits. The low nibble is the attribute nibble of the file. */
#define MAP_INFO_ATTR_MASK 0x0f
#define MAP_INFO_SPECIAL   0x40 /* set for a fixed list of base tile ids (see MAP_LoadBase) */
#define MAP_INFO_LINK      0x80 /* a MAPLINK starts in this cell */

/* Map link (6 bytes, MAPSYSTEM_pLink). Roles of c/d are not known yet. */
typedef struct MAPLINK {
    uint8_t  nX;        /* cell */
    uint8_t  nY;
    uint8_t  nC;
    uint8_t  nD;
    uint16_t nTarget;   /* stored big-endian in the file */
} MAPLINK;

/* A rectangle of adjacent link cells, in cells (g_rtMapLinkAreaList). */
typedef UTILRECT MAPLINKAREA;

extern int      MAP_nID;
extern int      MAP_nW;
extern int      MAP_nH;
extern uint8_t  MAP_nBaseInfo[MAP_MAX_H][MAP_MAX_W];
extern uint16_t MAP_nBaseTile[MAP_MAX_H][MAP_MAX_W]; /* index into MAP_nTileID */
extern int16_t  MAP_nLayerTile[MAP_MAX_H][MAP_MAX_W][MAP_LAYER_DEPTH];
extern int16_t  MAP_nShadowTile1[MAP_MAX_H][MAP_MAX_W];
extern int16_t  MAP_nShadowTile2[MAP_MAX_H][MAP_MAX_W];
extern int16_t  MAP_nTopTile[MAP_MAX_H][MAP_MAX_W];
extern uint8_t  MAP_bShadowTile1;
extern uint8_t  MAP_bShadowTile2;
extern uint8_t  MAP_bTopTile;
extern int16_t  MAP_nTileID[MAP_MAX_TILES];  /* i_tile.dat entry of each map tile */
extern int      MAP_nTileCount;
extern SPR     *MAP_pTileSprite;             /* MAP_nTileCount sprites */
extern uint8_t  MAP_nBGM;
extern uint8_t  MAP_bInfiniteMap;
extern int      MAP_nGenTime;
/* display layout, set by MAP_Load (pixels unless named T = tile) */
extern int      MAP_nDisplayH;
extern int      MAP_nDisplayBX, MAP_nDisplayBY;
extern int      MAP_nDisplayBTX, MAP_nDisplayBTY, MAP_nDisplayETX, MAP_nDisplayETY;
extern uint8_t  MAP_bDisplayWOver, MAP_bDisplayHOver;
extern int      MAP_nFocusX, MAP_nFocusY;
extern int      MAP_nFocusBX, MAP_nFocusEX, MAP_nFocusBY, MAP_nFocusEY;
extern int      MAP_nScrollDX, MAP_nScrollDY;
extern uint8_t  MAP_nPaintType;
extern uint8_t  MAP_nShakeType, MAP_nShakeFrame;
extern uint8_t  MAP_nNPCItemLocationCount, MAP_nLegendSwordLocationCount;
extern uint8_t  MAP_nEventCount;
extern uint8_t  MAP_sEventList[320]; /* event list; layout not decoded yet */
extern int      g_nMapLinkAreaCount;
extern MAPLINKAREA g_rtMapLinkAreaList[MAP_MAX_LINKS];

void         MAP_Load(int nID, int bForce);
const uint8_t *MAP_LoadBase(int nX, int nY, int nW, int nH, const uint8_t *p);
const uint8_t *MAP_LoadLayer(int nX, int nY, const uint8_t *p);
int          MAP_LoadTile(const int16_t *pTileID, int nCount);
void         MAP_UnloadTile(void);
void         MAP_Initialize(void);
void         MAP_SetEffect(int nEffect); /* MAP_nBaseEffect */
void         MAP_InitializeLayerTile(void);
int          MAP_AddLayerTile(int16_t nTile, int nLayer, int nX, int nY);
int          MAP_AddShadowTile1(int16_t nTile, int nX, int nY);
int          MAP_AddShadowTile2(int16_t nTile, int nX, int nY);
int          MAP_AddTopTile(int16_t nTile, int nX, int nY);
void         MAP_MakeMapLinkArea(void);
int          MAP_GetMapLinkAreaCount(void);
MAPLINKAREA *MAP_GetMapLinkArea(int nIndex);

/* mapsystem.c */
extern MAPLINK *MAPSYSTEM_pLink;       /* of the current map */
extern uint8_t  MAPSYSTEM_nLinkCount;
extern uint8_t *MAPSYSTEM_pQuestLink;
extern uint8_t  MAPSYSTEM_nQuestLinkCount;
extern uint8_t *MAPSYSTEM_pSaveNotice; /* a bit for each map already announced */
extern uint8_t  MAP_nBaseEffect;       /* 1: colour tone over the map */
void         MAPSYSTEM_Create(void);
void         MAPSYSTEM_Destroy(void);
int          MAPSYSTEM_GetSaveNoticeSize(void);
void         MAPSYSTEM_InitializeSaveNotice(void);
void         MAPSYSTEM_ChangeMap(int nMapID, int nX, int nY, int nDirection); /* cells */

#ifdef __cplusplus
}
#endif
#endif
