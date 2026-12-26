/* cs.h - the Com2uS "CS_*" platform API (WIPI-style) that the game code calls,
 * reimplemented for PC on top of src/platform (SDL2, vfs, log, gles1_compat).
 *
 * Every function keeps its exported name from libgame.so. Types follow the
 * arm64 ABI of the original: a 64-bit `long` there is `intptr_t` here (LP64 and
 * LLP64 safe), `int` stays `int`. Error codes are the raw values the original
 * returned (see CS_E_*; the names describe the observed use, not an SDK header).
 *
 * The Java/JNI half of the original (`j*`, `juic*`, `jnet*`) lives in jni.h. */
#ifndef INOTIA_CS_H
#define INOTIA_CS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- result codes seen in the binary ------------------------------------- */
#define CS_E_SUCCESS      0
#define CS_E_ERROR      (-1)   /* generic failure */
#define CS_E_BADFD      (-2)   /* EBADF / not one of our sockets */
#define CS_E_BADPARAM   (-3)   /* NULL path / EROFS / ENOTDIR */
#define CS_E_EXIST      (-5)   /* EEXIST / ENOTEMPTY */
#define CS_E_BUSY       (-8)   /* EBUSY */
#define CS_E_INVALID    (-9)   /* invalid argument */
#define CS_E_NAMETOOLONG (-11) /* ENAMETOOLONG */
#define CS_E_NOENT     (-12)   /* ENOENT */
#define CS_E_NOTCONN   (-14)   /* socket not connected */
#define CS_E_NOTSUP    (-16)   /* unsupported mode */
#define CS_E_SHORTBUF  (-18)   /* output buffer too small */
#define CS_E_WOULDBLOCK (-19)  /* EAGAIN */
#define CS_E_TIMEOUT   (-20)   /* lock wait timed out */
#define CS_E_ACCESS    (-24)   /* EACCES / unsupported access type */

/* ---- timers (TM_*) -------------------------------------------------------- */
/* Layout of the game's timer object (4 x 8 bytes, from TM_Define/TM_Run). */
typedef struct CS_Timer CS_Timer;
typedef void (*CS_TimerCB)(CS_Timer *timer, void *param);
struct CS_Timer {
    int64_t    interval;   /* ms, written by TM_Set */
    int64_t    reserved1;
    int64_t    reserved2;
    CS_TimerCB callback;
};

int  TM_Initialize(void);
void TM_Uninitialize(void);
void TM_Define(CS_Timer *timer, CS_TimerCB cb);
int  TM_Set(CS_Timer *timer, int64_t interval_ms, void *param);
void TM_Unset(CS_Timer *timer);
void TM_Run(void);

/* ---- kernel --------------------------------------------------------------- */
extern int64_t gGmtOffsetTime;          /* ms added to wall clock (timezone) */
extern int64_t gApplicationLaunchTime;  /* CS_knlCurrentTime() at startup */
extern int64_t gCurFrameTime;           /* last time TM_Run sampled */

void     CS_knlDefTimer(CS_Timer *timer, CS_TimerCB cb);
intptr_t CS_knlSetTimer(CS_Timer *timer, int64_t interval_ms, void *param);
void     CS_knlUnsetTimer(CS_Timer *timer);
int64_t  CS_knlCurrentTime(void);
int64_t  CS_knlCurrentTime2(void);
int64_t  CS_knlCurrentGmtTime(void);
int64_t  CS_knlCurrentLocalTime(void);
int64_t  CS_knlUpTime(void);

intptr_t CS_knlGetVersion(int which);
intptr_t CS_knlSetVersion(int which, uint32_t version);
intptr_t CS_knlGetVersionString(int which, char *out, intptr_t out_size);
intptr_t CS_knlSetVersionString(int which, const char *version);

