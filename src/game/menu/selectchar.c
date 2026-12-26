/* The scene SELECT_CHARACTER and MAINMENU_*: the choice of a class for a new
 * game. There is no name to enter; the hero has the name of a SYMBOLBASE row.
 * PORT: START leads through more steps, s_aStep, before the game begins. */
#include <stddef.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/menu/menu.h"
#include "game/char/herolook.h"
#include "game/menu/herolookmenu.h"
#include "game/menu/menu_extern.h"
#include "game/menu/entername.h"
#include "game/menu/selectmode.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/flurry.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uimainmenu.h"

#define IMAGE IMGSYS_UI_TITLESLOT_01
#define TEXTDATA_SELECT_INFO 0xaa

/* Locs of the images (names invented) */
enum {
    LOC_CLASS = 0x17, /* an icon for each class */
    LOC_CLASS_GLOW = 0x1d,
    LOC_CLASS_PLATE = 0x1e,
    TITLEBUT_START_ON = 0x13,
    TITLEBUT_START = 0x14
};

static struct CHAR *s_apSelectChar[CHAR_CLASS_COUNT];   /* 0x2ebc10 */
uint8_t MAINMENU_ui8SelectedClass;                      /* 0x2ebc41 */

static ControlObject *s_pRoot;                          /* 0x3044b0 */
static ControlObject *s_pBack;                          /* 0x3044b8 */
static ControlObject *s_pClassGroup;                    /* 0x3044c0 */
static UI_BUTTON_NODE s_aClassNode[CHAR_CLASS_COUNT];   /* 0x3044c8 */
static int64_t s_nClass;                                /* 0x3045b8 */
static ControlObject *s_pStart;                         /* 0x3045c0 */
static ControlObject *s_pCharClass;                     /* 0x3045c8 */
static UI_BUTTON_GRAPH s_Graph;                         /* 0x3045d0 */

/* ---- the preview characters --------------------------------------------------- */

/* 0x1c0ed8 size 372 */
void MAINMENU_CreateSelectCharList(void)
{
    int i, k;

    for (i = 0; i < CHARCLASSBASE_nRecordCount && i < CHAR_CLASS_COUNT; i++) {
        s_apSelectChar[i] = CHARSYSTEM_Produce(CHAR_TYPE_NPC, CHARCLASSBASE_GET(i)->nNpcInfoID);
        if (s_apSelectChar[i] == NULL) /* PORT: check */
            continue;
        for (k = 0; k < CHAR_STAT_COUNT; k++)
            CHAR_SetStatBase(s_apSelectChar[i], k, CHARCLASSBASE_GET(i)->nStatBase[k]);
    }
}

/* 0x1c1074 size 16 */
struct CHAR *MAINMENU_GetCharSelectList(int64_t nClass)
{
    return s_apSelectChar[nClass];
}

/* 0x1c104c size 40 */
void MAINMENU_ReleaseSelectCharList(void)
{
    memset(s_apSelectChar, 0, sizeof s_apSelectChar);
}

/* ---- buttons --------------------------------------------------------------------- */

/* 0x206538 size 44 */
static int64_t SelectCharacter_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    UIMainMenu_bDrawFull = 0;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    return CONTROL_HANDLED;
}

/* 0x206564 size 68 */
static int64_t SelectCharacter_ClassButtonExe(ControlObject *pControl)
{
    const int64_t nClass = UI_GetChildIndex(pControl, s_pClassGroup);

    SOUNDSYSTEM_Play(2);
    s_nClass = nClass;
    UIMainMenu_SetClassDesc(nClass);
    return CONTROL_HANDLED;
}

/* 0x206ca4 size 248. PORT: the six achievements of the store service are left out. */
static void SelectCharacter_StartGame(void)
{
    MAINMENU_ui8SelectedClass = (uint8_t)s_nClass;
    STATE_Set(STATE_GAME);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    Flurry_EventCharacterClass();
}

/* ---- PORT: the steps between the class and the game ------------------------------------- */

