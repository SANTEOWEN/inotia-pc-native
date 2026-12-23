/* cs_wrapper.c - CWrapperData (jWD_*), device identity getters, JNI plumbing
 * that has no PC meaning, hashing helpers and the PC-side init of the layer. */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#define TAG "cs"

CWrapperData g_wrapperData;
static cs_config g_cfg;
static char g_user_dir[CS_PATH_MAX];
static char g_market_arm_id[1];

void cs_config_defaults(cs_config *c)
{
    memset(c, 0, sizeof *c);
    c->display_w = 960; c->display_h = 640;
    c->device_w = 960;  c->device_h = 640;
    c->enable_gem_ledger = 1;
}

const cs_config *cs_get_config(void) { return &g_cfg; }
const char *cs_user_dir(void) { return g_user_dir; }

/* ---- CWrapperData ---------------------------------------------------------- */

void getWrapperData(void *wrapper_data)
{
    CWrapperData *wd = (CWrapperData *)wrapper_data;
    wd->renderer_type = 0;
    wd->color_format = 0;
    wd->full_stretch = 1;
    wd->viewport_align = 0;
    wd->defined_w = 480;
    wd->defined_h = 320;
    wd->event_type = 0;
    wd->interpolate_type = 1;
    memcpy(wd->text_encoding, "UTF-8", 6);
    wd->market_arm_id[0] = 0;
    wd->terminate_if_cracked = 0;
    wd->keep_screen_on = 1;
    wd->brightness = -1;
    wd->volume_style = 0;
    wd->memory_hack_check = 7;
    wd->self_texture_cache = 0;
    wd->use_sgl = 1;
    wd->app_version = 0x01040002;
}

/* CWrapperData.nativeInitialize(timezone offset ms) without the Java half. */
static void cs_wrapper_data_initialize(int64_t gmt_offset_ms)
{
    static const char revision[] = "$Revision: 3401 $";
    char digits[16];
    int n = 0;

    memset(&g_wrapperData, 0, sizeof g_wrapperData);
    g_wrapperData.market_arm_id = g_market_arm_id;
    getWrapperData(&g_wrapperData);
    memcpy(g_wrapperData.asset_folder, "game_res", 9);
    memcpy(g_wrapperData.asset_suffix, ".jpg", 5);
    for (size_t i = 0; i < sizeof revision - 1 && n < (int)sizeof digits - 1; i++)
        if (revision[i] >= '0' && revision[i] <= '9') digits[n++] = revision[i];
    digits[n] = 0;
    g_wrapperData.revision = (int16_t)atoi(digits);
    gGmtOffsetTime = gmt_offset_ms;
    gApplicationLaunchTime = CS_knlCurrentTime();
    jSetDataFromNative();
}

void jSetDataFromNative(void)
{
    /* CWrapperData.setDataFromNative only copied the block to Java. */
}

const char *jWD_GetAssetFolderName(void) { return g_wrapperData.asset_folder; }
int jWD_GetRendererType(void) { return g_wrapperData.renderer_type; }
int jWD_GetEventType(void) { return g_wrapperData.event_type; }
int jWD_GetInterpolateType(void) { return g_wrapperData.interpolate_type; }
unsigned char jWD_GetIsTerminateIfCracked(void) { return g_wrapperData.terminate_if_cracked; }
int jWD_GetMemoryHackCheckType(void) { return g_wrapperData.memory_hack_check; }
unsigned char jWD_GetUseSelfTextureCache(void) { return g_wrapperData.self_texture_cache; }
intptr_t jWD_GetOriginalWidth(void) { return g_wrapperData.original_w; }
intptr_t jWD_GetOriginalHeight(void) { return g_wrapperData.original_h; }
intptr_t jWD_GetDisplayWidth(void) { return g_wrapperData.display_w; }
intptr_t jWD_GetDisplayHeight(void) { return g_wrapperData.display_h; }
intptr_t jWD_GetDeviceWidth(void) { return g_wrapperData.device_w; }
intptr_t jWD_GetDeviceHeight(void) { return g_wrapperData.device_h; }
intptr_t jWD_GetDevelopmentRevision(void) { return g_wrapperData.revision; }
uint32_t jWD_GetAppVersion(void) { return g_wrapperData.app_version; }

/* CWrapperData.nativeSetScreenSize: original (defined) size, GL display size,
 * device (window) size. */
