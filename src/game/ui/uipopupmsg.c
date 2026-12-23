/* UIPopupMsg_*: the message box. */
#include <stdio.h>

#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/event/tutorial.h"
#include "game/sgl/sgl.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"

unsigned char   UIPopupMsg_bOn;
UIPOPUPMSG_PROC UIPopupMsg_fpOK;
UIPOPUPMSG_PROC UIPopupMsg_fpCancel;
UIPOPUPMSG_PROC UIPopupMsg_fpDraw;
UIPOPUPMSG_PROC UIPopupMsg_fpDrawAdd;
void          (*UIPopupMsg_fpProcessAdd)(void);
intptr_t        UIPopupMsg_i32Param;
int64_t         UIPopupMsg_i32Type;
int64_t         UIPopupMsg_i32DisplayType;
int64_t         UIPopupMsg_i32EventWaitFrame;
int64_t         UIPopupMsg_i32YesNoType;
int64_t         UIPopupMsg_i32VAlignType;
char           *UIPopupMsg_pText;
uint8_t         UIPopupMsg_ui8TextPassType;
X_TEXTCTRL      UIPopupMsg_TextCtrl;

static struct {
    ControlObject *pBase;        /* 0x2e85c0: the whole screen */
    ControlObject *pMain;        /* 0x2e85c8: the box */
    ControlObject *pTextScroll;  /* 0x2e85d0 */
    ControlObject *pButtonGroup; /* 0x2e85d8 */
    ControlObject *pOKButton;    /* 0x2e85e0 */
    UI_BUTTON_NODE okNode;       /* 0x2e85e8: what the OK key presses */
    UI_BUTTON_NODE cancelNode;   /* 0x2e8610: ... and the back key; empty = OK */
    ControlObject *pCancelButton; /* 0x2e8638 */
} g_sPopupMsg;

#define POPUPMSG_BUFFER    0x200
#define POPUPMSG_EMPTY     "오류가 발생했습니다.\n(An error has occurred.)"
#define POPUPMSG_TEXTW     700
#define POPUPMSG_RECTTEXTW 410
#define SYMBOL_MONEY       0x5a /* SYMBOLBASE row */

/* IMGSYS images of the frames */
#define IMAGE_BANNER_EDGE     0x10
#define LOC_BANNER_EDGE       0x20
#define IMAGE_RECT            0x13

static int PopupMsg_IsBanner(int64_t nDisplayType)
{
    return nDisplayType == UIPOPUPMSG_BANNER || nDisplayType == UIPOPUPMSG_BANNER_MONEY;
}

/* Deletes the controls and the text. */
static void PopupMsg_Close(void)
{
    if (g_sPopupMsg.pBase != NULL) {
        TouchHandle_DeleteControl(g_sPopupMsg.pBase);
        g_sPopupMsg.pBase = NULL;
        /* PORT: the original clears only the scroll and cancel pointers */
        g_sPopupMsg.pMain = NULL;
        g_sPopupMsg.pTextScroll = NULL;
        g_sPopupMsg.pButtonGroup = NULL;
        g_sPopupMsg.pOKButton = NULL;
        g_sPopupMsg.okNode.pControl = NULL;
        g_sPopupMsg.cancelNode.pControl = NULL;
    }
    if (UIPopupMsg_pText != NULL)
        UTIL_ReleaseText(&UIPopupMsg_pText, UIPopupMsg_ui8TextPassType);
    g_sPopupMsg.pCancelButton = NULL;
    X_TEXTCTRL_DestroyTextControl(&UIPopupMsg_TextCtrl);
}

/* 0x170b38 size 136 */
void UIPopupMsg_CreateMainControl(int64_t x, int64_t y, int64_t w, int64_t h)
{
    g_sPopupMsg.pBase = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0,
                                                  SGL_GetScreenWidth(), SGL_GetScreenHeight());
    g_sPopupMsg.pMain = UI_CreateGroupBaseControl(g_sPopupMsg.pBase, x, y, w, h);
}

