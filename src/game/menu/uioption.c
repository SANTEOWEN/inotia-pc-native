/* UIOption_* and the scene OPTION_MMENU: the settings opened from the main menu. */
#include <stddef.h>
#include <stdio.h>

#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/util.h"
#include "game/menu/menu.h"
#include "game/sgl/sgl.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/soundsystem.h"
#include "platform/platform.h"

#define ROW_HEIGHT 76 /* PORT: 110 in the original */
#define ROW_TOUCH  72 /* of it are the button */

/* PORT: the look is plainer than the original's: thin lines, words, switches and
 * chevrons instead of the pictures of IMGSYS_UI_TITLE_SETTINGS_01 */
#define COLOR_LABEL  0xf2ead8
#define COLOR_VALUE  0xc9bda3
#define COLOR_ACCENT 0xe8c987
#define COLOR_LINE   0xffffff

/* The buttons (names invented). PORT: "on" and "off" were two buttons each; offline,
 * the rows "Data Backup" and "HIVE Withdrawal" and the logout button are left out;
 * auto-save, resolution and font are new. */
enum {
    OPTION_SOUND = 0, /* the switches, alone in their rows */
    OPTION_EFFECT = 1,
    OPTION_AUTO_SAVE = 2,
    OPTION_LANGUAGE_PREV = 3, /* two in a row */
    OPTION_LANGUAGE_NEXT = 4,
    OPTION_RESOLUTION_PREV = 5,
    OPTION_RESOLUTION_NEXT = 6,
    OPTION_FONT_PREV = 7,
    OPTION_FONT_NEXT = 8,
#ifdef __ANDROID__
    OPTION_UPDATE = 9, /* alone in its row */
    OPTION_COUNT = 10
#else
    OPTION_COUNT = 9
#endif
};
#define OPTION_SWITCHES 3 /* rows */
#define OPTION_ARROWS   3 /* rows below them */
#define OPTION_ROWS     (OPTION_COUNT - OPTION_ARROWS)

/* Places in a row */
#define ROW_PAD    14
#define VALUE_LEFT 340 /* the two arrow buttons, side by side; the right one ends outside of the row */
#define VALUE_HALF 226
#define ARROW_EDGE 137 /* from the middle of the value to an arrow */

static int s_nLanguage;                          /* 0x2d72c8 */
static ControlObject *s_pOptionParent;           /* 0x2e8360 */
static ControlObject *s_pOptionBase;             /* 0x2e8368 */
static ControlObject *s_pButtonGroup;            /* 0x2e8370 */
static ControlObject *s_apButton[OPTION_COUNT];  /* 0x2e8378 */
static ControlObject *s_pLabelGroup;             /* 0x2e83c0 */
static ControlObject *s_apLabel[OPTION_ROWS];    /* 0x2e83c8 */
static UI_BUTTON_GRAPH s_OptionGraph;            /* 0x2e83f0 */
static UI_BUTTON_NODE s_aOptionNode[OPTION_COUNT]; /* 0x2e8408 */

static ControlObject *s_pSceneGroup;             /* 0x304290 */
static ControlObject *s_pBack;                   /* 0x304298 */
static ControlObject *s_pOptionGroup;            /* 0x3042a8 */

/* ---- UIOption ------------------------------------------------------------------ */

