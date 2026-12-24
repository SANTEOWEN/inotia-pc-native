/* test_draw.c - sprite and animation drawing (src/game/draw) on the original
 * wrapped data.
 *
 *   test_draw --data RAW_DIR --frames 3 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". When INOTIA_TEST_SPLIT names the
 * split decoded assets, sprites drawn with SPR_Draw, SPR_DrawFlip,
 * SPR_DrawRotate and SPR_DrawEx are compared pixel by pixel with their PNGs.
 * With INOTIA_TEST_SCENE=title the scene is the title screen, with map<N> map
 * N with effects on it (after a check that scrolling gives the same picture as
 * a full paint), else a sheet of sprites. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/core/appinfo.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/exceldata.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/imgsys.h"
#include "game/draw/map_draw.h"
#include "game/draw/mappalette.h"
#include "game/draw/objviewpool.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/draw/title_draw.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "platform/core_os.h"
#include "platform/platform.h"
#include "game/sys/color.h"
#include "game/sys/memorytext.h"
#include "platform/vfs.h"
#include "test_char_systems.h"
#include "test_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* a private copy, as in src/game/sgl/image_decode.c */
#define STBI_ONLY_PNG
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#include "stb/stb_image.h"

#define TITLE_SPRITES 6

static int  s_nFailed;
static int  s_nPlayer, s_nMonster, s_nUI;
static int  s_bTitleScene;
static int  s_nMapScene = -1; /* INOTIA_TEST_SCENE=map<N> */
static SPR *s_pTitle; /* i_title.dat, version-1 headers */

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

static int FindPack(const char *szName)
{
    int i;

    for (i = 0; i < FILEPACK_nCount; i++) {
        const char *szFile = SNASYS_GetFileName(i);
        if (szFile != NULL && strcmp(szFile, szName) == 0)
            return i;
    }
    CHECK(!"pack found");
    return 0;
}

static int GetPixel(int x, int y)
{
    return *(const uint16_t *)(const void *)((const uint8_t *)GRP_GetFrameBufferPtr()
                                             + (ptrdiff_t)GRP_nBPL * y + (ptrdiff_t)GRP_nBPP * x);
}

/* The software frame buffer is 480x320 whatever the size of the screen. */
#define COMPARE_W 480
#define COMPARE_H 320
#define COMPARE_X 220
#define COMPARE_Y 170

/* Pixels of the frame buffer around (COMPARE_X, COMPARE_Y) that differ from the PNG
 * mirrored by nFlip and turned by nAngle (a multiple of 90) about the
 * sprite's origin. */
static int CompareSprite(const SPR *pSpr, const uint8_t *pPng, int nFlip, int nAngle, int nBack)
{
    int nBad = 0;
    int x, y;

    for (y = 0; y < COMPARE_H; y++) {
        for (x = 0; x < COMPARE_W; x++) {
            int dx = x - COMPARE_X;
            int dy = y - COMPARE_Y;
            int u = nAngle == 0 ? dx : nAngle == 90 ? dy : nAngle == 180 ? -dx : -dy;
            int v = nAngle == 0 ? dy : nAngle == 90 ? -dx : nAngle == 180 ? -dy : dx;
            int nExpected = nBack;

            u = pSpr->nOriginX + (nFlip & SPR_FLIP_X ? -u : u);
            v = pSpr->nOriginY + (nFlip & SPR_FLIP_Y ? -v : v);
            if (u >= 0 && u < pSpr->nWidth && v >= 0 && v < pSpr->nHeight) {
                const uint8_t *p = pPng + 4 * (v * pSpr->nWidth + u);
                if (p[3] != 0)
                    nExpected = (int)GRP_GetPixelFromRGB_565(p[0], p[1], p[2]);
            }
            nBad += GetPixel(x, y) != nExpected;
        }
    }
    return nBad;
}

