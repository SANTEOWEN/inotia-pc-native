/* control_object.c - ControlObject_*: the control tree (see control.h).
 *
 * The original inlined ControlObject_CreateInstance wherever the tree root is
 * needed; here those places call ControlObject_GetInstance. */
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/control.h"
#include "game/ui/touch.h"

#define CONTROL_ID_LIMIT 0x100000

CONTROL_COMPARE ControlObject_fpDefaultCompare;

static ControlObject s_root;            /* 0x2deb78 parent of nothing: its child list holds the
                                         * controls of CreateRootControl */
static uint8_t       s_bCreated;        /* 0x2dec88 */
static uint8_t       s_bNoAutoID;       /* 0x2dec89 */
static uint32_t      s_nNextID;         /* 0x2dec8c */
static int           s_nCreated;        /* 0x2dec90 statistics, never read */
static int           s_nDeleted;        /* 0x2dec94 */

/* 0x0013d5a4 size 76 */
void LinkedList_Delete(void *pControl)
{
    ControlObject *p = pControl;

    ControlObject_Delete(&p);
}

/* 0x0013d5f0 size 212
 * A control still linked in its parent comes through here twice: unlinking it
 * runs LinkedList_Delete, which deletes the control, and then this call goes
 * on. PORT: the original touches the freed block and frees it again, which its
 * pool tolerates; here the link is taken out first, with the same effects. */
void ControlObject_Delete(ControlObject **ppControl)
{
    ControlObject *pControl;
    ControlObject *pParent;
    CONTROL_DELETEPROC fpDelete;

    if (ppControl == NULL || *ppControl == NULL)
        return;
    pControl = *ppControl;
    TouchHandle_OnControlDeleted(pControl);
    fpDelete = pControl->fpDeleteProc;
    if (fpDelete != NULL) {
        pControl->fpDeleteProc = NULL;
        fpDelete(pControl);
    }
    if (pControl->nChildCount != 0)
        LINKEDLIST_clear(&pControl->childList);
    LINKEDLIST_removeLink(&pControl->sibling);
    pParent = pControl->pParent;
    if (pParent != NULL)
        pParent->nChildCount = (uint32_t)LINKEDLIST_size(&pParent->childList);
    /* callers may still look at a control that its own handler deleted: it
     * reads as inactive then */
    memset(pControl, 0, sizeof(*pControl));
    pControl->nID = -1;
    if (pControl != &s_root)
        MEM_Free(pControl);
    *ppControl = NULL;
    s_nDeleted++;
}

/* 0x0013d6c4 size 252 */
void ControlObject_CreateInstance(void)
{
    memset(&s_root, 0, sizeof(s_root));
    LINKEDLIST_reset(&s_root.childList, NULL, LinkedList_Delete);
    ControlObject_CreateControlInfo(&s_root, 1, 0, 0, NULL);
    s_root.nDepth = -1;
    s_bCreated = 1;
}

/* 0x0013d7c0 size 156 */
void ControlObject_CreateControlInfo(ControlObject *pControl, int nType, int64_t x, int64_t y,
                                     CONTROL_EVENTPROC fpEventProc)
{
    if (pControl == NULL)
        return;
    s_nCreated++;
    if (!s_bNoAutoID)
        s_nNextID++;
    if (s_nNextID >= CONTROL_ID_LIMIT)
        s_nNextID = 0;
    pControl->nID = s_nNextID;
    pControl->nType = nType;
    pControl->nActive = CONTROL_ACTIVE_ON;
    pControl->nShow = CONTROL_SHOW_ON;
    pControl->rect.nX = x;
    pControl->rect.nY = y;
    pControl->rect.nW = 0;
    pControl->rect.nH = 0;
    pControl->nFocusType = 1;
    pControl->nEventMask = CONTROL_EVENT_ALL;
    pControl->nUserType = CONTROL_USERTYPE_NONE;
    pControl->nAnchor = 0;
    pControl->nInsetShiftX = 0;
    pControl->nInsetShiftY = 0;
    pControl->nValue = 0;
    pControl->pData = NULL;
    pControl->nCursorType = CONTROL_CURSOR_LOOP;
    pControl->fpEventProc = fpEventProc != NULL ? fpEventProc : ControlObject_DefaultPressKey;
    pControl->fpControlProc = NULL;
    pControl->pParent = NULL;
}

/* 0x0013d85c size 28 */
int64_t ControlObject_SetDepth(ControlObject *pControl, int64_t nDepth)
{
    int64_t nOld;

    if (pControl == NULL)
        return -1;
    nOld = pControl->nDepth;
    pControl->nDepth = nDepth;
    return nOld;
}

/* 0x0013d878 size 268 */
LINKEDLIST *ControlObject_GetInstance(void)
{
    if (!s_bCreated)
        ControlObject_CreateInstance();
    return &s_root.childList;
}

/* 0x0013d984 size 12 */
ControlObject *ControlObject_GetRoot(void)
{
    return &s_root;
}

/* 0x0013d990 size 12 */
void ControlObject_SetAutoAllocID(void)
{
    s_bNoAutoID = 0;
}

/* 0x0013d99c size 16 */
void ControlObject_ResetAutoAllocID(void)
{
    s_bNoAutoID = 1;
}

