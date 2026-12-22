/* cs_hlp.c - CS_hlp* helpers: app properties, locale information, statistics
 * (Flurry, absent), shortcuts/web view, secure variables and the "cracked"
 * query. LocaleInformation (a small C++ class in the original) is folded in
 * here as two indices into the ISO tables of cs_locale_tables.h. */
#include "cs_internal.h"
#include "cs_locale_tables.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cs_hlp"
#define COUNT_OF(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ---- app properties -------------------------------------------------------- */

/* 0x0022e684 size 356 */
intptr_t CS_hlpGetAppProperty(const char *key, char *out, intptr_t out_size, const char *def)
{
    char *value;
    size_t len;

    if (key == NULL || out == NULL || out_size == 0) return CS_E_INVALID;
    if (strcmp(key, "APPLICATIONID") == 0) {
        const char *pkg = jGetPackageName();
        if (out_size < (intptr_t)strlen(pkg) + 1) return CS_E_SHORTBUF;
        strcpy(out, pkg);
        return 0;
    }
    out[0] = '\0';
    value = jGetAppProperty(key);
    if (value == NULL) {
        if (def != NULL && (intptr_t)strlen(def) < out_size) strcpy(out, def);
        return CS_E_NOENT;
    }
    len = strlen(value);
    if (out_size <= (intptr_t)len) {
        CS_knlFree(value);
        return CS_E_SHORTBUF;
    }
    memcpy(out, value, len + 1);
    CS_knlFree(value);
    return 0;
}

/* 0x0022e7e8 size 92 */
intptr_t CS_hlpSetAppProperty(const char *key, const char *value)
{
    if (key == NULL || value == NULL || strcmp(key, "APPLICATIONID") == 0) return CS_E_INVALID;
    jSetAppProperty(key, value);
    return 0;
}

/* 0x0022e844 size 76 */
intptr_t CS_hlpRemoveAppProperty(const char *key)
{
    if (key == NULL || strcmp(key, "APPLICATIONID") == 0) return CS_E_INVALID;
    jRemoveAppProperty(key);
    return 0;
}

/* ---- statistics (jFlurry*: WrapperStatistics is absent from the APK) ------ */

/* 0x0022e890 size 84 */
intptr_t CS_hlpStatisticStart(intptr_t *handle, const char *key, intptr_t mode)
{
    int flag;
    if (mode == 0) flag = 1;
    else if (mode == 1) flag = 0;
    else return CS_E_NOTSUP;
    jFlurryStart(key, flag);
    *handle = mode;
    return 0;
}

/* 0x0022e8e4 size 84 */
intptr_t CS_hlpStatisticStartEx(intptr_t *handle, const char *key, intptr_t mode)
{
    return CS_hlpStatisticStart(handle, key, mode);
}

/* 0x0022e938 size 56 */
intptr_t CS_hlpStatisticSend(uintptr_t *handle, const char *event, const char *k, const char *v)
{
    if (*handle >= 2) return CS_E_NOTSUP;
    jFlurrySend(event, k, v);
    return 0;
}

/* 0x0022e970 size 8 */
void CS_hlpStatisticSetAge(intptr_t *handle, intptr_t age) { (void)handle; jFlurrySetAge(age); }

/* 0x0022e978 size 8 */
void CS_hlpStatisticSetGender(intptr_t *handle, int gender) { (void)handle; jFlurrySetGender(gender); }

/* 0x0022e980 size 64 */
intptr_t CS_hlpStatisticEnd(uintptr_t *handle)
{
    if (*handle >= 2) return CS_E_NOTSUP;
    jFlurryEnd();
    *handle = (uintptr_t)-1;
    return 0;
}

void jFlurryStart(const char *key, int mode) { (void)key; (void)mode; }
void jFlurrySend(const char *event, const char *key, const char *value) { (void)event; (void)key; (void)value; }
void jFlurrySetAge(intptr_t age) { (void)age; }
void jFlurrySetGender(int gender) { (void)gender; }
void jFlurryEnd(void) {}

/* ---- shortcut / web view ---------------------------------------------------- */

/* 0x0022eaa8 size 56 */
intptr_t CS_hlpShortcut(unsigned type, const char *target)
{
    intptr_t r;
    if (target == NULL) return CS_E_BADPARAM;
    if (type >= 4) return CS_E_ERROR;
    r = jShortcut(type, target);
    return r >= 0 ? r : CS_E_ERROR;
}

static CS_WebViewCB g_webViewCB;

/* 0x0022eae0 size 160 */
intptr_t CS_hlpWebView(const char *url, intptr_t w, intptr_t h, CS_WebViewCB cb)
{
    if (url == NULL) return CS_E_INVALID;
    if (w == 0 || w > jWD_GetDisplayWidth()) w = jWD_GetDisplayWidth();
    if (g_webViewCB == NULL) g_webViewCB = cb;
    if (h == 0 || h > jWD_GetDisplayWidth()) h = jWD_GetDisplayHeight();
    return jWebView(url, w, h);
}

