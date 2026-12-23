/* control.h - the UI control tree: ControlObject and the controls built on it.
 *
 * Every button, item slot, skill icon, scroll area and plain group of the UI is
 * a ControlObject. Controls form a tree through an intrusive child list. A
 * control's position is relative to its parent; its rectangle includes the
 * right and bottom edge when tested against a point.
 *
 * Input runs in two steps:
 *
 *   1. A raw event (CONTROL_INPUT_*) enters the tree at some control through
 *      TouchHandle_Event or ControlObject_EventProc. Children are asked first,
 *      in list order, then the control's own fpEventProc. The first
 *      CONTROL_HANDLED or CONTROL_HANDLED_PASS ends the walk. An inactive
 *      control hides its whole subtree from events.
 *   2. The event proc of real controls is TouchHandle_ControlEventProc (touch.h):
 *      it does the hit test, keeps the pressed/selected/moving controls, and
 *      calls the control's fpControlProc with a control event (CONTROL_EVENT_*)
 *      when that event's bit is set in nEventMask.
 *
 * Drawing is not part of the tree: each screen draws its controls itself,
 * mostly through ControlButton_Draw and friends, which call a per-control draw
 * callback.
 *
 * The cursor (keyboard/gamepad selection) is kept per parent: pCursor is the
 * selected child and nCursorIndex its place in the child list. */
#ifndef INOTIA_GAME_UI_CONTROL_H
#define INOTIA_GAME_UI_CONTROL_H

#include "game/ui/container.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ControlObject ControlObject;

/* A touch position in logical screen pixels. nZ is carried along, never read. */
typedef struct TOUCHPOINT {
    int64_t nX;
    int64_t nY;
    int64_t nZ;
} TOUCHPOINT;

/* ---- callbacks ------------------------------------------------------------ */

/* Raw input. pParam is a const TOUCHPOINT * for touch events and the key code
 * for key events. Returns CONTROL_NOT_HANDLED, _HANDLED or _HANDLED_PASS. */
typedef int64_t (*CONTROL_EVENTPROC)(ControlObject *pControl, int64_t nInput, const void *pParam,
                                     void *pParam2);

/* Control event. pPoint is the touch position; it is NULL when code (a key, a
 * tutorial) presses the control directly. pParam depends on the event, see
 * CONTROL_EVENT_*. Same return values. */
typedef int64_t (*CONTROL_CONTROLPROC)(ControlObject *pControl, int64_t nEvent,
                                       const TOUCHPOINT *pPoint, void *pParam);

typedef int  (*CONTROL_DELETEPROC)(ControlObject *pControl);  /* frees pData; result unused */
/* A button was pressed. The result becomes that of the PRESS or RELEASE event:
 * normally CONTROL_HANDLED. */
typedef int64_t (*CONTROL_EXECUTEPROC)(ControlObject *pControl);
typedef void (*CONTROL_DRAWPROC)(ControlObject *pControl);
typedef void (*CONTROL_SCROLLDRAWPROC)(ControlObject *pControl, int64_t nPosition);
typedef void (*CONTROL_NAVIGATE)(ControlObject *pControl);
typedef int  (*CONTROL_CURSORTEST)(const ControlObject *pControl); /* may take the cursor? */
/* Search: does pControl match pKey? */
typedef int  (*CONTROL_COMPARE)(const ControlObject *pControl, const void *pKey);

/* ---- constants ------------------------------------------------------------ */

enum { /* raw input events (the CS event types, plus two made by the UI) */
    CONTROL_INPUT_KEYPRESS   = 2,
    CONTROL_INPUT_KEYRELEASE = 3,
    CONTROL_INPUT_PRESS      = 0x17,
    CONTROL_INPUT_RELEASE    = 0x18,
    CONTROL_INPUT_MOVE       = 0x19
};
#define CONTROL_INPUT_MOVEON 0xf0000002LL /* only the "something moves over it" half of MOVE */
#define CONTROL_INPUT_SELECT 0xf0000006LL /* select what is under the point, no press */