/* 0x0013d9ac size 8 */
int64_t ControlObject_DefaultPressKey(ControlObject *pControl, int64_t nInput, const void *pParam,
                                      void *pParam2)
{
    (void)pControl;
    (void)nInput;
    (void)pParam;
    (void)pParam2;
    return CONTROL_NOT_HANDLED;
}

/* 0x0013d9b4 size 184 */
int64_t ControlObject_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2)
{
    if (pControl == NULL || pControl->nActive != CONTROL_ACTIVE_ON)
        return CONTROL_NOT_HANDLED;
    if (pControl->nChildCount != 0) {
        LINKEDLISTITEM *pItem;

        for (pItem = pControl->childList.pHead; pItem != NULL; pItem = pItem->pNext) {
            int64_t nResult = ControlObject_EventProc(pItem->pData, nInput, pParam, pParam2);

            if (nResult == CONTROL_HANDLED || nResult == CONTROL_HANDLED_PASS)
                return nResult;
        }
    }
    return pControl->fpEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x0013da6c size 8 */
int ControlObject_GetActive(const ControlObject *pControl)
{
    return pControl->nActive;
}

/* 0x0013da74 size 20 */
int ControlObject_IsParent(const ControlObject *pControl)
{
    return pControl != NULL && pControl->nChildCount != 0;
}

/* 0x0013da88 size 340 */
void ControlObject_DefaultEventProc(int64_t nInput, const void *pParam, void *pParam2)
{
    LINKEDLISTITEM *pItem = LINKEDLIST_getHead(ControlObject_GetInstance());

    if (pItem != NULL)
        ControlObject_EventProc(LINKEDLISTITEM_getData(pItem), nInput, pParam, pParam2);
}

/* 0x0013dbdc size 360 */
int64_t ControlObject_NavigateEventProc(int64_t nInput, const void *pParam, void *pParam2)
{
    LINKEDLISTITEM *pItem = LINKEDLIST_getHead(ControlObject_GetInstance());
    int64_t nResult = CONTROL_NOT_HANDLED;

    while (pItem != NULL && nResult == CONTROL_NOT_HANDLED) {
        nResult = ControlObject_EventProc(LINKEDLISTITEM_getData(pItem), nInput, pParam, pParam2);
        pItem = LINKEDLISTITEM_getNext(pItem);
    }
    return nResult;
}

/* 0x0013dd44 size 8 */
int ControlObject_GetType(const ControlObject *pControl)
{
    return pControl->nType;
}

/* 0x0013dd4c size 16 */
int ControlObject_SetType(ControlObject *pControl, int nType)
{
    pControl->nType = nType;
    return nType;
}

/* 0x0013dd5c size 8 */
int64_t ControlObject_GetUserType(const ControlObject *pControl)
{
    return pControl->nUserType;
}

/* 0x0013dd64 size 16 */
int64_t ControlObject_SetUserType(ControlObject *pControl, int64_t nType)
{
    pControl->nUserType = nType;
    return nType;
}

/* 0x0013dd74 size 8 */
int64_t ControlObject_GetAnchor(const ControlObject *pControl)
{
    return pControl->nAnchor;
}

/* 0x0013dd7c size 28 */
int64_t ControlObject_SetAnchor(ControlObject *pControl, int64_t nAnchor)
{
    if (pControl == NULL)
        return 0;
    pControl->nAnchor = nAnchor;
    return nAnchor;
}

/* 0x0013dd98 size 36 */
void ControlObject_GetInsetShift(const ControlObject *pControl, int64_t *pnX, int64_t *pnY)
{
    *pnX = pControl != NULL ? pControl->nInsetShiftX : 0;
    *pnY = pControl != NULL ? pControl->nInsetShiftY : 0;
}

/* 0x0013ddbc size 12 */
void ControlObject_SetInsetShift(ControlObject *pControl, int64_t nX, int64_t nY)
{
    if (pControl == NULL)
        return;
    pControl->nInsetShiftX = nX;
    pControl->nInsetShiftY = nY;
}

/* 0x0013ddc8 size 40 */
int ControlObject_SetActive(ControlObject *pControl, int bActive)
{
    int nOld;

    if (pControl == NULL)
        return CONTROL_ACTIVE_OFF;
    nOld = pControl->nActive;
    pControl->nActive = bActive ? CONTROL_ACTIVE_ON : CONTROL_ACTIVE_OFF;
    return nOld;
}

/* 0x0013ddf0 size 8 */
int ControlObject_GetShow(const ControlObject *pControl)
{
    return pControl->nShow;
}

/* 0x0013ddf8 size 40 */
int ControlObject_SetShow(ControlObject *pControl, int bShow)
{
    int nOld;

    if (pControl == NULL)
        return CONTROL_SHOW_OFF;
    nOld = pControl->nShow;
    pControl->nShow = bShow ? CONTROL_SHOW_ON : CONTROL_SHOW_OFF;
    return nOld;
}

/* 0x0013de20 size 8 */
int64_t ControlObject_GetValue(const ControlObject *pControl)
{
    return pControl->nValue;
}

/* 0x0013de28 size 20 */
int64_t ControlObject_SetValue(ControlObject *pControl, int64_t nValue)
{
    int64_t nOld;

    if (pControl == NULL)
        return 0;
    nOld = pControl->nValue;
    pControl->nValue = nValue;
    return nOld;
}

/* 0x0013de3c size 24 */
int ControlObject_SetControlEventType(ControlObject *pControl, int nMask)
{
    int nOld;

    if (pControl == NULL)
        return 0;
    nOld = pControl->nEventMask;
    pControl->nEventMask = nMask;
    return nOld;
}

/* 0x0013de54 size 8 */
int ControlObject_GetControlEventType(const ControlObject *pControl)
{
    return pControl->nEventMask;
}

/* 0x0013de5c size 24 */
int ControlObject_SetControlEventCallType(ControlObject *pControl, int nCallType)
{
    int nOld;

    if (pControl == NULL)
        return 0;
    nOld = pControl->nCallType;
    pControl->nCallType = nCallType;
    return nOld;
}

/* 0x0013de74 size 8 */
int ControlObject_GetControlEventCallType(const ControlObject *pControl)
{
    return pControl->nCallType;
}

/* 0x0013de7c size 8 */
int ControlObject_GetCursorType(const ControlObject *pControl)
{
    return pControl->nCursorType;
}

/* 0x0013de84 size 28 */
int ControlObject_SetCursorType(ControlObject *pControl, int nCursorType)
{
    int nOld;

    if (pControl == NULL)
        return CONTROL_CURSOR_STOP;
    nOld = pControl->nCursorType;
    pControl->nCursorType = nCursorType;
    return nOld;
}

/* ---- geometry ------------------------------------------------------------- */

/* 0x0013dea0 size 28 */
UIPOINT ControlObject_GetRelativePoint(const ControlObject *pControl)
{
    UIPOINT pt = {0, 0};

    if (pControl != NULL) {
        pt.nX = pControl->rect.nX;
        pt.nY = pControl->rect.nY;
    }
    return pt;
}

/* 0x0013debc size 32 */
UIRECT ControlObject_GetRelativeRect(const ControlObject *pControl)
{
    static const UIRECT rcNone;

    return pControl != NULL ? pControl->rect : rcNone;
}

/* 0x0013dedc size 72 */
UIPOINT ControlObject_GetAbsolutePoint(const ControlObject *pControl)
{
    UIPOINT pt = {0, 0};

    for (; pControl != NULL; pControl = pControl->pParent) {
        pt.nX += pControl->rect.nX;
        pt.nY += pControl->rect.nY;
    }
    return pt;
}

/* 0x0013df24 size 12 */
ControlObject *ControlObject_GetParent(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->pParent : NULL;
}

/* 0x0013df30 size 44: the control's absolute position plus (x, y) */
UIPOINT ControlObject_GetRelativePointFromXY(const ControlObject *pControl, int64_t x, int64_t y)
{
    UIPOINT pt = ControlObject_GetAbsolutePoint(pControl);

    pt.nX += x;
    pt.nY += y;
    return pt;
}

/* 0x0013df5c size 124 */
UIRECT ControlObject_GetAbsoluteRect(const ControlObject *pControl)
{
    UIPOINT pt = ControlObject_GetAbsolutePoint(pControl);
    UIRECT rc = ControlObject_GetRelativeRect(pControl);

    rc.nX = pt.nX;
    rc.nY = pt.nY;
    return rc;
}

/* 0x0013dfd8 size 36 */
UIPOINT ControlObject_SetPoint(ControlObject *pControl, int64_t x, int64_t y)
{
    UIPOINT ptOld = ControlObject_GetRelativePoint(pControl);

    if (pControl != NULL) {
        pControl->rect.nX = x;
        pControl->rect.nY = y;
    }
    return ptOld;
}

/* 0x0013dffc size 40 */
UIRECT ControlObject_SetRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w, int64_t h)
{
    UIRECT rcOld = ControlObject_GetRelativeRect(pControl);

    if (pControl != NULL) {
        pControl->rect.nX = x;
        pControl->rect.nY = y;
        pControl->rect.nW = w;
        pControl->rect.nH = h;
    }
    return rcOld;
}

