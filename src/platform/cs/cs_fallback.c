/* cs_fallback.c - stand-ins for the foreign symbols in cs_extern.h, so the
 * CS layer and its lifecycle link and run before their owners land.
 *
 * NOT decompiled code. Each definition sits inside "#ifndef INOTIA_HAVE_<name>";
 * the build (cmake/inotia_cs_fallback.cmake) defines INOTIA_HAVE_<name> as soon
 * as another source file under src/ (other than a *fallback*.c) defines
 * <name>, so the real implementation always wins and this file shrinks to
 * nothing as the other modules land. With every fallback active the start-up
 * runs up to StartCletProcess and then idles on a black screen. */
#include "cs_internal.h"
#include "cs_extern.h"

/* Log that start-up reached a module that is not linked. */
static void missing(const char *what)
{
    plat_log_warn("cs_fallback", "%s is not linked yet (fallback)", what);
}


#ifndef INOTIA_HAVE_OriginalDisplay_Info
cs_OriginalDisplayInfo OriginalDisplay_Info;
#endif

#ifndef INOTIA_HAVE_UTIL_pPhoneNumber
char UTIL_pPhoneNumber[16];
#endif

#ifndef INOTIA_HAVE_CHECKTIME_nCurrentTime
int64_t CHECKTIME_nCurrentTime;
#endif

#ifndef INOTIA_HAVE_CHECKTIME_nLastInputTime
int64_t CHECKTIME_nLastInputTime;
#endif

#ifndef INOTIA_HAVE_STATE_nState
int16_t STATE_nState;
#endif

#ifndef INOTIA_HAVE_SOUNDSYSTEM_bBGM
unsigned char SOUNDSYSTEM_bBGM;
#endif

#ifndef INOTIA_HAVE_NW_bResumeFlag
unsigned char NW_bResumeFlag;
#endif

#ifndef INOTIA_HAVE_KEY_usingInputCategory
int KEY_usingInputCategory;
#endif

#ifndef INOTIA_HAVE__isGuestUserLogined
unsigned char _isGuestUserLogined;
#endif


#ifndef INOTIA_HAVE_InitializeApp
void InitializeApp(intptr_t x, intptr_t y, int display_w, int display_h, int original_w, int original_h, intptr_t unused, int flags, unsigned renderer_type)
{
    (void)x; (void)y; (void)display_w; (void)display_h; (void)original_w; (void)original_h; (void)unused; (void)flags; (void)renderer_type; missing("InitializeApp");
}
#endif

#ifndef INOTIA_HAVE_RenderCoreInitialize
void RenderCoreInitialize(int original_w, int original_h, int unused)
{
    (void)original_w; (void)original_h; (void)unused; missing("RenderCoreInitialize");
}
#endif

#ifndef INOTIA_HAVE_RendercoreFinalize
void RendercoreFinalize(void)
{}
#endif

#ifndef INOTIA_HAVE_pactViewport
void pactViewport(int x, int y, int w, int h)
{
    (void)x; (void)y; (void)w; (void)h;
}
#endif

#ifndef INOTIA_HAVE_NM_close_all
void NM_close_all(void)
{}
#endif

#ifndef INOTIA_HAVE___android_init
void __android_init(void)
{}
#endif

#ifndef INOTIA_HAVE_SGL_grpInitialize
void SGL_grpInitialize(void *a0, void *a1, void *nativeWindow)
{
    (void)a0; (void)a1; (void)nativeWindow; missing("SGL_grpInitialize");
}
#endif

#ifndef INOTIA_HAVE_SGL_ReapplyScreenSize
void SGL_ReapplyScreenSize(int width, int height)
{
    (void)width; (void)height;
}
#endif

#ifndef INOTIA_HAVE_SGL_SetSafeInsets
void SGL_SetSafeInsets(int left, int top, int right, int bottom)
{
    (void)left; (void)top; (void)right; (void)bottom;
}
#endif

#ifndef INOTIA_HAVE_SGL_Androidresume
void SGL_Androidresume(void)
{}
#endif

#ifndef INOTIA_HAVE_OriginalDisplay_ConfigInfo
void OriginalDisplay_ConfigInfo(int which, cs_OriginalDisplayInfo *info)
{
    (void)which;
    info->nWidth = (short)jWD_GetOriginalWidth();
    info->nHeight = (short)jWD_GetOriginalHeight();
}
#endif

#ifndef INOTIA_HAVE_MEM_Create
void MEM_Create(void)
{
    missing("MEM_Create (game code)");
}
#endif

#ifndef INOTIA_HAVE_UTIL_GetUDID
void UTIL_GetUDID(void)
{}
#endif

#ifndef INOTIA_HAVE_UTIL_LoadPhoneNumber
void UTIL_LoadPhoneNumber(char *out)
{
    (void)out;
}
#endif

#ifndef INOTIA_HAVE_APPINFO_Initialize
void APPINFO_Initialize(void)
{}
#endif

#ifndef INOTIA_HAVE_GRPX_ReSetClip
void GRPX_ReSetClip(void)
{}
#endif