/* CUtility.nativeWebviewCB(int): the web view was closed. */
void cs_webview_closed(intptr_t result)
{
    CS_WebViewCB cb = g_webViewCB;
    g_webViewCB = NULL;
    if (cb) cb(result);
}

/* ---- locale information ----------------------------------------------------- */

/* LocaleInformation::LocaleInformation defaults: country 0xe2 (US), language 0x79 (en). */
static int g_countryIndex = 0xe2;
static int g_languageIndex = 0x79;
static int g_localeReady;

/* LocaleInformation::Initialize (0x0022ebdc): match the initial country and
 * language against the tables; zh and pt pick the script/region variant. */
static void locale_init(void)
{
    char country[20] = { 0 }, lang[20] = { 0 };
    const char *cc;
    int i;

    if (g_localeReady) return;
    g_localeReady = 1;
    jGetInitialCountry(country, sizeof country);
    for (i = 0; i < COUNT_OF(cs_countries); i++)
        if (strncmp(country, cs_countries[i].code, 2) == 0) { g_countryIndex = i; break; }
    jGetInitialLanguage(lang, sizeof lang);
    cc = cs_countries[g_countryIndex].code;
    if (strcmp(lang, "zh") == 0) {
        if (!strcmp(cc, "CN") || !strcmp(cc, "HANS")) g_languageIndex = 0x1ea;
        else if (!strcmp(cc, "TW") || !strcmp(cc, "HK") || !strcmp(cc, "MO") || !strcmp(cc, "HANT"))
            g_languageIndex = 0x1eb;
        return;
    }
    if (strcmp(lang, "pt") == 0) {
        if (!strcmp(cc, "PT")) g_languageIndex = 0x1e9;
        else if (!strcmp(cc, "BR")) g_languageIndex = 0x163;
        return;
    }
    for (i = 0; i < COUNT_OF(cs_languages); i++)
        if (strncmp(lang, cs_languages[i].code, 2) == 0) { g_languageIndex = i; break; }
}

static intptr_t copy_str(char *out, intptr_t out_size, const char *s, int terminate)
{
    intptr_t len;
    if (out == NULL || out_size <= 0) return CS_E_INVALID;
    if (terminate) out[0] = '\0';
    len = (intptr_t)strlen(s);
    if (len >= out_size) return CS_E_INVALID;
    memcpy(out, s, (size_t)len);
    out[len] = '\0';
    return 0;
}

/* 0x00233564 size 128 */
intptr_t CS_hlpGetCountryName(char *out, intptr_t out_size)
{
    locale_init();
    return copy_str(out, out_size, cs_countries[g_countryIndex].name, 0);
}

/* 0x002335e4 size 128 */
intptr_t CS_hlpGetCountryCode(char *out, intptr_t out_size)
{
    locale_init();
    return copy_str(out, out_size, cs_countries[g_countryIndex].code, 1);
}

intptr_t CS_hlpGetCountryCode3Letter(char *out, intptr_t out_size)
{
    locale_init();
    return copy_str(out, out_size, cs_countries[g_countryIndex].code3, 1);
}

intptr_t CS_hlpGetCountryCodeNumeric(char *out, intptr_t out_size)
{
    char tmp[16];
    locale_init();
    snprintf(tmp, sizeof tmp, "%d", cs_countries[g_countryIndex].numeric);
    return copy_str(out, out_size, tmp, 1);
}

/* 0x00233830 size 332: kind 0 = alpha-2, 1 = alpha-3, 2 = numeric. */
intptr_t CS_hlpGetCountryCodeEx(unsigned kind, char *out, intptr_t out_size)
{
    const char *s;
    char tmp[16];
    intptr_t len;

    if ((int)kind > 2 || out == NULL || out_size < 1) return CS_E_INVALID;
    locale_init();
    out[0] = '\0';
    if (kind == 2) {
        snprintf(tmp, sizeof tmp, "%d", cs_countries[g_countryIndex].numeric);
        s = tmp;
    } else if (kind == 1) {
        s = cs_countries[g_countryIndex].code3;
    } else {
        s = cs_countries[g_countryIndex].code;
    }
    len = (intptr_t)strlen(s);
    if (len >= out_size) return CS_E_SHORTBUF;
    memcpy(out, s, (size_t)len);
    out[len] = '\0';
    return 0;
}

/* 0x0023397c size 128 */
intptr_t CS_hlpGetLanguageName(char *out, intptr_t out_size)
{
    locale_init();
    return copy_str(out, out_size, cs_languages[g_languageIndex].name, 0);
}

/* 0x002339fc size 140 */
intptr_t CS_hlpGetLanguageCode3Letter(char *out, intptr_t out_size)
{
    locale_init();
    return copy_str(out, out_size, cs_languages[g_languageIndex].code3, 1);
}

/* 0x00233a88 size 212: kind 0 = ISO 639-1 (or the zh-Hans/pt-PT variant), 1 = 639-2. */
intptr_t CS_hlpGetLanguageCodeEx(int kind, char *out, intptr_t out_size)
{
    const char *s;
    intptr_t len;

    if (kind > 1 || out == NULL || out_size < 1) return CS_E_INVALID;
    locale_init();
    s = kind == 1 ? cs_languages[g_languageIndex].code3 : cs_languages[g_languageIndex].code;
    len = (intptr_t)strlen(s);
    if (out_size <= len) return CS_E_SHORTBUF;
    /* The original copies without terminating; callers pass zeroed buffers. */
    memcpy(out, s, (size_t)len);
    out[len] = '\0';
    return 0;
}