/* 0x16c478 size 412 */
static int64_t UIOption_ButtonListExe(ControlObject *pControl)
{
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);

    switch (nButton) {
    case OPTION_SOUND:
        APPINFO_SetVolume(APPINFO_GetVolume() == 6 ? 0 : 6);
        break;
    case OPTION_EFFECT:
        APPINFO_SetGraphicValue(APPENV_GRAPHIC_WEATHER, APPINFO_GetWeather() == 0);
        break;
    case OPTION_AUTO_SAVE:
        AUTOSAVE_Set(!AUTOSAVE_IsOn());
        break;
    case OPTION_LANGUAGE_PREV:
        s_nLanguage = (s_nLanguage + LANGUAGE_COUNT - 1) % LANGUAGE_COUNT;
        break;
    case OPTION_LANGUAGE_NEXT:
        s_nLanguage = (s_nLanguage + 1) % LANGUAGE_COUNT;
        break;
    case OPTION_RESOLUTION_PREV:
    case OPTION_RESOLUTION_NEXT:
        APPINFO_StepResolution(nButton == OPTION_RESOLUTION_NEXT ? 1 : -1);
        APPINFO_ApplyDisplay();
        break;
    case OPTION_FONT_PREV: /* there are two */
    case OPTION_FONT_NEXT:
        APPINFO_SetGraphicValue(APPENV_GRAPHIC_DEFAULT_FONT, !APPINFO_IsDefaultFont());
        APPINFO_ApplyDisplay();
        break;
#ifdef __ANDROID__
    case OPTION_UPDATE:
        APPINFO_SaveEnv(); /* the installer ends the game */
        plat_android_check_update();
        break;
#endif
    default:
        break;
    }
    return CONTROL_HANDLED;
}

/* PORT: new; its right end is at x */
static void UIOption_DrawSwitch(int x, int y, int bOn)
{
    const int nWidth = 60, nHeight = 32, nKnob = 24;
    const int nLeft = x - nWidth;
    const int nEdge = (nHeight - nKnob) / 2;

    UI_FillSmoothRect(nLeft, y - nHeight / 2, nWidth, nHeight, nHeight / 2, nWidth, bOn ? COLOR_ACCENT : 0x4a4640,
                      bOn ? COLOR_ACCENT : 0x4a4640, 100);
    UI_FillSmoothRect(bOn ? x - nEdge - nKnob : nLeft + nEdge, y - nKnob / 2, nKnob, nKnob, nKnob / 2, nKnob,
                      bOn ? 0x2a2118 : 0xa39c90, bOn ? 0x2a2118 : 0xa39c90, 100);
}

static void UIOption_SetFontColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB((int)(nRGB >> 16), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
}

static int UIOption_IsArrow(int64_t nButton)
{
    return nButton >= OPTION_LANGUAGE_PREV && nButton < OPTION_LANGUAGE_PREV + 2 * OPTION_ARROWS;
}

