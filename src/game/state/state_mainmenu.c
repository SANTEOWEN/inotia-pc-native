/* STATE_MAINMENU: the title screen: the picture with six turning lights and
 * the buttons (start, settings, more games, Mercury, Hub, achievements). */
#include "game/state/state.h"

#include <stddef.h>
#include <string.h>

#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state_extern.h"
#include "game/sys/hub.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"
#include "platform/cs/cs.h"
#include "platform/cs/jni.h"

#define MERCURY_NOTICE (-14) /* CS_MercuryShowEx type (name invented) */

/* Parts of the title button image (names invented) */
enum {
    TITLEBUT_START = 0,
    TITLEBUT_SETTINGS = 1,
    TITLEBUT_MORE = 2,
    TITLEBUT_SETTINGS_ON = 3,
    TITLEBUT_MORE_ON = 4,
    TITLEBUT_START_ON = 5,
    TITLEBUT_START_GLOW = 8
};

/* Parts of IMGSYS_UI_TITLEMAIN_01 (names invented) */
enum {
    TITLEMAIN1_MERCURY = 18,
    TITLEMAIN1_HUB = 21
};

unsigned char UIMainMenu_bDrawFull;

/* Left/right key navigation between the three large buttons */
static UI_BUTTON_GRAPH mainMenuButtonGraph; /* 0x306058 */
static UI_BUTTON_NODE settingButtonNode;    /* 0x306070 */
static UI_BUTTON_NODE moreGameButtonNode;   /* 0x306098 */
static UI_BUTTON_NODE gameStartButtonNode;  /* 0x3060c0 */

static int64_t s_nFrame;                /* 0x3060e8 */
static ControlObject *s_pGroup;         /* 0x3060f0 */
static ControlObject *s_pStart;         /* 0x3060f8 */
static ControlObject *s_pSettings;      /* 0x306100 */
static ControlObject *s_pMoreGames;     /* 0x306108 */
static ControlObject *s_pMercury;       /* 0x306110 */
static ControlObject *s_pHub;           /* 0x306118 */
static ControlObject *s_pAchievements;  /* 0x306120 */
static SGL_Texture *s_pAchievementsImage; /* 0x306128 */

/* ---- the buttons --------------------------------------------------------------- */

/* 0x20c33c size 28 */
static void MainMenu_JoinSuccessOK(intptr_t nParam)
{
    (void)nParam;
    onHubAuth();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 0);
}

/* 0x20b044 size 316 */
static int64_t MainMenu_StartExe(ControlObject *pButton)
{
    char szText[1024] = " ";

    (void)pButton;
    SOUNDSYSTEM_Play(0);
    if (!isAuthUser()) {
        UIPopupMsg_CreateYesNo(
            GetCharStringFromPlist("config", "HUB_LOGIN_INFO", (unsigned)GetConfigLanguage()), 2,
            0, 0, MainMenu_HubLoginOK, MainMenu_HubLoginCancel, 0);
    } else if (!C2S_HubIsRequiredGemPopup()) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 0); /* the save slots */
    } else {
        C2S_HubSetbNeedGemPopup(0);
        CS_knlSprintk(szText,
                      GetCharStringFromPlist("hive", "Title_JoinSuccess",
                                             (unsigned)GetConfigLanguage()),
                      C2S_HubGetGemValue(), C2S_HubGetGemValue());
        UIPopupMsg_CreateOK(szText, 2, 0, MainMenu_JoinSuccessOK, 0);
    }
    return 1;
}

/* 0x20b180 size 40 */
static int64_t MainMenu_SettingsExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 2);
    return 1;
}

/* 0x20b1a8 size 32 */
static int64_t MainMenu_MoreGamesExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    GotoShowMoreGames();
    return 1;
}

/* 0x20b1c8 size 204: the user id it looks up is not used */
static int64_t ExeMercury(ControlObject *pButton)
{
    (void)pButton;
    if (CS_netGetActiveNetwork() == 1)
        UIPopupMsg_CreateOKFromTextData(0x4e, 0, NULL, 0); /* no network */
    else
        CS_MercuryShowEx(NULL, MERCURY_NOTICE, "");
    return 1;
}

