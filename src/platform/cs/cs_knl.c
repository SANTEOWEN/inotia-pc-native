/* cs_knl.c - CS_knl* kernel services: time, timers, memory, printk, system
 * properties, locks, sensors, application version, read-only resources and
 * the (Protection-only) crypto entry points. */
#include "cs_internal.h"

#include <SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

#define TAG "cs_knl"

int64_t gGmtOffsetTime;
int64_t gApplicationLaunchTime;
static int g_exitRequested;

/* ---- timers --------------------------------------------------------------- */
void CS_knlDefTimer(CS_Timer *timer, CS_TimerCB cb) { TM_Define(timer, cb); }
intptr_t CS_knlSetTimer(CS_Timer *timer, int64_t interval_ms, void *param)
{
    return TM_Set(timer, interval_ms, param);
}
void CS_knlUnsetTimer(CS_Timer *timer) { TM_Unset(timer); }

/* ---- time: gettimeofday in ms -------------------------------------------- */
static int64_t wall_ms(void)
{
#ifdef _WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    uint64_t t = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime; /* 100 ns since 1601 */
    return (int64_t)(t / 10000) - INT64_C(11644473600000);
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
#endif
}

int64_t CS_knlCurrentTime(void) { return wall_ms() + gGmtOffsetTime; }
int64_t CS_knlCurrentTime2(void) { return wall_ms() + gGmtOffsetTime; }
int64_t CS_knlCurrentGmtTime(void) { return wall_ms(); }
int64_t CS_knlCurrentLocalTime(void) { return wall_ms() + gGmtOffsetTime; }
int64_t CS_knlUpTime(void) { return gApplicationLaunchTime; }

/* ---- print ---------------------------------------------------------------- */
/* Both are compiled-out in the release binary (they return 0 without
 * printing). The PC build routes them to the debug log. */
intptr_t CS_knlPrintk(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    plat_logv(PLAT_LOG_DEBUG, "printk", fmt, ap);
    va_end(ap);
    return 0;
}

intptr_t CS_knlPrintk_Debug(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    plat_logv(PLAT_LOG_DEBUG, "printk", fmt, ap);
    va_end(ap);
    return 0;
}

intptr_t CS_knlSprintk(char *out, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsprintf(out, fmt, ap);
    va_end(ap);
    return n;
}

/* ---- process -------------------------------------------------------------- */
void CS_knlExit(intptr_t code)
{
    (void)code;
    jOnExitApplication();
}

/* CWrapperKernel.onExitApplication: stop the timer thread -> main loop ends. */
void jOnExitApplication(void)
{
    plat_log_info(TAG, "exit requested by the game");
    g_exitRequested = 1;
}

int cs_exit_requested(void) { return g_exitRequested; }

intptr_t CS_knlGetCurProgramID(void) { return 0; }
intptr_t CS_knlGetProgramName(void) { return CS_E_SHORTBUF; }

/* ---- memory: every allocation is zeroed (calloc) in the original --------- */
void *CS_knlAlloc_Internal(size_t n) { return calloc(1, n); }
void *CS_knlCalloc(size_t n) { return calloc(1, n); }
void *CS_knlAlloc(size_t n) { return calloc(1, n); }
void *CS_knlCalloc_Internal(size_t n) { return calloc(1, n); }
void CS_knlFree_Debug_Internal(void *p) { free(p); }
void CS_knlFree_Internal(void *p) { if (p) free(p); }
void CS_knlFree(void *p) { if (p) free(p); }
/* A memory handle is the allocation address: the original CS_GETDPTR is a
 * bare `ret`, returning its argument unchanged. */
void *CS_GETDPTR(void *handle) { return handle; }

intptr_t CS_knlGetAccessLevel(void) { return 0xff; }
intptr_t CS_knlGetTotalMemory(void) { return CS_E_NOTSUP; }
intptr_t CS_knlGetFreeMemory(void) { return jGetNativeAvailableMemory(); }

