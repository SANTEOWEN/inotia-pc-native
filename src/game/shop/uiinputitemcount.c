/* uiinputitemcount.c - UIInputItemCount_*: a window to choose how many of a stack
 * are bought, sold or moved, and the scene INPUT_ITEMCOUNT (uiinputitemcount.h). */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/shop/money.h"
#include "game/shop/shopui.h"
#include "game/shop/uiinputitemcount.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"

#define WINDOW_WIDTH  0x1c2
#define WINDOW_HEIGHT 0x15e
#define MONEY_WIDTH   0x143

int64_t UIInputItemCount_i32Type;
ITEM   *UIInputItemCount_pItem;
int64_t UIInputItemCount_i32InputCount;
int64_t UIInputItemCount_i32TotalCount;
int64_t UIInputItemCount_i32Price;
UIINPUTITEMCOUNT_PROC UIInputItemCount_fpPressOK;

static ControlObject *s_pBase;        /* 0x2e4240 the whole screen */
static ControlObject *s_pWindow;      /* 0x2e4248 */
static ControlObject *s_pCountGroup;  /* 0x2e4250 */
static ControlObject *s_pLeft;        /* 0x2e4258 */
static ControlObject *s_pRight;       /* 0x2e4260 */
static ControlObject *s_pButtonGroup; /* 0x2e4268 */
static ControlObject *s_pOK;          /* 0x2e4270 */
static ControlObject *s_pCancel;      /* 0x2e4278 */

enum { NODE_LEFT, NODE_RIGHT, NODE_OK, NODE_CANCEL, NODE_COUNT };
static UI_BUTTON_NODE  s_aNode[NODE_COUNT]; /* 0x2e4280 */
static uint8_t         s_bKeyPressed;       /* 0x2e4348 a key went down since it opened */
static UI_BUTTON_GRAPH s_Graph;             /* 0x2e4358 */

/* 0x160088 size 104 */
void UIInputItemCount_SetPrice(void)
{
    if (UIInputItemCount_i32Type == UIINPUTITEMCOUNT_SELL)
        UIInputItemCount_i32Price = ITEM_GetSellPrice(UIInputItemCount_pItem) * UIInputItemCount_i32InputCount;
    else if (UIInputItemCount_i32Type == UIINPUTITEMCOUNT_BUY)
        UIInputItemCount_i32Price = ITEM_GetBuyPrice(UIInputItemCount_pItem) * UIInputItemCount_i32InputCount;
}

/* ---- buttons ------------------------------------------------------------------- */

/* 0x15f52c size 156 */
static int64_t UIInputItemCount_ButtonLeftExe(ControlObject *pControl)
{
    (void)pControl;
    if (SHOPUI_WasHeld()) /* PORT */
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    if (--UIInputItemCount_i32InputCount <= 0)
        UIInputItemCount_i32InputCount = UIInputItemCount_i32TotalCount;
    UIInputItemCount_SetPrice();
    return CONTROL_HANDLED;
}

/* 0x15f6cc size 156 */
static int64_t UIInputItemCount_ButtonRightExe(ControlObject *pControl)
{
    (void)pControl;
    if (SHOPUI_WasHeld()) /* PORT */
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    if (UIInputItemCount_i32InputCount < UIInputItemCount_i32TotalCount)
        UIInputItemCount_i32InputCount++;
    else
        UIInputItemCount_i32InputCount = 1;
    UIInputItemCount_SetPrice();
    return CONTROL_HANDLED;
}

/* 0x15f880 size 108 */
static int64_t UIInputItemCount_ButtonOKExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    UIInputItemCount_Free();
    if (UIInputItemCount_fpPressOK != NULL)
        UIInputItemCount_fpPressOK(UIInputItemCount_pItem, UIInputItemCount_i32InputCount);
    return CONTROL_HANDLED;
}

/* 0x15f9f4 size 64 */
static int64_t UIInputItemCount_ButtonCancelExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    UIInputItemCount_Free();
    return CONTROL_HANDLED;
}

/* 0x15f5c8 size 260 */
static void UIInputItemCount_DrawLeftButton(ControlObject *pControl)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), (int)rect.nX, (int)rect.nY,
                  IMGSYS_GetLoc(IMAGE_FRAME, 0x24), GRPX_ALIGN_LEFT, 1, pData->bOn ? 0 : 0x50);
    if (pData->bOn && pData->nState == CONTROLBUTTON_PRESSED)
        MENU_DrawLoc(IMAGE_FRAME, 0x25, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 2);
}