/* 0x00233b5c size 36 */
intptr_t CS_hlpGetCountryIndex(void)
{
    locale_init();
    return g_countryIndex;
}

/* ---- protection --------------------------------------------------------------- */

/* 0x00233b80 size 72: created Protection and ran its root check. The PC build
 * has no Protection (docs/platform-layer.md B7): never cracked. */
intptr_t CS_hlpIsCracked(void) { return 0; }

/* ---- secure variables ----------------------------------------------------------
 * SecureVariable kept each value XOR-scrambled with a CRC32 check against
 * memory editors (used by SV_* for gold, stat points, ...). The PC build keeps
 * the same slot semantics without the scrambling. Error values follow the
 * SecureVariable codes mapped through CS_hlpGetErrorFromSecureError: all -1. */
typedef struct {
    unsigned char *data;
    int size;
    int used;
} sv_slot;

static sv_slot *g_sv;
static int g_svCount, g_svCap;
static int g_svCreated;

/* 0x00233bdc size 108 */
intptr_t CS_hlpSecureVariableCreate(intptr_t capacity)
{
    if (g_svCreated) return CS_E_ERROR;
    g_svCreated = 1;
    g_svCap = capacity > 0 ? (int)capacity : 16;
    g_sv = (sv_slot *)calloc((size_t)g_svCap, sizeof *g_sv);
    g_svCount = 0;
    return g_sv ? 0 : CS_E_ERROR;
}

/* 0x00233c60 size 52 */
void CS_hlpSecureVariableDestroy(void)
{
    for (int i = 0; i < g_svCount; i++) free(g_sv[i].data);
    free(g_sv);
    g_sv = NULL;
    g_svCount = g_svCap = 0;
    g_svCreated = 0;
}

static int sv_store(sv_slot *s, const void *data, int size)
{
    unsigned char *p = (unsigned char *)malloc(size > 0 ? (size_t)size : 1);
    if (!p) return -1;
    if (size > 0) memcpy(p, data, (size_t)size);
    free(s->data);
    s->data = p;
    s->size = size;
    s->used = 1;
    return 0;
}

/* 0x00233c94 size 88: returns the new slot index. */
intptr_t CS_hlpSecureVariableAdd(const void *data, int size)
{
    int i;
    if (!g_svCreated || data == NULL || size < 0) return CS_E_ERROR;
    for (i = 0; i < g_svCount; i++)
        if (!g_sv[i].used) break;
    if (i == g_svCount) {
        if (g_svCount == g_svCap) {
            int cap = g_svCap * 2;
            sv_slot *n = (sv_slot *)realloc(g_sv, (size_t)cap * sizeof *n);
            if (!n) return CS_E_ERROR;
            memset(n + g_svCap, 0, (size_t)(cap - g_svCap) * sizeof *n);
            g_sv = n;
            g_svCap = cap;
        }
        g_svCount++;
    }
    return sv_store(&g_sv[i], data, size) == 0 ? i : CS_E_ERROR;
}

/* 0x00233cec size 36 */
intptr_t CS_hlpGetErrorFromSecureError(intptr_t err)
{
    (void)err;
    return CS_E_ERROR;
}

/* 0x00233d10 size 92 */
intptr_t CS_hlpSecureVariableSet(int index, const void *data, int size)
{
    if (!g_svCreated || data == NULL || size < 0 || index < 0 || index >= g_svCount || !g_sv[index].used)
        return CS_E_ERROR;
    return sv_store(&g_sv[index], data, size) == 0 ? 0 : CS_E_ERROR;
}

/* 0x00233d6c size 92 */
intptr_t CS_hlpSecureVariableGet(int index, void *data, int size)
{
    if (!g_svCreated || data == NULL || size < 0 || index < 0 || index >= g_svCount || !g_sv[index].used)
        return CS_E_ERROR;
    if (size < g_sv[index].size) return CS_E_ERROR;
    memcpy(data, g_sv[index].data, (size_t)g_sv[index].size);
    return 0;
}

/* 0x00233dc8 size 84 */
intptr_t CS_hlpSecureVariableRemove(int index)
{
    if (!g_svCreated || index < 0 || index >= g_svCount || !g_sv[index].used) return CS_E_ERROR;
    free(g_sv[index].data);
    memset(&g_sv[index], 0, sizeof g_sv[index]);
    return 0;
}

/* ---- module download (no-ops returning 0 in the original) ------------------ */
/* 0x00233e1c size 8 */
intptr_t CS_hlpCompareModuleVersion(void) { return 0; }
/* 0x00233e24 size 8 */
intptr_t CS_hlpDownloadModule(void) { return 0; }
/* 0x00233e2c size 8 */
intptr_t CS_hlpSetModule(void) { return 0; }
