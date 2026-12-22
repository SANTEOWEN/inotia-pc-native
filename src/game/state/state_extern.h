/* state_extern.h - foreign functions and globals src/game/state and
 * src/game/sys use whose owners have no header yet. state_fallback.c holds a
 * stand-in for each one that no other fallback file defines (see AGENTS.md,
 * "Merging lanes"). Where an owner's header exists it is used instead. */
#ifndef INOTIA_GAME_STATE_EXTERN_H
#define INOTIA_GAME_STATE_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/core/core_extern.h"
#include "game/sgl/grpx.h"
#include "platform/cs/cs_extern.h"

#if __has_include("game/ui/touch.h")
#include "game/ui/control.h"
#include "game/ui/touch.h"
#define STATE_HAVE_CONTROL
#endif
#if __has_include("game/draw/imgsys.h")
#include "game/draw/imgsys.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/title_draw.h"
#define STATE_HAVE_DRAW
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ---- drawing (src/game/draw) ------------------------------------------------ */
#ifndef STATE_HAVE_DRAW
enum { /* image numbers, named after their files */
    IMGSYS_UI_BUT_ENG_001 = 0x24,
    IMGSYS_UI_BUT_KOR_001 = 0x29,
    IMGSYS_UI_BUT_JP_001 = 0x2e,
    IMGSYS_UI_BUT_CN_S_001 = 0x33,
    IMGSYS_UI_BUT_CN_T_001 = 0x38,
    IMGSYS_UI_BUT_FRA_001 = 0x3d,
    IMGSYS_UI_BUT_GER_001 = 0x42,
    IMGSYS_UI_BUT_GER_005 = 0x46,
    IMGSYS_UI_TITLEMAIN_01 = 0x4f,
    IMGSYS_UI_TITLEMAIN_02 = 0x50
};
void IMGSYS_UnitLoad(unsigned nImage);
void IMGSYS_UnitUnload(unsigned nImage);
void IMGSYS_LoadPreImg(int *pnProgress);
void IMGSYS_UnloadPreImg(void);
int  GetGroupTitleImgType(void);
void IMGSYS_LoadTitleImg(void);
void IMGSYS_UnLoadTitleImg(void);
SGL_Texture *IMGSYS_GetGroup(int nImage);
const GRPX_PART *IMGSYS_GetLoc(int nImage, int nLoc);
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha);
extern int TITLE_nFrame;
void DrawClouds_Title(void);
void DrawTitle_Title(void);
#endif

/* ---- controls (src/game/ui) --------------------------------------------------- */
#ifndef STATE_HAVE_CONTROL
/* The same declarations as control.h and touch.h, as far as they are used here. */
typedef struct UIRECT {
    int64_t nX;
    int64_t nY;
    int64_t nW;
    int64_t nH;
} UIRECT;

typedef struct TOUCHPOINT {
    int64_t nX;
    int64_t nY;
    int64_t nZ;
} TOUCHPOINT;

typedef struct ControlObject ControlObject;
typedef int64_t (*CONTROL_EXECUTEPROC)(ControlObject *pControl);
typedef int64_t (*CONTROL_CONTROLPROC)(ControlObject *pControl, int64_t nEvent,
                                       const TOUCHPOINT *pPoint, void *pParam);

enum {
    CONTROL_EVENT_PRESS = 1
};

/* ControlObject_SetControlEventCallType: when the button's function runs */
enum {
    CONTROL_CALL_ON_PRESS = 0x100,
    CONTROL_CALL_ON_RELEASE = 0x200
};

/* CONTROLBUTTON.nState */
enum {
    CONTROLBUTTON_NORMAL = 0,
    CONTROLBUTTON_PRESSED = 1, /* also: selected with the keys */
    CONTROLBUTTON_RELEASED = 2
};

/* What ControlObject_GetData returns for a button (0x78 bytes) */
typedef struct CONTROLBUTTON {
    uint8_t unk_0[0x20];
    CONTROL_EXECUTEPROC fpExecute; /* +0x20 */
    uint8_t unk_28[0x40];
    uint8_t nState;                /* +0x68 */
    uint8_t bOn;                   /* +0x69 */
    uint8_t unk_6a[0xe];
} CONTROLBUTTON;

/* These two return a struct (in x8 in the original). SetRect: the old one. */
UIRECT  ControlObject_GetAbsoluteRect(const ControlObject *pControl);
UIRECT  ControlObject_SetRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w, int64_t h);
void   *ControlObject_GetData(const ControlObject *pControl);
int64_t ControlObject_SetAnchor(ControlObject *pControl, int64_t nAnchor);
int     ControlObject_SetControlEventCallType(ControlObject *pControl, int nCallType);
CONTROL_CONTROLPROC ControlObject_GetControlProc(const ControlObject *pControl);
int64_t ControlObject_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2);
ControlObject *ControlButton_Create(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute);

ControlObject *InputLayer_Create(void);
ControlObject *InputLayer_GetRoot(void);
ControlObject *InputLayer_GetMenu(void);
void    InputLayer_ClearSafeInsets(void);
void    InputLayer_RelayoutForScreenSize(int64_t nOldW, int64_t nOldH, int64_t nNewW,
                                         int64_t nNewH);
void    TouchHandle_DeleteControl(ControlObject *pControl);
int64_t TouchHandle_Event(ControlObject *pRoot, int64_t nInput, const void *pParam, void *pParam2);
int     TouchInfo_IsSupport(void);
#endif

