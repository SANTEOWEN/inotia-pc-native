/* test_worldmap.c - the world map (src/game/worldmap).
 *
 *   test_worldmap --data RAW_DIR --save DIR
 *
 * Checks the table of areas and the picture, opens the screen, walks over it by key and
 * by touch, looks for the picture on the display, and closes it. The screen is written to
 * the file named by INOTIA_TEST_WORLDMAP_PNG. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/menustateutil.h"
#include "game/core/util.h"
#include "game/hud/hud.h"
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
#include "game/worldmap/worldmap_picture.h"
#include "platform/gles1_compat.h"
#include "platform/cs/cs.h"
#include "platform/platform.h"
#include "platform/screenshot.h"
#include "test_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PICTURE_W     399
#define PICTURE_H     512
#define PICTURE_SCALE 122 /* percent: 640 - 2 * 7 pixels high */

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
    UI_PopupProcessCreate();
    POPUPSTATE_Create(5);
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

static void CheckPicture(void)
{
    const uint8_t *p;
    int            nLight = 0;
    int            x, y;

    CHECK(WORLDMAPPICTURE_Create());
    CHECK_EQ(WORLDMAPPICTURE_GetWidth(), PICTURE_W);
    CHECK_EQ(WORLDMAPPICTURE_GetHeight(), PICTURE_H);
    p = WORLDMAPPICTURE_GetPixels();
    for (int i = 0; i < PICTURE_W * PICTURE_H * WORLDMAPPICTURE_TEXELS * WORLDMAPPICTURE_TEXELS; i++) {
        if (p[i * 4 + 3] != 0xff) {
            CHECK(!"the picture has a hole");
            break;
        }
        nLight += p[i * 4] > 128;
    }
    CHECK(nLight > PICTURE_W * PICTURE_H * 2); /* half of it */
    /* every area of the table has a place, with room for the mark of the player */
    WORLDMAPBUILDER_Maker();
    for (int i = 0; i < WORLDMAPBUILDER_GetCount(); i++) {
        CHECK(WORLDMAPPICTURE_GetPlace(WORLDMAPBUILDER_Find((uint64_t)i)->nSprite, &x, &y));
        CHECK(x > 10 && x < PICTURE_W - 10 && y > 10 && y < PICTURE_H - 10);
    }
    WORLDMAPBUILDER_Destroy();
    CHECK(!WORLDMAPPICTURE_GetPlace(-1, &x, &y));
    CHECK(!WORLDMAPPICTURE_GetPlace(10, &x, &y)); /* in no area of the table */
    CHECK(!WORLDMAPPICTURE_GetPlace(WORLDMAP_SPRITE_COUNT, &x, &y));
    WORLDMAPPICTURE_Destroy();
    CHECK_EQ(WORLDMAPPICTURE_GetWidth(), 0);
}

/* What is on the display; to be freed. Rows from the bottom up. */
static unsigned char *ReadScreen(void)
{
    unsigned char *p = malloc((size_t)SGL_GetScreenWidth() * (size_t)SGL_GetScreenHeight() * 4);

    glReadPixels(0, 0, (int)SGL_GetScreenWidth(), (int)SGL_GetScreenHeight(), GL_RGBA,
                 GL_UNSIGNED_BYTE, p);
    return p;
}

/* The picture is in the middle of the display, at 640 - 2 * 7 pixels high: 122% */
static void CheckDisplay(void)
{
    const char    *szPath = getenv("INOTIA_TEST_WORLDMAP_PNG");
    const int      w = (int)SGL_GetScreenWidth(), h = (int)SGL_GetScreenHeight();
    const int      nLeft = (w - PICTURE_W * PICTURE_SCALE / 100) / 2, nTop = (h - PICTURE_H * PICTURE_SCALE / 100) / 2;
    const uint8_t *pPicture = WORLDMAPPICTURE_GetPixels();
    unsigned char *pScreen = ReadScreen();
    int            nPoints = 0, nLike = 0;

    CHECK_EQ(w, 960);
    CHECK_EQ(h, 640);
    for (int v = 10; v < PICTURE_H - 10; v += 7) {
        for (int u = 10; u < PICTURE_W - 10; u += 7) {
            const uint8_t *a = pPicture + (v * PICTURE_W * WORLDMAPPICTURE_TEXELS + u) * WORLDMAPPICTURE_TEXELS * 4;
            /* at the middle of the pixel */
            const uint8_t *b = pScreen + ((h - 1 - (nTop + (2 * v + 1) * PICTURE_SCALE / 200)) * w + nLeft +
                                         (2 * u + 1) * PICTURE_SCALE / 200) * 4;

            nPoints++;
            nLike += abs(a[0] - b[0]) < 48 && abs(a[1] - b[1]) < 48 && abs(a[2] - b[2]) < 48;
        }
    }
    printf("%d of %d points of the picture are on the display\n", nLike, nPoints);
    CHECK(nLike > nPoints * 9 / 10);
    if (szPath != NULL)
        CHECK_EQ(screenshot_write(szPath, pScreen, w, h, 1), 0);
    free(pScreen);
}