intptr_t CS_knlEncryptData(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                           const void *key, intptr_t key_size, intptr_t mode);
intptr_t CS_knlEncryptDataEx(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                             const void *key, intptr_t key_size, intptr_t mode);
intptr_t CS_knlDecryptData(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                           const void *key, intptr_t key_size, intptr_t mode);
intptr_t CS_knlDecryptDataEx(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                             const void *key, intptr_t key_size, intptr_t mode);
intptr_t CS_knlGetPrivateData(const void *in, void *a, intptr_t a_size, void *b, intptr_t b_size);
intptr_t CS_knlGetErrorFromCryptoError(intptr_t err);

void    *CS_GETDPTR(void *handle);   /* memory handles are the pointers */
intptr_t CS_knlPrintk(const char *fmt, ...);
intptr_t CS_knlPrintk_Debug(const char *fmt, ...);
intptr_t CS_knlSprintk(char *out, const char *fmt, ...);
void     CS_knlExit(intptr_t code);
intptr_t CS_knlGetCurProgramID(void);
intptr_t CS_knlGetProgramName(void);
void    *CS_knlAlloc_Internal(size_t n);
void    *CS_knlCalloc(size_t n);
void    *CS_knlAlloc(size_t n);
void    *CS_knlCalloc_Internal(size_t n);
void     CS_knlFree_Debug_Internal(void *p);
void     CS_knlFree_Internal(void *p);
void     CS_knlFree(void *p);
intptr_t CS_knlGetAccessLevel(void);
intptr_t CS_knlGetTotalMemory(void);
intptr_t CS_knlGetFreeMemory(void);
intptr_t CS_knlGetSystemProperty(const char *name, char *out, size_t out_size);
intptr_t CS_knlSetSystemProperty(const char *name, const char *value);
intptr_t CS_knlGetRealScreenWidth(void);
intptr_t CS_knlGetRealScreenHeight(void);
intptr_t CS_knlGetScreenWidth(void);
intptr_t CS_knlGetScreenHeight(void);
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out);
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size);
void     CS_knlFreeResource(intptr_t id);
void     CS_knlGetGyro(int64_t xyz[3]);
intptr_t CS_knlGetTouchCount(void);
void     CS_knlCreateVirtualKey(void);
void     CS_knlDestroyVirtualKey(void);
void     CSX_knlCreateVirtualKey(void);
void     CSX_knlDestroyVirtualKey(void);
void    *CS_knlLockCreate(void);
intptr_t CS_knlLockDestroy(void *lock);
intptr_t CS_knlLockAcquire(void *lock, intptr_t timeout_ms);
intptr_t CS_knlLockRelease(void *lock);
intptr_t CS_knlGetCom2usUDID(char *out, int out_size);
intptr_t CS_utilKTCrypto(void *data, intptr_t size);
intptr_t CS_phnCallPlace(void);

/* ---- file system (user/save dir) ----------------------------------------- */
/* Access type 1 = user storage; anything else is rejected (CS_E_ACCESS). */
enum { CS_FS_ACCESS_USER = 1 };
/* Open modes (bit values from CS_fsOpen). */
enum { CS_FS_READ = 1, CS_FS_APPEND = 2, CS_FS_TRUNC = 4, CS_FS_RDWR_CREATE = 8 };
typedef struct {
    uint64_t attr;   /* 0x10 read-only?, 0x20 writable, 0x01 directory */
    int64_t  ctime;
    int64_t  size;
} CS_FileAttribute;

