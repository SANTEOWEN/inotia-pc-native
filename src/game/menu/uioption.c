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
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/soundsystem.h"
#include "platform/platform.h"

/* PORT: the look and the order are new: a plain panel with a few categories, one row for each
 * setting. "On" and "off" were two buttons each in the original; the rows "Data Backup" and "HIVE
 * Withdrawal" and the logout button are left out, offline there is nothing behind them; auto-save,
 * resolution, font, controls and the patch notes are new. */
enum {
    ROW_SOUND,
    ROW_EFFECT,
    ROW_AUTO_SAVE,
    ROW_LANGUAGE,
    ROW_RESOLUTION,
    ROW_FONT,
    ROW_CONTROLS,
    ROW_NOTES,
#ifdef __ANDROID__
    ROW_UPDATE,
#endif
    ROW_COUNT
};
enum { KIND_SWITCH, KIND_CHOICE, KIND_OPEN };

#define TAB_ROWS_MAX 4
#define TAB_ABOUT    2

typedef struct {
    const char *szName;
    int nKind;
} OPTIONROW;

typedef struct {
    const char *szName;
    int nRows;
    int aRow[TAB_ROWS_MAX]; /* from top to bottom */
} OPTIONTAB;

/* English in every language, as the values */
static const OPTIONROW s_aRow[ROW_COUNT] = {
    [ROW_SOUND]      = { "Sound",        KIND_SWITCH },
    [ROW_EFFECT]     = { "Light effect", KIND_SWITCH },
    [ROW_AUTO_SAVE]  = { "Auto save",    KIND_SWITCH },
    [ROW_LANGUAGE]   = { "Language",     KIND_CHOICE },
    [ROW_RESOLUTION] = { "Resolution",   KIND_CHOICE },
    [ROW_FONT]       = { "Font",         KIND_CHOICE },
    [ROW_CONTROLS]   = { "Edit controls", KIND_OPEN },
    [ROW_NOTES]      = { "Patch notes",  KIND_OPEN },
#ifdef __ANDROID__
    [ROW_UPDATE]     = { "Update",       KIND_OPEN },
#endif
};

static const OPTIONTAB s_aTab[UIOPTION_TAB_COUNT] = {
    { "Game", 4, { ROW_SOUND, ROW_AUTO_SAVE, ROW_LANGUAGE, ROW_CONTROLS } },
    { "Display", 3, { ROW_RESOLUTION, ROW_FONT, ROW_EFFECT } },
#ifdef __ANDROID__
    { "About", 2, { ROW_NOTES, ROW_UPDATE } },
#else
    { "About", 1, { ROW_NOTES } },
#endif
};

/* Two buttons for each row, back and on; only a choice has the first one */
#define BUTTON_BACK(nRow) (2 * (nRow))
#define BUTTON_ON(nRow)   (2 * (nRow) + 1)
#define BUTTON_COUNT      (2 * ROW_COUNT)

/* Places in the panel */
#define PAD         36
#define TITLE_Y     40 /* the middle */
#define TAB_TOP     72
#define TAB_HEIGHT  58
#define TAB_WIDTH   ((UIOPTION_WIDTH - 2 * PAD) / UIOPTION_TAB_COUNT)
#define ROWS_TOP    144
#define ROW_HEIGHT  76
#define CHOICE_WIDTH 330 /* the value of a choice with its two arrows */
#define ARROW_EDGE  22  /* from the end of it to the middle of an arrow */
#define ARROW_SIZE  8
#define SWITCH_W    60
#define SWITCH_H    30

/* RGB */
#define COLOR_PANEL 0x14120f
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_DIM   0xa39c8e
#define COLOR_OFF   0x5a554c

/* Parts of IMGSYS_UI_TITLE_SETTINGS_01 (names invented) */
enum { SETTINGS_BACK_ON = 2, SETTINGS_BACK = 3 };

static int s_nLanguage;                          /* 0x2d72c8 */
static ControlObject *s_pOptionBase;             /* 0x2e8368 */
static ControlObject *s_pButtonGroup;            /* 0x2e8370 */
static ControlObject *s_apButton[BUTTON_COUNT];  /* 0x2e8378 */
static ControlObject *s_pTabGroup;
static ControlObject *s_apTab[UIOPTION_TAB_COUNT];
static int s_nTab;    /* stays when the settings are opened again */
static int s_nCursor; /* for the keys: a row of the tab, or -1: the tabs */
static int s_bOkDown;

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
    case ROW_FONT:
        APPINFO_StepFont(nStep);
        APPINFO_ApplyDisplay();
        break;
    case ROW_CONTROLS:
        CONTROLSEDIT_Open();
        break;
    case ROW_NOTES:
        PATCHNOTES_Open();
        break;
