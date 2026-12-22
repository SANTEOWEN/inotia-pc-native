/* cs_hive.c - offline stand-ins for the com2us/Hive SDK modules: the Hub
 * (HubBridge: login, guest account, async API requests), ActiveUser (device
 * registration, age range, terms, notices), InAppV4 (store) and Mercury
 * (cross promotion). See docs/platform-layer.md section 10 for the blockers
 * these answer (B1-B3, B5, B6, B10).
 *
 * On Android every request went to Java and the answer came back later on the
 * GL thread (HubBridge.hubCallbackWithJSON, ActiveUser.jni*Notifier,
 * InAppV4.cs*CB). Here each answer is queued with cs_defer and delivered by
 * the next nativeProcess tick, so the caller finishes its own bookkeeping
 * first, exactly as with the asynchronous SDK.
 *
 * The fake account: one local user whose uid/did are derived from the stable
 * PC device id. The game sees a registered, authenticated Hive user with an
 * offline session key. Cloud save, account deletion, social features and the
 * store answer "unavailable"; the game shows its own error popups for those. */
#include "cs_internal.h"
#include "cs_extern.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cs_hive"
#define JSON_MAX 1024

/* ======================================================================== */
/* deferred delivery                                                          */
/* ======================================================================== */

typedef struct {
    CS_HubCB cb;
    void *ud;
    char json[JSON_MAX];
} HubAnswer;

static void hub_deliver(void *arg)
{
    HubAnswer *a = (HubAnswer *)arg;
    plat_log_debug(TAG, "hub answer %s", a->json);
    a->cb(a->json, a->ud);
    free(a);
}

/* Queue cb(json, ud). Returns the value the Java call returned: 0 = request
 * accepted (an answer will follow), negative = rejected (no answer). */
static int hub_answer(CS_HubCB cb, void *ud, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;
static int hub_answer(CS_HubCB cb, void *ud, const char *fmt, ...)
{
    HubAnswer *a;
    va_list ap;

    if (cb == NULL) return 0;
    a = (HubAnswer *)malloc(sizeof *a);
    if (a == NULL) return CS_E_ERROR;
    a->cb = cb;
    a->ud = ud;
    va_start(ap, fmt);
    vsnprintf(a->json, sizeof a->json, fmt, ap);
    va_end(ap);
    cs_defer(hub_deliver, a);
    return 0;
}

void CS_hubPumpCallbacks(void) { cs_run_deferred(); }

/* ======================================================================== */
/* the local account                                                          */
/* ======================================================================== */

/* Hive uids are decimal strings; derive a stable one from the device id. */
static const char *local_uid(void)
{
    static char uid[24];
    if (!uid[0]) {
        const char *dev = cs_device_id();
        uint64_t h = 1469598103934665603u;
        for (const char *p = dev; *p; p++) { h ^= (unsigned char)*p; h *= 1099511628211u; }
        snprintf(uid, sizeof uid, "9%015llu", (unsigned long long)(h % 1000000000000000ull));
    }
    return uid;
}

static const char *local_did(void)
{
    static char did[24];
    if (!did[0]) snprintf(did, sizeof did, "8%s", local_uid() + 1);
    return did;
}

/* Error JSON for everything that needs the real service. Hive uses negative
 * codes for client-side failures; -1 is "network/unknown". */
#define UNAVAILABLE "{\"type\":\"%s\",\"error_code\":-1,\"error_msg\":\"not available offline\"}"

/* ======================================================================== */
/* Hub (HubBridge)                                                            */
/* ======================================================================== */

static int g_hubInitialized;

/* 0x0027d3b0 -> initializeEx(appId, flags) */
int CS_hubInitializeEx(const char *app_id, int flags)
{
    char tmp[64];
    (void)flags;
    g_hubInitialized = 1;
    /* Behave like a device that already logged in once: hubCallbackRegisteredDevice
     * only takes the auth path when Hub2uniqueUserId is stored. */
    if (CS_hlpGetAppProperty("Hub2uniqueUserId", tmp, sizeof tmp, NULL) != 0 || !tmp[0])
        CS_hlpSetAppProperty("Hub2uniqueUserId", local_uid());
    plat_log_info(TAG, "offline Hub for %s, uid %s", app_id ? app_id : "?", local_uid());
    return 0;
}

/* 0x0027d3b4 -> auth(cb, ud): read by hubCallbackAuth (uid, did, sessionkey). */
int CS_hubAuth(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud,
                      "{\"type\":\"auth\",\"error_code\":0,\"error_msg\":\"\",\"uid\":\"%s\","
                      "\"did\":\"%s\",\"sessionkey\":\"offline\"}", local_uid(), local_did());
}