typedef struct NEWGAMESTEP {
    void (*pfnCreate)(void (*pfnDone)(void)); /* closed; it closes itself before pfnDone */
    void (*pfnDestroy)(void);
    void (*pfnOpen)(void);
    int  (*pfnIsOpen)(void);
    void (*pfnDraw)(void);
    void (*pfnEvent)(int64_t nType, intptr_t nParam);
    int  bWholeScene; /* draws everything itself, outside of GRPX_Start and GRPX_End */
} NEWGAMESTEP;

static void (*s_pfnLookDone)(void);

static void SelectCharacter_CreateLook(void (*pfnDone)(void))
{
    s_pfnLookDone = pfnDone;
    HEROLOOKMENU_Create();
}

static void SelectCharacter_OpenLook(void)
{
    HEROLOOKMENU_Open(MAINMENU_GetCharSelectList(s_nClass), s_pfnLookDone);
}

static const NEWGAMESTEP s_aStep[] = {
    {ENTERNAME_Create, ENTERNAME_Destroy, ENTERNAME_Open, ENTERNAME_IsOpen, ENTERNAME_Draw, ENTERNAME_Event, 0},
    {SelectCharacter_CreateLook, HEROLOOKMENU_Destroy, SelectCharacter_OpenLook, HEROLOOKMENU_IsOpen,
     HEROLOOKMENU_Draw, HEROLOOKMENU_Event, 1},
    {SELECTMODE_Create, SELECTMODE_Destroy, SELECTMODE_Open, SELECTMODE_IsOpen, SELECTMODE_Draw, SELECTMODE_Event,
     0},
};
#define STEP_COUNT ((int)(sizeof s_aStep / sizeof *s_aStep))

static int s_nStep = -1; /* -1: the choice of the class */

static void SelectCharacter_OpenStep(int nStep)
{
    s_nStep = nStep;
    if (nStep >= 0)
        s_aStep[nStep].pfnOpen();
}

/* The step has closed itself, so it is done or, if this was not called, was left with Back */
static void SelectCharacter_OnStepDone(void)
{
    if (s_nStep + 1 < STEP_COUNT) {
        SelectCharacter_OpenStep(s_nStep + 1);
        return;
    }
    s_nStep = -1;
    SelectCharacter_StartGame();
    TutorialStart();
}

static void SelectCharacter_UpdateStep(void)
{
    if (s_nStep >= 0 && !s_aStep[s_nStep].pfnIsOpen())
        SelectCharacter_OpenStep(s_nStep - 1);
}

/* 0x2065a8 size 36 */
static int64_t SelectCharacter_ButtonStartExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    SelectCharacter_OpenStep(0); /* PORT: the original starts the game here */
    return CONTROL_HANDLED;
}

/* 0x2065cc size 8 */
static int64_t SelectCharacter_ButtonCharClassExe(ControlObject *pControl)
{
    (void)pControl;
    return CONTROL_HANDLED;
}

/* 0x2065d4 size 308 */
static void SelectCharacter_DrawCharClass(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMAGE, LOC_CLASS_PLATE, x, y, GRPX_ALIGN_CENTER, 1);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(CHARCLASSBASE_GET(s_nClass)->nNameText), x,
                            y - (int)GRPX_GetFontHeight(1) / 2, GRPX_ALIGN_CENTER, 1);
}

/* 0x206708 size 20 */
static void SelectCharacter_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    if (pNode != NULL && pNode->pControl != NULL)
        UI_BUTTON_NODE_PressNode(pNode);
}

/* 0x20671c size 20 */
static void SelectCharacter_OnExitNode(UI_BUTTON_NODE *pNode)
{
    if (pNode != NULL && pNode->pControl != NULL)
        UI_BUTTON_NODE_ReleaseNode(pNode);
}

/* ---- the scene ----------------------------------------------------------------------- */