/* 0x15f768 size 280 */
static void UIInputItemCount_DrawRightButton(ControlObject *pControl)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_FRAME), (int)(rect.nX + rect.nW), (int)rect.nY,
                      IMGSYS_GetLoc(IMAGE_FRAME, 0x24), GRPX_ALIGN_LEFT, 1, pData->bOn ? 0 : 0x50, 0);
    if (pData->bOn && pData->nState == CONTROLBUTTON_PRESSED)
        GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_FRAME), (int)(rect.nX + rect.nW), (int)rect.nY,
                          IMGSYS_GetLoc(IMAGE_FRAME, 0x25), GRPX_ALIGN_LEFT, 2, 0, 0);
}

/* 0x15f8ec size 264 */
static void UIInputItemCount_DrawYesNoButton(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nImage = (int)UI_GetButtonImgGroup(ControlButton_GetDrawID(pControl));

    MENU_DrawLoc(nImage, (int)ControlButton_GetDrawSubID(pControl), (int)rect.nX - 12, (int)rect.nY - 11,
                 GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pControl))
        MENU_DrawLoc((int)UI_GetButtonImgGroup(0), 10, (int)rect.nX - 12, (int)rect.nY - 9, GRPX_ALIGN_LEFT, 2);
}

/* ---- the window ------------------------------------------------------------------ */

static ControlObject *UIInputItemCount_CreateButton(ControlObject *pParent, int64_t x, int64_t w, int64_t h,
                                                    CONTROL_EXECUTEPROC fpExecute,
                                                    CONTROL_DRAWPROC fpDraw) /* inlined */
{
    ControlObject *pButton = ControlButton_Create(pParent, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, x, 0, w, h);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    return pButton;
}

/* 0x15f248 size 740 */
ControlObject *UIInputItemCount_CreateBaseControl(ControlObject *pParent)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();

    s_pBase = UI_CreateGroupBaseControl(pParent, 0, 0, nWidth, nHeight);
    s_pWindow = UI_CreateGroupBaseControl(s_pBase, (nWidth - WINDOW_WIDTH) / 2 - CalcResolutionWidth(),
                                          (nHeight - WINDOW_HEIGHT) / 2 - CalcResolutionHeight(),
                                          WINDOW_WIDTH, WINDOW_HEIGHT);
    ControlObject_SetAnchor(s_pWindow, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    /* PORT: 0x20 wider, for three digits */
    s_pCountGroup = UI_CreateGroupBaseControl(s_pWindow, 0x4f, 0x32, 0x124, 0x3a);
    s_pLeft = UIInputItemCount_CreateButton(s_pCountGroup, 0, 0x33, 0x3a, UIInputItemCount_ButtonLeftExe,
                                            UIInputItemCount_DrawLeftButton);
    s_pRight = UIInputItemCount_CreateButton(s_pCountGroup, 0xf1, 0x33, 0x3a, UIInputItemCount_ButtonRightExe,
                                             UIInputItemCount_DrawRightButton);
    s_pButtonGroup = UI_CreateGroupBaseControl(s_pWindow, 0, 0x113, WINDOW_WIDTH, 0x37);
    s_pOK = UIInputItemCount_CreateButton(s_pButtonGroup, 0x2d, 0x7d, 0x37, UIInputItemCount_ButtonOKExe,
                                          UIInputItemCount_DrawYesNoButton);
    ControlButton_SetDrawID(s_pOK, 1);
    ControlButton_SetDrawSubID(s_pOK, 5);
    s_pCancel = UIInputItemCount_CreateButton(s_pButtonGroup, 0x118, 0x7d, 0x37, UIInputItemCount_ButtonCancelExe,
                                              UIInputItemCount_DrawYesNoButton);
    ControlButton_SetDrawID(s_pCancel, 1);
    ControlButton_SetDrawSubID(s_pCancel, 6);
    s_aNode[NODE_LEFT].pControl = s_pLeft;
    s_aNode[NODE_RIGHT].pControl = s_pRight;
    s_aNode[NODE_OK].pControl = s_pOK;
    s_aNode[NODE_CANCEL].pControl = s_pCancel;
    return s_pBase;
}