/* 0x0013e024 size 96: moves the control to the absolute position (x, y) */
UIPOINT ControlObject_SetRelativePoint(ControlObject *pControl, int64_t x, int64_t y)
{
    UIPOINT ptAbs = ControlObject_GetAbsolutePoint(pControl);
    UIPOINT ptOld = ControlObject_GetRelativePoint(pControl);

    return ControlObject_SetPoint(pControl, x - ptAbs.nX + ptOld.nX, y - ptAbs.nY + ptOld.nY);
}

/* 0x0013e084 size 124 */
UIRECT ControlObject_SetRelativeRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w,
                                     int64_t h)
{
    UIPOINT ptAbs = ControlObject_GetAbsolutePoint(pControl);
    UIPOINT ptOld = ControlObject_GetRelativePoint(pControl);

    return ControlObject_SetRect(pControl, x - ptAbs.nX + ptOld.nX, y - ptAbs.nY + ptOld.nY, w, h);
}

/* Shared by the two functions below (inlined twice in the original): offsets
 * (x, y) by an edge of the base control. The vertical ABSOLUTE case subtracts
 * the base's y from x; that is a bug of the original, kept here. */
static UIPOINT AlignPoint(const ControlObject *pBase, int64_t x, int64_t y, int nAlignH,
                          int nAlignV)
{
    UIPOINT ptBase = ControlObject_GetAbsolutePoint(pBase);
    UIRECT rcBase = ControlObject_GetRelativeRect(pBase);
    UIPOINT pt;

    if (nAlignH == CONTROL_ALIGN_CENTER)
        x += rcBase.nW >> 1;
    else if (nAlignH == CONTROL_ALIGN_ABSOLUTE)
        x -= ptBase.nX;
    else if (nAlignH == CONTROL_ALIGN_RIGHT)
        x += rcBase.nW;
    if (nAlignV == CONTROL_ALIGN_ABSOLUTE)
        x -= ptBase.nY;
    else if (nAlignV == CONTROL_ALIGN_BOTTOM)
        y += rcBase.nH;
    else if (nAlignV == CONTROL_ALIGN_CENTER)
        y += rcBase.nH >> 1;
    pt.nX = x;
    pt.nY = y;
    return pt;
}