/* 0x2061ac size 908 */
void Scene_Init_POPUP_SC_SELECT_CHARACTER(void)
{
    static const int aY[CHAR_CLASS_COUNT] = { 23, 156, 218, 218, 156, 23 };
    static const int aX[CHAR_CLASS_COUNT] = { -443, -410, -282, 168, 296, 329 };
    static const UI_BUTTON_NODE EmptyNode;
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();
    UIRECT rect;
    int i;

    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pBack = ControlButton_Create(s_pRoot, SelectCharacter_ButtonBackExe);
    UIMainMenu_InitBackButton(s_pBack);
    s_pClassGroup = UI_CreateGroupBaseControl(s_pRoot, 0, 0x5f, 0x3c0, 0x166);
    ControlObject_SetAnchor(s_pClassGroup, 0x202);
    rect = ControlObject_GetAbsoluteRect(s_pRoot);
    for (i = 0; i < CHAR_CLASS_COUNT; i++) {
        s_aClassNode[i] = EmptyNode;
        if (i >= CHARCLASSBASE_nRecordCount)
            continue;
        s_aClassNode[i].pControl = ControlButton_Create(s_pClassGroup, SelectCharacter_ClassButtonExe);
        ControlObject_SetControlEventCallType(s_aClassNode[i].pControl, CONTROL_CALL_ON_PRESS);
        ControlObject_SetRect(s_aClassNode[i].pControl, rect.nX + rect.nW / 2 + aX[i],
                              aY[i] - rect.nY + CalcResolutionHeight(), 0x74, 0x72);
    }
    s_nClass = 0;
    UIMainMenu_SetClassDesc(0);
    s_pStart = ControlButton_Create(s_pRoot, SelectCharacter_ButtonStartExe);
    ControlObject_SetControlEventCallType(s_pStart, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pStart, nWidth / 2 - 0x92, CalcResolutionHeight() + nHeight / 2 + 0x44, 0x124,
                          0x40);
    s_pCharClass = ControlButton_Create(s_pRoot, SelectCharacter_ButtonCharClassExe);
    ControlObject_SetControlEventCallType(s_pCharClass, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pCharClass, nWidth / 2 - 0xc0, 0x14, 0x180, 0x30);
    ControlButton_SetDrawProc(s_pCharClass, SelectCharacter_DrawCharClass);
    if (!SAVE_IsExist())
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_SELECT_INFO, UIPOPUPMSG_BANNER, NULL, 0);

    s_nStep = -1; /* PORT */
    HEROLOOK_SetForNewGame(NULL);
    for (i = 0; i < STEP_COUNT; i++)
        s_aStep[i].pfnCreate(SelectCharacter_OnStepDone);

    for (i = 0; i < CHAR_CLASS_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aClassNode[i], &s_aClassNode[(i + 1) % CHAR_CLASS_COUNT]);
    s_Graph.pCurrent = &s_aClassNode[0];
    s_Graph.fpOnSelect = SelectCharacter_OnEnterNode;
    s_Graph.fpOnDeselect = SelectCharacter_OnExitNode;
    if (KEY_usingInputCategory == 0)
        SelectCharacter_OnEnterNode(s_Graph.pCurrent);
}

/* The chosen class standing on the map (part of the next function, name
 * invented) */
static void SelectCharacter_DrawPreview(struct CHAR *pChar)
{
    const ACT *pAct = CHAR_FindAction(pChar, 0);

    if (pAct == NULL) /* PORT: check */
        return;
    CHAR_DrawEx(pChar, GRP_nDisplayW / 2, GRP_nDisplayH / 2 - 30, 0, pAct->nAnimation,
                pAct->nFrameCount == 0 ? 0 : (int)(g_nGlobalFrame % pAct->nFrameCount));
}

