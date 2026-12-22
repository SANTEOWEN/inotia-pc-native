/* The online services: Hive login, ActiveUser start-up, in-app billing. */
#include "game/sys/hub.h"

#include <stddef.h>

#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/todo.h"
#include "platform/cs/jni.h"

#define HUB_APP_ID "com.com2us.inotia4.normal.freefull.google.global.android.common"
#define TEXTDATA_NO_NETWORK 0x4e /* TEXTDATABASE row (name invented) */
#define RESTORE_STARTED 'e'      /* bRestoreComplete (name invented) */

static int nStateFirstLogin;              /* 0x2d9100 */
static unsigned char bNeedMigration;      /* 0x2d9104 */
static unsigned char bNeedTransition;     /* 0x2d9105 */
static unsigned char bNeedGemPopup;       /* 0x2d9106 */
unsigned char _isGuestUserLogined;
unsigned char _isAuthUser;
static unsigned char bBackupProcessFlag;  /* 0x2d910d */
static unsigned char bRestoreComplete = 100; /* 0x2d5c90 */
static uint64_t g_gemCount = 5;           /* 0x2d5c98 */

static int s_nBlockedAgeRange;  /* 0x2ea948 */
static int s_nAgeRangeRetry;    /* 0x2ea9b8 */

/* 0x30e548..0x30e560 */
static int lebicount;
static int hubloginstate;
static int inappstate;
static int inappfirstselect;
static int appfirststart;
static int inapprestorecall;
static int _gameDataManager;

/* ---- reply handlers -------------------------------------------------------- */

/* 0x131c48 size 448 */
static void hubCallbackAuth(const char *szJson, void *pUser)
{
    (void)szJson;
    (void)pUser;
    INOTIA_TODO("hubCallbackAuth");
}

/* 0x131a88 size 304 */
static void hubCallbackDialog(const char *szJson, void *pUser)
{
    (void)szJson;
    (void)pUser;
    INOTIA_TODO("hubCallbackDialog");
}

/* 0x13267c size 388 */
static void hubCallbackGuestAcquire(const char *szJson, void *pUser)
{
    (void)szJson;
    (void)pUser;
    INOTIA_TODO("hubCallbackGuestAcquire");
}

/* 0x13188c size 484 */
static void hubCallbackRegisteredDevice(const char *szJson, void *pUser)
{
    (void)szJson;
    (void)pUser;
    INOTIA_TODO("hubCallbackRegisteredDevice");
}

/* 0x132b98 size 344 */
static void hubCallbackMigration(const char *szJson, void *pUser)
{
    (void)szJson;
    (void)pUser;
    INOTIA_TODO("hubCallbackMigration");
}

/* 0x133d28 size 4: empty */
static void hubMercuryCB(int nEvent, int nData)
{
    (void)nEvent;
    (void)nData;
}

/* ---- state ------------------------------------------------------------------ */

/* 0x1317b0 size 16 */
int isAuthUser(void)
{
    return _isAuthUser;
}

/* 0x130740 size 16 */
int GetHubFirstLoginState(void)
{
    return nStateFirstLogin;
}

/* 0x130750 size 16 */
void SetHubFirstLoginState(int nState)
{
    nStateFirstLogin = nState;
}

/* 0x1306fc size 8 */
void C2S_HubGameExit(void)
{
    CS_knlExit(0);
}

/* 0x130704 size 16 */
int C2S_HubCheckRestoreComplete(void)
{
    return bRestoreComplete;
}

/* 0x130714 size 16 */
void C2S_HubSetRestoreComplete(int nState)
{
    bRestoreComplete = (unsigned char)nState;
}

/* 0x130724 size 28 */
void C2S_HubUninitialize(void)
{
    if (bRestoreComplete == RESTORE_STARTED)
        SAVE_UnMerge();
}

/* 0x130760 size 16 */
void C2S_HubBackupProcessState(int bRunning)
{
    bBackupProcessFlag = (unsigned char)bRunning;
}

/* 0x130770 size 16 */
int C2S_HubGetBackupProcess(void)
{
    return bBackupProcessFlag;
}

