/* cs_extern.h - the game-side symbols the CS platform layer calls or reads
 * (the Clet lifecycle, the kernel entry points, the Hub state). They belong
 * to other modules (game logic, SGL/RenderCore/pact, textureStore, NM_*);
 * until those land, cs_fallback.c provides stand-ins (see there).
 *
 * Prototypes follow the call sites in libgame.so ("long" -> intptr_t). Where
 * another lane already published a prototype it is copied exactly
 * (SGL_* from src/game/sgl/sgl.h, OriginalDisplay_Info from sgl_extern.h). */
#ifndef INOTIA_CS_EXTERN_H
#define INOTIA_CS_EXTERN_H

#include <stdint.h>

#include "cs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- kernel / renderer start-up (nativeStart, nativeDestroy) -------------- */
void InitializeApp(intptr_t x, intptr_t y, int display_w, int display_h, int original_w,
                   int original_h, intptr_t unused, int flags, unsigned renderer_type);
void RenderCoreInitialize(int original_w, int original_h, int unused);
void RendercoreFinalize(void);
void pactViewport(int x, int y, int w, int h);
void NM_close_all(void);

/* ---- SGL (src/game/sgl) --------------------------------------------------- */
void SGL_grpInitialize(void *a0, void *a1, void *nativeWindow);
void SGL_ReapplyScreenSize(int width, int height);
void SGL_SetSafeInsets(int left, int top, int right, int bottom);
void SGL_Androidresume(void);

/* OriginalDisplay_ConfigInfo fills it; shorts at +2/+4 are the game's
 * logical width/height (layout from src/game/sgl/sgl_extern.h). */
typedef struct cs_OriginalDisplayInfo {
    short nUnknown0;
    short nWidth;
    short nHeight;
    short aUnknown6[5];
} cs_OriginalDisplayInfo;
extern cs_OriginalDisplayInfo OriginalDisplay_Info;
void OriginalDisplay_ConfigInfo(int which, cs_OriginalDisplayInfo *info);

/* ---- game start-up (startClet, DelegateCall_startClet) -------------------- */
void MEM_Create(void);
void UTIL_GetUDID(void);
void UTIL_LoadPhoneNumber(char *out);
extern char UTIL_pPhoneNumber[16];
void APPINFO_Initialize(void);
void GRPX_ReSetClip(void);
void GMAELOADER_LanguageSetting(void);
void IMGSYS_LoadTitleImg(void);
void variableinit(void);
void StartCletProcess(CS_Timer *timer, void *param);
void POPUPSTATE_Create(int count);
void UI_PopupProcessCreate(void);
void SecureVariableInit(void);
void UIPlay_CreateMiniMapMemory(void);
void STATE_Set(int state);
extern int64_t CHECKTIME_nCurrentTime;
extern int64_t CHECKTIME_nLastInputTime;
void MainProcess(CS_Timer *timer, void *param);
void HubSave_ProcessInitialize(void);

/* ---- pause / resume (pauseClet, resumeClet) ------------------------------- */
void ProcessPause(int *pause_resume_flag);
void TouchHandle_ResetSelectedControl(void);
unsigned char STATE_bNeedBGM(void);
extern int16_t STATE_nState;
unsigned char POPUPSTATE_Exist(void);
void SOUNDPLAY_MainMenu(void);
extern unsigned char SOUNDSYSTEM_bBGM;
void SOUNDSYSTEMPorting_SetBGM(int bgm);
extern unsigned char NW_bResumeFlag;
void Network_PingObserver_Start(void);
void KEY_SetActive(void);
void Flurry_Start(void);

/* ---- shutdown (destroyClet) ---------------------------------------------- */
void C2S_HubUninitialize(void);
void POPUPSTATE_Destroy(void);
void InputLayer_Destroy(void);
void UI_PopupProcessDestroy(void);
void SOUNDSYSTEM_Stop(void);
void NOTIFIER_Destroy(void);
void SOUNDSYSTEM_RestoreKeyTone(void);
void InApp_Uninitialize(void);
void SecureVariableDestroy(void);
void TEXTINPUTSYSTEM_Destroy(void);
void UIPlay_DestroyMiniMapMemory(void);
void MEMORYTEXT_Destroy_Def(void);
void GAME_Destory(void);

/* ---- input (handleCletEvent) ---------------------------------------------- */
extern int KEY_usingInputCategory;
void handleCletEventImpl(int type, intptr_t p1, intptr_t p2);

/* ---- Hub state (C2S) ------------------------------------------------------ */
extern unsigned char _isGuestUserLogined;

/* ---- the exit dialog's "yes" (WrapperUserDefined.nativeExitCB) ------------ */
/* (no foreign symbol: it calls CS_knlExit) */

#ifdef __cplusplus
}
#endif
#endif
