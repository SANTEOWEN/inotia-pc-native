/* GAMELOADER: data installation and loading. */
#include "game/state/gameloader.h"

#include <stddef.h>

#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/file.h"
#include "game/core/filepack.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/draw/gobj.h"
#include "game/draw/maptrash.h"
#include "game/monster/gensystem.h"
#include "game/monster/monsystem.h"
#include "game/event/event.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/state/state_extern.h"
#include "game/sys/language.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "platform/cs/cs.h"

#define TITLE_WIDTH  1200 /* the title picture */
#define TITLE_HEIGHT 640

#define INSTALL_MIN_SIZE 8 /* the trailer GAMELOADER_Install appends */

/* SYMBOLBASE rows (names invented) */
enum {
    SYMBOL_INSTALL_ERROR = 0x71,
    SYMBOL_INSTALLING = 0x7e,
    SYMBOL_LOADING = 0x80
};

/* INSTALLBASE flags (names invented) */
enum {
    INSTALL_UNWRAP = 1,
    INSTALL_TO_FILEPACK = 2
};

/* Parts of the title button image (names invented) */
enum {
    TITLEBUT_BAR_SPARK = 6,
    TITLEBUT_BAR_FRAME = 10,
    TITLEBUT_BAR_LEFT = 11,
    TITLEBUT_BAR_FILL = 12,
    TITLEBUT_BAR_RIGHT = 13
};

unsigned char GAMELOADER_bInstalled = 1;
char *GAMELOADER_pText;
int nFilePackIndex;
int nInstallIndex;
int GAMELOADER_nProgressCount;

static const char *GAMELOADER_GetSymbolText(int nSymbol)
{
    return MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText);
}

static const char *GAMELOADER_GetInstallFile(int nIndex)
{
    return MEMORYTEXT_GetText_E(INSTALLBASE_GET(nIndex)->nFileNameExpr);
}

/* Inlined at every call in the original. */
static void GAMELOADER_AdvanceProgress(void)
{
    GAMELOADER_nProgressCount++;
    GAMELOADER_FlushProgress(GAMELOADER_GetSymbolText(SYMBOL_LOADING), GAMELOADER_nProgressCount,
                             GAMELOADER_PROGRESS_MAX);
}

/* 0x1b0dec size 84 */
int GAMELOADER_ProcessPreLoad(void)
{
    EXCELDATA_Create();
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create_Def("memorytext_en.dat");
    GAMELOADER_pText = MEM_Malloc(256);
    if (GAMELOADER_pText == NULL)
        return 0;
    GAMELOADER_bInstalled = 0;
    return 1;
}

/* 0x1b0e40 size 188: the trailer (size, 0xff00ff00) marks a complete file */
int GAMELOADER_Install(const char *szFile, int bUnwrap)
{
    uint32_t nValue;
    int hFile;

    if (!RES_MoveToFileEx(szFile, bUnwrap))
        return 0;
    hFile = FILE_Open(szFile, 8, 1);
    if (hFile < 0)
        return 0;
    nValue = (uint32_t)FILE_GetSizeFromHandle(hFile);
    FILE_Seek(hFile, 0, 2);
    FILE_Write(hFile, &nValue, sizeof nValue);
    nValue = 0xff00ff00u;
    FILE_Write(hFile, &nValue, sizeof nValue);
    FILE_Close(hFile);
    return 1;
}

/* 0x1b0efc size 88 */
int GAMELOADER_CheckFile(const char *szFile)
{
    int hFile, nSize;

    if (szFile == NULL)
        return 1;
    hFile = FILE_Open(szFile, 1, 1);
    if (hFile < 0)
        return 1;
    nSize = FILE_GetSizeFromHandle(hFile);
    FILE_Close(hFile);
    return nSize < INSTALL_MIN_SIZE ? 2 : 0;
}

/* 0x1b0f54 size 12: bytes */
int GAMELOADER_GetInstallSize(void)
{
    return 0x3641c3;
}

/* 0x1b0f60 size 224 */
int GAMELOADER_CheckInstallAll(void)
{
    int i;

    if (!FILEPACK_Load())
        return 0;
    for (i = 0; i < INSTALLBASE_nRecordCount; i++) {
        if (INSTALLBASE_GET(i)->nFlags & INSTALL_TO_FILEPACK)
            continue;
        if (GAMELOADER_CheckFile(GAMELOADER_GetInstallFile(i)) != 0)
            return 0;
    }
    return 1;
}