/* 0x170bc0 size 316 */
void UIPopupMsg_CreateTextScrollControl(int64_t x, int64_t y, int64_t w, int64_t h,
                                        int nTextCtrlID)
{
    ControlObject *pScroll = ControlScroll_Create(g_sPopupMsg.pMain, CONTROLSCROLL_VERTICAL,
                                                  UIPopupMsg_TextScrollDraw);

    g_sPopupMsg.pTextScroll = pScroll;
    ControlObject_SetRect(pScroll, x, y, w, h);
    ControlScroll_SetBarData(pScroll, w, 0, h);
    if (!TouchInfo_IsSupport()) {
        ControlScroll_SetBarDrawType(pScroll, 2, 0);
        ControlScroll_SetKey(pScroll, '3', '9');
        ControlScroll_SetKeyStepVariation(pScroll, (h + 2) / 14 * 14 - 14);
    } else {
        ControlScroll_SetBarDrawType(pScroll, 1, 0);
    }
    ControlScroll_SetTextCtrlID(pScroll, nTextCtrlID);
}

/* 0x170cfc size 72: draws nothing in the original either */
void UIPopupMsg_TextScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    (void)pControl;
    (void)nPosition;
}

static ControlObject *PopupMsg_AddButton(CONTROL_EXECUTEPROC fpExecute, const UIRECT *pRect,
                                         int nDrawID, int nDrawSubID)
{
    ControlObject *pButton = ControlButton_Create(g_sPopupMsg.pButtonGroup, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, UIPopupMsg_DrawButton);
    ControlObject_SetRect(pButton, pRect->nX, pRect->nY, pRect->nW, pRect->nH);
    ControlButton_SetDrawID(pButton, nDrawID);
    ControlButton_SetDrawSubID(pButton, nDrawSubID);
    return pButton;
}

/* 0x170d44 size 788: in the banners a button's draw ID and sub ID are its
 * normal and pressed picture; in the window they are button image set and part */
void UIPopupMsg_CreateButtonControl(int64_t nType, int64_t nDisplayType)
{
    UIRECT  box = ControlObject_GetAbsoluteRect(g_sPopupMsg.pMain);
    UIRECT  rect = { 0, 0, 94, 50 };
    int64_t nMiddle = box.nW >> 1;
    int     bBanner = PopupMsg_IsBanner(nDisplayType);

    if (bBanner) {
        g_sPopupMsg.pButtonGroup =
            UI_CreateGroupBaseControl(g_sPopupMsg.pMain, 0, box.nH - 82, box.nW, 50);
    } else if (nDisplayType == UIPOPUPMSG_RECT) {
        g_sPopupMsg.pButtonGroup =
            UI_CreateGroupBaseControl(g_sPopupMsg.pMain, 0, box.nH - 75, box.nW, 55);
        rect.nW = 125;
        rect.nH = 55;
    } else {
        return; /* PORT: the original adds the buttons to a group of an earlier box */
    }

    if (nType == UIPOPUPMSG_YESNO) {
        rect.nX = nMiddle - (bBanner ? 194 : 180);
        g_sPopupMsg.pOKButton = PopupMsg_AddButton(UIPopupMsg_ButtonOKExe, &rect,
                                                   bBanner ? 10 : 1, bBanner ? 11 : 5);
        /* PORT: in the window the original sets the cancel picture on the OK
         * button and leaves the cancel button without one */
        rect.nX = nMiddle + (bBanner ? 100 : 55);
        g_sPopupMsg.pCancelButton = PopupMsg_AddButton(UIPopupMsg_ButtonCancelExe, &rect,
                                                       bBanner ? 12 : 1, bBanner ? 13 : 6);
        g_sPopupMsg.cancelNode.pControl = g_sPopupMsg.pCancelButton;
    } else if (nType == UIPOPUPMSG_OK) {
        rect.nX = nMiddle - (bBanner ? 47 : 62);
        g_sPopupMsg.pOKButton = PopupMsg_AddButton(UIPopupMsg_ButtonOKExe, &rect,
                                                   bBanner ? 15 : 0, bBanner ? 16 : 19);
        g_sPopupMsg.cancelNode.pControl = NULL;
    } else {
        return;
    }
    g_sPopupMsg.okNode.pControl = g_sPopupMsg.pOKButton;
}

