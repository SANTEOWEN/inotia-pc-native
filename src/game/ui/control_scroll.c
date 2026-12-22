/* ControlScroll_*: a clipped area whose content follows the finger and keeps
 * rolling after the release. The position is the content's offset: 0 at the
 * start, negative further on. */
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"

#define CONTROLSCROLL_STILL_MS 1500 /* a drag without movement for so long is given up */

static int Scroll_IsScrollable(const CONTROLSCROLL *pScroll)
{
    return pScroll->nViewSize < pScroll->nContentSize;
}

/* The coordinate along the scroll direction. */
static int64_t Scroll_Along(const CONTROLSCROLL *pScroll, int64_t x, int64_t y)
{
    return pScroll->nDirection == CONTROLSCROLL_HORIZONTAL ? x : y;
}

static void Scroll_ClampPos(CONTROLSCROLL *pScroll)
{
    if (pScroll->nPos > pScroll->nMaxPos)
        pScroll->nPos = pScroll->nMaxPos;
    else if (pScroll->nPos < pScroll->nViewSize - pScroll->nContentSize)
        pScroll->nPos = pScroll->nViewSize - pScroll->nContentSize;
}

static void Scroll_MoveTarget(const CONTROLSCROLL *pScroll)
{
    UIPOINT point;

    if (pScroll->pTargetGroup == NULL)
        return;
    point = ControlObject_GetRelativePoint(pScroll->pTargetGroup);
    if (pScroll->nDirection == CONTROLSCROLL_HORIZONTAL)
        point.nX = pScroll->nPos;
    else
        point.nY = pScroll->nPos;
    ControlObject_SetPoint(pScroll->pTargetGroup, point.nX, point.nY);
}

/* The key, index and Scroll entry points move the target vertically whatever
 * the direction. */
static void Scroll_MoveTargetVertical(const CONTROLSCROLL *pScroll)
{
    if (pScroll->pTargetGroup != NULL) {
        UIPOINT point = ControlObject_GetRelativePoint(pScroll->pTargetGroup);

        ControlObject_SetPoint(pScroll->pTargetGroup, point.nX, pScroll->nPos);
    }
}

/* Uses up the movement since the last frame, limited to nMaxStep. */
static int64_t Scroll_TakeDelta(CONTROLSCROLL *pScroll)
{
    int64_t nDelta = pScroll->nDelta;

    if (MATH_Abs((int)nDelta) > pScroll->nMaxStep)
        nDelta = nDelta < 0 ? -pScroll->nMaxStep : pScroll->nMaxStep;
    pScroll->nDelta = 0;
    return nDelta;
}

/* 0x14bb64 size 4 */
int64_t ControlScroll_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x14bb68 size 404 */
int64_t ControlScroll_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                       const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_MOVEPOINTER:
        ControlScroll_EventProcMovePointer(pControl, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        ControlScroll_EventProcReleased(pControl, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_PRESS:
        ControlScroll_EventProcPressed(pControl, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x14bcfc size 180 */
void ControlScroll_EventProcPressed(ControlObject *pControl, int64_t x, int64_t y)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    if (pScroll->nTextCtrlID >= 0)
        ControlScroll_TextCtrlProc(pControl);
    if (!Scroll_IsScrollable(pScroll))
        return;
    pScroll->nLastTime = CS_knlCurrentTime();
    pScroll->nDelta = 0;
    pScroll->nLastPos = Scroll_Along(pScroll, x, y);
    pScroll->nState = CONTROLSCROLL_PRESSED;
    pScroll->bProcessed = 1;
}

/* 0x14bdb0 size 140 */
void ControlScroll_EventProcReleased(ControlObject *pControl, int64_t x, int64_t y)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    if (!Scroll_IsScrollable(pScroll))
        return;
    pScroll->nLastTime = CS_knlCurrentTime();
    pScroll->nDelta = Scroll_Along(pScroll, x, y) - pScroll->nLastPos;
    if (pScroll->nState == CONTROLSCROLL_IDLE)
        return;
    if (pScroll->nState == CONTROLSCROLL_PRESSED &&
        MATH_Abs((int)pScroll->nDelta) < pScroll->nMinVariation)
        pScroll->nState = CONTROLSCROLL_IDLE;
    else
        pScroll->nState = CONTROLSCROLL_INERTIA;
}

/* 0x14be3c size 108 */
void ControlScroll_EventProcMovePointer(ControlObject *pControl, int64_t x, int64_t y)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);
    int64_t nPos;

    if (!Scroll_IsScrollable(pScroll))
        return;
    pScroll->nLastTime = CS_knlCurrentTime();
    nPos = Scroll_Along(pScroll, x, y);
    pScroll->nDelta = nPos - pScroll->nLastPos;
    if (pScroll->bProcessed) {
        pScroll->nLastPos = nPos;
        pScroll->bProcessed = 0;
    }
}