void cs_set_screen_size(int orig_w, int orig_h, int disp_w, int disp_h, int dev_w, int dev_h)
{
    g_wrapperData.original_w = (int16_t)orig_w;
    g_wrapperData.original_h = (int16_t)orig_h;
    g_wrapperData.display_w = (int16_t)disp_w;
    g_wrapperData.display_h = (int16_t)disp_h;
    g_wrapperData.device_w = (int16_t)dev_w;
    g_wrapperData.device_h = (int16_t)dev_h;
}

/* ---- JNI plumbing: nothing to do without a VM ---------------------------- */

void *jGetEnv(void) { return NULL; }
void *jGetJavaVM(void) { return NULL; }
void *getEnv(void) { return NULL; }
void *getJavaVM(void) { return NULL; }
void preventOptimizationJWrapper(void) {}
void user_setClass(void) {}
void user_JNI_OnLoad(void) {}
void jEventHandlerInitialize(void *env) { (void)env; }
void jEventHandlerFinalize(void *env) { (void)env; }
void jFontInitialize(void *env) { (void)env; }
void jFontFinalize(void *env) { (void)env; }
void jFunctionTaskRunnerInitialize(void *env) { (void)env; }
void jFunctionTaskRunnerFinalize(void *env) { (void)env; }
void jGameManagerInitialize(void *env) { (void)env; }
void jGameManagerFinalize(void *env) { (void)env; }
void jHttpManagerInitialize(void *env) { (void)env; }
void jHttpManagerFinalize(void *env) { (void)env; }
void jSensorInitialize(void *env) { (void)env; }
void jSensorFinalize(void *env) { (void)env; }
void jSoundManagerInitialize(void *env) { (void)env; }
void jSoundManagerFinalize(void *env) { (void)env; }
void jTextInputInitialize(void *env) { (void)env; }
void jTextInputFinalize(void *env) { (void)env; }
void jUserDefinedInitialize(void *env) { (void)env; }
void jUserDefinedFinalize(void *env) { (void)env; }
void jUserInputInitialize(void *env) { (void)env; }
void jUserInputFinalize(void *env) { (void)env; }
void jUtilityInitialize(void *env) { (void)env; }
void jUtilityFinalize(void *env) { (void)env; }

/* jbyteArrayTocstr: malloc'd NUL-terminated copy of a Java byte[]; here the
 * "array" is already a C string. */
char *jbyteArrayTocstr(void *env, void *array, int *len_out)
{
    (void)env;
    const char *s = (const char *)array;
    size_t n = s ? strlen(s) : 0;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    if (n) memcpy(out, s, n);
    out[n] = 0;
    if (len_out) *len_out = (int)n;
    return out;
}

void *cstrTojbyteArray(void *env, const char *s, int len)
{
    (void)env;
    char *out = (char *)malloc((size_t)len + 1);
    if (!out) return NULL;
    memcpy(out, s, (size_t)len);
    out[len] = 0;
    return out;
}

char *jstringToCharForMercury(void *env, void *jstr)
{
    return jbyteArrayTocstr(env, jstr, NULL);
}

/* ---- identity ------------------------------------------------------------ */

static int copy_out(char *out, int out_size, const char *value)
{
    if (!out || out_size <= 0) return 0;
    snprintf(out, (size_t)out_size, "%s", value);
    return (int)strlen(out);
}

const char *jGetPackageName(void) { return CS_PACKAGE_NAME; }
const char *jGetAppPackageName(char *out)
{
    if (out) strcpy(out, CS_PACKAGE_NAME);
    return CS_PACKAGE_NAME;
}
const char *jGetUserDir(void) { return g_user_dir; }
const char *jGetApkFilePath(void) { return vfs_data_dir(); }
const char *jgetMediaPath(void) { return vfs_data_dir(); }

static void locale_parts(char *lang, size_t lang_size, char *country, size_t country_size)
{
    snprintf(lang, lang_size, "%s", g_cfg.language ? g_cfg.language : "");
    snprintf(country, country_size, "%s", g_cfg.country ? g_cfg.country : "");
#if SDL_VERSION_ATLEAST(2, 0, 14)
    if (!lang[0] || !country[0]) {
        SDL_Locale *loc = SDL_GetPreferredLocales();
        if (loc && loc[0].language) {
            if (!lang[0]) snprintf(lang, lang_size, "%s", loc[0].language);
            if (!country[0] && loc[0].country) snprintf(country, country_size, "%s", loc[0].country);
        }
        SDL_free(loc);
    }
#endif
    if (!lang[0]) snprintf(lang, lang_size, "en");
    if (!country[0]) snprintf(country, country_size, "US");
}