/* ---- system properties ------------------------------------------------------ */
static intptr_t put_flag(char *out, size_t out_size, int flag)
{
    memset(out, 0, out_size);
    out[0] = flag ? '1' : '0';
    return 0;
}

intptr_t CS_knlGetSystemProperty(const char *name, char *out, size_t out_size)
{
    int n = (int)out_size;
    if (!strcmp(name, "PHONENUMBER")) { memset(out, 0, out_size); return jGetPhoneNumber(out, n); }
    if (!strcmp(name, "UDID"))        { memset(out, 0, out_size); return jGetDeviceId(out, n); }
    if (!strcmp(name, "MIN"))         { memset(out, 0, out_size); return jGetMIN(out, n); }
    if (!strcmp(name, "MODEL"))       { memset(out, 0, out_size); return jGetDeviceModel(out, n); }
    if (!strcmp(name, "SYSTEMVERSION")) { memset(out, 0, out_size); return jGetSystemVersion(out, n); }
    if (!strcmp(name, "LOCALE"))      { memset(out, 0, out_size); return jGetCountry(out, n); }
    if (!strcmp(name, "USIM"))        return put_flag(out, out_size, jIsActiveUsim());
    if (!strcmp(name, "AIRPLANE_MODE")) return put_flag(out, out_size, jGetActiveAirplaneMode());
    if (!strcmp(name, "ROAMING_AREA")) return put_flag(out, out_size, jGetRoaming());
    if (!strcmp(name, "MACADDRESS"))  return jGetMacAddress(out, n);
    if (!strcmp(name, "DEVICE_WIDTH") || !strcmp(name, "DEVICE_HEIGHT")) {
        char tmp[32];
        intptr_t v = !strcmp(name, "DEVICE_WIDTH") ? jWD_GetDeviceWidth() : jWD_GetDeviceHeight();
        snprintf(tmp, sizeof tmp, "%d", (int)v);
        memset(out, 0, out_size);
        if (out_size < strlen(tmp) + 1) return CS_E_SHORTBUF;
        strcpy(out, tmp);
        return 0;
    }
    return CS_E_ERROR;
}

intptr_t CS_knlSetSystemProperty(const char *name, const char *value)
{
    (void)name; (void)value;
    return CS_E_INVALID;
}

intptr_t CS_knlGetRealScreenWidth(void) { return jWD_GetDeviceWidth(); }
intptr_t CS_knlGetRealScreenHeight(void) { return jWD_GetDeviceHeight(); }
intptr_t CS_knlGetScreenWidth(void) { return jWD_GetDisplayWidth(); }
intptr_t CS_knlGetScreenHeight(void) { return jWD_GetDisplayHeight(); }

/* ---- sensors / misc ---------------------------------------------------------- */
/* CSensor's pinned float[3]; a PC has no accelerometer, so it stays zero. */
static float g_sensor[3];
static float g_sensorCopy[3];
void jGetSensor(void) { memcpy(g_sensorCopy, g_sensor, sizeof g_sensor); }

void CS_knlGetGyro(int64_t xyz[3])
{
    jGetSensor();
    xyz[1] = (int64_t)(g_sensorCopy[1] * -6553.6f);
    xyz[0] = (int64_t)(g_sensorCopy[0] * -6553.6f);
    xyz[2] = (int64_t)(g_sensorCopy[2] * -6553.6f);
}

intptr_t CS_knlGetTouchCount(void) { return jGetCurrentTouchCount(); }
void CS_knlCreateVirtualKey(void) {}
void CS_knlDestroyVirtualKey(void) {}
void CSX_knlCreateVirtualKey(void) {}
void CSX_knlDestroyVirtualKey(void) {}
intptr_t CS_knlGetCom2usUDID(char *out, int out_size) { return jGetCom2usUDID(out, out_size); }
intptr_t CS_phnCallPlace(void) { return CS_E_ERROR; }