#ifndef INOTIA_HAVE_GMAELOADER_LanguageSetting
void GMAELOADER_LanguageSetting(void)
{}
#endif

#ifndef INOTIA_HAVE_IMGSYS_LoadTitleImg
void IMGSYS_LoadTitleImg(void)
{}
#endif

#ifndef INOTIA_HAVE_variableinit
void variableinit(void)
{}
#endif

#ifndef INOTIA_HAVE_StartCletProcess
void StartCletProcess(CS_Timer *timer, void *param)
{
    (void)timer; (void)param; missing("StartCletProcess (game code; start-up stops here)");
}
#endif

#ifndef INOTIA_HAVE_POPUPSTATE_Create
void POPUPSTATE_Create(int count)
{
    (void)count;
}
#endif

#ifndef INOTIA_HAVE_UI_PopupProcessCreate
void UI_PopupProcessCreate(void)
{}
#endif

#ifndef INOTIA_HAVE_SecureVariableInit
void SecureVariableInit(void)
{}
#endif

#ifndef INOTIA_HAVE_UIPlay_CreateMiniMapMemory
void UIPlay_CreateMiniMapMemory(void)
{}
#endif

#ifndef INOTIA_HAVE_STATE_Set
void STATE_Set(int state)
{
    (void)state;
}
#endif

#ifndef INOTIA_HAVE_MainProcess
void MainProcess(CS_Timer *timer, void *param)
{
    (void)timer; (void)param;
}
#endif

#ifndef INOTIA_HAVE_HubSave_ProcessInitialize
void HubSave_ProcessInitialize(void)
{}
#endif

#ifndef INOTIA_HAVE_ProcessPause
void ProcessPause(int *pause_resume_flag)
{
    (*pause_resume_flag)++;
}
#endif

#ifndef INOTIA_HAVE_TouchHandle_ResetSelectedControl
void TouchHandle_ResetSelectedControl(void)
{}
#endif

#ifndef INOTIA_HAVE_STATE_bNeedBGM
unsigned char STATE_bNeedBGM(void)
{
    return 0;
}
#endif

#ifndef INOTIA_HAVE_POPUPSTATE_Exist
unsigned char POPUPSTATE_Exist(void)
{
    return 0;
}
#endif

#ifndef INOTIA_HAVE_SOUNDPLAY_MainMenu
void SOUNDPLAY_MainMenu(void)
{}
#endif

#ifndef INOTIA_HAVE_SOUNDSYSTEMPorting_SetBGM
void SOUNDSYSTEMPorting_SetBGM(int bgm)
{
    (void)bgm;
}
#endif

#ifndef INOTIA_HAVE_Network_PingObserver_Start
void Network_PingObserver_Start(void)
{}
#endif

#ifndef INOTIA_HAVE_KEY_SetActive
void KEY_SetActive(void)
{}
#endif

#ifndef INOTIA_HAVE_Flurry_Start
void Flurry_Start(void)
{}
#endif

#ifndef INOTIA_HAVE_C2S_HubUninitialize
void C2S_HubUninitialize(void)
{}
#endif

#ifndef INOTIA_HAVE_POPUPSTATE_Destroy
void POPUPSTATE_Destroy(void)
{}
#endif

#ifndef INOTIA_HAVE_InputLayer_Destroy
void InputLayer_Destroy(void)
{}
#endif

#ifndef INOTIA_HAVE_UI_PopupProcessDestroy
void UI_PopupProcessDestroy(void)
{}
#endif

#ifndef INOTIA_HAVE_SOUNDSYSTEM_Stop
void SOUNDSYSTEM_Stop(void)
{}
#endif

#ifndef INOTIA_HAVE_NOTIFIER_Destroy
void NOTIFIER_Destroy(void)
{}
#endif

#ifndef INOTIA_HAVE_SOUNDSYSTEM_RestoreKeyTone
void SOUNDSYSTEM_RestoreKeyTone(void)
{}
#endif

#ifndef INOTIA_HAVE_InApp_Uninitialize
void InApp_Uninitialize(void)
{}
#endif

#ifndef INOTIA_HAVE_SecureVariableDestroy
void SecureVariableDestroy(void)
{}
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_Destroy
void TEXTINPUTSYSTEM_Destroy(void)
{}
#endif

#ifndef INOTIA_HAVE_UIPlay_DestroyMiniMapMemory
void UIPlay_DestroyMiniMapMemory(void)
{}
#endif

#ifndef INOTIA_HAVE_MEMORYTEXT_Destroy_Def
void MEMORYTEXT_Destroy_Def(void)
{}
#endif

#ifndef INOTIA_HAVE_GAME_Destory
void GAME_Destory(void)
{}
#endif

#ifndef INOTIA_HAVE_handleCletEventImpl
void handleCletEventImpl(int type, intptr_t p1, intptr_t p2)
{
    (void)type; (void)p1; (void)p2;
}
#endif

/* Keeps "missing" referenced when every fallback is compiled out. */
void cs_fallback_touch(void) { (void)missing; }
