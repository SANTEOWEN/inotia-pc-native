/* UIOption_* and the scene OPTION_MMENU: the settings opened from the main menu. */
#include <stddef.h>
#include <stdio.h>

#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/util.h"
#include "game/menu/controlsedit.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/patchnotes.h"
#include "game/sgl/sgl.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/soundsystem.h"
#include "platform/platform.h"

#define ROW_TOP    10
#define ROW_HEIGHT 67

/* PORT: the original's pictures, and around them the frame and the title of the other menus */
#define COLOR_LABEL 0xe2cb9e
#define COLOR_VALUE 0xffffff


/* Parts of IMGSYS_UI_TITLE_SETTINGS_01 (names invented) */
enum {
    SETTINGS_BACK_ON = 2,
    SETTINGS_BACK = 3,
    SETTINGS_PREV = 9,
    SETTINGS_PREV_ON = 10,
    SETTINGS_NEXT = 11,
    SETTINGS_NEXT_ON = 12
};

#define LOC_TITLE 0x1e /* of IMGSYS_UI_TITLESLOT_01 */

/* The rows, each with an arrow to either side of what is chosen, and below them the buttons
 * (names invented). PORT: "on" and "off" were two buttons each; offline, the rows "Data Backup" and
 * "HIVE Withdrawal" and the logout button are left out; auto-save, resolution, font, controls and
 * the patch notes are new. */
enum {
    ROW_SOUND = 0,
    ROW_EFFECT = 1,
    ROW_AUTO_SAVE = 2,
    ROW_LANGUAGE = 3,
    ROW_RESOLUTION = 4,
    ROW_FONT = 5,
    ROW_COUNT = 6
};
enum {
    OPTION_CONTROLS = UIOPTION_BUTTON_CONTROLS, /* 0..11: the arrows, two in a row */
    OPTION_NOTES = UIOPTION_BUTTON_NOTES,
#ifdef __ANDROID__
    OPTION_UPDATE = 14,
    OPTION_COUNT = 15
#else
    OPTION_COUNT = 14
#endif
};
#define PLATE_COUNT (OPTION_COUNT - OPTION_CONTROLS)

/* Places */
#define ROW_PAD     44
#define VALUE_LEFT  310 /* the two arrow buttons, side by side */
#define VALUE_HALF  200
#define ARROW_EDGE  132 /* from the middle of the value to an arrow */
#define ARROW_SCALE 56  /* percent */
#define PLATE_SPACE 82  /* the lowest part, for the buttons */
#define PLATE_WIDTH 234
#define PLATE_SCALE 78  /* percent */

/* The frame around the rows, and the title above it */
#define FRAME_PAD_X 20
#define FRAME_PAD_Y 10
#define TITLE_SPACE 62

static int s_nLanguage;                          /* 0x2d72c8 */
static ControlObject *s_pOptionParent;           /* 0x2e8360 */
static ControlObject *s_pOptionBase;             /* 0x2e8368 */
static ControlObject *s_pButtonGroup;            /* 0x2e8370 */
static ControlObject *s_apButton[OPTION_COUNT];  /* 0x2e8378 */
static UI_BUTTON_GRAPH s_OptionGraph;            /* 0x2e83f0 */
static UI_BUTTON_NODE s_aOptionNode[OPTION_COUNT]; /* 0x2e8408 */

static ControlObject *s_pSceneGroup;             /* 0x304290 */
static ControlObject *s_pBack;                   /* 0x304298 */
static ControlObject *s_pOptionGroup;            /* 0x3042a8 */

/* ---- UIOption ------------------------------------------------------------------ */

/* nStep: 1 or -1 */
static void UIOption_Step(int nRow, int nStep)
{
    switch (nRow) {
    case ROW_SOUND:
        APPINFO_SetVolume(APPINFO_GetVolume() == 6 ? 0 : 6);
        break;
    case ROW_EFFECT:
        APPINFO_SetGraphicValue(APPENV_GRAPHIC_WEATHER, APPINFO_GetWeather() == 0);
        break;
    case ROW_AUTO_SAVE:
        AUTOSAVE_Set(!AUTOSAVE_IsOn());
        break;
    case ROW_LANGUAGE:
        s_nLanguage = (s_nLanguage + nStep + LANGUAGE_COUNT) % LANGUAGE_COUNT;
        break;
    case ROW_RESOLUTION:
        APPINFO_StepResolution(nStep);
        APPINFO_ApplyDisplay();
        break;
    default:
        APPINFO_StepFont(nStep);
        APPINFO_ApplyDisplay();
        break;
    }
}