/* 0x20b294 size 24 */
static int64_t ExeHubButton(ControlObject *pButton)
{
    (void)pButton;
    C2S_HubMain();
    return 1;
}

/* 0x20b2ac size 32 */
static int64_t MainMenu_AchievementsExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    ShowAchievements();
    return 1;
}

/* 0x20c324 size 4 */
void MainMenu_HubLoginOK(intptr_t nParam)
{
    (void)nParam;
    GotoHubMain();
}

/* 0x20c328 size 12 */
void MainMenu_HubLoginCancel(intptr_t nParam)
{
    (void)nParam;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 0);
}

static void MainMenu_ConnectionFailedOK(intptr_t nParam)
{
    (void)nParam;
    C2S_HubGameExit(); /* passed directly in the original */
}

/* 0x20b2cc size 32 */
static void STATE_OnEnterSelectButtonNodeChangeMainMenu(UI_BUTTON_NODE *pNode)
{
    ControlButton_GetData(pNode->pControl)->nState = CONTROLBUTTON_PRESSED;
}

/* 0x20b2ec size 28 */
static void STATE_OnExitSelectButtonNodeChangeMainMenu(UI_BUTTON_NODE *pNode)
{
    ControlButton_GetData(pNode->pControl)->nState = 0;
}

/* ---- enter and exit ---------------------------------------------------------------- */

static ControlObject *MainMenu_CreateButton(CONTROL_EXECUTEPROC fpExe, int64_t x, int64_t y,
                                            int64_t w, int64_t h)
{
    ControlObject *pButton = ControlButton_Create(s_pGroup, fpExe);

    ControlObject_SetRect(pButton, x, y, w, h);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    return pButton;
}

/* 0x20acc4 size 896 */
void STATE_EnterMainMenu(void)
{
    const int nAnchor = 0x302; /* bottom centre, by the way it is used */
    int nScreenW, nMargin;
    int64_t y;

    s_nFrame = 0;
    InputLayer_Create();
    s_pGroup = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(),
                                         SGL_GetScreenHeight());
    nScreenW = SGL_GetScreenWidth();

    y = (int64_t)((float)GetResolutionHeight() / 640.0f * 492.0f);
    s_pStart = MainMenu_CreateButton(MainMenu_StartExe, nScreenW / 2 - 184, y, 369, 124);
    ControlObject_SetAnchor(s_pStart, nAnchor);
    gameStartButtonNode.pControl = s_pStart;

    y = (int64_t)((float)GetResolutionHeight() / 640.0f * 470.0f);
    nMargin = CalcResolutionWidth() + 23;
    s_pSettings = MainMenu_CreateButton(MainMenu_SettingsExe, nMargin, y, 300, 92);
    ControlObject_SetAnchor(s_pSettings, nAnchor);
    settingButtonNode.pControl = s_pSettings;

    s_pMoreGames =
        MainMenu_CreateButton(MainMenu_MoreGamesExe, nScreenW - nMargin - 300, y, 300, 92);
    ControlObject_SetAnchor(s_pMoreGames, nAnchor);
    moreGameButtonNode.pControl = s_pMoreGames;

    s_pMercury = MainMenu_CreateButton(ExeMercury, 0, 0, 128, 128);
    s_pHub = MainMenu_CreateButton(ExeHubButton, nScreenW - 116, 0, 101, 68);
    s_pAchievements = MainMenu_CreateButton(MainMenu_AchievementsExe, nScreenW - 116, 78, 64, 64);
    if (s_pAchievementsImage == NULL)
        s_pAchievementsImage = GRPX_LoadImage("games_achievements_green.png");

    IMGSYS_UnLoadTitleImg();
    IMGSYS_LoadTitleImg();
    UIMainMenu_bDrawFull = 1;
    GAMESTATE_nState = 0;
    SV_IDInfoInit();
    SOUNDPLAY_MainMenu();
    GRP_Clear(0, 0, 0);

    mainMenuButtonGraph.pCurrent = &gameStartButtonNode;
    mainMenuButtonGraph.fpOnSelect = STATE_OnEnterSelectButtonNodeChangeMainMenu;
    mainMenuButtonGraph.fpOnDeselect = STATE_OnExitSelectButtonNodeChangeMainMenu;
    gameStartButtonNode.pLeft = &settingButtonNode;
    gameStartButtonNode.pRight = &moreGameButtonNode;
    settingButtonNode.pLeft = &moreGameButtonNode;
    settingButtonNode.pRight = &gameStartButtonNode;
    moreGameButtonNode.pLeft = &gameStartButtonNode;
    moreGameButtonNode.pRight = &settingButtonNode;
    if (KEY_usingInputCategory == 0)
        ControlButton_GetData(gameStartButtonNode.pControl)->nState = CONTROLBUTTON_PRESSED;
}

