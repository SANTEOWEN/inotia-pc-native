/* uihelp.c - UIHelp_*: see uihelp.h. On the left the HELPTEXTBASE rows, on the right
 * two pictures with captions for the first two and the texts of the others. */
#include "game/shop/uihelp.h"

#include <string.h>

#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/menu/menu.h"
#include "game/shop/shopui.h"
#include "game/sys/checktime.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/textctrl.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uiporting.h"

#define IMAGE_PAGE1    0x5c
#define IMAGE_PAGE2    0x5d
#define IMAGE_PARTS    0x5e /* the right edge of both and the frame of the captions */
#define IMAGE_CURSOR   0x10
#define NODE_MAX       16
#define PAD_COUNT      10
#define PAD_LAST       7 /* the last one the time stops at */
#define MENU_COUNT     4
#define SHOW_TIME      2000 /* ms */
#define HELP_LISTED    8 /* HELPTEXTBASE nFlags */
#define HELP_BACKUP    35579 /* nTitleText of the page about the backup on the server. PORT: offline, not listed */
#define LIST_WIDTH     0x103
#define LIST_HEIGHT    0x38
#define LIST_STEP      0x40
#define TEXT_WIDTH     0x225
#define CAPTION_WIDTH  0x15e
#define COLOR_TEXT     0xff9ecbe2 /* 0xAABBGGRR */
#define COLOR_CAPTION  0xff003355

enum { /* where a caption is, seen from the thing it explains (names invented) */
    CAPTION_BELOW       = 0,
    CAPTION_ABOVE       = 1,
    CAPTION_BELOW_LEFT  = 2,
    CAPTION_ABOVE_LEFT  = 3
};

typedef struct CAPTION {
    uint8_t nText; /* SYMBOLBASE row */
    int16_t nX;    /* the tip, for a picture at 0x15e, 0x94 */
    int16_t nY;
    uint8_t nPlace; /* CAPTION_* */
} CAPTION;

uint8_t UIHelp_ui8State;                 /* 0x2e36d8 */
static int64_t        s_nNextTime;       /* 0x2e36e0 when the next caption comes */
static ControlObject *s_pPadGroup;       /* 0x2e36e8 */
static ControlObject *s_pMenuGroup;      /* 0x2e36f0 */
static ControlObject *s_pTextScroll;     /* 0x2e36f8 */
static ControlObject *s_pMain;           /* 0x2e3700 */
static int64_t        s_nCount;          /* 0x2e3708 */
static int64_t       *s_pRow;            /* 0x2e3710 the HELPTEXTBASE rows listed */
static int64_t        s_nLast;           /* 0x2e3718 */
static ControlObject *s_pListScroll;     /* 0x2e3720 */
static ControlObject *s_pListGroup;      /* 0x2e3728 */
static ControlObject **s_ppButton;       /* 0x2e3730 */
static UI_BUTTON_NODE s_aNode[NODE_MAX]; /* 0x2e3738 */
static X_TEXTCTRL     s_Text;            /* 0x2e3a28 */
static int64_t        s_nSelected;       /* 0x2e4220 */
static UI_BUTTON_GRAPH s_Graph;          /* 0x2e4228 */

/* 0x15d5ec size 176 */
void UIHelp_SetState(int64_t nState)
{
    UIHelp_ui8State = (uint8_t)nState;
    if (nState == UIHELP_CONTROLS || nState == UIHELP_GAMEMENU) {
        s_nNextTime = CHECKTIME_nCurrentTime + SHOW_TIME;
        ControlObject_SetCursor(nState == UIHELP_CONTROLS ? s_pPadGroup : s_pMenuGroup, 0);
    }
    ControlObject_SetActive(s_pPadGroup, nState == UIHELP_CONTROLS);
    ControlObject_SetActive(s_pMenuGroup, nState == UIHELP_GAMEMENU);
    ControlObject_SetActive(s_pTextScroll, nState != UIHELP_CONTROLS && nState != UIHELP_GAMEMENU);
}