/* 0x16c478 size 412 */
int64_t UIOption_ButtonListExe(ControlObject *pControl)
{
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);

    switch (nButton) {
    case OPTION_CONTROLS:
        SOUNDSYSTEM_Play(2);
        CONTROLSEDIT_Open();
        break;
    case OPTION_NOTES:
        SOUNDSYSTEM_Play(2);
        PATCHNOTES_Open();
        break;
#ifdef __ANDROID__
    case OPTION_UPDATE:
        APPINFO_SaveEnv(); /* the installer ends the game */
        plat_android_check_update();
        break;
#endif
    default:
        if (nButton >= 0 && nButton < OPTION_CONTROLS)
            UIOption_Step((int)nButton / 2, nButton % 2 != 0 ? 1 : -1);
        break;
    }
    return CONTROL_HANDLED;
}

static void UIOption_SetFontColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB((int)(nRGB >> 16), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
}

/* 0x16c614 size 1048 */
static void UIOption_ButtonListDraw(ControlObject *pControl)
{
    static const char *const aName[] = { "Controls", "Patch notes", "Update" };
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int bPressed = MENU_IsPressed(pControl);

    if (nButton < OPTION_CONTROLS) {
        const int bNext = nButton % 2 != 0;
        const int x = bNext ? (int)rect.nX + ARROW_EDGE : (int)(rect.nX + rect.nW) - ARROW_EDGE;

        GAMEMENU_DrawPicture(IMGSYS_UI_TITLE_SETTINGS_01,
                             bNext ? (bPressed ? SETTINGS_NEXT_ON : SETTINGS_NEXT)
                                   : (bPressed ? SETTINGS_PREV_ON : SETTINGS_PREV),
                             x, (int)(rect.nY + rect.nH / 2), ARROW_SCALE, 1, 0);
        return;
    }
    GAMEMENU_DrawPlate(pControl, aName[nButton - OPTION_CONTROLS], PLATE_SCALE, bPressed, COLOR_VALUE);
#ifdef __ANDROID__
    if (nButton == OPTION_UPDATE && plat_update_ready())
        GAMEMENU_DrawUpdateMark((int)(rect.nX + rect.nW / 2) + 72, (int)(rect.nY + rect.nH / 2));
#endif
}

/* 0x16cb08 size 32 (name invented) */
static void UIOption_OnSelect(UI_BUTTON_NODE *pNode)
{
    ControlButton_GetData(pNode->pControl)->nState = CONTROLBUTTON_PRESSED;
}

/* 0x16cb28 size 28 (name invented) */
static void UIOption_OnDeselect(UI_BUTTON_NODE *pNode)
{
    ControlButton_GetData(pNode->pControl)->nState = CONTROLBUTTON_NORMAL;
}

/* PORT: the buttons are laid out by rows of two, the last ones side by side at the bottom */
static void UIOption_LayButton(int nButton)
{
    if (nButton < OPTION_CONTROLS)
        ControlObject_SetRect(s_apButton[nButton], VALUE_LEFT + nButton % 2 * VALUE_HALF,
                              ROW_TOP + nButton / 2 * ROW_HEIGHT, VALUE_HALF, ROW_HEIGHT);
    else
        ControlObject_SetRect(s_apButton[nButton],
                              (UIOPTION_WIDTH - PLATE_COUNT * PLATE_WIDTH) / 2 +
                                  (nButton - OPTION_CONTROLS) * PLATE_WIDTH,
                              UIOPTION_HEIGHT - PLATE_SPACE, PLATE_WIDTH, PLATE_SPACE);
}

/* 0x16c028 size 1104. PORT: 0x16ca2c and 0x16ca34, buttons for the names of the rows, are gone */
void UIOption_CreateMainControl(ControlObject *pParent)
{
    static const UI_BUTTON_NODE EmptyNode;
    int i;

    s_pOptionParent = pParent;
    s_pOptionBase = UI_CreateGroupBaseControl(pParent, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    s_pButtonGroup = UI_CreateGroupBaseControl(s_pOptionBase, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    for (i = 0; i < OPTION_COUNT; i++) {
        s_apButton[i] = ControlButton_Create(s_pButtonGroup, UIOption_ButtonListExe);
        ControlObject_SetControlEventCallType(s_apButton[i], CONTROL_CALL_ON_RELEASE);
        UIOption_LayButton(i);
        ControlButton_SetDrawProc(s_apButton[i], UIOption_ButtonListDraw);
        s_aOptionNode[i] = EmptyNode;
        s_aOptionNode[i].pControl = s_apButton[i];
    }

    s_OptionGraph.pCurrent = &s_aOptionNode[0];
    s_OptionGraph.fpOnSelect = UIOption_OnSelect;
    s_OptionGraph.fpOnDeselect = UIOption_OnDeselect;
    for (i = 0; i < OPTION_CONTROLS - 2; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 2]);
    for (i = 0; i < OPTION_CONTROLS; i += 2) {
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aOptionNode[i], &s_aOptionNode[i + 1]);
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aOptionNode[i + 1], &s_aOptionNode[i]);
    }
    for (i = OPTION_COUNT - 1; i >= OPTION_CONTROLS; i--) { /* the first ones last: the arrows lead to them */
        const int nSide = i > OPTION_CONTROLS;
        const int nNext = i + 1 < OPTION_COUNT ? i + 1 : OPTION_CONTROLS;

        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_CONTROLS - 2 + nSide], &s_aOptionNode[i]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[nSide]);
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aOptionNode[i], &s_aOptionNode[nNext]);
    }
    if (KEY_usingInputCategory == 0)
        UIOption_OnSelect(s_OptionGraph.pCurrent);
}

