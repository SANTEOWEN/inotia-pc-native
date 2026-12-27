/* UIOption_* and the scene OPTION_MMENU: the settings opened from the main menu. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/autoassist.h"
#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/util.h"
#include "game/menu/controlsedit.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/patchnotes.h"
#include "game/sgl/sgl.h"
#include "game/shop/shopui.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/language.h"
#include "game/sys/soundsystem.h"
#include "platform/platform.h"

#define ROW_HEIGHT 66
#define ROW_TOUCH  (ROW_HEIGHT - 4) /* of it are the button */

/* PORT: the original's pictures, and around them the frame and the title of the other menus */
#define COLOR_LABEL 0xe2cb9e
#define COLOR_VALUE 0xffffff
#define COLOR_FOCUS 0xe2cb9e

/* Parts of the title button image (names invented) */
enum { TITLEBUT_PRESSED = 7, TITLEBUT_DIMMED = 9, TITLEBUT_SEPARATOR = 14, TITLEBUT_ON = 15, TITLEBUT_OFF = 16 };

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

/* The buttons (names invented). PORT: "on" and "off" were two buttons each; offline,
 * the rows "Data Backup" and "HIVE Withdrawal" and the logout button are left out;
 * auto-save, auto loot, auto potions, resolution, font, controls and the patch notes are new. */
enum {
    OPTION_SOUND = 0, /* the switches, alone in their rows */
    OPTION_EFFECT = 1,
    OPTION_AUTO_SAVE = 2,
    OPTION_AUTO_LOOT = UIOPTION_BUTTON_AUTO_LOOT,
    OPTION_POTION_PREV = 4, /* two in a row */
    OPTION_POTION_NEXT = UIOPTION_BUTTON_POTION,
    OPTION_LANGUAGE_PREV = 6,
    OPTION_LANGUAGE_NEXT = 7,
    OPTION_RESOLUTION_PREV = 8,
    OPTION_RESOLUTION_NEXT = 9,
    OPTION_FONT_PREV = 10,
    OPTION_FONT_NEXT = 11,
    OPTION_CONTROLS = UIOPTION_BUTTON_CONTROLS, /* alone in their rows */
    OPTION_NOTES = UIOPTION_BUTTON_NOTES,
#ifdef __ANDROID__
    OPTION_UPDATE = 14,
    OPTION_COUNT = 15
#else
    OPTION_COUNT = 14
#endif
};
#define OPTION_SWITCHES 4 /* rows */
#define OPTION_ARROWS   4 /* rows below them */
#define OPTION_ROWS     (OPTION_COUNT - OPTION_ARROWS)
#define ROWS_HEIGHT     (OPTION_ROWS * ROW_HEIGHT)

/* Places in a row */
#define ROW_PAD    20
#define VALUE_LEFT 266 /* the two arrow buttons, side by side */
#define VALUE_HALF 228
#define VALUE_MID  (VALUE_LEFT + VALUE_HALF)
#define ARROW_EDGE 196 /* from the middle of the value to an arrow */
#define SWITCH_MID 114 /* from there to the middle of "on" and "off" */
#define PLATE_SIZE 92  /* percent; of the buttons with a text */
#define BAR_X      (UIOPTION_WIDTH + 1) /* the scroll bar, between the rows and the frame */

/* The frame around the rows, and the title above it */
#define FRAME_PAD_X 20
#define FRAME_PAD_Y 10
#define TITLE_SPACE 62

static int s_nLanguage;                          /* 0x2d72c8 */
static ControlObject *s_pOptionParent;           /* 0x2e8360 */
static ControlObject *s_pOptionBase;             /* 0x2e8368 */
static ControlObject *s_pScroll;                 /* PORT */
static ControlObject *s_pButtonGroup;            /* 0x2e8370 */
static ControlObject *s_apButton[OPTION_COUNT];  /* 0x2e8378 */
static ControlObject *s_pLabelGroup;             /* 0x2e83c0 */
static ControlObject *s_apLabel[OPTION_ROWS];    /* 0x2e83c8 */
static UI_BUTTON_GRAPH s_OptionGraph;            /* 0x2e83f0 */
static UI_BUTTON_NODE s_aOptionNode[OPTION_COUNT]; /* 0x2e8408 */