/* ---- the list ----------------------------------------------------------------- */

/* 0x15dbf0 size 88 */
static void UIHelp_MenuListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    int i;

    (void)pControl;
    (void)nPosition;
    for (i = 0; i < ControlObject_GetCount(s_pListGroup); i++)
        ControlButton_Draw(s_ppButton[i]);
}

/* 0x15dc48 size 600: a 17th row (0x10) would show nothing; there are 16. PORT: the
 * last one, "Terms & Policies", opened the publisher's web page (CallUseAgreement);
 * here only the empty page comes */
static int64_t UIHelp_ButtonMenuListExe(ControlObject *pControl)
{
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pListGroup);

    SOUNDSYSTEM_Play(2);
    if (nIndex == 0x10) {
        UIHelp_SetState(UIHELP_NOTHING);
    } else if (nIndex == 0) {
        UIHelp_SetState(UIHELP_CONTROLS);
    } else if (nIndex == 1) {
        UIHelp_SetState(UIHELP_GAMEMENU);
    } else if (nIndex > 0) {
        UIHelp_SetState(UIHELP_TEXT);
        if (nIndex == s_nLast)
            X_TEXTCTRL_SetTextControl(&s_Text, " ", 0, GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
        else
            X_TEXTCTRL_SetTextControl(&s_Text, MEMORYTEXT_GetText(HELPTEXTBASE_GET(s_pRow[nIndex])->nBodyText),
                                      TEXT_WIDTH, GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
        ControlScroll_SetOption(s_pTextScroll, s_Text.nHeight, GRPX_GetFontHeight(1));
        ControlScroll_ResetResultPoint(s_pTextScroll);
    }
    s_nSelected = nIndex;
    return 1;
}

static void DrawListCursor(const UIRECT *pRect)
{
    const int x = (int)pRect->nX;
    const int y = (int)pRect->nY;
    const int w = (int)pRect->nW;

    MENU_DrawLoc(IMAGE_CURSOR, 0x1c, x, y, GRPX_ALIGN_LEFT, 2);
    MENU_DrawLoc(IMAGE_CURSOR, 0x1d, x + w - 0x14, y, GRPX_ALIGN_LEFT, 2);
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_CURSOR), x + 0x14, y, 2, 200, w - 0x28, 9, 0, 0, GRPX_ALIGN_LEFT, 2, 0);
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_CURSOR), x + 0x14, y + (int)pRect->nH - 9, 2, 200, w - 0x28, 9, 0, 0,
                    GRPX_ALIGN_LEFT, 2, 0);
}

/* 0x15dea0 size 544 */
static void UIHelp_ButtonMenuListDraw(ControlObject *pControl)
{
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pListGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;

    if (nIndex < 0)
        return;
    if (nIndex == s_nSelected)
        UI_FillRoundRect2(x + 4, y + 4, (int)rect.nW - 8, (int)rect.nH - 8, 0x5a);
    else
        UI_FillRoundRect(x + 4, y + 4, (int)rect.nW - 8, (int)rect.nH - 8, 0x32);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(HELPTEXTBASE_GET(s_pRow[nIndex])->nTitleText), x + 10, y + 0xd,
                            GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pControl))
        DrawListCursor(&rect);
}

/* ---- the captions ---------------------------------------------------------------- */

/* A strip of one of the frame's edges, which are 0x144 long at most */
static void DrawCaptionEdge(int x, int y, int nSrcY, int w)
{
    if (w > 0x144) {
        GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_PARTS), x, y, 0x9c, nSrcY, 0x144, 0x1b, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
        x += 0x144;
        w -= 0x144;
    }
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_PARTS), x, y, 0x9c, nSrcY, w, 0x1b, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
}