#ifdef __ANDROID__
    case ROW_UPDATE:
        APPINFO_SaveEnv(); /* the installer ends the game */
        plat_android_check_update();
        break;
#endif
    default:
        break;
    }
    SOUNDSYSTEM_Play(2);
}

/* 0x16c478 size 412 */
int64_t UIOption_ButtonListExe(ControlObject *pControl)
{
    const int nButton = (int)UI_GetChildIndex(pControl, s_pButtonGroup);

    if (nButton >= 0 && nButton < BUTTON_COUNT)
        UIOption_Step(nButton / 2, nButton % 2 != 0 ? 1 : -1);
    return CONTROL_HANDLED;
}

/* Shows the rows of a tab; the buttons of the others are not there */
static void UIOption_SetTab(int nTab)
{
    const OPTIONTAB *pTab = &s_aTab[nTab];

    s_nTab = nTab;
    if (s_nCursor >= pTab->nRows)
        s_nCursor = pTab->nRows - 1;
    for (int i = 0; i < BUTTON_COUNT; i++)
        ControlObject_SetActive(s_apButton[i], 0);
    for (int i = 0; i < pTab->nRows; i++) {
        const int nRow = pTab->aRow[i];
        const int y = ROWS_TOP + i * ROW_HEIGHT;

        ControlObject_SetActive(s_apButton[BUTTON_ON(nRow)], 1);
        if (s_aRow[nRow].nKind != KIND_CHOICE) { /* the whole row */
            ControlObject_SetRect(s_apButton[BUTTON_ON(nRow)], PAD, y, UIOPTION_WIDTH - 2 * PAD, ROW_HEIGHT);
            continue;
        }
        ControlObject_SetActive(s_apButton[BUTTON_BACK(nRow)], 1);
        ControlObject_SetRect(s_apButton[BUTTON_BACK(nRow)], UIOPTION_WIDTH - PAD - CHOICE_WIDTH, y,
                              CHOICE_WIDTH / 2, ROW_HEIGHT);
        ControlObject_SetRect(s_apButton[BUTTON_ON(nRow)], UIOPTION_WIDTH - PAD - CHOICE_WIDTH / 2, y,
                              CHOICE_WIDTH / 2, ROW_HEIGHT);
    }
}

int64_t UIOption_ButtonTabExe(ControlObject *pControl)
{
    const int nTab = (int)UI_GetChildIndex(pControl, s_pTabGroup);

    if (nTab >= 0 && nTab < UIOPTION_TAB_COUNT && nTab != s_nTab) {
        SOUNDSYSTEM_Play(1);
        UIOption_SetTab(nTab);
    }
    return CONTROL_HANDLED;
}

