/* STATE_MAINMENU: the title screen: the picture with six turning lights and
 * the buttons (start, settings, achievements; once also more games, Mercury and Hub). */
#include "game/state/state.h"

#include <stddef.h>
#include <string.h>

#include "game/menu/achievementmenu.h"
#include "game/menu/gamemenu.h"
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
#include "platform/platform.h"

#define MERCURY_NOTICE (-14) /* CS_MercuryShowEx type (name invented) */

/* Parts of IMGSYS_UI_015, the buttons of the playing screen (names invented) */
enum {
    HUD_GEAR = 0,
    HUD_GLOW = 4
};

#define START_FONT      2 /* the largest */
#define START_FADE_STEP 4

/* Parts of IMGSYS_UI_TITLEMAIN_01 (names invented) */
enum {
    TITLEMAIN1_MERCURY = 18,
    TITLEMAIN1_HUB = 21
};

unsigned char UIMainMenu_bDrawFull;

/* PORT: offline. "More games" on the right and the small buttons for news and the hub
 * are left out; the one for the achievements is in the top right corner. */

/* Left/right key navigation between the large buttons */
static UI_BUTTON_GRAPH mainMenuButtonGraph; /* 0x306058 */
static UI_BUTTON_NODE settingButtonNode;    /* 0x306070 */
static UI_BUTTON_NODE gameStartButtonNode;  /* 0x3060c0 */
static UI_BUTTON_NODE s_AchievementsNode;   /* PORT */

static int64_t s_nFrame;                /* 0x3060e8 */
static ControlObject *s_pGroup;         /* 0x3060f0 */
static ControlObject *s_pStart;         /* 0x3060f8 */
static ControlObject *s_pSettings;      /* 0x306100 */
static ControlObject *s_pAchievements;  /* PORT */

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
            GetCharStringFromPlist("config", "HUB_LOGIN_INFO", (unsigned)GetConfigLanguage()), 1,
            0, 0, MainMenu_HubLoginOK, MainMenu_HubLoginCancel, 0);
    } else if (!C2S_HubIsRequiredGemPopup()) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, 0); /* the save slots */
    } else {
        C2S_HubSetbNeedGemPopup(0);
        CS_knlSprintk(szText,
                      GetCharStringFromPlist("hive", "Title_JoinSuccess",
                                             (unsigned)GetConfigLanguage()),
                      C2S_HubGetGemValue(), C2S_HubGetGemValue());
        UIPopupMsg_CreateOK(szText, 1, 0, MainMenu_JoinSuccessOK, 0);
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

/* PORT: went to Google Play */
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
    int nScreenW;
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

    /* PORT: an icon in the top left corner; the original had a large button left of
     * the start button */
    s_pSettings = MainMenu_CreateButton(MainMenu_SettingsExe, 8, 6, 88, 88);
    ControlObject_SetAnchor(s_pSettings, CONTROL_ANCHOR(CONTROL_ANCHOR_NEAR, CONTROL_ANCHOR_NEAR));
    settingButtonNode.pControl = s_pSettings;

    /* PORT: the same in the other corner */
    s_pAchievements = MainMenu_CreateButton(MainMenu_AchievementsExe, nScreenW - 96, 6, 88, 88);
    ControlObject_SetAnchor(s_pAchievements, CONTROL_ANCHOR(CONTROL_ANCHOR_FAR, CONTROL_ANCHOR_NEAR));
    s_AchievementsNode.pControl = s_pAchievements;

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
    gameStartButtonNode.pRight = &s_AchievementsNode; /* PORT: a ring of three */
    s_AchievementsNode.pLeft = &gameStartButtonNode;
    s_AchievementsNode.pRight = &settingButtonNode;
    settingButtonNode.pLeft = &s_AchievementsNode;
    settingButtonNode.pRight = &gameStartButtonNode;
    if (KEY_usingInputCategory == 0)
        ControlButton_GetData(gameStartButtonNode.pControl)->nState = CONTROLBUTTON_PRESSED;
}

/* 0x20b308 size 140 */
void STATE_ExitMainMenu(void)
{
    memset(&mainMenuButtonGraph, 0, sizeof mainMenuButtonGraph);
    memset(&settingButtonNode, 0, sizeof settingButtonNode);
    memset(&gameStartButtonNode, 0, sizeof gameStartButtonNode);
    memset(&s_AchievementsNode, 0, sizeof s_AchievementsNode);
    TouchHandle_DeleteControl(s_pGroup);
    InputLayer_Destroy();
    IMGSYS_UnLoadTitleImg();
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
            1, 0, MainMenu_ConnectionFailedOK, 0);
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
static void MainMenu_DrawLights(void)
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
        int x = aLight[i].x;
        int y = aLight[i].y;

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
        GAMELOADER_PlaceOnTitle(&x, &y);
        MainMenu_DrawImagePart(IMGSYS_UI_TITLEMAIN_02, aLight[i].nPart, x, y, GRPX_ALIGN_LEFT, 2,
                               100 - s_aLight[i].nDim);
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