/* 0x15e8f0 size 1336: nX, nY is the tip. PORT: an unknown nPlace had no position */
static void UIHelp_DrawInfoPopup(int nText, int nX, int nY, unsigned nPlace)
{
    static const uint8_t aTip[4] = { 6, 7, 6, 7 }; /* 0xad900 */
    const char *szText = MEMORYTEXT_GetText(SYMBOLBASE_GET(nText)->nText);
    X_TEXTCTRL text;
    int x, y, w, h, i;

    if (nPlace > CAPTION_ABOVE_LEFT)
        return;
    X_TEXTCTRL_InitTextControl(&text);
    X_TEXTCTRL_SetTextControl(&text, szText, CAPTION_WIDTH, GRPX_ALIGN_LEFT, 0, COLOR_CAPTION);
    w = text.nLineCount < 2 ? GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 0) : CAPTION_WIDTH;
    h = text.nHeight;
    x = nPlace >= CAPTION_BELOW_LEFT ? nX - w - 12 : nX - 15;
    y = nPlace == CAPTION_ABOVE || nPlace == CAPTION_ABOVE_LEFT ? nY - h - 0x23 : nY + 10;

    MENU_DrawLoc(IMAGE_PARTS, 2, x, y, GRPX_ALIGN_LEFT, 1);
    DrawCaptionEdge(x + 0x1b, y, 2, w);
    MENU_DrawLoc(IMAGE_PARTS, 4, x + w + 0x1b, y, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_PARTS, 9, x, y + h + 0x11, GRPX_ALIGN_LEFT, 1);
    DrawCaptionEdge(x + 0x1b, y + h + 0x11, 0x3b, w);
    MENU_DrawLoc(IMAGE_PARTS, 0xb, x + w + 0x1b, y + h + 0x11, GRPX_ALIGN_LEFT, 1);
    for (i = 0; i < h - 10; i += 0x18) { /* PORT: a last piece of no height is left out */
        const int nPiece = h - 10 - i < 0x18 ? h - 10 - i : 0x18;

        GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_PARTS), x, y + i + 0x1b, 0x7e, 0x20, 0x1b, nPiece, 0, 0,
                        GRPX_ALIGN_LEFT, 1, 0);
        GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_PARTS), x + w + 0x1b, y + i + 0x1b, 0x1e3, 0x20, 0x1b, nPiece, 0, 0,
                        GRPX_ALIGN_LEFT, 1, 0);
    }
    GRPX_FillRectRGBAlpha(x + 0x1b, y + 0x1b, w, h - 10, 0xfc, 0x91, 6, 100);
    MENU_DrawLoc(IMAGE_PARTS, aTip[nPlace], nX, nY, GRPX_ALIGN_LEFT, 1);
    X_TEXTCTRL_DrawTextControl(&text, x + 0x1b, y + 0x16);
    X_TEXTCTRL_DestroyTextControl(&text);
}

static void DrawCaption(const CAPTION *pCaption, const ControlObject *pGroup)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pGroup);

    UIHelp_DrawInfoPopup(pCaption->nText, pCaption->nX + (int)rect.nX - 0x15e, pCaption->nY + (int)rect.nY - 0x94,
                         pCaption->nPlace);
}

/* 0x15e0c0, 0x15e1d0, both size 52: UIHelp_ButtonControlPadExe, UIHelp_ButtonGameMenuExe.
 * A touch on a part of the picture explains that part */
static int64_t UIHelp_ButtonControlPadExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    s_nNextTime = CHECKTIME_nCurrentTime + SHOW_TIME;
    return 1;
}