intptr_t CS_utilKTCrypto(void *data, intptr_t size)
{
    unsigned char *p = (unsigned char *)data;
    if (size < 1) return -1;
    for (intptr_t i = 0; i < size; i++) p[i] ^= 0x6b;
    return 0;
}

/* ---- locks: Mutex (pthread) in the original; Wait returns 0x102 on timeout */
void *CS_knlLockCreate(void) { return SDL_CreateMutex(); }

intptr_t CS_knlLockDestroy(void *lock)
{
    if (!lock) return CS_E_INVALID;
    SDL_DestroyMutex((SDL_mutex *)lock);
    return 0;
}

intptr_t CS_knlLockAcquire(void *lock, intptr_t timeout_ms)
{
    if (!lock) return CS_E_ERROR;
    if (timeout_ms < 0 || timeout_ms == 0xffffffff) {
        return SDL_LockMutex((SDL_mutex *)lock) == 0 ? 0 : CS_E_ERROR;
    }
    Uint32 start = SDL_GetTicks();
    for (;;) {
        int r = SDL_TryLockMutex((SDL_mutex *)lock);
        if (r == 0) return 0;
        if (r < 0) return CS_E_ERROR;
        if ((intptr_t)(SDL_GetTicks() - start) >= timeout_ms) return CS_E_TIMEOUT;
        SDL_Delay(1);
    }
}

intptr_t CS_knlLockRelease(void *lock)
{
    if (!lock) return CS_E_ERROR;
    return SDL_UnlockMutex((SDL_mutex *)lock) == 0 ? 0 : CS_E_ERROR;
}

/* ---- application version (ApplicationVersion, 4 slots) --------------------
 * InitializeApp created theApplicationVersion with slot 0 = 0x3000003 (the
 * wrapper version 3.0.3); nativeStart stores the app version in slot 1. A
 * version is major << 24 | minor << 16 | patch. */
static uint64_t g_appVersion[4] = { 0x3000003, 0, 0, 0 };

/* 0x0022e1d4 size 24 */
intptr_t CS_knlGetVersion(int which)
{
    return (unsigned)which < 4 ? (intptr_t)g_appVersion[which] : 0;
}

/* 0x0022e1ec size 68 */
intptr_t CS_knlSetVersion(int which, uint32_t version)
{
    if (which == 0 || (unsigned)which >= 4) return CS_E_INVALID;
    g_appVersion[which] = version;
    return 0;
}

/* 0x0022e230 size 108 */
intptr_t CS_knlGetVersionString(int which, char *out, intptr_t out_size)
{
    uint64_t v;
    if (out == NULL || out_size < 15) return CS_E_INVALID;
    v = (uint64_t)CS_knlGetVersion(which);
    if (v == 0) return CS_E_ERROR;
    return CS_knlSprintk(out, "%ld.%ld.%ld", (long)(v >> 24 & 0xff), (long)(v >> 16 & 0xff),
                         (long)(v & 0xffff));
}

/* 0x0022e29c size 316: "major.minor.patch" */
intptr_t CS_knlSetVersionString(int which, const char *version)
{
    int major, minor, patch;
    if (version == NULL || sscanf(version, "%d.%d.%d", &major, &minor, &patch) != 3 || which == 0)
        return CS_E_INVALID;
    return CS_knlSetVersion(which, (uint32_t)major << 24 | (uint32_t)(minor & 0xff) << 16 |
                                   (uint32_t)(patch & 0xffff));
}

/* ---- crypto ------------------------------------------------------------------
 * CS_knlEncryptData[Ex]/DecryptData[Ex]/GetPrivateData wrap the wrapper's
 * EncryptDataV2 (AES with an embedded key schedule). Their only caller is
 * Protection (saving Com2usProtection.sav), which the PC build leaves out
 * (docs/platform-layer.md B7), so they report "not supported". */
static intptr_t crypto_unavailable(const char *name)
{
    static int logged;
    if (!logged) { logged = 1; plat_log_warn(TAG, "%s: wrapper crypto is not part of the PC build", name); }
    return CS_E_NOTSUP;
}