/* 0x20b308 size 140 */
void STATE_ExitMainMenu(void)
{
    memset(&mainMenuButtonGraph, 0, sizeof mainMenuButtonGraph);
    memset(&settingButtonNode, 0, sizeof settingButtonNode);
    memset(&moreGameButtonNode, 0, sizeof moreGameButtonNode);
    memset(&gameStartButtonNode, 0, sizeof gameStartButtonNode);
    TouchHandle_DeleteControl(s_pGroup);
    InputLayer_Destroy();
    IMGSYS_UnLoadTitleImg();
    if (s_pAchievementsImage != NULL) {
        GRPX_UnLoadImage(s_pAchievementsImage);
        s_pAchievementsImage = NULL;
    }
}

/* ---- process and keys ----------------------------------------------------------------- */

/* 0x20b394 size 152 */
void STATE_ProcessMainMenu(void)
{
    GRPX_Start();
    STATE_DrawMainMenu();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
    s_nFrame++;

    if (GetHubFirstLoginState() == HUB_LOGIN_FAILED && !Inotia_IsAgeRangeBlocked()) {
        CloseActivity();
        SetHubFirstLoginState(HUB_LOGIN_NONE);
        UIPopupMsg_CreateOK(
            GetCharStringFromPlist("config", "GET_USER_DID_FAIL", (unsigned)GetConfigLanguage()),
            2, 0, MainMenu_ConnectionFailedOK, 0);
    }
}

/* Inlined in both key handlers. */
static void MainMenu_ShowExitPopup(void)
{
    static const struct {
        const char *szTitle;
        const char *szMessage;
        const char *szButtons;
    } aText[LANGUAGE_COUNT] = {
        [LANGUAGE_ENGLISH] = { "Inotia4", "Would you like to end the game?", "Yes|No" },
        [LANGUAGE_KOREAN] = { "이노티아4", "게임을 종료하시겠습니까?", "예|아니오" },
        [LANGUAGE_CHINESE_SIMPLIFIED] = { "艾诺迪亚4", "是否结束游戏？", "是|否" },
        [LANGUAGE_CHINESE_TRADITIONAL] = { "艾諾迪亞4", "是否結束遊戲？", "是|否" },
        [LANGUAGE_JAPANESE] = { "イノティア戦記4", "ゲームを終了しますか？", "Yes|No" },
        [LANGUAGE_FRENCH] = { "Inotia4", "Quitter?", "Yes|No" },
        [LANGUAGE_GERMAN] = { "Inotia4", "Wirklich beenden?", "Yes|No" }
    };
    int nLanguage = GetConfigLanguage();

    jExitPopup(aText[nLanguage].szTitle, aText[nLanguage].szMessage, aText[nLanguage].szButtons);
}

