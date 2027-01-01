/* evtlist.c - see evtlist.h. UINpc_* and UIChoice_* name the functions this was
 * twice. */
#include "game/event/evtlist.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/ui/touch.h"

#define IMAGE_ICONS 0x11
#define IMAGE_FRAME 0x13
enum { /* locs of IMAGE_FRAME (names invented) */
    LOC_TEXT_LINE = 2,
    LOC_LIST_LINE = 3
};

#define LIST_X        10
#define LIST_BOTTOM   0x19 /* from the bottom of the window */
#define LIST_STEP     0x32
#define BUTTON_BORDER 0x24
#define BUTTON_TEXT_BORDER 0x30
#define SCROLL_MARGIN 0x1e

/* PORT: a line of LOC_TEXT_LINE (bStrong) or LOC_LIST_LINE of any width */
static void evtlist_DrawLongLine(int x, int y, int w, int bStrong)
{
    if (bStrong) {
        GRPX_FillRectRGBAlpha(x, y - 1, w, 3, 0xa8, 0x86, 0x6c, 100);
        GRPX_FillRectRGBAlpha(x, y - 1, w, 1, 0xe2, 0xcb, 0x9e, 100);
    } else {
        GRPX_FillRectRGBAlpha(x, y, w, 1, 0xa8, 0x86, 0x6c, 60);
    }
}

/* ---- the window --------------------------------------------------------------------- */

ControlObject *EVTWINDOW_Create(ControlObject *pParent, int64_t nY)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pParent);
    ControlObject *pWindow =
        UI_CreateGroupBaseControl(pParent, (rect.nW - EVTWINDOW_WIDTH) / 2 - CalcResolutionWidth(),
                                  (rect.nH - EVTWINDOW_HEIGHT) / 2 - CalcResolutionHeight() + nY,
                                  EVTWINDOW_WIDTH, EVTWINDOW_HEIGHT);

    ControlObject_SetAnchor(pWindow, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    return pWindow;
}

void EVTWINDOW_Resize(ControlObject *pWindow, int64_t nY, int64_t nWidth, int64_t nHeight)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(ControlObject_GetParent(pWindow));

    ControlObject_SetRect(pWindow, (rect.nW - nWidth) / 2 - CalcResolutionWidth(),
                          (rect.nH - nHeight) / 2 - CalcResolutionHeight() + nY, nWidth, nHeight);
}

void EVTWINDOW_DrawLine(const ControlObject *pWindow, int y)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pWindow);

    if (rect.nW > EVTWINDOW_WIDTH) { /* PORT: the picture is as wide as the usual window */
        evtlist_DrawLongLine((int)rect.nX + 4, (int)rect.nY + y, (int)rect.nW - 8, 1);
        return;
    }
    MENU_DrawLoc(IMAGE_FRAME, LOC_TEXT_LINE, (int)(rect.nX + rect.nW / 2), (int)rect.nY + y, GRPX_ALIGN_CENTER, 1);
}

void EVTWINDOW_DrawBackground(void)
{
    if (!UI_GetRefreshLCDFlag()) {
        GRP_SetScreenSizeFull(); /* PORT */
        GRP_RestoreLCD();
        return;
    }
    STATE_fpResume();
    GRP_SetScreenSizeFull(); /* PORT */
    GRP_AddAlpha(0x41);
    GRP_nColor = 0;
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
    GRP_SaveLCD();
    UI_SetRefreshLCDFlag(0);
}

/* ---- the list --------------------------------------------------------------------------- */

void EVTLIST_Create(EVTLIST *pList, ControlObject *pWindow, CONTROL_SCROLLDRAWPROC fpDraw)
{
    memset(pList, 0, sizeof *pList);
    pList->pScroll = ControlScroll_Create(pWindow, CONTROLSCROLL_VERTICAL, fpDraw);
    pList->nWidth = ControlObject_GetAbsoluteRect(pWindow).nW - 2 * LIST_X;
    pList->pGroup = UI_CreateGroupBaseControl(pList->pScroll, 0, 0, pList->nWidth, 0);
}

