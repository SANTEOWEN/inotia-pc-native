/* cs_knl.c - CS_knl* kernel services: time, timers, memory, printk, system
 * properties, locks, sensors. The pieces that call into game C++ classes
 * (ApplicationVersion, ResourceManager, crypto) are in cs_game_glue.cpp. */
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
static void *g_lastAlloc;
static void *remember(void *p) { g_lastAlloc = p; return p; }
void *CS_knlAlloc_Internal(size_t n) { return remember(calloc(1, n)); }
void *CS_knlCalloc(size_t n) { return remember(calloc(1, n)); }
void *CS_knlAlloc(size_t n) { return remember(calloc(1, n)); }
void *CS_knlCalloc_Internal(size_t n) { return remember(calloc(1, n)); }
void CS_knlFree_Debug_Internal(void *p) { free(p); }
void CS_knlFree_Internal(void *p) { if (p) free(p); }
void CS_knlFree(void *p) { if (p) free(p); }
/* The original's CS_GETDPTR is an empty function whose "result" is whatever
 * x0 held: the pointer the preceding CS_knl*Alloc call returned (the pattern
 * is `CS_knlAlloc(n); p = CS_GETDPTR();`). The PC version remembers it. */
void *CS_GETDPTR(void) { return g_lastAlloc; }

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