static ControlObject *s_pSceneGroup;             /* 0x304290 */
static ControlObject *s_pBack;                   /* 0x304298 */
static ControlObject *s_pOptionGroup;            /* 0x3042a8 */

static void UIOption_DrawRows(ControlObject *pControl, int64_t nPosition);

/* ---- UIOption ------------------------------------------------------------------ */

/* 0x16c478 size 412 */
int64_t UIOption_ButtonListExe(ControlObject *pControl)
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
    case OPTION_AUTO_LOOT:
        AUTOASSIST_SetLoot(!AUTOASSIST_IsLootOn());
        break;
    case OPTION_POTION_PREV:
    case OPTION_POTION_NEXT:
        AUTOASSIST_StepPotion(nButton == OPTION_POTION_NEXT ? 1 : -1);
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
        break;
    }
    return CONTROL_HANDLED;
}

/* PORT: "on" and "off" side by side, one button; x: the middle of both */
static void UIOption_DrawSwitch(int x, int y, int bOn)
{
    const int nTitle = GetGroupTitleImgType();

    MENU_DrawLoc(nTitle, TITLEBUT_ON, x - SWITCH_MID, y, GRPX_ALIGN_CENTER, 1);
    MENU_DrawLoc(nTitle, TITLEBUT_OFF, x + SWITCH_MID, y, GRPX_ALIGN_CENTER, 1);
    MENU_DrawLoc(nTitle, TITLEBUT_DIMMED, bOn ? x + SWITCH_MID : x - SWITCH_MID, y, GRPX_ALIGN_CENTER, 1);
}

static void UIOption_SetFontColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB((int)(nRGB >> 16), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
}

static int UIOption_IsArrow(int64_t nButton)
{
    return nButton >= OPTION_POTION_PREV && nButton < OPTION_POTION_PREV + 2 * OPTION_ARROWS;
}

/* 0x16c614 size 1048 */
static void UIOption_ButtonListDraw(ControlObject *pControl)
{
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int bPressed = MENU_IsPressed(pControl);
    const int nMidX = (int)rect.nX + VALUE_MID;
    const int nMidY = (int)(rect.nY + rect.nH / 2);

    if (UIOption_IsArrow(nButton)) {
        const int bNext = (nButton - OPTION_POTION_PREV) & 1;
        const int x = bNext ? (int)rect.nX + ARROW_EDGE : (int)(rect.nX + rect.nW) - ARROW_EDGE;

        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01,
                     bNext ? (bPressed ? SETTINGS_NEXT_ON : SETTINGS_NEXT)
                           : (bPressed ? SETTINGS_PREV_ON : SETTINGS_PREV),
                     x, nMidY, GRPX_ALIGN_CENTER, 1);
        return;
    }
    if (bPressed)
        GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY + 2, (int)rect.nW, (int)rect.nH - 4, COLOR_FOCUS >> 16,
                              COLOR_FOCUS >> 8 & 0xff, COLOR_FOCUS & 0xff, 12);
    switch (nButton) {
    case OPTION_SOUND:
        UIOption_DrawSwitch(nMidX, nMidY, APPINFO_GetVolume() == 6);
        break;
    case OPTION_EFFECT:
        UIOption_DrawSwitch(nMidX, nMidY, APPINFO_GetWeather() != 0);
        break;
    case OPTION_AUTO_SAVE:
        UIOption_DrawSwitch(nMidX, nMidY, AUTOSAVE_IsOn());
        break;
    case OPTION_AUTO_LOOT:
        UIOption_DrawSwitch(nMidX, nMidY, AUTOASSIST_IsLootOn());
        break;
    case OPTION_CONTROLS:
        GAMEMENU_DrawPlateAt(nMidX, nMidY, "Edit controls", PLATE_SIZE, bPressed, COLOR_VALUE);
        break;
    case OPTION_NOTES:
        GAMEMENU_DrawPlateAt(nMidX, nMidY, "Read", PLATE_SIZE, bPressed, COLOR_VALUE);
        break;
#ifdef __ANDROID__
    case OPTION_UPDATE:
        GAMEMENU_DrawPlateAt(nMidX, nMidY, "Check for update", PLATE_SIZE, bPressed, COLOR_VALUE);
        if (plat_update_ready())
            GAMEMENU_DrawUpdateMark(nMidX + 118, nMidY);
        break;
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
        "Sound", "Light Effect", "Auto Save", "Auto Loot", "Auto Potions", "Language", "Resolution", "Font",
        "Controls", "Patch Notes",
#ifdef __ANDROID__
        "Version"
#endif
    };
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int64_t nRow = UI_GetChildIndex(pControl, s_pLabelGroup);

    UIOption_SetFontColor(COLOR_LABEL);
    GRPX_DrawStringWithFont(nRow >= 0 && nRow < OPTION_ROWS ? aName[nRow] : "", (int)rect.nX + ROW_PAD,
                            GAMEMENU_GetTextTop((int)(rect.nY + rect.nH / 2), 1), GRPX_ALIGN_LEFT, 1);