/* 0x16c028 size 1104 */
void UIOption_CreateMainControl(ControlObject *pParent)
{
    s_pOptionBase = UI_CreateGroupBaseControl(pParent, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    s_pButtonGroup = UI_CreateGroupBaseControl(s_pOptionBase, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    for (int i = 0; i < BUTTON_COUNT; i++) {
        s_apButton[i] = ControlButton_Create(s_pButtonGroup, UIOption_ButtonListExe);
        ControlObject_SetControlEventCallType(s_apButton[i], CONTROL_CALL_ON_RELEASE);
    }
    s_pTabGroup = UI_CreateGroupBaseControl(s_pOptionBase, PAD, TAB_TOP, UIOPTION_TAB_COUNT * TAB_WIDTH, TAB_HEIGHT);
    for (int i = 0; i < UIOPTION_TAB_COUNT; i++) {
        s_apTab[i] = ControlButton_Create(s_pTabGroup, UIOption_ButtonTabExe);
        ControlObject_SetControlEventCallType(s_apTab[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apTab[i], i * TAB_WIDTH, 0, TAB_WIDTH, TAB_HEIGHT);
    }
    s_bOkDown = 0;
    UIOption_SetTab(s_nTab);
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

/* ---- drawing */

static void UIOption_Fill(int x, int y, int w, int h, unsigned nRGB, int nAlpha)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16, nRGB >> 8 & 0xff, nRGB & 0xff, (unsigned)nAlpha);
}

static void UIOption_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nRGB)
{
    GRPX_SetFontColorFromRGB((int)(nRGB >> 16), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
    GRPX_DrawStringWithFont(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont);
}

/* With half circles at its ends; w == h: a disc */
static void UIOption_DrawPill(int x, int y, int w, int h, unsigned nRGB)
{
    for (int i = 0; i < h; i++) {
        const int nFromMid = 2 * i + 1 - h; /* in halves of a pixel */
        int nInset = 0;

        while ((h - 2 * nInset) * (h - 2 * nInset) + nFromMid * nFromMid > h * h)
            nInset++;
        UIOption_Fill(x + nInset, y + i, w - 2 * nInset, 1, nRGB, 100);
    }
}

/* nDir: 1 points to the right, -1 to the left */
static void UIOption_DrawArrow(int nMidX, int nMidY, int nDir, unsigned nRGB)
{
    for (int i = -ARROW_SIZE; i <= ARROW_SIZE; i++)
        UIOption_Fill(nMidX + nDir * (ARROW_SIZE / 2 - (i < 0 ? -i : i)) - 1, nMidY + i, 3, 1, nRGB, 100);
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
    case ROW_LANGUAGE:
        return s_nLanguage >= 0 && s_nLanguage < LANGUAGE_COUNT ? aLanguage[s_nLanguage] : aLanguage[0];
    case ROW_RESOLUTION:
        snprintf(szLines, sizeof szLines, nResolution == APPENV_RESOLUTION_FULL ? "Full (%dp)" : "%dp",
                 APPINFO_GetResolutionLines(nResolution));
        return szLines;
    case ROW_FONT:
        return aFont[APPINFO_GetFont()];
    case ROW_NOTES:
#ifdef __ANDROID__
        return plat_android_version();
#else
        return PATCHNOTES_GetVersion();
#endif
    default:
        return "";
    }
}

static int UIOption_IsOn(int nRow)
{
    return nRow == ROW_SOUND ? APPINFO_GetVolume() == 6 : nRow == ROW_EFFECT ? APPINFO_GetWeather() != 0 : AUTOSAVE_IsOn();
}

static void UIOption_DrawSwitch(int nRight, int nMidY, int bOn)
{
    const int x = nRight - SWITCH_W, y = nMidY - SWITCH_H / 2;
    const int nKnob = SWITCH_H - 8;

    UIOption_DrawText(bOn ? "On" : "Off", x - 16, nMidY, GRPX_ALIGN_RIGHT, 1, bOn ? COLOR_TEXT : COLOR_DIM);
    UIOption_DrawPill(x, y, SWITCH_W, SWITCH_H, bOn ? COLOR_GOLD : COLOR_OFF);
    UIOption_DrawPill(bOn ? nRight - 4 - nKnob : x + 4, y + 4, nKnob, nKnob, bOn ? COLOR_PANEL : COLOR_DIM);
}

/* x, y: of the row; w: its width */
static void UIOption_DrawRow(int nRow, int x, int y, int w, int bCursor)
{
    const OPTIONROW *pRow = &s_aRow[nRow];
    const int bBack = MENU_IsPressed(s_apButton[BUTTON_BACK(nRow)]);
    const int bOn = MENU_IsPressed(s_apButton[BUTTON_ON(nRow)]);
    const int nMidY = y + ROW_HEIGHT / 2, nRight = x + w;
    const int nChoice = nRight - CHOICE_WIDTH;

    if (bCursor || (bOn && pRow->nKind != KIND_CHOICE))
        UIOption_Fill(x - 16, y + 1, w + 32, ROW_HEIGHT - 1, COLOR_GOLD, 14);
    UIOption_DrawText(pRow->szName, x, nMidY, GRPX_ALIGN_LEFT, 1, COLOR_TEXT);
    switch (pRow->nKind) {
    case KIND_SWITCH:
        UIOption_DrawSwitch(nRight, nMidY, UIOption_IsOn(nRow));
        break;
    case KIND_CHOICE:
        UIOption_DrawText(UIOption_GetValue(nRow), nChoice + CHOICE_WIDTH / 2, nMidY, GRPX_ALIGN_CENTER, 1, COLOR_GOLD);
        UIOption_DrawArrow(nChoice + ARROW_EDGE, nMidY, -1, bBack ? COLOR_TEXT : COLOR_GOLD);
        UIOption_DrawArrow(nRight - ARROW_EDGE, nMidY, 1, bOn ? COLOR_TEXT : COLOR_GOLD);
        break;
    default:
        UIOption_DrawText(UIOption_GetValue(nRow), nRight - 2 * ARROW_EDGE, nMidY, GRPX_ALIGN_RIGHT, 1, COLOR_GOLD);
        UIOption_DrawArrow(nRight - ARROW_EDGE, nMidY, 1, bOn ? COLOR_TEXT : COLOR_GOLD);
#ifdef __ANDROID__
        if (nRow == ROW_UPDATE && plat_update_ready())
            GAMEMENU_DrawUpdateMark(nRight - 3 * ARROW_EDGE, nMidY);
#endif
        break;
    }
}

static void UIOption_DrawTabs(int bKeys)
{
    for (int i = 0; i < UIOPTION_TAB_COUNT; i++) {
        const UIRECT rect = ControlObject_GetAbsoluteRect(s_apTab[i]);
        const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
        const int bChosen = i == s_nTab;

        if (MENU_IsPressed(s_apTab[i]) || (bKeys && s_nCursor < 0 && bChosen))
            UIOption_Fill(x, y, w, h, COLOR_GOLD, 14);
        UIOption_DrawText(s_aTab[i].szName, x + w / 2, y + h / 2, GRPX_ALIGN_CENTER, 1, bChosen ? COLOR_GOLD : COLOR_DIM);
        UIOption_Fill(x, y + h - 1, w, 1, COLOR_TEXT, 16);
        if (bChosen)
            UIOption_Fill(x, y + h - 3, w, 3, COLOR_GOLD, 100);
        if (i == TAB_ABOUT && plat_update_ready())
            GAMEMENU_DrawUpdateMark(x + w / 2 + 52, y + h / 2 - 4);
    }
}

/* 0x16ccb4 size 568 */
void UIOption_Draw(void)
{
    static const uint8_t aPanel[3] = { COLOR_PANEL >> 16, COLOR_PANEL >> 8 & 0xff, COLOR_PANEL & 0xff };
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pOptionBase);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW;
    const int bKeys = KEY_usingInputCategory == 0;
    const OPTIONTAB *pTab = &s_aTab[s_nTab];

    SELECTMODE_FillCard(x, y, w, (int)rect.nH, aPanel, aPanel, 86);
    UIOption_DrawText("Settings", x + w / 2, y + TITLE_Y, GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    UIOption_DrawTabs(bKeys);
    for (int i = 0; i < pTab->nRows; i++) {
        const int nRowY = y + ROWS_TOP + i * ROW_HEIGHT;

        if (i > 0)
            UIOption_Fill(x + PAD, nRowY, w - 2 * PAD, 1, COLOR_TEXT, 10);
        UIOption_DrawRow(pTab->aRow[i], x + PAD, nRowY, w - 2 * PAD, bKeys && s_nCursor == i);
    }
}

/* ---- keys: up and down go through the rows and to the tabs above them, left and right change
 * what the cursor is on */

/* 0x16ceec size 252 */
void UIOption_PressKey(int64_t nCode)
{
    const OPTIONTAB *pTab = &s_aTab[s_nTab];
    const int bNext = KEYSET_HasCodeImpl(nCode, KEYSET_NEXT_TAB);
    const int bLeft = KEYSET_HasCodeImpl(nCode, KEYSET_LEFT);

    if (!KEY_bPressed)
        return;
    if (bNext || KEYSET_HasCodeImpl(nCode, KEYSET_PREV_TAB) ||
        (s_nCursor < 0 && (bLeft || KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT)))) {
        const int nStep = bNext || KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT) ? 1 : UIOPTION_TAB_COUNT - 1;

        SOUNDSYSTEM_Play(1);
        UIOption_SetTab((s_nTab + nStep) % UIOPTION_TAB_COUNT);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_UP)) {
        SOUNDSYSTEM_Play(1);
        s_nCursor = s_nCursor < 0 ? pTab->nRows - 1 : s_nCursor - 1;
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_DOWN)) {
        SOUNDSYSTEM_Play(1);
        s_nCursor = s_nCursor + 1 < pTab->nRows ? s_nCursor + 1 : -1;
    } else if (bLeft || KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT)) {
        if (s_aRow[pTab->aRow[s_nCursor]].nKind != KIND_OPEN)
            UIOption_Step(pTab->aRow[s_nCursor], bLeft ? -1 : 1);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_OK)) {
        s_bOkDown = 1;
    } else {
        return;
    }
    KEY_bPressed = 0;
}