/* 0x130780 size 336 */
void C2S_HubMain(void)
{
    char szGuest[HUB_PROPERTY_SIZE] = { 0 };

    if (CS_netGetActiveNetwork() == 1) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_NETWORK, 0, NULL, 0);
        return;
    }
    if (_isAuthUser) {
        CS_hubShowDialog("home", hubCallbackDialog, NULL);
        return;
    }
    CS_hlpGetAppProperty("guestuid", szGuest, sizeof szGuest, NULL);
    if (szGuest[0] == '\0') {
        onHubAuth();
    } else {
        bNeedTransition = 1;
        CS_hubGuestAcquireUid(hubCallbackGuestAcquire, NULL);
    }
}

/* 0x1308d0 size 12 */
void C2S_HubRemoveSessionKey(void)
{
    CS_hlpRemoveAppProperty("sessionKey");
}

/* 0x1308dc size 28 */
void C2S_HubAutoLogin(void)
{
    CS_hubAsyncRequest("device/registered", NULL, hubCallbackRegisteredDevice, NULL);
}

/* 0x1308f8 size 4 */
void C2S_HubMigrationStart(void)
{
    onHubMigrationStart();
}

/* 0x1308fc size 16 */
int C2S_HubIsRequiredMigration(void)
{
    return bNeedMigration;
}

/* 0x13090c size 16 */
int C2S_HubIsRequiredTransition(void)
{
    return bNeedTransition;
}

/* 0x13091c size 16 */
void C2S_HubSetbNeedTransition(int bNeed)
{
    bNeedTransition = (unsigned char)bNeed;
}

/* 0x13092c size 16 */
int C2S_HubIsRequiredGemPopup(void)
{
    return bNeedGemPopup;
}

/* 0x13093c size 16 */
void C2S_HubSetbNeedGemPopup(int bNeed)
{
    bNeedGemPopup = (unsigned char)bNeed;
}

/* 0x13094c size 32: ignored while the count is still at its default of 5 */
void C2S_HubSetGemValue(int nGem)
{
    if (g_gemCount >= 6)
        g_gemCount = (uint64_t)(int64_t)nGem;
}

/* 0x13096c size 16 */
int64_t C2S_HubGetGemValue(void)
{
    return (int64_t)g_gemCount;
}

/* 0x130bac size 448 */
void C2S_HubBeginWithFlow(void)
{
    INOTIA_TODO("C2S_HubBeginWithFlow");
}

/* 0x130e38 size 48 */
void C2S_HubHandleError(void)
{
    if (STATE_nState == STATE_MAINMENU || STATE_nState == STATE_GAME) {
        CloseActivity();
        Network_NextInterrup();
    }
}

/* 0x131820 size 80 */
int C2S_HubInit(void)
{
    bNeedMigration = 0;
    if (CS_hubInitializeEx(HUB_APP_ID, 0) != 0)
        return 0;
    nStateFirstLogin = HUB_LOGIN_READY;
    return 1;
}

/* 0x133d1c size 12 */
void C2S_HubInitMercury(void)
{
    CS_MercurySetCallBack(hubMercuryCB);
}

/* 0x131c00 size 72 */
void onHubAuth(void)
{
    if (CS_hubAuth(hubCallbackAuth, NULL) != 0)
        C2S_HubHandleError();
}

/* 0x131bb8 size 72 */
void onHubMoreGames(void)
{
    if (CS_netGetActiveNetwork() == 1)
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_NETWORK, 0, NULL, 0);
    else
        CS_hubShowDialog("game", hubCallbackDialog, NULL);
}

/* 0x132a80 size 280: moves a login of the first Hub version */
void onHubMigrationStart(void)
{
    char szSession[256] = { 0 };
    char szUser[HUB_PROPERTY_SIZE] = { 0 };
    char szBody[320];

    CS_hlpGetAppProperty("sessionKey", szSession, sizeof szSession, NULL);
    CS_hlpGetAppProperty("uniqueUserId", szUser, sizeof szUser, NULL);
    if (szUser[0] == '\0' || szSession[0] == '\0')
        return;
    /* the original buffer is 0x100 bytes, too small for a full session key */
    CS_knlSprintk(szBody, "{\"uid\":\"%s\", \"sessionkey\": \"%s\"}", szUser, szSession);
    CS_hubAsyncRequest("migration/hubv1", szBody, hubCallbackMigration, NULL);
}

/* 0x12c550 size 4 */
void GotoHubMain(void)
{
    C2S_HubMain();
}