static void ComparePack(const char *szSplit, const char *szName, int nPack, int nStep)
{
    static const struct {
        int nFlip, nAngle;
    } aCase[] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 0, 90 }, { 0, 180 }, { 0, 270 },
                  { 1, 90 }, { 2, 270 } };
    int nDrawn = 0;
    int nBadSprites = 0;
    int i;
    unsigned k;

    for (i = 0; i < SNASYS_GetSpriteCount(nPack); i += nStep) {
        const SPR *pSpr = SNASYS_GetSprite(nPack, i);
        char szPath[1024];
        uint8_t *pPng;
        int w, h, n;
        int nBad = 0;

        CHECK(pSpr != NULL);
        if (pSpr == NULL || (pSpr->nFlags & (SPR_FLAG_FIG | SPR_FLAG_EXT_PALETTE)))
            continue;
        snprintf(szPath, sizeof szPath, "%s/%s/%04d.png", szSplit, szName, i);
        pPng = stbi_load(szPath, &w, &h, &n, 4);
        if (pPng == NULL)
            continue;
        CHECK(w == pSpr->nWidth && h == pSpr->nHeight);
        if (w == pSpr->nWidth && h == pSpr->nHeight) {
            for (k = 0; k < sizeof aCase / sizeof aCase[0]; k++) {
                int nFlip = aCase[k].nFlip;
                int nAngle = aCase[k].nAngle;

                GRP_Clear(1, 2, 251);
                if (nAngle != 0)
                    SPR_DrawFlipRotate(pSpr, COMPARE_X, COMPARE_Y, nFlip, nAngle);
                else if (nFlip != 0)
                    SPR_DrawFlip(pSpr, COMPARE_X, COMPARE_Y, nFlip);
                else
                    SPR_Draw(pSpr, COMPARE_X, COMPARE_Y);
                nBad += CompareSprite(pSpr, pPng, nFlip, nAngle,
                                      (int)GRP_GetPixelFromRGB_565(1, 2, 251));
                /* the general transform at scale 100 must agree */
                GRP_Clear(1, 2, 251);
                SPR_DrawEx(pSpr, COMPARE_X, COMPARE_Y, nFlip, nAngle, 100);
                nBad += CompareSprite(pSpr, pPng, nFlip, nAngle,
                                      (int)GRP_GetPixelFromRGB_565(1, 2, 251));
            }
            nDrawn++;
        }
        stbi_image_free(pPng);
        if (nBad != 0 && nBadSprites++ < 5)
            fprintf(stderr, "%s sprite %d: %d pixels differ\n", szName, i, nBad);
    }
    printf("%s: %d sprites compared with their PNG, %d differ\n", szName, nDrawn, nBadSprites);
    CHECK(nDrawn > 0);
    CHECK(nBadSprites == 0);
}

/* i_title.dat is not in the FILEPACK and has the older sprite header with
 * u8 sizes, which SPR_Create does not read: widen it here. */
static void LoadTitleSprites(void)
{
    uint8_t *pPack = NULL;
    int nPackSize;
    int i;

    CHECK(RES_LoadToPool("i_title.dat", &pPack, &nPackSize) == 0);
    if (pPack == NULL)
        return;
    s_pTitle = (SPR *)MEM_Malloc(TITLE_SPRITES * sizeof(SPR));
    for (i = 0; i < TITLE_SPRITES; i++) {
        uint8_t *pData = NULL;
        uint8_t *pEntry;
        uint8_t bAllocated = 0;
        int nSize = 0;

        SPR_Initialize(&s_pTitle[i]);
        CHECK(SNASYS_LoadDataFromMemory(pPack, i, &pData, &nSize, &bAllocated));
        pEntry = (uint8_t *)malloc((size_t)nSize + 2);
        pEntry[0] = pData[0];
        pEntry[1] = pData[1];
        pEntry[2] = 0;
        pEntry[3] = pData[2];
        pEntry[4] = 0;
        memcpy(pEntry + 5, pData + 3, (size_t)nSize - 3);
        CHECK(SPR_Create(&s_pTitle[i], pEntry, nSize + 2));
        free(pEntry);
        if (bAllocated)
            MEM_Free(pData);
    }
    MEM_Free(pPack);
}

static void InitMap(void);