/* 0x1b1040 size 240 */
void GAMELOADER_RemoveInstallFileAll(void)
{
    int i;

    for (i = 0; i < INSTALLBASE_nRecordCount; i++)
        CS_fsRemove(GAMELOADER_GetInstallFile(i), 1);
    FILEPACK_Remove();
}

/* PORT, name invented: size of the title picture in percent. It covers the whole
 * screen, cut off at the top and the bottom of a wide one; in the original it was
 * as high as the screen, with black beside it. */
int GAMELOADER_GetTitleScale(void)
{
    const int nByWidth = ((GetResolutionWidth() + 4) * 100 + TITLE_WIDTH - 1) / TITLE_WIDTH;
    const int nByHeight = (GetResolutionHeight() * 100 + TITLE_HEIGHT - 1) / TITLE_HEIGHT;

    return nByWidth > nByHeight ? nByWidth : nByHeight;
}

/* PORT, name invented: the two halves of the title picture (inlined twice in the
 * original) */
void GAMELOADER_DrawTitlePicture(void)
{
    static const struct {
        int nImage, nPart;
    } aHalf[2] = {
        { IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LEFT }, { IMGSYS_UI_TITLEMAIN_02, TITLEMAIN2_RIGHT }
    };
    const int nScale = GAMELOADER_GetTitleScale();
    const int nOverlap = nScale == 100 ? 0 : 2; /* scaled edges are not quite opaque */
    int i;

    GRPX_Scale = nScale;
    for (i = 0; i < 2; i++)
        GRPX_DrawPart(IMGSYS_GetGroup(aHalf[i].nImage),
                      GetResolutionWidth() / 2 + (i - 1) * (TITLE_WIDTH / 2 * nScale / 100 - nOverlap),
                      GetResolutionHeight() / 2 - TITLE_HEIGHT / 2 * nScale / 100,
                      IMGSYS_GetLoc(aHalf[i].nImage, aHalf[i].nPart), GRPX_ALIGN_LEFT, 1, 0);
    GRPX_Scale = 100;
}

/* PORT, name invented: where a point of the title picture's middle 960x640 lies on
 * the screen */
void GAMELOADER_PlaceOnTitle(int *pnX, int *pnY)
{
    const int nScale = GAMELOADER_GetTitleScale();

    *pnX = GetResolutionWidth() / 2 + (*pnX - 480) * nScale / 100;
    *pnY = GetResolutionHeight() / 2 + (*pnY - 320) * nScale / 100;
}

/* 0x1b1130 size 640: the title picture, the lights over it and the game's name */
void GAMELOADER_DrawBackGround(int bLights, int bLogo)
{
    int nCenterX = SGL_GetScreenWidth() / 2;
    int nCenterY = SGL_GetScreenHeight() / 2;
    int y;

    GAMELOADER_DrawTitlePicture();
    if (bLogo)
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_01), nCenterX - 1, nCenterY - 100,
                      IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LOGO), GRPX_ALIGN_CENTER, 1,
                      0);
    if (bLights)
        GAMELOADER_DrawBackGroundMore();
    if (bLogo) {
        y = nCenterY - 99 + IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LOGO)->nHeight / 2;
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_01), nCenterX - 14, y,
                      IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_SUBTITLE_LEFT),
                      GRPX_ALIGN_RIGHT, 1, 0);
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_01), nCenterX - 14, y,
                      IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_SUBTITLE_RIGHT),
                      GRPX_ALIGN_LEFT, 1, 0);
    }
}