enum { /* control events; the value is also the nEventMask bit */
    CONTROL_EVENT_PRESS       = 0x001,
    CONTROL_EVENT_RELEASE     = 0x002, /* pParam: TOUCHDROP * */
    CONTROL_EVENT_DROP        = 0x004, /* another control was dropped here: TOUCHDROP * */
    CONTROL_EVENT_MOVEEND     = 0x008, /* this control's drag ended: TOUCHDROP *; a result
                                        * other than 1 leaves it where it was dropped */
    CONTROL_EVENT_MOVEON      = 0x010, /* a dragged control entered: TOUCHDROP * */
    CONTROL_EVENT_MOVEOUT     = 0x020, /* ... and left again: TOUCHDROP * */
    CONTROL_EVENT_MOVING      = 0x040, /* dragged; offset in TouchHandle_GetControlOffset */
    CONTROL_EVENT_FOCUS       = 0x080, /* became selected; pParam: the old selected control */
    CONTROL_EVENT_UNFOCUS     = 0x100, /* no longer selected; pParam: the control itself */
    CONTROL_EVENT_MOVEPOINTER = 0x200, /* the finger moves over the pressed control */
    CONTROL_EVENT_ALL         = 0x3ff  /* default mask */
};

enum { /* results of event and control procs */
    CONTROL_NOT_HANDLED  = 0,
    CONTROL_HANDLED      = 1,
    CONTROL_HANDLED_PASS = 2  /* handled, but the control does not start a drag */
};

enum { /* ControlObject.nActive, nShow, nCursorType */
    CONTROL_ACTIVE_ON   = 0x20,
    CONTROL_ACTIVE_OFF  = 0x21,
    CONTROL_SHOW_ON     = 0x30,
    CONTROL_SHOW_OFF    = 0x31,
    CONTROL_CURSOR_LOOP = 0x50, /* the cursor wraps around */
    CONTROL_CURSOR_STOP = 0x51  /* the cursor stops at the ends */
};

enum { /* ControlObject.nCallType: when a button runs its execute proc */
    CONTROL_CALL_ON_PRESS   = 0x100,
    CONTROL_CALL_ON_RELEASE = 0x200
};

enum { /* ControlObject.nUserType: the kind of control behind pData */
    CONTROL_USERTYPE_NONE   = 0,
    CONTROL_USERTYPE_BUTTON = 1,
    CONTROL_USERTYPE_ITEM   = 2,
    CONTROL_USERTYPE_SCROLL = 3,
    CONTROL_USERTYPE_SKILL  = 4
};

/* ControlObject.nAnchor: which screen edge a control keeps its distance to
 * when safe insets or a new screen size move it (InputLayer_*). The low byte
 * is horizontal, the next one vertical. */
enum {
    CONTROL_ANCHOR_AUTO   = 0, /* the nearer edge, or the centre */
    CONTROL_ANCHOR_NEAR   = 1, /* left / top */
    CONTROL_ANCHOR_CENTER = 2,
    CONTROL_ANCHOR_FAR    = 3, /* right / bottom */
    CONTROL_ANCHOR_FIXED  = 4
};
#define CONTROL_ANCHOR(h, v) ((h) | ((v) << 8))

enum { /* alignment arguments of SetPointAsAlign / SetRectAsAlign */
    CONTROL_ALIGN_CENTER   = 0x02,
    CONTROL_ALIGN_BOTTOM   = 0x04,
    CONTROL_ALIGN_RIGHT    = 0x20,
    CONTROL_ALIGN_ABSOLUTE = 0x40
};

/* ---- ControlObject -------------------------------------------------------- */

