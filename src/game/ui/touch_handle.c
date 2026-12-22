/* touch_handle.c - TouchHandle_*: turns raw touch events into control events
 * and keeps the pressed, selected and dragged controls (see touch.h). */
#include <string.h>

#include "game/ui/touch.h"

static ControlObject *s_pMoving;   /* 0x2df578 being dragged */
static ControlObject *s_pSelected; /* 0x2df580 */
static ControlObject *s_pMoveOn;   /* 0x2df588 the control the dragged one is over */
static ControlObject *s_pPressed;  /* 0x2df590 under the finger since the press */
static TOUCHPOINT     s_ptLast;    /* 0x2df5a0 where the drag started */
static TOUCHPOINT     s_ptOffset;  /* 0x2df5c0 drag distance from s_ptLast */
static TOUCHDROP      s_drop;      /* 0x2df5d8 */

/* 0x001431cc size 100 */
void TouchHandle_Create(void)
{
    s_pMoving = NULL;
    s_pSelected = NULL;
    s_pMoveOn = NULL;
    TouchHandle_ResetDropEvent();
    ControlObject_DestroyInstance();
    s_pMoving = NULL;
    s_pSelected = NULL;
    s_pMoveOn = NULL;
    s_pPressed = NULL;
}

/* 0x00143230 size 48 */
void TouchHandle_Destroy(void)
{
    s_pMoving = NULL;
    s_pMoveOn = NULL;
    s_pSelected = NULL;
    TouchHandle_ResetDropEvent();
    ControlObject_DestroyInstance();
}

/* 0x00143260 size 148 */
void TouchHandel_Reset(void)
{
    TouchHandle_ResetMovingControl();
    TouchHandle_ResetSelectedControl();
    s_pPressed = NULL;
    TouchHandle_ResetDropEvent();
}

/* 0x001432f4 size 72
 * PORT: the original forgets s_pSelected, which then points into the freed
 * control; the next press would read it. Cleared here as well. */
void TouchHandle_OnControlDeleted(const ControlObject *pControl)
{
    if (pControl == NULL)
        return;
    if (s_pMoving == pControl)
        s_pMoving = NULL;
    if (s_pSelected == pControl)
        s_pSelected = NULL;
    if (s_pMoveOn == pControl)
        s_pMoveOn = NULL;
    if (s_pPressed == pControl)
        s_pPressed = NULL;
}

static void SetOffset(const TOUCHPOINT *pPoint)
{
    s_ptOffset.nX = pPoint->nX - s_ptLast.nX;
    s_ptOffset.nY = pPoint->nY - s_ptLast.nY;
}

/* Tells an active control that it lost the selection (inlined in several
 * places in the original). */
static void SendUnfocus(ControlObject *pControl)
{
    CONTROL_CONTROLPROC fpProc;

    if (pControl == NULL || ControlObject_GetActive(pControl) != CONTROL_ACTIVE_ON)
        return;
    fpProc = ControlObject_GetControlProc(pControl);
    if (fpProc != NULL && (ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_UNFOCUS))
        fpProc(pControl, CONTROL_EVENT_UNFOCUS, &s_ptLast, pControl);
}

/* 0x0014333c size 180 */
int64_t TouchHandle_Move(ControlObject *pControl, const TOUCHPOINT *pPoint, void *pParam)
{
    CONTROL_CONTROLPROC fpProc;

    (void)pControl;
    SetOffset(pPoint);
    if (s_pMoving == NULL)
        return CONTROL_NOT_HANDLED;
    if (!(ControlObject_GetControlEventType(s_pMoving) & CONTROL_EVENT_MOVING)) {
        s_ptLast = *pPoint;
        s_pMoving = NULL;
        return CONTROL_HANDLED_PASS;
    }
    fpProc = ControlObject_GetControlProc(s_pMoving);
    if (fpProc == NULL)
        return CONTROL_NOT_HANDLED;
    return fpProc(s_pMoving, CONTROL_EVENT_MOVING, &s_ptLast, pParam);
}