/* Runs a button's callback; the box closes unless that opened a new one. */
static void PopupMsg_Answer(UIPOPUPMSG_PROC fpCallback)
{
    SOUNDSYSTEM_Play(2);
    UIPopupMsg_bOn = 0;
    if (fpCallback != NULL)
        fpCallback(UIPopupMsg_i32Param);
    if (!UIPopupMsg_bOn)
        PopupMsg_Close();
}

/* 0x171058 size 232 */
int64_t UIPopupMsg_ButtonOKExe(ControlObject *pControl)
{
    (void)pControl;
    PopupMsg_Answer(UIPopupMsg_fpOK);
    if (!tutorialdraw && tutorialstate == 1) {
        tutorialdraw = 1;
        tutorialstate = TutorialGetStateAfterSave(); /* PORT: offline, 2 */
    }
    return CONTROL_HANDLED;
}

/* 0x171140 size 364 */
void UIPopupMsg_DrawButton(ControlObject *pControl)
{
    const CONTROLBUTTON *pButton = ControlObject_GetData(pControl);
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    int    x = (int)rect.nX;
    int    y = (int)rect.nY;
    int    bPressed = pButton->nState == CONTROLBUTTON_PRESSED;
    int    nImage;

    if (PopupMsg_IsBanner(UIPopupMsg_i32DisplayType)) {
        nImage = (int)UI_GetButtonImgGroup(1);
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y,
                      IMGSYS_GetLoc(nImage,
                                    (int)(bPressed ? pButton->nDrawSubID : pButton->nDrawID)),
                      GRPX_ALIGN_LEFT, 1, 0);
        return;
    }
    nImage = (int)UI_GetButtonImgGroup(pButton->nDrawID);
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x - 12, y - 11,
                  IMGSYS_GetLoc(nImage, (int)pButton->nDrawSubID), GRPX_ALIGN_LEFT, 1, 0);
    if (bPressed) { /* the glow */
        nImage = (int)UI_GetButtonImgGroup(0);
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x - 12, y - 9, IMGSYS_GetLoc(nImage, 10),
                      GRPX_ALIGN_LEFT, 2, 0);
    }
}

/* 0x1712ac size 208 */
int64_t UIPopupMsg_ButtonCancelExe(ControlObject *pControl)
{
    (void)pControl;
    PopupMsg_Answer(UIPopupMsg_fpCancel);
    return CONTROL_HANDLED;
}

/* 0x17137c size 268: a banner is centred on the screen, as high as its text
 * needs; the window is at least 350 high */
void UIPopupMsg_SetLayout(int64_t nDisplayType, int64_t nTextHeight)
{
    UIRECT rect = { 0, 0, 0, 0 };

    switch (nDisplayType) {
    case UIPOPUPMSG_BANNER:
    case UIPOPUPMSG_BANNER_MONEY:
        rect.nH = nTextHeight + (nDisplayType == UIPOPUPMSG_BANNER ? 150 : 200);
        rect.nW = SGL_GetScreenWidth();
        rect.nY = (SGL_GetScreenHeight() - rect.nH) / 2;
        break;
    case UIPOPUPMSG_RECT:
        rect.nH = (nTextHeight < 235 ? 235 : nTextHeight) + 115;
        rect.nW = 450;
        rect.nX = (SGL_GetScreenWidth() - rect.nW) / 2;
        rect.nY = (SGL_GetScreenHeight() - rect.nH) / 2;
        break;
    default:
        break;
    }
    UIPopupMsg_CreateMainControl(rect.nX, rect.nY, rect.nW, rect.nH);
}

