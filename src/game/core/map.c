/* map.c - MAP module, loading half: MAP_Load and the parsing, link-area and
 * tile-sprite helpers it uses. Source: /tmp/work/decomp_raw/src/MAP.c.
 * File format: docs/formats.md section 7. Drawing, focus and the gameplay
 * part of the MAP module are not here yet (MAP_SetFocus etc. come through
 * core_extern.h). */
#include "game/core/map.h"

#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/lzma.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/todo.h"

int      MAP_nID = -1;
int      MAP_nW;
int      MAP_nH;
uint8_t  MAP_nBaseInfo[MAP_MAX_H][MAP_MAX_W];
uint16_t MAP_nBaseTile[MAP_MAX_H][MAP_MAX_W];
int16_t  MAP_nLayerTile[MAP_MAX_H][MAP_MAX_W][MAP_LAYER_DEPTH];
int16_t  MAP_nShadowTile1[MAP_MAX_H][MAP_MAX_W];
int16_t  MAP_nShadowTile2[MAP_MAX_H][MAP_MAX_W];
int16_t  MAP_nTopTile[MAP_MAX_H][MAP_MAX_W];
uint8_t  MAP_bShadowTile1;
uint8_t  MAP_bShadowTile2;
uint8_t  MAP_bTopTile;
int16_t  MAP_nTileID[MAP_MAX_TILES];
int      MAP_nTileCount;
SPR     *MAP_pTileSprite;
uint8_t  MAP_nBGM = 0xff; /* initialised (.data) in the original; value not checked */
uint8_t  MAP_bInfiniteMap;
int      MAP_nGenTime;

int      MAP_nDisplayH;
int      MAP_nDisplayBX, MAP_nDisplayBY;
int      MAP_nDisplayBTX, MAP_nDisplayBTY, MAP_nDisplayETX, MAP_nDisplayETY;
uint8_t  MAP_bDisplayWOver, MAP_bDisplayHOver;
int      MAP_nFocusX, MAP_nFocusY;
int      MAP_nFocusBX, MAP_nFocusEX, MAP_nFocusBY, MAP_nFocusEY;
int      MAP_nScrollDX, MAP_nScrollDY;
uint8_t  MAP_nPaintType;
uint8_t  MAP_nShakeType, MAP_nShakeFrame;
uint8_t  MAP_nNPCItemLocationCount, MAP_nLegendSwordLocationCount;
uint8_t  MAP_nEventCount;
uint8_t  MAP_sEventList[320];

int         g_nMapLinkAreaCount;
MAPLINKAREA g_rtMapLinkAreaList[MAP_MAX_LINKS];

#define MAP_CELL_PX 16

/* Layer object kinds (high nibble of the third byte of a layer item). */
enum {
    MAP_OBJ_TILE     = 0,
    MAP_OBJ_NPC      = 1,
    MAP_OBJ_MONSTER  = 2,
    MAP_OBJ_FEATURE  = 4,
    MAP_OBJ_WEATHER  = 5
};

/* Base tile ids whose cell gets MAP_INFO_SPECIAL (a bit mask in the original). */
static int map_IsSpecialBaseTile(unsigned nTile)
{
    static const uint16_t aTile[] = {
        0x08d, 0x08e, 0x08f, 0x095, 0x099, 0x09a, 0x09b, 0x09c, 0x09d, 0x09e, 0x0a1, 0x0a8,
        0x0aa, 0x0ab, 0x0ac, 0x0ad, 0x0af, 0x0b2, 0x0b5, 0x0b6, 0x0b8, 0x0b9, 0x0ba, 0x0bb,
        0x23d, 0x24a, 0x24b, 0x259, 0x264, 0x267, 0x273, 0x276, 0x6f6, 0x758
    };
    size_t i;

    for (i = 0; i < sizeof aTile / sizeof aTile[0]; i++)
        if (aTile[i] == nTile)
            return 1;
    return 0;
}