intptr_t CS_fsOpen(const char *name, intptr_t mode, intptr_t access);
intptr_t CS_fsSeek(intptr_t fd, intptr_t offset, int whence);
intptr_t CS_fsRead(intptr_t fd, void *buf, size_t n);
intptr_t CS_fsWrite(intptr_t fd, const void *buf, size_t n);
intptr_t CS_fsClose(intptr_t fd);
intptr_t CS_fsTell(intptr_t fd);
intptr_t CS_fsFileAttribute(const char *name, CS_FileAttribute *attr, intptr_t access);
intptr_t CS_fsRemove(const char *name, intptr_t access);
intptr_t CS_fsIsExist(const char *name, intptr_t access);
intptr_t CS_fsRename(const char *from, const char *to, intptr_t access);
intptr_t CS_fsMkDir(const char *name, intptr_t access);
intptr_t CS_fsRmDir(const char *name, intptr_t access);
intptr_t CS_fsList(const char *dir, void *out, size_t out_size, intptr_t access);
intptr_t CS_fsGetCounts(const char *dir, intptr_t access);
intptr_t CS_fsTotalSpace(void);
intptr_t CS_fsTotalSpace2(void);
intptr_t CS_fsAvailable(void);
intptr_t CS_fsAvailable2(void);
intptr_t CS_fsGetFileDescriptor(const char *name, int32_t out_offset_length[2], int close_after);
intptr_t CS_fsOpenEx(const char *name, intptr_t mode, intptr_t unused, intptr_t access);
intptr_t CS_fsFileAttributeEx(const char *name, CS_FileAttribute *attr, intptr_t unused, intptr_t access);
intptr_t CS_fsRemoveEx(const char *name, intptr_t unused, intptr_t access);
intptr_t CS_fsRenameEx(const char *from, const char *to, intptr_t unused, intptr_t access);
intptr_t CS_fsMkDirEx(const char *name, intptr_t unused, intptr_t access);
intptr_t CS_fsRmDirEx(const char *name, intptr_t unused, intptr_t access);
intptr_t CS_fsListEx(const char *dir, void *out, size_t out_size, intptr_t access);
intptr_t CS_fsGetCountsEx(const char *dir, intptr_t unused, intptr_t access);
intptr_t CS_fsIsExistEx(const char *name, intptr_t unused, intptr_t access);
/* PC helper: absolute host path for a CS_fs name ("%s%s/%s" user dir layout). */
int      CS_fsResolvePath(const char *name, char *out, size_t out_size);

/* ---- media ---------------------------------------------------------------- */
intptr_t CS_mdaClipCreate(void);
intptr_t CS_mdaClipFree(void);
intptr_t CS_mdaClipClearData(void);
intptr_t CS_mdaClipPutData(intptr_t clip, const void *data, intptr_t size);
intptr_t CS_mdaClipPutDataEx(void);
intptr_t CS_mdaClipPutDataByFile(intptr_t clip, const char *name, intptr_t size, intptr_t access);
intptr_t CS_mdaClipGetVolume(void);
intptr_t CS_mdaClipGetVolumeEx(void);
void     CS_mdaClipSetVolume(void);
void     CS_mdaClipSetVolumeEx(void);
intptr_t CS_mdaPlay(void);
intptr_t CS_mdaPause(void);
intptr_t CS_mdaResume(void);
intptr_t CS_mdaStop(void);
intptr_t CS_mdaVibrator(intptr_t on, intptr_t ms);
intptr_t CS_mdaSetMuteState(void);
intptr_t CS_mdaGetMuteState(void);
intptr_t CS_mdaGetErrorFromSoundSystemError(intptr_t err);
intptr_t CS_mdaSoundCreate(intptr_t *id_out, const char *name, intptr_t unused1, intptr_t unused2,
                           int streaming);
intptr_t CS_mdaSoundDestroy(intptr_t id);
intptr_t CS_mdaSoundPrepare(intptr_t id);
intptr_t CS_mdaSoundPlay(intptr_t id, int loop);
intptr_t CS_mdaSoundPause(intptr_t id);
intptr_t CS_mdaSoundResume(intptr_t id);
intptr_t CS_mdaSoundStop(intptr_t id);
intptr_t CS_mdaGetCurrentPlaying(intptr_t *id_out, int streaming);
void     CS_mdaStopCurrent(int streaming);
void     CS_mdaStopAll(int streaming);
intptr_t CS_mdaGetVolume(intptr_t *vol_out, int streaming);
intptr_t CS_mdaSetVolume(intptr_t vol, int streaming);
intptr_t CS_mdaSoundGetVolume(intptr_t id, intptr_t *vol_out);
intptr_t CS_mdaSoundSetVolume(intptr_t id, intptr_t vol);
void     CS_mdaRun(void);

