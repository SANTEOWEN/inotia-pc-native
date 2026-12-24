/* cs_kernel.c - the CWrapperKernel lifecycle (the Java_..._CWrapperKernel_*
 * natives, without the JNI environment) and the Clet entry points the wrapper
 * calls into the game: startClet, DelegateCall_startClet, pauseClet,
 * resumeClet, destroyClet, handleCletEvent.
 *
 * The Android order is: nativeStart (GL ready) -> nativeStartClet (all start
 * locks released) -> nativeProcess per frame -> nativePauseClet /
 * nativeResumeClet on focus changes -> nativeDestroyClet -> nativeDestroy.
 * The PC main loop calls the same sequence (see main.c).
 *
 * The anti-tamper class Protection ran inside nativeStartClet/PauseClet/
 * ResumeClet/DestroyClet (root, speed-hack and memory-hack checks ending in
 * jShowDialogAndExit). It is left out on PC (docs/platform-layer.md B7), so
 * those natives keep only their Clet half. */
#include "cs_internal.h"
#include "cs_extern.h"

#include <string.h>

#define TAG "cs_kernel"

/* ---- Clet state (globals of the startClet module) ------------------------- */
CS_Timer g_MainTimer;           /* 0x2ea998: the 10 ms game tick (MainProcess) */
CS_Timer g_StartTimer;          /* 0x2ea978: the start-up staging timer */
int64_t g_StartCletCnt;         /* 0x2ea968: StartCletProcess stage */
unsigned char startClet_count;  /* 0x2ea970 */
int g_nPauseResumeFlag;         /* 0x2ea924 */

/* 0x0017fb50 size 188 */
void startClet(void)
{
    CS_ActiveUserSetLogged(0);
    CS_SetModuleOrientation(2);
    jSetOriginalSize(CS_knlGetRealScreenWidth(), CS_knlGetRealScreenHeight());
    OriginalDisplay_ConfigInfo(-1, &OriginalDisplay_Info);
    SGL_grpInitialize((void *)(intptr_t)OriginalDisplay_Info.nWidth,
                      (void *)(intptr_t)OriginalDisplay_Info.nHeight, NULL);
    MEM_Create();
    UTIL_GetUDID();
    UTIL_LoadPhoneNumber(UTIL_pPhoneNumber);
    APPINFO_Initialize();
    APPINFO_ApplyDisplay(); /* PORT: resolution and font */
    GRPX_ReSetClip();
    GMAELOADER_LanguageSetting();
    IMGSYS_LoadTitleImg();
    g_StartCletCnt = 0;
    variableinit();
    CS_knlDefTimer(&g_StartTimer, StartCletProcess);
    CS_knlSetTimer(&g_StartTimer, 100, NULL);
}

/* 0x0017fe20 size 168: the last StartCletProcess stage hands over to the
 * game's main loop timer. */
void DelegateCall_startClet(void)
{
    unsigned char count;

    CS_knlUnsetTimer(&g_MainTimer);
    count = startClet_count++;
    if (count != 0) return;
    POPUPSTATE_Create(5);
    UI_PopupProcessCreate();
    SecureVariableInit();
    UIPlay_CreateMiniMapMemory();
    STATE_Set(2);
    CHECKTIME_nCurrentTime = CS_knlCurrentTime();
    CHECKTIME_nLastInputTime = CHECKTIME_nCurrentTime;
    CS_knlDefTimer(&g_MainTimer, MainProcess);
    CS_knlSetTimer(&g_MainTimer, 10, NULL);
    HubSave_ProcessInitialize();
}

/* 0x0017fec8 size 12 */
void pauseClet(void) { ProcessPause(&g_nPauseResumeFlag); }

/* 0x0017fed4 size 192 */
void resumeClet(void)
{
    SGL_Androidresume();
    TouchHandle_ResetSelectedControl();
    if (g_nPauseResumeFlag == 1) {
        if (STATE_bNeedBGM()) {
            if ((unsigned)(STATE_nState - 3) < 2) {
                if (!POPUPSTATE_Exist()) SOUNDPLAY_MainMenu();
            } else if (SOUNDSYSTEM_bBGM) {
                SOUNDSYSTEMPorting_SetBGM(10);
            }
        }
        if (NW_bResumeFlag) {
            Network_PingObserver_Start();
            NW_bResumeFlag = 0;
        }
        KEY_SetActive();
        CS_knlSetTimer(&g_MainTimer, 10, NULL);
        g_nPauseResumeFlag--;
    }
    Flurry_Start();
}

/* 0x0017ff94 size 92 */
void destroyClet(void)
{
    C2S_HubUninitialize();
    POPUPSTATE_Destroy();
    InputLayer_Destroy();
    UI_PopupProcessDestroy();
    SOUNDSYSTEM_Stop();
    NOTIFIER_Destroy();
    SOUNDSYSTEM_RestoreKeyTone();
    InApp_Uninitialize();
    SecureVariableDestroy();
    TEXTINPUTSYSTEM_Destroy();
    UIPlay_DestroyMiniMapMemory();
    MEMORYTEXT_Destroy_Def();
    GAME_Destory();
    if (startClet_count != 0) startClet_count--;
}