struct ControlObject {                   /* original offsets, 0x110 bytes */
    int64_t             nID;             /* 0x00 0; counts up while auto IDs are on */
    int                 nType;           /* 0x08 1 = the tree root, 3 = everything made by
                                          * AddControlObject callers; never tested */
    int                 nActive;         /* 0x0c CONTROL_ACTIVE_* */
    int                 nShow;           /* 0x10 CONTROL_SHOW_* */
    UIRECT              rect;            /* 0x18 x, y (relative to the parent), w, h */
    int                 nFocusType;      /* 0x38 1 = the cursor may stop here */
    int                 nEventMask;      /* 0x3c CONTROL_EVENT_* bits that reach fpControlProc */
    int64_t             nUserType;       /* 0x40 CONTROL_USERTYPE_* */
    int64_t             nAnchor;         /* 0x48 CONTROL_ANCHOR(h, v) */
    int64_t             nInsetShiftX;    /* 0x50 what InputLayer_ApplySafeInsets added to x */
    int64_t             nInsetShiftY;    /* 0x58 ... and to y */
    int64_t             nValue;          /* 0x60 free for the screen: an index, an ID */
    void               *pData;           /* 0x68 CONTROLBUTTON *, CONTROLITEM *, ... */
    int                 nCursorType;     /* 0x70 CONTROL_CURSOR_* */
    int64_t             nCursorFound;    /* 0x78 index of the last cursor stop; ends the search
                                          * when it comes round again */
    int64_t             nCursorIndex;    /* 0x80 */
    ControlObject      *pCursor;         /* 0x88 selected child, NULL = none */
    uint32_t            nChildCount;     /* 0x90 */
    int64_t             nDepth;          /* 0x98 higher depth is asked first (sorted lists) */
    int                 nCallType;       /* 0xa0 CONTROL_CALL_ON_* */
    CONTROL_EVENTPROC   fpEventProc;     /* 0xa8 never NULL: ControlObject_DefaultPressKey */
    CONTROL_CONTROLPROC fpControlProc;   /* 0xb0 */
    ControlObject      *pParent;         /* 0xb8 NULL for root controls */
    LINKEDLIST          childList;       /* 0xc0 deleting an entry deletes the control */
    LINKEDLISTITEM      sibling;         /* 0xe8 this control's entry in the parent's list */
    CONTROL_DELETEPROC  fpDeleteProc;    /* 0x108 */
};

/* Predicate of ControlObject_Search, set by the Find functions before use. */
extern CONTROL_COMPARE ControlObject_fpDefaultCompare;

void LinkedList_Delete(void *pControl); /* childList's free callback */

/* the tree root */
void           ControlObject_CreateInstance(void);
LINKEDLIST    *ControlObject_GetInstance(void); /* the root's child list */
ControlObject *ControlObject_GetRoot(void);
void           ControlObject_DestroyInstance(void);
void           ControlObject_SetAutoAllocID(void);
void           ControlObject_ResetAutoAllocID(void);

/* creation; x, y are relative to the parent */
void           ControlObject_CreateControlInfo(ControlObject *pControl, int nType, int64_t x,
                                               int64_t y, CONTROL_EVENTPROC fpEventProc);
ControlObject *ControlObject_Create(int nType, int64_t x, int64_t y,
                                    CONTROL_EVENTPROC fpEventProc);
ControlObject *ControlObject_CreateRootControl(int64_t nDepth, int64_t x, int64_t y,
                                               CONTROL_EVENTPROC fpEventProc);
ControlObject *ControlObject_AddControlObject(ControlObject *pParent, int64_t x, int64_t y,
                                              int nType, CONTROL_EVENTPROC fpEventProc);
ControlObject *ControlObject_AddControlObjectBySort(ControlObject *pParent, int64_t nDepth,
                                                    int64_t x, int64_t y, int nType,
                                                    CONTROL_EVENTPROC fpEventProc,
                                                    LINKEDLIST_COMPARE fpCompare);
ControlObject *ControlObject_AddControlObjectByDepth(ControlObject *pParent, int64_t nDepth,
                                                     int64_t x, int64_t y, int nType,
                                                     CONTROL_EVENTPROC fpEventProc);
ControlObject *ControlObject_AddLink(ControlObject *pParent, ControlObject *pControl, int64_t x,
                                     int64_t y, int nType);
void           ControlObject_Delete(ControlObject **ppControl); /* with children; sets NULL */
ControlObject *ControlObject_DeleteChild(ControlObject *pControl); /* all children */
ControlObject *ControlObject_MoveChild(ControlObject *pControl, ControlObject *pNewParent);
ControlObject *ControlObject_MoveChildBySort(ControlObject *pControl, ControlObject *pNewParent,
                                             LINKEDLIST_COMPARE fpCompare);

/* events */
int64_t ControlObject_DefaultPressKey(ControlObject *pControl, int64_t nInput, const void *pParam,
                                      void *pParam2);
int64_t ControlObject_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2);
void    ControlObject_DefaultEventProc(int64_t nInput, const void *pParam, void *pParam2);
int64_t ControlObject_NavigateEventProc(int64_t nInput, const void *pParam, void *pParam2);

