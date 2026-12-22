/* The application shell under the Clet: InitializeApp and the screen sizes. */
#include "game/sys/app.h"

#include <stddef.h>

#include "game/core/map.h"
#include "game/sgl/csfb.h"
#include "game/sgl/csogl.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/state_extern.h"
#include "platform/cs/cs_grp.h"
#include "platform/cs/jni.h"

CS_DisplayInfo OriginalDisplay_Info; /* 0x2e0708 */

static int g_screenWidth;   /* 0x330b98: the display */
static int g_screenHeight;
static int g_fbWidth;       /* 0x3383c0: the size the wrapper was started with */
static int g_fbHeight;

static int s_bGooglePlayGamesPC = -1; /* 0x2d72dc: < 0 = not asked yet */

/* 0x232998 size 1652: installs the CS_grp backend. The ResourceManager,
 * LocaleInformation and ApplicationVersion singletons it created next belong
 * to the CS wrapper; on PC cs_asset.c, cs_hlp.c and cs_knl.c replace them. */
void InitializeApp(intptr_t nX, intptr_t nY, int nDisplayW, int nDisplayH, int nOriginalW,
                   int nOriginalH, intptr_t nUnused, int nFlags, unsigned nRendererType)
{
    intptr_t aOriginal[2], aDisplay[2];

    (void)nX;
    (void)nY;
    (void)nUnused;

    switch (nRendererType) {
    case RENDERER_FRAMEBUFFER:
    case RENDERER_FRAMEBUFFER_1:
        /* This backend has no grpSetClipping and no
         * grpCreateTextureDataFromSelfDecoder. */
#define USE_CSFB(name) __CS_##name = CSFB_##name
        USE_CSFB(grpInitialize);
        USE_CSFB(grpUninitialize);
        USE_CSFB(grpSetDeviceParam);
        USE_CSFB(grpSetDeviceRenderArea);
        USE_CSFB(grpGetDeviceRenderArea);
        USE_CSFB(GRP_GET_FRAME_BUFFER_POINTER);
        USE_CSFB(GRP_GET_FRAME_BUFFER_WIDTH);
        USE_CSFB(GRP_GET_FRAME_BUFFER_HEIGHT);
        USE_CSFB(GRP_GET_FRAME_BUFFER_BPL);
        USE_CSFB(GRP_GET_FRAME_BUFFER_BPP);
        USE_CSFB(GRP_GET_FRAME_BUFFER_ID);
        USE_CSFB(grpGetScreenFrameBuffer);
        USE_CSFB(grpCreateOffScreenFrameBuffer);
        USE_CSFB(grpDestroyOffScreenFrameBuffer);
        USE_CSFB(grpInitContext);
        USE_CSFB(grpSetContext);
        USE_CSFB(grpGetContext);
        USE_CSFB(grpGetPixelFromRGB);
        USE_CSFB(grpGetPixelFromRGBA);
        USE_CSFB(grpGetRGBFromPixel);
        USE_CSFB(grpPutPixel);
        USE_CSFB(grpDrawLine);
        USE_CSFB(grpDrawRect);
        USE_CSFB(grpFillRect);
        USE_CSFB(grpDrawPolygon);
        USE_CSFB(grpFillPolygon);
        USE_CSFB(grpCopyFrameBuffer);
        USE_CSFB(grpCopyArea);
        USE_CSFB(grpFlushLcd);
        USE_CSFB(grpGetDisplayInfo);
        USE_CSFB(grpGetFont);
        USE_CSFB(grpGetFontHeight);
        USE_CSFB(grpGetStringWidth);
        USE_CSFB(grpGetImageFrameBuffer);
        USE_CSFB(grpCreateImage);
        USE_CSFB(grpCreateImageEx);
        USE_CSFB(grpCreateImageWithFilename);
        USE_CSFB(grpDrawImage);
        USE_CSFB(grpDestroyImage);
        USE_CSFB(grpDrawString);
        USE_CSFB(grpGetImageProperty);
        USE_CSFB(grpFillRound);
        USE_CSFB(grpFillEllipse);
        USE_CSFB(grpFillRoundRect);
        USE_CSFB(grpDrawRound);
        USE_CSFB(grpDrawEllipse);
        USE_CSFB(grpDrawRoundRect);
        USE_CSFB(grpBegin);
        USE_CSFB(grpEnd);
        USE_CSFB(grpCreateMask);
        USE_CSFB(grpCreateImageFromMemory);
        USE_CSFB(grpCreateMaskFromMemory);
        USE_CSFB(grpDrawImageWithMask);
        USE_CSFB(grpDrawStringByUTF8);
        USE_CSFB(grpGetStringWidthByUTF8);
#undef USE_CSFB
        break;
    case RENDERER_OPENGL_2:
    case RENDERER_OPENGL_4:
    case RENDERER_OPENGL_5:
    case RENDERER_OPENGL_6:
#define USE_CSOGL(ret, name, params, args) __CS_##name = CSOGL_##name;
        CS_GRP_FUNCTIONS(USE_CSOGL)
#undef USE_CSOGL
        break;
    case RENDERER_NONE:
        break;
    default:
        return;
    }

    g_screenWidth = nDisplayW;
    g_screenHeight = nDisplayH;
    g_fbWidth = nOriginalW;
    g_fbHeight = nOriginalH;

    if (nRendererType != RENDERER_NONE) {
        aOriginal[0] = g_fbWidth;
        aOriginal[1] = g_fbHeight;
        aDisplay[0] = g_screenWidth;
        aDisplay[1] = g_screenHeight;
        CS_grpInitialize(aOriginal, aDisplay, 0, 0, 0, nFlags);
    }
}

