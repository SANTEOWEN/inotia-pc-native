/* jni.h - the native side of the original Java bridge (j*, juic*, jnet*,
 * jWD_*), reimplemented without Java. Names are the exported ones from
 * libgame.so; a few were C++-mangled in the original (jAlertPopup,
 * jGetStringFromXml[Ex], jGetCC_MD5, jGetSHA256Hash, jGetSerialNo,
 * jGetAppPackageName, jgetMediaPath, jMemory_*) and are plain C here.
 *
 * What each Java method did, and what replaces it on PC, is listed in
 * docs/jni-calls.tsv. */
#ifndef INOTIA_CS_JNI_H
#define INOTIA_CS_JNI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- CWrapperData (jWD_*): the static config block ----------------------- */
const char *jWD_GetAssetFolderName(void);
int  jWD_GetRendererType(void);
int  jWD_GetEventType(void);
int  jWD_GetInterpolateType(void);
unsigned char jWD_GetIsTerminateIfCracked(void);
int  jWD_GetMemoryHackCheckType(void);
unsigned char jWD_GetUseSelfTextureCache(void);
intptr_t jWD_GetOriginalWidth(void);
intptr_t jWD_GetOriginalHeight(void);
intptr_t jWD_GetDisplayWidth(void);
intptr_t jWD_GetDisplayHeight(void);
intptr_t jWD_GetDeviceWidth(void);
intptr_t jWD_GetDeviceHeight(void);
intptr_t jWD_GetDevelopmentRevision(void);
uint32_t jWD_GetAppVersion(void);
void getWrapperData(void *wrapper_data);
void jSetDataFromNative(void);

/* ---- JNI plumbing that has no PC meaning (kept as no-ops) ----------------- */
void *jGetEnv(void);
void *jGetJavaVM(void);
void *getEnv(void);
void *getJavaVM(void);
void  preventOptimizationJWrapper(void);
void  user_setClass(void);
void  user_JNI_OnLoad(void);
void  jEventHandlerInitialize(void *env);   void jEventHandlerFinalize(void *env);
void  jFontInitialize(void *env);           void jFontFinalize(void *env);
void  jFunctionTaskRunnerInitialize(void *env); void jFunctionTaskRunnerFinalize(void *env);
void  jGameManagerInitialize(void *env);    void jGameManagerFinalize(void *env);
void  jHttpManagerInitialize(void *env);    void jHttpManagerFinalize(void *env);
void  jSensorInitialize(void *env);         void jSensorFinalize(void *env);
void  jSoundManagerInitialize(void *env);   void jSoundManagerFinalize(void *env);
void  jTextInputInitialize(void *env);      void jTextInputFinalize(void *env);
void  jUserDefinedInitialize(void *env);    void jUserDefinedFinalize(void *env);
void  jUserInputInitialize(void *env);      void jUserInputFinalize(void *env);
void  jUtilityInitialize(void *env);        void jUtilityFinalize(void *env);
char *jbyteArrayTocstr(void *env, void *array, int *len_out);
void *cstrTojbyteArray(void *env, const char *s, int len);
char *jstringToCharForMercury(void *env, void *jstr);