int jGetLanguage(char *out, int out_size)
{
    char l[16], c[16];
    locale_parts(l, sizeof l, c, sizeof c);
    return copy_out(out, out_size, l);
}
int jGetCountry(char *out, int out_size)
{
    char l[16], c[16];
    locale_parts(l, sizeof l, c, sizeof c);
    return copy_out(out, out_size, c);
}
int jGetInitialLanguage(char *out, int out_size) { return jGetLanguage(out, out_size); }
int jGetInitialCountry(char *out, int out_size) { return jGetCountry(out, out_size); }
int jGetDeviceId(char *out, int out_size) { return copy_out(out, out_size, cs_device_id()); }
/* Native defaults when the Java query fails, kept as the PC answers. */
int jGetPhoneNumber(char *out, int out_size) { return copy_out(out, out_size, "01000000000"); }
int jGetMIN(char *out, int out_size) { return copy_out(out, out_size, "1000000000"); }
int jGetMacAddress(char *out, int out_size) { return copy_out(out, out_size, "00:00:00:00:00:00"); }
int jGetNonModifiedMacAddress(char *out, int out_size) { return copy_out(out, out_size, "00:00:00:00:00:00"); }
int jGetCom2usUDID(char *out, int out_size) { return copy_out(out, out_size, cs_device_id()); }
int jGetDeviceModel(char *out, int out_size) { return copy_out(out, out_size, "PC"); }
int jGetSystemVersion(char *out, int out_size) { return copy_out(out, out_size, SDL_GetPlatform()); }
int jGetSerialNo(char *out) { if (out) strcpy(out, "SERIALNOERROR"); return 13; }
int jGetCarrier(void) { return 0; }
int jGetCC(void) { return 0; }
/* CCommonAPI.getActiveNetwork: 1 none, 2 mobile, 3 Wi-Fi. 1 makes every
 * online entry point (C2S_HubMain, the gem buttons) show the game's own
 * "network required" popup instead of trying the game server. The gem
 * actions talk the binary NW_* protocol to inotia4.com2us.net; until a local
 * answerer for that protocol exists (cs_gem.c holds the balance), reporting
 * Wi-Fi would only end in a connect timeout and "network error". */
int jGetActiveNetwork(void) { return 1; }
int jGetActiveAirplaneMode(void) { return 0; }
int jGetRoaming(void) { return 0; }
int jIsActiveUsim(void) { return 0; }
/* PORT: on a PC always the PC controls and their key labels */
int jIsGooglePlayGamesPC(void)
{
#ifdef __ANDROID__
    return 0;
#else
    return getenv("INOTIA_NO_KEY_LABELS") == NULL;
#endif
}
int jGetNativeAvailableMemory(void) { return 512 * 1024 * 1024; }
intptr_t jMemory_getMaxMemory(void) { return (intptr_t)512 * 1024 * 1024; }
intptr_t jMemory_getTotalMemory(void) { return (intptr_t)512 * 1024 * 1024; }
intptr_t jMemory_getFreeMemory(void) { return (intptr_t)256 * 1024 * 1024; }
intptr_t jMemory_getAllocMemory(void) { return (intptr_t)256 * 1024 * 1024; }
intptr_t jMemory_getNativeTotalMemory(void) { return (intptr_t)1024 * 1024 * 1024; }
intptr_t jMemory_getNativeAllocMemory(void) { return (intptr_t)128 * 1024 * 1024; }
intptr_t jMemory_getNativeFreeMemory(void) { return (intptr_t)512 * 1024 * 1024; }
intptr_t jMemory_getNativeMaxMemory(void) { return (intptr_t)1024 * 1024 * 1024; }