void EVTLIST_AddButtons(EVTLIST *pList, const char *const *pszText, int nCount, CONTROL_EXECUTEPROC fpExecute,
                        CONTROL_DRAWPROC fpDraw, UI_BUTTON_NODEPROC fpSelect, UI_BUTTON_NODEPROC fpDeselect)
{
    int64_t y = 0;

    pList->graph.fpOnSelect = fpSelect;
    pList->graph.fpOnDeselect = fpDeselect;
    if (nCount <= 0)
        return;
    pList->pText = MEM_Malloc((size_t)nCount * sizeof(X_TEXTCTRL));
    if (pList->pText == NULL)
        return; /* PORT: the original does not ask */
    for (int i = 0; i < nCount; i++) {
        ControlObject *pButton = ControlButton_Create(pList->pGroup, fpExecute);
        int64_t nHeight;

        X_TEXTCTRL_InitTextControl(&pList->pText[i]);
        X_TEXTCTRL_SetTextControl(&pList->pText[i], pszText[i], (int)pList->nWidth - BUTTON_TEXT_BORDER, 0, 1,
                                  EVTWINDOW_COLOR);
        nHeight = pList->pText[i].nHeight + BUTTON_BORDER;
        ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(pButton, 0, y, pList->nWidth, nHeight);
        ControlButton_SetDrawType(pButton, 5);
        ControlButton_SetDrawProc(pButton, fpDraw);
        ControlButton_SetScrollControl(pButton, pList->pScroll);
        pList->apButton[i] = pButton;
        pList->aNode[i].pControl = pButton;
        y += nHeight;
    }
    pList->nCount = nCount;
    pList->nHeight = y;
}

int64_t EVTLIST_GetWindowHeight(const EVTLIST *pList, int64_t nY)
{
    return nY + pList->nHeight + LIST_BOTTOM;
}

void EVTLIST_Place(EVTLIST *pList, int64_t nY)
{
    const int64_t nBottom = ControlObject_GetAbsoluteRect(ControlObject_GetParent(pList->pScroll)).nH - LIST_BOTTOM;
    const UIRECT rect = ControlObject_GetRelativeRect(pList->pGroup);

    ControlObject_SetRect(pList->pScroll, LIST_X, nY, pList->nWidth, nBottom - nY);
    ControlScroll_SetOption(pList->pScroll, pList->nHeight, LIST_STEP);
    ControlScroll_SetTargetGroup(pList->pScroll, pList->pGroup);
    ControlObject_SetRect(pList->pGroup, rect.nX, rect.nY, rect.nW, pList->nHeight);
}

/* UINpc_InitGraph, UIChoice_InitGraph (0x153d1c size 260): up and down, round */
void EVTLIST_InitGraph(EVTLIST *pList)
{
    const int nLast = pList->nCount > 0 ? pList->nCount - 1 : 0;

    pList->graph.pCurrent = &pList->aNode[0];
    for (int i = 0; i < nLast; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&pList->aNode[i], &pList->aNode[i + 1]);
    UI_BUTTON_NODE_LinkNodeUpDown(&pList->aNode[nLast], &pList->aNode[0]);
    pList->graph.fpOnSelect(pList->graph.pCurrent);
}

void EVTLIST_DestroyText(EVTLIST *pList)
{
    if (pList->pText == NULL)
        return;
    for (int i = 0; i < pList->nCount; i++)
        X_TEXTCTRL_DestroyTextControl(&pList->pText[i]);
    MEM_Free(pList->pText);
    pList->pText = NULL;
}

/* UINpc_Terminate, UIChoice_Terminate */
void EVTLIST_ForgetGraph(EVTLIST *pList)
{
    memset(&pList->graph, 0, sizeof pList->graph);
    memset(pList->aNode, 0, sizeof pList->aNode);
}

/* ---- drawing ------------------------------------------------------------------------------- */

/* UINpc_ListScrollDraw, UIChoice_ListScrollDraw */
void EVTLIST_DrawButtons(const EVTLIST *pList)
{
    for (int i = 0; i < ControlObject_GetCount(pList->pGroup); i++)
        ControlButton_Draw(pList->apButton[i]);
}

/* UINpc_ButtonListDraw, UIChoice_ButtonListDraw. nIcon: loc of IMAGE_ICONS */
void EVTLIST_DrawButton(EVTLIST *pList, const ControlObject *pButton, int nIcon)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int64_t nIndex = UI_GetChildIndex(pButton, pList->pGroup);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;

    if (nIndex < 0 || pList->pText == NULL || pList->pText[nIndex].nHeight <= 0)
        return;
    if (w > EVTWINDOW_WIDTH) { /* PORT */
        evtlist_DrawLongLine(x, y + h - 1, w, 0);
    } else {
        if (nIndex == 0)
            MENU_DrawLoc(IMAGE_FRAME, LOC_LIST_LINE, x, y - 5, GRPX_ALIGN_LEFT, 1);
        MENU_DrawLoc(IMAGE_FRAME, LOC_LIST_LINE, x, y + h - 5, GRPX_ALIGN_LEFT, 1);
    }
    if (MENU_IsPressed(pButton))
        GRPX_FillRectRGBAlpha(x, y + 2, w, h - 3, 0xff, 0x82, 0x3b, 0x1e);
    else
        GRPX_FillRectRGBAlpha(x, y + 2, w, h - 3, 0x59, 0x55, 0x4f, 0x14);
    X_TEXTCTRL_DrawTextControl(&pList->pText[nIndex], x + 0x30, y + 0x12);
    MENU_DrawLoc(IMAGE_ICONS, nIcon, x + 0x16, y + h / 2, GRPX_ALIGN_CENTER, 1);
}