int CS_hubAuthWithParam(const char *param, CS_HubCB cb, void *ud)
{
    (void)param;
    return CS_hubAuth(cb, ud);
}

int CS_hubAuthWithStoredUserId(const char *uid, CS_HubCB cb, void *ud)
{
    (void)uid;
    return CS_hubAuth(cb, ud);
}

int CS_hubLogout(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud, "{\"type\":\"logout\",\"error_code\":0,\"error_msg\":\"\"}");
}

/* Deleting the account would wipe the local save through
 * hubCallbackDeleteAccount; there is no account to delete. */
int CS_hubUserDelete(CS_HubCB cb, void *ud) { return hub_answer(cb, ud, UNAVAILABLE, "user/delete"); }

int CS_hubGetOAuthAccessToken(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud, "{\"type\":\"oauth\",\"error_code\":0,\"error_msg\":\"\",\"access_token\":\"offline\"}");
}

int CS_hubRefreshOAuthAccessToken(CS_HubCB cb, void *ud) { return CS_hubGetOAuthAccessToken(cb, ud); }

/* hubCallbackGuestAcquire stores "uid" as candidateUid. */
int CS_hubGuestAcquireUid(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud, "{\"type\":\"guest/acquire\",\"error_code\":0,\"error_msg\":\"\",\"uid\":\"%s\"}",
                      local_uid());
}

int CS_hubGuestBind(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud, "{\"type\":\"guest/bind\",\"error_code\":0,\"error_msg\":\"\",\"uid\":\"%s\"}",
                      local_uid());
}

/* hubCallbackDialog reads error_code and user_out (true = the user logged out). */
int CS_hubShowDialog(const char *name, CS_HubCB cb, void *ud)
{
    plat_log_info(TAG, "Hub dialog \"%s\" is not available offline", name ? name : "");
    return hub_answer(cb, ud, "{\"type\":\"dialog\",\"error_code\":0,\"error_msg\":\"\",\"user_out\":false}");
}

int CS_hubShowDialogForChatbot(const char *param, CS_HubCB cb, void *ud)
{
    return CS_hubShowDialog(param, cb, ud);
}

/* 0x0027d3dc -> asyncRequest(path, body, cb, ud). Field sets are the ones the
 * hubCallback* handlers read; booleans are JSON true (jansson type 5). */
int CS_hubAsyncRequest(const char *path, const char *body, CS_HubCB cb, void *ud)
{
    (void)body;
    if (path == NULL) return CS_E_INVALID;
    if (!strcmp(path, "device/registered"))
        return hub_answer(cb, ud, "{\"type\":\"%s\",\"error_code\":0,\"error_msg\":\"\",\"is_registered\":true}", path);
    if (!strcmp(path, "guest/create"))
        return hub_answer(cb, ud, "{\"type\":\"%s\",\"error_code\":0,\"error_msg\":\"\",\"guest_uid\":\"%s\"}",
                          path, local_uid());
    if (!strcmp(path, "guest/auth"))
        return hub_answer(cb, ud, "{\"type\":\"%s\",\"error_code\":0,\"error_msg\":\"\",\"is_auth\":true,\"did\":\"%s\"}",
                          path, local_did());
    if (!strcmp(path, "guest/verify"))
        return hub_answer(cb, ud, "{\"type\":\"%s\",\"error_code\":0,\"error_msg\":\"\",\"is_verified\":true}", path);
    if (!strcmp(path, "user/me"))
        return hub_answer(cb, ud, "{\"type\":\"%s\",\"error_code\":0,\"error_msg\":\"\",\"id\":\"%s\",\"email\":\"\"}",
                          path, local_uid());
    /* savedata/download|upload|delete: cloud save (B6) -> PopupNetError. */
    if (!strncmp(path, "savedata/", 9)) return hub_answer(cb, ud, UNAVAILABLE, path);
    plat_log_warn(TAG, "asyncRequest %s: no offline answer", path);
    return hub_answer(cb, ud, UNAVAILABLE, path);
}

