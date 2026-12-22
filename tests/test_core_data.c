/*
 * Loads the original (wrapped, LZMA) game data through src/game/core and checks it against
 * docs/formats.md: game.dat tables, eventdata.dat (installed with RES_MoveToFileEx, read with
 * EXCELDATA_OpenFile), a memorytext, a sprite pack (SNASYS/SPR) and a map (MAP_Load).
 *
 * Usage: test_core_data [raw-data-dir]
 *   raw-data-dir = output of `assetx --raw` (default $INOTIA_RAW_DATA, then /tmp/work/assets_raw).
 * Exit 77 (skip) when the data is not there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/exceldata.h"
#include "game/core/file.h"
#include "game/core/filepack.h"
#include "game/core/lzma.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/sgl/grp.h"
#include "game/draw/mapfeature.h"
#include "game/sys/memorytext.h"
#include "platform/core_os.h"
#include "platform/vfs.h"
#include "test_platform.h"
#include "test_char_systems.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

static int file_exists(const char *szPath)
{
    FILE *f = fopen(szPath, "rb");
    if (f == NULL)
        return 0;
    fclose(f);
    return 1;
}

static void test_game_dat(void)
{
    CHECK(EXCELDATA_Create());
    /* record counts and sizes from docs/tables.md (v1.4.2) */
    CHECK(CHARCLASSBASE_nRecordCount == 6 && CHARCLASSBASE_nRecordSize == 20);
    CHECK(ITEMDATABASE_nRecordCount == 1018 && ITEMDATABASE_nRecordSize == 23);
    CHECK(MONDATABASE_nRecordCount == 553 && MONDATABASE_nRecordSize == 39);
    CHECK(INSTALLBASE_nRecordCount == 17 && INSTALLBASE_nRecordSize == 7);
    CHECK(CHARGEDITEMPRODUCTBASE_pData != NULL);
    /* the last table ends exactly at the end of game.dat */
    printf("game.dat: ITEMDATABASE %u x %u, MONDATABASE %u x %u\n", ITEMDATABASE_nRecordCount,
           ITEMDATABASE_nRecordSize, MONDATABASE_nRecordCount, MONDATABASE_nRecordSize);
}

static void test_eventdata(void)
{
    uint32_t nCount = 0;
    unsigned nSize = 0;
    uint8_t aRecord[10];
    int hFile;

    CHECK(RES_MoveToFileEx("eventdata.dat", 1));
    hFile = EXCELDATA_OpenFile("eventdata.dat", &nCount, &nSize);
    CHECK(hFile >= 0);
    if (hFile < 0)
        return;
    CHECK(nCount == 28598);
    CHECK(nSize == 10);
    CHECK(EXCELDATA_SeekFileRecord(hFile, (int)nCount - 1, (int)nSize));
    CHECK(EXCELDATA_ReadFileRecordDirect(hFile, aRecord, (int)nSize));
    CHECK(FILE_GetSizeFromHandle(hFile) == EXCELDATA_TABLE_HEADER_SIZE + (int)(nCount * nSize));
    FILE_Close(hFile);
    printf("eventdata.dat: %u records of %u bytes\n", nCount, nSize);
}

static void test_memorytext(void)
{
    uint8_t *pText = NULL;
    uint16_t nCount = 0;

    CHECK(EXCELDATA_LoadMemoryText("memorytext_en.dat", &pText, &nCount));
    CHECK(nCount == 35812);
    if (pText != NULL) {
        const char *szLast = EXCELDATA_GetMemoryText(pText, nCount - 1);
        printf("memorytext_en.dat: %u strings, [1] = \"%.40s\"\n", nCount,
               EXCELDATA_GetMemoryText(pText, 1));
        CHECK(szLast != NULL);
    }
    EXCELDATA_FreeMemoryText(&pText, &nCount);
    CHECK(pText == NULL && nCount == 0);

    CHECK(EXCELDATA_LoadMemoryText("memorytext_e.dat", &pText, &nCount));
    CHECK(nCount == 1991);
    if (pText != NULL)
        CHECK(strcmp(EXCELDATA_GetMemoryText(pText, 1584), "") != 0); /* file names start here */
    EXCELDATA_FreeMemoryText(&pText, &nCount);
}