/* ---- device / identity (stable fake values on PC) ------------------------ */
const char *jGetPackageName(void);
const char *jGetAppPackageName(char *out);
const char *jGetUserDir(void);
const char *jGetApkFilePath(void);
const char *jgetMediaPath(void);
int  jGetLanguage(char *out, int out_size);
int  jGetCountry(char *out, int out_size);
int  jGetInitialLanguage(char *out, int out_size);
int  jGetInitialCountry(char *out, int out_size);
int  jGetDeviceId(char *out, int out_size);
int  jGetPhoneNumber(char *out, int out_size);
int  jGetMIN(char *out, int out_size);
int  jGetMacAddress(char *out, int out_size);
int  jGetNonModifiedMacAddress(char *out, int out_size);
int  jGetCom2usUDID(char *out, int out_size);
int  jGetDeviceModel(char *out, int out_size);
int  jGetSystemVersion(char *out, int out_size);
int  jGetSerialNo(char *out);
int  jGetCarrier(void);
int  jGetCC(void);
int  jGetActiveNetwork(void);
int  jGetActiveAirplaneMode(void);
int  jGetRoaming(void);
int  jIsActiveUsim(void);
int  jIsGooglePlayGamesPC(void);
int  jGetNativeAvailableMemory(void);
intptr_t jMemory_getMaxMemory(void);
intptr_t jMemory_getTotalMemory(void);
intptr_t jMemory_getFreeMemory(void);
intptr_t jMemory_getAllocMemory(void);
intptr_t jMemory_getNativeTotalMemory(void);
intptr_t jMemory_getNativeAllocMemory(void);
intptr_t jMemory_getNativeFreeMemory(void);
intptr_t jMemory_getNativeMaxMemory(void);
/* constants of the old WIPI port layer, all 0 in the binary */
intptr_t jGetVersionMajor(void);  intptr_t jGetVersionMinor1(void);  intptr_t jGetVersionMinor2(void);
intptr_t jGetVersionPackageMajor(void); intptr_t jGetVersionPackageMinor1(void); intptr_t jGetVersionPackageMinor2(void);
intptr_t jGetPackageCode(void);   intptr_t jGetPackageServerName(void); intptr_t jGetPackageServerPort(void);
intptr_t jGetPlatform(void);      intptr_t jGetRenderer(void);  intptr_t jGetBPP(void);
intptr_t jGetUseNEAREST(void);    intptr_t jGetViewportAlign(void); intptr_t jGetEventType(void);
intptr_t jGetUserHubModule(void); intptr_t jGetAdditionalDownload(void); intptr_t jGetMemoryHackCheckType(void);
intptr_t jGetSoundNum(void);      intptr_t jUse_GXG_gateway(void);
int  jGetOriginalWidth(void);
int  jGetOriginalHeight(void);

/* ---- hashing --------------------------------------------------------------- */
void jGenerateHash(const void *data, int len, unsigned char out[16], const char *algorithm);
void jGetCC_MD5(const char *text, char *out_hex33);
unsigned jGetSHA256Hash(const char *text, char *out_hex65);

/* ---- key/value app properties (SharedPreferences "AppProperty") ---------- */
char *jGetAppProperty(const char *key);          /* CS_knlCalloc'd copy or NULL */
void  jSetAppProperty(const char *key, const char *value);
void  jRemoveAppProperty(const char *key);

/* ---- localized strings from res/xml/<file>.xml ---------------------------- */
const char *jGetStringFromXml(const char *file, const char *key);
const char *jGetStringFromXmlEx(const char *file, const char *key, int index);

/* ---- assets ---------------------------------------------------------------- */
int  jGetFileDescriptorFromAsset(const char *name, int32_t out_offset_length[2], int close_after);
intptr_t jGetFileDescriptor(const char *name, int32_t out_offset_length[2]);
void jCloseFileDescriptor(const char *name);
void jCloseFileDescriptorAll(void);

/* ---- display / kernel ------------------------------------------------------ */
void jSetOriginalSize(intptr_t real_w, intptr_t real_h);
void jSetDisplay(intptr_t x, intptr_t y, intptr_t w, intptr_t h);
void jRequestRender(void);
void jOnExitApplication(void);
void jProcessEvent(void);
void jRun(void);
void jGetSensor(void);
intptr_t jGetCurrentTouchCount(void);
void jStartVibrate(intptr_t ms);
void jStopVibrate(void);

/* ---- dialogs / UI ---------------------------------------------------------- */
void jAlertPopup(const char *title, const char *message, int kind);
void sns_alertPopup(const unsigned char *title, const char *message);
void jExitPopup(const char *title, const char *message, const char *buttons_pipe_separated);
void jShowDialogAndExit(intptr_t reason);
void jShowLoadDialog(int show_cancel);
void jDismissLoadDialog(void);
void jOpenActivity(void);
void jCloseActivity(void);
intptr_t jWebView(const char *url, intptr_t w, intptr_t h);
void jGotoURL(const char *url);
void jGotoPLUS(intptr_t which);
void jGotoMoreGame(void);
intptr_t jShortcut(unsigned type, const char *target);
void jRequestNotice(void);

/* ---- statistics (Flurry: class absent from the APK, no-ops) -------------- */
void jFlurryStart(const char *key, int mode);
void jFlurrySend(const char *event, const char *key, const char *value);
void jFlurrySetAge(intptr_t age);
void jFlurrySetGender(int gender);
void jFlurryEnd(void);