/* 0x15e0f4 size 220: the last two buttons have the caption of the seventh */
static void UIHelp_ButtonControlPadDraw(ControlObject *pControl)
{
    static const CAPTION aCaption[] = { /* 0xb3398, 0xb33d8 */
        { 164, 356, 396, CAPTION_ABOVE },      { 165, 356, 379, CAPTION_BELOW },
        { 166, 356, 226, CAPTION_BELOW },      { 160, 548, 194, CAPTION_BELOW },
        { 161, 884, 305, CAPTION_BELOW_LEFT }, { 171, 884, 364, CAPTION_BELOW_LEFT },
        { 163, 884, 390, CAPTION_ABOVE_LEFT }, { 162, 884, 450, CAPTION_ABOVE_LEFT }
    };
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pPadGroup);

    if (nIndex >= 0)
        DrawCaption(&aCaption[nIndex < 8 ? nIndex : 6], s_pPadGroup);
}

/* 0x15e204 size 180 */
static void UIHelp_ButtonGameMenuDraw(ControlObject *pControl)
{
    static const CAPTION aCaption[MENU_COUNT] = { /* 0xaded8, 0xb3458 */
        { 167, 356, 198, CAPTION_BELOW }, { 168, 866, 198, CAPTION_BELOW_LEFT },
        { 169, 356, 476, CAPTION_BELOW }, { 170, 494, 476, CAPTION_BELOW }
    };
    const int64_t nIndex = UI_GetChildIndex(pControl, s_pMenuGroup);

    if (nIndex >= 0 && nIndex < MENU_COUNT)
        DrawCaption(&aCaption[nIndex], s_pMenuGroup);
}

/* 0x15e2b8 size 100 */
static void UIHelp_TextScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    X_TEXTCTRL_DrawTextControl(&s_Text, (int)rect.nX, (int)(rect.nY + nPosition));
}

/* ---- the controls ------------------------------------------------------------------- */

/* 0x15f0d8 size 260: UIHelp_OnEnterNode is SHOPUI's and the scrolling of the list */
static void UIHelp_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    SHOPUI_OnEnterNode(pNode);
    if (pNode != NULL && pNode->pControl != NULL)
        SHOPUI_AdjustScrollPosition(s_pListScroll, pNode->pControl);
}

static void UIHelp_InitGraph(void)
{
    int i;

    s_Graph.pCurrent = &s_aNode[0];
    s_Graph.fpOnSelect = UIHelp_OnEnterNode;
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode;
    for (i = 0; i < NODE_MAX; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[i], &s_aNode[(i + 1) % NODE_MAX]);
    UIHelp_OnEnterNode(s_Graph.pCurrent);
}

static void CreateParts(ControlObject *pGroup, const int16_t (*pRect)[4], int nCount, CONTROL_DRAWPROC fpDraw)
{
    for (; nCount-- > 0; pRect++) {
        ControlObject *pButton = ControlButton_Create(pGroup, UIHelp_ButtonControlPadExe);

        ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(pButton, (*pRect)[0], (*pRect)[1], (*pRect)[2], (*pRect)[3]);
        ControlButton_SetDrawProc(pButton, fpDraw);
    }
}