/* accessors; the setters return the old value unless noted */
int64_t        ControlObject_SetDepth(ControlObject *pControl, int64_t nDepth);
int64_t        ControlObject_GetDepth(const ControlObject *pControl);
int            ControlObject_GetActive(const ControlObject *pControl);
int            ControlObject_SetActive(ControlObject *pControl, int bActive);
int            ControlObject_IsParent(const ControlObject *pControl);
int            ControlObject_GetType(const ControlObject *pControl);
int            ControlObject_SetType(ControlObject *pControl, int nType); /* the new type */
int64_t        ControlObject_GetUserType(const ControlObject *pControl);
int64_t        ControlObject_SetUserType(ControlObject *pControl, int64_t nType); /* new */
int64_t        ControlObject_GetAnchor(const ControlObject *pControl);
int64_t        ControlObject_SetAnchor(ControlObject *pControl, int64_t nAnchor); /* new */
void           ControlObject_GetInsetShift(const ControlObject *pControl, int64_t *pnX,
                                           int64_t *pnY);
void           ControlObject_SetInsetShift(ControlObject *pControl, int64_t nX, int64_t nY);
int            ControlObject_GetShow(const ControlObject *pControl);
int            ControlObject_SetShow(ControlObject *pControl, int bShow);
int64_t        ControlObject_GetValue(const ControlObject *pControl);
int64_t        ControlObject_SetValue(ControlObject *pControl, int64_t nValue);
int            ControlObject_SetControlEventType(ControlObject *pControl, int nMask);
int            ControlObject_GetControlEventType(const ControlObject *pControl);
int            ControlObject_SetControlEventCallType(ControlObject *pControl, int nCallType);
int            ControlObject_GetControlEventCallType(const ControlObject *pControl);
int            ControlObject_GetCursorType(const ControlObject *pControl);
int            ControlObject_SetCursorType(ControlObject *pControl, int nCursorType);
ControlObject *ControlObject_GetParent(const ControlObject *pControl);
void          *ControlObject_GetData(const ControlObject *pControl);
void          *ControlObject_SetData(ControlObject *pControl, void *pData); /* new */
CONTROL_EVENTPROC   ControlObject_GetProc(const ControlObject *pControl);
CONTROL_EVENTPROC   ControlObject_SetProc(ControlObject *pControl, CONTROL_EVENTPROC fpProc);
CONTROL_CONTROLPROC ControlObject_GetControlProc(const ControlObject *pControl);
CONTROL_CONTROLPROC ControlObject_SetControlProc(ControlObject *pControl,
                                                 CONTROL_CONTROLPROC fpProc);
void           ControlObject_SetDeleteProc(ControlObject *pControl, CONTROL_DELETEPROC fpProc);
int64_t        ControlObject_GetID(const ControlObject *pControl); /* -1 for NULL */
int64_t        ControlObject_SetID(ControlObject *pControl, unsigned nID); /* new */
int            ControlObject_SetFocusType(ControlObject *pControl, int nFocusType);
int            ControlObject_GetFocusType(const ControlObject *pControl);
int            ControlObject_IsShow(const ControlObject *pControl);
int            ControlObject_IsEnable(const ControlObject *pControl);
int            ControlObject_IsShowAndFocus(const ControlObject *pControl);
int            ControlObject_IsAncestor(const ControlObject *pControl,
                                        const ControlObject *pAncestor);

/* geometry; Set* return the old value */
UIPOINT ControlObject_GetRelativePoint(const ControlObject *pControl);
UIRECT  ControlObject_GetRelativeRect(const ControlObject *pControl);
UIPOINT ControlObject_GetAbsolutePoint(const ControlObject *pControl);
UIPOINT ControlObject_GetRelativePointFromXY(const ControlObject *pControl, int64_t x, int64_t y);
UIRECT  ControlObject_GetAbsoluteRect(const ControlObject *pControl);
UIPOINT ControlObject_SetPoint(ControlObject *pControl, int64_t x, int64_t y);
UIRECT  ControlObject_SetRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w, int64_t h);
UIPOINT ControlObject_SetRelativePoint(ControlObject *pControl, int64_t x, int64_t y);
UIRECT  ControlObject_SetRelativeRect(ControlObject *pControl, int64_t x, int64_t y, int64_t w,
                                      int64_t h);