/* 0x1b13b0 size 568: six turning lights; g_nGlobalCoolTimeCount moves them */
void GAMELOADER_DrawBackGroundMore(void)
{
    static const int aAlpha[20] = { /* 0xb3b10 */
        30, 35, 35, 40, 50, 60, 70, 80, 90, 90, 90, 80, 70, 60, 50, 40, 40, 35, 35, 30
    };
    static const struct {
        int x, y, nPart, nPhase;
    } aLight[6] = {
        { 236, 132, TITLEMAIN2_LIGHT_1, 3 },
        { 737, 104, TITLEMAIN2_LIGHT_1, 14 },
        { 199, 461, TITLEMAIN2_LIGHT_1, 18 },
        { 749, 472, TITLEMAIN2_LIGHT_1, 6 },
        { 161, 312, TITLEMAIN2_LIGHT_2, 12 },
        { 784, 284, TITLEMAIN2_LIGHT_2, 3 }
    };
    uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;
    int i;

    GRPX_Rotate = (intptr_t)(nTime % 360);
    for (i = 0; i < 6; i++) {
        int x = aLight[i].x;
        int y = aLight[i].y;

        GAMELOADER_PlaceOnTitle(&x, &y); /* PORT: always at 960x640 in the original */
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_02), x, y,
                      IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_02, aLight[i].nPart), GRPX_ALIGN_LEFT, 2,
                      aAlpha[(nTime / 2 + (unsigned)aLight[i].nPhase) % 20]);
    }
    GRPX_Rotate = 0;
}

