/* InputLayer_*: the six groups below the control root that every screen hangs
 * its controls into, and their adaption to the display's safe area and size. */
#include "game/sgl/sgl.h"
#include "game/ui/touch.h"

static struct {
    ControlObject *pMap;        /* 0x2e07e0 */
    ControlObject *pItem;       /* 0x2e07e8 */
    ControlObject *pCharacter;  /* 0x2e07f0 */
    ControlObject *pUI;         /* 0x2e07f8 */
    ControlObject *pVirtualKey; /* 0x2e0800 */
    ControlObject *pMenu;       /* 0x2e0808 */
    ControlObject *pRoot;       /* 0x2e0810 */
    uint8_t        bShifted;    /* 0x2e0818: controls are moved for the insets */
} g_sInputLayer;

#define VIRTUALKEY_DEPTH 500

static ControlObject *InputLayer_AddLayer(int64_t nDepth)
{
    ControlObject *pLayer = ControlObject_AddControlObjectBySort(
        g_sInputLayer.pRoot, nDepth, 0, 0, 3, NULL, ControlObject_CompareDepth);

    TouchHandle_UnuseControlEventMove(pLayer);
    return pLayer;
}

/* 0x14d00c size 332 */
ControlObject *InputLayer_Create(void)
{
    if (g_sInputLayer.pRoot == NULL) {
        g_sInputLayer.pRoot = ControlObject_CreateRootControl(-1, 0, 0, NULL);
        g_sInputLayer.pMap = InputLayer_AddLayer(100);
        g_sInputLayer.pItem = InputLayer_AddLayer(200);
        g_sInputLayer.pCharacter = InputLayer_AddLayer(300);
        g_sInputLayer.pUI = InputLayer_AddLayer(400);
        g_sInputLayer.pVirtualKey = InputLayer_AddLayer(VIRTUALKEY_DEPTH);
        g_sInputLayer.pMenu = InputLayer_AddLayer(600);
    }
    return g_sInputLayer.pRoot;
}

/* 0x14d158 size 64 */
void InputLayer_Destroy(void)
{
    if (g_sInputLayer.pRoot != NULL)
        ControlObject_Delete(&g_sInputLayer.pRoot);
    /* PORT: the original keeps the other five dangling */
    g_sInputLayer.pMap = NULL;
    g_sInputLayer.pItem = NULL;
    g_sInputLayer.pCharacter = NULL;
    g_sInputLayer.pUI = NULL;
    g_sInputLayer.pVirtualKey = NULL;
    g_sInputLayer.pMenu = NULL;
}

/* 0x14d198 size 12 */
ControlObject *InputLayer_GetRoot(void)
{
    return g_sInputLayer.pRoot;
}

/* 0x14d1a4 size 12 */
ControlObject *InputLayer_GetMap(void)
{
    return g_sInputLayer.pMap;
}

/* 0x14d1b0 size 12 */
ControlObject *InputLayer_GetItem(void)
{
    return g_sInputLayer.pItem;
}

/* 0x14d1bc size 12 */
ControlObject *InputLayer_GetCharacter(void)
{
    return g_sInputLayer.pCharacter;
}

/* 0x14d1c8 size 12 */
ControlObject *InputLayer_GetUI(void)
{
    return g_sInputLayer.pUI;
}

/* 0x14d1d4 size 12 */
ControlObject *InputLayer_GetVirtualKey(void)
{
    return g_sInputLayer.pVirtualKey;
}

/* 0x14d1e0 size 76: puts pControl in the virtual key layer's place */
ControlObject *InputLayer_SetVirtualKey(ControlObject *pControl)
{
    if (pControl != NULL) {
        g_sInputLayer.pVirtualKey = pControl;
        ControlObject_SetDepth(pControl, VIRTUALKEY_DEPTH);
        ControlObject_MoveChildBySort(pControl, g_sInputLayer.pRoot, ControlObject_CompareDepth);
    }
    return pControl;
}

/* 0x14d22c size 12 */
ControlObject *InputLayer_GetMenu(void)
{
    return g_sInputLayer.pMenu;
}

/* ---- safe insets and screen size ------------------------------------------ */

typedef struct INSETS { /* (invented) */
    int64_t nLeft, nTop, nRight, nBottom;
} INSETS;

/* Which screen edge a control along one axis belongs to: its anchor, or the
 * nearer edge; within 1/8 of the screen of the middle it is centred. */