static int Scene_Init(void *user)
{
    const char *szSplit = getenv("INOTIA_TEST_SPLIT");
    const char *szScene = getenv("INOTIA_TEST_SCENE");
    int w, h;
    int i;
    (void)user;

    s_bTitleScene = szScene != NULL && strcmp(szScene, "title") == 0;
    if (szScene != NULL && strncmp(szScene, "map", 3) == 0)
        s_nMapScene = atoi(szScene + 3);
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    CHECK(GRP_Initialize());
    COLOR_Initialize();
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat"); /* file names */
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(SNASYS_Create());
    s_nPlayer = FindPack("i_player.dat");
    s_nMonster = FindPack("i_monster.dat");
    s_nUI = FindPack("i_ui_gamemenu.dat");
    SNASYS_CreateGroup(s_nPlayer);
    SNASYS_CreateGroup(s_nMonster);
    SNASYS_CreateGroup(s_nUI);
    LoadTitleSprites();
    IMGSYS_LoadTitleImg();
    CHECK(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_01) != NULL);
    CHECK(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_02) != NULL);

    if (s_nMapScene >= 0)
        InitMap();
    if (szSplit != NULL && *szSplit != '\0') {
        ComparePack(szSplit, "i_player", s_nPlayer, 41);
        ComparePack(szSplit, "i_monster", s_nMonster, 23);
        ComparePack(szSplit, "i_ui_gamemenu", s_nUI, 17);
    }
    return s_nFailed != 0 ? -1 : 0;
}

/* Costume entry nLook of every slot of an i_player animation; the palettes
 * of CHAR_* (one per slot) come from game data, here the first that fits. */
static void DrawPlayer(int nAnimation, int nKey, int x, int y, int nLook)
{
    int nCostume = SNASYS_GetOffset(s_nPlayer, SNASYS_TYPE_COSTUME);
    int nPalette = SNASYS_GetOffset(s_nPlayer, SNASYS_TYPE_PALETTE);
    SNAANI *pAni =
        SNASYS_GetAnimation(s_nPlayer, SNASYS_GetOffset(s_nPlayer, SNASYS_TYPE_ANIMATION) + nAnimation);
    SNAANIFRAME *pKey;
    SNAFRAME *pFrame;
    int i, k;

    CHECK(pAni != NULL);
    if (pAni == NULL)
        return;
    pKey = SNAANI_GetAniFrame(pAni, nKey % pAni->nFrames);
    pFrame = SNASYS_GetFrame(s_nPlayer, pKey->nFrameID);
    CHECK(pFrame != NULL);
    for (i = 0; pFrame != NULL && i < pFrame->nLayers; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        int nSprite = pLayer->nSpriteID;
        SPR *pSpr;

        if (pLayer->nFlags & SNAFRAMELAYER_COSTUME)
            nSprite = SNASYS_GetSpriteIDFromCostume(s_nPlayer, nCostume + (nSprite >> 8), nLook,
                                                    nSprite & 0xff);
        pSpr = nSprite < 0 ? NULL : SNASYS_GetSprite(s_nPlayer, nSprite);
        if (pSpr == NULL)
            continue;
        if (pSpr->nFlags & SPR_FLAG_EXT_PALETTE) {
            for (k = 0; k < 148; k++) {
                const SNAPAL *pPal = SNASYS_GetPalette(s_nPlayer, nPalette + k);
                if (pPal != NULL && pPal->nColors == SPR_COLOR_COUNT(pSpr)) {
                    SPR_SetPalette(pSpr, pPal->pColors);
                    break;
                }
            }
        }
        FRAMELAYER_Draw(pLayer, pSpr, x + pKey->nX, y + pKey->nY);
        SPR_ResetPalette(pSpr);
    }
}