/* ---- network (offline) ---------------------------------------------------- */
typedef void (*CS_NetCB)(intptr_t fd, intptr_t result, void *param);
intptr_t CS_netConnect(CS_NetCB cb, void *param);
void     CS_netClose(void);
intptr_t CS_netSocket(intptr_t domain, intptr_t type);
intptr_t CS_netSocketConnect(int fd, uint32_t addr, uint32_t port, CS_NetCB cb, void *param);
intptr_t CS_netSocketConnectByAddr(int fd, const char *host, uint32_t port, CS_NetCB cb, void *param);
intptr_t CS_netSocketConnectEx(int fd, const char *host, uint32_t port, CS_NetCB cb, void *param);
intptr_t CS_netSocketWrite(int fd, const void *buf, intptr_t n);
intptr_t CS_netSocketRead(int fd, void *buf, intptr_t n);
intptr_t CS_netSocketClose(int fd);
intptr_t CS_netGetHostAddr(intptr_t unused, const char *host, CS_NetCB cb, void *param);
intptr_t CS_netSetReadCB(intptr_t fd, CS_NetCB cb, void *param);
intptr_t CS_netSetWriteCB(intptr_t fd, CS_NetCB cb, void *param);
intptr_t CS_utilInetAddrInt(const char *s);
intptr_t CS_utilInetAddrStr(uint32_t addr, char *out, intptr_t out_size);
uint32_t CS_utilHtons(uint32_t v);
uint32_t CS_utilHtonl(uint32_t v);
uint32_t CS_utilNtohl(uint32_t v);
uint32_t CS_utilNtohs(uint32_t v);
intptr_t CS_netGetActiveWiFi(void);
intptr_t CS_netGetActiveNetwork(void);
intptr_t CS_netGetIPAddress(void);
intptr_t CS_netGetMACAddress(char *out, intptr_t out_size);
intptr_t CS_netGetMACAddressEx(char *out, intptr_t out_size);
intptr_t CS_netBillConnect(void);
intptr_t CS_netBillSocket(void);
intptr_t CS_netBillSocketConnect(void);
intptr_t CS_netBillSocketWrite(void);
intptr_t CS_netBillSocketRead(void);
intptr_t CS_netBillSocketClose(void);
void     CS_netBillClose(void);
intptr_t CS_netBillSetWriteCB(void);
intptr_t CS_netBillSetReadCB(void);
/* HTTP: handles are positive ints. done_cb(h, result, param) runs on a later
 * tick; result 0 = response available. See cs_net.c for what is answered. */
intptr_t CS_netHttpOpenEx(const char *url, intptr_t unused, void *cb, void *param);
intptr_t CS_netHttpConnectEx(intptr_t h, void *done_cb, void *progress_cb, void *param);
intptr_t CS_netHttpConnectEx2(intptr_t h, void *done_cb, void *progress_cb, void *param, intptr_t timeout);
intptr_t CS_netHttpSetRequestMethodEx(intptr_t h, const char *method, const char *body);
intptr_t CS_netHttpGetRequestMethodEx(intptr_t h, char *out, intptr_t out_size);
intptr_t CS_netHttpSetRequestPropertyEx(intptr_t h, const char *key, const char *value);
intptr_t CS_netHttpGetRequestPropertyEx(intptr_t h, const char *key, char *out, intptr_t out_size);
intptr_t CS_netHttpGetResponseCodeEx(intptr_t h);
intptr_t CS_netHttpGetResponseMessageEx(intptr_t h, char *out, intptr_t out_size);
intptr_t CS_netHttpGetHeaderFieldEx(intptr_t h, const char *key, char *out, intptr_t out_size);
intptr_t CS_netHttpGetLengthEx(intptr_t h);
intptr_t CS_netHttpGetTypeEx(intptr_t h, char *out, intptr_t out_size);
intptr_t CS_netHttpGetEncodingEx(intptr_t h, char *out, intptr_t out_size);
intptr_t CS_netHttpGetResponseBody(intptr_t h, void *out, intptr_t out_size);
intptr_t CS_netHttpGetResponseBodyLength(intptr_t h);
intptr_t CS_netHttpCloseEx(intptr_t h);
intptr_t CS_netHttpSetProperty(intptr_t h, intptr_t key, intptr_t value);
intptr_t CS_netHttpGetProperty(intptr_t h, intptr_t key, intptr_t *out, uintptr_t out_size);