/* 0x15d69c size 1364 */
ControlObject *UIHelp_CreateMainControl(ControlObject *pParent)
{
    static const int16_t aPad[PAD_COUNT][4] = { /* 0xb3258 */
        { 1, 252, 144, 148 },   { 1, 104, 55, 141 },   { 1, 1, 82, 91 },      { 189, 1, 191, 59 },
        { 466, 1, 99, 174 },    { 515, 183, 50, 47 },  { 463, 238, 102, 58 }, { 466, 304, 99, 96 },
        { 407, 238, 56, 162 },  { 261, 343, 146, 57 }
    };
    static const int16_t aMenu[MENU_COUNT][4] = {
        { 1, 1, 0x37, 0x3e }, { 0x3b, 1, 0x1f0, 0x3e }, { 1, 0x65, 0x3e, 0xf1 }, { 0x43, 0x4d, 0x1f2, 0x11a }
    };
    const UIRECT rect = ControlObject_GetRelativeRect(pParent);
    int64_t nHeight;
    int i;

    s_pMain = UI_CreateGroupBaseControl(pParent, 0, 0, rect.nW, rect.nH);
    s_nCount = 0;
    s_pRow = (int64_t *)MEM_Malloc((HELPTEXTBASE_nRecordCount + 1u) * sizeof(int64_t));
    for (i = 0; i < HELPTEXTBASE_nRecordCount; i++) {
        if ((HELPTEXTBASE_GET(i)->nFlags & HELP_LISTED) && HELPTEXTBASE_GET(i)->nTitleText != HELP_BACKUP)
            s_pRow[s_nCount++] = i;
    }
    s_nLast = s_nCount - 1;

    s_pListScroll = ControlScroll_Create(s_pMain, CONTROLSCROLL_VERTICAL, UIHelp_MenuListScrollDraw);
    ControlObject_SetRect(s_pListScroll, 0x2f, 0x1b, LIST_WIDTH, 0x178);
    ControlScroll_SetBarData(s_pListScroll, 0x109, 2, 0x174);
    ControlScroll_SetBarDrawType(s_pListScroll, 0, 0);
    nHeight = s_nCount * LIST_STEP - (LIST_STEP - LIST_HEIGHT);
    s_pListGroup = UI_CreateGroupBaseControl(s_pListScroll, 0, 0, LIST_WIDTH, nHeight);
    ControlScroll_SetOption(s_pListScroll, nHeight, LIST_HEIGHT);
    ControlScroll_SetMinVariation(s_pListScroll, 12);
    ControlScroll_SetTargetGroup(s_pListScroll, s_pListGroup);
    s_ppButton = (ControlObject **)MEM_Malloc((size_t)(s_nCount + 1) * sizeof *s_ppButton);
    for (i = 0; i < s_nCount; i++) {
        s_ppButton[i] = ControlButton_Create(s_pListGroup, UIHelp_ButtonMenuListExe);
        ControlObject_SetControlEventCallType(s_ppButton[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_ppButton[i], 0, (int64_t)i * LIST_STEP, LIST_WIDTH, LIST_HEIGHT);
        ControlButton_SetDrawProc(s_ppButton[i], UIHelp_ButtonMenuListDraw);
        ControlButton_SetScrollControl(s_ppButton[i], s_pListScroll);
        if (i < NODE_MAX) /* PORT: not checked */
            s_aNode[i].pControl = s_ppButton[i];
    }

    s_pPadGroup = UI_CreateGroupBaseControl(s_pMain, 0x15e, 0xf, 0x237, 0x191);
    CreateParts(s_pPadGroup, aPad, PAD_COUNT, UIHelp_ButtonControlPadDraw);
    s_pMenuGroup = UI_CreateGroupBaseControl(s_pMain, 0x15e, 0xf, 0x237, 0x191);
    CreateParts(s_pMenuGroup, aMenu, MENU_COUNT, UIHelp_ButtonGameMenuDraw);

    s_pTextScroll = ControlScroll_Create(s_pMain, CONTROLSCROLL_VERTICAL, UIHelp_TextScrollDraw);
    ControlObject_SetRect(s_pTextScroll, 0x167, 0x18, TEXT_WIDTH, 0x17f);
    ControlScroll_SetBarData(s_pTextScroll, 0x229, 2, 0x17b);
    ControlScroll_SetBarDrawType(s_pTextScroll, 0, 0);
    ControlScroll_SetKey(s_pTextScroll, 0, 1);
    ControlScroll_SetKeyStepVariation(s_pTextScroll, 0x78);
    UIHelp_InitGraph();
    return s_pMain;
}

/* 0x15e31c size 192 */
void UIHelp_Enter(void)
{
    X_TEXTCTRL_InitTextControl(&s_Text);
    IMGSYS_UnitLoad(IMAGE_PAGE1);
    IMGSYS_UnitLoad(IMAGE_PAGE2);
    IMGSYS_UnitLoad(IMAGE_PARTS);
    ControlScroll_ResetResultPoint(s_pListScroll);
    s_nSelected = 0;
    UIHelp_SetState(UIHELP_CONTROLS);
    s_Graph.pCurrent = &s_aNode[0];
    UIHelp_OnEnterNode(s_Graph.pCurrent);
}

/* 0x15e45c size 96: the system menu calls it when it closes, also when the help
 * was never opened, and only then, however often it was opened */
void UIHelp_Exit(void)
{
    if (s_pRow != NULL) {
        MEM_Free(s_pRow);
        s_pRow = NULL;
    }
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    if (s_ppButton != NULL) {
        MEM_Free(s_ppButton);
        s_ppButton = NULL;
    }
    IMGSYS_UnitUnload(IMAGE_PAGE1);
    IMGSYS_UnitUnload(IMAGE_PAGE2);
    IMGSYS_UnitUnload(IMAGE_PARTS);
}

/* 0x15ee28 size 36 */
void UIHelp_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
}