/* 0x16c614 size 1048 */
static void UIOption_ButtonListDraw(ControlObject *pControl)
{
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int bPressed = MENU_IsPressed(pControl);
    const int nRight = (int)(rect.nX + rect.nW) - ROW_PAD;
    const int nMidY = (int)(rect.nY + rect.nH / 2);

    if (UIOption_IsArrow(nButton)) {
        const int bNext = (nButton - OPTION_LANGUAGE_PREV) & 1;
        const int x = bNext ? (int)rect.nX + ARROW_EDGE : (int)(rect.nX + rect.nW) - ARROW_EDGE;

        if (bPressed)
            UI_FillSmoothRect(x - 24, nMidY - 24, 48, 48, 24, 48, COLOR_LINE, COLOR_LINE, 14);
        UI_DrawChevron(x, nMidY, 20, 4, bNext, bPressed ? COLOR_LABEL : COLOR_ACCENT, 100);
        return;
    }
    if (bPressed)
        UI_FillSmoothRect((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, 14, (int)rect.nW, COLOR_LINE,
                          COLOR_LINE, 9);
    switch (nButton) {
    case OPTION_SOUND:
        UIOption_DrawSwitch(nRight, nMidY, APPINFO_GetVolume() == 6);
        break;
    case OPTION_EFFECT:
        UIOption_DrawSwitch(nRight, nMidY, APPINFO_GetWeather() != 0);
        break;
    case OPTION_AUTO_SAVE:
        UIOption_DrawSwitch(nRight, nMidY, AUTOSAVE_IsOn());
        break;
#ifdef __ANDROID__
    case OPTION_UPDATE: {
        char szCheck[64];

        snprintf(szCheck, sizeof szCheck, "Check for update (now %s)", plat_android_version());
        UIOption_SetFontColor(COLOR_VALUE);
        GRPX_DrawStringWithFont(szCheck, nRight - 28, nMidY - (int)GRPX_GetFontHeight(1) / 2, GRPX_ALIGN_RIGHT, 1);
        UI_DrawChevron(nRight - 6, nMidY, 20, 4, 1, COLOR_ACCENT, 100);
        break;
    }
#endif
    default:
        break;
    }
}

/* 0x16ca2c size 8 */
static int64_t UIOption_UIButtonListExe(ControlObject *pControl)
{
    (void)pControl;
    return CONTROL_HANDLED;
}

/* 0x16ca34 size 212: the name of a row; English in every language */
static void UIOption_UIButtonListDraw(ControlObject *pControl)
{
    static const char *const aName[OPTION_ROWS] = {
        "Sound", "Light Effect", "Auto Save", "Language", "Resolution", "Font",
#ifdef __ANDROID__
        "Update"
#endif
    };
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int64_t nRow = UI_GetChildIndex(pControl, s_pLabelGroup);

    UIOption_SetFontColor(COLOR_LABEL);
    GRPX_DrawStringWithFont(nRow >= 0 && nRow < OPTION_ROWS ? aName[nRow] : "", (int)rect.nX + ROW_PAD,
                            (int)(rect.nY + (rect.nH - GRPX_GetFontHeight(1)) / 2),
                            GRPX_ALIGN_LEFT, 1);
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

/* PORT: the buttons are laid out by rows of one or two */
static void UIOption_LayButton(int nButton)
{
    const int bArrow = UIOption_IsArrow(nButton);
    const int nRow = nButton < OPTION_SWITCHES ? nButton
                     : bArrow                  ? OPTION_SWITCHES + (nButton - OPTION_SWITCHES) / 2
                                               : OPTION_SWITCHES + OPTION_ARROWS;
    const int nLeft = bArrow ? VALUE_LEFT + (nButton - OPTION_LANGUAGE_PREV) % 2 * VALUE_HALF : 0;

    ControlObject_SetRect(s_apButton[nButton], nLeft, nRow * ROW_HEIGHT + (ROW_HEIGHT - ROW_TOUCH) / 2,
                          bArrow ? VALUE_HALF : UIOPTION_WIDTH, ROW_TOUCH);
}

/* 0x16c028 size 1104 */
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
    }
    s_pLabelGroup = UI_CreateGroupBaseControl(s_pOptionBase, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    for (i = 0; i < OPTION_ROWS; i++) {
        s_apLabel[i] = ControlButton_Create(s_pLabelGroup, UIOption_UIButtonListExe);
        ControlObject_SetControlEventCallType(s_apLabel[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apLabel[i], 0, i * ROW_HEIGHT + (ROW_HEIGHT - ROW_TOUCH) / 2, 226, ROW_TOUCH);
        ControlButton_SetDrawProc(s_apLabel[i], UIOption_UIButtonListDraw);
    }

    s_OptionGraph.pCurrent = &s_aOptionNode[0];
    s_OptionGraph.fpOnSelect = UIOption_OnSelect;
    s_OptionGraph.fpOnDeselect = UIOption_OnDeselect;
    for (i = 0; i < OPTION_COUNT; i++) {
        s_aOptionNode[i] = EmptyNode;
        s_aOptionNode[i].pControl = s_apButton[i];
    }
    for (i = 0; i + 1 < OPTION_SWITCHES; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 1]);
    for (i = OPTION_LANGUAGE_PREV; i < OPTION_FONT_PREV; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 2]);
    for (i = 1; i >= 0; i--) { /* the left one last: a single button leads to it */
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_AUTO_SAVE], &s_aOptionNode[OPTION_LANGUAGE_PREV + i]);
#ifdef __ANDROID__
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_PREV + i], &s_aOptionNode[OPTION_UPDATE]);
#else
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_PREV + i], &s_aOptionNode[OPTION_SOUND]);
#endif
    }
#ifdef __ANDROID__
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_UPDATE], &s_aOptionNode[OPTION_SOUND]);
#endif
    for (i = OPTION_LANGUAGE_PREV; i <= OPTION_FONT_PREV; i += 2) {
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aOptionNode[i], &s_aOptionNode[i + 1]);
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aOptionNode[i + 1], &s_aOptionNode[i]);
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