/* 0x20b42c size 420 */
void STATE_PressKeyMainMenu(int nKey)
{
    if (KEY_bPressed) {
        if (KEYSET_HasCodeImpl(nKey, KEYSET_LEFT)) {
            UI_BUTTON_GRAPH_MoveLeft(&mainMenuButtonGraph);
            KEY_bPressed = 0;
        } else if (KEYSET_HasCodeImpl(nKey, KEYSET_RIGHT)) {
            UI_BUTTON_GRAPH_MoveRight(&mainMenuButtonGraph);
            KEY_bPressed = 0;
        }
    }
    if (KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        MainMenu_ShowExitPopup();
    KEY_bPressed = 0;
}

/* 0x20b5d0 size 360 */
void STATE_ReleaseKeyMainMenu(int nKey)
{
    if (KEY_bReleased && KEYSET_HasCodeImpl(nKey, KEYSET_OK)) {
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&mainMenuButtonGraph);
        KEY_ResetReleased();
    }
    if (KEY_bReleased) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
            MainMenu_ShowExitPopup();
        KEY_bPressed = 0;
    }
    KEY_ResetReleased();
}

/* 0x20b738 size 4: empty */
void STATE_ResumeMainMenu(void)
{
}

/* 0x20c338 size 4: empty */
void STATE_TouchMainMenu(void)
{
}

/* 0x20c2fc size 36: a menu over this one was closed */
void STATE_ShowModuleMainMenu(void)
{
    if (KEY_usingInputCategory == 0)
        mainMenuButtonGraph.fpOnSelect(mainMenuButtonGraph.pCurrent);
}

/* 0x20c320 size 4: empty */
void STATE_HideModuleMainMenu(void)
{
}

/* ---- drawing ----------------------------------------------------------------------------- */

static void MainMenu_DrawImagePart(int nImage, int nPart, int x, int y, int nAlign, int nMode,
                                   int nAlpha)
{
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nPart), nAlign, nMode,
                  nAlpha);
}

/* Six turning lights whose brightness swings up and down. */
static void MainMenu_DrawLights(int xBase, int yBase)
{
    static const struct {
        int x, y;
        int nPart;
        int nAngle;     /* start value */
        int nDim;       /* start and lowest value; 100 = not visible */
        int nStep;
    } aLight[6] = {
        { 237, 133, TITLEMAIN2_LIGHT_1, 0, 60, 2 },
        { 730, 97, TITLEMAIN2_LIGHT_1, 90, 50, 1 },
        { 197, 470, TITLEMAIN2_LIGHT_1, 90, 60, 2 },
        { 750, 473, TITLEMAIN2_LIGHT_1, 180, 30, 1 },
        { 162, 285, TITLEMAIN2_LIGHT_2, 0, 50, 1 },
        { 785, 285, TITLEMAIN2_LIGHT_2, 180, 40, 2 }
    };
    static struct {
        int nAngle;
        int nDim;
        int bRising;
    } s_aLight[6]; /* 0x306130..0x306195 */
    int i;

    for (i = 0; i < 6; i++) {
        if (s_nFrame == 0) {
            s_aLight[i].nAngle = aLight[i].nAngle;
            s_aLight[i].nDim = aLight[i].nDim;
            s_aLight[i].bRising = 1;
        }
        s_aLight[i].nAngle = (s_aLight[i].nAngle + 1) % 360;
        s_aLight[i].nDim += s_aLight[i].bRising ? aLight[i].nStep : -aLight[i].nStep;
        if (s_aLight[i].nDim < aLight[i].nDim)
            s_aLight[i].bRising = 1;
        else if (s_aLight[i].nDim > 100)
            s_aLight[i].bRising = 0;
        GRPX_Rotate = s_aLight[i].nAngle;
        MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_02, aLight[i].nPart, xBase + aLight[i].x,
                               yBase + aLight[i].y, GRPX_ALIGN_LEFT, 2, 100 - s_aLight[i].nDim);
    }
    GRPX_Rotate = 0;
}

/* The line at the bottom: version number and copyright. */
static void MainMenu_DrawFooter(void)
{
    static const struct {
        int nPart, x;
    } aPart[12] = {
        { 20, -28 }, { 19, 32 },  { 9, 44 },  { 17, 54 },  { 9, 64 },   { 13, 74 },
        { 6, 89 },   { 8, 239 },  { 7, 249 }, { 11, 253 }, { 7, 263 },  { 9, 267 }
    };
    int x = (SGL_GetScreenWidth() - 261) / 2;
    int y = SGL_GetScreenHeight() - 25;
    int i;

    for (i = 0; i < 12; i++)
        MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, aPart[i].nPart, x + aPart[i].x, y,
                               GRPX_ALIGN_LEFT, 1, 0);
}