int CS_hubSocialRequest(const char *service, const char *path, const char *body, CS_HubCB cb, void *ud)
{
    (void)service; (void)body;
    return hub_answer(cb, ud, UNAVAILABLE, path ? path : "social");
}

int CS_hubSetPGSAutoLoginWithCB(int enable, CS_HubCB cb, void *ud)
{
    (void)enable;
    return hub_answer(cb, ud, "{\"type\":\"pgs\",\"error_code\":0,\"error_msg\":\"\"}");
}

int CS_hubSetAuthDialogClear(void) { return 0; }
int CS_hubStoreCurrentUserId(void) { return 0; }

int CS_hubGetStoredUserIdInfoList(CS_HubCB cb, void *ud)
{
    return hub_answer(cb, ud, "{\"type\":\"stored\",\"error_code\":0,\"error_msg\":\"\",\"list\":[]}");
}

int CS_hubDeleteStoredUserId(const char *uid) { (void)uid; return 0; }

/* 0x001317a0 size 16 */
unsigned char CS_hubIsLoginTempUser(void) { return _isGuestUserLogined; }

/* ======================================================================== */
/* ActiveUser                                                                 */
/* ======================================================================== */

static CS_ActiveUserNotifier g_activeUserCB;
static CS_ActiveUserNotifier g_userAgreeCB;
static char g_activeUserLanguage[16];
static char g_serverId[64];
static char g_channel[32] = "HIVE";

static void notify_state(void *arg)
{
    intptr_t packed = (intptr_t)arg;
    CS_ActiveUserNotifier cb = (packed & 1) ? g_userAgreeCB : g_activeUserCB;
    if (cb) cb((int)(packed >> 1));
}

static void defer_notify(int agree, int state)
{
    cs_defer(notify_state, (void *)(((intptr_t)state << 1) | (agree ? 1 : 0)));
}

void CS_ActiveUserSetLogged(int logged) { (void)logged; }
void CS_ActiveUserSetEnableRequestStoragePermission(void) {}

void CS_ActiveUserGetVersion(char *out, int out_size)
{
    if (out && out_size > 0) snprintf(out, (size_t)out_size, "%s", "offline");
}

/* ActiveUser.start: device registration; the notifier gets 0 = DID ready
 * (1 = failure, which ends at the GET_USER_DID_FAIL popup and exit: B1). */
void CS_ActiveUserStart(void) { defer_notify(0, 0); }
void CS_ActiveUserStartEx(int server) { (void)server; defer_notify(0, 0); }
void CS_ActiveUserStartWithoutNotice(int server, int flag) { (void)server; (void)flag; defer_notify(0, 0); }

void CS_UserAgreeSetCallback(CS_ActiveUserNotifier cb) { g_userAgreeCB = cb; }
void CS_ActiveUserSetCallback(CS_ActiveUserNotifier cb) { g_activeUserCB = cb; }

/* getDID: a strdup'd string (the original returned a strdup or "0"). */
const char *CS_ActiveUserGetDID(void)
{
    char *s = (char *)malloc(strlen(local_did()) + 1);
    if (s) strcpy(s, local_did());
    return s ? s : "0";
}

void CS_ActiveUserSetServerId(const char *id) { snprintf(g_serverId, sizeof g_serverId, "%s", id ? id : ""); }
void CS_ActiveUserUpdateServerId(const char *id) { CS_ActiveUserSetServerId(id); }

/* Update notices: "no notice" (popup state 0, empty info). */
typedef struct { CS_NoticeShowCB show; CS_NoticeInfoCB info; } NoticeArgs;
static void notice_deliver(void *arg)
{
    NoticeArgs *n = (NoticeArgs *)arg;
    if (n->show) n->show(0);
    if (n->info) n->info(0, "{}");
    free(n);
}
static void defer_notice(CS_NoticeShowCB show, CS_NoticeInfoCB info)
{
    NoticeArgs *n = (NoticeArgs *)calloc(1, sizeof *n);
    if (!n) return;
    n->show = show;
    n->info = info;
    cs_defer(notice_deliver, n);
}
void CS_UpdateNoticeShowPopup(CS_NoticeShowCB cb) { defer_notice(cb, NULL); }
void CS_UpdateNoticeGetPopupInfo(CS_NoticeInfoCB cb) { defer_notice(NULL, cb); }