#ifdef __ANDROID__
    if (nRow == OPTION_ROWS - 1) {
        UIOption_SetFontColor(COLOR_VALUE);
        GRPX_DrawStringWithFont(plat_android_version(), (int)rect.nX + 124,
                                GAMEMENU_GetTextTop((int)(rect.nY + rect.nH / 2), 1), GRPX_ALIGN_LEFT, 1);
    }
#endif
}

/* 0x16cb08 size 32 (name invented) */
static void UIOption_OnSelect(UI_BUTTON_NODE *pNode)
{
    ControlButton_GetData(pNode->pControl)->nState = CONTROLBUTTON_PRESSED;
    SHOPUI_AdjustScrollPosition(s_pScroll, pNode->pControl); /* PORT */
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
                                               : nButton - OPTION_ARROWS;
    const int nLeft = bArrow ? VALUE_LEFT + (nButton - OPTION_POTION_PREV) % 2 * VALUE_HALF : 0;

    ControlObject_SetRect(s_apButton[nButton], nLeft, nRow * ROW_HEIGHT + (ROW_HEIGHT - ROW_TOUCH) / 2,
                          bArrow ? VALUE_HALF : UIOPTION_WIDTH, ROW_TOUCH);
}

/* 0x16c028 size 1104 */
void UIOption_CreateMainControl(ControlObject *pParent)
{
    static const UI_BUTTON_NODE EmptyNode;
    ControlObject *pRows;
    int i;

    s_pOptionParent = pParent;
    s_pOptionBase = UI_CreateGroupBaseControl(pParent, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    s_pScroll = ControlScroll_Create(s_pOptionBase, CONTROLSCROLL_VERTICAL, UIOption_DrawRows);
    ControlObject_SetRect(s_pScroll, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    ControlScroll_SetBarData(s_pScroll, BAR_X, 8, UIOPTION_HEIGHT - 16);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    pRows = UI_CreateGroupBaseControl(s_pScroll, 0, 0, UIOPTION_WIDTH, ROWS_HEIGHT);
    ControlScroll_SetOption(s_pScroll, ROWS_HEIGHT, UIOPTION_HEIGHT);
    ControlScroll_SetMinVariation(s_pScroll, 12);
    ControlScroll_SetTargetGroup(s_pScroll, pRows);
    s_pButtonGroup = UI_CreateGroupBaseControl(pRows, 0, 0, UIOPTION_WIDTH, ROWS_HEIGHT);
    for (i = 0; i < OPTION_COUNT; i++) {
        s_apButton[i] = ControlButton_Create(s_pButtonGroup, UIOption_ButtonListExe);
        ControlObject_SetControlEventCallType(s_apButton[i], CONTROL_CALL_ON_RELEASE);
        UIOption_LayButton(i);
        ControlButton_SetDrawProc(s_apButton[i], UIOption_ButtonListDraw);
        ControlButton_SetScrollControl(s_apButton[i], s_pScroll);
    }
    s_pLabelGroup = UI_CreateGroupBaseControl(pRows, 0, 0, UIOPTION_WIDTH, ROWS_HEIGHT);
    for (i = 0; i < OPTION_ROWS; i++) {
        s_apLabel[i] = ControlButton_Create(s_pLabelGroup, UIOption_UIButtonListExe);
        ControlObject_SetControlEventCallType(s_apLabel[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apLabel[i], 0, i * ROW_HEIGHT + (ROW_HEIGHT - ROW_TOUCH) / 2, 226, ROW_TOUCH);
        ControlButton_SetDrawProc(s_apLabel[i], UIOption_UIButtonListDraw);
        ControlButton_SetScrollControl(s_apLabel[i], s_pScroll);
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
    for (i = OPTION_POTION_PREV; i < OPTION_FONT_PREV; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 2]);
    for (i = 1; i >= 0; i--) { /* the left one last: a single button leads to it */
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_AUTO_LOOT], &s_aOptionNode[OPTION_POTION_PREV + i]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_PREV + i], &s_aOptionNode[OPTION_CONTROLS]);
    }
    for (i = OPTION_CONTROLS; i < OPTION_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 1 < OPTION_COUNT ? i + 1 : OPTION_SOUND]);
    for (i = OPTION_POTION_PREV; i <= OPTION_FONT_PREV; i += 2) {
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

/* 0x16cb9c size 4: empty. PORT: the rows scroll */
void UIOption_Process(void)
{
    ControlScroll_Process(s_pScroll);
}

/* PORT: what is chosen in a row with arrows, in words */
static void UIOption_DrawValue(int nPrev, const char *szValue)
{
    const UIRECT next = ControlObject_GetAbsoluteRect(s_apButton[nPrev + 1]);

    UIOption_SetFontColor(COLOR_VALUE);
    GRPX_DrawStringWithFont(szValue, (int)next.nX, GAMEMENU_GetTextTop((int)(next.nY + next.nH / 2), 1),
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
    UIOption_DrawValue(OPTION_POTION_PREV, AUTOASSIST_GetPotionText());
}

/* PORT: what scrolls */
static void UIOption_DrawRows(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    int i;

    for (i = 1; i < OPTION_ROWS; i++)
        MENU_DrawLoc(GetGroupTitleImgType(), TITLEBUT_SEPARATOR, (int)(rect.nX + rect.nW / 2),
                     (int)(rect.nY + nPosition) + i * ROW_HEIGHT, GRPX_ALIGN_CENTER, 1);
    for (i = 0; i < OPTION_COUNT; i++)
        ControlButton_Draw(s_apButton[i]);
    for (i = 0; i < OPTION_ROWS; i++)
        ControlButton_Draw(s_apLabel[i]);
    UIOption_DrawLanguage();
    UIOption_DrawDisplay();
}

/* PORT: a finger that came down beside the rows that are seen does not reach the others */
static int OptionMMenu_IsTouchLost(int64_t nType, const TOUCHPOINT *pPoint)
{
    static int s_bLost;

    if (nType == CONTROL_INPUT_PRESS)
        s_bLost = !ControlObject_IncludePoint(s_pScroll, pPoint) && !ControlObject_IncludePoint(s_pBack, pPoint);
    return s_bLost;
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
    ControlScroll_Draw(s_pScroll);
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
    else if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        if (!OptionMMenu_IsTouchLost(nType, (const TOUCHPOINT *)nParam)) /* PORT */
            TouchHandle_Event(s_pSceneGroup, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE)
        UIOption_ReleaseKey(KEY_nCode);
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_OPTION_MMENU();
    return 1;
}