/* 0x12c54c size 4 */
void GotoShowMoreGames(void)
{
    onHubMoreGames();
}

/* 0x13a2e0 size 128: opened the Google Play achievements screen
 * (WrapperUserDefined.ShowAchievements); there is none on PC. */
void ShowAchievements(void)
{
}

/* 0x12c658 size 24 */
int OpenActivity(void)
{
    jOpenActivity();
    return 0;
}

/* 0x12c670 size 4 */
void CloseActivity(void)
{
    jCloseActivity();
}

/* ---- ActiveUser -------------------------------------------------------------- */

/* 0x17fdb8 size 4: empty */
void UserAgreeCallback(int nState)
{
    (void)nState;
}

/* 0x17fdbc size 100: 0 = the device is registered, 1 = it failed */
void ActiveUserCallback(int nState)
{
    CloseActivity();
    if (nState == 1) {
        SetHubFirstLoginState(HUB_LOGIN_FAILED);
    } else if (nState == 0) {
        OpenActivity();
        C2S_HubInit();
        C2S_HubMigrationStart();
        s_nAgeRangeRetry = 0;
        CS_ActiveUserGetAgeRange(Inotia_AgeRangeCB);
    }
}

/* 0x180000 size 104 */
void Inotia_AgeRangeCB(int bOk, int nAgeRange, int nLower, int nUpper, const char *szJson1,
                       const char *szJson2)
{
    (void)nLower;
    (void)nUpper;
    (void)szJson1;
    (void)szJson2;

    if (!bOk) {
        if (s_nAgeRangeRetry < 3) {
            s_nAgeRangeRetry++;
            CS_ActiveUserGetAgeRange(Inotia_AgeRangeCB);
            return;
        }
    } else {
        s_nAgeRangeRetry = 0;
        if (nAgeRange == 5 || nAgeRange == 3) {
            s_nBlockedAgeRange = nAgeRange;
            return;
        }
    }
    C2S_HubAutoLogin();
    C2S_HubInitMercury();
    Inotia_IapV4MarketConnect();
}

/* 0x17f15c size 20 */
int Inotia_IsAgeRangeBlocked(void)
{
    return s_nBlockedAgeRange != 0;
}

/* MainProcess reads the variable directly in the original. */
int Inotia_GetBlockedAgeRange(void)
{
    return s_nBlockedAgeRange;
}

/* ---- in-app billing ------------------------------------------------------------ */

/* 0x21a00c size 88 */
void variableinit(void)
{
    lebicount = 0;
    hubloginstate = 0;
    inappstate = 0;
    inappfirstselect = 0;
    appfirststart = 0;
    inapprestorecall = 0;
    _gameDataManager = 0;
}

/* 0x21a090 size 308: it also clears the price tables InAppV4ProductInfoCB
 * fills */
void Inotia_IapV4MarketConnect(void)
{
    CS_IapV4MarketConnect(InAppV4MarketListCB);
}

/* 0x21a1c4 size 180 */
void InAppV4MarketListCB(CS_IapV4Result result, const char *szMessage, int nCount,
                         const int *pMarket)
{
    (void)szMessage;

    if (result.code == CS_IAPV4_OK && nCount != 0) {
        CS_IapV4GetProductInfo(InAppV4ProductInfoCB);
        inappfirstselect++;
        if (pMarket[0] != 3)
            inappstate = 0;
        C2S_HubBeginWithFlow();
        return;
    }
    CloseActivity();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    if (NetworkStore_GetType() == 0)
        UIPlayPorting_bDrawFlag = 1;
    else if (NetworkStore_GetType() == 1)
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 0x12);
    NetworkStore_SetState(0);
}

/* 0x21a740 size 528 */
void InAppV4ProductInfoCB(CS_IapV4Result result, const char *szMessage, int nCount,
                          void *pProduct)
{
    (void)result;
    (void)szMessage;
    (void)nCount;
    (void)pProduct;
    INOTIA_TODO("InAppV4ProductInfoCB");
}

/* 0x21a278 size 4: empty */
void InApp_Uninitialize(void)
{
}

/* 0x12c500 size 20 */
int64_t Extend_GetActiveWiFi(void)
{
    return CS_netGetActiveNetwork();
}