/* 0x001c3d2c size 436 */
const uint8_t *MAP_LoadBase(int nX, int nY, int nW, int nH, const uint8_t *p)
{
    int x, y;

    for (y = nY; y < nY + nH; y++) {
        for (x = nX; x < nX + nW; x++) {
            unsigned b0 = MEM_ReadUint8_S(&p);
            unsigned b1 = MEM_ReadUint8_S(&p);
            unsigned nTile = (b0 & 7) << 8 | b1;
            uint8_t nAttr = (uint8_t)(b0 >> 4 & 0xf);

            MAP_nBaseInfo[y][x] = nAttr;
            if (map_IsSpecialBaseTile(nTile))
                MAP_nBaseInfo[y][x] = nAttr | MAP_INFO_SPECIAL;
            MAP_nBaseTile[y][x] =
                (uint16_t)UTIL_AddUniqueToArray(MAP_nTileID, &MAP_nTileCount, MAP_MAX_TILES, (int16_t)nTile);
        }
    }
    return p;
}

/* 0x001c38c8 size 1124 */
const uint8_t *MAP_LoadLayer(int nX, int nY, const uint8_t *p)
{
    unsigned nGroups, g;
    int nLayer;

    MAPFEATURESYSTEM_Create(MEM_ReadUint16_S(&p));
    for (nLayer = 0; nLayer < 4; nLayer++)
        MAPFEATURESYSTEM_AddLayer(nLayer, MEM_ReadUint16_S(&p));

    nGroups = MEM_ReadUint8_S(&p);
    for (g = 0; g < nGroups; g++) {
        unsigned nHeader = MEM_ReadUint8_S(&p);
        unsigned nItems = MEM_ReadUint16_S(&p);
        int nTarget = (int)(nHeader >> 4 & 0xf);
        /* bits 2-3: tiles stack from slot 1 instead of slot 0 */
        int bStacked = (nHeader & 0xc) != 0;

        while (nItems-- > 0) {
            int x = nX + MEM_ReadUint8_S(&p);
            int y = nY + MEM_ReadUint8_S(&p);
            unsigned a = MEM_ReadUint8_S(&p);
            unsigned b = MEM_ReadUint8_S(&p);
            unsigned nKind = a >> 4 & 0xf;
            unsigned nObj = (a & 7) << 8 | b;
            unsigned nFlag = a & 8;

            switch (nKind) {
            case MAP_OBJ_TILE: {
                int nIndex = UTIL_AddUniqueToArray(MAP_nTileID, &MAP_nTileCount, MAP_MAX_TILES, (int16_t)nObj);
                int16_t nTile = (int16_t)(nIndex | (int)(nFlag << 8)); /* 0x800 = flipped/flag bit */

                if (nTarget == 0)
                    MAP_AddLayerTile(nTile, bStacked ? 4 : 0, x, y);
                else if (nTarget == 1)
                    MAP_AddShadowTile1(nTile, x, y);
                else if (nTarget == 2)
                    MAP_AddShadowTile2(nTile, x, y);
                else if (nTarget == 3)
                    MAP_AddTopTile(nTile, x, y);
                break;
            }
            case MAP_OBJ_NPC:
                if (!MAP_AddNPCItemLocation(MAP_nID, (int)nObj, x, y) &&
                    MAPTRASHSYSTEM_Find(MAP_nID, 2, (int)nObj) < 0) {
                    CHAR_POSITION *pChar = (CHAR_POSITION *)CHARSYSTEM_Produce(2, (int)nObj);

                    if (pChar != NULL) {
                        pChar->nX = (int16_t)(x * MAP_CELL_PX | 8);
                        pChar->nY = (int16_t)(y * MAP_CELL_PX | 8);
                    }
                    CHAR_SetDirection(pChar, nFlag == 0 ? 1 : 3);
                }
                break;
            case MAP_OBJ_MONSTER:
                if (MAPTRASHSYSTEM_Find(MAP_nID, 1, (int)nObj) < 0)
                    GENSYSTEM_Add(0, (int)nObj, x, y, MONDATABASE_GET(nObj)->nGenID);
                break;
            case MAP_OBJ_FEATURE:
                MAPFEATURESYSTEM_Add(nTarget, x * MAP_CELL_PX | 8, y * MAP_CELL_PX | 8, (int)nObj, (int)nFlag);
                break;
            case MAP_OBJ_WEATHER:
                WEATHERSYSTEM_Add((int)nObj, x * MAP_CELL_PX, y * MAP_CELL_PX);
                break;
            default:
                break;
            }
        }
    }
    return p;
}