/* PORT: only the word, which fades in and out; the original drew a button with
 * a glow on it. Bright as long as it is held. */
static void MainMenu_DrawStart(void)
{
    static const char *const aText[LANGUAGE_COUNT] = {
        [LANGUAGE_ENGLISH] = "Start",
        [LANGUAGE_KOREAN] = "시작",
        [LANGUAGE_CHINESE_SIMPLIFIED] = "开始",
        [LANGUAGE_CHINESE_TRADITIONAL] = "開始",
        [LANGUAGE_JAPANESE] = "スタート",
        [LANGUAGE_FRENCH] = "Commencer",
        [LANGUAGE_GERMAN] = "Start"
    };
    static int s_nAlpha;  /* 0x306198 */
    static int s_bRising; /* 0x3061a0 */
    const char *szText = aText[GetConfigLanguage()];
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pStart);
    int x = (int)(rect.nX + rect.nW / 2);
    int y = (int)(rect.nY + rect.nH / 2) - (int)GRPX_FontHeight[START_FONT] / 2;
    int nAlpha;
    int i;

    if (s_nFrame == 0) {
        s_nAlpha = 0;
        s_bRising = 1;
    }
    s_nAlpha += s_bRising ? START_FADE_STEP : -START_FADE_STEP;
    if (s_nAlpha <= 0)
        s_bRising = 1;
    else if (s_nAlpha >= 100)
        s_bRising = 0;
    nAlpha = s_nAlpha < 0 ? 0 : s_nAlpha > 100 ? 100 : s_nAlpha;
    GRPX_SetFontAlpha(nAlpha * nAlpha / 250); /* nine times over each other */
    GRPX_SetFontColorFromRGB(18, 14, 34);     /* the picture is pale there */
    for (i = 0; i < 9; i++)
        GRPX_DrawStringWithFont(szText, x + (i % 3 - 1) * 3, y + (i / 3 - 1) * 3, GRPX_ALIGN_CENTER,
                                START_FONT);
    GRPX_SetFontAlpha(nAlpha);
    GRPX_SetFontColorFromRGB(255, 255, 255);
    for (i = 0; i < 2; i++) /* a little bolder */
        GRPX_DrawStringWithFont(szText, x + i, y, GRPX_ALIGN_CENTER, START_FONT);
    GRPX_SetFontAlpha(100);
}

/* PORT: the gear of the playing screen; the original had a button with a text */
static void MainMenu_DrawSettings(void)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pSettings);
    int x = (int)(rect.nX + rect.nW / 2);
    int y = (int)(rect.nY + rect.nH / 2);

    MainMenu_DrawImagePart(IMGSYS_UI_015, HUD_GEAR, x, y, GRPX_ALIGN_CENTER, 1, 0);
    if (ControlButton_GetData(s_pSettings)->nState == CONTROLBUTTON_PRESSED)
        MainMenu_DrawImagePart(IMGSYS_UI_015, HUD_GLOW, x, y, GRPX_ALIGN_CENTER, 2, 0);
    if (plat_update_ready()) { /* hops a little */
        const int nHop = (int)(s_nFrame / 2 % 24);

        GAMEMENU_DrawUpdateMark(x + 27, y - 14 - (nHop < 6 ? nHop : nHop < 12 ? 12 - nHop : 0));
    }
}

/* PORT: as the gear */
static void MainMenu_DrawAchievements(void)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pAchievements);
    int x = (int)(rect.nX + rect.nW / 2);
    int y = (int)(rect.nY + rect.nH / 2);

    ACHIEVEMENTMENU_DrawEmblem(x, y);
    if (ControlButton_GetData(s_pAchievements)->nState == CONTROLBUTTON_PRESSED)
        MainMenu_DrawImagePart(IMGSYS_UI_015, HUD_GLOW, x, y, GRPX_ALIGN_CENTER, 2, 0);
}

/* 0x20b73c size 3008 */
void STATE_DrawMainMenu(void)
{
    int x, y;

    GAMELOADER_DrawTitlePicture();
    MainMenu_DrawLights();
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

    MainMenu_DrawStart();
    MainMenu_DrawSettings();
    MainMenu_DrawAchievements();
}