/* 0x001433f0 size 200 */
int64_t TouchHandle_MoveOn(ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    CONTROL_CONTROLPROC fpProc;
    TOUCHDROP drop;
    int64_t nResult;

    if (!ControlObject_IncludePoint(pControl, pPoint))
        return CONTROL_NOT_HANDLED;
    fpProc = ControlObject_GetControlProc(pControl);
    if (fpProc == NULL || !(ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_MOVEON))
        return CONTROL_NOT_HANDLED;
    drop.pTarget = pControl;
    drop.pSource = s_pMoving;
    drop.point = *pPoint;
    nResult = fpProc(pControl, CONTROL_EVENT_MOVEON, pPoint, &drop);
    if (nResult == CONTROL_HANDLED)
        s_pMoveOn = pControl;
    return nResult;
}

/* 0x001434b8 size 248 */
int64_t TouchHandle_MoveOut(ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    CONTROL_CONTROLPROC fpProc;
    TOUCHDROP drop;

    if (pControl == NULL)
        return CONTROL_NOT_HANDLED;
    fpProc = ControlObject_GetControlProc(pControl);
    if (fpProc == NULL || !(ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_MOVEOUT))
        return CONTROL_NOT_HANDLED;
    if (s_pMoveOn == pControl) {
        if (ControlObject_IncludePoint(pControl, pPoint))
            return CONTROL_NOT_HANDLED;
        s_pMoveOn = NULL;
    }
    drop.pTarget = pControl;
    drop.pSource = s_pMoving;
    drop.point = *pPoint;
    fpProc(pControl, CONTROL_EVENT_MOVEOUT, pPoint, &drop);
    return CONTROL_HANDLED;
}

/* 0x001435b0 size 12 */
int TouchHandle_CheckChild(const ControlObject *pControl, const void *pKey)
{
    return (const void *)pControl == pKey;
}

static int IsHandled(int64_t nResult)
{
    return nResult == CONTROL_HANDLED || nResult == CONTROL_HANDLED_PASS;
}

/* The drag half of TouchHandle_Event: a move, or a second press, while a
 * control is being dragged. */
static int64_t EventMoving(ControlObject *pRoot, const TOUCHPOINT *pPoint, void *pParam2)
{
    int64_t nMoving = CONTROL_NOT_HANDLED;
    int64_t nOver;
    ControlObject *pMoveOn;

    SetOffset(pPoint);
    s_pMoving = s_pSelected;
    if (s_pMoving != NULL) {
        CONTROL_CONTROLPROC fpProc;

        if (!(ControlObject_GetControlEventType(s_pMoving) & CONTROL_EVENT_MOVING)) {
            s_pMoving = NULL;
            s_ptLast = *pPoint;
            return 1;
        }
        fpProc = ControlObject_GetControlProc(s_pMoving);
        if (fpProc != NULL) {
            nMoving = fpProc(s_pMoving, CONTROL_EVENT_MOVING, &s_ptLast, pParam2);
            if (nMoving == CONTROL_HANDLED_PASS)
                return 1;
        }
    }
    pMoveOn = s_pMoveOn;
    nOver = ControlObject_EventProc(pRoot, CONTROL_INPUT_MOVE, pPoint, pParam2);
    TouchHandle_MoveOut(pMoveOn, pPoint);
    if (IsHandled(nOver))
        return 1;
    if (IsHandled(nMoving))
        return ControlObject_IsAncestor(s_pMoving, pRoot);
    return 0;
}