/* ---- text input / UI controls -------------------------------------------- */
/* CTextInput events: 0 focus gained, 1 focus lost, 3 return key. */
enum { CS_TEXTINPUT_FOCUS_IN = 0, CS_TEXTINPUT_FOCUS_OUT = 1, CS_TEXTINPUT_RETURN = 3 };
typedef void (*CS_TextInputCB)(intptr_t id, intptr_t event, void *param);
typedef void (*CS_UserInputCB)(const char *utf8, intptr_t len);
intptr_t CS_uicCreateTextInput(intptr_t *id_out, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                               intptr_t text_type, CS_TextInputCB cb, void *param);
intptr_t CS_uicDestroyTextInput(intptr_t id);
/* value is the property itself for integer properties, a pointer otherwise
 * (text, frame int32[4], placeholder). */
intptr_t CS_uicSetTextInputProperty(intptr_t id, int prop, intptr_t value);
intptr_t CS_uicGetTextInputProperty(intptr_t id, int prop, void *out, uintptr_t out_size);
intptr_t CS_uicTextInputRequestReturnEventForcedly(intptr_t id);
/* PORT: not in the original */
int CS_uicHasScreenKeyboard(void);
int CS_uicIsScreenKeyboardShown(void);
/* The WIPI component API below is all empty in libgame.so (returns 0); the
 * game's TEXTINPUTSYSTEM draws its own soft keyboard on top of it. */
intptr_t CS_uicCreateApplicationContext(void);
intptr_t CS_uicGetClass(void);
intptr_t CS_uicCreate(void);
void     CS_uicDestroy(intptr_t component);
void     CS_uicPaint(void);
intptr_t CS_uicHandleEvent(intptr_t component, intptr_t type, intptr_t p1, intptr_t p2);
void     CS_uicConfigure(void);
void     CS_uicSetEnable(intptr_t component, intptr_t enable);
intptr_t CS_uicSetCallback(void);
intptr_t CS_uicSetTimeMask(void);
void     CS_uicSetTime(void);
void     CS_uicSetTimeLong(void);
/* out = { sec, min, hour, day, month, year } of CS_knlCurrentTime(). */
void     CS_uicGetTime(intptr_t unused, int out[6]);
intptr_t CS_uicInsertText(intptr_t component, intptr_t pos, const char *text, intptr_t len);
void     CS_uicDeleteText(intptr_t component, intptr_t from, intptr_t to);
intptr_t CS_uicSetMaxTextSize(intptr_t component, intptr_t size);
intptr_t CS_uicGetTextSize(intptr_t component);
intptr_t CS_uicGetText(intptr_t component, intptr_t pos, char *out, intptr_t out_size);
/* CUserInput: a one-shot modal text entry; cb gets the UTF-8 result. */
void     CS_uicCreateUserInput(CS_UserInputCB cb, int type);
void     CS_uicCreateUserInputEx(CS_UserInputCB cb, int type, const char *initial);
void     CS_uicDestroyUserInput(void);
intptr_t CS_imSetCurrentMode(intptr_t mode);
intptr_t CS_imHandleInput(void);
intptr_t CS_imGetSurpportModeCount(void);
const char *const *CS_imGetSupportedModes(void);