/* 0x0013e100 size 220 */
UIPOINT ControlObject_SetPointAsAlign(ControlObject *pControl, const ControlObject *pBase,
                                      int64_t x, int64_t y, int nAlignH, int nAlignV)
{
    UIPOINT pt = AlignPoint(pBase, x, y, nAlignH, nAlignV);

    return ControlObject_SetPoint(pControl, pt.nX, pt.nY);
}

/* 0x0013e1dc size 344 */
UIRECT ControlObject_SetRectAsAlign(ControlObject *pControl, const ControlObject *pBase, int64_t x,
                                    int64_t y, int64_t w, int64_t h, int nAlignH, int nAlignV)
{
    UIPOINT pt = AlignPoint(pBase, x, y, nAlignH, nAlignV);

    return ControlObject_SetRect(pControl, pt.nX, pt.nY, w, h);
}

/* ---- data and callbacks --------------------------------------------------- */

/* 0x0013e334 size 12 */
void *ControlObject_GetData(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->pData : NULL;
}

/* 0x0013e340 size 28 */
void *ControlObject_SetData(ControlObject *pControl, void *pData)
{
    if (pControl == NULL)
        return NULL;
    pControl->pData = pData;
    return pData;
}

/* 0x0013e35c size 12 */
CONTROL_EVENTPROC ControlObject_GetProc(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->fpEventProc : NULL;
}

/* 0x0013e368 size 44 */
CONTROL_EVENTPROC ControlObject_SetProc(ControlObject *pControl, CONTROL_EVENTPROC fpProc)
{
    CONTROL_EVENTPROC fpOld;

    if (pControl == NULL)
        return NULL;
    fpOld = pControl->fpEventProc;
    pControl->fpEventProc = fpProc != NULL ? fpProc : ControlObject_DefaultPressKey;
    return fpOld;
}

/* 0x0013e394 size 12 */
CONTROL_CONTROLPROC ControlObject_GetControlProc(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->fpControlProc : NULL;
}

/* 0x0013e3a0 size 20 */
CONTROL_CONTROLPROC ControlObject_SetControlProc(ControlObject *pControl,
                                                 CONTROL_CONTROLPROC fpProc)
{
    CONTROL_CONTROLPROC fpOld;

    if (pControl == NULL)
        return NULL;
    fpOld = pControl->fpControlProc;
    pControl->fpControlProc = fpProc;
    return fpOld;
}

/* 0x0013e3b4 size 16 */
LINKEDLISTITEM *ControlObject_GetSibling(ControlObject *pControl)
{
    return pControl != NULL ? &pControl->sibling : NULL;
}

/* 0x0013e3c4 size 16 */
LINKEDLIST *ControlObject_GetChildList(ControlObject *pControl)
{
    return pControl != NULL ? &pControl->childList : NULL;
}

/* 0x0013e3d4 size 40 */
ControlObject *ControlObject_GetHead(const ControlObject *pControl)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL)
        return NULL;
    pItem = LINKEDLIST_getHead(&pControl->childList);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013e3fc size 40 */
ControlObject *ControlObject_GetTail(const ControlObject *pControl)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL)
        return NULL;
    pItem = LINKEDLIST_getTail(&pControl->childList);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013e424 size 40 */
ControlObject *ControlObject_GetNext(const ControlObject *pControl)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL)
        return NULL;
    pItem = LINKEDLISTITEM_getNext(&pControl->sibling);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013e44c size 40 */
ControlObject *ControlObject_GetPrev(const ControlObject *pControl)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL)
        return NULL;
    pItem = LINKEDLISTITEM_getPrev(&pControl->sibling);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013e474 size 20 */
int64_t ControlObject_GetID(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->nID : -1;
}

/* 0x0013e488 size 28 */
int64_t ControlObject_SetID(ControlObject *pControl, unsigned nID)
{
    if (pControl == NULL)
        return -1;
    pControl->nID = nID;
    return nID;
}

/* 0x0013e4a4 size 20 */
int ControlObject_SetFocusType(ControlObject *pControl, int nFocusType)
{
    int nOld;

    if (pControl == NULL)
        return 0;
    nOld = pControl->nFocusType;
    pControl->nFocusType = nFocusType;
    return nOld;
}

/* 0x0013e4b8 size 12 */
int ControlObject_GetFocusType(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->nFocusType : 0;
}

/* 0x0013e4c4 size 12 */
void ControlObject_SetDeleteProc(ControlObject *pControl, CONTROL_DELETEPROC fpProc)
{
    if (pControl != NULL)
        pControl->fpDeleteProc = fpProc;
}