static void PopupMsg_Reset(int64_t nType, int64_t nDisplayType)
{
    UIPopupMsg_i32YesNoType = 0;
    UIPopupMsg_i32VAlignType = 1;
    UIPopupMsg_fpOK = NULL;
    UIPopupMsg_fpCancel = NULL;
    UIPopupMsg_fpDraw = NULL;
    UIPopupMsg_fpDrawAdd = NULL;
    UIPopupMsg_fpProcessAdd = NULL;
    UIPopupMsg_i32EventWaitFrame = 0;
    UIPopupMsg_bOn = 1;
    UIPopupMsg_i32Type = nType;
    UIPopupMsg_i32DisplayType = nDisplayType;
}

/* 0x171488 size 476 */
void UIPopupMsg_Create(const char *szText, int nTextPassType, int64_t nType, int64_t nDisplayType)
{
    char *szOwn = NULL;
    int   bRect = nDisplayType == UIPOPUPMSG_RECT;

    PopupMsg_Close();
    if (nDisplayType != UIPOPUPMSG_FREE) {
        if (!UTIL_CopyText(&szOwn, (char *)szText, (unsigned)nTextPassType))
            return;
        X_TEXTCTRL_SetTextControl(&UIPopupMsg_TextCtrl, szOwn,
                                  bRect ? POPUPMSG_RECTTEXTW : POPUPMSG_TEXTW,
                                  bRect ? GRPX_ALIGN_LEFT : GRPX_ALIGN_CENTER, 1, 0xffffffff);
        UIPopupMsg_SetLayout(nDisplayType, UIPopupMsg_TextCtrl.nHeight);
    }
    UIPopupMsg_pText = szOwn;
    PopupMsg_Reset(nType, nDisplayType);
    UIPopupMsg_ui8TextPassType = (uint8_t)nTextPassType;
}

/* The TEXTDATABASE text in a buffer of its own; pass it on as TEXT_OWNED. */
static char *PopupMsg_LoadText(int64_t nText)
{
    char       *szBuffer = MEM_Malloc(POPUPMSG_BUFFER);
    const char *szText = MEMORYTEXT_GetText(TEXTDATABASE_GET(nText)->nText);

    if (szText == NULL || *szText == '\0')
        szText = POPUPMSG_EMPTY;
    snprintf(szBuffer, POPUPMSG_BUFFER, "%s", szText); /* PORT: was unbounded */
    return szBuffer;
}

#define POPUPMSG_TEXT_FREE 2 /* one of the UTIL_TEXT_OWNED bits, without a copy */

/* 0x171664 size 160 */
void UIPopupMsg_CreateFromTextData(int64_t nText, int64_t nType, int64_t nDisplayType)
{
    UIPopupMsg_Create(PopupMsg_LoadText(nText), POPUPMSG_TEXT_FREE, nType, nDisplayType);
}

/* 0x171704 size 92 */
void UIPopupMsg_CreateOK(const char *szText, int nTextPassType, int64_t nDisplayType,
                         UIPOPUPMSG_PROC fpOK, intptr_t nParam)
{
    UIPopupMsg_Create(szText, nTextPassType, UIPOPUPMSG_OK, nDisplayType);
    UIPopupMsg_CreateButtonControl(UIPOPUPMSG_OK, nDisplayType);
    UIPopupMsg_fpOK = fpOK;
    UIPopupMsg_i32Param = nParam;
}

/* 0x171760 size 204 */
void UIPopupMsg_CreateOKFromTextData(int64_t nText, int64_t nDisplayType, UIPOPUPMSG_PROC fpOK,
                                     intptr_t nParam)
{
    UIPopupMsg_CreateOK(PopupMsg_LoadText(nText), POPUPMSG_TEXT_FREE, nDisplayType, fpOK, nParam);
}

/* 0x17182c size 104 */
void UIPopupMsg_CreateYesNo(const char *szText, int nTextPassType, int64_t nUnused,
                            int64_t nDisplayType, UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel,
                            intptr_t nParam)
{
    (void)nUnused;
    UIPopupMsg_Create(szText, nTextPassType, UIPOPUPMSG_YESNO, nDisplayType);
    UIPopupMsg_CreateButtonControl(UIPOPUPMSG_YESNO, nDisplayType);
    UIPopupMsg_fpOK = fpOK;
    UIPopupMsg_fpCancel = fpCancel;
    UIPopupMsg_i32Param = nParam;
}