/* Name invented: GetData with the button's type */
static inline CONTROLBUTTON *ControlButton_GetData(ControlObject *pButton)
{
    return (CONTROLBUTTON *)ControlObject_GetData(pButton);
}

/* Buttons linked for key navigation (UI_BUTTON_GRAPH_*) */
typedef struct UI_BUTTON_NODE {
    struct UI_BUTTON_NODE *pLeft;   /* +0x00 */
    struct UI_BUTTON_NODE *pRight;  /* +0x08 */
    struct UI_BUTTON_NODE *pUp;     /* +0x10 */
    struct UI_BUTTON_NODE *pDown;   /* +0x18 */
    ControlObject *pControl;        /* +0x20 */
} UI_BUTTON_NODE;
typedef struct UI_BUTTON_GRAPH {
    UI_BUTTON_NODE *pCurrent;                  /* +0x00 */
    void (*fpOnEnter)(UI_BUTTON_NODE *pNode);  /* +0x08 */
    void (*fpOnExit)(UI_BUTTON_NODE *pNode);   /* +0x10 */
} UI_BUTTON_GRAPH;
void UI_BUTTON_GRAPH_MoveLeft(UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_MoveRight(UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_ReleaseSelectedObject(UI_BUTTON_GRAPH *pGraph);

ControlObject *UI_CreateGroupBaseControl(ControlObject *pParent, int64_t x, int64_t y, int64_t w,
                                         int64_t h);
int  UI_DrawTextOnCenter(const char *szText, int nWidth, int nOffsetY);
void UI_SetButtonImgGroup(int64_t nIndex, int64_t nImage);
int  UI_PopupProcess(void);
/* UI_SetPopupProcessInfo actions (names invented) */
enum {
    UIPOPUPPROCESS_PUSH = 1,
    UIPOPUPPROCESS_PUSH_2 = 2, /* and calls the new popup's function at +0x18 */
    UIPOPUPPROCESS_POP = 3,
    UIPOPUPPROCESS_CLEAR = 4
};
void UI_SetPopupProcessInfo(int64_t nAction, int64_t nPopup);
void POPUPSTATE_Process(void);
unsigned char POPUPSTATE_Event(int64_t nType, intptr_t nParam1, int64_t nParam2);

/* message box */
typedef void (*UIPOPUPMSG_PROC)(intptr_t nParam);
extern unsigned char UIPopupMsg_bOn;
void UIPopupMsg_Init(void);
void UIPopupMsg_Process(void);
void UIPopupMsg_Draw(void);
void UIPopupMsg_Event(int64_t nType, intptr_t nParam1, int64_t nParam2);
void UIPopupMsg_CreateOK(const char *szText, int64_t nTextType, int64_t nUnknown,
                         UIPOPUPMSG_PROC fpOK, intptr_t nParam);
void UIPopupMsg_CreateYesNo(const char *szText, int64_t nTextType, int64_t nUnknown1,
                            int64_t nUnknown2, UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel,
                            intptr_t nParam);
void UIPopupMsg_RelayoutForScreenChange(void);

/* text input */
extern unsigned char TEXTINPUTSYSTEM_bOn;
extern void *TEXTINPUTSYSTEM_pActiveTextInput;
void TEXTINPUTSYSTEM_Create(void);
unsigned char TEXTINPUTSYSTEM_OnEvent(int64_t nType, intptr_t nParam);
void TEXTINPUTSYSTEM_FocusOff(void);

/* ---- in-game interface ------------------------------------------------------------ */
extern unsigned char UIPlayPorting_bDrawFlag;
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex);
void UIGameMenu_RealignBackButtons(void);
void UIGameMenu_RefreshForScreenChange(void);
void NOTIFIER_Process(int nKind);

/* ---- online ------------------------------------------------------------------------- */
int64_t Network_GetState(void);
void Network_PingObserver_End(void);
void Network_NextInterrup(void);
int64_t NetworkStore_GetType(void);
void NetworkStore_SetState(int64_t nState);
void SAVE_UnMerge(void);

/* ---- game systems created while loading (GAMELOADER_ProcessLoad) ------------------------ */
extern void *PLAYER_pMainPlayer; /* a CHAR */
extern uint8_t PLAYER_nShortcutIndex;
void MAP_ReapplyDisplaySize(void);
void IMGFONT_Create(void);
void OBJVIEWPOOL_Create(void);
void CHARSYSTEM_Create(void);
void MAPSYSTEM_Create(void);
void ACTSYSTEM_Create(void);
void ITEMSYSTEM_Create(void);
void BUFFSYSTEM_Create(void);
void HATESYSTEM_Create(void);
void PATHPOOL_Create(void);
void CHARSTATEPOOL_Create(void);
void EFFECTSYSTEM_Create(void);
void MONSYSTEM_Create(void);
void GOBJSYSTEM_Create(void);
void ASSYSTEM_Create(void);
void EVTSYSTEM_Create(void);
void QUESTSYSTEM_Create(void);
void NPCSYSTEM_Create(void);
void INSTANTMSGSYSTEM_Create(void);
void POS_Initialize(void);
void GENSYSTEM_Create(void);
void CHARLOCSYSTEM_Create(void);
void MAPTRASHSYSTEM_Create(void);
void NAMEHIDESYSTEM_Create(void);
void DROPSYSTEM_Create(void);
void PLAYUI_Create(void);
void TEXTCTRLSYSTEM2_Create(void);
void MERCENARYGROUPSKILLSYSTEM_Initialize(void);
void UIDesc_Init(void);

#ifdef __cplusplus
}
#endif
#endif