/* 0x0013e4d0 size 20 */
int ControlObject_IsShow(const ControlObject *pControl)
{
    return pControl != NULL && pControl->nShow == CONTROL_SHOW_ON;
}

/* 0x0013e4e4 size 20 */
int ControlObject_IsEnable(const ControlObject *pControl)
{
    return pControl != NULL && pControl->nActive == CONTROL_ACTIVE_ON;
}

/* 0x0013e4f8 size 48 */
int ControlObject_IsAncestor(const ControlObject *pControl, const ControlObject *pAncestor)
{
    if (pControl == NULL || pAncestor == NULL)
        return 0;
    do {
        pControl = pControl->pParent;
        if (pControl == pAncestor)
            return 1;
    } while (pControl != NULL);
    return 0;
}

/* ---- creation ------------------------------------------------------------- */

/* 0x0013e528 size 272 */
ControlObject *ControlObject_Create(int nType, int64_t x, int64_t y, CONTROL_EVENTPROC fpEventProc)
{
    ControlObject *pControl = MEM_Malloc(sizeof(ControlObject));

    if (pControl == NULL)
        return NULL;
    ControlObject_CreateControlInfo(pControl, nType, x, y, fpEventProc);
    pControl->nDepth = 0;
    pControl->nChildCount = 0;
    pControl->pCursor = NULL;
    pControl->nCursorIndex = 0;
    pControl->nCursorFound = 0;
    pControl->nCallType = CONTROL_CALL_ON_PRESS;
    pControl->fpDeleteProc = NULL;
    LINKEDLIST_reset(&pControl->childList, NULL, LinkedList_Delete);
    LINKEDLISTITEM_reset(&pControl->sibling);
    pControl->sibling.pData = pControl;
    return pControl;
}

/* 0x0013e638 size 80 */
int64_t ControlObject_CompareDepth(LINKEDLISTITEM *pNew, LINKEDLISTITEM *pItem)
{
    int64_t nDepth = ControlObject_GetDepth(LINKEDLISTITEM_getData(pItem));

    return nDepth - ControlObject_GetDepth(LINKEDLISTITEM_getData(pNew));
}

/* 0x0013e688 size 20 */
int64_t ControlObject_GetDepth(const ControlObject *pControl)
{
    return pControl != NULL ? pControl->nDepth : -1;
}

/* 0x0013e69c size 600: a negative depth goes to the end of the list */
ControlObject *ControlObject_CreateRootControl(int64_t nDepth, int64_t x, int64_t y,
                                               CONTROL_EVENTPROC fpEventProc)
{
    ControlObject *pControl = ControlObject_Create(0, x, y, fpEventProc);
    LINKEDLIST *pList;

    if (pControl == NULL)
        return NULL;
    pControl->nDepth = nDepth;
    pList = ControlObject_GetInstance();
    if (nDepth < 0)
        LINKEDLIST_insertAfter(pList, NULL, &pControl->sibling, pControl);
    else
        LINKEDLIST_insertSorted(pList, ControlObject_CompareDepth, &pControl->sibling, pControl);
    s_root.nChildCount++;
    return pControl;
}

/* 0x0013e8f4 size 92 */
ControlObject *ControlObject_AddControlObject(ControlObject *pParent, int64_t x, int64_t y,
                                              int nType, CONTROL_EVENTPROC fpEventProc)
{
    ControlObject *pControl = ControlObject_Create(nType, x, y, fpEventProc);

    if (pControl == NULL)
        return NULL;
    pControl->pParent = pParent;
    LINKEDLIST_insertTail(&pParent->childList, &pControl->sibling, pControl);
    pParent->nChildCount++;
    return pControl;
}

/* 0x0013e950 size 184 */
ControlObject *ControlObject_AddControlObjectBySort(ControlObject *pParent, int64_t nDepth,
                                                    int64_t x, int64_t y, int nType,
                                                    CONTROL_EVENTPROC fpEventProc,
                                                    LINKEDLIST_COMPARE fpCompare)
{
    ControlObject *pControl =
        ControlObject_AddControlObject(pParent, x, y, nType, fpEventProc);

    if (pControl == NULL)
        return NULL;
    pControl->nDepth = nDepth;
    if (fpCompare != NULL) {
        LINKEDLIST_removeLink(&pControl->sibling);
        LINKEDLIST_insertSorted(&pParent->childList, fpCompare, &pControl->sibling, pControl);
        pParent->nChildCount = (uint32_t)LINKEDLIST_size(&pParent->childList);
    }
    return pControl;
}

/* 0x0013ea08 size 172 */
ControlObject *ControlObject_AddControlObjectByDepth(ControlObject *pParent, int64_t nDepth,
                                                     int64_t x, int64_t y, int nType,
                                                     CONTROL_EVENTPROC fpEventProc)
{
    return ControlObject_AddControlObjectBySort(pParent, nDepth, x, y, nType, fpEventProc,
                                                ControlObject_CompareDepth);
}

/* 0x0013eab4 size 124: the old parent's child count is left alone */
ControlObject *ControlObject_AddLink(ControlObject *pParent, ControlObject *pControl, int64_t x,
                                     int64_t y, int nType)
{
    if (pControl == NULL)
        return NULL;
    LINKEDLIST_removeLink(&pControl->sibling);
    pControl->pParent = pParent;
    pControl->nType = nType;
    pControl->rect.nX = x;
    pControl->rect.nY = y;
    LINKEDLIST_insertTail(&pParent->childList, &pControl->sibling, pControl);
    pParent->nChildCount++;
    return pControl;
}