/* 0x16036c size 260 */
static void UIInputItemCount_InitGraph(void)
{
    s_Graph.pCurrent = &s_aNode[NODE_OK];
    s_Graph.fpOnSelect = SHOPUI_OnEnterNode;
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode;
    UI_BUTTON_NODE_LinkNodeLeftRight(&s_aNode[NODE_LEFT], &s_aNode[NODE_RIGHT]);
    UI_BUTTON_NODE_LinkNodeLeftRight(&s_aNode[NODE_RIGHT], &s_aNode[NODE_LEFT]);
    UI_BUTTON_NODE_LinkNodeLeftRight(&s_aNode[NODE_OK], &s_aNode[NODE_CANCEL]);
    UI_BUTTON_NODE_LinkNodeLeftRight(&s_aNode[NODE_CANCEL], &s_aNode[NODE_OK]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_LEFT], &s_aNode[NODE_OK]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_OK], &s_aNode[NODE_LEFT]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_RIGHT], &s_aNode[NODE_CANCEL]);
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[NODE_CANCEL], &s_aNode[NODE_RIGHT]);
    SHOPUI_OnEnterNode(s_Graph.pCurrent);
}

/* 0x15fa34 size 176 */
void UIInputItemCount_Create(int64_t nType, ITEM *pItem, int64_t nCount, int64_t nTotal,
                             UIINPUTITEMCOUNT_PROC fpPressOK)
{
    UIInputItemCount_i32Type = nType;
    UIInputItemCount_pItem = pItem;
    UIInputItemCount_i32InputCount = nCount;
    UIInputItemCount_i32TotalCount = nTotal;
    UIInputItemCount_fpPressOK = fpPressOK;
    UIInputItemCount_SetPrice();
    ControlObject_SetActive(s_pBase, 1);
    ControlObject_SetShow(s_pBase, 1);
    UIInputItemCount_InitGraph();
    s_bKeyPressed = 0;
}

/* 0x15fae4 size 48 */
void UIInputItemCount_Free(void)
{
    ControlObject_SetActive(s_pBase, 0);
    ControlObject_SetShow(s_pBase, 0);
}

/* 0x15fb14 size 36 */
int UIInputItemCount_IsOn(void)
{
    return ControlObject_GetActive(s_pBase) == CONTROL_ACTIVE_ON;
}

/* The frame of the window (inlined, name invented) */
static void UIInputItemCount_DrawFrame(const UIRECT *pRect)
{
    SGL_Texture *pImage = IMGSYS_GetGroup(IMAGE_WINDOW);
    const int x = (int)pRect->nX, y = (int)pRect->nY, w = (int)pRect->nW, h = (int)pRect->nH;

    MENU_DrawLoc(IMAGE_WINDOW, 0xe, x - 0x2e, y - 0x2e, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 0xf, x + w - 0x23, y - 0x2e, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 0x10, x - 0x2e, y + h - 0x23, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 5, x + w - 0x23, y + h - 0x23, GRPX_ALIGN_LEFT, 1);
    GRPX_DrawPartEx(pImage, x + 0x23, y - 0x2e, 0x56, 0x1ad, w - 0x46, 0x51, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + 0x23, y + h + 0x2d, 0x56, 0x1ad, w - 0x46, 0x51, 0, 0, GRPX_ALIGN_LEFT, 1,
                        0, 1);
    GRPX_DrawPartEx(pImage, x - 0x2e, y + 0x23, 2, 0xbc, 0x51, h - 0x46, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + w + 0x2d, y + 0x23, 2, 0xbc, 0x51, h - 0x46, 0, 0, GRPX_ALIGN_LEFT, 1, 0,
                        0);
    GRPX_FillRect(x + 0x23, y + 0x23, w - 0x46, h - 0x46, (int)0xff000000);
}

/* The glow on the button chosen with the arrow keys (inlined, name invented) */
static void UIInputItemCount_DrawCursor(void)
{
    const ControlObject *pControl = s_Graph.pCurrent->pControl;
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    if (ControlObject_GetCursor(s_pCountGroup) != NULL) {
        if (pControl == s_pLeft)
            GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), (int)rect.nX, (int)rect.nY,
                          IMGSYS_GetLoc(IMAGE_FRAME, 0x25), GRPX_ALIGN_LEFT, 2, 0x1e);
        else
            GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_FRAME), (int)(rect.nX + rect.nW), (int)rect.nY,
                              IMGSYS_GetLoc(IMAGE_FRAME, 0x25), GRPX_ALIGN_LEFT, 2, 0x1e, 0);
    } else if (ControlObject_GetCursor(s_pButtonGroup) != NULL) {
        const int nImage = (int)UI_GetButtonImgGroup(0);

        GRPX_DrawPart(IMGSYS_GetGroup(nImage), (int)rect.nX - 12, (int)rect.nY - 9, IMGSYS_GetLoc(nImage, 10),
                      GRPX_ALIGN_LEFT, 2, 0x1e);
    }
}