/* 0x16cfe8 size 68. Only here: what a row opens would get the released key otherwise */
void UIOption_ReleaseKey(int64_t nCode)
{
    if (!KEY_bReleased || !KEYSET_HasCodeImpl(nCode, KEYSET_OK))
        return;
    if (s_bOkDown && s_nCursor >= 0)
        UIOption_Step(s_aTab[s_nTab].aRow[s_nCursor], 1);
    s_bOkDown = 0;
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

    s_pSceneGroup = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pBack = ControlButton_Create(s_pSceneGroup, OptionMMenu_ButtonBackExe);
    ControlObject_SetControlEventCallType(s_pBack, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    ControlButton_SetDrawType(s_pBack, 5);
    ControlButton_SetDrawProc(s_pBack, OptionMMenu_DrawBackButton);
    s_pOptionGroup = UI_CreateGroupBaseControl(s_pSceneGroup, (nWidth - UIOPTION_WIDTH) / 2,
                                               (nHeight - UIOPTION_HEIGHT) / 2, UIOPTION_WIDTH,
                                               UIOPTION_HEIGHT);
    UIOption_CreateMainControl(s_pOptionGroup);
    UIOption_Enter();
    CONTROLSEDIT_Create();
    PATCHNOTES_Create();
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01); /* for the patch notes */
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