/* PORT: what is chosen in a row with arrows, in words */
static void UIOption_DrawValue(int nPrev, const char *szValue)
{
    const UIRECT next = ControlObject_GetAbsoluteRect(s_apButton[nPrev + 1]);

    UIOption_SetFontColor(COLOR_VALUE);
    GRPX_DrawStringWithFont(szValue, (int)next.nX, (int)(next.nY + (next.nH - GRPX_GetFontHeight(1)) / 2),
                            GRPX_ALIGN_CENTER, 1);
}

/* 0x16cba0 size 276. PORT: in words; pictures in the original */
static void UIOption_DrawLanguage(void)
{
    static const char *const aName[LANGUAGE_COUNT] = { "English", "한국어", "简体中文", "繁體中文",
                                                       "日本語",  "Français", "Deutsch" };

    UIOption_DrawValue(OPTION_LANGUAGE_PREV,
                       s_nLanguage >= 0 && s_nLanguage < LANGUAGE_COUNT ? aName[s_nLanguage] : aName[0]);
}

static void UIOption_DrawDisplay(void)
{
    const int nResolution = APPINFO_GetResolution();
    char szLines[32];

    snprintf(szLines, sizeof szLines, nResolution == APPENV_RESOLUTION_FULL ? "Full (%dp)" : "%dp",
             APPINFO_GetResolutionLines(nResolution));
    UIOption_DrawValue(OPTION_RESOLUTION_PREV, szLines);
    UIOption_DrawValue(OPTION_FONT_PREV, APPINFO_IsDefaultFont() ? "Default" : "Silver");
}

/* 0x16ccb4 size 568 */
void UIOption_Draw(void)
{
    UIRECT rect;
    int i;

    for (i = 0; i < OPTION_COUNT; i++)
        ControlButton_Draw(s_apButton[i]);
    for (i = 0; i < OPTION_ROWS; i++)
        ControlButton_Draw(s_apLabel[i]);
    UIOption_DrawLanguage();
    UIOption_DrawDisplay();
    rect = ControlObject_GetAbsoluteRect(s_pButtonGroup);
    for (i = 1; i < OPTION_ROWS; i++) /* PORT: a hairline between the rows */
        GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY + i * ROW_HEIGHT, (int)rect.nW, 1, COLOR_LINE >> 16,
                              COLOR_LINE >> 8 & 0xff, COLOR_LINE & 0xff, 12);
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

    if (MENU_IsPressed(pControl))
        UI_FillSmoothRect(x - 26, y - 26, 52, 52, 26, 52, COLOR_LINE, COLOR_LINE, 14);
    UI_DrawChevron(x, y, 28, 5, 0, COLOR_ACCENT, 100);
    UIOption_SetFontColor(COLOR_LABEL); /* PORT: the title */
    GRPX_DrawStringWithFont("Settings", (int)(rect.nX + rect.nW) + 4, y - (int)GRPX_GetFontHeight(1) / 2,
                            GRPX_ALIGN_LEFT, 1);
}

/* 0x20382c size 396 */
void Scene_Init_POPUP_SC_OPTION_MMENU(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();
    int nTop = (nHeight - UIOPTION_HEIGHT) / 2;

    if (nWidth < UIOPTION_WIDTH + 2 * 200 && nTop < 92) /* PORT: the title would touch the first row */
        nTop = 92;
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
    SOUNDSYSTEM_StopAll();
}

/* 0x203dd8 size 188 */
static void Scene_Draw_POPUP_SC_OPTION_MMENU(void)
{
    GRPX_Start();
    GAMELOADER_DrawBackGround(0, 0);
    GRPX_Clear(0, 0, 0, 0x55);
    ControlButton_Draw(s_pBack);
    UIOption_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x203c28 size 28 */
void Scene_Process_POPUP_SC_OPTION_MMENU(void)
{
    UIOption_Process();
    Scene_Draw_POPUP_SC_OPTION_MMENU();
}

/* 0x203c44 size 68 */
void Scene_Terminate_POPUP_SC_OPTION_MMENU(void)
{
    UIOption_Exit();
    APPINFO_SaveEnv();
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
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pSceneGroup, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        UIOption_ReleaseKey(KEY_nCode);
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_OPTION_MMENU();
    return 1;
}