static CS_PermissionViewCB g_permViewCB;
static void perm_view_deliver(void *arg) { (void)arg; if (g_permViewCB) g_permViewCB("{}"); }
void CS_ActiveUserGetPermissionViewData(CS_PermissionViewCB cb) { g_permViewCB = cb; cs_defer(perm_view_deliver, NULL); }

static CS_UserPermissionsCB g_userPermCB;
static void user_perm_deliver(void *arg) { (void)arg; if (g_userPermCB) g_userPermCB(0, "{}", "{}"); }
void CS_ActiveUserRequestUserPermissions(const char *json, CS_UserPermissionsCB cb)
{
    (void)json;
    g_userPermCB = cb;
    cs_defer(user_perm_deliver, NULL);
}

void CS_ActiveUserSetGameLanguage(const char *lang)
{
    snprintf(g_activeUserLanguage, sizeof g_activeUserLanguage, "%s", lang ? lang : "");
}
void CS_ActiveUserUpdateGameLanguage(const char *lang) { CS_ActiveUserSetGameLanguage(lang); }
void CS_SetMinTimeoutSeconds(int seconds) { (void)seconds; }
void CS_ActiveUserSetPermissionViewState(int show) { (void)show; }
void CS_ActiveUserSendFunnelsLogs(const char *a, const char *b) { (void)a; (void)b; }
int  CS_SetEmergencyModeWithUid(const char *uid) { (void)uid; return 0; }
void CS_SetAnalyticsLogSettings(int a, int b, int c) { (void)a; (void)b; (void)c; }
int  CS_SendAnalyticsLog(const char *json) { (void)json; return 0; }
void CS_SetModuleOrientation(int orientation) { (void)orientation; }
/* Hercules (B8) is Java-only and never enabled from native. */
void CS_SetUseHercules(int use) { (void)use; }

/* Terms of service: agreed (the notifier gets 0, as ActiveUser does when the
 * terms were accepted before). */
void CS_UserAgreeShowTermsUI(void) { defer_notify(1, 0); }
void CS_UserAgreeShowTermsUIEx(const char *lang, void *unused) { (void)lang; (void)unused; defer_notify(1, 0); }

static char *dup_cstr(const char *s)
{
    char *d = (char *)malloc(strlen(s) + 1);
    if (d) strcpy(d, s);
    return d;
}

const char *CS_GetHiveCountry(void)
{
    char cc[8] = "US";
    CS_hlpGetCountryCode(cc, sizeof cc);
    return dup_cstr(cc);
}

const char *CS_GetChannel(void) { return dup_cstr(g_channel); }
void CS_SetChannel(const char *channel) { snprintf(g_channel, sizeof g_channel, "%s", channel ? channel : ""); }
int  CS_ActiveUserGetLegalGuardianConsentAgree(void) { return 1; }
void CS_ActiveUserSetAuthV1Agreement(int v) { (void)v; }

/* Age range (B10): ActiveUser answered status 4 ("no age range / not
 * applicable", what Java sends when AuthV4 returns none) with ages -1/-1.
 * Inotia_AgeRangeCB blocks only on 3 and 5. */
typedef struct { CS_AgeRangeCB cb; CS_AgeRangeExCB cbEx; } AgeArgs;
static void age_deliver(void *arg)
{
    AgeArgs *a = (AgeArgs *)arg;
    if (a->cb) a->cb(1, 4, -1, -1, "", "");
    if (a->cbEx) a->cbEx(1, 4, -1, -1, "", "", 0);
    free(a);
}
static void defer_age(CS_AgeRangeCB cb, CS_AgeRangeExCB cbEx)
{
    AgeArgs *a = (AgeArgs *)calloc(1, sizeof *a);
    if (!a) return;
    a->cb = cb;
    a->cbEx = cbEx;
    cs_defer(age_deliver, a);
}
void CS_ActiveUserGetAgeRange(CS_AgeRangeCB cb) { defer_age(cb, NULL); }
void CS_ActiveUserGetAgeRangeEx(CS_AgeRangeExCB cb) { defer_age(NULL, cb); }
void CS_ActiveUserShowAgeRangeUpdatePermission(const char *json, CS_AgeRangeCB cb) { (void)json; defer_age(cb, NULL); }
void CS_ActiveUserShowAgeRangeUpdatePermissionEx(const char *json, CS_AgeRangeExCB cb) { (void)json; defer_age(NULL, cb); }
void CS_ActiveUserSetUseGoogleCredentialSignIn(int v) { (void)v; }
int  CS_ActiveUserGetUseGoogleCredentialSignIn(void) { return 0; }