/* 0x233490 size 112: see InitializeApp for the singletons */
void UninitializeApp(void)
{
    CS_grpUninitialize();
}

/* 0x233500 size 8 */
int DrawApp(void)
{
    return 1;
}

/* 0x17fff4 size 12 */
void APP_PROCESS(CS_Timer *pTimer, void *pParam)
{
    CS_knlSetTimer(pTimer, 10, pParam);
}

/* 0x17f034 size 44 */
int APP_IsGooglePlayGamesPC(void)
{
    if (s_bGooglePlayGamesPC < 0)
        s_bGooglePlayGamesPC = jIsGooglePlayGamesPC();
    return s_bGooglePlayGamesPC;
}

/* 0x233518 size 16 */
int GetScreenWidth(void)
{
    return g_screenWidth;
}

/* 0x233528 size 16 */
int GetScreenHeight(void)
{
    return g_screenHeight;
}

/* 0x12c630 size 20 */
int GetDeviceWidth(void)
{
    return (int)CS_knlGetScreenWidth();
}

/* 0x12c644 size 20 */
int GetDeviceHeight(void)
{
    return (int)CS_knlGetScreenHeight();
}

/* 0x14b18c size 132 */
void OriginalDisplay_ConfigInfo(int nWhich, CS_DisplayInfo *pInfo)
{
    int nDeviceW = GetDeviceWidth();

    pInfo->nWhich = (signed char)nWhich;
    if (nDeviceW < 800) {
        pInfo->nWidth = 480;
        pInfo->nHeight = 320;
    } else {
        pInfo->nWidth = 512;
        pInfo->nHeight = 341;
    }
    pInfo->fScale = 1.0f;
    pInfo->unk_c = 0;
}

/* 0x17f394 size 256: after the frame buffer was made again */
void Ino3_ReapplyWorldSize(void)
{
    CS_DisplayInfo info = { 0 };

    OriginalDisplay_ConfigInfo(-1, &info);
    if (SGL_GetWorldAllocWidth() > 0) {
        info.nWidth = (short)SGL_GetWorldAllocWidth();
        info.nHeight = (short)(SGL_GetWorldAllocWidth() * 640 / 960);
    }
    if (info.nWidth <= 0 || info.nHeight <= 0)
        return;
    if (SGL_GetWorldUsedWidth() == info.nWidth && SGL_GetWorldUsedHeight() == info.nHeight)
        return;
    if (!SGL_SetWorldUsedSize(info.nWidth, info.nHeight))
        return;
    OriginalDisplay_Info = info;
    if (GRP_ReapplyScreenSize())
        MAP_ReapplyDisplaySize();
}

/* 0x17f494 size 148 */
void Ino3_RelayoutForScreenChange(int nOldW, int nOldH, int nNewW, int nNewH, int bImmediate)
{
    if (nOldW < 1 || nOldH < 1 || nNewW < 1 || nNewH < 1)
        return;
    if (nOldW == nNewW && nOldH == nNewH)
        return;
    InputLayer_ClearSafeInsets();
    InputLayer_RelayoutForScreenSize(nOldW, nOldH, nNewW, nNewH);
    UIGameMenu_RealignBackButtons();
    if (bImmediate)
        UIGameMenu_RefreshForScreenChange();
    UIPopupMsg_RelayoutForScreenChange();
}
