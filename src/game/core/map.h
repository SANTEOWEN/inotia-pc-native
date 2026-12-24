/* map.h - map file loading (MAP_Load and the parts of the MAP module it
 * needs: base/layer parsing, link areas, tile sprites). Drawing and focus are
 * in game/draw/map_draw.h; the gameplay half of MAP_* belongs to the map/renderer modules.
 * File format: docs/formats.md section 7. */
#ifndef INOTIA_GAME_CORE_MAP_H
#define INOTIA_GAME_CORE_MAP_H

#include <stdint.h>

#include "game/core/spr.h"
#include "game/core/util.h"
#include "game/ui/container.h"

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
#define MAP_INFO_BLOCK     0x08 /* nobody can walk here */
#define MAP_INFO_EVENT     0x20 /* walking here may start an event (MAP_SetEventAreaOn) */
#define MAP_INFO_WATER     0x40 /* set for a fixed list of base tile ids (see MAP_LoadBase) */
#define MAP_INFO_LINK      0x80 /* a MAPLINK starts in this cell */

/* A way to another map (6 bytes, MAPSYSTEM_pLink) */
typedef struct MAPLINK {
    uint8_t  nX;        /* cell */
    uint8_t  nY;
    uint8_t  nTargetX;  /* cell on the other map */
    uint8_t  nTargetY;
    uint16_t nTarget;   /* bits 0-9: map, 10-12: direction there, 13-15: the direction one has to
                         * walk in, 4 = any; stored big-endian in the file */
} MAPLINK;

/* Names invented */
#define MAPLINK_ANY_DIRECTION 4
#define MAPLINK_GetMapID(pLink)           ((pLink)->nTarget & 0x3ff)
#define MAPLINK_GetTargetDirection(pLink) ((pLink)->nTarget >> 10 & 7)
#define MAPLINK_GetDirection(pLink)       ((pLink)->nTarget >> 13)

/* Where the last map was left (the type's name is invented) */
typedef struct MAPPREVLINK {
    int16_t nMapID, nX, nY, nDirection;
} MAPPREVLINK;
extern MAPPREVLINK MAPPREVLINK_Info; /* 0x2ff508 */

/* An area that starts an event (type name invented) */
#define MAP_EVENT_COUNT 8
typedef struct MAPEVENT {
    int32_t nEvent; /* +0 EVTINFOBASE row */
    UIBOX   area;   /* +8 cells */
} MAPEVENT;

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
extern int8_t   MAP_nEventCount;
extern MAPEVENT MAP_sEventList[MAP_EVENT_COUNT];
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

/* ---- map_play.c: what the running game asks the map ------------------------ */
extern uint8_t MAP_bFocusMove; /* the view is gliding (MAP_SetFocusMove) */
extern int     MAP_nFocusMoveBX, MAP_nFocusMoveBY, MAP_nFocusMoveEX, MAP_nFocusMoveEY;
extern int     MAP_nFocusMoveFrame;
extern int     MAP_nFocusMoveGap; /* pixels per frame */

int  MAP_IsBlocking(int nCX, int nCY);                 /* a cell */
int  MAP_IsBlockingByPixel(int nX, int nY);            /* a 16x16 body around the pixel */
int  MAP_GetWaitCoordDistance(int x1, int y1, int x2, int y2); /* in 8-pixel units */
int  MAP_GetNearestWaitCoord(int n);                   /* the nearest multiple of 8 */
void MAP_GetNearWaitCoord(int nX, int nY, int nTX, int nTY, int nDistance, int *pnX, int *pnY);
const MAPLINK *MAP_FindMapLink(int nCX, int nCY, int nDirection); /* NULL: none */
const MAPLINK *MAP_FindMapLinkNoDir(int nCX, int nCY);
int  MAP_IsNoSave(int nMapID);
void MAP_SetEventAreaOn(int nBX, int nBY, int nEX, int nEY); /* cells */
void MAP_SetFocusMove(int nX, int nY, int nGap);
void MAP_MoveFocus(void);
void MAP_InitializeShake(void);
void MAP_SetShake(int nType); /* 1 shakes for 6 frames, 0 stops */
void MAP_SetShakeOff(void);
void MAP_ProcessShake(void);

/* ---- map_place.c: what a map puts on itself, events, the size of the view ----- */
#define MAP_NPCITEM_COUNT     16
#define MAP_LEGENDSWORD_COUNT 8
#define MAP_SKILLEFFECT_NONE  0xffff
extern uint8_t  MAP_nNPCItemLocationXList[MAP_NPCITEM_COUNT];
extern uint8_t  MAP_nNPCItemLocationYList[MAP_NPCITEM_COUNT];
extern int16_t  MAP_nNPCItemLocationIDList[MAP_NPCITEM_COUNT];
extern uint8_t  MAP_nLegendSwordLocationXList[MAP_LEGENDSWORD_COUNT];
extern uint8_t  MAP_nLegendSwordLocationYList[MAP_LEGENDSWORD_COUNT];
extern uint16_t MAP_nSkillEffect; /* frame of a flash over the ground; nothing starts one */

int  MAP_AddLocationEx(int nCX, int nCY, int nID, uint8_t *pnCount, uint8_t *pXList, uint8_t *pYList,
                       int16_t *pIDList, unsigned nMax); /* 0: full */
/* Chests, springs and the like only stand there now and then. 1: nID is one of them */
int  MAP_AddNPCItemLocation(int nMapID, int nID, int nCX, int nCY);
int  MAP_ProduceLegendSword(void);
int  MAP_ProduceNPCItem(void);
int  MAP_ProduceInGenLocation(int nType, int nID); /* where a monster would have appeared */
int  MAP_IsAdjacentPoint(int x1, int y1, int x2, int y2);
int  MAP_FindMapLinkAsOutMap(int nMapID, int *pnX, int *pnY); /* middle of the ways there, pixels */
int  MAP_AddEventID(int nEvent, int nBX, int nBY, int nEX, int nEY); /* how many there are, -1: full */
int  MAP_GetEventID(int nCX, int nCY, int nWhen); /* -1: none */
void MAP_SetEventAreaOff(int nBX, int nBY, int nEX, int nEY); /* cells */
void MAP_LoadWeather(void);
int  MAP_GetSkillEffectAlpha(void); /* percent, -1: none */
void MAP_ProcessSkillEffect(void);
void MAP_ApplySkillEffect(void);
int  MAP_GetValidFocusX(int nX);
int  MAP_GetValidFocusY(int nY);
void MAP_SetInformation(void);        /* from the sizes of map and screen */
void MAP_SetDisplayInformation(void); /* from the focus */
void MAP_FitDisplay(void);            /* PORT */
void MAP_ReapplyDisplaySize(void);    /* the screen has another size */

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
int          MAPSYSTEM_IsSaveNotice(int nMapID); /* 1: need not be announced (again) */
void         MAPSYSTEM_SetSaveNoticeOn(int nMapID);
void         MAPSYSTEM_ChangeMap(int nMapID, int nX, int nY, int nDirection); /* cells */

#ifdef __cplusplus
}
#endif
#endif