/* ---- fonts (CFont/CSGLFont replacement, stb_truetype) --------------------- */
uint32_t *jGetPixelBufferPointer(void);
intptr_t jGetTextWidth(void);
intptr_t jGetTextHeight(void);
intptr_t jGetScaleFactor(void);
intptr_t jGetStringWidth(const char *text, int len, int size, int style);
intptr_t jDrawText(const char *text, int len, int size, int style);
intptr_t jDrawTextEx(const char *text, int len, int size, int style, int *start_index);
intptr_t jGetStringWidthHeightInRect(const char *text, int len, int size, int style, int rect_w,
                                     int *out_w, int *out_h, int wrap_mode);
intptr_t jDrawTextInRect(const char *text, int len, int size, int style, int align, int rect_w,
                         int wrap_mode);
/* PC: font file selection (see docs/platform-cs.md). */
int  cs_font_init(const char *font_path);
void cs_font_shutdown(void);
enum { CS_FONT_SILVER, CS_FONT_ORIGINAL, CS_FONT_SYSTEM };
void cs_font_choose(int kind);
int cs_font_has(int kind); /* 0: there is no such file */
int  cs_font_has_glyph(uint32_t c); /* in one of the fonts */

/* ---- sound (CSoundManager replacement, SDL audio + stb_vorbis) ----------- */
intptr_t jSoundCreate(const char *name, int streaming);
int  jSoundDestroy(intptr_t id);
int  jSoundPrepare(intptr_t id);
int  jSoundPlay(intptr_t id, int loop);
int  jSoundPause(intptr_t id);
int  jSoundResume(intptr_t id);
int  jSoundStop(intptr_t id);
intptr_t jSoundGetVolume(intptr_t id);
int  jSoundSetVolume(intptr_t id, intptr_t volume);
intptr_t jGetCurrentPlaying(int streaming);
intptr_t jGetVolume(int streaming);
int  jSetVolume(intptr_t volume, int streaming);
void jStopAll(int streaming);
void jStopCurrent(int streaming);
int  cs_audio_init(void);
void cs_audio_shutdown(void);
void cs_audio_pause_all(int paused);
void cs_audio_mix(int16_t *out, int frames); /* 44100 Hz stereo; for tests, without a device */
int  cs_audio_get_length(intptr_t id);
int  cs_audio_is_playing(intptr_t id);