/* 0x15fb38 size 1196 */
void UIInputItemCount_Draw(void)
{
    char szCount[8];
    UIRECT rect;
    int64_t nCount;
    int x;

    if (!UIInputItemCount_IsOn())
        return;
    nCount = SHOPUI_HoldCount(s_pLeft, s_pRight, UIInputItemCount_i32InputCount, UIInputItemCount_i32TotalCount);
    if (nCount != UIInputItemCount_i32InputCount) { /* PORT */
        UIInputItemCount_i32InputCount = nCount;
        UIInputItemCount_SetPrice();
    }
    rect = ControlObject_GetAbsoluteRect(s_pWindow);
    UIInputItemCount_DrawFrame(&rect);
    ControlButton_Draw(s_pLeft);
    ControlButton_Draw(s_pRight);

    rect = ControlObject_GetAbsoluteRect(s_pCountGroup);
    ITEM_DrawPorting(UIInputItemCount_pItem, (int)rect.nX + 0x32, (int)rect.nY - 8, 0, 0);
    SHOPUI_SetTextColor();
    snprintf(szCount, sizeof szCount, "x %" PRId64, UIInputItemCount_i32InputCount);
    GRPX_DrawStringWithFont(szCount, (int)rect.nX + 0x8a, (int)rect.nY + 6, GRPX_ALIGN_LEFT, 2);

    rect = ControlObject_GetAbsoluteRect(s_pWindow);
    x = (int)(rect.nX + (rect.nW - MONEY_WIDTH) / 2);
    UI_DrawTextBackground(x, (int)rect.nY + 0xa8, MONEY_WIDTH);
    MONEY_DrawWithUnit(UIInputItemCount_i32Price, x, (int)rect.nY + 0xa5);
    ControlButton_Draw(s_pOK);
    ControlButton_Draw(s_pCancel);
    if (KEY_usingInputCategory == 0)
        UIInputItemCount_DrawCursor();
}

/* 0x1600f0 size 52 */
void UIInputItemCount_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
}

/* ---- keys -------------------------------------------------------------------------- */

/* 0x160124 size 252 */
void UIInputItemCount_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    s_bKeyPressed = 1;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT))
        UI_BUTTON_GRAPH_MoveLeft(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT))
        UI_BUTTON_GRAPH_MoveRight(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        UI_BUTTON_NODE_PressNode(&s_aNode[NODE_CANCEL]);
}

/* 0x160220 size 128 */
void UIInputItemCount_ReleaseButtonEvent(void)
{
    if (!s_bKeyPressed || !KEY_bReleased)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        UI_BUTTON_NODE_ReleaseNode(&s_aNode[NODE_CANCEL]);
}

/* ---- the scene: never opened; the window is part of the other screens ---------------- */

/* 0x20246c size 28 */
void Scene_Init_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x2024f0 size 56 */
static void Scene_Draw_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    if (UI_GetRefreshLCDFlag()) {
        GRP_SaveLCD();
        UI_SetRefreshLCDFlag(0);
    } else {
        GRP_RestoreLCD();
    }
    UIInputItemCount_Draw();
}

/* 0x202488 size 56 */
void Scene_Process_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    Scene_Draw_POPUP_SC_INPUT_ITEMCOUNT();
}

/* 0x2024c0 size 32 */
void Scene_Terminate_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    UIInputItemCount_Free();
    UI_SetRefreshLCDFlag(1);
}

/* 0x2024e0 size 8, with Scene_Event_KeyPress_POPUP_SC_INPUT_ITEMCOUNT (0x2024e8 size 8) */
int64_t Scene_Event_POPUP_SC_INPUT_ITEMCOUNT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}

/* 0x202528 size 28 */
void Scene_Resume_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    UI_SetRefreshLCDFlag(1);
}
