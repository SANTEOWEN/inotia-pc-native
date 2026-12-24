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

#define ROW_HEIGHT 84 /* PORT: 110 in the original */

/* The buttons, two in a row (names invented). PORT: offline, the rows "Data Backup"
 * and "HIVE Withdrawal" and the logout button are left out; auto-save,
 * resolution and font are new. */
enum {
    OPTION_SOUND_ON = 0,
    OPTION_SOUND_OFF = 1,
    OPTION_EFFECT_ON = 2,
    OPTION_EFFECT_OFF = 3,
    OPTION_AUTO_SAVE_ON = 4,
    OPTION_AUTO_SAVE_OFF = 5,
    OPTION_LANGUAGE_PREV = 6,
    OPTION_LANGUAGE_NEXT = 7,
    OPTION_RESOLUTION_PREV = 8,
    OPTION_RESOLUTION_NEXT = 9,
    OPTION_FONT_PREV = 10,
    OPTION_FONT_NEXT = 11,
#ifdef __ANDROID__
    OPTION_UPDATE = 12, /* alone in its row */
    OPTION_COUNT = 13
#else
    OPTION_COUNT = 12
#endif
};
#define OPTION_ROWS ((OPTION_COUNT + 1) / 2)

/* Parts of the title button image (names invented) */
enum {
    TITLEBUT_PRESSED = 7,
    TITLEBUT_DIMMED = 9,
    TITLEBUT_SEPARATOR = 14,
    TITLEBUT_ON = 15,
    TITLEBUT_OFF = 16
};

/* Parts of IMGSYS_UI_TITLE_SETTINGS_01 (names invented); 0, 1 and 4..8 are the
 * language names */
enum {
    SETTINGS_BACK_ON = 2,
    SETTINGS_BACK = 3,
    SETTINGS_PREV = 9,
    SETTINGS_PREV_ON = 10,
    SETTINGS_NEXT = 11,
    SETTINGS_NEXT_ON = 12
};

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
    case OPTION_SOUND_ON:
        APPINFO_SetVolume(6);
        break;
    case OPTION_SOUND_OFF:
        APPINFO_SetVolume(0);
        break;
    case OPTION_EFFECT_ON:
    case OPTION_EFFECT_OFF:
        APPINFO_SetGraphicValue(APPENV_GRAPHIC_WEATHER, nButton == OPTION_EFFECT_ON);
        break;
    case OPTION_AUTO_SAVE_ON:
    case OPTION_AUTO_SAVE_OFF:
        AUTOSAVE_Set(nButton == OPTION_AUTO_SAVE_ON);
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