UIPOINT ControlObject_SetPointAsAlign(ControlObject *pControl, const ControlObject *pBase,
                                      int64_t x, int64_t y, int nAlignH, int nAlignV);
UIRECT  ControlObject_SetRectAsAlign(ControlObject *pControl, const ControlObject *pBase,
                                     int64_t x, int64_t y, int64_t w, int64_t h, int nAlignH,
                                     int nAlignV);
int     ControlObject_IncludePoint(const ControlObject *pControl, const TOUCHPOINT *pPoint);

/* tree walking */
LINKEDLISTITEM *ControlObject_GetSibling(ControlObject *pControl);
LINKEDLIST     *ControlObject_GetChildList(ControlObject *pControl);
ControlObject  *ControlObject_GetHead(const ControlObject *pControl);
ControlObject  *ControlObject_GetTail(const ControlObject *pControl);
ControlObject  *ControlObject_GetNext(const ControlObject *pControl);
ControlObject  *ControlObject_GetPrev(const ControlObject *pControl);
ControlObject  *ControlObject_GetChild(const ControlObject *pControl, unsigned nIndex);
int             ControlObject_GetCount(const ControlObject *pControl);
int64_t         ControlObject_CompareDepth(LINKEDLISTITEM *pNew, LINKEDLISTITEM *pItem);
void            ControlObject_Navigation(ControlObject *pControl, CONTROL_NAVIGATE fpNavigate);
void            ControlObject_NavigationMyselfFirst(ControlObject *pControl,
                                                    CONTROL_NAVIGATE fpNavigate);
void            ControlObject_RecalcOneDepth(ControlObject *pControl);
void            ControlObject_RecalcDepth(ControlObject *pControl);

/* searching: depth first over all descendants, children before the parent */
int            ControlObject_ExistByChild(const ControlObject *pControl, const void *pKey);
int            ControlObject_EqualID(const ControlObject *pControl, const void *pnID);
int            ControlObject_Search(const void *pKey, LINKEDLISTITEM *pItem,
                                    LINKEDLISTITEM **ppFound);
ControlObject *ControlObject_Find(ControlObject *pControl, const void *pKey,
                                  CONTROL_COMPARE fpCompare);
ControlObject *ControlObject_FindByPoint(ControlObject *pControl, int64_t x, int64_t y,
                                         CONTROL_COMPARE fpCompare); /* pKey: UIPOINT * */
ControlObject *ControlObject_FindByID(ControlObject *pControl, int64_t nID);

/* cursor */
int64_t        ControlObject_GetCursorIndex(const ControlObject *pControl);
ControlObject *ControlObject_GetCursor(const ControlObject *pControl);
ControlObject *ControlObject_GetNextCursor(ControlObject *pControl);
ControlObject *ControlObject_GetPrevCursor(ControlObject *pControl);
void           ControlObject_CalcCursorIndex(ControlObject *pControl);
int64_t        ControlObject_MoveCursor(ControlObject *pControl, int64_t nIndex, int bWrap,
                                        CONTROL_CURSORTEST fpTest);
void           ControlObject_ResetCursor(ControlObject *pControl);
void           ControlObject_SetCursor(ControlObject *pControl, int64_t nIndex);
void           ControlObject_SetNULLCursor(ControlObject *pControl);
void           ControlObject_DeleteCursor(ControlObject *pControl); /* whole subtree */
int64_t        ControlObject_IncreaseCursor(ControlObject *pControl);
int64_t        ControlObject_DecreaseCursor(ControlObject *pControl);
int            ControlObject_EnableCursor(const ControlObject *pControl, int64_t nIndex);
int64_t        ControlObject_SetEnableCursor(ControlObject *pControl, int64_t nIndex, int bEnable);

/* ---- ControlButton -------------------------------------------------------- */

enum { /* CONTROLBUTTON.nState */
    CONTROLBUTTON_NORMAL   = 0,
    CONTROLBUTTON_PRESSED  = 1,
    CONTROLBUTTON_RELEASED = 2
};