/* 0x0022e3d8 size 8 */
intptr_t CS_knlEncryptData(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                           const void *key, intptr_t key_size, intptr_t mode)
{
    return CS_knlEncryptDataEx(out, out_size, in, in_size, key, key_size, mode);
}

/* 0x0022e3e0 size 264 */
intptr_t CS_knlEncryptDataEx(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                             const void *key, intptr_t key_size, intptr_t mode)
{
    (void)out; (void)out_size; (void)mode;
    if (in == NULL || in_size <= 0 || key == NULL || key_size <= 0) return CS_E_INVALID;
    return crypto_unavailable("CS_knlEncryptDataEx");
}

/* 0x0022e4e8 size 8 */
intptr_t CS_knlDecryptData(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                           const void *key, intptr_t key_size, intptr_t mode)
{
    return CS_knlDecryptDataEx(out, out_size, in, in_size, key, key_size, mode);
}

intptr_t CS_knlDecryptDataEx(void *out, intptr_t out_size, const void *in, intptr_t in_size,
                             const void *key, intptr_t key_size, intptr_t mode)
{
    (void)out; (void)out_size; (void)mode;
    if (in == NULL || in_size <= 0 || key == NULL || key_size <= 0) return CS_E_INVALID;
    return crypto_unavailable("CS_knlDecryptDataEx");
}

/* 0x0022e604 size 92 */
intptr_t CS_knlGetPrivateData(const void *in, void *a, intptr_t a_size, void *b, intptr_t b_size)
{
    if (in == NULL || a == NULL || a_size <= 0 || b == NULL || b_size <= 0) return CS_E_INVALID;
    return crypto_unavailable("CS_knlGetPrivateData");
}

/* 0x0022e660 size 36: crypto error -> CS error (table at 0x000b4e58). */
intptr_t CS_knlGetErrorFromCryptoError(intptr_t err)
{
    (void)err;
    return CS_E_ERROR;
}

/* ---- read-only resources ------------------------------------------------------
 * The original registered each name with ResourceManager (an index over the
 * APK assets, decompressing "package" entries with PackageDecoder) and read
 * it through MMappedFile. The PC data dir holds the extracted assets, so an
 * id is 1 + an index into the list of names asked for, and the bytes come
 * from cs_asset_read_all (same lookup order as CResource). */
#define RES_MAX 2048
static char *g_resName[RES_MAX];
static int g_resCount;

/* 0x002698e4 size 124 */
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out)
{
    size_t size = 0;
    void *data;
    int i;

    if (name == NULL || size_out == NULL) return CS_E_NOENT;
    data = cs_asset_read_packaged(name, &size);
    if (data == NULL) return CS_E_NOENT;
    free(data);
    *size_out = size;
    for (i = 0; i < g_resCount; i++)
        if (strcmp(g_resName[i], name) == 0) return i + 1;
    if (g_resCount == RES_MAX) return CS_E_NOENT;
    g_resName[g_resCount] = (char *)malloc(strlen(name) + 1);
    if (g_resName[g_resCount] == NULL) return CS_E_NOENT;
    strcpy(g_resName[g_resCount], name);
    return ++g_resCount;
}

/* 0x00269960 size 304: copies the first buf_size bytes of the resource. */
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size)
{
    size_t size = 0;
    unsigned char *data;

    if (id < 1 || id > g_resCount || buf == NULL || buf_size < 1) return CS_E_SHORTBUF;
    data = (unsigned char *)cs_asset_read_packaged(g_resName[id - 1], &size);
    if (data == NULL) return CS_E_SHORTBUF;
    memcpy(buf, data, size < (size_t)buf_size ? size : (size_t)buf_size);
    free(data);
    return 0;
}

/* 0x00269ab4 size 4 */
void CS_knlFreeResource(intptr_t id) { (void)id; }