/* 0x001c18d8 size 532 */
int MAP_LoadTile(const int16_t *pTileID, int nCount)
{
    int hFile;
    int i;

    MAPPALETTE_InitializeTilePalette();
    if (!MAPPALETTE_LoadTilePalette(MAP_nID))
        return 0;

    hFile = FILE_Open("i_tile.dat", 1, 1);
    MAP_pTileSprite = (SPR *)MEM_Malloc((size_t)(nCount > 0 ? nCount : 0) * sizeof(SPR));
    if (MAP_pTileSprite == NULL)
        return 0;
    for (i = 0; i < nCount; i++)
        SPR_Initialize(&MAP_pTileSprite[i]);
    MAP_nTileCount = nCount;

    for (i = 0; i < nCount; i++) {
        uint8_t *pData;
        int nSize;
        int nGroup;
        int bOk;

        if (!SNASYS_LoadData(hFile, pTileID[i], &pData, &nSize)) {
            FILE_Close(hFile);
            MAP_UnloadTile();
            return 0;
        }
        bOk = SPR_Create(&MAP_pTileSprite[i], pData, nSize);
        MEM_Free(pData);
        if (!bOk) {
            FILE_Close(hFile);
            MAP_UnloadTile();
            return 0;
        }
        nGroup = MAPPALETTE_GetTileGroupID(pTileID[i]);
        if (nGroup >= 0)
            SPR_AssignPalette(&MAP_pTileSprite[i], MAPPALETTE_GetTilePalette(nGroup));
    }
    FILE_Close(hFile);
    return 1;
}

/* 0x001c1aec size 144 */
void MAP_UnloadTile(void)
{
    int i;

    if (MAP_pTileSprite != NULL) {
        for (i = 0; i < MAP_nTileCount; i++)
            SPR_Destroy(&MAP_pTileSprite[i]);
        MEM_Free(MAP_pTileSprite);
        MAP_pTileSprite = NULL;
    }
    MAPPALETTE_DestroyTilePalette();
    MAP_nTileCount = 0;
    memset(MAP_nTileID, 0xff, sizeof MAP_nTileID);
}

/* 0x001c36b0 size 132 */
void MAP_InitializeLayerTile(void)
{
    memset(MAP_nLayerTile, 0xff, sizeof MAP_nLayerTile);
    memset(MAP_nShadowTile1, 0xff, sizeof MAP_nShadowTile1);
    memset(MAP_nShadowTile2, 0xff, sizeof MAP_nShadowTile2);
    memset(MAP_nTopTile, 0xff, sizeof MAP_nTopTile);
    MAP_bShadowTile1 = 0;
    MAP_bShadowTile2 = 0;
    MAP_bTopTile = 0;
}

/* 0x001c3734 size 272
 * Puts a tile in the first free stack slot of a cell: slots 0-3 then 4 for
 * nLayer < 4, slots 1-4 for nLayer >= 4. Returns 0 when the cell is full. */
int MAP_AddLayerTile(int16_t nTile, int nLayer, int nX, int nY)
{
    int16_t *pSlot = MAP_nLayerTile[nY][nX];
    int nFirst = nLayer > 3 ? 1 : 0;
    int i;

    if (nTile == MAP_NO_TILE)
        return 0;
    for (i = nFirst; i < nFirst + 4; i++) {
        if (pSlot[i] == MAP_NO_TILE) {
            pSlot[i] = nTile;
            return 1;
        }
    }
    if (nLayer > 3 || pSlot[4] != MAP_NO_TILE)
        return 0;
    pSlot[4] = nTile;
    return 1;
}

/* 0x001c3844 size 44 */
int MAP_AddShadowTile1(int16_t nTile, int nX, int nY)
{
    MAP_nShadowTile1[nY][nX] = nTile;
    MAP_bShadowTile1 = 1;
    return 1;
}

/* 0x001c3870 size 44 */
int MAP_AddShadowTile2(int16_t nTile, int nX, int nY)
{
    MAP_nShadowTile2[nY][nX] = nTile;
    MAP_bShadowTile2 = 1;
    return 1;
}