static void MainMenu_DrawButton(ControlObject *pButton, int nPart, int nPartOn)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int bOn = ControlButton_GetData(pButton)->nState == CONTROLBUTTON_PRESSED;

    MainMenu_DrawImagePart(GetGroupTitleImgType(), bOn ? nPartOn : nPart, (int)rect.nX,
                           (int)rect.nY, GRPX_ALIGN_LEFT, 1, 0);
}

static void MainMenu_DrawStartGlow(void)
{
    static int s_nGlow;     /* 0x306198 */
    static int s_bRising;   /* 0x3061a0 */
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pStart);

    if (s_nFrame == 0) {
        s_nGlow = 100;
        s_bRising = 0;
    }
    s_nGlow += s_bRising ? 5 : -5;
    if (s_nGlow < 0)
        s_bRising = 1;
    else if (s_nGlow > 100)
        s_bRising = 0;
    MainMenu_DrawImagePart(GetGroupTitleImgType(), TITLEBUT_START_GLOW, (int)rect.nX + 9,
                           (int)rect.nY - 12, GRPX_ALIGN_LEFT, 1, s_nGlow);
}

/* 0x20b73c size 3008 */
void STATE_DrawMainMenu(void)
{
    UIRECT rect;
    int x, y;

    /* the picture, as in GAMELOADER_DrawBackGround */
    x = GetResolutionWidth() / 2 - GetScalePlusW() - 300;
    y = GetResolutionHeight() / 2 - GetScalePlusH();
    GRPX_Scale = (intptr_t)(GetScalevalue() * 100.0f);
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LEFT, x, y, GRPX_ALIGN_CENTER, 1, 0);
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_02, TITLEMAIN2_RIGHT,
                           x + (int)(GetScalevalue() * 100.0f) * 6, y, GRPX_ALIGN_CENTER, 1, 0);
    GRPX_Scale = 100;
    MainMenu_DrawLights(CalcResolutionWidth(), CalcResolutionHeight());
    if (!UIMainMenu_bDrawFull)
        return;

    x = SGL_GetScreenWidth() / 2;
    y = SGL_GetScreenHeight() / 2;
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LOGO, x - 1, y - 100,
                           GRPX_ALIGN_CENTER, 1, 0);
    y += IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_LOGO)->nHeight / 2 - 99;
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_SUBTITLE_LEFT, x - 14, y,
                           GRPX_ALIGN_RIGHT, 1, 0);
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_SUBTITLE_RIGHT, x - 14, y,
                           GRPX_ALIGN_LEFT, 1, 0);
    MainMenu_DrawFooter();

    MainMenu_DrawButton(s_pStart, TITLEBUT_START, TITLEBUT_START_ON);
    MainMenu_DrawStartGlow();
    MainMenu_DrawButton(s_pSettings, TITLEBUT_SETTINGS, TITLEBUT_SETTINGS_ON);
    MainMenu_DrawButton(s_pMoreGames, TITLEBUT_MORE, TITLEBUT_MORE_ON);
    rect = ControlObject_GetAbsoluteRect(s_pMercury);
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_MERCURY, (int)rect.nX, (int)rect.nY,
                           GRPX_ALIGN_LEFT, 1, 0);
    rect = ControlObject_GetAbsoluteRect(s_pHub);
    MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_01, TITLEMAIN1_HUB, (int)rect.nX, (int)rect.nY,
                           GRPX_ALIGN_LEFT, 1, 0);
    if (s_pAchievementsImage != NULL) {
        rect = ControlObject_GetAbsoluteRect(s_pAchievements);
        GRPX_Draw(s_pAchievementsImage, (int)rect.nX, (int)rect.nY, 1);
    }
}