typedef struct CONTROLBUTTON {      /* 0x78 bytes in the original */
    char                szText[32]; /* 0x00 */
    CONTROL_EXECUTEPROC fpExecute;  /* 0x20 */
    int                 nDrawType;  /* 0x28 which look UI_DrawButton* gives it */
    int64_t             nDrawID;    /* 0x30 text or image id, -1 = none */
    int64_t             nDrawSubID; /* 0x38 -1 = none */
    int64_t             nHotSpotX;  /* 0x40 draw offset */
    int64_t             nHotSpotY;  /* 0x48 */
    int64_t             nDrawW;     /* 0x50 draw size, not set by Create */
    int64_t             nDrawH;     /* 0x58 */
    CONTROL_DRAWPROC    fpDraw;     /* 0x60 */
    uint8_t             nState;     /* 0x68 CONTROLBUTTON_* */
    uint8_t             bOn;        /* 0x69 1 = usable (drawn normally) */
    ControlObject      *pScroll;    /* 0x70 the scroll area the button lies in, or NULL: drags
                                     * on the button then scroll that area */
} CONTROLBUTTON;

int64_t        ControlButton_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                       void *pParam2);
int64_t        ControlButton_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                              const TOUCHPOINT *pPoint, void *pParam);
CONTROL_EXECUTEPROC ControlButton_GetExecuteProc(const ControlObject *pControl);
ControlObject *ControlButton_Create(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute);
int            ControlButton_Delete(ControlObject *pControl);
void           ControlButton_SetText(ControlObject *pControl, const char *szText);
void           ControlButton_SetDrawType(ControlObject *pControl, int nDrawType);
void           ControlButton_SetDrawID(ControlObject *pControl, int64_t nDrawID);
int64_t        ControlButton_GetDrawID(const ControlObject *pControl);
void           ControlButton_SetDrawSubID(ControlObject *pControl, int64_t nDrawSubID);
int64_t        ControlButton_GetDrawSubID(const ControlObject *pControl);
void           ControlButton_SetHotSpot(ControlObject *pControl, int64_t nX, int64_t nY);
void           ControlButton_SetDrawSize(ControlObject *pControl, int64_t nW, int64_t nH);
void           ControlButton_SetState(ControlObject *pControl, int nState);
void           ControlButton_SetOn(ControlObject *pControl, int bOn);
void           ControlButton_SetScrollControl(ControlObject *pControl, ControlObject *pScroll);
CONTROL_DRAWPROC ControlButton_GetDrawProc(const ControlObject *pControl);
void           ControlButton_SetDrawProc(ControlObject *pControl, CONTROL_DRAWPROC fpDraw);
void           ControlButton_Draw(ControlObject *pControl);

/* ---- ControlItem: an inventory slot, 0x4a x 0x4a -------------------------- */

struct ITEM;

typedef struct CONTROLITEM { /* 0x10 bytes in the original */
    struct ITEM *pItem;      /* 0x00 NULL = empty slot */
    uint8_t      nState;     /* 0x08 */
    uint8_t      bFocus;     /* 0x09 */
    uint8_t      bMoving;    /* 0x0a being dragged */
    uint8_t      bOn;        /* 0x0b a dragged item is over it */
} CONTROLITEM;

int64_t        ControlItem_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                     void *pParam2);
ControlObject *ControlItem_Create(ControlObject *pParent, int64_t x, int64_t y,
                                  CONTROL_CONTROLPROC fpControlProc);
int            ControlItem_Delete(ControlObject *pControl);
void           ControlItem_SetItem(ControlObject *pControl, struct ITEM *pItem);
struct ITEM   *ControlItem_GetItem(const ControlObject *pControl);
/* The setters' names are misspelt in the original. */
void           ContorlItem_SetState(ControlObject *pControl, int nState);
int            ControlItem_GetState(const ControlObject *pControl);
void           ContorlItem_SetFocus(ControlObject *pControl, int bFocus);
int            ControlItem_GetFocus(const ControlObject *pControl);
void           ContorlItem_SetMoving(ControlObject *pControl, int bMoving);
int            ControlItem_GetMoving(const ControlObject *pControl);
void           ContorlItem_SetOn(ControlObject *pControl, int bOn);
int            ControlItem_GetOn(const ControlObject *pControl);
void           ControlItem_Draw(ControlObject *pControl);
void           ControlItem_DrawMovingItem(ControlObject *pControl, int x, int y);

/* ---- ControlSkill: a skill icon, 0x4b x 0x4b ------------------------------ */