/* 0x171894 size 228 */
void UIPopupMsg_CreateYesNoFromTextData(int64_t nText, int64_t nUnused, int64_t nDisplayType,
                                        UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel,
                                        intptr_t nParam)
{
    UIPopupMsg_CreateYesNo(PopupMsg_LoadText(nText), POPUPMSG_TEXT_FREE, nUnused, nDisplayType,
                           fpOK, fpCancel, nParam);
}

/* 0x171978 size 52 */
void UIPopupMsg_CreateNone(const char *szText, int nTextPassType, int64_t nDisplayType,
                           intptr_t nParam)
{
    UIPopupMsg_Create(szText, nTextPassType, UIPOPUPMSG_NONE, nDisplayType);
    UIPopupMsg_i32Param = nParam;
}

/* 0x1719ac size 176 */
void UIPopupMsg_CreateNoneFromTextData(int64_t nText, int64_t nDisplayType, intptr_t nParam)
{
    UIPopupMsg_CreateNone(PopupMsg_LoadText(nText), POPUPMSG_TEXT_FREE, nDisplayType, nParam);
}

/* 0x171a5c size 312: the caller adds the controls (CreateMainControl, ...) */
void UIPopupMsg_CreateDisplayFree(int64_t nType, UIPOPUPMSG_PROC fpDraw, intptr_t nParam)
{
    PopupMsg_Close();
    PopupMsg_Reset(nType, UIPOPUPMSG_FREE);
    UIPopupMsg_ui8TextPassType = 0;
    UIPopupMsg_fpDraw = fpDraw;
    UIPopupMsg_i32Param = nParam;
}

/* 0x171b94 size 12 */
ControlObject *UIPopupMsg_GetBaseControl(void)
{
    return g_sPopupMsg.pBase;
}

/* 0x171ba0 size 12 */
ControlObject *UIPopupMsg_GetMainControl(void)
{
    return g_sPopupMsg.pMain;
}

/* 0x171bac size 12 */
ControlObject *UIPopupMsg_GetOKButtonControl(void)
{
    return g_sPopupMsg.pOKButton;
}

/* 0x171bb8 size 12 */
ControlObject *UIPopupMsg_GetCancelButtonControl(void)
{
    return g_sPopupMsg.pCancelButton;
}

/* 0x171bc4 size 184: a new text for a box that is open; the old one must
 * have been released (nothing is freed here) */
int64_t UIPopupMsg_SetText(const char *szText, int nTextPassType, int nWidth)
{
    char *szOwn = NULL;

    if (!UTIL_CopyText(&szOwn, (char *)szText, (unsigned)nTextPassType))
        return 0;
    X_TEXTCTRL_SetTextControl(&UIPopupMsg_TextCtrl, szOwn, nWidth, GRPX_ALIGN_LEFT, 1, 0xffffffff);
    UIPopupMsg_pText = szOwn;
    UIPopupMsg_ui8TextPassType = (uint8_t)nTextPassType;
    return UIPopupMsg_TextCtrl.nHeight;
}

/* 0x171c7c size 16 */
int64_t UIPopupMsg_GetTextHeight(void)
{
    return UIPopupMsg_TextCtrl.nHeight;
}

/* 0x171c8c size 12 */
void UIPopupMsg_Init(void)
{
    X_TEXTCTRL_InitTextControl(&UIPopupMsg_TextCtrl);
}

/* 0x171c98 size 116 */
void UIPopupMsg_Free(void)
{
    PopupMsg_Close();
}

