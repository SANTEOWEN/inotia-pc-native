/* test_cs_layer.c - checks of the CS platform layer without a window:
 * input ring -> handleCletEvent mapping, the offline Hub/ActiveUser/IAP
 * answers, secure variables, version strings, locale, app properties.
 *
 * The linker replaces the game's handleCletEventImpl with the recorder here
 * (--wrap, see CMakeLists.txt); symbols the game does not define yet come
 * from the fallback files. */
#include "cs_internal.h"
#include "cs_extern.h"
#include "platform/vfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); g_fail = 1; } } while (0)

/* ---- game side stand-ins ---------------------------------------------------- */
static struct { int type; intptr_t p1, p2; } g_ev[32];
static int g_nev;
void __wrap_handleCletEventImpl(int type, intptr_t p1, intptr_t p2);
void __wrap_handleCletEventImpl(int type, intptr_t p1, intptr_t p2)
{
    if (g_nev < 32) { g_ev[g_nev].type = type; g_ev[g_nev].p1 = p1; g_ev[g_nev].p2 = p2; g_nev++; }
}

/* ---- callbacks ---------------------------------------------------------------- */
static char g_json[1024];
static void *g_ud;
static int g_hubCalls;
static void hub_cb(const char *json, void *ud) { snprintf(g_json, sizeof g_json, "%s", json); g_ud = ud; g_hubCalls++; }

static int g_notified = -1;
static void notifier(int state) { g_notified = state; }

static int g_ageOk = -1, g_age = -1;
static void age_cb(int ok, int range, int a, int b, const char *j1, const char *j2)
{
    (void)a; (void)b; (void)j1; (void)j2;
    g_ageOk = ok;
    g_age = range;
}

static int g_marketCode = -1, g_marketCount = -1;
static void market_cb(CS_IapV4Result r, const char *msg, int count, const int *markets)
{
    (void)msg; (void)markets;
    g_marketCode = r.code;
    g_marketCount = count;
}