/* 0x15e4bc size 4: does nothing */
void UIHelp_ImageDraw(void)
{
}

static void ShowNextPart(ControlObject *pGroup, int64_t nLast)
{
    const int64_t nIndex = ControlObject_GetCursorIndex(pGroup);

    if (CHECKTIME_nCurrentTime <= s_nNextTime)
        return;
    s_nNextTime = CHECKTIME_nCurrentTime + SHOW_TIME;
    ControlObject_SetCursor(pGroup, nIndex < nLast ? nIndex + 1 : 0);
}

/* 0x15e4c0 size 224 */
void UIHelp_Process(void)
{
    ControlScroll_Process(s_pListScroll);
    if (UIHelp_ui8State == UIHELP_TEXT)
        ControlScroll_Process(s_pTextScroll);
    else if (UIHelp_ui8State == UIHELP_GAMEMENU)
        ShowNextPart(s_pMenuGroup, MENU_COUNT - 1);
    else if (UIHelp_ui8State == UIHELP_CONTROLS)
        ShowNextPart(s_pPadGroup, PAD_LAST);
}

static void DrawPicture(const ControlObject *pGroup, int nImage, int nEdgeLoc)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pGroup);

    MENU_DrawLoc(nImage, 0, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_PARTS, nEdgeLoc, (int)rect.nX + 0x1fc, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
    if (ControlObject_GetCursor(pGroup) != NULL)
        ControlButton_Draw(ControlObject_GetCursor(pGroup));
}

/* 0x15e5a0 size 848 */
void UIHelp_Draw(void)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pMain);

    UI_DrawBorderRect((int)rect.nX + 0x1c, (int)rect.nY, 0x131, 0x1af);
    UI_DrawBorderRect((int)rect.nX + 0x14f, (int)rect.nY, 0x255, 0x1af);
    ControlScroll_Draw(s_pListScroll);
    if (UIHelp_ui8State == UIHELP_TEXT)
        ControlScroll_Draw(s_pTextScroll);
    else if (UIHelp_ui8State == UIHELP_GAMEMENU)
        DrawPicture(s_pMenuGroup, IMAGE_PAGE2, 1);
    else if (UIHelp_ui8State == UIHELP_CONTROLS)
        DrawPicture(s_pPadGroup, IMAGE_PAGE1, 0);
    if (KEY_usingInputCategory == 0 && ControlObject_GetCursor(s_pListGroup) != NULL) {
        rect = ControlObject_GetAbsoluteRect(ControlObject_GetCursor(s_pListGroup));
        DrawListCursor(&rect);
    }
}

/* ---- keys ------------------------------------------------------------------------------ */

/* 0x15ee4c size 220 */
void UIHelp_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_UP))
        ControlScroll_KeyEvent(s_pTextScroll, 0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_DOWN))
        ControlScroll_KeyEvent(s_pTextScroll, 1);
}

/* 0x15ef28 size 72 */
void UIHelp_ReleaseButtonEvent(void)
{
    if (KEY_bReleased && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
}