/* The sprite scene, in the software frame buffer. */
static void DrawSprites(void)
{
    static int nTick;
    const SPR *pSpr;
    int nFrame = SNASYS_GetOffset(s_nMonster, SNASYS_TYPE_FRAME);
    int nAni = SNASYS_GetOffset(s_nMonster, SNASYS_TYPE_ANIMATION);
    int i;

    GRP_Clear(72, 80, 96);
    /* row 1: one sprite plain, flipped and turned in 45 degree steps */
    pSpr = SNASYS_GetSprite(s_nMonster, 39);
    SPR_Draw(pSpr, 20, 35);
    SPR_DrawFlip(pSpr, 60, 35, SPR_FLIP_X);
    SPR_DrawFlip(pSpr, 100, 35, SPR_FLIP_Y);
    for (i = 0; i < 8; i++)
        SPR_DrawRotate(pSpr, 150 + i * 42, 35, i * 45);
    /* row 2: scales, filters, a colour tone */
    pSpr = SNASYS_GetSprite(s_nMonster, 20);
    SPR_Draw(pSpr, 20, 95);
    SPR_DrawEx(pSpr, 80, 95, 0, 0, 200);
    SPR_DrawEx(pSpr, 150, 95, SPR_FLIP_X, 30, 150);
    GRP_AddAlpha(50);
    SPR_Draw(pSpr, 210, 95);
    GRP_RemoveFilter();
    GRP_AddFilter(GRP_FILTER_MULTIPLY);
    SPR_Draw(pSpr, 260, 95);
    GRP_RemoveFilter();
    GRP_AddFilter(GRP_FILTER_ADD);
    SPR_Draw(pSpr, 310, 95);
    GRP_RemoveFilter();
    GRP_AddColorTone(GRP_COLORTONE_GRAY, 0);
    SPR_Draw(pSpr, 360, 95);
    GRP_RemoveColorTone();
    /* row 3: multi-part frames: plain, mirrored, half transparent, layers
     * turned, and one with a turned layer */
    SNASYS_DrawFrame(s_nMonster, nFrame, 30, 160, 0, 100);
    SNASYS_DrawFrame(s_nMonster, nFrame, 80, 160, 1, 100);
    SNASYS_DrawFrame(s_nMonster, nFrame, 130, 160, 0, 50);
    SNASYS_DrawFrameTransmit(s_nMonster, nFrame, 180, 160, 90, 100, NULL);
    SNASYS_DrawFrame(s_nMonster, 1165, 250, 175, 0, 100);
    SNASYS_DrawFrame(s_nMonster, 1165, 320, 175, 1, 100);
    if (s_pTitle != NULL)
        SPR_Draw(&s_pTitle[1], 345, 115);
    /* row 4: animations, a new key every frame */
    for (i = 0; i < 5; i++) {
        int nKeys = SNASYS_GetFrameSize(s_nMonster, nAni + i * 9);
        SNASYS_DrawAnimationAsPaletteID(s_nMonster, nAni + i * 9, nTick % (nKeys ? nKeys : 1),
                                        40 + i * 60, 235, i & 1, -1);
    }
    /* row 5: i_player animations, dressed the way CHAR_* does it */
    for (i = 0; i < 6; i++)
        DrawPlayer(i * 5, nTick, 30 + i * 50, 305, i);
    SNASYS_DrawMani(s_nUI, SNASYS_GetOffset(s_nUI, SNASYS_TYPE_MANI), 0, 330, 255);
    nTick++;
}

/* The title screen: what STATE_DrawMainMenu shows behind its buttons. */
static void DrawTitle(void)
{
    DrawBackground_Title();
    GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_02), 600, 0,
                  IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_02, 0), GRPX_ALIGN_LEFT, SGL_DRAW_NORMAL, 0);
    DrawClouds_Title();
    TITLE_nFrame++;
    DrawTitle_Title();
}

/* Map s_nMapScene, scrolled there in steps, with effects and damage numbers. */
static void InitMap(void)
{
    int i;

    CHECK(RES_MoveToFileEx("i_tile.dat", 1));
    CHECK(RES_MoveToFileEx("i_mapfeature.dat", 1));
    MAPSYSTEM_Create();
    OBJVIEWPOOL_Create();
    test_create_char_systems();
    EFFECTSYSTEM_initialize();
    SNASYS_CreateGroup(7);
    SNASYS_CreateGroup(9);
    for (i = 0; i < MAPFEATUREINFOBASE_nRecordCount; i++) {
        const MAPFEATUREINFOBASE_Record *pInfo = MAPFEATUREINFOBASE_GET(i);

        CHECK(pInfo->nFilterParam == 0 || pInfo->nFilter != 0);
    }
    APPINFO_SetDefaultEnv();
    APPINFO_SetShadow(1);
    MAP_nID = -1;
    MAP_Load(s_nMapScene, 0);
    CHECK(MAP_nID == s_nMapScene);
    CHECK(MAP_pTileSprite != NULL);
}