/* Finds the IMAGEFILEBASE row (= i_pack.dat pack index) of a pack file. */
static int find_pack(const char *szName)
{
    int i;

    for (i = 0; i < FILEPACK_nCount; i++) {
        const char *szFile = SNASYS_GetFileName(i);
        if (szFile != NULL && strcmp(szFile, szName) == 0)
            return i;
    }
    return -1;
}

static void test_sprite_pack(void)
{
    /* i_monster: 1113 sprites, 7 costumes, 782 frames, 234 animations, 0 manis, 28 lists,
     * 101 palettes (docs/formats.md 3.1) */
    static const unsigned aMonster[SNASYS_CATEGORY_COUNT] = { 1113, 7, 782, 234, 0, 28, 101 };
    unsigned aCount[SNASYS_CATEGORY_COUNT];
    uint8_t *pPack = NULL;
    SPR *pList = NULL;
    int nPackSize;
    int nPack;
    int nBad = 0;
    int i;

    /* first-start install: every IMAGEFILEBASE pack into i_pack.dat */
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(FILEPACK_bInstalled == 1);
    CHECK(SNASYS_Create());

    nPack = find_pack("i_monster.dat");
    CHECK(nPack >= 0);
    if (nPack < 0)
        return;
    SNASYS_ReadObjectCountAll(nPack, aCount);
    for (i = 0; i < SNASYS_CATEGORY_COUNT; i++)
        CHECK(aCount[i] == aMonster[i]);
    SNASYS_CreateGroup(nPack);
    CHECK(SNASYS_GetSpriteCount(nPack) == 1113);
    CHECK(SNASYS_GetOffset(nPack, SNASYS_TYPE_FRAME) == 1113 + 7);
    CHECK(SNASYS_GetOffset(nPack, SNASYS_TYPE_PALETTE) == 1113 + 7 + 782 + 234 + 0 + 28);

    /* every sprite parses (the 512-node pool is evicted on the way) */
    for (i = 0; i < (int)aMonster[SNASYS_CATEGORY_SPRITE]; i++) {
        SPR *pSpr = SNASYS_GetSprite(nPack, i);
        if (pSpr == NULL || pSpr->nWidth == 0 || pSpr->nHeight == 0 || pSpr->pPixels == NULL)
            nBad++;
    }
    CHECK(nBad == 0);
    {
        int nFrame = SNASYS_GetOffset(nPack, SNASYS_TYPE_FRAME);
        int nAni = SNASYS_GetOffset(nPack, SNASYS_TYPE_ANIMATION);
        SNAFRAME *pFrame = SNASYS_GetFrame(nPack, nFrame);
        SNAANI *pAni = SNASYS_GetAnimation(nPack, nAni);
        SNAPAL *pPal = SNASYS_GetPalette(nPack, SNASYS_GetOffset(nPack, SNASYS_TYPE_PALETTE));
        COSTUME *pCostume = SNASYS_GetCostume(nPack, SNASYS_GetOffset(nPack, SNASYS_TYPE_COSTUME));

        CHECK(pFrame != NULL && pFrame->nLayers > 0);
        if (pFrame != NULL && pFrame->nLayers > 0)
            CHECK(SNAFRAME_GetLayer(pFrame, 0)->nSpriteID < 1113);
        CHECK(pAni != NULL && pAni->nFrames > 0);
        if (pAni != NULL && pAni->nFrames > 0)
            CHECK(SNAANI_GetAniFrame(pAni, 0)->nFrameID >= nFrame);
        CHECK(pPal != NULL && pPal->nColors > 1);
        CHECK(pCostume != NULL && pCostume->nParts > 0);
        printf("i_monster.dat: pack %d, %d sprites ok, frame %d has %u layers, palette %u colours\n",
               nPack, (int)aMonster[0] - nBad, nFrame, pFrame ? pFrame->nLayers : 0,
               pPal ? pPal->nColors : 0);
    }
    SNASYS_Destroy();
    FILEPACK_Destroy();

    /* i_worldmap is not installed and has no wrapper: loaded whole */
    CHECK(RES_LoadToPool("i_worldmap.dat", &pPack, &nPackSize) == 0);
    if (pPack != NULL) {
        CHECK(MEM_ReadUint32(pPack) == 94);
        CHECK(SNASYS_LoadSpriteListFromMemory(pPack, &pList, 0, 94));
        if (pList != NULL)
            CHECK(pList[93].nWidth > 0);
        SNASYS_UnloadSpriteList(&pList, 94);
        MEM_Free(pPack);
    }
}