/* 0x171d0c size 188: builds the controls again for a new screen size */
void UIPopupMsg_RelayoutForScreenChange(void)
{
    if (!UIPopupMsg_bOn || g_sPopupMsg.pBase == NULL || UIPopupMsg_i32DisplayType < 0 ||
        UIPopupMsg_i32DisplayType >= UIPOPUPMSG_FREE || InputLayer_GetRoot() == NULL ||
        InputLayer_GetMenu() == NULL)
        return;
    TouchHandle_DeleteControl(g_sPopupMsg.pBase);
    g_sPopupMsg.pTextScroll = NULL;
    g_sPopupMsg.pButtonGroup = NULL;
    g_sPopupMsg.pOKButton = NULL;
    g_sPopupMsg.pCancelButton = NULL;
    UIPopupMsg_SetLayout(UIPopupMsg_i32DisplayType, UIPopupMsg_TextCtrl.nHeight);
    UIPopupMsg_CreateButtonControl(UIPopupMsg_i32Type, UIPopupMsg_i32DisplayType);
}

/* 0x171dc8 size 76 */
void UIPopupMsg_Process(void)
{
    if (UIPopupMsg_i32EventWaitFrame > 0)
        UIPopupMsg_i32EventWaitFrame--;
    if (g_sPopupMsg.pTextScroll != NULL)
        ControlScroll_Process(g_sPopupMsg.pTextScroll);
    if (UIPopupMsg_fpProcessAdd != NULL)
        UIPopupMsg_fpProcessAdd();
}

/* The bar over the whole width with its serrated edges. */
static void PopupMsg_DrawBanner(const UIRECT *pBox)
{
    UIRECT  base = ControlObject_GetAbsoluteRect(g_sPopupMsg.pBase);
    int64_t x;

    GRPX_FillRectRGBAlpha((int)base.nX, (int)base.nY, (int)base.nW, (int)base.nH, 0xaa, 0x96, 0x6e,
                          13);
    UI_FillRect(g_sPopupMsg.pMain, (int)0xff000000);
    for (x = pBox->nX; x <= pBox->nX + pBox->nW; x += 240) {
        GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_BANNER_EDGE), (int)x, (int)pBox->nY - 29,
                      IMGSYS_GetLoc(IMAGE_BANNER_EDGE, LOC_BANNER_EDGE), GRPX_ALIGN_LEFT, 1, 0);
        GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_BANNER_EDGE), (int)x,
                          (int)(pBox->nY + pBox->nH) + 28,
                          IMGSYS_GetLoc(IMAGE_BANNER_EDGE, LOC_BANNER_EDGE), GRPX_ALIGN_LEFT, 1, 0,
                          1);
    }
}

/* 0x171e14 size 832 */
void UIPopupMsg_Draw(void)
{
    UIRECT box;
    int    x, y;

    if (UIPopupMsg_fpDraw != NULL) {
        UIPopupMsg_fpDraw(UIPopupMsg_i32Param);
        return;
    }
    box = ControlObject_GetAbsoluteRect(g_sPopupMsg.pMain);
    x = (int)(box.nX + box.nW / 2);
    y = (int)box.nY;
    switch (UIPopupMsg_i32DisplayType) {
    case UIPOPUPMSG_BANNER:
        PopupMsg_DrawBanner(&box);
        UIPopupMsg_DrawText(x, y + 30);
        break;
    case UIPOPUPMSG_BANNER_MONEY:
        PopupMsg_DrawBanner(&box);
        UI_DrawTextBackground(x - 188, y + 30, 377);
        GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
        GRPX_DrawStringWithFont(MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_MONEY)->nText), x - 182,
                                y + 35, GRPX_ALIGN_LEFT, 0);
        MONEY_DrawWithUnit((int)UIPopupMsg_i32Param, x - 138, y + 27);
        UIPopupMsg_DrawText(x, y + 90);
        break;
    case UIPOPUPMSG_RECT:
        UIPopupMsg_DrawDisplayTypeRectBackground();
        UIPopupMsg_DrawText((int)box.nX + 20, y + 20);
        break;
    default:
        break;
    }
    UIPopupMsg_DrawButtonGroup();
    if (UIPopupMsg_fpDrawAdd != NULL)
        UIPopupMsg_fpDrawAdd(UIPopupMsg_i32Param);
}

/* 0x172154 size 40 */
void UIPopupMsg_DrawText(int x, int y)
{
    if (UIPopupMsg_TextCtrl.bUsed)
        X_TEXTCTRL_DrawTextControl(&UIPopupMsg_TextCtrl, x, y);
}