/* 0x16c614 size 1048 */
static void UIOption_ButtonListDraw(ControlObject *pControl)
{
    const int64_t nButton = UI_GetChildIndex(pControl, s_pButtonGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int bPressed = MENU_IsPressed(pControl);
    const int nTitle = GetGroupTitleImgType();
    const int nMidX = (int)(rect.nX + rect.nW / 2);
    const int nMidY = (int)(rect.nY + rect.nH / 2);
    int bOn;

    switch (nButton) {
    case OPTION_SOUND_ON:
    case OPTION_SOUND_OFF:
    case OPTION_EFFECT_ON:
    case OPTION_EFFECT_OFF:
    case OPTION_AUTO_SAVE_ON:
    case OPTION_AUTO_SAVE_OFF:
        bOn = nButton <= OPTION_SOUND_OFF    ? APPINFO_GetVolume() == 6
              : nButton <= OPTION_EFFECT_OFF ? APPINFO_GetWeather() != 0
                                             : AUTOSAVE_IsOn();
        MENU_DrawLoc(nTitle, nButton & 1 ? TITLEBUT_OFF : TITLEBUT_ON, nMidX, nMidY,
                     GRPX_ALIGN_CENTER, 1);
        if (bOn == (int)(nButton & 1)) /* the choice that is not in force */
            MENU_DrawLoc(nTitle, TITLEBUT_DIMMED, nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
        if (bPressed)
            MENU_DrawLoc(nTitle, TITLEBUT_PRESSED, nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
        break;
    case OPTION_LANGUAGE_PREV:
    case OPTION_RESOLUTION_PREV:
    case OPTION_FONT_PREV:
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, bPressed ? SETTINGS_PREV_ON : SETTINGS_PREV,
                     (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        break;
    case OPTION_LANGUAGE_NEXT:
    case OPTION_RESOLUTION_NEXT:
    case OPTION_FONT_NEXT:
#ifdef __ANDROID__
    case OPTION_UPDATE:
#endif
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, bPressed ? SETTINGS_NEXT_ON : SETTINGS_NEXT,
                     (int)(rect.nX + rect.nW), (int)rect.nY, GRPX_ALIGN_RIGHT, 1);
        break;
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

    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    GRPX_DrawStringWithFont(nRow >= 0 && nRow < OPTION_ROWS ? aName[nRow] : "", (int)rect.nX,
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
        ControlObject_SetRect(s_apButton[i], i & 1 ? 501 : 261, i / 2 * ROW_HEIGHT + (ROW_HEIGHT - 72) / 2, 226, 72);
        ControlButton_SetDrawProc(s_apButton[i], UIOption_ButtonListDraw);
    }
#ifdef __ANDROID__
    ControlObject_SetRect(s_apButton[OPTION_UPDATE], 261, OPTION_UPDATE / 2 * ROW_HEIGHT + (ROW_HEIGHT - 72) / 2, 466, 72);
#endif
    s_pLabelGroup = UI_CreateGroupBaseControl(s_pOptionBase, 0, 0, UIOPTION_WIDTH, UIOPTION_HEIGHT);
    for (i = 0; i < OPTION_ROWS; i++) {
        s_apLabel[i] = ControlButton_Create(s_pLabelGroup, UIOption_UIButtonListExe);
        ControlObject_SetControlEventCallType(s_apLabel[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apLabel[i], 0, i * ROW_HEIGHT + (ROW_HEIGHT - 72) / 2, 226, 72);
        ControlButton_SetDrawProc(s_apLabel[i], UIOption_UIButtonListDraw);
    }

    s_OptionGraph.pCurrent = &s_aOptionNode[0];
    s_OptionGraph.fpOnSelect = UIOption_OnSelect;
    s_OptionGraph.fpOnDeselect = UIOption_OnDeselect;
    for (i = 0; i < OPTION_COUNT; i++) {
        s_aOptionNode[i] = EmptyNode;
        s_aOptionNode[i].pControl = s_apButton[i];
    }
    for (i = 0; i + 2 < OPTION_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[i], &s_aOptionNode[i + 2]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_PREV], &s_aOptionNode[OPTION_SOUND_ON]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_NEXT], &s_aOptionNode[OPTION_SOUND_OFF]);
#ifdef __ANDROID__
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_NEXT], &s_aOptionNode[OPTION_UPDATE]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aOptionNode[OPTION_FONT_PREV], &s_aOptionNode[OPTION_UPDATE]);
#endif
    for (i = 0; i + 1 < OPTION_COUNT; i += 2) {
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

/* 0x16cba0 size 276 */
static void UIOption_DrawLanguage(void)
{
    static const uint8_t aLoc[LANGUAGE_COUNT] = { 1, 0, 7, 6, 4, 5, 8 }; /* 0xb35bc */
    const int nLoc = s_nLanguage >= 0 && s_nLanguage < LANGUAGE_COUNT ? aLoc[s_nLanguage] : 0;
    const UIRECT left = ControlObject_GetAbsoluteRect(s_apButton[OPTION_LANGUAGE_PREV]);
    const UIRECT right = ControlObject_GetAbsoluteRect(s_apButton[OPTION_LANGUAGE_NEXT]);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, nLoc, (int)((left.nX + left.nW + right.nX) / 2),
                 (int)((left.nY + right.nY) / 2 + right.nH / 2), GRPX_ALIGN_CENTER, 1);
}

/* PORT: what is chosen in a row with arrows, in words */
static void UIOption_DrawValue(int nPrev, const char *szValue)
{
    const UIRECT left = ControlObject_GetAbsoluteRect(s_apButton[nPrev]);
    const UIRECT right = ControlObject_GetAbsoluteRect(s_apButton[nPrev + 1]);

    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    GRPX_DrawStringWithFont(szValue, (int)((left.nX + left.nW + right.nX) / 2),
                            (int)(left.nY + (left.nH - GRPX_GetFontHeight(1)) / 2), GRPX_ALIGN_CENTER, 1);
}

static void UIOption_DrawDisplay(void)
{
    const int nResolution = APPINFO_GetResolution();
    char szLines[32];

    snprintf(szLines, sizeof szLines, nResolution == APPENV_RESOLUTION_FULL ? "Full (%dp)" : "%dp",
             APPINFO_GetResolutionLines(nResolution));
    UIOption_DrawValue(OPTION_RESOLUTION_PREV, szLines);
    UIOption_DrawValue(OPTION_FONT_PREV, APPINFO_IsDefaultFont() ? "Default" : "Silver");
#ifdef __ANDROID__
    {
        const UIRECT rect = ControlObject_GetAbsoluteRect(s_apButton[OPTION_UPDATE]);
        char szCheck[64];

        snprintf(szCheck, sizeof szCheck, "Check for update (now %s)", plat_android_version());
        GRPX_DrawStringWithFont(szCheck, (int)(rect.nX + rect.nW / 2),
                                (int)(rect.nY + (rect.nH - GRPX_GetFontHeight(1)) / 2), GRPX_ALIGN_CENTER, 1);
    }
#endif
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
    for (i = 0; i <= OPTION_ROWS; i++)
        MENU_DrawLoc(GetGroupTitleImgType(), TITLEBUT_SEPARATOR, (int)(rect.nX + rect.nW / 2),
                     (int)rect.nY + i * ROW_HEIGHT, GRPX_ALIGN_CENTER, 1);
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
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, SETTINGS_BACK_ON, x - 3, y - 3,
                     GRPX_ALIGN_CENTER, 2);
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
    SOUNDSYSTEM_StopAll();
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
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
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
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