/* 0x16cb44 size 28 */
void UIOption_Enter(void)
{
    s_nLanguage = GetConfigLanguage();
}

/* 0x16cb60 size 60 */
void UIOption_Exit(void)
{
    if (s_nLanguage != GetConfigLanguage())
        GMAELOADER_SetLanguage((unsigned)s_nLanguage);
}

/* 0x16cb9c size 4: empty */
void UIOption_Process(void)
{
}

/* 0x16cba0 size 276, only the language. PORT: what is chosen, in words; pictures in the original */
static const char *UIOption_GetValue(int nRow)
{
    static const char *const aLanguage[LANGUAGE_COUNT] = { "English", "한국어", "简体中文", "繁體中文",
                                                           "日本語",  "Français", "Deutsch" };
    static const char *const aFont[APPENV_FONT_COUNT] = { "Silver", "Original", "System" };
    static char szLines[32];
    const int nResolution = APPINFO_GetResolution();

    switch (nRow) {
    case ROW_SOUND:
        return APPINFO_GetVolume() == 6 ? "On" : "Off";
    case ROW_EFFECT:
        return APPINFO_GetWeather() != 0 ? "On" : "Off";
    case ROW_AUTO_SAVE:
        return AUTOSAVE_IsOn() ? "On" : "Off";
    case ROW_LANGUAGE:
        return s_nLanguage >= 0 && s_nLanguage < LANGUAGE_COUNT ? aLanguage[s_nLanguage] : aLanguage[0];
    case ROW_RESOLUTION:
        snprintf(szLines, sizeof szLines, nResolution == APPENV_RESOLUTION_FULL ? "Full (%dp)" : "%dp",
                 APPINFO_GetResolutionLines(nResolution));
        return szLines;
    default:
        return aFont[APPINFO_GetFont()];
    }
}

/* PORT: the names of the rows, English in every language, and what is chosen */
static void UIOption_DrawRows(int x, int y)
{
    static const char *const aName[ROW_COUNT] = { "Sound",    "Light Effect", "Auto Save",
                                                    "Language", "Resolution",   "Font" };

    for (int i = 0; i < ROW_COUNT; i++) {
        const int nTextY = GAMEMENU_GetTextTop(y + ROW_TOP + i * ROW_HEIGHT + ROW_HEIGHT / 2, 1);

        UIOption_SetFontColor(COLOR_LABEL);
        GRPX_DrawStringWithFont(aName[i], x + ROW_PAD, nTextY, GRPX_ALIGN_LEFT, 1);
        UIOption_SetFontColor(COLOR_VALUE);
        GRPX_DrawStringWithFont(UIOption_GetValue(i), x + VALUE_LEFT + VALUE_HALF, nTextY, GRPX_ALIGN_CENTER, 1);
    }
    for (int i = 0; i < OPTION_COUNT; i++)
        ControlButton_Draw(s_apButton[i]);
}

/* 0x16ccb4 size 568. PORT: in a frame, with a title */
void UIOption_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pOptionBase);
    const int nMidX = (int)(rect.nX + rect.nW / 2);
    const int x = (int)rect.nX - FRAME_PAD_X, y = (int)rect.nY - FRAME_PAD_Y;
    const int w = (int)rect.nW + 2 * FRAME_PAD_X, h = (int)rect.nH + 2 * FRAME_PAD_Y;
    const int nTitleY = y - TITLE_SPACE / 2 - 4;

    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 50);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, nTitleY, 100, 1, 0);
    UIOption_SetFontColor(COLOR_VALUE);
    GRPX_DrawStringWithFont("Settings", nMidX, GAMEMENU_GetTextTop(nTitleY, 1), GRPX_ALIGN_CENTER, 1);
