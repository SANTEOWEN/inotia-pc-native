/* ui.h - UI_*: drawing helpers and small services every screen uses; button
 * graphs for keyboard navigation; GameUIStack_*; SCROLLTEXT_*.
 *
 * Two families of drawing functions: the GRPX ones (textures, colours are
 * 0xAARRGGBB) and the older GRP ones (software frame buffer, colours are
 * screen pixel values as in COLOR_nValue). */
#ifndef INOTIA_GAME_UI_UI_H
#define INOTIA_GAME_UI_UI_H

#include "game/core/spr.h"
#include "game/sgl/grpx.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- UI services ---------------------------------------------------------- */
void UI_SetRefreshLCDFlag(int bRefresh);
int  UI_GetRefreshLCDFlag(void);

/* A plain group: a rectangle that takes no control events itself. */
ControlObject *UI_CreateGroupBaseControl(ControlObject *pParent, int64_t x, int64_t y, int64_t w,
                                         int64_t h);
int     UI_IsCursor(const ControlObject *pControl); /* selected in its parent? */
int64_t UI_GetChildIndex(const ControlObject *pControl, ControlObject *pParent); /* or -1 */

/* Popups are opened and closed between two frames, from a queue. */
enum {
    UIPOPUPPROCESS_PUSH      = 1, /* open popup nID (POPUP_SC_*) */
    UIPOPUPPROCESS_PUSH_DRAW = 2, /* ... and draw it at once */
    UIPOPUPPROCESS_POP       = 3,
    UIPOPUPPROCESS_CLEAR     = 4  /* close all */
};
void UI_PopupProcessCreate(void);
void UI_PopupProcessDestroy(void);
int  UI_PopupProcess(void); /* runs the queue; 1 = there was something */
void UI_SetPopupProcessInfo(int64_t nCommand, int64_t nID);

/* Which IMGSYS image holds button set nIndex (0..4) in the current language */
int64_t UI_GetButtonImgGroup(int64_t nIndex);
void    UI_SetButtonImgGroup(int64_t nIndex, int64_t nImage);
void    UI_IDDeletePopup(void); /* "delete the account?" */

/* ---- GRPX drawing --------------------------------------------------------- */
int64_t UI_GetTextHeight(int64_t nLines, int64_t nSpacing, int nFont);
/* nType 0 = blue bar, 3 = a grey track without a knob, others draw nothing;
 * nArg is not used */
void UI_DrawScrollBar(int x, int64_t y, int64_t nLength, int64_t nPos, int64_t nContent,
                      int64_t nView, int64_t nType, int64_t nArg);
void UI_DrawRect(const ControlObject *pControl, int nColor);
void UI_FillRect(const ControlObject *pControl, int nColor);
void UI_DrawBorderRect(int x, int y, int64_t w, int64_t h); /* window frame */
void UI_DrawBorderFrame(int x, int y, int64_t w, int64_t h); /* PORT: without its dark filling */
void UI_FillBorderRect(int x, int y, int w, int h);         /* filled blue-grey */
void UI_FillRoundRect(int x, int y, int w, int h, int nAlpha);  /* grey */
void UI_FillRoundRect2(int x, int y, int w, int h, int nAlpha); /* brown */
/* PORT: plain shapes with smooth edges, not in the original. The corners are round; from
 * nCut to the right nothing is drawn (w: the whole); it blends from nTop at the upper to
 * nBottom at the lower edge; colours 0xRRGGBB, nAlpha 0..100 */
void UI_FillSmoothRect(int x, int y, int w, int h, int nRadius, int nCut, unsigned nTop, unsigned nBottom,
                       int nAlpha);
void UI_DrawChevron(int x, int y, int nHeight, int nThick, int bRight, unsigned nRGB, int nAlpha); /* x, y: centre */
void UI_DrawTextBackground(int x, int y, int w);            /* brown strip, 34 high */
void UI_DrawHDotLine(int64_t x, int y, int64_t w, int nColor);
/* One line, or wrapped to nWidth and centred vertically on it; nAlign 2 = the
 * single line is centred; nColor is 0xAABBGGRR */
void UI_DrawStringInWidthWithFont(const char *szText, int64_t x, int y, int64_t nWidth, int nFont,
                                  int nTextFont, int64_t nAlign, unsigned nColor);

