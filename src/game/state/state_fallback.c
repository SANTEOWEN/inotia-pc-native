/* state_fallback.c - stand-ins for the foreign symbols of state_extern.h
 * until their owners land. NOT decompiled code. Each one sits inside
 * "#ifndef INOTIA_HAVE_<name>", which cmake/inotia_core.cmake defines as soon
 * as another source file under src/ defines <name>. */
#include "game/state/state_extern.h"

#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/todo.h"

#ifndef INOTIA_HAVE_IMGSYS_UnitLoad
void IMGSYS_UnitLoad(unsigned nImage)
{
    (void)nImage;
    INOTIA_TODO("IMGSYS_UnitLoad");
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_UnitUnload
void IMGSYS_UnitUnload(unsigned nImage)
{
    (void)nImage;
    INOTIA_TODO("IMGSYS_UnitUnload");
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_LoadPreImg
void IMGSYS_LoadPreImg(int *pnProgress)
{
    (void)pnProgress;
    INOTIA_TODO("IMGSYS_LoadPreImg");
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_UnloadPreImg
void IMGSYS_UnloadPreImg(void)
{
    INOTIA_TODO("IMGSYS_UnloadPreImg");
}
#endif

#ifndef INOTIA_HAVE_GetGroupTitleImgType
int GetGroupTitleImgType(void)
{
    INOTIA_TODO("GetGroupTitleImgType");
    return 0x51; /* the English one */
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_UnLoadTitleImg
void IMGSYS_UnLoadTitleImg(void)
{
    INOTIA_TODO("IMGSYS_UnLoadTitleImg");
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_GetGroup
SGL_Texture *IMGSYS_GetGroup(int nImage)
{
    /* the drawing code needs a texture: an invisible one */
    static SGL_Texture *s_pTexture;
    static uint32_t s_aPixel[4 * 4];

    (void)nImage;
    INOTIA_TODO("IMGSYS_GetGroup");
    if (s_pTexture == NULL)
        s_pTexture = SGL_CreateTextureFromMem(4, 4, s_aPixel);
    return s_pTexture;
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_GetLoc
const GRPX_PART *IMGSYS_GetLoc(int nImage, int nLoc)
{
    static const GRPX_PART s_part;

    (void)nImage; (void)nLoc;
    INOTIA_TODO("IMGSYS_GetLoc");
    return &s_part;
}
#endif

#ifndef INOTIA_HAVE_SNASYS_DrawFrame
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha)
{
    (void)nPack; (void)nFrame; (void)x; (void)y; (void)bMirror; (void)nAlpha;
    INOTIA_TODO("SNASYS_DrawFrame");
}
#endif

#ifndef INOTIA_HAVE_TITLE_nFrame
int TITLE_nFrame;
#endif

#ifndef INOTIA_HAVE_DrawClouds_Title
void DrawClouds_Title(void)
{
    INOTIA_TODO("DrawClouds_Title");
}
#endif

#ifndef INOTIA_HAVE_DrawTitle_Title
void DrawTitle_Title(void)
{
    INOTIA_TODO("DrawTitle_Title");
}
#endif

#ifndef INOTIA_HAVE_ControlObject_GetAbsoluteRect
UIRECT ControlObject_GetAbsoluteRect(const ControlObject *pControl)
{
    (void)pControl;
    INOTIA_TODO("ControlObject_GetAbsoluteRect");
    return (UIRECT){ 0, 0, 0, 0 };
}
#endif

#ifndef INOTIA_HAVE_ControlObject_SetRect
UIRECT ControlObject_SetRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w, int64_t h)
{
    (void)pControl; (void)x; (void)y; (void)w; (void)h;
    INOTIA_TODO("ControlObject_SetRect");
    return (UIRECT){ 0, 0, 0, 0 };
}
#endif

#ifndef INOTIA_HAVE_ControlObject_GetData
void *ControlObject_GetData(const ControlObject *pControl)
{
    static CONTROLBUTTON s_data; /* callers write to it */

    (void)pControl;
    INOTIA_TODO("ControlObject_GetData");
    return &s_data;
}
#endif

#ifndef INOTIA_HAVE_ControlObject_SetAnchor
int64_t ControlObject_SetAnchor(ControlObject *pControl, int64_t nAnchor)
{
    (void)pControl; (void)nAnchor;
    INOTIA_TODO("ControlObject_SetAnchor");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ControlObject_SetControlEventCallType
int ControlObject_SetControlEventCallType(ControlObject *pControl, int nCallType)
{
    (void)pControl; (void)nCallType;
    INOTIA_TODO("ControlObject_SetControlEventCallType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ControlObject_GetControlProc
static int64_t ControlObject_NoControlProc(ControlObject *pControl, int64_t nEvent,
                                           const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pControl; (void)nEvent; (void)pPoint; (void)pParam;
    return 0;
}

CONTROL_CONTROLPROC ControlObject_GetControlProc(const ControlObject *pControl)
{
    (void)pControl;
    INOTIA_TODO("ControlObject_GetControlProc");
    return ControlObject_NoControlProc;
}
#endif

#ifndef INOTIA_HAVE_ControlObject_EventProc
int64_t ControlObject_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2)
{
    (void)pControl; (void)nInput; (void)pParam; (void)pParam2;
    INOTIA_TODO("ControlObject_EventProc");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ControlButton_Create
ControlObject *ControlButton_Create(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute)
{
    (void)pParent; (void)fpExecute;
    INOTIA_TODO("ControlButton_Create");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_InputLayer_Create
ControlObject *InputLayer_Create(void)
{
    INOTIA_TODO("InputLayer_Create");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_InputLayer_GetRoot
ControlObject *InputLayer_GetRoot(void)
{
    INOTIA_TODO("InputLayer_GetRoot");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_InputLayer_GetMenu
ControlObject *InputLayer_GetMenu(void)
{
    INOTIA_TODO("InputLayer_GetMenu");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_InputLayer_ClearSafeInsets
void InputLayer_ClearSafeInsets(void)
{
    INOTIA_TODO("InputLayer_ClearSafeInsets");
}
#endif

#ifndef INOTIA_HAVE_InputLayer_RelayoutForScreenSize
void InputLayer_RelayoutForScreenSize(int64_t nOldW, int64_t nOldH, int64_t nNewW,
                                      int64_t nNewH)
{
    (void)nOldW; (void)nOldH; (void)nNewW; (void)nNewH;
    INOTIA_TODO("InputLayer_RelayoutForScreenSize");
}
#endif

#ifndef INOTIA_HAVE_TouchHandle_DeleteControl
void TouchHandle_DeleteControl(ControlObject *pControl)
{
    (void)pControl;
    INOTIA_TODO("TouchHandle_DeleteControl");
}
#endif

#ifndef INOTIA_HAVE_TouchHandle_Event
int64_t TouchHandle_Event(ControlObject *pRoot, int64_t nInput, const void *pParam, void *pParam2)
{
    (void)pRoot; (void)nInput; (void)pParam; (void)pParam2;
    INOTIA_TODO("TouchHandle_Event");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_TouchInfo_IsSupport
int TouchInfo_IsSupport(void)
{
    INOTIA_TODO("TouchInfo_IsSupport");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UI_BUTTON_GRAPH_MoveLeft
void UI_BUTTON_GRAPH_MoveLeft(UI_BUTTON_GRAPH *pGraph)
{
    (void)pGraph;
    INOTIA_TODO("UI_BUTTON_GRAPH_MoveLeft");
}
#endif

#ifndef INOTIA_HAVE_UI_BUTTON_GRAPH_MoveRight
void UI_BUTTON_GRAPH_MoveRight(UI_BUTTON_GRAPH *pGraph)
{
    (void)pGraph;
    INOTIA_TODO("UI_BUTTON_GRAPH_MoveRight");
}
#endif

#ifndef INOTIA_HAVE_UI_BUTTON_GRAPH_ReleaseSelectedObject
void UI_BUTTON_GRAPH_ReleaseSelectedObject(UI_BUTTON_GRAPH *pGraph)
{
    (void)pGraph;
    INOTIA_TODO("UI_BUTTON_GRAPH_ReleaseSelectedObject");
}
#endif

#ifndef INOTIA_HAVE_UI_CreateGroupBaseControl
ControlObject *UI_CreateGroupBaseControl(ControlObject *pParent, int64_t x, int64_t y, int64_t w,
    int64_t h)
{
    (void)pParent; (void)x; (void)y; (void)w; (void)h;
    INOTIA_TODO("UI_CreateGroupBaseControl");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_UI_DrawTextOnCenter
int UI_DrawTextOnCenter(const char *szText, int nWidth, int nOffsetY)
{
    (void)szText; (void)nWidth; (void)nOffsetY;
    INOTIA_TODO("UI_DrawTextOnCenter");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UI_SetButtonImgGroup
void UI_SetButtonImgGroup(int64_t nIndex, int64_t nImage)
{
    (void)nIndex; (void)nImage;
    INOTIA_TODO("UI_SetButtonImgGroup");
}
#endif

#ifndef INOTIA_HAVE_UI_PopupProcess
int UI_PopupProcess(void)
{
    INOTIA_TODO("UI_PopupProcess");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UI_SetPopupProcessInfo
void UI_SetPopupProcessInfo(int64_t nAction, int64_t nPopup)
{
    (void)nAction; (void)nPopup;
    INOTIA_TODO("UI_SetPopupProcessInfo");
}
#endif

#ifndef INOTIA_HAVE_POPUPSTATE_Process
void POPUPSTATE_Process(void)
{
    INOTIA_TODO("POPUPSTATE_Process");
}
#endif

#ifndef INOTIA_HAVE_POPUPSTATE_Event
unsigned char POPUPSTATE_Event(int64_t nType, intptr_t nParam1, int64_t nParam2)
{
    (void)nType; (void)nParam1; (void)nParam2;
    INOTIA_TODO("POPUPSTATE_Event");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_bOn
unsigned char UIPopupMsg_bOn;
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_Init
void UIPopupMsg_Init(void)
{
    INOTIA_TODO("UIPopupMsg_Init");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_Process
void UIPopupMsg_Process(void)
{
    INOTIA_TODO("UIPopupMsg_Process");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_Draw
void UIPopupMsg_Draw(void)
{
    INOTIA_TODO("UIPopupMsg_Draw");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_Event
void UIPopupMsg_Event(int64_t nType, intptr_t nParam1, int64_t nParam2)
{
    (void)nType; (void)nParam1; (void)nParam2;
    INOTIA_TODO("UIPopupMsg_Event");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_CreateOK
void UIPopupMsg_CreateOK(const char *szText, int64_t nTextType, int64_t nUnknown,
    UIPOPUPMSG_PROC fpOK, intptr_t nParam)
{
    (void)szText; (void)nTextType; (void)nUnknown; (void)fpOK; (void)nParam;
    INOTIA_TODO("UIPopupMsg_CreateOK");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_CreateYesNo
void UIPopupMsg_CreateYesNo(const char *szText, int64_t nTextType, int64_t nUnknown1,
    int64_t nUnknown2, UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel, intptr_t nParam)
{
    (void)szText; (void)nTextType; (void)nUnknown1; (void)nUnknown2; (void)fpOK; (void)fpCancel; (void)nParam;
    INOTIA_TODO("UIPopupMsg_CreateYesNo");
}
#endif

#ifndef INOTIA_HAVE_UIPopupMsg_RelayoutForScreenChange
void UIPopupMsg_RelayoutForScreenChange(void)
{
    INOTIA_TODO("UIPopupMsg_RelayoutForScreenChange");
}
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_bOn
unsigned char TEXTINPUTSYSTEM_bOn;
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_pActiveTextInput
void *TEXTINPUTSYSTEM_pActiveTextInput;
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_Create
void TEXTINPUTSYSTEM_Create(void)
{
    INOTIA_TODO("TEXTINPUTSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_OnEvent
unsigned char TEXTINPUTSYSTEM_OnEvent(int64_t nType, intptr_t nParam)
{
    (void)nType; (void)nParam;
    INOTIA_TODO("TEXTINPUTSYSTEM_OnEvent");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_TEXTINPUTSYSTEM_FocusOff
void TEXTINPUTSYSTEM_FocusOff(void)
{
    INOTIA_TODO("TEXTINPUTSYSTEM_FocusOff");
}
#endif

#ifndef INOTIA_HAVE_UIPlayPorting_bDrawFlag
unsigned char UIPlayPorting_bDrawFlag;
#endif

#ifndef INOTIA_HAVE_UIGameMenu_SetGamePlayShortcutIndex
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex)
{
    (void)nIndex;
    INOTIA_TODO("UIGameMenu_SetGamePlayShortcutIndex");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_RealignBackButtons
void UIGameMenu_RealignBackButtons(void)
{
    INOTIA_TODO("UIGameMenu_RealignBackButtons");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_RefreshForScreenChange
void UIGameMenu_RefreshForScreenChange(void)
{
    INOTIA_TODO("UIGameMenu_RefreshForScreenChange");
}
#endif

#ifndef INOTIA_HAVE_NOTIFIER_Process
void NOTIFIER_Process(int nKind)
{
    (void)nKind;
    INOTIA_TODO("NOTIFIER_Process");
}
#endif

#ifndef INOTIA_HAVE_Network_GetState
int64_t Network_GetState(void)
{
    INOTIA_TODO("Network_GetState");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Network_PingObserver_End
void Network_PingObserver_End(void)
{
    INOTIA_TODO("Network_PingObserver_End");
}
#endif

#ifndef INOTIA_HAVE_Network_NextInterrup
void Network_NextInterrup(void)
{
    INOTIA_TODO("Network_NextInterrup");
}
#endif

#ifndef INOTIA_HAVE_NetworkStore_GetType
int64_t NetworkStore_GetType(void)
{
    INOTIA_TODO("NetworkStore_GetType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_NetworkStore_SetState
void NetworkStore_SetState(int64_t nState)
{
    (void)nState;
    INOTIA_TODO("NetworkStore_SetState");
}
#endif

#ifndef INOTIA_HAVE_SAVE_UnMerge
void SAVE_UnMerge(void)
{
    INOTIA_TODO("SAVE_UnMerge");
}
#endif

#ifndef INOTIA_HAVE_PLAYER_pMainPlayer
void *PLAYER_pMainPlayer;
#endif

#ifndef INOTIA_HAVE_PLAYER_nShortcutIndex
uint8_t PLAYER_nShortcutIndex;
#endif

#ifndef INOTIA_HAVE_MAP_ReapplyDisplaySize
void MAP_ReapplyDisplaySize(void)
{
    INOTIA_TODO("MAP_ReapplyDisplaySize");
}
#endif

#ifndef INOTIA_HAVE_IMGFONT_Create
void IMGFONT_Create(void)
{
    INOTIA_TODO("IMGFONT_Create");
}
#endif

#ifndef INOTIA_HAVE_OBJVIEWPOOL_Create
void OBJVIEWPOOL_Create(void)
{
    INOTIA_TODO("OBJVIEWPOOL_Create");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Create
void CHARSYSTEM_Create(void)
{
    INOTIA_TODO("CHARSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_MAPSYSTEM_Create
void MAPSYSTEM_Create(void)
{
    INOTIA_TODO("MAPSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_Create
void ACTSYSTEM_Create(void)
{
    INOTIA_TODO("ACTSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_Create
void ITEMSYSTEM_Create(void)
{
    INOTIA_TODO("ITEMSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_BUFFSYSTEM_Create
void BUFFSYSTEM_Create(void)
{
    INOTIA_TODO("BUFFSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_HATESYSTEM_Create
void HATESYSTEM_Create(void)
{
    INOTIA_TODO("HATESYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_PATHPOOL_Create
void PATHPOOL_Create(void)
{
    INOTIA_TODO("PATHPOOL_Create");
}
#endif

#ifndef INOTIA_HAVE_CHARSTATEPOOL_Create
void CHARSTATEPOOL_Create(void)
{
    INOTIA_TODO("CHARSTATEPOOL_Create");
}
#endif

#ifndef INOTIA_HAVE_EFFECTSYSTEM_Create
void EFFECTSYSTEM_Create(void)
{
    INOTIA_TODO("EFFECTSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_MONSYSTEM_Create
void MONSYSTEM_Create(void)
{
    INOTIA_TODO("MONSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_GOBJSYSTEM_Create
void GOBJSYSTEM_Create(void)
{
    INOTIA_TODO("GOBJSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_ASSYSTEM_Create
void ASSYSTEM_Create(void)
{
    INOTIA_TODO("ASSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_Create
void EVTSYSTEM_Create(void)
{
    INOTIA_TODO("EVTSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_Create
void QUESTSYSTEM_Create(void)
{
    INOTIA_TODO("QUESTSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_NPCSYSTEM_Create
void NPCSYSTEM_Create(void)
{
    INOTIA_TODO("NPCSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Create
void INSTANTMSGSYSTEM_Create(void)
{
    INOTIA_TODO("INSTANTMSGSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_POS_Initialize
void POS_Initialize(void)
{
    INOTIA_TODO("POS_Initialize");
}
#endif

#ifndef INOTIA_HAVE_GENSYSTEM_Create
void GENSYSTEM_Create(void)
{
    INOTIA_TODO("GENSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_CHARLOCSYSTEM_Create
void CHARLOCSYSTEM_Create(void)
{
    INOTIA_TODO("CHARLOCSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Create
void MAPTRASHSYSTEM_Create(void)
{
    INOTIA_TODO("MAPTRASHSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_NAMEHIDESYSTEM_Create
void NAMEHIDESYSTEM_Create(void)
{
    INOTIA_TODO("NAMEHIDESYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_DROPSYSTEM_Create
void DROPSYSTEM_Create(void)
{
    INOTIA_TODO("DROPSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_PLAYUI_Create
void PLAYUI_Create(void)
{
    INOTIA_TODO("PLAYUI_Create");
}
#endif

#ifndef INOTIA_HAVE_TEXTCTRLSYSTEM2_Create
void TEXTCTRLSYSTEM2_Create(void)
{
    INOTIA_TODO("TEXTCTRLSYSTEM2_Create");
}
#endif

#ifndef INOTIA_HAVE_MERCENARYGROUPSKILLSYSTEM_Initialize
void MERCENARYGROUPSKILLSYSTEM_Initialize(void)
{
    INOTIA_TODO("MERCENARYGROUPSKILLSYSTEM_Initialize");
}
#endif

#ifndef INOTIA_HAVE_UIDesc_Init
void UIDesc_Init(void)
{
    INOTIA_TODO("UIDesc_Init");
}
#endif

#ifndef INOTIA_HAVE_STATE_EnterGame
void STATE_EnterGame(void)
{
    INOTIA_TODO("STATE_EnterGame");
}
#endif

#ifndef INOTIA_HAVE_STATE_ExitGame
void STATE_ExitGame(void)
{
    INOTIA_TODO("STATE_ExitGame");
}
#endif

#ifndef INOTIA_HAVE_STATE_ProcessGame
void STATE_ProcessGame(void)
{
    INOTIA_TODO("STATE_ProcessGame");
}
#endif

#ifndef INOTIA_HAVE_STATE_PressKeyGame
void STATE_PressKeyGame(int nKey)
{
    (void)nKey;
    INOTIA_TODO("STATE_PressKeyGame");
}
#endif

#ifndef INOTIA_HAVE_STATE_ReleaseKeyGame
void STATE_ReleaseKeyGame(int nKey)
{
    (void)nKey;
    INOTIA_TODO("STATE_ReleaseKeyGame");
}
#endif

#ifndef INOTIA_HAVE_STATE_ResumeGame
void STATE_ResumeGame(void)
{
    INOTIA_TODO("STATE_ResumeGame");
}
#endif