/* The buttons and the texts (part of the next function, name invented) */
static void SelectCharacter_DrawControls(struct CHAR *pChar)
{
    static const int aGlow[22] = { /* 0xb4130: transparency by frame */
        10, 20, 30, 40, 50, 60, 70, 80, 90, 80, 70, 60, 50, 40, 30, 20, 10, 0, 0, 0, 0, 0
    };
    const int nTitle = GetGroupTitleImgType();
    UIRECT rect;
    int i, x, y;

    ControlButton_Draw(s_pBack);
    ControlButton_Draw(s_pCharClass);
    for (i = 0; i < CHAR_CLASS_COUNT; i++) {
        if (s_aClassNode[i].pControl == NULL)
            continue;
        rect = ControlObject_GetAbsoluteRect(s_aClassNode[i].pControl);
        x = (int)(rect.nX + rect.nW / 2);
        y = (int)(rect.nY + rect.nW / 2);
        MENU_DrawLoc(IMAGE, LOC_CLASS + i, x, y, GRPX_ALIGN_CENTER, 1);
        if (i == s_nClass)
            GRPX_DrawPart(IMGSYS_GetGroup(IMAGE), x, y, IMGSYS_GetLoc(IMAGE, LOC_CLASS_GLOW),
                          GRPX_ALIGN_CENTER, 2, aGlow[g_nGlobalFrame % 22]);
    }
    UIMainMenu_DrawClassDescBack();
    UIMainMenu_DrawClassDesc();
    UIMainMenu_DrawAbilityBack();
    if (pChar != NULL) /* PORT: check */
        UIMainMenu_DrawAbility(pChar);

    rect = ControlObject_GetAbsoluteRect(s_pStart);
    x = (int)(rect.nX + rect.nW / 2);
    y = (int)(rect.nY + rect.nH / 2);
    MENU_DrawLoc(nTitle, TITLEBUT_START, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(s_pStart))
        MENU_DrawLoc(nTitle, TITLEBUT_START_ON, x, y, GRPX_ALIGN_CENTER, 2);
}

/* 0x2068c4 size 872 */
static void Scene_Draw_POPUP_SC_SELECT_CHARACTER(void)
{
    struct CHAR *pChar = MAINMENU_GetCharSelectList(s_nClass);

    if (s_nStep >= 0 && s_aStep[s_nStep].bWholeScene) { /* PORT */
        s_aStep[s_nStep].pfnDraw();
        return;
    }
    MAP_nPaintType = 0;
    MAP_FitDisplay(); /* PORT */
    MAP_DrawBase();
    MAP_DrawLayer();
    MAP_DrawTopLayer();
    WEATHERSYSTEM_Draw();
    if (pChar != NULL && s_nStep < 0) /* PORT: not behind a step */
        SelectCharacter_DrawPreview(pChar);

    GRPX_Start();
    if (s_nStep >= 0) /* PORT */
        s_aStep[s_nStep].pfnDraw();
    else
        SelectCharacter_DrawControls(pChar);
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x206730 size 24 */
void Scene_Process_POPUP_SC_SELECT_CHARACTER(void)
{
    SelectCharacter_UpdateStep(); /* PORT */
    Scene_Draw_POPUP_SC_SELECT_CHARACTER();
}

/* 0x206748 size 48 */
void Scene_Terminate_POPUP_SC_SELECT_CHARACTER(void)
{
    UIMainMenu_FreeClassDesc();
    GAME_ExitSelectCharacter();
    for (int i = 0; i < STEP_COUNT; i++) /* PORT */
        s_aStep[i].pfnDestroy();
    TouchHandle_DeleteControl(s_pRoot);
    SOUNDSYSTEM_StopAll();
    SOUNDPLAY_MainMenu();
}

/* 0x206778 size 8 */
void Scene_Resume_POPUP_SC_SELECT_CHARACTER(void)
{
}

/* 0x20681c size 168 */
static void SelectCharacter_PressKey(int64_t nCode)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(nCode, KEYSET_LEFT))
        UI_BUTTON_GRAPH_MoveLeft(&s_Graph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT))
        UI_BUTTON_GRAPH_MoveRight(&s_Graph);
    else if (KEYSET_HasCodeImpl(nCode, KEYSET_OK))
        SelectCharacter_ButtonStartExe(NULL);
    else
        return;
    KEY_bPressed = 0;
}

/* 0x206780 size 156 */
int64_t Scene_Event_POPUP_SC_SELECT_CHARACTER(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (s_nStep >= 0) { /* PORT */
        s_aStep[s_nStep].pfnEvent(nType, nParam);
        return 1;
    }
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            SelectCharacter_ButtonBackExe(NULL);
            KEY_ResetReleased();
        }
    } else if (nType == CONTROL_INPUT_KEYPRESS) {
        SelectCharacter_PressKey(KEY_nCode);
    }
    return 1;
}