/* ---- GRP drawing ---------------------------------------------------------- */
void UI_DrawString(const char *szText, int64_t x, int64_t y, int64_t nColor);
void UI_DrawNo(int64_t nNumber, int64_t x, int64_t y, int64_t nColor);
void UI_DrawStringHAlign(const char *szText, int64_t x, int64_t y, int64_t nColor, int64_t nAlign);
void UI_DrawNoHAlign(int64_t nNumber, int64_t x, int64_t y, int64_t nColor, int64_t nAlign);
void UI_DrawNoPercent(int64_t nPermille, int64_t x, int64_t y, int64_t nColor, int64_t nAlign);
void UI_DrawSelectedControl(int64_t nColor);
void UI_DrawCursorControl(const ControlObject *pParent, int64_t nColor);
void UI_DrawHDotLineIno3(int64_t x, int y, int64_t w, int64_t nColor);
void UI_DrawHDotLineIno3Quest(int64_t x, int y);
/* bars 1..5 pixels high */
void UI_DrawHP(int x, int y, int64_t w, int64_t h, int64_t nValue, int64_t nMax);
void UI_DrawMP(int x, int y, int64_t w, int64_t h, int64_t nValue, int64_t nMax);
void UI_DrawExp(int x, int y, int64_t w, int64_t nValue, int64_t nMax);
void UI_DrawLeftGaugeV(int x, int y, int w, int h, int nValue, int nMax, int nColor);
void UI_DrawLeftGauge(int x, int y, int w, int h, int nValue, int nMax, int nColor);
void UI_DrawEmptyGauge(int x, int y, int w, int h, int nValue, int nMax, int nColor);
/* aDigit: the sprites of 0..9 */
void UI_DrawNumber(int nNumber, int x, int y, int nAlign, const SPR aDigit[10]);
int  UI_DrawTextOnCenter(const char *szText, int nWidth, int nExtraH); /* the height */
void UI_DrawBorderText(int x, int y, const char *szText, int64_t nColor, int64_t nBorderColor,
                       int nBorder);
void UI_DrawCrossRect(int x, int y, int w, int h);
void UI_FillCrossRect(int x, int y, int w, int h);
void UI_DrawBalloonRect(int x, int y, int w, int h);
void UI_DrawRectPoint(int x, int y, int w, int h);
void UI_DrawSolidCrossRect(int x, int y, int w, int h);
void UI_DrawTextButton(const char *szText, int x, int y, int nAlign, int bFocus, unsigned nTextColor,
                       unsigned nBackColor);
void UI_DrawTextImgButton(int nType, int nSprite, int x, int y, int bFocus);
void UI_DrawItemFocus(int x, int y, int w, int h);
void UI_DrawNormalSlotFocus(int x, int y, int w, int h);
int  UI_GetInfoStateSpriteID(void); /* -1 */
void UI_DrawAttributeGauage(int x, int y, int nSymbol, int nNumber, int nValue, int nMax,
                            unsigned nColor);
void UI_FillScreenOutline(int x, int y, int w, int h);
void UI_DrawStringBackground(const char *szText, int x, int y, int nAlign, int nColor,
                             int nBackColor);
void UI_DrawOptionText(const char *szText, int x, int y, int bSelected, int bFocus);
void UI_DrawMainPaperBox(int nSprite, int x, int y, int w, int h);
void UI_DrawPageDirection(int nPage, int nPageCount, int x, int y);
void UI_DrawProcessing(int bLogo);
void UI_DrawOutlineString(const char *szText, int x, int y, int nAlign, int nColor,
                          int nOutlineColor);
/* empty in the original; their parameters are not known */
void UI_DrawPaperBox(void);
void UI_DrawGameMenuContentBox(void);
void UI_DrawButtonEx(void);
void UI_DrawDirectionButton(void);
void UI_DrawCenterPaperBox(void);
void UI_DrawPaperStripDecoration(void);
void UI_DrawPaperNameTag(void);
void UI_DrawNetBox(void);

/* ---- SCROLLTEXT: one line that runs through when it is too wide ----------- */
typedef struct SCROLLTEXT { /* 0x128 bytes in the original */
    uint8_t  nWait;       /* 0x00 frames before it starts to run */
    uint8_t  nWaitCount;  /* 0x01 */
    uint8_t  nStep;       /* 0x02 pixels a frame */
    int16_t  nOffset;     /* 0x04 */
    uint16_t nTextWidth;  /* 0x06 */
    uint16_t nX;          /* 0x08 */
    uint16_t nY;          /* 0x0a */
    uint16_t nWidth;      /* 0x0c */
    char     szText[256]; /* 0x0e */
    int64_t  nColor;      /* 0x110 */
    void    *pTarget;     /* 0x118 the character named by SCROLLTEXT_SetTarget */
    int      nAlign;      /* 0x120 of a text that fits: GRPX_ALIGN_* */
} SCROLLTEXT;