/* 0x0013eb30 size 116 */
ControlObject *ControlObject_GetChild(const ControlObject *pControl, unsigned nIndex)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL || nIndex >= pControl->nChildCount)
        return NULL;
    pItem = LINKEDLIST_getHead(&pControl->childList);
    while (nIndex != 0 && pItem != NULL) {
        pItem = pItem->pNext;
        nIndex--;
    }
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013eba4 size 12 */
int ControlObject_GetCount(const ControlObject *pControl)
{
    return pControl != NULL ? (int)pControl->nChildCount : 0;
}

/* 0x0013ebb0 size 112 */
ControlObject *ControlObject_DeleteChild(ControlObject *pControl)
{
    LINKEDLISTITEM *pItem;

    while ((pItem = LINKEDLIST_getHead(&pControl->childList)) != NULL) {
        ControlObject *pChild = LINKEDLISTITEM_getData(pItem);

        ControlObject_Delete(&pChild);
    }
    return pControl;
}

/* 0x0013ec20 size 12 */
int ControlObject_ExistByChild(const ControlObject *pControl, const void *pKey)
{
    return (const void *)pControl == pKey;
}

/* 0x0013ec2c size 212: keeps the absolute position; NULL if that would make a
 * control its own descendant */
ControlObject *ControlObject_MoveChild(ControlObject *pControl, ControlObject *pNewParent)
{
    UIPOINT ptOld;
    UIPOINT ptParent;

    if (pControl == NULL || pNewParent == NULL)
        return pControl;
    if (ControlObject_Find(pControl, pNewParent, ControlObject_ExistByChild) != NULL)
        return NULL;
    ptOld = ControlObject_GetAbsolutePoint(pControl);
    LINKEDLIST_removeLink(&pControl->sibling);
    if (pControl->pParent != NULL)
        pControl->pParent->nChildCount--;
    pControl->pParent = pNewParent;
    LINKEDLIST_insertTail(&pNewParent->childList, &pControl->sibling, pControl);
    pNewParent->nChildCount++;
    ptParent = ControlObject_GetAbsolutePoint(pNewParent);
    pControl->rect.nX = ptOld.nX - ptParent.nX;
    pControl->rect.nY = ptOld.nY - ptParent.nY;
    return pControl;
}

/* 0x0013ed00 size 68 */
ControlObject *ControlObject_Find(ControlObject *pControl, const void *pKey,
                                  CONTROL_COMPARE fpCompare)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL)
        return NULL;
    ControlObject_fpDefaultCompare = fpCompare;
    pItem = LINKEDLIST_find(&pControl->childList, NULL, ControlObject_Search, pKey);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}

/* 0x0013ed44 size 216: unlike MoveChild it leaves the old parent's count */
ControlObject *ControlObject_MoveChildBySort(ControlObject *pControl, ControlObject *pNewParent,
                                             LINKEDLIST_COMPARE fpCompare)
{
    UIPOINT ptOld;
    UIPOINT ptParent;

    if (pControl == NULL || pNewParent == NULL || fpCompare == NULL)
        return pControl;
    if (ControlObject_Find(pControl, pNewParent, ControlObject_ExistByChild) != NULL)
        return NULL;
    ptOld = ControlObject_GetAbsolutePoint(pControl);
    LINKEDLIST_removeLink(&pControl->sibling);
    pControl->pParent = pNewParent;
    LINKEDLIST_insertSorted(&pNewParent->childList, fpCompare, &pControl->sibling, pControl);
    pNewParent->nChildCount++;
    ptParent = ControlObject_GetAbsolutePoint(pNewParent);
    pControl->rect.nX = ptOld.nX - ptParent.nX;
    pControl->rect.nY = ptOld.nY - ptParent.nY;
    return pControl;
}

/* 0x0013ee1c size 92 */
void ControlObject_DestroyInstance(void)
{
    ControlObject *pRoot = &s_root;

    ControlObject_Delete(&pRoot);
    s_bCreated = 0;
}

/* ---- cursor --------------------------------------------------------------- */

/* 0x0013ee78 size 28 */
int64_t ControlObject_GetCursorIndex(const ControlObject *pControl)
{
    if (pControl == NULL || pControl->nChildCount == 0)
        return -1;
    return pControl->nCursorIndex;
}

/* 0x0013ee94 size 28 */
ControlObject *ControlObject_GetCursor(const ControlObject *pControl)
{
    if (pControl == NULL || pControl->nChildCount == 0)
        return NULL;
    return pControl->pCursor;
}

/* The body of GetNextCursor and GetPrevCursor, which differ in direction only.
 * A child that has children itself takes over the search. The original loops
 * forever when CONTROL_CURSOR_LOOP is set and no child can take the cursor,
 * unless the last stop happens to equal the child count; the port gives up
 * after one full round that found nothing. */
