/* evtlist.h - the list of buttons with wrapped texts that UINpc and UIChoice
 * have in common, and what their windows share. The original has all of it twice;
 * the EVTLIST_/EVTWINDOW_ names are invented. */
#ifndef INOTIA_GAME_EVENT_EVTLIST_H
#define INOTIA_GAME_EVENT_EVTLIST_H

#include <stdint.h>

#include "game/ui/control.h"
#include "game/ui/textctrl.h"
#include "game/ui/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EVTLIST_MAX     32
#define EVTWINDOW_WIDTH  0x1ce
#define EVTWINDOW_HEIGHT 0x1a7
#define EVTWINDOW_WIDE   0x2d8 /* PORT */
#define EVTWINDOW_COLOR  0xff9ecbe2u /* of the texts, 0xAABBGGRR */

typedef struct EVTLIST {
    ControlObject  *pScroll;
    ControlObject  *pGroup; /* the content: the buttons are its children */
    ControlObject  *apButton[EVTLIST_MAX];
    UI_BUTTON_NODE  aNode[EVTLIST_MAX];
    UI_BUTTON_GRAPH graph;
    X_TEXTCTRL     *pText;  /* one for each button */
    int             nCount;
    int64_t         nHeight;
    int64_t         nWidth;   /* PORT: of a button; the original has one width only */
    uint8_t         bPressed; /* a key was pressed in this window */
} EVTLIST;

/* The window in the middle of the screen, nY below it */
ControlObject *EVTWINDOW_Create(ControlObject *pParent, int64_t nY);
/* PORT: gives it another size, in the middle again */
void EVTWINDOW_Resize(ControlObject *pWindow, int64_t nY, int64_t nWidth, int64_t nHeight);
void EVTWINDOW_DrawLine(const ControlObject *pWindow, int y); /* below the text */
/* The scene behind a window: the game, darkened; drawn once, then kept */
void EVTWINDOW_DrawBackground(void);

void EVTLIST_Create(EVTLIST *pList, ControlObject *pWindow, CONTROL_SCROLLDRAWPROC fpDraw);
void EVTLIST_AddButtons(EVTLIST *pList, const char *const *pszText, int nCount, CONTROL_EXECUTEPROC fpExecute,
                        CONTROL_DRAWPROC fpDraw, UI_BUTTON_NODEPROC fpSelect, UI_BUTTON_NODEPROC fpDeselect);
/* PORT: the height of a window in which nothing of the list, from nY on, is hidden */
int64_t EVTLIST_GetWindowHeight(const EVTLIST *pList, int64_t nY);
void EVTLIST_Place(EVTLIST *pList, int64_t nY);
void EVTLIST_InitGraph(EVTLIST *pList); /* and selects the first */
void EVTLIST_DestroyText(EVTLIST *pList);
void EVTLIST_ForgetGraph(EVTLIST *pList);
void EVTLIST_DrawButtons(const EVTLIST *pList);
void EVTLIST_DrawButton(EVTLIST *pList, const ControlObject *pButton, int nIcon);
void EVTLIST_DrawCursor(const EVTLIST *pList);
void EVTLIST_PressKey(EVTLIST *pList);
void EVTLIST_ReleaseKey(EVTLIST *pList);
void EVTLIST_Select(EVTLIST *pList, UI_BUTTON_NODE *pNode);
void EVTLIST_Deselect(UI_BUTTON_NODE *pNode);
void EVTLIST_AdjustScroll(CONTROLSCROLL *pScroll, const ControlObject *pScrollControl,
                          const ControlObject *pControl);
void EVTLIST_SetScroll(CONTROLSCROLL *pScroll, int64_t nPos);

#ifdef __cplusplus
}
#endif
#endif