/* ======================================================================== */
/* InAppV4 (B5): the market is unavailable                                    */
/* ======================================================================== */

static const CS_IapV4Result kIapFail = { CS_IAPV4_NOT_SUPPORTED, -1 };
static const char kIapMsg[] = "store not available offline";

typedef struct {
    int kind;
    void *cb;
} IapArgs;

enum { IAP_MARKET, IAP_PRODUCTS, IAP_PURCHASE, IAP_RESTORE, IAP_FINISH, IAP_BALANCE, IAP_PROMOTE };

static void iap_deliver(void *arg)
{
    IapArgs *a = (IapArgs *)arg;
    switch (a->kind) {
    case IAP_MARKET:   ((CS_IapV4MarketListCB)a->cb)(kIapFail, kIapMsg, 0, NULL); break;
    case IAP_PRODUCTS: ((CS_IapV4ProductInfoCB)a->cb)(kIapFail, kIapMsg, 0, NULL); break;
    case IAP_PURCHASE: ((CS_IapV4PurchaseCB)a->cb)(kIapFail, kIapMsg, NULL); break;
    case IAP_RESTORE:  ((CS_IapV4RestoreCB)a->cb)(kIapFail, kIapMsg, 0, NULL); break;
    case IAP_FINISH:   ((CS_IapV4FinishCB)a->cb)(kIapFail, kIapMsg, ""); break;
    case IAP_BALANCE:  ((CS_IapV4BalanceCB)a->cb)(kIapFail, kIapMsg, 0); break;
    case IAP_PROMOTE:  ((CS_IapV4PromoteCB)a->cb)(kIapFail, kIapMsg, ""); break;
    default: break;
    }
    free(a);
}

static void iap_fail(int kind, void *cb)
{
    IapArgs *a;
    if (cb == NULL) return;
    a = (IapArgs *)malloc(sizeof *a);
    if (!a) return;
    a->kind = kind;
    a->cb = cb;
    cs_defer(iap_deliver, a);
}

void CS_IapV4SetLifecycleCB(CS_IapV4LifecycleCB cb) { (void)cb; }
void CS_IapV4MarketConnect(CS_IapV4MarketListCB cb) { iap_fail(IAP_MARKET, (void *)cb); }
void CS_IapV4GetMarketProductInfo(const char **ids, int count, CS_IapV4ProductInfoCB cb)
{
    (void)ids; (void)count;
    iap_fail(IAP_PRODUCTS, (void *)cb);
}
void CS_IapV4GetProductInfo(CS_IapV4ProductInfoCB cb) { iap_fail(IAP_PRODUCTS, (void *)cb); }
void CS_IapV4GetSubscriptionProductInfo(CS_IapV4ProductInfoCB cb) { iap_fail(IAP_PRODUCTS, (void *)cb); }
void CS_IapV4Purchase(const char *pid, const char *payload, CS_IapV4PurchaseCB cb)
{
    (void)pid; (void)payload;
    iap_fail(IAP_PURCHASE, (void *)cb);
}
void CS_IapV4PurchaseWithQuantity(const char *pid, const char *payload, int quantity, CS_IapV4PurchaseCB cb)
{
    (void)pid; (void)payload; (void)quantity;
    iap_fail(IAP_PURCHASE, (void *)cb);
}
void CS_IapV4PurchaseSubscription(const char *pid, const char *old_pid, const char *payload, CS_IapV4PurchaseCB cb)
{
    (void)pid; (void)old_pid; (void)payload;
    iap_fail(IAP_PURCHASE, (void *)cb);
}
void CS_IapV4Restore(CS_IapV4RestoreCB cb) { iap_fail(IAP_RESTORE, (void *)cb); }
void CS_IapV4RestoreSubscription(CS_IapV4RestoreCB cb) { iap_fail(IAP_RESTORE, (void *)cb); }
void CS_IapV4TransactionFinish(const char *market_pid, CS_IapV4FinishCB cb)
{
    (void)market_pid;
    iap_fail(IAP_FINISH, (void *)cb);
}
void CS_IapV4SetMarketSelection(CS_IapV4MarketListCB cb) { iap_fail(IAP_MARKET, (void *)cb); }
void CS_IapV4ShowMarketSelection(CS_IapV4MarketListCB cb) { iap_fail(IAP_MARKET, (void *)cb); }
void CS_IapV4GetBalanceInfo(CS_IapV4BalanceCB cb) { iap_fail(IAP_BALANCE, (void *)cb); }
void CS_IapV4ShowCharge(CS_IapV4BalanceCB cb) { iap_fail(IAP_BALANCE, (void *)cb); }
void CS_IapV4CheckPromotePurchase(CS_IapV4PromoteCB cb) { iap_fail(IAP_PROMOTE, (void *)cb); }
int  CS_IapV4GetSelectedMarket(void) { return 0; }
const char *CS_IapV4GetAccountUuid(void) { return dup_cstr(""); }
const char *CS_IapV4GetVersion(void) { return "offline"; }

