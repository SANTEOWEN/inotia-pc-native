/* touch.h - TouchHandle_* (which control is pressed, selected, dragged),
 * TouchInfo_*, InputLayer_* (the fixed root groups) and SimulateTouch*. */
#ifndef INOTIA_GAME_UI_TOUCH_H
#define INOTIA_GAME_UI_TOUCH_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* pParam of the RELEASE, DROP, MOVEEND, MOVEON and MOVEOUT control events. */
typedef struct TOUCHDROP {
    ControlObject *pTarget; /* MOVEEND: the dragged control; else the control under the point */
    ControlObject *pSource; /* MOVEEND: the control it was over; else the dragged control */
    TOUCHPOINT     point;
} TOUCHDROP;

void    TouchHandle_Create(void);
void    TouchHandle_Destroy(void);
void    TouchHandel_Reset(void); /* original typo */
void    TouchHandle_OnControlDeleted(const ControlObject *pControl);
int64_t TouchHandle_Move(ControlObject *pControl, const TOUCHPOINT *pPoint, void *pParam);
int64_t TouchHandle_MoveOn(ControlObject *pControl, const TOUCHPOINT *pPoint);
int64_t TouchHandle_MoveOut(ControlObject *pControl, const TOUCHPOINT *pPoint);
int     TouchHandle_CheckChild(const ControlObject *pControl, const void *pKey);
/* Entry point: a raw event for the tree below pRoot; nonzero = used. */
int64_t TouchHandle_Event(ControlObject *pRoot, int64_t nInput, const void *pParam, void *pParam2);
int64_t TouchHandle_SetSelectedControl(ControlObject *pControl, const TOUCHPOINT *pPoint,
                                       unsigned nEvents);
int64_t TouchHandle_ControlEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                     void *pParam2);
int64_t TouchHandle_ProcessSelectedControl(ControlObject *pControl, const TOUCHPOINT *pPoint,
                                           unsigned nEvents);
int64_t TouchHandle_SetReleaseEvent(ControlObject *pControl, const TOUCHPOINT *pPoint);
int     TouchHandle_CompareAddress(const ControlObject *pControl, const void *pKey);
void    TouchHandle_DeleteControl(ControlObject *pControl);
ControlObject *TouchHandle_SetCursor(ControlObject *pParent, ControlObject *pControl);
TOUCHPOINT    *TouchHandle_GetControlOffset(void);
ControlObject *TouchHandle_GetSelectedControl(void);
void TouchHandle_ResetSelectedControl(void);
TOUCHDROP     *TouchHandle_GetDropEvent(void);
void           TouchHandle_ResetDropEvent(void);
ControlObject *TouchHandle_GetMovingControl(void);
ControlObject *TouchHandle_GetMoveOnControl(void);
void           TouchHandle_ResetMovingControl(void);
ControlObject *TouchHandle_GetNextCursor(ControlObject *pParent);
ControlObject *TouchHandle_GetPrevCursor(ControlObject *pParent);

/* Which control events a control takes (ControlObject.nEventMask). */
void TouchHandle_UseControlEventSelect(ControlObject *pControl);
void TouchHandle_UnuseControlEventSelect(ControlObject *pControl);
int  TouchHandle_IsControlEventSelect(const ControlObject *pControl);
void TouchHandle_UseControlEventMove(ControlObject *pControl); /* excludes MovePointer */
void TouchHandle_UnuseControlEventMove(ControlObject *pControl);
int  TouchHandle_IsControlEventMove(const ControlObject *pControl);
void TouchHandle_UseControlEventOn(ControlObject *pControl);
void TouchHandle_UnuseControlEventOn(ControlObject *pControl);
int  TouchHandle_IsControlEventOn(const ControlObject *pControl);
void TouchHandle_UseControlEventDrop(ControlObject *pControl);
void TouchHandle_UnuseControlEventDrop(ControlObject *pControl);
int  TouchHandle_IsControlEventDrop(const ControlObject *pControl);
void TouchHandle_UseControlEventFocus(ControlObject *pControl);
void TouchHandle_UnuseControlEventFocus(ControlObject *pControl);
int  TouchHandle_IsControlEventFocus(const ControlObject *pControl);
void TouchHandle_UseControlEventMovePointer(ControlObject *pControl); /* excludes Move */
void TouchHandle_UnuseControlEventMovePointer(ControlObject *pControl);
int  TouchHandle_IsControlEventMovePointer(const ControlObject *pControl);

/* ---- TouchInfo: what the phone reports about its touch screen ------------- */
typedef struct TOUCHINFO {      /* 0x5d4 bytes in the original */
    char     unk_0[0x100];
    char     szProperty[0x440]; /* 0x100 system property TERMSVCOPT */
    char     szVersion[0x80];   /* 0x540 never filled */
    uint8_t  bSupported;        /* 0x5c0 */
    uint8_t  bDbClick;          /* 0x5c1 */
    int      nRepeat;           /* 0x5c4 150 */
    int      nMoveRange;        /* 0x5c8 25, a squared distance */
    uint16_t nRepeatMS;         /* 0x5cc */
    uint16_t nFirstRepeatMS;    /* 0x5ce */
    uint8_t  unk_5d0;
    uint8_t  nMethod;           /* 0x5d1 */
    uint8_t  nSensitivity;      /* 0x5d2 */
} TOUCHINFO;

int         TouchInfo_GetSystemPropertyValue(int64_t nError, char *szOut);
void        TouchInfo_GetInfo(int nRepeat, int nMoveDistance);
TOUCHINFO  *TouchInfo_GetInstance(void);
int         TouchInfo_IsSupport(void);
const char *TouchInfo_GetVersion(void);
int         TouchInfo_EnableDbClick(void);
int         TouchInfo_GetRepeatMS(void);
int         TouchInfo_GetFirstRepeatMS(void);
int         TouchInfo_GetType(void);
int         TouchInfo_GetMethod(void);
int         TouchInfo_GetSensitivity(void);

/* ---- InputLayer: the groups every screen hangs its controls into ----------
 * One root control with six children, asked in this order (highest depth
 * first): menu 600, virtual key 500, UI 400, character 300, item 200, map 100. */
ControlObject *InputLayer_Create(void);
void           InputLayer_Destroy(void);
ControlObject *InputLayer_GetRoot(void);
ControlObject *InputLayer_GetMap(void);
ControlObject *InputLayer_GetItem(void);
ControlObject *InputLayer_GetCharacter(void);
ControlObject *InputLayer_GetUI(void);
ControlObject *InputLayer_GetVirtualKey(void);
ControlObject *InputLayer_SetVirtualKey(ControlObject *pControl);
ControlObject *InputLayer_GetMenu(void);
/* Moves the controls at the screen edges inside the display's safe area. */
void           InputLayer_ApplySafeInsets(void);
void           InputLayer_ClearSafeInsets(void);
/* Moves and stretches all controls from one logical screen size to another. */
void           InputLayer_RelayoutForScreenSize(int64_t nOldW, int64_t nOldH, int64_t nNewW,
                                                int64_t nNewH);

/* ---- touches made by the game itself (logical screen coordinates) --------- */
void SimulateTouchPress(int x, int y);
void SimulateTouchMove(int x, int y);
void SimulateTouchRelease(int x, int y);

#ifdef __cplusplus
}
#endif
#endif
