/* ControlButton_*: a control that runs a callback when pressed or released. */
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/touch.h"

/* Is the point inside the control on the screen? */
static int Button_IsInside(const ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    return Rect_IncludePointRelative(&rect, pPoint->nX, pPoint->nY);
}

/* 0x14b210 size 4 */
int64_t ControlButton_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x14b214 size 632: a button in a scroll area passes the touch on to it
 * and runs its callback only if the area did not start to scroll. */
int64_t ControlButton_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                       const TOUCHPOINT *pPoint, void *pParam)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);
    ControlObject *pScroll = pButton->pScroll;

    (void)pParam;
    if (pPoint == NULL && (nEvent == CONTROL_EVENT_PRESS || nEvent == CONTROL_EVENT_RELEASE)) {
        if (ControlObject_GetActive(pControl) == CONTROL_ACTIVE_ON)
            return pButton->fpExecute(pControl);
        return CONTROL_HANDLED;
    }

    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        if (pScroll == NULL) {
            pButton->nState = CONTROLBUTTON_PRESSED;
            if (ControlObject_GetControlEventCallType(pControl) == CONTROL_CALL_ON_PRESS)
                return pButton->fpExecute(pControl);
        } else {
            if (!Button_IsInside(pControl, pPoint))
                return CONTROL_HANDLED_PASS;
            pButton->nState = CONTROLBUTTON_PRESSED;
            ControlScroll_EventProcPressed(pScroll, pPoint->nX, pPoint->nY);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        if (pScroll == NULL) {
            pButton->nState = CONTROLBUTTON_RELEASED;
            if (ControlObject_GetControlEventCallType(pControl) == CONTROL_CALL_ON_RELEASE)
                return pButton->fpExecute(pControl);
        } else {
            if (!Button_IsInside(pControl, pPoint))
                return CONTROL_HANDLED_PASS;
            pButton->nState = CONTROLBUTTON_RELEASED;
            ControlScroll_EventProcReleased(pScroll, pPoint->nX, pPoint->nY);
            if (ControlScroll_GetState(pScroll) == CONTROLSCROLL_IDLE)
                pButton->fpExecute(pControl);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEEND:
        if (pScroll != NULL) {
            ControlScroll_EventProcReleased(pScroll, pPoint->nX, pPoint->nY);
            pButton->nState = CONTROLBUTTON_NORMAL;
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVING:
        if (pScroll != NULL) {
            const TOUCHPOINT *pOffset = TouchHandle_GetControlOffset();

            ControlScroll_EventProcMovePointer(pScroll, pPoint->nX + pOffset->nX,
                                               pPoint->nY + pOffset->nY);
            if (ControlScroll_IsRun(pScroll))
                pButton->nState = CONTROLBUTTON_NORMAL;
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        if (pScroll != NULL && !Button_IsInside(pControl, pPoint))
            return CONTROL_HANDLED_PASS;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_UNFOCUS:
        pButton->nState = CONTROLBUTTON_NORMAL;
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x14b48c size 24 */
CONTROL_EXECUTEPROC ControlButton_GetExecuteProc(const ControlObject *pControl)
{
    const CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    return pButton->fpExecute;
}

/* 0x14b4a4 size 192 */
ControlObject *ControlButton_Create(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute)
{
    ControlObject *pControl =
        ControlObject_AddControlObject(pParent, 0, 0, 3, ControlButton_EventProc);
    CONTROLBUTTON *pButton;

    ControlObject_SetControlProc(pControl, ControlButton_ControlEventProc);
    ControlObject_SetDeleteProc(pControl, ControlButton_Delete);
    ControlObject_SetUserType(pControl, CONTROL_USERTYPE_BUTTON);
    TouchHandle_UnuseControlEventOn(pControl);
    TouchHandle_UnuseControlEventMovePointer(pControl);

    pButton = MEM_Malloc(sizeof(*pButton));
    ControlObject_SetData(pControl, pButton);
    memset(pButton, 0, sizeof(*pButton)); /* PORT: the draw size was left unset */
    pButton->nDrawID = -1;
    pButton->nDrawSubID = -1;
    pButton->fpExecute = fpExecute;
    pButton->bOn = 1;
    return pControl;
}

/* 0x14b564 size 32 */
int ControlButton_Delete(ControlObject *pControl)
{
    if (pControl != NULL)
        MEM_Free(ControlObject_GetData(pControl));
    return 1;
}

/* 0x14b584 size 48 */
void ControlButton_SetText(ControlObject *pControl, const char *szText)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    memset(pButton->szText, 0, sizeof(pButton->szText));
    /* PORT: the original aborts on longer texts */
    strncpy(pButton->szText, szText, sizeof(pButton->szText) - 1);
}

/* 0x14b5b4 size 36 */
void ControlButton_SetDrawType(ControlObject *pControl, int nDrawType)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nDrawType = nDrawType;
}

/* 0x14b5d8 size 36 */
void ControlButton_SetDrawID(ControlObject *pControl, int64_t nDrawID)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nDrawID = nDrawID;
}

/* 0x14b5fc size 24 */
int64_t ControlButton_GetDrawID(const ControlObject *pControl)
{
    const CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    return pButton->nDrawID;
}

/* 0x14b614 size 36 */
void ControlButton_SetDrawSubID(ControlObject *pControl, int64_t nDrawSubID)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nDrawSubID = nDrawSubID;
}

/* 0x14b638 size 24 */
int64_t ControlButton_GetDrawSubID(const ControlObject *pControl)
{
    const CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    return pButton->nDrawSubID;
}

/* 0x14b650 size 40 */
void ControlButton_SetHotSpot(ControlObject *pControl, int64_t nX, int64_t nY)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nHotSpotX = nX;
    pButton->nHotSpotY = nY;
}

/* 0x14b678 size 40 */
void ControlButton_SetDrawSize(ControlObject *pControl, int64_t nW, int64_t nH)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nDrawW = nW;
    pButton->nDrawH = nH;
}

/* 0x14b6a0 size 36 */
void ControlButton_SetState(ControlObject *pControl, int nState)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->nState = (uint8_t)nState;
}

/* 0x14b6c4 size 36 */
void ControlButton_SetOn(ControlObject *pControl, int bOn)
{
    CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

    pButton->bOn = (uint8_t)bOn;
}

/* 0x14b6e8 size 40 */
void ControlButton_SetScrollControl(ControlObject *pControl, ControlObject *pScroll)
{
    if (pControl != NULL) {
        CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

        pButton->pScroll = pScroll;
    }
}

/* 0x14b710 size 28 */
CONTROL_DRAWPROC ControlButton_GetDrawProc(const ControlObject *pControl)
{
    const CONTROLBUTTON *pButton;

    if (pControl == NULL)
        return NULL;
    pButton = ControlObject_GetData(pControl);
    return pButton->fpDraw;
}

/* 0x14b72c size 40 */
void ControlButton_SetDrawProc(ControlObject *pControl, CONTROL_DRAWPROC fpDraw)
{
    if (pControl != NULL) {
        CONTROLBUTTON *pButton = ControlObject_GetData(pControl);

        pButton->fpDraw = fpDraw;
    }
}

/* 0x14b754 size 80 */
void ControlButton_Draw(ControlObject *pControl)
{
    const CONTROLBUTTON *pButton;

    if (pControl == NULL || ControlObject_GetShow(pControl) == CONTROL_SHOW_OFF)
        return;
    pButton = ControlObject_GetData(pControl);
    if (pButton != NULL && pButton->fpDraw != NULL)
        pButton->fpDraw(pControl);
}