/* 0x14bea8 size 224 */
ControlObject *ControlScroll_Create(ControlObject *pParent, int nDirection,
                                    CONTROL_SCROLLDRAWPROC fpDraw)
{
    ControlObject *pControl =
        ControlObject_AddControlObject(pParent, 0, 0, 3, ControlScroll_EventProc);
    CONTROLSCROLL *pScroll;

    ControlObject_SetControlProc(pControl, ControlScroll_ControlEventProc);
    ControlObject_SetDeleteProc(pControl, ControlScroll_Delete);
    ControlObject_SetUserType(pControl, CONTROL_USERTYPE_SCROLL);
    TouchHandle_UnuseControlEventFocus(pControl);
    TouchHandle_UnuseControlEventMove(pControl);
    TouchHandle_UnuseControlEventDrop(pControl);
    TouchHandle_UnuseControlEventOn(pControl);

    pScroll = MEM_Malloc(sizeof(*pScroll));
    ControlObject_SetData(pControl, pScroll);
    memset(pScroll, 0, sizeof(*pScroll)); /* PORT: sizes were unset until SetOption */
    pScroll->nDirection = (int8_t)nDirection;
    pScroll->fpDraw = fpDraw;
    pScroll->nTextCtrlID = -1;
    return pControl;
}

/* 0x14bf88 size 32 */
int ControlScroll_Delete(ControlObject *pControl)
{
    if (pControl != NULL)
        MEM_Free(ControlObject_GetData(pControl));
    return 1;
}

/* 0x14bfa8 size 184: the view size is taken from the control's rectangle,
 * so set that first */
void ControlScroll_SetOption(ControlObject *pControl, int64_t nContentSize, int64_t nMaxStep)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nContentSize = nContentSize;
    pScroll->nMaxStep = nMaxStep;
    pScroll->nMinVariation = 1;
    if (pScroll->nDirection == CONTROLSCROLL_HORIZONTAL)
        pScroll->nViewSize = ControlObject_GetAbsoluteRect(pControl).nW;
    else if (pScroll->nDirection == CONTROLSCROLL_VERTICAL)
        pScroll->nViewSize = ControlObject_GetAbsoluteRect(pControl).nH;
}

/* 0x14c060 size 36 */
void ControlScroll_SetMinVariation(ControlObject *pControl, int64_t nMinVariation)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nMinVariation = nMinVariation;
}

/* 0x14c084 size 48 */
void ControlScroll_SetKey(ControlObject *pControl, int64_t nKeyPrev, int64_t nKeyNext)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nKeyPrev = nKeyPrev;
    pScroll->nKeyNext = nKeyNext;
    pScroll->bKey = 1;
}

/* 0x14c0b4 size 36 */
void ControlScroll_SetKeyStepVariation(ControlObject *pControl, int64_t nKeyStep)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nKeyStep = nKeyStep;
}

/* 0x14c0d8 size 52 */
void ControlScroll_SetStepVariation(ControlObject *pControl, int64_t nStepSize)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nStepSize = nStepSize;
    pScroll->nTotalSteps = nStepSize != 0 ? pScroll->nContentSize / nStepSize : 0;
    pScroll->nViewSteps = nStepSize != 0 ? pScroll->nViewSize / nStepSize : 0;
    pScroll->nViewIndex = 0;
}

/* 0x14c10c size 204: scrolls just far enough to show row nIndex */
void ControlScroll_SetCurrentViewIndex(ControlObject *pControl, int64_t nIndex)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    if (!Scroll_IsScrollable(pScroll))
        return;
    if (nIndex < pScroll->nViewIndex) {
        if (nIndex < 0)
            nIndex = 0;
    } else {
        if (nIndex < pScroll->nViewIndex + pScroll->nViewSteps)
            return;
        if (nIndex >= pScroll->nTotalSteps)
            nIndex = pScroll->nTotalSteps - 1;
        nIndex = nIndex - pScroll->nViewSteps + 1;
    }
    pScroll->nViewIndex = nIndex;
    pScroll->nPos = -nIndex * pScroll->nStepSize;
    Scroll_ClampPos(pScroll);
    Scroll_MoveTargetVertical(pScroll);
}

/* 0x14c1d8 size 68 */
void ControlScroll_SetBarData(ControlObject *pControl, int64_t nX, int64_t nY, int64_t nLength)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nBarX = nX;
    pScroll->nBarY = nY;
    pScroll->nBarLength = nLength;
    pScroll->bBar = 1;
    pScroll->bKey = 0;
}

/* 0x14c21c size 44 */
void ControlScroll_SetBarDrawType(ControlObject *pControl, int nType, int64_t nArg)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nBarDrawType = (uint8_t)nType;
    pScroll->nBarDrawArg = nArg;
}

/* 0x14c248 size 36 */
void ControlScroll_SetTargetGroup(ControlObject *pControl, ControlObject *pGroup)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->pTargetGroup = pGroup;
}

/* 0x14c26c size 36 */
void ControlScroll_SetTextCtrlID(ControlObject *pControl, int nTextCtrlID)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nTextCtrlID = (int8_t)nTextCtrlID;
}