/* The button chosen with the keys is brighter (inlined in *_Draw) */
void EVTLIST_DrawCursor(const EVTLIST *pList)
{
    UIRECT rect;

    if (KEY_usingInputCategory != 0 || pList->graph.pCurrent == NULL || pList->graph.pCurrent->pControl == NULL ||
        ControlObject_GetCursor(pList->pGroup) == NULL)
        return;
    rect = ControlObject_GetAbsoluteRect(pList->graph.pCurrent->pControl);
    GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY + 2, (int)rect.nW, (int)rect.nH - 3, 0xff, 0x82, 0x3b, 0xf);
}

/* ---- keys ------------------------------------------------------------------------------------- */

/* UINpc_PressButtonEvent, UIChoice_PressButtonEvent */
void EVTLIST_PressKey(EVTLIST *pList)
{
    if (!KEY_bPressed)
        return;
    pList->bPressed = 1;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&pList->graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&pList->graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&pList->graph);
}

/* UINpc_ReleaseButtonEvent, UIChoice_ReleaseButtonEvent */
void EVTLIST_ReleaseKey(EVTLIST *pList)
{
    if (pList->bPressed && KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&pList->graph);
}

/* The parent whose cursor the node can take, or NULL */
static ControlObject *evtlist_GetActiveParent(const UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode == NULL || pNode->pControl == NULL)
        return NULL;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || !ControlObject_GetFocusType(pNode->pControl) ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return NULL;
    return pParent;
}

/* UINpc_OnEnterNode, UIChoice_OnEnterNode */
void EVTLIST_Select(EVTLIST *pList, UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent = evtlist_GetActiveParent(pNode);

    if (pParent == NULL)
        return;
    TouchHandle_SetCursor(pParent, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    EVTLIST_AdjustScroll(ControlObject_GetData(pList->pScroll), pList->pScroll, pNode->pControl);
}

/* UINpc_OnExitNode, UIChoice_OnExitNode */
void EVTLIST_Deselect(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent = evtlist_GetActiveParent(pNode);

    if (pParent != NULL)
        TouchHandle_SetCursor(pParent, NULL);
}

/* UINpc_SetScrollPosition, UIChoice_SetScrollPosition */
void EVTLIST_SetScroll(CONTROLSCROLL *pScroll, int64_t nPos)
{
    if (pScroll == NULL || pScroll->nViewSize >= pScroll->nContentSize)
        return;
    if (nPos < pScroll->nViewSize - pScroll->nContentSize)
        nPos = pScroll->nViewSize - pScroll->nContentSize;
    if (nPos > pScroll->nMaxPos)
        nPos = pScroll->nMaxPos;
    pScroll->nState = CONTROLSCROLL_IDLE;
    pScroll->nVelocity = 0;
    pScroll->nPos = nPos;
    if (pScroll->pTargetGroup != NULL)
        ControlObject_SetPoint(pScroll->pTargetGroup, ControlObject_GetRelativePoint(pScroll->pTargetGroup).nX, nPos);
}

/* UINpc_AdjustScrollPosition, UIChoice_AdjustScrollPosition: brings the control
 * into view */
void EVTLIST_AdjustScroll(CONTROLSCROLL *pScroll, const ControlObject *pScrollControl,
                          const ControlObject *pControl)
{
    UIRECT rect, view;

    if (pScroll == NULL || pScroll->nViewSize >= pScroll->nContentSize)
        return;
    rect = ControlObject_GetAbsoluteRect(pControl);
    view = ControlObject_GetAbsoluteRect(pScrollControl);
    if (rect.nY < view.nY)
        EVTLIST_SetScroll(pScroll, pScroll->nPos + view.nY - rect.nY + SCROLL_MARGIN);
    else if (rect.nY + rect.nH > view.nY + view.nH)
        EVTLIST_SetScroll(pScroll, pScroll->nPos + view.nY + view.nH - rect.nY - rect.nH - SCROLL_MARGIN);
}