static int InputLayer_ResolveAnchor(int64_t nAnchor, int64_t nPos, int64_t nSize, int64_t nScreen)
{
    int64_t nGap;

    nAnchor &= 0xff;
    if (nAnchor >= CONTROL_ANCHOR_NEAR && nAnchor <= CONTROL_ANCHOR_FIXED)
        return (int)nAnchor;
    nGap = nScreen - (nPos + nSize);
    if (nPos - nGap <= (nScreen >> 3) && nPos - nGap >= -(nScreen >> 3))
        return CONTROL_ANCHOR_CENTER;
    return nPos < nGap ? CONTROL_ANCHOR_NEAR : CONTROL_ANCHOR_FAR;
}

static int64_t InputLayer_GetInsetShift(int nAnchor, int64_t nNear, int64_t nFar)
{
    if (nAnchor == CONTROL_ANCHOR_NEAR)
        return nNear;
    if (nAnchor == CONTROL_ANCHOR_FAR)
        return -nFar;
    return 0;
}

/* Does the size cover at least 9/10 of the screen? */
static int InputLayer_IsFull(int64_t nSize, int64_t nScreen)
{
    return nSize > 0 && nSize >= nScreen - nScreen / 10;
}

static int InputLayer_IsEmptyRect(const UIRECT *pRect)
{
    return pRect->nX == 0 && pRect->nY == 0 && pRect->nW == 0 && pRect->nH == 0;
}

/* 0x14d318 size 1028: shifts the children of pParent; groups without a
 * rectangle and full-screen ones stay, their children are looked at instead */
static void InputLayer_ShiftChildren(ControlObject *pParent, int64_t nW, int64_t nH,
                                     const INSETS *pInsets)
{
    int nCount;
    int i;

    if (pParent == NULL || nW <= 0 || nH <= 0)
        return;
    nCount = ControlObject_GetCount(pParent);
    for (i = 0; i < nCount; i++) {
        ControlObject *pControl = ControlObject_GetChild(pParent, (unsigned)i);
        UIRECT  rect;
        int64_t nOldX, nOldY, nAnchor;
        int64_t nShiftX = 0, nShiftY = 0;
        int     bFullW, bFullH, bContainer;

        if (pControl == NULL)
            continue;
        rect = ControlObject_GetRelativeRect(pControl);
        nAnchor = ControlObject_GetAnchor(pControl);
        ControlObject_GetInsetShift(pControl, &nOldX, &nOldY);
        bFullW = InputLayer_IsFull(rect.nW, nW);
        bFullH = InputLayer_IsFull(rect.nH, nH);
        bContainer = InputLayer_IsEmptyRect(&rect);

        if (!(bContainer && nOldX == 0 && nOldY == 0)) {
            int64_t x = rect.nX - nOldX;
            int64_t y = rect.nY - nOldY;

            if (!bFullW)
                nShiftX = InputLayer_GetInsetShift(
                    InputLayer_ResolveAnchor(nAnchor, x, rect.nW, nW), pInsets->nLeft,
                    pInsets->nRight);
            if (!bFullH)
                nShiftY = InputLayer_GetInsetShift(
                    InputLayer_ResolveAnchor(nAnchor >> 8, y, rect.nH, nH), pInsets->nTop,
                    pInsets->nBottom);
            if (nShiftX != 0 || nShiftY != 0)
                g_sInputLayer.bShifted = 1;
        }
        if (nShiftX != nOldX || nShiftY != nOldY) {
            ControlObject_SetRect(pControl, rect.nX - nOldX + nShiftX, rect.nY - nOldY + nShiftY,
                                  rect.nW, rect.nH);
            ControlObject_SetInsetShift(pControl, nShiftX, nShiftY);
        }
        if (bContainer || (bFullW && bFullH))
            InputLayer_ShiftChildren(pControl, nW, nH, pInsets);
    }
}

/* 0x14d238 size 224 */
void InputLayer_ApplySafeInsets(void)
{
    INSETS insets;

    insets.nLeft = SGL_GetSafeInsetLogical(0);
    insets.nTop = SGL_GetSafeInsetLogical(1);
    insets.nRight = SGL_GetSafeInsetLogical(2);
    insets.nBottom = SGL_GetSafeInsetLogical(3);
    SGL_LogSafeInsetsApplied((int)insets.nLeft, (int)insets.nTop, (int)insets.nRight,
                             (int)insets.nBottom);
    if (insets.nLeft == 0 && insets.nTop == 0 && insets.nRight == 0 && insets.nBottom == 0 &&
        !g_sInputLayer.bShifted)
        return;
    g_sInputLayer.bShifted = 0;
    InputLayer_ShiftChildren(ControlObject_GetRoot(), SGL_GetScreenWidth(), SGL_GetScreenHeight(),
                             &insets);
}