/* 0x1b15e8 size 636 */
void GAMELOADER_DrawProgress(int x, int y, int nProgress, int nMax)
{
    int nImage = GetGroupTitleImgType();
    SGL_Texture *pTexture = IMGSYS_GetGroup(nImage);
    const GRPX_PART *pFill = IMGSYS_GetLoc(nImage, TITLEBUT_BAR_FILL);
    int xFill = x + 22;
    int nWidth;

    GRPX_DrawPart(pTexture, x, y, IMGSYS_GetLoc(nImage, TITLEBUT_BAR_FRAME), GRPX_ALIGN_LEFT, 1,
                  0);
    nWidth = pFill->nWidth;
    if (nProgress != nMax)
        nWidth = nMax != 0 ? nWidth * nProgress / nMax : 0;
    if (nWidth == 0)
        return;

    if (nProgress == nMax)
        GRPX_DrawPart(pTexture, xFill, y + 15, pFill, GRPX_ALIGN_LEFT, 1, 0);
    else
        GRPX_DrawPartEx(pTexture, xFill, y + 15, pFill->nSrcX, pFill->nSrcY, nWidth,
                        pFill->nHeight, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPart(pTexture, x + 15, y + 15, IMGSYS_GetLoc(nImage, TITLEBUT_BAR_LEFT),
                  GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPart(pTexture, xFill + nWidth, y + 15, IMGSYS_GetLoc(nImage, TITLEBUT_BAR_RIGHT),
                  GRPX_ALIGN_LEFT, 1, 0);
    if (nProgress != nMax)
        GRPX_Scale = nProgress % 5 * 10 + 60; /* the spark pulses */
    GRPX_DrawPart(pTexture, xFill + nWidth, y + 20, IMGSYS_GetLoc(nImage, TITLEBUT_BAR_SPARK),
                  GRPX_ALIGN_LEFT, 2, 0);
    if (nProgress != nMax)
        GRPX_Scale = 100;
}

/* 0x1b1864 size 12 */
SGL_Texture *GAMELOADER_LOGO(void)
{
    return GRPX_LoadImage("Default.png");
}

/* 0x1b1870 size 12 */
SGL_Texture *GAMELOADER_GRP(void)
{
    return GRPX_LoadImage("GRB.png");
}

static int GAMELOADER_GetBarX(void)
{
    return (SGL_GetScreenWidth() - 682) / 2;
}

static int GAMELOADER_GetBarY(void)
{
    return SGL_GetScreenHeight() - CalcResolutionHeight() - 115;
}

/* 0x1b187c size 120 */
void GAMELOADER_FlushProgress(const char *szText, int nProgress, int nMax)
{
    (void)szText;
    GRPX_Start();
    GAMELOADER_DrawBackGround(1, 1);
    if (nProgress != -1)
        GAMELOADER_DrawProgress(GAMELOADER_GetBarX(), GAMELOADER_GetBarY(), nProgress, nMax);
    GRPX_End();
}

/* 0x1b18f4 size 680: step 1 creates the file pack, step n + 2 installs
 * INSTALLBASE row n, the step after the last starts the load phase */
int GAMELOADER_ProcessInstall(int nStep)
{
    int nIndex = nStep - 2;
    int bInstalled;

    if (GAMELOADER_bInstalled)
        return 1;
    if (nStep == 1) {
        GRP_Clear(0, 0, 0);
        GAMELOADER_FlushProgress(NULL, 0, INSTALLBASE_nRecordCount);
        return FILEPACK_Create();
    }

    if (nIndex >= INSTALLBASE_nRecordCount) {
        FILEPACK_CreateComplete();
        if (FILEPACK_Load()) {
            INITSTATE_nState = INITSTATE_LOAD;
            installcount = -1;
            return 1;
        }
        if (GAMELOADER_pText != NULL)
            CS_knlSprintk(GAMELOADER_pText, "ERROR");
        return 0;
    }

    /* the original reads the row before the table at step 0, which does not
     * occur: installcount is 1 when the install phase starts */
    if (INSTALLBASE_GET(nIndex)->nFlags & INSTALL_TO_FILEPACK)
        bInstalled = FILEPACK_Install(nFilePackIndex++);
    else
        bInstalled = GAMELOADER_Install(GAMELOADER_GetInstallFile(nIndex),
                                        INSTALLBASE_GET(nIndex)->nFlags & INSTALL_UNWRAP);
    if (!bInstalled) {
        if (GAMELOADER_pText != NULL)
            CS_knlSprintk(GAMELOADER_pText, GAMELOADER_GetSymbolText(SYMBOL_INSTALL_ERROR),
                          nIndex);
        return 0;
    }
    nInstallIndex++;
    GAMELOADER_FlushProgress(GAMELOADER_GetSymbolText(SYMBOL_INSTALLING), nInstallIndex,
                             INSTALLBASE_nRecordCount);
    return 1;
}

/* 0x1b1b9c size 968: one step per frame, chosen by installcount */
void GAMELOADER_ProcessLoad(void)
{
    int nPack;

    GRP_Clear(0, 0, 0);
    if (installcount == 0) {
        GRPX_Start();
        GAMELOADER_DrawBackGround(1, 1);
        GRPX_DrawPart(IMGSYS_GetGroup(GetGroupTitleImgType()), GAMELOADER_GetBarX(),
                      GAMELOADER_GetBarY(),
                      IMGSYS_GetLoc(GetGroupTitleImgType(), TITLEBUT_BAR_FRAME), GRPX_ALIGN_LEFT,
                      1, 0);
        GRPX_End();
        SNASYS_Create();
        return;
    }
    if (installcount <= SNASYS_PACK_MAX) {
        nPack = installcount - 1;
        SGRP_Initialize(&SNASYS_groupSprite[nPack]);
        SGRP_Initialize(&SNASYS_groupFrame[nPack]);
        SGRP_Initialize(&SNASYS_groupAnimation[nPack]);
        SGRP_Initialize(&SNASYS_groupCostume[nPack]);
        SNASYS_CreateGroup(nPack);
        GAMELOADER_AdvanceProgress();
        return;
    }

    switch (installcount) {
    case 15:
        IMGFONT_Create();
        break;
    case 16:
        OBJVIEWPOOL_Create();
        break;
    case 17:
        CHARSYSTEM_Create();
        break;
    case 18:
        MAPSYSTEM_Create();
        ACTSYSTEM_Create();
        break;
    case 19:
        ITEMSYSTEM_Create();
        break;
    case 20:
        BUFFSYSTEM_Create();
        break;
    case 21:
        HATESYSTEM_Create();
        PATHPOOL_Create();
        break;
    case 22:
        CHARSTATEPOOL_Create();
        break;
    case 23:
        EFFECTSYSTEM_Create();
        break;
    case 24:
        MONSYSTEM_Create();
        GOBJSYSTEM_Create();
        break;
    case 25:
        ASSYSTEM_Create();
        EVTSYSTEM_Create();
        break;
    case 26:
        QUESTSYSTEM_Create();
        break;
    case 27:
        NPCSYSTEM_Create();
        INSTANTMSGSYSTEM_Create();
        break;
    case 28:
        TEXTINPUTSYSTEM_Create();
        POS_Initialize();
        GENSYSTEM_Create();
        CHARLOCSYSTEM_Create();
        MAPTRASHSYSTEM_Create();
        NAMEHIDESYSTEM_Create();
        DROPSYSTEM_Create();
        PLAYUI_Create();
        TEXTCTRLSYSTEM2_Create();
        MERCENARYGROUPSKILLSYSTEM_Initialize();
        UIDesc_Init();
        UIPopupMsg_Init();
        break;
    case 29:
        SOUNDSYSTEM_Create(&GAMELOADER_nProgressCount);
        GAMELOADER_nProgressCount += 13;
        GAMELOADER_FlushProgress(GAMELOADER_GetSymbolText(SYMBOL_LOADING),
                                 GAMELOADER_nProgressCount, GAMELOADER_PROGRESS_MAX);
        return;
    case 30:
        IMGSYS_LoadPreImg(&GAMELOADER_nProgressCount);
        return;
    case 31:
        GMAELOADER_LanguageLoad(GetConfigLanguage(), 1);
        break;
    default:
        INITSTATE_nState = INITSTATE_DONE;
        GRP_Clear(0, 0, 0);
        return;
    }
    GAMELOADER_AdvanceProgress();
}

/* 0x1b1f64 size 2384 */
void GMAELOADER_LanguageLoad(int nLanguage, int bShowProgress)
{
    static const struct {
        const char *szText;
        int nButtonImage; /* the first of BUTTON_IMAGES */
    } aLanguage[LANGUAGE_COUNT] = {
        [LANGUAGE_ENGLISH] = { "memorytext_en.dat", IMGSYS_UI_BUT_ENG_001 },
        [LANGUAGE_KOREAN] = { "memorytext.dat", IMGSYS_UI_BUT_KOR_001 },
        [LANGUAGE_CHINESE_SIMPLIFIED] = { "memorytext_zhhans.dat", IMGSYS_UI_BUT_CN_S_001 },
        [LANGUAGE_CHINESE_TRADITIONAL] = { "memorytext_zhhant.dat", IMGSYS_UI_BUT_CN_T_001 },
        [LANGUAGE_JAPANESE] = { "memorytext_jp.dat", IMGSYS_UI_BUT_JP_001 },
        [LANGUAGE_FRENCH] = { "memorytext_fr.dat", IMGSYS_UI_BUT_FRA_001 },
        [LANGUAGE_GERMAN] = { "memorytext_de.dat", IMGSYS_UI_BUT_GER_001 }
    };
    enum { BUTTON_IMAGES = 5 };
    int i, nFirst;

    if (nLanguage < 0 || nLanguage >= LANGUAGE_COUNT)
        nLanguage = LANGUAGE_ENGLISH;
    MEMORYTEXT_Destroy();
    MEMORYTEXT_Create(aLanguage[nLanguage].szText);
    if (bShowProgress)
        GAMELOADER_AdvanceProgress();
    IMGSYS_UnitUnload((unsigned)GetGroupTitleImgType());
    IMGSYS_UnitLoad((unsigned)GetGroupTitleImgType());
    if (bShowProgress)
        GAMELOADER_AdvanceProgress();

    for (i = IMGSYS_UI_BUT_ENG_001; i <= IMGSYS_UI_BUT_GER_005; i++)
        IMGSYS_UnitUnload((unsigned)i);
    nFirst = aLanguage[nLanguage].nButtonImage;
    for (i = 0; i < BUTTON_IMAGES; i++) {
        IMGSYS_UnitLoad((unsigned)(nFirst + i));
        if (bShowProgress && (i & 1) == 0)
            GAMELOADER_AdvanceProgress();
    }
    for (i = 0; i < BUTTON_IMAGES; i++)
        UI_SetButtonImgGroup(i, nFirst + i);
    if (bShowProgress)
        GAMELOADER_AdvanceProgress();
}

/* 0x1b2e94 size 80: at start-up, before anything is loaded */
void GMAELOADER_LanguageSetting(void)
{
    int nLanguage = APPINFO_GetLang();

    if (nLanguage == LANGUAGE_UNSET) {
        nLanguage = Extend_GetConfigLanguage();
        APPINFO_SetLang(nLanguage);
        APPINFO_SaveEnv();
    }
    SetConfigLanguage((unsigned)nLanguage);
    SGL_SetLanguage(nLanguage);
}

/* 0x1b2ee4 size 68 */
void GMAELOADER_SetLanguage(unsigned nLanguage)
{
    int nNew = nLanguage < LANGUAGE_COUNT ? (int)nLanguage : LANGUAGE_ENGLISH;

    APPINFO_SetLang(nNew);
    APPINFO_SaveEnv();
    SetConfigLanguage((unsigned)nNew);
    SGL_SetLanguage(nNew);
    GMAELOADER_LanguageLoad(nNew, 0);
}