/* 0x14c290 size 24 */
int ControlScroll_GetTextCtrlID(const ControlObject *pControl)
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    return pScroll->nTextCtrlID;
}

/* 0x14c2a8 size 36: dragging or still rolling */
int ControlScroll_IsRun(const ControlObject *pControl)
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    return pScroll->nState == CONTROLSCROLL_DRAGGING || pScroll->nState == CONTROLSCROLL_INERTIA;
}

/* 0x14c2cc size 24 */
int ControlScroll_GetState(const ControlObject *pControl)
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    return pScroll->nState;
}

/* 0x14c2e4 size 112: back to the start */
void ControlScroll_ResetResultPoint(ControlObject *pControl)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    pScroll->nState = CONTROLSCROLL_IDLE;
    pScroll->bProcessed = 0;
    pScroll->nVelocity = 0;
    pScroll->nPos = pScroll->nMaxPos;
    Scroll_MoveTarget(pScroll);
    pScroll->nViewIndex = 0;
}

/* 0x14c354 size 80: shows the rest of a text that is being typed out */
void ControlScroll_TextCtrlProc(ControlObject *pControl)
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);
    TEXTCTRL2 *pText = &TEXTCTRLSYSTEM2_pPool[pScroll->nTextCtrlID];

    if (!pText->bInstant && !pText->bDone) {
        pText->bInstant = 2;
        pText->bDone = 1;
    }
}

/* 0x14c3a4 size 548 */
void ControlScroll_Process(ControlObject *pControl)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);
    int bRunning = 1;

    switch (pScroll->nState) {
    case CONTROLSCROLL_IDLE:
        return;
    case CONTROLSCROLL_PRESSED:
        if (MATH_Abs((int)pScroll->nDelta) < pScroll->nMinVariation) {
            pScroll->nVelocity = 0;
        } else {
            pScroll->nState = CONTROLSCROLL_DRAGGING;
            pScroll->nVelocity = Scroll_TakeDelta(pScroll);
            pScroll->bProcessed = 1;
        }
        break;
    case CONTROLSCROLL_DRAGGING:
        if (pScroll->nDelta == 0) {
            pScroll->nVelocity = 0;
            bRunning = CS_knlCurrentTime() - pScroll->nLastTime <= CONTROLSCROLL_STILL_MS;
        } else {
            pScroll->nVelocity = Scroll_TakeDelta(pScroll);
        }
        pScroll->bProcessed = 1;
        break;
    case CONTROLSCROLL_INERTIA:
        if (pScroll->nDelta == 0)
            pScroll->nVelocity = pScroll->nVelocity * 9 / 10;
        else
            pScroll->nVelocity = Scroll_TakeDelta(pScroll);
        if (pScroll->nVelocity == 0)
            bRunning = 0;
        break;
    default:
        break;
    }

    pScroll->nPos += pScroll->nVelocity;
    Scroll_ClampPos(pScroll);
    if (!bRunning)
        pScroll->nState = CONTROLSCROLL_IDLE;
    if (pScroll->pTargetGroup != NULL) {
        Scroll_MoveTarget(pScroll);
        if (pScroll->nState >= CONTROLSCROLL_DRAGGING)
            ControlObject_DeleteCursor(pScroll->pTargetGroup);
    }
}

/* 0x14c5c8 size 220 */
void ControlScroll_KeyEvent(ControlObject *pControl, int64_t nKeyCode)
{
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    if (nKeyCode == pScroll->nKeyPrev)
        ControlScroll_Scroll(pControl, 0);
    else if (nKeyCode == pScroll->nKeyNext)
        ControlScroll_Scroll(pControl, 1);
}

/* 0x14c6a4 size 172 */
void ControlScroll_Scroll(ControlObject *pControl, int64_t nDirection)
{
    CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    if (!Scroll_IsScrollable(pScroll))
        return;
    if (nDirection == 0)
        pScroll->nPos += pScroll->nKeyStep;
    else if (nDirection == 1)
        pScroll->nPos -= pScroll->nKeyStep;
    Scroll_ClampPos(pScroll);
    Scroll_MoveTargetVertical(pScroll);
}

/* 0x14c750 size 232 */
void ControlScroll_Draw(ControlObject *pControl)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const CONTROLSCROLL *pScroll = ControlObject_GetData(pControl);

    GRPX_SetClip((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH);
    if (pScroll->fpDraw != NULL)
        pScroll->fpDraw(pControl, pScroll->nPos);
    GRPX_ReSetClip();
    if (pScroll->bBar)
        UI_DrawScrollBar((int)(pScroll->nBarX + rect.nX), pScroll->nBarY + rect.nY,
                         pScroll->nBarLength, MATH_Abs((int)(pScroll->nPos - pScroll->nMaxPos)),
                         pScroll->nContentSize, pScroll->nViewSize, pScroll->nBarDrawType,
                         pScroll->nBarDrawArg);
}