/* 0x001c389c size 44 */
int MAP_AddTopTile(int16_t nTile, int nX, int nY)
{
    MAP_nTopTile[nY][nX] = nTile;
    MAP_bTopTile = 1;
    return 1;
}

static int map_IsAdjacentCell(const MAPLINKAREA *a, const MAPLINKAREA *b)
{
    if (a->nX == b->nX)
        return b->nY + 1 == a->nY || b->nY - 1 == a->nY;
    return a->nY == b->nY && (b->nX + 1 == a->nX || b->nX - 1 == a->nX);
}

/* 0x001c4a60 size 804
 * Groups link cells that touch (4-neighbourhood, transitively) into one
 * bounding rectangle each. */
void MAP_MakeMapLinkArea(void)
{
    MAPLINKAREA aCell[MAP_MAX_LINKS];
    MAPLINKAREA aGroup[MAP_MAX_LINKS];
    int nCount = MAPSYSTEM_nLinkCount;
    int i, j, k;

    g_nMapLinkAreaCount = 0;
    for (i = 0; i < nCount; i++) {
        aCell[i].nX = MAPSYSTEM_pLink[i].nX;
        aCell[i].nY = MAPSYSTEM_pLink[i].nY;
        aCell[i].nW = 1;
        aCell[i].nH = 1;
    }

    for (i = 0; i < nCount; i++) {
        MAPLINKAREA *pArea;
        int nGroup = 1;
        int bAdded;

        if (aCell[i].nW <= 0)
            continue;
        aGroup[0] = aCell[i];
        aCell[i].nW = 0; /* consumed */

        /* As in the original, another pass runs only if the last cell
         * looked at in this pass was added. */
        do {
            bAdded = 0;
            for (j = i + 1; j < nCount; j++) {
                bAdded = 0;
                for (k = 0; k < nGroup; k++) {
                    if (aCell[j].nW > 0 && map_IsAdjacentCell(&aGroup[k], &aCell[j])) {
                        aGroup[nGroup++] = aCell[j];
                        aCell[j].nW = 0;
                        bAdded = 1;
                        break;
                    }
                }
            }
        } while (bAdded);

        pArea = &g_rtMapLinkAreaList[g_nMapLinkAreaCount];
        *pArea = aGroup[0];
        for (k = 1; k < nGroup; k++) {
            int nX0 = pArea->nX < aGroup[k].nX ? pArea->nX : aGroup[k].nX;
            int nY0 = pArea->nY < aGroup[k].nY ? pArea->nY : aGroup[k].nY;
            int nX1 = pArea->nX + pArea->nW;
            int nY1 = pArea->nY + pArea->nH;

            if (aGroup[k].nX + aGroup[k].nW > nX1)
                nX1 = aGroup[k].nX + aGroup[k].nW;
            if (aGroup[k].nY + aGroup[k].nH > nY1)
                nY1 = aGroup[k].nY + aGroup[k].nH;
            pArea->nX = nX0;
            pArea->nY = nY0;
            pArea->nW = nX1 - nX0;
            pArea->nH = nY1 - nY0;
        }
        g_nMapLinkAreaCount++;
    }
}

/* 0x001c1168 size 16 */
int MAP_GetMapLinkAreaCount(void)
{
    return g_nMapLinkAreaCount;
}

/* 0x001c1178 size 36 */
MAPLINKAREA *MAP_GetMapLinkArea(int nIndex)
{
    if (nIndex >= g_nMapLinkAreaCount)
        return NULL;
    return &g_rtMapLinkAreaList[nIndex];
}

#define MAP_GUIDE_QUEST 0x1e9

/* Map ids where, while quest 0x1e9 has state 0, NPC 0x28b stands at a
 * fixed spot (MAP_Load). */
static const struct {
    int16_t nMap;
    int16_t nX, nY;
    uint8_t nDirection;
} s_aGuideNPC[] = {
    { 0x025, 0xe8, 0x138, 3 }, { 0x02a, 0xe8, 0x148, 1 }, { 0x050, 0xf8, 0x058, 1 },
    { 0x05d, 0xe8, 0x068, 1 }, { 0x099, 0x208, 0x128, 1 }, { 0x0b0, 0x208, 0x1e8, 1 },
    { 0x0ea, 0xd8, 0x148, 1 }, { 0x117, 0x288, 0x1f8, 1 }, { 0x15a, 0x248, 0x198, 1 },
};
#define MAP_GUIDE_NPC_ID 0x28b