/* 0x0017f528 size 52: pointer events (0x17..0x1a) switch the game to touch
 * input, key events (2, 3) to key input. */
void handleCletEvent(int type, intptr_t p1, intptr_t p2)
{
    if ((unsigned)type - 0x17u < 4) KEY_usingInputCategory = 1;
    else if ((unsigned)type - 2u < 2) KEY_usingInputCategory = 0;
    handleCletEventImpl(type, p1, p2);
}

/* ---- CWrapperKernel natives ------------------------------------------------- */

static unsigned char g_cletStarted;  /* DAT_00338f28 */
static unsigned char g_cletPaused;   /* DAT_00338f29 */

/* 0x00276440 size 364 */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStart(void)
{
    int renderer = jWD_GetRendererType();
    char version[15];

    TM_Initialize();
    __android_init();
    if (renderer == 0)
        RenderCoreInitialize((int)jWD_GetOriginalWidth(), (int)jWD_GetOriginalHeight(), 0);
    InitializeApp(0, 0, (int)jWD_GetDisplayWidth(), (int)jWD_GetDisplayHeight(),
                  (int)jWD_GetOriginalWidth(), (int)jWD_GetOriginalHeight(), 0, 0, (unsigned)renderer);
    if (renderer == 5)
        pactViewport(0, -1, (int)jWD_GetDisplayWidth(), (int)jWD_GetDisplayHeight() + 1);
    else if (renderer == 2)
        CS_grpBegin();
    /* (FindClass CWrapperKernel + NewGlobalRef: no Java on PC) */
    CS_knlSetVersion(1, jWD_GetAppVersion());
    version[0] = 0;
    CS_knlGetVersionString(0, version, sizeof version);
    CS_knlPrintk_Debug("Android Wrapper v%s %d", version, (int)jWD_GetDevelopmentRevision());
}

/* 0x002765ac / 0x002765b0 size 4: empty */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePause(void) {}
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResume(void) {}

/* 0x002766f8 size 212, without Protection */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStartClet(void)
{
    if (g_cletStarted & 1) return;
    g_cletStarted = 1;
    startClet();
}

/* 0x002766e0 size 24: one frame. ThreadProc delivered the NM_ network
 * layer's queued results; the PC layer's deferred answers (HTTP, Hub,
 * ActiveUser, IAP) take that slot. */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeProcess(void)
{
    jProcessEvent();
    TM_Run();
    cs_run_deferred();
}

/* 0x002767e0 size 152, without Protection */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePauseClet(void)
{
    if (g_cletStarted == 0 || (g_cletPaused & 1)) return;
    g_cletPaused = 1;
    pauseClet();
}

/* 0x0027688c size 216, without Protection */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResumeClet(void)
{
    if (g_cletStarted == 1 && g_cletPaused != 0) {
        g_cletPaused = 0;
        resumeClet();
    }
}

/* 0x00276978 size 132, without Protection */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroyClet(void)
{
    if (g_cletStarted == 1) {
        g_cletStarted = 0;
        destroyClet();
    }
}

/* 0x002765b4 size 300. The original also deleted texture.store (the
 * textureStore context-loss cache), which the PC build never writes. */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroy(void)
{
    NM_close_all();
    TM_Uninitialize();
    if (jWD_GetRendererType() == 0) RendercoreFinalize();
    else if (jWD_GetRendererType() == 2) CS_grpEnd();
}

/* 0x00276a10 size 104 */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeOnScreenSizeChanged(void)
{
    int renderer = jWD_GetRendererType();
    if (renderer == 5) {
        pactViewport(0, -1, (int)jWD_GetDisplayWidth(), (int)jWD_GetDisplayHeight() + 1);
    } else if (renderer == 2) {
        CS_grpEnd();
        CS_grpBegin();
    }
}

/* 0x00276a78 size 20 */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeSetSafeInsets(int left, int top, int right, int bottom)
{
    SGL_SetSafeInsets(left, top, right, bottom);
}

/* 0x00276a8c size 12 */
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeReapplyScreenSize(int width, int height)
{
    SGL_ReapplyScreenSize(width, height);
}

/* ---- CGameManager / CWrapperKernel up-calls --------------------------------- */

static int g_renderRequested;

/* CGameManager.requestRender: present after this frame. */
void jRequestRender(void) { g_renderRequested = 1; }

int cs_render_requested(int clear)
{
    int r = g_renderRequested;
    if (clear) g_renderRequested = 0;
    return r;
}

/* CGameManager.setDisplay(x, y, w, h): moved the GL view inside the device
 * layout. The PC window letterboxes the backbuffer itself (gles1_compat). */
void jSetDisplay(intptr_t x, intptr_t y, intptr_t w, intptr_t h)
{
    plat_log_debug(TAG, "setDisplay %d,%d %dx%d", (int)x, (int)y, (int)w, (int)h);
}

/* WrapperUserDefined.nativeExitCB: the exit dialog's "yes". */
void Java_com_com2us_wrapper_WrapperUserDefined_nativeExitCB(void) { CS_knlExit(0); }