/* ---- helpers -------------------------------------------------------------- */
intptr_t CS_hlpGetAppProperty(const char *key, char *out, intptr_t out_size, const char *def);
intptr_t CS_hlpSetAppProperty(const char *key, const char *value);
intptr_t CS_hlpRemoveAppProperty(const char *key);
intptr_t CS_hlpStatisticStart(intptr_t *handle, const char *key, intptr_t mode);
intptr_t CS_hlpStatisticStartEx(intptr_t *handle, const char *key, intptr_t mode);
intptr_t CS_hlpStatisticSend(uintptr_t *handle, const char *event, const char *k, const char *v);
void     CS_hlpStatisticSetAge(intptr_t *handle, intptr_t age);
void     CS_hlpStatisticSetGender(intptr_t *handle, int gender);
intptr_t CS_hlpStatisticEnd(uintptr_t *handle);
intptr_t CS_hlpShortcut(unsigned type, const char *target);
typedef void (*CS_WebViewCB)(intptr_t result);
intptr_t CS_hlpWebView(const char *url, intptr_t w, intptr_t h, CS_WebViewCB cb);
intptr_t CS_hlpGetCountryName(char *out, intptr_t out_size);
intptr_t CS_hlpGetCountryCode(char *out, intptr_t out_size);
intptr_t CS_hlpGetCountryCode3Letter(char *out, intptr_t out_size);
intptr_t CS_hlpGetCountryCodeNumeric(char *out, intptr_t out_size);
intptr_t CS_hlpGetCountryCodeEx(unsigned kind, char *out, intptr_t out_size);
intptr_t CS_hlpGetLanguageName(char *out, intptr_t out_size);
intptr_t CS_hlpGetLanguageCode3Letter(char *out, intptr_t out_size);
intptr_t CS_hlpGetLanguageCodeEx(int kind, char *out, intptr_t out_size);
intptr_t CS_hlpGetCountryIndex(void);
intptr_t CS_hlpIsCracked(void);
intptr_t CS_hlpSecureVariableCreate(intptr_t capacity);
void     CS_hlpSecureVariableDestroy(void);
intptr_t CS_hlpSecureVariableAdd(const void *data, int size);
intptr_t CS_hlpGetErrorFromSecureError(intptr_t err);
intptr_t CS_hlpSecureVariableSet(int index, const void *data, int size);
intptr_t CS_hlpSecureVariableGet(int index, void *data, int size);
intptr_t CS_hlpSecureVariableRemove(int index);
intptr_t CS_hlpCompareModuleVersion(void);
intptr_t CS_hlpDownloadModule(void);
intptr_t CS_hlpSetModule(void);

/* ---- Hive / Hub (offline fake) ------------------------------------------- */
/* Every request takes (callback, userdata); the answer arrives later as
 * callback(json_utf8, userdata), exactly like HubBridge.hubCallbackWithJSON. */
typedef void (*CS_HubCB)(const char *json, void *ud);
int  CS_hubInitializeEx(const char *app_id, int flags);
int  CS_hubAuth(CS_HubCB cb, void *ud);
int  CS_hubAuthWithParam(const char *param, CS_HubCB cb, void *ud);
int  CS_hubLogout(CS_HubCB cb, void *ud);
int  CS_hubUserDelete(CS_HubCB cb, void *ud);
int  CS_hubGetOAuthAccessToken(CS_HubCB cb, void *ud);
int  CS_hubRefreshOAuthAccessToken(CS_HubCB cb, void *ud);
int  CS_hubGuestAcquireUid(CS_HubCB cb, void *ud);
int  CS_hubGuestBind(CS_HubCB cb, void *ud);
int  CS_hubShowDialog(const char *name, CS_HubCB cb, void *ud);
int  CS_hubShowDialogForChatbot(const char *param, CS_HubCB cb, void *ud);
int  CS_hubAsyncRequest(const char *path, const char *body, CS_HubCB cb, void *ud);
int  CS_hubSocialRequest(const char *service, const char *path, const char *body, CS_HubCB cb, void *ud);
int  CS_hubSetPGSAutoLoginWithCB(int enable, CS_HubCB cb, void *ud);
int  CS_hubSetAuthDialogClear(void);
int  CS_hubStoreCurrentUserId(void);
int  CS_hubGetStoredUserIdInfoList(CS_HubCB cb, void *ud);
int  CS_hubAuthWithStoredUserId(const char *uid, CS_HubCB cb, void *ud);
int  CS_hubDeleteStoredUserId(const char *uid);
unsigned char CS_hubIsLoginTempUser(void);
/* PC: deliver queued fake-Hub/ActiveUser/IAP callbacks (called once per tick). */
void CS_hubPumpCallbacks(void);