static void map_LayOutDisplay(void)
{
    int nPixelW = MAP_nW * MAP_CELL_PX;
    int nPixelH = MAP_nH * MAP_CELL_PX;

    MAP_nFocusBX = GRP_nDisplayW >> 1;
    if (nPixelW <= GRP_nDisplayW) {
        MAP_nDisplayBX = (GRP_nDisplayW - nPixelW) >> 1;
        MAP_nDisplayETX = MAP_nW - 1;
        MAP_nDisplayBTX = 0;
        MAP_nFocusEX = MAP_nFocusBX;
    } else {
        MAP_nFocusEX = nPixelW - MAP_nFocusBX;
    }
    MAP_bDisplayWOver = nPixelW > GRP_nDisplayW;

    MAP_nFocusBY = MAP_nDisplayH >> 1;
    if (nPixelH <= MAP_nDisplayH) {
        MAP_nDisplayBY = (MAP_nDisplayH - nPixelH) >> 1;
        MAP_nDisplayETY = MAP_nH - 1;
        MAP_nDisplayBTY = 0;
        MAP_nFocusEY = MAP_nFocusBY;
    } else {
        MAP_nFocusEY = nPixelH - MAP_nFocusBY;
    }
    MAP_bDisplayHOver = nPixelH > MAP_nDisplayH;

    MAP_nPaintType = 0;
    MAP_nScrollDX = 0;
    MAP_nScrollDY = 0;
    MAP_nFocusX = 0;
    MAP_nFocusY = 0;
    MAP_SetFocus(nPixelW >> 1, nPixelH >> 1);
}

/* 0x001c4d84 size 2192
 * Loads m<nID>.dat and sets the map up: cells, layers, links, tile sprites,
 * then lets every map-dependent system load its part. Does nothing when the
 * map is already loaded, unless bForce. */