static ControlObject *StepCursor(ControlObject *pControl, int bNext)
{
    int bRestarted = 0;

    while (pControl != NULL && pControl->nChildCount != 0) {
        ControlObject *pChild = pControl->pCursor;
        int64_t nIndex = pControl->nCursorIndex;
        int bDescend = 0;

        if (pChild == NULL) {
            pChild = bNext ? ControlObject_GetHead(pControl) : ControlObject_GetTail(pControl);
            nIndex = 0;
            pControl->nCursorIndex = 0;
            pControl->pCursor = pChild;
            if (ControlObject_IsShowAndFocus(pChild)) {
                pControl->nCursorFound = 0;
                return pChild;
            }
        }
        while (pChild != NULL) {
            ControlObject *pStep = bNext ? ControlObject_GetNext(pChild)
                                         : ControlObject_GetPrev(pChild);

            nIndex++;
            if (pStep == NULL)
                break;
            pChild = pStep;
            pControl->nCursorIndex = nIndex;
            pControl->pCursor = pChild;
            if (pChild->nChildCount != 0) {
                ControlObject_SetNULLCursor(pChild);
                bDescend = 1;
                break;
            }
            if (ControlObject_IsShowAndFocus(pChild)) {
                pControl->nCursorFound = nIndex;
                return pChild;
            }
        }
        if (bDescend) {
            pControl = pChild;
            bRestarted = 0;
            continue;
        }
        if (pControl->nCursorType != CONTROL_CURSOR_LOOP)
            return pChild;
        ControlObject_SetNULLCursor(pControl);
        if (pControl->nCursorFound == nIndex || bRestarted)
            return NULL;
        bRestarted = 1;
    }
    return NULL;
}

/* 0x0013eeb0 size 320 */
ControlObject *ControlObject_GetNextCursor(ControlObject *pControl)
{
    return StepCursor(pControl, 1);
}

/* 0x0013eff0 size 40 */
int ControlObject_IsShowAndFocus(const ControlObject *pControl)
{
    return pControl != NULL && pControl->nShow == CONTROL_SHOW_ON && pControl->nFocusType == 1;
}

/* 0x0013f018 size 320: nCursorIndex counts from the end here, as in the original */
ControlObject *ControlObject_GetPrevCursor(ControlObject *pControl)
{
    return StepCursor(pControl, 0);
}

/* 0x0013f158 size 164: makes the control the cursor of its parent, and so on up */
void ControlObject_CalcCursorIndex(ControlObject *pControl)
{
    ControlObject *pParent;
    ControlObject *pChild;
    int64_t nIndex;

    if (pControl == NULL || pControl->pParent == NULL)
        return;
    pParent = pControl->pParent;
    pChild = ControlObject_GetHead(pParent);
    for (nIndex = 0; nIndex < (int64_t)pParent->nChildCount && pChild != NULL; nIndex++) {
        if (pChild == pControl) {
            pParent->nCursorIndex = nIndex;
            pParent->pCursor = pControl;
            ControlObject_CalcCursorIndex(pParent);
            break;
        }
        pChild = ControlObject_GetNext(pChild);
    }
    if (!ControlObject_IsShowAndFocus(pControl))
        pParent->pCursor = NULL;
}

/* 0x0013f1fc size 292: puts the cursor on child nIndex or the first one after
 * it that passes fpTest. Returns the index, or the old one when none does. */
int64_t ControlObject_MoveCursor(ControlObject *pControl, int64_t nIndex, int bWrap,
                                 CONTROL_CURSORTEST fpTest)
{
    ControlObject *pChild;
    int64_t nCount;
    int64_t i;

    if (pControl == NULL || pControl->nChildCount == 0)
        return -1;
    nCount = pControl->nChildCount;
    if (bWrap && nIndex < nCount)
        nIndex %= nCount;
    if (nIndex < 0 || nIndex >= nCount)
        return pControl->nCursorIndex;
    pChild = ControlObject_GetHead(pControl);
    for (i = 0; i < nIndex && pChild != NULL; i++)
        pChild = ControlObject_GetNext(pChild);
    for (i = nCount; i > 0 && pChild != NULL; i--) {
        if (fpTest(pChild)) {
            pControl->nCursorIndex = nIndex;
            pControl->pCursor = pChild;
            return nIndex;
        }
        pChild = ControlObject_GetNext(pChild);
        nIndex++;
        if (bWrap && pChild == NULL && i > 1) {
            pChild = ControlObject_GetHead(pControl);
            nIndex = 0;
        }
    }
    return pControl->nCursorIndex;
}

/* 0x0013f320 size 20 */
void ControlObject_ResetCursor(ControlObject *pControl)
{
    ControlObject_MoveCursor(pControl, 0, 1, ControlObject_IsShowAndFocus);
}

/* 0x0013f334 size 16 */
void ControlObject_SetCursor(ControlObject *pControl, int64_t nIndex)
{
    ControlObject_MoveCursor(pControl, nIndex, 1, ControlObject_IsShowAndFocus);
}

/* 0x0013f344 size 8 */
void ControlObject_SetNULLCursor(ControlObject *pControl)
{
    pControl->nCursorIndex = 0;
    pControl->pCursor = NULL;
}

/* 0x0013f34c size 12 */
void ControlObject_DeleteCursor(ControlObject *pControl)
{
    ControlObject_Navigation(pControl, ControlObject_SetNULLCursor);
}

/* 0x0013f358 size 116 */
void ControlObject_Navigation(ControlObject *pControl, CONTROL_NAVIGATE fpNavigate)
{
    if (pControl == NULL || fpNavigate == NULL)
        return;
    if (pControl->nChildCount != 0) {
        LINKEDLISTITEM *pItem;

        for (pItem = pControl->childList.pHead; pItem != NULL; pItem = pItem->pNext) {
            if (pItem->pData == pControl)
                break;
            ControlObject_Navigation(pItem->pData, fpNavigate);
        }
    }
    fpNavigate(pControl);
}