#ifdef __ANDROID__
    UIOption_SetFontColor(COLOR_LABEL);
    GRPX_DrawStringWithFont(plat_android_version(), x + w - 8, GAMEMENU_GetTextTop(nTitleY, 0), GRPX_ALIGN_RIGHT, 0);
#endif
    UIOption_DrawRows((int)rect.nX, (int)rect.nY);
}

/* 0x16ceec size 252 */
void UIOption_PressKey(int64_t nCode)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(nCode, KEYSET_LEFT))
        UI_BUTTON_GRAPH_MoveLeft(&s_OptionGraph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT))
        UI_BUTTON_GRAPH_MoveRight(&s_OptionGraph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_OptionGraph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_OptionGraph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&s_OptionGraph);
    else
        return;
    KEY_bPressed = 0;
}

/* 0x16cfe8 size 68 */
void UIOption_ReleaseKey(int64_t nCode)
{
    if (!KEY_bReleased || !KEYSET_HasCodeImpl(nCode, KEYSET_OK))
        return;
    UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_OptionGraph);
    KEY_ResetReleased();
}

/* ---- the scene ------------------------------------------------------------------ */

/* 0x2039b8 size 36 */
static int64_t OptionMMenu_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    STATE_ShowModuleMainMenu();
    return CONTROL_HANDLED;
}

/* 0x2039dc size 288 */
static void OptionMMenu_DrawBackButton(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, SETTINGS_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl))
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, SETTINGS_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
}

/* 0x20382c size 396 */
void Scene_Init_POPUP_SC_OPTION_MMENU(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();
    const int nTop = (nHeight - UIOPTION_HEIGHT + TITLE_SPACE) / 2; /* PORT: the title is above it */

    s_pSceneGroup = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pBack = ControlButton_Create(s_pSceneGroup, OptionMMenu_ButtonBackExe);
    ControlObject_SetControlEventCallType(s_pBack, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    ControlButton_SetDrawType(s_pBack, 5);
    ControlButton_SetDrawProc(s_pBack, OptionMMenu_DrawBackButton);
    s_pOptionGroup = UI_CreateGroupBaseControl(s_pSceneGroup, (nWidth - UIOPTION_WIDTH) / 2,
                                               nTop, UIOPTION_WIDTH,
                                               UIOPTION_HEIGHT);
    UIOption_CreateMainControl(s_pOptionGroup);
    UIOption_Enter();
    CONTROLSEDIT_Create();
    PATCHNOTES_Create();
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01);
    SOUNDSYSTEM_StopAll();
}

/* 0x203dd8 size 188 */
static void Scene_Draw_POPUP_SC_OPTION_MMENU(void)
{
    GRPX_Start();
    GAMELOADER_DrawBackGround(0, 0);
    GRPX_Clear(0, 0, 0, 0x55);
    if (CONTROLSEDIT_IsOpen()) {
        GRPX_FillRectRGBAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0, 0, 0, 40);
        CONTROLSEDIT_Draw();
    } else if (PATCHNOTES_IsOpen()) {
        PATCHNOTES_Draw();
    } else {
        ControlButton_Draw(s_pBack);
        UIOption_Draw();
    }
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x203c28 size 28 */
void Scene_Process_POPUP_SC_OPTION_MMENU(void)
{
    UIOption_Process();
    PATCHNOTES_Process();
    Scene_Draw_POPUP_SC_OPTION_MMENU();
}

/* 0x203c44 size 68 */
void Scene_Terminate_POPUP_SC_OPTION_MMENU(void)
{
    UIOption_Exit();
    APPINFO_SaveEnv();
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    CONTROLSEDIT_Destroy();
    PATCHNOTES_Destroy();
    TouchHandle_DeleteControl(s_pSceneGroup);
    if (!SOUNDSYSTEM_bBGM)
        SOUNDPLAY_MainMenu();
}

/* 0x203c88 size 8 */
void Scene_Resume_POPUP_SC_OPTION_MMENU(void)
{
}

/* 0x203d4c size 104 */
static void Scene_Event_KeyPress_POPUP_SC_OPTION_MMENU(void)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        OptionMMenu_ButtonBackExe(NULL);
    else
        UIOption_PressKey(KEY_nCode);
    KEY_bPressed = 0;
}

/* 0x203c90 size 188 (with Scene_Event_KeyRelease_..., 0x203db4 size 36) */
int64_t Scene_Event_POPUP_SC_OPTION_MMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (CONTROLSEDIT_IsOpen())
        CONTROLSEDIT_Event(nType, nParam);
    else if (PATCHNOTES_IsOpen())
        PATCHNOTES_Event(nType, nParam);
    else if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pSceneGroup, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        UIOption_ReleaseKey(KEY_nCode);
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_OPTION_MMENU();
    return 1;
}