int main(int argc, char **argv)
{
    char tmp[256];
    cs_config cfg;
    (void)argc; (void)argv;

    snprintf(tmp, sizeof tmp, "%s", "test_cs_layer_save");
    vfs_init(".", tmp);
    cs_config_defaults(&cfg);
    cfg.no_dialogs = 1;
    CHECK(cs_platform_init(&cfg) == 0);

    /* input ring: a touch press becomes pointer press + xy + multi press */
    g_nev = 0;
    CHECK(jEventQueuePush(JEV_TOUCH_PRESS, 100, 50, 1, 1) == 0);
    CHECK(jEventQueuePush(JEV_KEY_PRESS, 4, -1, 0xff, 0xff) == 0);
    jProcessEvent();
    CHECK(g_nev == 4);
    CHECK(g_ev[0].type == 0x17 && g_ev[0].p1 == (100 << 16 | 50));
    CHECK(g_ev[1].type == (int)0x80000001 && g_ev[1].p1 == 100 && g_ev[1].p2 == 50);
    CHECK(g_ev[2].type == (int)0x80000004 && g_ev[2].p1 == 1);
    CHECK(g_ev[3].type == 2 && g_ev[3].p1 == 4 && g_ev[3].p2 == -1);   /* BACK key press */
    CHECK(KEY_usingInputCategory == 0);
    CHECK(jGetCurrentTouchCount() == 1);
    /* negative coordinates survive the big-endian s16 round trip */
    g_nev = 0;
    jEventQueuePush(JEV_TOUCH_DRAG, -3, 7, 1, 1);
    jProcessEvent();
    CHECK(g_nev == 3 && g_ev[1].type == (int)0x80000002 && g_ev[1].p1 == -103 && g_ev[1].p2 == -43);

    /* Hub: answers arrive on the next tick, not inside the call */
    CHECK(CS_hubInitializeEx(CS_PACKAGE_NAME, 0) == 0);
    CHECK(CS_hlpGetAppProperty("Hub2uniqueUserId", tmp, sizeof tmp, NULL) == 0 && tmp[0]);
    CHECK(CS_hubAsyncRequest("device/registered", NULL, hub_cb, &g_hubCalls) == 0);
    CHECK(g_hubCalls == 0);
    cs_run_deferred();
    CHECK(g_hubCalls == 1 && g_ud == &g_hubCalls);
    CHECK(strstr(g_json, "\"is_registered\":true") && strstr(g_json, "\"error_code\":0"));
    CHECK(CS_hubAuth(hub_cb, NULL) == 0);
    cs_run_deferred();
    CHECK(strstr(g_json, "\"uid\":\"") && strstr(g_json, "\"sessionkey\":\"offline\""));
    CHECK(CS_hubAsyncRequest("savedata/download", NULL, hub_cb, NULL) == 0);
    cs_run_deferred();
    CHECK(strstr(g_json, "\"error_code\":-1") != NULL);

    /* ActiveUser: DID ok (B1) and an unrestricted age range (B10) */
    CS_ActiveUserSetCallback(notifier);
    CS_ActiveUserStartEx(0);
    CS_ActiveUserGetAgeRange(age_cb);
    cs_run_deferred();
    CHECK(g_notified == 0);
    CHECK(g_ageOk == 1 && g_age != 3 && g_age != 5);

    /* IAP: market unavailable (B5) */
    CS_IapV4MarketConnect(market_cb);
    cs_run_deferred();
    CHECK(g_marketCode != 0 && g_marketCount == 0);

    /* secure variables (SV_GoldSet/Get) */
    {
        int64_t gold = 12345, back = 0;
        intptr_t id;
        CHECK(CS_hlpSecureVariableCreate(6) == 0);
        id = CS_hlpSecureVariableAdd(&gold, 8);
        CHECK(id >= 0);
        gold = 777;
        CHECK(CS_hlpSecureVariableSet((int)id, &gold, 8) == 0);
        CHECK(CS_hlpSecureVariableGet((int)id, &back, 8) == 0 && back == 777);
        CHECK(CS_hlpSecureVariableRemove((int)id) == 0);
        CHECK(CS_hlpSecureVariableGet((int)id, &back, 8) < 0);
        CS_hlpSecureVariableDestroy();
    }

    /* versions: nativeStart stores 1.4.2 in slot 1 */
    CHECK(CS_knlSetVersion(1, 0x01040002) == 0);
    CHECK(CS_knlGetVersionString(1, tmp, 16) > 0 && strcmp(tmp, "1.4.2") == 0);
    CHECK(CS_knlSetVersionString(2, "2.10.7") == 0 && CS_knlGetVersion(2) == 0x020a0007);
    CHECK(CS_knlGetVersionString(0, tmp, 16) > 0 && strcmp(tmp, "3.0.3") == 0);

    /* locale */
    CHECK(CS_hlpGetCountryCodeEx(0, tmp, sizeof tmp) == 0 && strlen(tmp) == 2);
    CHECK(CS_hlpGetLanguageCodeEx(1, tmp, sizeof tmp) == 0 && strlen(tmp) == 3);
    CHECK(CS_hlpGetAppProperty("APPLICATIONID", tmp, sizeof tmp, NULL) == 0 && !strcmp(tmp, CS_PACKAGE_NAME));
    CHECK(CS_hlpSetAppProperty("APPLICATIONID", "x") == CS_E_INVALID);

    /* texts in a rect that is as wide as a line of a phone, and in one that is wider than
     * the bitmap: nothing of an earlier text may come up at its end */
    {
        char szText[400];
        const int aWidth[] = { 2344, 5000 };

        memset(szText, 'H', sizeof szText - 1);
        szText[sizeof szText - 1] = '\0';
        for (int n = 0; n < 2; n++) {
            const int w = aWidth[n];
            int nInk = 0, nWrong = 0, tw, th;

            jDrawTextInRect(szText, (int)strlen(szText), 40, 0, 0, 1900, 0);
            jGetStringWidthHeightInRect("H", 1, 40, 0, w, &tw, &th, 0);
            jDrawTextInRect("H", 1, 40, 0, 2, w, 0); /* at the right end */
            for (int y = 0; y < th; y++)
                for (int x = 0; x < w; x++) {
                    if (jGetPixelBufferPointer()[y * w + x] >> 24 == 0) continue;
                    if (x < w - tw - 2) nWrong++;
                    else nInk++;
                }
            CHECK(nWrong == 0);
            CHECK(n == 1 || nInk > 0);
        }
    }

    /* gem ledger */
    {
        int64_t before = cs_gem_balance();
        CHECK(cs_gem_add(10, "test") == 0 && cs_gem_balance() == before + 10);
        CHECK(cs_gem_spend(before + 11, "too much") == -1);
        CHECK(cs_gem_spend(10, "test") == 0 && cs_gem_balance() == before);
    }

    if (!g_fail) printf("test_cs_layer: ok\n");
    return g_fail;
}