enum { /* SKILLINFO.nFlags */
    SKILLINFO_VALID   = 0x80, /* the slot shows a skill */
    SKILLINFO_LEARNED = 0x40,
    SKILLINFO_MAXED   = 0x20, /* cannot be raised further now */
    SKILLINFO_CAN_LEARN = 8,  /* the hero has the points for the next level */
    SKILLINFO_SHORTCUT  = 4,  /* goes into the shortcut bar */
    SKILLINFO_HIGHEST   = 2   /* no level above this one; nothing reads it */
};

typedef struct SKILLINFO { /* 8 bytes in the original, as here */
    uint8_t  nFlags;       /* 0x00 SKILLINFO_* */
    uint8_t  unk_1;
    uint16_t nActID;       /* 0x02 ACTDATABASE row */
    uint8_t  nLevel;       /* 0x04 */
    uint8_t  nUsage;       /* 0x05 ACT.nUsage, on the page of the AI */
    uint8_t  nMaxLevel;    /* 0x06 of a mercenary's skill; 4 at first */
    uint8_t  nNextLevel;   /* 0x07 character level the next step needs */
} SKILLINFO;

typedef struct CONTROLSKILL {      /* 0x28 bytes in the original */
    SKILLINFO          *pSkillInfo; /* 0x00 filled by the skill screens */
    CONTROL_EXECUTEPROC fpExecute; /* 0x08 */
    CONTROL_DRAWPROC    fpDraw;    /* 0x10 */
    uint8_t             nState;    /* 0x18 */
    uint8_t             bFocus;    /* 0x19 */
    ControlObject      *pScroll;   /* 0x20 as in CONTROLBUTTON */
} CONTROLSKILL;

int64_t        ControlSkill_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                      void *pParam2);
int64_t        ControlSkill_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                             const TOUCHPOINT *pPoint, void *pParam);
CONTROL_EXECUTEPROC ControlSkill_GetExecuteProc(const ControlObject *pControl);
ControlObject *ControlSkill_Create(ControlObject *pParent, int64_t x, int64_t y,
                                   CONTROL_EXECUTEPROC fpExecute);
int            ControlSkill_Delete(ControlObject *pControl);
SKILLINFO     *ControlSkill_GetSkillInfo(const ControlObject *pControl);
CONTROL_DRAWPROC ControlSkill_GetDrawProc(const ControlObject *pControl);
void           ControlSkill_SetDrawProc(ControlObject *pControl, CONTROL_DRAWPROC fpDraw);
void           ContorlSkill_SetState(ControlObject *pControl, int nState); /* original typo */
int            ControlSkill_GetState(const ControlObject *pControl);
void           ControlSkill_SetScrollControl(ControlObject *pControl, ControlObject *pScroll);
void           ControlSkill_Draw(ControlObject *pControl);
void           ControlSkill_DrawMovingIcon(ControlObject *pControl);

/* ---- ControlScroll: a clipped area with drag and inertia ------------------ */

enum { /* CONTROLSCROLL.nDirection */
    CONTROLSCROLL_VERTICAL   = 1,
    CONTROLSCROLL_HORIZONTAL = 2
};

enum { /* CONTROLSCROLL.nState */
    CONTROLSCROLL_IDLE     = 0,
    CONTROLSCROLL_PRESSED  = 1, /* finger down, not moved far enough yet */
    CONTROLSCROLL_DRAGGING = 2,
    CONTROLSCROLL_INERTIA  = 3  /* released while moving, slows down by 1/10 a frame */
};