/* 0x14d750 size 236 */
static void InputLayer_UnshiftChildren(ControlObject *pParent)
{
    int nCount;
    int i;

    if (pParent == NULL)
        return;
    nCount = ControlObject_GetCount(pParent);
    for (i = 0; i < nCount; i++) {
        ControlObject *pControl = ControlObject_GetChild(pParent, (unsigned)i);
        int64_t nX, nY;

        if (pControl == NULL)
            continue;
        ControlObject_GetInsetShift(pControl, &nX, &nY);
        if (nX != 0 || nY != 0) {
            UIRECT rect = ControlObject_GetRelativeRect(pControl);

            ControlObject_SetRect(pControl, rect.nX - nX, rect.nY - nY, rect.nW, rect.nH);
            ControlObject_SetInsetShift(pControl, 0, 0);
        }
        InputLayer_UnshiftChildren(pControl);
    }
}

/* 0x14d71c size 52 */
void InputLayer_ClearSafeInsets(void)
{
    if (g_sInputLayer.bShifted) {
        InputLayer_UnshiftChildren(ControlObject_GetRoot());
        g_sInputLayer.bShifted = 0;
    }
}

static int64_t InputLayer_RelayoutPos(int nAnchor, int64_t nPos, int64_t nGrowth)
{
    if (nAnchor == CONTROL_ANCHOR_CENTER)
        return nPos + nGrowth / 2;
    if (nAnchor == CONTROL_ANCHOR_FAR)
        return nPos + nGrowth;
    return nPos;
}

/* 0x14d8b8 size 1160: moves the children of pParent, whose size changed; one
 * that fills its parent grows with it, and its children move too. The original
 * also walks below the others, without changing anything there. */
static void InputLayer_RelayoutChildren(ControlObject *pParent, int64_t nOldW, int64_t nOldH,
                                        int64_t nNewW, int64_t nNewH)
{
    int nCount;
    int i;

    if (pParent == NULL || nOldW <= 0 || nOldH <= 0)
        return;
    nCount = ControlObject_GetCount(pParent);
    for (i = 0; i < nCount; i++) {
        ControlObject *pControl = ControlObject_GetChild(pParent, (unsigned)i);
        UIRECT  rect, moved;
        int64_t nAnchorH, nAnchorV;
        int     bFullW, bFullH;

        if (pControl == NULL)
            continue;
        rect = ControlObject_GetRelativeRect(pControl);
        nAnchorH = ControlObject_GetAnchor(pControl) & 0xff;
        nAnchorV = ControlObject_GetAnchor(pControl) >> 8 & 0xff;
        bFullW = InputLayer_IsFull(rect.nW, nOldW);
        bFullH = InputLayer_IsFull(rect.nH, nOldH);

        moved = rect;
        if (bFullW)
            moved.nW = nNewW;
        if (!bFullW || nAnchorH != CONTROL_ANCHOR_AUTO)
            moved.nX = InputLayer_RelayoutPos(
                InputLayer_ResolveAnchor(nAnchorH, rect.nX, rect.nW, nOldW), rect.nX,
                nNewW - nOldW);
        if (bFullH)
            moved.nH = nNewH;
        if (!bFullH || nAnchorV != CONTROL_ANCHOR_AUTO)
            moved.nY = InputLayer_RelayoutPos(
                InputLayer_ResolveAnchor(nAnchorV, rect.nY, rect.nH, nOldH), rect.nY,
                nNewH - nOldH);
        ControlObject_SetRect(pControl, moved.nX, moved.nY, moved.nW, moved.nH);

        if (InputLayer_IsEmptyRect(&rect))
            InputLayer_RelayoutChildren(pControl, nOldW, nOldH, nNewW, nNewH);
        else if (bFullW && bFullH)
            InputLayer_RelayoutChildren(pControl, nOldW, nOldH, moved.nW, moved.nH);
    }
}

/* 0x14d83c size 124 */
void InputLayer_RelayoutForScreenSize(int64_t nOldW, int64_t nOldH, int64_t nNewW, int64_t nNewH)
{
    if (nOldW < 1 || nOldH < 1 || nNewW < 1 || nNewH < 1 || (nOldW == nNewW && nOldH == nNewH))
        return;
    InputLayer_RelayoutChildren(ControlObject_GetRoot(), nOldW, nOldH, nNewW, nNewH);
}