intptr_t jGetVersionMajor(void) { return 0; }
intptr_t jGetVersionMinor1(void) { return 0; }
intptr_t jGetVersionMinor2(void) { return 0; }
intptr_t jGetVersionPackageMajor(void) { return 0; }
intptr_t jGetVersionPackageMinor1(void) { return 0; }
intptr_t jGetVersionPackageMinor2(void) { return 0; }
intptr_t jGetPackageCode(void) { return 0; }
intptr_t jGetPackageServerName(void) { return 0; }
intptr_t jGetPackageServerPort(void) { return 0; }
intptr_t jGetPlatform(void) { return 0; }
intptr_t jGetRenderer(void) { return 0; }
intptr_t jGetBPP(void) { return 0; }
intptr_t jGetUseNEAREST(void) { return 0; }
intptr_t jGetViewportAlign(void) { return 0; }
intptr_t jGetEventType(void) { return 0; }
intptr_t jGetUserHubModule(void) { return 0; }
intptr_t jGetAdditionalDownload(void) { return 0; }
intptr_t jGetMemoryHackCheckType(void) { return 0; }
intptr_t jGetSoundNum(void) { return 0; }
intptr_t jUse_GXG_gateway(void) { return 0; }

/* jGetOriginalWidth/Height return 1 in the binary: jSetOriginalSize only ever
 * stores 1 x 1 (the real sizes come from jWD_*). */
static int g_origSizeW, g_origSizeH;
void jSetOriginalSize(intptr_t real_w, intptr_t real_h)
{
    (void)real_w; (void)real_h;
    g_origSizeW = 1;
    g_origSizeH = 1;
}
int jGetOriginalWidth(void) { return g_origSizeW; }
int jGetOriginalHeight(void) { return g_origSizeH; }

/* ---- hashing -------------------------------------------------------------- */

void cs_hex(const unsigned char *in, size_t n, char *out)
{
    static const char hx[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) { out[2 * i] = hx[in[i] >> 4]; out[2 * i + 1] = hx[in[i] & 15]; }
    out[2 * n] = 0;
}

/* CCommonAPI.generateHash(byte[], "MD5") -> 16 raw bytes. Only MD5 is used. */
void jGenerateHash(const void *data, int len, unsigned char out[16], const char *algorithm)
{
    if (algorithm && strcmp(algorithm, "MD5") != 0)
        plat_log_warn(TAG, "jGenerateHash: unsupported algorithm %s, using MD5", algorithm);
    cs_md5(data, len > 0 ? (size_t)len : 0, out);
}

/* WrapperUserDefined.CC_MD5: lower-case hex of MD5(text). */
void jGetCC_MD5(const char *text, char *out_hex33)
{
    unsigned char d[16];
    cs_md5(text, strlen(text), d);
    cs_hex(d, 16, out_hex33);
}

unsigned jGetSHA256Hash(const char *text, char *out_hex65)
{
    unsigned char d[32];
    cs_sha256(text, strlen(text), d);
    cs_hex(d, 32, out_hex65);
    return 64;
}

/* ---- init ---------------------------------------------------------------- */

/* Creates every directory of a host path. Plain SDL-free host calls: CS_fsMkDir
 * would resolve a relative path under the user dir a second time. */
static int host_mkdir(const char *path)
{
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0770);
#endif
}

static int mkdir_p(const char *path)
{
    char tmp[CS_PATH_MAX + 128];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            char c = *p;
            *p = 0;
            host_mkdir(tmp);
            *p = c;
        }
    }
    return host_mkdir(tmp);
}

int cs_platform_init(const cs_config *c)
{
    char pkg_dir[CS_PATH_MAX + 128];
    time_t now = time(NULL);
    struct tm lt, gt;

    g_cfg = *c;
    snprintf(g_user_dir, sizeof g_user_dir, "%s/", vfs_save_dir());
    snprintf(pkg_dir, sizeof pkg_dir, "%s%s", g_user_dir, CS_PACKAGE_NAME);
    mkdir_p(pkg_dir);

#ifdef _WIN32
    localtime_s(&lt, &now);
    gmtime_s(&gt, &now);
#else
    localtime_r(&now, &lt);
    gmtime_r(&now, &gt);
#endif
    lt.tm_isdst = 0;
    gt.tm_isdst = 0;
    int64_t tz_ms = (int64_t)difftime(mktime(&lt), mktime(&gt)) * 1000;

    cs_prop_load();
    cs_wrapper_data_initialize(tz_ms);
    cs_set_screen_size(g_wrapperData.defined_w, g_wrapperData.defined_h,
                       c->display_w, c->display_h, c->device_w, c->device_h);
    plat_log_info(TAG, "user dir %s, display %dx%d, original %dx%d", pkg_dir,
                  c->display_w, c->display_h, g_wrapperData.defined_w, g_wrapperData.defined_h);
    return 0;
}

void cs_platform_shutdown(void)
{
    cs_font_shutdown();
    cs_audio_shutdown();
}