/* 0x001435bc size 744 */
int64_t TouchHandle_Event(ControlObject *pRoot, int64_t nInput, const void *pParam, void *pParam2)
{
    const TOUCHPOINT *pPoint = pParam;
    int64_t nResult;

    switch (nInput) {
    case CONTROL_INPUT_PRESS:
        if (s_pMoving != NULL)
            return EventMoving(pRoot, pPoint, pParam2);
        s_ptLast = *pPoint;
        nResult = ControlObject_EventProc(pRoot, nInput, pParam, pParam2);
        if (IsHandled(nResult)) {
            if (nResult == CONTROL_HANDLED)
                s_pMoving = s_pSelected;
            s_pPressed = s_pSelected;
            return 1;
        }
        break;
    case CONTROL_INPUT_RELEASE:
        nResult = ControlObject_EventProc(pRoot, nInput, pParam, pParam2);
        s_ptLast = *pPoint;
        TouchHandle_ResetMovingControl();
        s_pPressed = NULL;
        if (IsHandled(nResult))
            return 1;
        break;
    case CONTROL_INPUT_MOVE:
        if (s_pMoving != NULL)
            return EventMoving(pRoot, pPoint, pParam2);
        nResult = ControlObject_EventProc(pRoot, CONTROL_INPUT_SELECT, pParam, pParam2);
        if (IsHandled(nResult))
            return 1;
        return TouchHandle_SetSelectedControl(NULL, &s_ptLast,
                                              CONTROL_EVENT_FOCUS | CONTROL_EVENT_PRESS) != 0;
    case CONTROL_INPUT_SELECT:
        nResult = ControlObject_EventProc(pRoot, nInput, pParam, pParam2);
        if (IsHandled(nResult))
            return 1;
        break;
    default:
        return IsHandled(ControlObject_EventProc(pRoot, nInput, pParam, pParam2));
    }
    TouchHandle_ResetSelectedControl();
    return 0;
}

/* 0x001438a4 size 496
 * nEvents: which of the PRESS, FOCUS and MOVEPOINTER events to send. */
int64_t TouchHandle_SetSelectedControl(ControlObject *pControl, const TOUCHPOINT *pPoint,
                                       unsigned nEvents)
{
    ControlObject *pOld = s_pSelected;
    CONTROL_CONTROLPROC fpProc;
    int64_t nResult = 0;

    if (pControl == NULL) {
        s_pSelected = NULL;
        SendUnfocus(pOld);
        return 0;
    }
    fpProc = ControlObject_GetControlProc(pControl);
    if (fpProc == NULL) {
        s_pSelected = pControl;
        ControlObject_CalcCursorIndex(pControl);
        return 0;
    }
    if (pOld == pControl) {
        pOld = NULL;
        if (s_pPressed != NULL && ControlObject_GetActive(s_pPressed) == CONTROL_ACTIVE_ON) {
            if (!(nEvents & ControlObject_GetControlEventType(pControl) &
                  CONTROL_EVENT_MOVEPOINTER))
                return 0;
            fpProc = ControlObject_GetControlProc(s_pPressed);
            return fpProc(s_pPressed, CONTROL_EVENT_MOVEPOINTER, pPoint, NULL);
        }
        if (nEvents & ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_FOCUS) {
            ControlObject_CalcCursorIndex(s_pSelected);
            nResult = CONTROL_HANDLED;
        }
    } else {
        s_pSelected = pControl;
        ControlObject_CalcCursorIndex(pControl);
        if (nEvents & ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_FOCUS) {
            nResult = fpProc(pControl, CONTROL_EVENT_FOCUS, pPoint, pOld);
            if (nResult != CONTROL_HANDLED) {
                /* refused: the old control stays selected */
                ControlObject_CalcCursorIndex(pOld);
                s_pSelected = pOld;
                pOld = NULL;
            }
        }
    }
    if (nEvents & ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_PRESS) {
        fpProc = ControlObject_GetControlProc(pControl);
        nResult = fpProc(pControl, CONTROL_EVENT_PRESS, pPoint, NULL);
    }
    SendUnfocus(pOld);
    return nResult;
}