/* Maps are shown a fifth larger than in menus; a small one lies in the middle. */
static void CheckScroll(void);
static void CheckFit(void)
{
    static const int16_t aMap[] = { 21, 24, 0, 48 };
    const int16_t nOldState = STATE_nState;
    int nFullW, nFullH;
    unsigned i;

    SGL_GetWorldFullSize(&nFullW, &nFullH);
    STATE_nState = STATE_GAME;
    for (i = 0; i < sizeof aMap / sizeof aMap[0]; i++) {
        MAP_Load(aMap[i], 1);
        CHECK(GRP_nDisplayW == nFullW * 5 / 6);
        CHECK(abs(GRP_nDisplayW * nFullH - GRP_nDisplayH * nFullW) < nFullW);
        CHECK(MAP_nW * 16 >= GRP_nDisplayW ||
              MAP_nDisplayBX == (GRP_nDisplayW - MAP_nW * 16) / 2);
        CHECK(MAP_nDisplayH == GRP_nDisplayH);
        CheckScroll();
        GRP_SetScreenSizeFull(); /* a menu */
        CHECK(GRP_nDisplayW == nFullW && GRP_nDisplayH == nFullH);
        MAP_FitDisplay();
        CHECK(GRP_nDisplayW == nFullW * 5 / 6);
    }
    STATE_nState = nOldState;
    MAP_Load(s_nMapScene, 1);
    CHECK(GRP_nDisplayW == nFullW);
}

/* Scrolling must give the same picture as painting everything. */
static void CheckScroll(void)
{
    static const int8_t aStep[][2] = {
        { 1, 0 }, { 0, 1 }, { -5, 3 }, { 17, -16 }, { -40, -33 }, { 100, 90 }, { -16, 16 }, { 7, -120 }
    };
    const size_t nBytes = (size_t)GRP_nScreenHeight * (size_t)GRP_nBPL;
    void *pScrolled = malloc(nBytes);
    unsigned i;

    MAP_SetFocus(MAP_nW * 8, MAP_nH * 8);
    MAP_DrawBase();
    for (i = 0; i < sizeof aStep / sizeof aStep[0]; i++) {
        MAP_SetFocus(MAP_nFocusX + aStep[i][0], MAP_nFocusY + aStep[i][1]);
        MAP_DrawBase();
        memcpy(pScrolled, CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer), nBytes);
        MAP_nPaintType = MAP_PAINT_ALL;
        MAP_DrawBase();
        if (memcmp(pScrolled, CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer), nBytes) != 0) {
            fprintf(stderr, "map %d: scroll step %u differs from a full paint\n", MAP_nID, i);
            s_nFailed++;
        }
    }
    free(pScrolled);
}

static int CountEffects(const EFFECT *pEffect)
{
    int nCount = 0;

    for (; pEffect != NULL; pEffect = pEffect->pNext)
        nCount++;
    return nCount;
}

static void DrawMap(void)
{
    static int nTick;
    int x, y;
    int i;

    if (nTick == 0) {
        CheckScroll();
        CheckFit();
        CHECK(CountEffects(EFFECTPOOL_pListPool) == EFFECTPOOL_SIZE);
    }
    MAP_SetFocus(MAP_nW * 8, MAP_nH * 8);
    x = MAP_nFocusX;
    y = MAP_nFocusY;
    if (nTick % 24 == 0) {
        for (i = 0; i < 6; i++)
            CHECK(EFFECTSYSTEM_AddEffectEx(i * 9, (int16_t)(x - 175 + i * 70), (int16_t)y, 0, i & 1));
        CHECK(EFFECTSYSTEM_AddDamage(EFFECTDAMAGE_NUMBER_1, 1234, (int16_t)(x - 60), (int16_t)(y + 70)));
        CHECK(EFFECTSYSTEM_AddDamage(EFFECTDAMAGE_NUMBER_3, 567, (int16_t)x, (int16_t)(y + 70)));
        CHECK(EFFECTSYSTEM_AddDamage(EFFECTDAMAGE_WORD, 0, (int16_t)(x + 60), (int16_t)(y + 70)));
    }
    MAP_DrawBase();
    EFFECTSYSTEM_DrawGround();
    MAP_DrawLayer();
    MAP_DrawTopLayer();
    EFFECTSYSTEM_DrawTop();
    EFFECTSYSTEM_Process();
    nTick++;
}

static void Scene_Update(void *user, double dt)
{
    (void)user;
    (void)dt;

    if (s_nMapScene >= 0)
        DrawMap();
    else if (!s_bTitleScene)
        DrawSprites();
    GRPX_Start(); /* shows the frame buffer and sets up the projection */
    if (s_bTitleScene)
        DrawTitle();
    GRPX_End();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = { 0 };
    char szPath[1024];
    FILE *f;
    int nResult;

    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_draw";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    return s_nFailed != 0 ? 1 : nResult;
}