void SCROLLTEXT_Initialize(SCROLLTEXT *pText);
void SCROLLTEXT_Process(SCROLLTEXT *pText);
void SCROLLTEXT_Draw(SCROLLTEXT *pText); /* also moves it */

extern uint16_t   UI_nNetBoxFrameW;
extern uint16_t   UI_nNetBoxFrameH;
extern int16_t    UI_nNetBoxFrameX;
extern int16_t    UI_nNetBoxFrameY;
extern SCROLLTEXT UI_NetBoxScrollText;
extern int        UI_nNetTimer; /* frames of UI_DrawProcessing */
void UI_SetNetBoxFrame(int nHeight);
void UI_SetNetBoxTitle(const char *szTitle);

/* ---- button graphs --------------------------------------------------------
 * Buttons linked in four directions for the arrow keys. The graph keeps the
 * selected node; pressing it is a simulated touch in the control's middle. */
typedef struct UI_BUTTON_NODE UI_BUTTON_NODE;
struct UI_BUTTON_NODE {          /* 0x28 bytes in the original */
    UI_BUTTON_NODE *pLeft;       /* 0x00 */
    UI_BUTTON_NODE *pRight;      /* 0x08 */
    UI_BUTTON_NODE *pUp;         /* 0x10 */
    UI_BUTTON_NODE *pDown;       /* 0x18 */
    ControlObject  *pControl;    /* 0x20 */
};

typedef void (*UI_BUTTON_NODEPROC)(UI_BUTTON_NODE *pNode);

typedef struct UI_BUTTON_GRAPH { /* 0x18 bytes in the original */
    UI_BUTTON_NODE    *pCurrent;     /* 0x00 */
    UI_BUTTON_NODEPROC fpOnSelect;   /* 0x08 */
    UI_BUTTON_NODEPROC fpOnDeselect; /* 0x10 */
} UI_BUTTON_GRAPH;

typedef void (*UI_BUTTON_GRAPHMOVE)(UI_BUTTON_GRAPH *pGraph);

void UI_BUTTON_GRAPH_MoveLeft(UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_MoveRight(UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_MoveUp(UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_MoveDown(UI_BUTTON_GRAPH *pGraph);
/* Repeats fpMove until an active control is reached, or stays. */
void UI_BUTTON_GRAPH_MoveSkipInactive(UI_BUTTON_GRAPH *pGraph, UI_BUTTON_GRAPHMOVE fpMove);
void UI_BUTTON_GRAPH_PressSelectedObject(const UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_ReleaseSelectedObject(const UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_GRAPH_MoveSelectedObject(const UI_BUTTON_GRAPH *pGraph);
void UI_BUTTON_NODE_PressNode(const UI_BUTTON_NODE *pNode);
void UI_BUTTON_NODE_ReleaseNode(const UI_BUTTON_NODE *pNode);
void UI_BUTTON_NODE_MoveNode(const UI_BUTTON_NODE *pNode);
void UI_BUTTON_NODE_LinkNodeUpDown(UI_BUTTON_NODE *pUpper, UI_BUTTON_NODE *pLower);
void UI_BUTTON_NODE_LinkNodeLeftRight(UI_BUTTON_NODE *pLeft, UI_BUTTON_NODE *pRight);
/* One direction only: from pNode, the arrow leads to pTarget. */
void UI_BUTTON_NODE_LinkNodeToUp(UI_BUTTON_NODE *pTarget, UI_BUTTON_NODE *pNode);
void UI_BUTTON_NODE_LinkNodeToDown(UI_BUTTON_NODE *pNode, UI_BUTTON_NODE *pTarget);
void UI_BUTTON_NODE_LinkNodeToLeft(UI_BUTTON_NODE *pTarget, UI_BUTTON_NODE *pNode);
void UI_BUTTON_NODE_LinkNodeToRight(UI_BUTTON_NODE *pNode, UI_BUTTON_NODE *pTarget);

/* ---- GameUIStack: controls of which only the top one is active ------------ */
ControlObject *GameUIStack_Create(int64_t nID, int64_t nDepth); /* NULL when nID exists */
int64_t        GameUIStack_Push(ControlObject *pControl); /* ID of the old top, or -1 */
/* Deletes the top if its ID is nID (or nID < 0); the ID of the new top, or -1. */
int64_t        GameUIStack_Pop(int64_t nID);
ControlObject *GameUIStack_GetTop(void);
void           GameUIStack_Destroy(void);

/* ---- the "please wait" spinner of the platform ---------------------------- */
int  OpenActivity(void);
void CloseActivity(void);

#ifdef __cplusplus
}
#endif
#endif