void MAP_Load(int nID, int bForce)
{
    char szName[16];
    uint8_t *pFile = NULL;
    uint8_t *pDecoded = NULL;
    const uint8_t *p;
    int nSize;
    unsigned nLinks, i;
    const MAPINFOBASE_Record *pInfo;

    if (nID == 20) {
        /* when !t_dealersaveinfo and byte +0xe of PLAYER_pMainPlayer (level?) < 10:
         * tutorial state 0xe (Tutorialaddstate, TutorialDelstate(0xe)), tutorialdraw = 1 */
        INOTIA_TODO("MAP_Load: tutorial hook on map 20");
    }

    if (!bForce && MAP_nID == nID)
        return;

    MAP_nW = 0;
    MAP_nH = 0;
    MAP_nDisplayBX = 0;
    MAP_nDisplayBY = 0;
    MAP_nDisplayBTX = 0;
    MAP_nDisplayBTY = 0;
    MAP_nDisplayETX = 0;
    MAP_nDisplayETY = 0;
    MAP_nID = -1;
    MAP_bDisplayWOver = 0;
    MAP_bDisplayHOver = 0;
    MAP_nPaintType = 3;
    MAP_nScrollDX = 0;
    MAP_nNPCItemLocationCount = 0;
    MAP_nScrollDY = 0;
    MAP_nLegendSwordLocationCount = 0;
    WEATHERSYSTEM_Initialize();
    MAP_nShakeType = 0;
    MAP_nShakeFrame = 0;
    if (PLAYER_pActivePlayer != NULL)
        MAP_SetFocus(PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY);
    memset(MAP_nBaseTile, 0, sizeof MAP_nBaseTile);
    MAP_nEventCount = 0;
    memset(MAP_sEventList, 0, sizeof MAP_sEventList);
    MAP_nDisplayH = GRP_nDisplayH;
    MAP_InitializeLayerTile();
    CHARSYSTEM_RemoveMap();
    SOUNDSYSTEM_StopAll();

    CS_knlSprintk(szName, "m%d.dat", nID);
    if (RES_LoadToPool(szName, &pFile, &nSize) != 0)
        return;
    if (pFile[0] == 1) {
        int bOk = LZMA_Decode(pFile + 1, nSize, &pDecoded, &nSize);

        MEM_Free(pFile);
        pFile = NULL;
        if (!bOk)
            return;
        pFile = pDecoded;
    } else {
        pDecoded = pFile + 1;
    }

    MAP_nID = nID;
    p = pDecoded;
    MEM_ReadUint8_S(&p);
    MEM_ReadUint8_S(&p);
    MAP_nW = MEM_ReadUint8_S(&p);
    MAP_nH = MEM_ReadUint8_S(&p);
    p = MAP_LoadBase(0, 0, MAP_nW, MAP_nH, p);
    p = MAP_LoadLayer(0, 0, p);

    MAPSYSTEM_nLinkCount = 0;
    nLinks = MEM_ReadUint8_S(&p);
    if (nLinks > MAP_MAX_LINKS)
        nLinks = MAP_MAX_LINKS;
    for (i = 0; i < nLinks; i++) {
        MAPLINK *pLink = &MAPSYSTEM_pLink[i];
        unsigned nHigh;

        pLink->nX = MEM_ReadUint8_S(&p);
        pLink->nY = MEM_ReadUint8_S(&p);
        pLink->nC = MEM_ReadUint8_S(&p);
        pLink->nD = MEM_ReadUint8_S(&p);
        nHigh = MEM_ReadUint8_S(&p);
        pLink->nTarget = (uint16_t)(nHigh << 8 | MEM_ReadUint8_S(&p));
        MAPSYSTEM_nLinkCount++;
        MAP_nBaseInfo[pLink->nY][pLink->nX] |= MAP_INFO_LINK;
    }
    MAP_MakeMapLinkArea();
    if (pFile != NULL)
        MEM_Free(pFile);

    MAP_LoadTile(MAP_nTileID, MAP_nTileCount);
    MAPFEATURESYSTEM_Load();
    map_LayOutDisplay();

    MAPTRASHSYSTEM_Apply();
    CHARLOCSYSTEM_Load();
    ITEMLOCSYSTEM_Load(nID);
    MAP_ProduceNPCItem();
    QUESTSYSTEM_LoadGenInfo();
    EVTSYSTEM_CheckOnMapLoad();
    MAPSYSTEM_nQuestLinkCount = 0;
    for (i = 0; i < QUESTSYSTEM_nCount; i++) {
        unsigned nQuest = QUESTSYSTEM_pPool[i].nQuestID;

        if (QUESTSYSTEM_pState[nQuest] == 2)
            MAPSYSTEM_AddQuestLinkAsQuest((int)nQuest);
    }
    ACTTRANSSYSTEM_Initialize();

    if (QUESTSYSTEM_pState[MAP_GUIDE_QUEST] == 0) {
        for (i = 0; i < sizeof s_aGuideNPC / sizeof s_aGuideNPC[0]; i++) {
            if (s_aGuideNPC[i].nMap == MAP_nID) {
                CHAR_POSITION *pChar = (CHAR_POSITION *)CHARSYSTEM_Produce(2, MAP_GUIDE_NPC_ID);

                if (pChar != NULL) {
                    pChar->nX = s_aGuideNPC[i].nX;
                    pChar->nY = s_aGuideNPC[i].nY;
                    CHAR_SetDirection(pChar, s_aGuideNPC[i].nDirection);
                }
                break;
            }
        }
    }
    MAP_LoadDeadMercenary();

    pInfo = MAPINFOBASE_GET(MAP_nID);
    if (MAP_nID == 6) {
        MAP_nBGM = 0xff;
    } else {
        SOUNDSYSTEM_SetBGM(pInfo->nBGM, 10);
        MAP_nBGM = pInfo->nBGM;
    }
    NOTIFIER_RemoveAll(1);
    MAPITEMPICKUPMSG_Create();
    MAPITEMPICKUPMSG_ResetCount();
    MAPITEMSYSTEM_CreateDrop();
    pInfo = MAPINFOBASE_GET(nID);
    MAP_bInfiniteMap = pInfo->unk_9;
    MAP_nGenTime = pInfo->nGenTime;
    UIPlay_MakeMinimap();
}