/* 0x00143a94 size 480: the fpEventProc of all controls that react to touch */
int64_t TouchHandle_ControlEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                     void *pParam2)
{
    const TOUCHPOINT *pPoint = pParam;

    (void)pParam2;
    switch (nInput) {
    case CONTROL_INPUT_PRESS:
        if (s_pMoving != NULL)
            return CONTROL_NOT_HANDLED;
        return TouchHandle_ProcessSelectedControl(
            pControl, pPoint, CONTROL_EVENT_MOVEPOINTER | CONTROL_EVENT_FOCUS | CONTROL_EVENT_PRESS);
    case CONTROL_INPUT_SELECT:
        return TouchHandle_ProcessSelectedControl(pControl, pPoint,
                                                  CONTROL_EVENT_MOVEPOINTER | CONTROL_EVENT_FOCUS);
    case CONTROL_INPUT_RELEASE:
        if (!ControlObject_IncludePoint(pControl, pPoint))
            return CONTROL_NOT_HANDLED;
        return TouchHandle_SetReleaseEvent(pControl, pPoint);
    case CONTROL_INPUT_MOVE:
    case CONTROL_INPUT_MOVEON:
        if (s_pMoving == pControl)
            return CONTROL_NOT_HANDLED;
        return TouchHandle_MoveOn(pControl, pPoint);
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x00143c74 size 112 */
int64_t TouchHandle_ProcessSelectedControl(ControlObject *pControl, const TOUCHPOINT *pPoint,
                                           unsigned nEvents)
{
    int64_t nResult;

    if (!ControlObject_IncludePoint(pControl, pPoint))
        return CONTROL_NOT_HANDLED;
    nResult = TouchHandle_SetSelectedControl(pControl, pPoint, nEvents);
    if (nResult == CONTROL_HANDLED)
        s_ptLast = *pPoint;
    return nResult;
}

/* Puts the dragged control where it was dropped. */
static void DropMovingControl(void)
{
    UIPOINT pt = ControlObject_GetRelativePointFromXY(s_pMoving, s_ptOffset.nX, s_ptOffset.nY);

    ControlObject_SetRelativePoint(s_pMoving, pt.nX, pt.nY);
}

/* 0x00143ce4 size 340 */
int64_t TouchHandle_SetReleaseEvent(ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    CONTROL_CONTROLPROC fpProc = ControlObject_GetControlProc(pControl);
    int64_t nResult;

    s_drop.pSource = s_pMoving;
    if (pPoint != NULL)
        s_drop.point = *pPoint;
    s_drop.pTarget = pControl;

    if (s_pMoving == NULL || s_pMoving == pControl) {
        nResult = CONTROL_HANDLED_PASS;
        if (fpProc != NULL &&
            (ControlObject_GetControlEventType(pControl) & CONTROL_EVENT_RELEASE))
            nResult = fpProc(pControl, CONTROL_EVENT_RELEASE, pPoint, &s_drop);
        s_pMoving = NULL;
        return nResult;
    }

    /* another control is dropped on this one */
    if (fpProc == NULL ||
        !(ControlObject_GetControlEventType(s_pMoving) & CONTROL_EVENT_MOVING) ||
        (~ControlObject_GetControlEventType(pControl) &
         (CONTROL_EVENT_MOVEON | CONTROL_EVENT_MOVEOUT)) != 0)
        return CONTROL_NOT_HANDLED;
    nResult = fpProc(pControl, CONTROL_EVENT_DROP, pPoint, &s_drop);
    if (nResult != CONTROL_HANDLED)
        return nResult;
    /* PORT: the drop handler may have deleted the dragged control */
    if (s_pMoving != NULL)
        DropMovingControl();
    s_pMoving = NULL;
    s_pMoveOn = NULL;
    return CONTROL_HANDLED;
}

/* 0x00143e38 size 12 */
int TouchHandle_CompareAddress(const ControlObject *pControl, const void *pKey)
{
    return (const void *)pControl == pKey;
}

/* 0x00143e44 size 116 */
void TouchHandle_DeleteControl(ControlObject *pControl)
{
    if (ControlObject_Find(pControl, s_pSelected, TouchHandle_CompareAddress) != NULL)
        TouchHandle_SetCursor(pControl, NULL);
    ControlObject_Delete(&pControl);
}

/* 0x00143eb8 size 192: selects pControl, or nothing below pParent when NULL */
ControlObject *TouchHandle_SetCursor(ControlObject *pParent, ControlObject *pControl)
{
    if (pParent == NULL)
        return NULL;
    if (pControl == NULL) {
        TouchHandle_ResetSelectedControl();
        ControlObject_DeleteCursor(pParent);
        return NULL;
    }
    if (!ControlObject_IsShowAndFocus(pControl))
        return NULL;
    TouchHandle_SetSelectedControl(pControl, &s_ptLast, CONTROL_EVENT_FOCUS);
    return s_pSelected;
}

/* 0x00143f78 size 12 */
TOUCHPOINT *TouchHandle_GetControlOffset(void)
{
    return &s_ptOffset;
}

/* 0x00143f84 size 12 */
ControlObject *TouchHandle_GetSelectedControl(void)
{
    return s_pSelected;
}

/* 0x00143f90 size 120 */
void TouchHandle_ResetSelectedControl(void)
{
    ControlObject *pOld = s_pSelected;

    s_pSelected = NULL;
    SendUnfocus(pOld);
}

/* 0x00144008 size 12 */
TOUCHDROP *TouchHandle_GetDropEvent(void)
{
    return &s_drop;
}

/* 0x00144014 size 24 */
void TouchHandle_ResetDropEvent(void)
{
    memset(&s_drop, 0, sizeof(s_drop));
}

/* 0x0014402c size 12 */
ControlObject *TouchHandle_GetMovingControl(void)
{
    return s_pMoving;
}

/* 0x00144038 size 12 */
ControlObject *TouchHandle_GetMoveOnControl(void)
{
    return s_pMoveOn;
}

/* 0x00144044 size 252: ends a drag */
void TouchHandle_ResetMovingControl(void)
{
    if (s_pMoving != NULL &&
        ControlObject_Find(ControlObject_GetRoot(), s_pMoving, TouchHandle_CompareAddress) !=
            NULL) {
        CONTROL_CONTROLPROC fpProc = ControlObject_GetControlProc(s_pMoving);

        if (fpProc != NULL &&
            (ControlObject_GetControlEventType(s_pMoving) & CONTROL_EVENT_MOVEEND)) {
            int64_t nResult;

            s_drop.pTarget = s_pMoving;
            s_drop.pSource = s_pMoveOn;
            s_drop.point = s_ptLast;
            nResult = fpProc(s_pMoving, CONTROL_EVENT_MOVEEND, &s_ptLast, &s_drop);
            if (nResult != CONTROL_HANDLED && s_pMoving != NULL)
                DropMovingControl();
        }
    }
    s_pMoving = NULL;
    s_pMoveOn = NULL;
    memset(&s_ptOffset, 0, sizeof(s_ptOffset));
}

/* 0x00144140 size 112 */
ControlObject *TouchHandle_GetNextCursor(ControlObject *pParent)
{
    ControlObject *pControl = ControlObject_GetNextCursor(pParent);

    if (pControl == NULL)
        return NULL;
    TouchHandle_SetSelectedControl(pControl, &s_ptLast, CONTROL_EVENT_FOCUS);
    return s_pSelected;
}

/* 0x001441b0 size 112 */
ControlObject *TouchHandle_GetPrevCursor(ControlObject *pParent)
{
    ControlObject *pControl = ControlObject_GetPrevCursor(pParent);

    if (pControl == NULL)
        return NULL;
    TouchHandle_SetSelectedControl(pControl, &s_ptLast, CONTROL_EVENT_FOCUS);
    return s_pSelected;
}

/* ---- control event masks -------------------------------------------------- */

#define EVENTS_SELECT (CONTROL_EVENT_PRESS | CONTROL_EVENT_RELEASE)
#define EVENTS_MOVE   (CONTROL_EVENT_MOVEEND | CONTROL_EVENT_MOVING)
#define EVENTS_ON     (CONTROL_EVENT_MOVEON | CONTROL_EVENT_MOVEOUT)
#define EVENTS_DROP   (EVENTS_MOVE | EVENTS_ON)
#define EVENTS_FOCUS  (CONTROL_EVENT_FOCUS | CONTROL_EVENT_UNFOCUS)

static void Use(ControlObject *pControl, int nEvents)
{
    ControlObject_SetControlEventType(pControl,
                                      ControlObject_GetControlEventType(pControl) | nEvents);
}

static void Unuse(ControlObject *pControl, int nEvents)
{
    ControlObject_SetControlEventType(pControl,
                                      ControlObject_GetControlEventType(pControl) & ~nEvents);
}

static int Uses(const ControlObject *pControl, int nEvents)
{
    return (ControlObject_GetControlEventType(pControl) & nEvents) == nEvents;
}

/* 0x00144220 size 44 */
void TouchHandle_UseControlEventSelect(ControlObject *pControl)
{
    Use(pControl, EVENTS_SELECT);
}

/* 0x0014424c size 44 */
void TouchHandle_UnuseControlEventSelect(ControlObject *pControl)
{
    Unuse(pControl, EVENTS_SELECT);
}

/* 0x00144278 size 32 */
int TouchHandle_IsControlEventSelect(const ControlObject *pControl)
{
    return Uses(pControl, EVENTS_SELECT);
}

/* 0x00144298 size 68 */
void TouchHandle_UseControlEventMove(ControlObject *pControl)
{
    Use(pControl, EVENTS_MOVE);
    Unuse(pControl, CONTROL_EVENT_MOVEPOINTER);
}

/* 0x001442dc size 44 */
void TouchHandle_UnuseControlEventMovePointer(ControlObject *pControl)
{
    Unuse(pControl, CONTROL_EVENT_MOVEPOINTER);
}

/* 0x00144308 size 44 */
void TouchHandle_UnuseControlEventMove(ControlObject *pControl)
{
    Unuse(pControl, EVENTS_MOVE);
}

/* 0x00144334 size 32 */
int TouchHandle_IsControlEventMove(const ControlObject *pControl)
{
    return Uses(pControl, EVENTS_MOVE);
}

/* 0x00144354 size 44 */
void TouchHandle_UseControlEventOn(ControlObject *pControl)
{
    Use(pControl, EVENTS_ON);
}

/* 0x00144380 size 44 */
void TouchHandle_UnuseControlEventOn(ControlObject *pControl)
{
    Unuse(pControl, EVENTS_ON);
}

/* 0x001443ac size 32 */
int TouchHandle_IsControlEventOn(const ControlObject *pControl)
{
    return Uses(pControl, EVENTS_ON);
}

/* 0x001443cc size 44 */
void TouchHandle_UseControlEventDrop(ControlObject *pControl)
{
    Use(pControl, EVENTS_DROP);
}

/* 0x001443f8 size 44 */
void TouchHandle_UnuseControlEventDrop(ControlObject *pControl)
{
    Unuse(pControl, EVENTS_DROP);
}

/* 0x00144424 size 32 */
int TouchHandle_IsControlEventDrop(const ControlObject *pControl)
{
    return Uses(pControl, EVENTS_DROP);
}

/* 0x00144444 size 44 */
void TouchHandle_UseControlEventFocus(ControlObject *pControl)
{
    Use(pControl, EVENTS_FOCUS);
}

/* 0x00144470 size 44 */
void TouchHandle_UnuseControlEventFocus(ControlObject *pControl)
{
    Unuse(pControl, EVENTS_FOCUS);
}

/* 0x0014449c size 32 */
int TouchHandle_IsControlEventFocus(const ControlObject *pControl)
{
    return Uses(pControl, EVENTS_FOCUS);
}

/* 0x001444bc size 64 */
void TouchHandle_UseControlEventMovePointer(ControlObject *pControl)
{
    Use(pControl, CONTROL_EVENT_MOVEPOINTER);
    Unuse(pControl, EVENTS_MOVE);
}

/* 0x001444fc size 24 */
int TouchHandle_IsControlEventMovePointer(const ControlObject *pControl)
{
    return Uses(pControl, CONTROL_EVENT_MOVEPOINTER);
}