static CS_IapV4MessagesCB g_iapMessagesCB;
static void iap_messages_deliver(void *arg) { (void)arg; if (g_iapMessagesCB) g_iapMessagesCB(-1); }
void CS_IapV4ShowInAppMessages(int category, CS_IapV4MessagesCB cb)
{
    (void)category;
    g_iapMessagesCB = cb;
    cs_defer(iap_messages_deliver, NULL);
}
void CS_IapV4GetConsumeInfoAgreement(void) {}
void CS_IapV4ShowConsumeInfoAgreement(void) {}

/* JNI string helpers: here the "jstring" is already a C string. */
char *CS_IapV4JstringToChar(const char *s) { return s ? dup_cstr(s) : NULL; }
char **CS_IapV4JstringArrayToCharP(const char **arr, int count)
{
    char **out;
    if (arr == NULL || count <= 0) return NULL;
    out = (char **)calloc((size_t)count, sizeof *out);
    if (!out) return NULL;
    for (int i = 0; i < count; i++) out[i] = arr[i] ? dup_cstr(arr[i]) : NULL;
    return out;
}

/* ======================================================================== */
/* Mercury (cross promotion banners, review popups): nothing to show         */
/* ======================================================================== */

void CS_MercurySetCallBack(void (*cb)(int event, int data)) { (void)cb; }
void CS_MercuryShowEx(const char *uid, int type, const char *param) { (void)uid; (void)type; (void)param; }
const char *CS_MercuryGetVersion(void) { return "offline"; }
void CS_MercurySetBannerOnGameWindow(int on) { (void)on; }
int  CS_MercuryGetBadge(void) { return 0; }
void CS_MercuryGetCustomViewInfo(const char *key, void (*cb)(const char *json)) { (void)key; (void)cb; }
void CS_MercuryShowReviewPopup(const char *a, const char *b, const char *c, void (*cb)(int))
{
    (void)a; (void)b; (void)c; (void)cb;
}
void CS_MercuryShowNativeReviewPopup(const char *a, const char *b, const char *c, void (*cb)(int))
{
    (void)a; (void)b; (void)c; (void)cb;
}
void CS_MercuryShowMoregamesPopup(const char *a, const char *b, const char *c, void (*cb)(int))
{
    (void)a; (void)b; (void)c; (void)cb;
}
void CS_MercuryRequestUAInfo(void (*cb)(int ok, const char *json)) { (void)cb; }
void CS_MercuryGetBannerInfo(void (*cb)(int ok, const char *json)) { (void)cb; }
void CS_MercuryInitImageLoader(void) {}
void CS_MercuryRequestUALinkShare(const char *json, void (*cb)(int ok, const char *json2)) { (void)json; (void)cb; }
void CS_MercurySetCrossPromotionBannerShowing(int on) { (void)on; }
int  CS_MercuryGetCrossPromotionBannerShowing(void) { return 0; }
