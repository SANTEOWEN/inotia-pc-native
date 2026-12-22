/* The online services: C2S_Hub* and onHub* (Hive login), ActiveUser start-up
 * and the in-app billing connection. The PC build's CS layer answers these
 * calls offline (cs_hive.c). */
#ifndef INOTIA_GAME_SYS_HUB_H
#define INOTIA_GAME_SYS_HUB_H

#include <stdint.h>

#include "platform/cs/cs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* nStateFirstLogin (names invented) */
enum {
    HUB_LOGIN_NONE = 0,
    HUB_LOGIN_READY = 1, /* the Hub library is initialised */
    HUB_LOGIN_FAILED = 2 /* the main menu shows an error and quits */
};

#define HUB_PROPERTY_SIZE 50 /* user ids kept as app properties */

extern unsigned char _isAuthUser;           /* 0x2d9109: logged in to Hive */
extern unsigned char _isGuestUserLogined;   /* 0x2d9107 */

int  isAuthUser(void);
int  GetHubFirstLoginState(void);
void SetHubFirstLoginState(int nState);

void    C2S_HubGameExit(void);
int     C2S_HubCheckRestoreComplete(void);
void    C2S_HubSetRestoreComplete(int nState);
void    C2S_HubUninitialize(void);
void    C2S_HubBackupProcessState(int bRunning);
int     C2S_HubGetBackupProcess(void);
void    C2S_HubMain(void);
void    C2S_HubRemoveSessionKey(void);
void    C2S_HubAutoLogin(void);
void    C2S_HubMigrationStart(void);
int     C2S_HubIsRequiredMigration(void);
int     C2S_HubIsRequiredTransition(void);
void    C2S_HubSetbNeedTransition(int bNeed);
int     C2S_HubIsRequiredGemPopup(void);
void    C2S_HubSetbNeedGemPopup(int bNeed);
void    C2S_HubSetGemValue(int nGem);
int64_t C2S_HubGetGemValue(void);
void    C2S_HubBeginWithFlow(void);
void    C2S_HubHandleError(void);
int     C2S_HubInit(void);
void    C2S_HubInitMercury(void);

void onHubAuth(void);
void onHubLogout(void);
void onHubMoreGames(void);
void onHubMigrationStart(void);
void GotoHubMain(void);
void GotoShowMoreGames(void);
void ShowAchievements(void);

/* HttpConnectPage pages (names invented): 1..4 save data transfer */
enum { HTTP_PAGE_SAVE_1 = 1, HTTP_PAGE_SAVE_3 = 3, HTTP_PAGE_SAVE_4 = 4, HTTP_PAGE_VERSION = 5,
       HTTP_PAGE_SLOT = 6 };
void HttpConnectPage(int64_t nPage, void *pParam);

/* Message boxes, run through PushMainThreadEvent */
void PopupNetError(void *pParam);
void PopupSaveFileError(void *pParam);
void PopupHiveLoginChoice(void *pParam);
void PopupLogout(void *pParam);
void PopupDeleteAccountSuccess(void *pParam);
void PopupDeleteAccountFailed(void *pParam);

int  OpenActivity(void);  /* the "please wait" spinner */
void CloseActivity(void);

void UserAgreeCallback(int nState);
void ActiveUserCallback(int nState);
void Inotia_AgeRangeCB(int bOk, int nAgeRange, int nLower, int nUpper, const char *szJson1,
                       const char *szJson2);
int  Inotia_IsAgeRangeBlocked(void);
int  Inotia_GetBlockedAgeRange(void); /* name invented: 0, or the range (3 or 5) */
void Inotia_IapV4MarketConnect(void);
void InAppV4MarketListCB(CS_IapV4Result result, const char *szMessage, int nCount,
                         const int *pMarket);
void InAppV4ProductInfoCB(CS_IapV4Result result, const char *szMessage, int nCount,
                          void *pProduct);
void InApp_Uninitialize(void);
void variableinit(void);

int64_t Extend_GetActiveWiFi(void);

#ifdef __cplusplus
}
#endif
#endif