/* ---- ActiveUser (Hive device registration) ------------------------------- */
typedef void (*CS_ActiveUserNotifier)(int state);
typedef void (*CS_AgeRangeCB)(int ok, int age_range, int a, int b, const char *json1, const char *json2);
typedef void (*CS_AgeRangeExCB)(int ok, int age_range, int a, int b, const char *json1,
                                const char *json2, int c);
typedef void (*CS_NoticeShowCB)(int state);
typedef void (*CS_NoticeInfoCB)(int state, const char *json);
typedef void (*CS_PermissionViewCB)(const char *json);
typedef void (*CS_UserPermissionsCB)(int state, const char *json1, const char *json2);
void  CS_ActiveUserSetLogged(int logged);
void  CS_ActiveUserSetEnableRequestStoragePermission(void);
void  CS_ActiveUserGetVersion(char *out, int out_size);
void  CS_ActiveUserStart(void);
void  CS_ActiveUserStartEx(int server);
void  CS_ActiveUserStartWithoutNotice(int server, int flag);
void  CS_UserAgreeSetCallback(CS_ActiveUserNotifier cb);
void  CS_ActiveUserSetCallback(CS_ActiveUserNotifier cb);
const char *CS_ActiveUserGetDID(void);
void  CS_ActiveUserSetServerId(const char *id);
void  CS_UpdateNoticeShowPopup(CS_NoticeShowCB cb);
void  CS_UpdateNoticeGetPopupInfo(CS_NoticeInfoCB cb);
void  CS_ActiveUserGetPermissionViewData(CS_PermissionViewCB cb);
void  CS_ActiveUserSetGameLanguage(const char *lang);
void  CS_SetMinTimeoutSeconds(int seconds);
void  CS_ActiveUserSetPermissionViewState(int show);
void  CS_ActiveUserSendFunnelsLogs(const char *a, const char *b);
int   CS_SetEmergencyModeWithUid(const char *uid);
void  CS_ActiveUserRequestUserPermissions(const char *json, CS_UserPermissionsCB cb);
void  CS_ActiveUserUpdateServerId(const char *id);
void  CS_ActiveUserUpdateGameLanguage(const char *lang);
void  CS_SetAnalyticsLogSettings(int a, int b, int c);
void  CS_UserAgreeShowTermsUI(void);
void  CS_UserAgreeShowTermsUIEx(const char *lang, void *unused);
int   CS_SendAnalyticsLog(const char *json);
void  CS_SetModuleOrientation(int orientation);
void  CS_SetUseHercules(int use);
const char *CS_GetHiveCountry(void);
const char *CS_GetChannel(void);
void  CS_SetChannel(const char *channel);
int   CS_ActiveUserGetLegalGuardianConsentAgree(void);
void  CS_ActiveUserSetAuthV1Agreement(int v);
void  CS_ActiveUserGetAgeRange(CS_AgeRangeCB cb);
void  CS_ActiveUserGetAgeRangeEx(CS_AgeRangeExCB cb);
void  CS_ActiveUserShowAgeRangeUpdatePermission(const char *json, CS_AgeRangeCB cb);
void  CS_ActiveUserSetUseGoogleCredentialSignIn(int v);
int   CS_ActiveUserGetUseGoogleCredentialSignIn(void);
void  CS_ActiveUserShowAgeRangeUpdatePermissionEx(const char *json, CS_AgeRangeExCB cb);