static void test_map(void)
{
    int i;
    int nLinkCells = 0;

    /* tiles and features come from the installed i_tile.dat, i_mapfeature.dat */
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        FILEPACK_Install(i);
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(RES_MoveToFileEx("i_tile.dat", 1));
    CHECK(RES_MoveToFileEx("i_mapfeature.dat", 1));
    MAPSYSTEM_Create();

    test_create_char_systems();
    CHECK(SNASYS_Create()); /* characters look up their animations */
    for (i = 0; i < SNASYS_PACK_MAX; i++)
        SNASYS_CreateGroup(i);
    MAP_Load(1, 1);
    printf("m1.dat: %d x %d cells, %d tiles, %u links, %d link areas\n", MAP_nW, MAP_nH,
           MAP_nTileCount, MAPSYSTEM_nLinkCount, MAP_GetMapLinkAreaCount());
    CHECK(MAP_nID == 1);
    CHECK(MAP_nW > 0 && MAP_nW <= MAP_MAX_W && MAP_nH > 0 && MAP_nH <= MAP_MAX_H);
    CHECK(MAP_nTileCount > 0 && MAP_nTileCount <= MAP_MAX_TILES);
    CHECK(MAP_pTileSprite != NULL);
    if (MAP_pTileSprite != NULL)
        CHECK(MAP_pTileSprite[0].nWidth == 16 && MAP_pTileSprite[0].nHeight == 16);
    CHECK(MAPSYSTEM_nLinkCount == 0);

    /* m100: 37x29, four link cells (29..32, 0) merged into one 4x1 area */
    MAP_Load(100, 0);
    CHECK(MAP_nW == 37 && MAP_nH == 29);
    CHECK(MAPSYSTEM_nLinkCount == 4);
    CHECK(MAP_GetMapLinkAreaCount() == 1);
    if (MAP_GetMapLinkAreaCount() == 1) {
        MAPLINKAREA *pArea = MAP_GetMapLinkArea(0);
        CHECK(pArea->nX == 29 && pArea->nY == 0 && pArea->nW == 4 && pArea->nH == 1);
    }
    for (i = 0; i < MAPSYSTEM_nLinkCount; i++)
        nLinkCells += (MAP_nBaseInfo[0][29 + i] & MAP_INFO_LINK) != 0;
    CHECK(nLinkCells == 4);

    /* every one of the 416 maps loads */
    for (i = 0; i < 416; i++) {
        /* as GAME_* does before loading another map */
        MAP_UnloadTile();
        MAPFEATURESYSTEM_Destroy();
        MAP_Load(i, 1);
        if (MAP_nID != i || MAP_nW <= 0) {
            fprintf(stderr, "m%d.dat failed\n", i);
            s_nFailed++;
        }
    }
    MAP_UnloadTile();
    MAPFEATURESYSTEM_Destroy();
    FILEPACK_Destroy();
}

int main(int argc, char **argv)
{
    const char *szData = argc > 1 ? argv[1] : getenv("INOTIA_RAW_DATA");
    char szProbe[1024];
    char szSave[1024];

    if (szData == NULL || *szData == '\0')
        szData = "/tmp/work/assets_raw";
    snprintf(szProbe, sizeof szProbe, "%s/game.dat", szData);
    if (!file_exists(szProbe)) {
        fprintf(stderr, "test_core_data: no raw data at %s (run assetx --raw), skipping\n", szData);
        return 77;
    }
    snprintf(szSave, sizeof szSave, "%s", "test_core_data_save");
    core_os_mkdir(szSave);
    vfs_init(szData, szSave);
    test_platform_init(0, 0);
    MEM_Create();
    /* what GRP_Initialize selects for the 16-bit screen; no GL here */
    GRP_nBPP = 2;
    GRP_procGetPixelFromRGB = GRP_GetPixelFromRGB_565;
    GRP_procConvertPalette = GRP_ConvertPalette_565;

    MEMORYTEXT_Create_E("memorytext_e.dat"); /* file names */
    test_game_dat();
    test_eventdata();
    test_memorytext();
    test_sprite_pack();
    test_map();

    MEMORYTEXT_Destroy_E();
    EXCELDATA_UnloadGameData();
    MEM_Destroy();
    if (s_nFailed != 0) {
        fprintf(stderr, "test_core_data: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_core_data: ok\n");
    return 0;
}
