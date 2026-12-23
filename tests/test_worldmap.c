/* test_worldmap.c - the world map (src/game/worldmap) on the original picture.
 *
 *   test_worldmap --data RAW_DIR --save DIR
 *
 * Checks the table of areas, opens the screen, walks over it by key and by touch,
 * and closes it. The game draws this screen into its software frame buffer,
 * which never reaches the display, so the picture is written to the file named by
 * INOTIA_TEST_WORLDMAP_PNG. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/draw/mappalette.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/state/state.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/worldmap/uiworldmap.h"
#include "platform/cs/cs.h"
#include "platform/platform.h"
#include "platform/screenshot.h"
#include "test_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_nFailed;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)
#define CHECK_EQ(value, expected)                                                        \
    do {                                                                                 \
        int v_ = (int)(value);                                                           \
        int e_ = (int)(expected);                                                        \
        if (v_ != e_) {                                                                  \
            fprintf(stderr, "%s:%d: %s is %d, expected %d\n", __FILE__, __LINE__, #value, v_, e_); \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

static void InitGame(void)
{
    int i;

    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    CHECK(GRP_Initialize());
    COLOR_Initialize();
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(SNASYS_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        SNASYS_CreateGroup(i);
    CHECK(RES_MoveToFileEx("i_tile.dat", 1));
    CHECK(RES_MoveToFileEx("i_mapfeature.dat", 1));
    MAPPALETTE_Initialize();
    CHECK(MAPPALETTE_CreateGroup());
    GRPX_CreateFont();
    TouchHandle_Create();
    CHECK(InputLayer_Create() != NULL);
    i = 0;
    IMGSYS_LoadTitleImg();
    IMGSYS_LoadPreImg(&i); /* the frame of the back button */
}

static void CheckMoveType(void)
{
    static SIMPLEMOVE move;
    int               nSteps = 0;

    MENUSTATEUTIL_SetSimpleMoveType(&move, 10, 0, -20, 40, 5, 0);
    while (MENUSTATEUTIL_ProcessSimpleMoveType(&move))
        nSteps++;
    CHECK_EQ(nSteps, 5);
    CHECK_EQ(move.nX, -20);
    CHECK_EQ(move.nY, 40);
    MENUSTATEUTIL_SetSimpleMoveType(&move, 1, 2, 3, 4, 0, 0);
    CHECK_EQ(MENUSTATEUTIL_ProcessSimpleMoveType(&move), 0);
}

static void CheckTable(void)
{
    WORLDMAPNODE *p;
    int           nSelf = 0;
    char          bSprite[WORLDMAP_SPRITE_COUNT] = { 0 };

    WORLDMAPBUILDER_Maker();
    CHECK_EQ(WORLDMAPBUILDER_GetCount(), 328);
    CHECK(g_psWorldMapHead == WORLDMAPBUILDER_Find(0));
    CHECK(WORLDMAPBUILDER_Find(328) == NULL);
    for (int i = 0; i < WORLDMAPBUILDER_GetCount(); i++) {
        p = WORLDMAPBUILDER_Find((uint64_t)i);
        CHECK(p->nMapID >= 0 && p->nMapID < MAPINFOBASE_nRecordCount);
        CHECK(p->nSprite >= 0 && p->nSprite < WORLDMAP_SPRITE_COUNT);
        CHECK(WORLDMAPBUILDER_FindByMapID(p->nMapID) == p);
        bSprite[p->nSprite] = 1;
        for (unsigned n = 0; n < WORLDMAP_LINK_COUNT; n++) {
            CHECK(WORLDMAPBUILDER_Exist(p, n));
            nSelf += WORLDMAPBUILDER_Get(p, n) == p;
        }
    }
    for (int i = 0, n = 0; i <= WORLDMAP_SPRITE_COUNT; i++) {
        if (i == WORLDMAP_SPRITE_COUNT)
            printf("%d areas, %d links to the map itself\n", n, nSelf);
        else
            n += bSprite[i];
    }
    /* from the calls at the start of WORLDMAPBUILDER_Maker */
    p = WORLDMAPBUILDER_FindByMapID(26);
    CHECK(p != NULL && WORLDMAPBUILDER_GetUp(p) == p);
    CHECK(WORLDMAPBUILDER_FindByName(p->szName) == p);
    CHECK_EQ(WORLDMAPBUILDER_GetUp(WORLDMAPBUILDER_FindByMapID(46))->nMapID, 25);
    CHECK_EQ(WORLDMAPBUILDER_Add(3, 26, "again"), 0);
    CHECK_EQ(WORLDMAPBUILDER_Add(3, 9999, "new"), 1);
    CHECK_EQ(WORLDMAPBUILDER_LinkByMapID(9999, WORLDMAP_LEFT, 12345), 0);
    CHECK_EQ(WORLDMAPBUILDER_LinkByMapID(9999, 4, 26), 0);
    CHECK_EQ(WORLDMAPBUILDER_LinkByName("new", WORLDMAP_LEFT, p->szName), 1);
    /* the last map of that area (sic) */
    CHECK_EQ(WORLDMAPBUILDER_GetLeft(WORLDMAPBUILDER_FindByMapID(9999))->nMapID, 29);
    WORLDMAPBUILDER_Destroy();
    CHECK_EQ(WORLDMAPBUILDER_GetCount(), 0);
}