/* The button the current key stands for, or NULL. */
static const UI_BUTTON_NODE *PopupMsg_GetKeyNode(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, UIKEY_CANCEL))
        return g_sPopupMsg.cancelNode.pControl != NULL ? &g_sPopupMsg.cancelNode
                                                       : &g_sPopupMsg.okNode;
    if (KEYSET_HasCodeImpl(KEY_nCode, UIKEY_OK))
        return &g_sPopupMsg.okNode;
    return NULL;
}

/* 0x17217c size 324 */
void UIPopupMsg_Event(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (UIPopupMsg_i32EventWaitFrame > 0)
        return;
    switch (nType) {
    case CONTROL_INPUT_PRESS:
    case CONTROL_INPUT_RELEASE:
    case CONTROL_INPUT_MOVE:
        TouchHandle_Event(g_sPopupMsg.pBase, nType, (const void *)nParam, NULL);
        break;
    case CONTROL_INPUT_KEYPRESS:
        UI_BUTTON_NODE_PressNode(PopupMsg_GetKeyNode());
        KEY_bPressed = 0;
        break;
    case CONTROL_INPUT_KEYRELEASE:
        if (KEY_bReleased) {
            UI_BUTTON_NODE_ReleaseNode(PopupMsg_GetKeyNode());
            KEY_ResetReleased();
        }
        break;
    default:
        break;
    }
}

/* 0x1722c0 size 104 */
void UIPopupMsg_DrawButtonGroup(void)
{
    int nCount;
    int i;

    if (UIPopupMsg_i32Type == UIPOPUPMSG_NONE || g_sPopupMsg.pButtonGroup == NULL)
        return;
    nCount = ControlObject_GetCount(g_sPopupMsg.pButtonGroup);
    for (i = 0; i < nCount; i++)
        ControlButton_Draw(ControlObject_GetChild(g_sPopupMsg.pButtonGroup, (unsigned)i));
}

static void PopupMsg_DrawCorner(int x, int y, int nLoc)
{
    GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_RECT), x, y, IMGSYS_GetLoc(IMAGE_RECT, nLoc),
                  GRPX_ALIGN_LEFT, 1, 0);
}

/* The left and right border from y on, cut from the same strip. */
static void PopupMsg_DrawSides(int nLeft, int nRight, int y, int h)
{
    SGL_Texture *pImage = IMGSYS_GetGroup(IMAGE_RECT);

    GRPX_DrawPartEx(pImage, nLeft, y, 2, 188, 81, h, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, nRight, y, 2, 188, 81, h, 0, 0, GRPX_ALIGN_LEFT, 1, 0, 0);
}

/* 0x172328 size 804 */
void UIPopupMsg_DrawDisplayTypeRectBackground(void)
{
    UIRECT box = ControlObject_GetAbsoluteRect(g_sPopupMsg.pMain);
    int    x = (int)box.nX;
    int    y = (int)box.nY;
    int    w = (int)box.nW;
    int    h = (int)box.nH;
    SGL_Texture *pImage = IMGSYS_GetGroup(IMAGE_RECT);

    PopupMsg_DrawCorner(x - 46, y - 46, 14);
    PopupMsg_DrawCorner(x + w - 35, y - 46, 15);
    PopupMsg_DrawCorner(x - 46, y + h - 35, 16);
    PopupMsg_DrawCorner(x + w - 35, y + h - 35, 5);
    GRPX_DrawPartEx(pImage, x + 35, y - 46, 86, 429, w - 70, 81, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + 35, y + h + 45, 86, 429, w - 70, 81, 0, 0, GRPX_ALIGN_LEFT, 1,
                        0, 1);
    /* the strip is 304 high */
    PopupMsg_DrawSides(x - 46, x + w + 45, y + 35, h > 374 ? 304 : h - 70);
    if (h > 374)
        PopupMsg_DrawSides(x - 46, x + w + 45, y + 339, h - 374);
    GRPX_FillRect(x + 35, y + 35, w - 70, h - 70, (int)0xff000000);
}