/* ---- text input overlay (CTextInput) -------------------------------------- */
typedef void (*juicTextInputCB)(intptr_t id, intptr_t event, void *param);
intptr_t juicCreateTextInput(intptr_t *id_out, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                             intptr_t text_type, juicTextInputCB cb, void *param);
intptr_t juicDestroyTextInput(intptr_t id);
intptr_t juicTextInputRequestReturnEventForcedly(intptr_t id);
intptr_t juicSetTextInputPropertyText(intptr_t id, const char *utf8);
intptr_t juicSetTextInputPropertyMaxTextLength(intptr_t id, intptr_t n);
intptr_t juicSetTextInputPropertyAlignmentHorizontal(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertyVertical(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertyFrame(intptr_t id, const int32_t *xywh);
intptr_t juicSetTextInputPropertyTextColor(intptr_t id, uintptr_t argb);
intptr_t juicSetTextInputPropertyBackColor(intptr_t id, uintptr_t argb);
intptr_t juicSetTextInputPropertyKeyboardType(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertyReturnKeyType(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertySecure(intptr_t id, int v);
intptr_t juicSetTextInputPropertyFocus(intptr_t id, int v);
intptr_t juicSetTextInputPropertyTextSize(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertyAutoCapitalizationType(intptr_t id, intptr_t v);
intptr_t juicSetTextInputPropertyPlaceHolder(intptr_t id, const char *utf8);
intptr_t juicSetTextInputPropertyKeyboardAlwaysShow(intptr_t id, int v);
intptr_t juicGetTextInputPropertyText(intptr_t id, char *out, intptr_t out_size);
intptr_t juicGetTextInputPropertyTextLength(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyTextBytes(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyMaxTextLength(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyAlignmentHorizontal(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyVertical(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyFrame(intptr_t id, int32_t *xywh);
intptr_t juicGetTextInputPropertyTextColor(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyBackColor(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyKeyboardType(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyReturnKeyType(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertySecure(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyFocus(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyTextSize(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyAutoCapitalizationType(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyPlaceHolder(intptr_t id, char *out, intptr_t out_size);
intptr_t juicGetTextInputPropertyKeyboardAlwaysShow(intptr_t id, intptr_t *out);
intptr_t juicGetTextInputPropertyTextType(intptr_t id, intptr_t *out);
/* CUserInput: one-shot modal text entry */
typedef void (*jUserInputCB)(const char *utf8, intptr_t len);
void jCreateUserInput(jUserInputCB cb, int type);
void jCreateUserInputEx(jUserInputCB cb, int type, const char *initial);
void jDestroyUserInput(void);
/* PC: route a text/key event (a plat_input_event) to an active text entry;
 * returns 1 if it was consumed and must not reach the game. */
int  cs_textinput_handle_event(const void *plat_event);

/* ---- HTTP (CHttpManager; offline: every request fails) -------------------- */
intptr_t jnetHttpOpenEx(const char *url);
intptr_t jnetHttpConnectEx(intptr_t h);
intptr_t jnetHttpCloseEx(intptr_t h);
intptr_t jnetHttpIsContains(intptr_t h);
intptr_t jnetHttpSetRequestMethodEx(intptr_t h, const char *method, intptr_t len);
intptr_t jnetHttpGetRequestMethodEx(intptr_t h, char *out, uintptr_t out_size);
intptr_t jnetHttpSetRequestPropertyEx(intptr_t h, const char *key, const char *value);
intptr_t jnetHttpGetRequestPropertyEx(intptr_t h, const char *key, char *out, uintptr_t out_size);
intptr_t jnetHttpGetResponseCodeEx(intptr_t h);
intptr_t jnetHttpGetResponseMessageEx(intptr_t h, char *out, uintptr_t out_size);
intptr_t jnetHttpGetHeaderFieldEx(intptr_t h, const char *key, char *out, uintptr_t out_size);
intptr_t jnetHttpGetLengthEx(intptr_t h);
intptr_t jnetHttpGetTypeEx(intptr_t h, char *out, uintptr_t out_size);
intptr_t jnetHttpGetEncodingEx(intptr_t h, char *out, uintptr_t out_size);
intptr_t jnetHttpGetResponseBody(intptr_t h, void *out, uintptr_t out_size);
intptr_t jnetHttpGetResponseBodyLength(intptr_t h);
intptr_t jnetHttpSetProperty(intptr_t h, intptr_t value);
intptr_t jnetHttpGetProperty(intptr_t h, intptr_t *out);

/* ---- input ring buffer (CEventHandler) ------------------------------------ */
enum {
    JEV_TOUCH_PRESS = 1, JEV_TOUCH_DRAG = 2, JEV_TOUCH_RELEASE = 3,
    JEV_GAMEPAD_AXIS = 0x100, JEV_KEY_PRESS = 0x1000, JEV_KEY_RELEASE = 0x1001
};
/* Producer side (was Java): queue one record; drops it if the ring is full. */
int  jEventQueuePush(int type, int p1, int p2, int p3, int p4);
void jEventQueueClear(void);  /* nativeRemoveAll */
void handleCletEvent_Wrapper(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4);
void handleCletEvent_MV(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4);
void handleCletEvent_CS(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4);

/* ---- Clet entry points into the game and the CWrapperKernel natives ------ */
void startClet(void);
void DelegateCall_startClet(void);
void pauseClet(void);
void resumeClet(void);
void destroyClet(void);
void handleCletEvent(int type, intptr_t p1, intptr_t p2);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStart(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePause(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResume(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStartClet(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeProcess(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePauseClet(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResumeClet(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroyClet(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroy(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeOnScreenSizeChanged(void);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeSetSafeInsets(int left, int top, int right, int bottom);
void Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeReapplyScreenSize(int width, int height);
void Java_com_com2us_wrapper_WrapperUserDefined_nativeExitCB(void);

/* ---- texture store shim (__android_*) ------------------------------------- */
/* The Android build mirrors every texture in textureStore so it can rebuild
 * them after a GL context loss. A desktop context is never lost, so the PC
 * build runs these with the store disabled: the original's direct-GL path. */
void __android_init(void);
void __android_bind(unsigned texture);
void __android_setTextureFilename(const char *name, intptr_t unused, int a, int b);
void __android_create(unsigned target, int level, int internal_format, int w, int h, int border,
                      unsigned format, unsigned type, const void *pixels);
void __android_rebindAll(void);
void __android_gentextures(int n, unsigned *textures);
void __android_texparameterx(unsigned pname, int param);
void __android_paste(int x, int y, int w, int h, unsigned format, unsigned type, const void *pixels);
void __android_setenable(int enable);
void __android_deletetextures(int n, const unsigned *textures);

#ifdef __cplusplus
}
#endif
#endif