/* ---- IAP v4 (unavailable offline) ---------------------------------------- */
/* Result as InAppV4 passes it: two ints packed in one 64-bit register. */
typedef struct { int32_t code; int32_t hive_code; } CS_IapV4Result;
enum { CS_IAPV4_OK = 0, CS_IAPV4_NOT_SUPPORTED = 7 }; /* code != 0 = failure */
typedef void (*CS_IapV4LifecycleCB)(int state, const char *json);
typedef void (*CS_IapV4MarketListCB)(CS_IapV4Result r, const char *msg, int count, const int *markets);
typedef void (*CS_IapV4ProductInfoCB)(CS_IapV4Result r, const char *msg, int count, void *products);
typedef void (*CS_IapV4PurchaseCB)(CS_IapV4Result r, const char *msg, void *receipt);
typedef void (*CS_IapV4RestoreCB)(CS_IapV4Result r, const char *msg, int count, void *receipts);
typedef void (*CS_IapV4FinishCB)(CS_IapV4Result r, const char *msg, const char *market_pid);
typedef void (*CS_IapV4BalanceCB)(CS_IapV4Result r, const char *msg, int balance);
typedef void (*CS_IapV4PromoteCB)(CS_IapV4Result r, const char *msg, const char *pid);
typedef void (*CS_IapV4MessagesCB)(int result);
void CS_IapV4SetLifecycleCB(CS_IapV4LifecycleCB cb);
void CS_IapV4MarketConnect(CS_IapV4MarketListCB cb);
void CS_IapV4GetMarketProductInfo(const char **ids, int count, CS_IapV4ProductInfoCB cb);
void CS_IapV4GetProductInfo(CS_IapV4ProductInfoCB cb);
void CS_IapV4GetSubscriptionProductInfo(CS_IapV4ProductInfoCB cb);
void CS_IapV4Purchase(const char *pid, const char *payload, CS_IapV4PurchaseCB cb);
void CS_IapV4PurchaseWithQuantity(const char *pid, const char *payload, int quantity, CS_IapV4PurchaseCB cb);
void CS_IapV4PurchaseSubscription(const char *pid, const char *old_pid, const char *payload, CS_IapV4PurchaseCB cb);
void CS_IapV4Restore(CS_IapV4RestoreCB cb);
void CS_IapV4RestoreSubscription(CS_IapV4RestoreCB cb);
void CS_IapV4TransactionFinish(const char *market_pid, CS_IapV4FinishCB cb);
void CS_IapV4SetMarketSelection(CS_IapV4MarketListCB cb);
void CS_IapV4ShowMarketSelection(CS_IapV4MarketListCB cb);
void CS_IapV4GetBalanceInfo(CS_IapV4BalanceCB cb);
void CS_IapV4ShowCharge(CS_IapV4BalanceCB cb);
void CS_IapV4CheckPromotePurchase(CS_IapV4PromoteCB cb);
int  CS_IapV4GetSelectedMarket(void);
const char *CS_IapV4GetAccountUuid(void);
const char *CS_IapV4GetVersion(void);
void CS_IapV4ShowInAppMessages(int category, CS_IapV4MessagesCB cb);
void CS_IapV4GetConsumeInfoAgreement(void);
void CS_IapV4ShowConsumeInfoAgreement(void);
char *CS_IapV4JstringToChar(const char *s);
char **CS_IapV4JstringArrayToCharP(const char **arr, int count);

/* ---- Mercury (cross promotion, no-op) ------------------------------------ */
void  CS_MercurySetCallBack(void (*cb)(int event, int data));
void  CS_MercuryShowEx(const char *uid, int type, const char *param);
const char *CS_MercuryGetVersion(void);
void  CS_MercurySetBannerOnGameWindow(int on);
int   CS_MercuryGetBadge(void);
void  CS_MercuryGetCustomViewInfo(const char *key, void (*cb)(const char *json));
void  CS_MercuryShowReviewPopup(const char *a, const char *b, const char *c, void (*cb)(int));
void  CS_MercuryShowNativeReviewPopup(const char *a, const char *b, const char *c, void (*cb)(int));
void  CS_MercuryShowMoregamesPopup(const char *a, const char *b, const char *c, void (*cb)(int));
void  CS_MercuryRequestUAInfo(void (*cb)(int ok, const char *json));
void  CS_MercuryGetBannerInfo(void (*cb)(int ok, const char *json));
void  CS_MercuryInitImageLoader(void);
void  CS_MercuryRequestUALinkShare(const char *json, void (*cb)(int ok, const char *json));
void  CS_MercurySetCrossPromotionBannerShowing(int on);
int   CS_MercuryGetCrossPromotionBannerShowing(void);

/* ---- graphics dispatch (CS_grp* -> CSOGL_/CSFB_ backends) ---------------- */
#include "cs_grp.h"

#ifdef __cplusplus
}
#endif
#endif