typedef struct CONTROLSCROLL {     /* 0xf0 bytes in the original */
    int8_t         nDirection;     /* 0x00 CONTROLSCROLL_VERTICAL / _HORIZONTAL */
    int64_t        nMaxPos;        /* 0x08 highest position (0); lowest is view - content */
    int64_t        nViewSize;      /* 0x10 size of the control along the direction */
    int64_t        nContentSize;   /* 0x18 it only scrolls when larger than the view */
    int64_t        nMaxStep;       /* 0x20 most pixels per frame */
    int64_t        nMinVariation;  /* 0x28 pixels before a press becomes a drag */
    int64_t        nLastTime;      /* 0x30 time of the last event */
    int64_t        nLastPos;       /* 0x38 touch coordinate of the last event */
    int64_t        nDelta;         /* 0x40 movement not yet processed */
    int64_t        nVelocity;      /* 0x48 */
    int64_t        nPos;           /* 0x50 offset of the content, 0 or negative */
    uint8_t        nState;         /* 0x58 CONTROLSCROLL_* */
    uint8_t        bProcessed;     /* 0x59 the last delta was used, take a new nLastPos */
    int64_t        nKeyPrev;       /* 0x68 key codes that scroll by nKeyStep */
    int64_t        nKeyNext;       /* 0x70 */
    int64_t        nKeyStep;       /* 0x78 */
    int64_t        nStepSize;      /* 0x80 size of one list row, for SetCurrentViewIndex */
    int64_t        nTotalSteps;    /* 0x88 rows in the content */
    int64_t        nViewSteps;     /* 0x90 rows in the view */
    int64_t        nViewIndex;     /* 0x98 first visible row */
    CONTROL_SCROLLDRAWPROC fpDraw; /* 0xa0 draws the content, clipped to the control */
    uint8_t        bBar;           /* 0xa8 draw a scroll bar */
    int64_t        nBarX;          /* 0xb0 relative to the control */
    int64_t        nBarY;          /* 0xb8 */
    int64_t        nBarLength;     /* 0xc0 */
    uint8_t        nBarDrawType;   /* 0xc8 UI_DrawScrollBar's type and argument */
    int64_t        nBarDrawArg;    /* 0xd0 */
    uint8_t        bKey;           /* 0xd8 keys were set */
    ControlObject *pTargetGroup;   /* 0xe0 group moved along with the position, or NULL */
    int8_t         nTextCtrlID;    /* 0xe8 TEXTCTRL2 inside; a press completes it. -1 = none */
} CONTROLSCROLL;

int64_t        ControlScroll_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                       void *pParam2);
int64_t        ControlScroll_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                              const TOUCHPOINT *pPoint, void *pParam);
void           ControlScroll_EventProcPressed(ControlObject *pControl, int64_t x, int64_t y);
void           ControlScroll_EventProcReleased(ControlObject *pControl, int64_t x, int64_t y);
void           ControlScroll_EventProcMovePointer(ControlObject *pControl, int64_t x, int64_t y);
ControlObject *ControlScroll_Create(ControlObject *pParent, int nDirection,
                                    CONTROL_SCROLLDRAWPROC fpDraw);
int            ControlScroll_Delete(ControlObject *pControl);
void           ControlScroll_SetOption(ControlObject *pControl, int64_t nContentSize,
                                       int64_t nMaxStep);
void           ControlScroll_SetMinVariation(ControlObject *pControl, int64_t nMinVariation);
void           ControlScroll_SetKey(ControlObject *pControl, int64_t nKeyPrev, int64_t nKeyNext);
void           ControlScroll_SetKeyStepVariation(ControlObject *pControl, int64_t nKeyStep);
void           ControlScroll_SetStepVariation(ControlObject *pControl, int64_t nStepSize);
void           ControlScroll_SetCurrentViewIndex(ControlObject *pControl, int64_t nIndex);
void           ControlScroll_SetBarData(ControlObject *pControl, int64_t nX, int64_t nY,
                                        int64_t nLength);
void           ControlScroll_SetBarDrawType(ControlObject *pControl, int nType, int64_t nArg);
void           ControlScroll_SetTargetGroup(ControlObject *pControl, ControlObject *pGroup);
void           ControlScroll_SetTextCtrlID(ControlObject *pControl, int nTextCtrlID);
int            ControlScroll_GetTextCtrlID(const ControlObject *pControl);
int            ControlScroll_IsRun(const ControlObject *pControl);
int            ControlScroll_GetState(const ControlObject *pControl);
void           ControlScroll_ResetResultPoint(ControlObject *pControl);
void           ControlScroll_TextCtrlProc(ControlObject *pControl);
void           ControlScroll_Process(ControlObject *pControl); /* once per frame */
void           ControlScroll_KeyEvent(ControlObject *pControl, int64_t nKeyCode);
void           ControlScroll_Scroll(ControlObject *pControl, int64_t nDirection); /* 0 up, 1 down */
void           ControlScroll_Draw(ControlObject *pControl);

#ifdef __cplusplus
}
#endif
#endif