/* 0x0013f3cc size 84: steps inside the selected child, not to the next one;
 * for a cursor child without children it does nothing. As in the original. */
int64_t ControlObject_IncreaseCursor(ControlObject *pControl)
{
    ControlObject_GetNextCursor(ControlObject_GetCursor(pControl));
    return ControlObject_GetCursorIndex(pControl);
}

/* 0x0013f420 size 84 */
int64_t ControlObject_DecreaseCursor(ControlObject *pControl)
{
    ControlObject_GetPrevCursor(ControlObject_GetCursor(pControl));
    return ControlObject_GetCursorIndex(pControl);
}

/* Negative indices count from the end (inlined below in the original). */
static int64_t WrapNegativeIndex(int64_t nIndex, int64_t nCount)
{
    if (nIndex < 0)
        nIndex += (-nIndex + nCount - 1) / nCount * nCount;
    return nIndex;
}

/* 0x0013f474 size 192 */
int ControlObject_EnableCursor(const ControlObject *pControl, int64_t nIndex)
{
    if (pControl == NULL || pControl->nChildCount == 0)
        return 0;
    nIndex = WrapNegativeIndex(nIndex, pControl->nChildCount);
    if (nIndex >= (int64_t)pControl->nChildCount)
        return 0;
    return ControlObject_IsShowAndFocus(ControlObject_GetChild(pControl, (unsigned)nIndex));
}

/* 0x0013f534 size 208 */
int64_t ControlObject_SetEnableCursor(ControlObject *pControl, int64_t nIndex, int bEnable)
{
    ControlObject *pChild;

    if (pControl == NULL || pControl->nChildCount == 0)
        return -1;
    nIndex = WrapNegativeIndex(nIndex, pControl->nChildCount);
    if (nIndex >= (int64_t)pControl->nChildCount)
        return -1;
    pChild = ControlObject_GetChild(pControl, (unsigned)nIndex);
    if (!ControlObject_IsShow(pChild))
        return -1;
    pChild->nFocusType = bEnable != 0;
    return nIndex;
}

/* 0x0013f604 size 76: never called in the game. Navigation comes back to the
 * control itself, so for one with children this recurses without end. */
void ControlObject_RecalcOneDepth(ControlObject *pControl)
{
    if (pControl == NULL)
        return;
    if (pControl->nChildCount != 0)
        ControlObject_Navigation(pControl, ControlObject_RecalcOneDepth);
    if (pControl->pParent != NULL)
        pControl->nDepth = pControl->pParent->nDepth + 1;
}

/* 0x0013f650 size 108 */
void ControlObject_NavigationMyselfFirst(ControlObject *pControl, CONTROL_NAVIGATE fpNavigate)
{
    LINKEDLISTITEM *pItem;

    if (pControl == NULL || fpNavigate == NULL)
        return;
    fpNavigate(pControl);
    if (pControl->nChildCount == 0)
        return;
    for (pItem = pControl->childList.pHead; pItem != NULL; pItem = pItem->pNext) {
        if (pItem->pData == pControl)
            return;
        ControlObject_NavigationMyselfFirst(pItem->pData, fpNavigate);
    }
}

/* 0x0013f6bc size 12 */
void ControlObject_RecalcDepth(ControlObject *pControl)
{
    ControlObject_Navigation(pControl, ControlObject_RecalcOneDepth);
}

/* ---- searching ------------------------------------------------------------ */

/* 0x0013f6c8 size 116 */
int ControlObject_IncludePoint(const ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    UIRECT rc = ControlObject_GetAbsoluteRect(pControl);

    return Rect_IncludePointRelative(&rc, pPoint->nX, pPoint->nY);
}

/* 0x0013f73c size 32 */
int ControlObject_EqualID(const ControlObject *pControl, const void *pnID)
{
    return ControlObject_GetID(pControl) == *(const int64_t *)pnID;
}

/* 0x0013f75c size 156 */
int ControlObject_Search(const void *pKey, LINKEDLISTITEM *pItem, LINKEDLISTITEM **ppFound)
{
    ControlObject *pControl = LINKEDLISTITEM_getData(pItem);

    if (pControl != NULL && pControl->nChildCount != 0) {
        LINKEDLISTITEM *pFound =
            LINKEDLIST_find(&pControl->childList, NULL, ControlObject_Search, pKey);

        if (pFound != NULL) {
            *ppFound = pFound;
            return 1;
        }
    }
    if (ControlObject_fpDefaultCompare == NULL || !ControlObject_fpDefaultCompare(pControl, pKey))
        return 0;
    *ppFound = pItem;
    return 1;
}

/* 0x0013f7f8 size 116 */
ControlObject *ControlObject_FindByPoint(ControlObject *pControl, int64_t x, int64_t y,
                                         CONTROL_COMPARE fpCompare)
{
    UIPOINT pt;

    pt.nX = x;
    pt.nY = y;
    return ControlObject_Find(pControl, &pt, fpCompare);
}

/* 0x0013f86c size 124 */
ControlObject *ControlObject_FindByID(ControlObject *pControl, int64_t nID)
{
    return ControlObject_Find(pControl, &nID, ControlObject_EqualID);
}