/* A touch at a place of the picture */
static void TouchPicture(int x, int y)
{
    TOUCHPOINT point = { (960 - PICTURE_W * PICTURE_SCALE / 100) / 2 + x * PICTURE_SCALE / 100,
                         (640 - PICTURE_H * PICTURE_SCALE / 100) / 2 + y * PICTURE_SCALE / 100, 0 };

    Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_PRESS, (intptr_t)&point, 0);
    Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_RELEASE, (intptr_t)&point, 0);
}

static int IsOpen(void)
{
    UI_PopupProcess();
    return POPUPSTATE_GetCurrentID() == POPUP_SC_WORLDMAP;
}

static void Open(void)
{
    UIPlay_CallWorldMap(NULL);
    CHECK(IsOpen());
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

/* In the game a map and its monsters leave little of the pool */
static void CheckFullPool(void)
{
    const size_t nLeft = 1 << 20;
    void        *pMap = MEM_Malloc(MEM_GetFreeMemory() - nLeft);

    CHECK(pMap != NULL);
    STATE_fpResume = FillBack;
    MAP_nID = 30;
    Open();
    CHECK_EQ(WORLDMAPPICTURE_GetWidth(), PICTURE_W);
    CHECK(g_psWorldmapBuilder != NULL);
    POPUPSTATE_Event(CONTROL_INPUT_KEYRELEASE, KEY_BACK, 0);
    CHECK(!IsOpen());
    MEM_Free(pMap);
}

static void CheckScreen(void)
{
    static const int aKey[] = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN };
    int              nChecked = 0;

    STATE_fpResume = FillBack;
    MAP_nID = 30;
    Open();
    CHECK(g_psWorldmapBuilder != NULL && g_psWorldmapBuilder->nMapID == 30);
    Run(8);
    CheckDisplay();
    /* over the whole world: every area by each key */
    for (int i = 0; i < WORLDMAPBUILDER_GetCount(); i++) {
        for (int n = 0; n < WORLDMAP_LINK_COUNT; n++) {
            WORLDMAPNODE *p = WORLDMAPBUILDER_Find((uint64_t)i);

            g_psWorldmapBuilder = p;
            Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_KEYPRESS, aKey[n], 0);
            CHECK(g_psWorldmapBuilder == p->pLink[n]);
            nChecked++;
        }
    }
    printf("%d moves checked\n", nChecked);
    { /* the right arrow by touch: at (167, 81) of the pad of 252 x 252 in the lower corner,
       * 70 x 90; the frame around the picture ends at 237 + 486 + 5 */
        TOUCHPOINT    point = { 728 + (960 - 728 - 252) / 2 + 167 + 35, 640 - 252 + 81 + 45, 0 };
        WORLDMAPNODE *p = WORLDMAPBUILDER_FindByMapID(26);

        g_psWorldmapBuilder = p;
        Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_PRESS, (intptr_t)&point, 0);
        CHECK(g_psWorldmapBuilder == p);
        Scene_Event_POPUP_SC_WORLDMAP(CONTROL_INPUT_RELEASE, (intptr_t)&point, 0);
        CHECK(g_psWorldmapBuilder == WORLDMAPBUILDER_FindByMapID(42));
    }
    TouchPicture(45, 185); /* the castle of Arnen */
    CHECK_EQ(g_psWorldmapBuilder->nMapID, 26);
    {
        int x, y;

        CHECK(WORLDMAPPICTURE_GetPlace(WORLDMAPBUILDER_FindByMapID(30)->nSprite, &x, &y));
        TouchPicture(x, y);
        CHECK(g_psWorldmapBuilder == WORLDMAPBUILDER_FindByMapID(30)); /* the first is map 0 */
    }
    /* Back and N close it when they are let go */
    POPUPSTATE_Event(CONTROL_INPUT_KEYPRESS, KEY_BACK, 0);
    CHECK(IsOpen());
    POPUPSTATE_Event(CONTROL_INPUT_KEYRELEASE, KEY_BACK, 0);
    CHECK(!IsOpen());
    Open();
    POPUPSTATE_Event(CONTROL_INPUT_KEYRELEASE, UIPLAY_KEY_WORLDMAP, 0);
    CHECK(!IsOpen());
    { /* the close button */
        TOUCHPOINT point = { 39, 49, 0 };

        Open();
        POPUPSTATE_Event(CONTROL_INPUT_PRESS, (intptr_t)&point, 0);
        POPUPSTATE_Event(CONTROL_INPUT_RELEASE, (intptr_t)&point, 0);
        CHECK(!IsOpen());
    }
    CHECK(!UIPopupMsg_bOn);
    CHECK_EQ(ControlObject_GetCount(InputLayer_GetMenu()), 0);
    { /* a map that is in no area: a message instead */
        int nMap = 0;

        WORLDMAPBUILDER_Maker();
        while (WORLDMAPBUILDER_FindByMapID(nMap) != NULL)
            nMap++;
        WORLDMAPBUILDER_Destroy();
        MAP_nID = nMap;
        UIPlay_CallWorldMap(NULL);
        CHECK(!IsOpen());
        CHECK(UIPopupMsg_bOn);
    }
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
    CheckPicture();
    CheckFullPool();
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