static void WritePicture(void)
{
    const char    *szPath = getenv("INOTIA_TEST_WORLDMAP_PNG");
    const int      w = GRP_nScreenWidth, h = GRP_nScreenHeight;
    unsigned char *pOut;

    if (szPath == NULL)
        return;
    pOut = malloc((size_t)w * h * 4);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const unsigned char *pRow = (const unsigned char *)GRP_GetFrameBufferPtr() + (size_t)y * GRP_nBPL;
            unsigned char       *q = pOut + ((size_t)y * w + x) * 4;
            int                  r, g, b;

            GRP_procGetRGBFromPixel(GRP_nBPP == 2 ? ((const uint16_t *)pRow)[x]
                                                  : (unsigned)((const uint64_t *)pRow)[x], &r, &g, &b);
            q[0] = (unsigned char)r, q[1] = (unsigned char)g, q[2] = (unsigned char)b, q[3] = 255;
        }
    }
    CHECK_EQ(screenshot_write(szPath, pOut, w, h, 0), 0);
    free(pOut);
}

static void FillBack(void)
{
    GRP_nColor = GRP_procGetPixelFromRGB(200, 180, 140);
    GRP_FillRect(0, 0, GRP_nScreenWidth, GRP_nScreenHeight);
}

static void Run(int nFrames)
{
    while (nFrames-- > 0) {
        Scene_Process_POPUP_SC_WORLDMAP();
        g_nGlobalFrame++;
    }
}

static void CheckScreen(void)
{
    static const int aKey[] = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN };
    int              nChecked = 0;

    STATE_fpResume = FillBack;
    MAP_nID = 30;
    Scene_Init_POPUP_SC_WORLDMAP();
    CHECK(g_psWorldmapBuilder != NULL && g_psWorldmapBuilder->nMapID == 30);
    Run(8);
    WritePicture();
    /* over the whole world: every area by each key */
    for (int i = 0; i < WORLDMAPBUILDER_GetCount(); i++) {
        for (int n = 0; n < WORLDMAP_LINK_COUNT; n++) {
            WORLDMAPNODE *p = WORLDMAPBUILDER_Find((uint64_t)i);

            g_psWorldmapBuilder = p;
            Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_KEYPRESS, aKey[n], 0);
            CHECK(g_psWorldmapBuilder == p->pLink[n]);
            while (MENUSTATEUTIL_ProcessSimpleMoveType(&g_sMoveType))
                ;
            CHECK(g_sMoveType.nX <= 0 && g_sMoveType.nX >= -79);
            CHECK(g_sMoveType.nY <= 0 && g_sMoveType.nY >= -187);
            nChecked++;
        }
    }
    printf("%d moves checked\n", nChecked);
    { /* the right arrow by touch: at (185, 95) of the panel at (0, 133) */
        TOUCHPOINT    point = { 185 + 27 + CalcResolutionWidth(), 133 + 95 + 27 + CalcResolutionHeight(), 0 };
        WORLDMAPNODE *p = WORLDMAPBUILDER_FindByMapID(26);

        g_psWorldmapBuilder = p;
        Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_PRESS, (intptr_t)&point, 0);
        CHECK(g_psWorldmapBuilder == p);
        Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_RELEASE, (intptr_t)&point, 0);
        CHECK(g_psWorldmapBuilder == WORLDMAPBUILDER_FindByMapID(42));
    }
    Scene_Terminate_POPUP_SC_WORLDMAP();
    CHECK_EQ(ControlObject_GetCount(InputLayer_GetMenu()), 0);
    CHECK_EQ(WORLDMAPBUILDER_GetCount(), 0);
}

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    InitGame();
    CheckMoveType();
    CheckTable();
    CheckScreen();
    return s_nFailed != 0 ? -1 : 0;
}

static void Scene_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = {0};
    char szPath[1024];
    FILE *f;
    int nResult;

    setvbuf(stdout, NULL, _IONBF, 0);
    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/i_worldmap.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 2;
    app.title = "test_worldmap";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    return s_nFailed != 0 ? 1 : nResult;
}
