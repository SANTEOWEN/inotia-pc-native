/* uiwipeout.c - the screen that comes when the whole party is dead: "game over"
 * (back to the main menu) and the two revivals that were sold for gems. PORT:
 * nothing is sold; the two show the original's text for "no network". */
#include <string.h>

#include "game/char/char_extern.h"
#include "game/core/appinfo.h"
#include "game/core/core_extern.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/menu/menu.h"
#include "game/shop/shopui.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"

#define WINDOW_WIDTH   0x1ce
#define WINDOW_HEIGHT  0x1a7
#define ROW_COUNT      3
#define ROW_MARGIN     0x24 /* around a row's text */
#define TEXT_WIDTH     0x18a
#define COLOR_TEXT     0xff9ecbe2 /* 0xAABBGGRR */
#define SYMBOL_TITLE   0x49       /* SYMBOLBASE row */
#define IMAGE_ARROW    0x11

enum { /* TEXTDATABASE rows */
    TEXTDATA_EXIT           = 0x14,
    TEXTDATA_NO_NETWORK     = 0x4e,
    TEXTDATA_GAMEOVER       = 0x8f,
    TEXTDATA_REVIVE         = 0x90,
    TEXTDATA_SPECIAL_REVIVE = 0xa7
};

static ControlObject  *s_pBase;             /* 0x304718 */
static ControlObject  *s_pWindow;           /* 0x304720 */
static X_TEXTCTRL      s_aText[ROW_COUNT];  /* 0x304728, 0x304f20, 0x305718 */
static ControlObject  *s_pScroll;           /* 0x305f10 */
static ControlObject  *s_pGroup;            /* 0x305f18 */
static ControlObject  *s_apButton[ROW_COUNT]; /* 0x305f20; there on the heap and never freed */
static UI_BUTTON_NODE  s_aNode[ROW_COUNT];  /* 0x305f28 */
static uint8_t         s_bPressed;          /* 0x305fa0: a key went down in this screen */
static UI_BUTTON_GRAPH s_Graph;             /* 0x305fa8 */

/* ---- the rows ----------------------------------------------------------------- */

/* 0x2096c0 size 4 */
static void Wipeout_PopupOKExit(intptr_t nState)
{
    GAMESTATE_SetState((int)nState);
}

/* 0x208ca8 size 52 */
static int64_t Wipeout_ButtonGameOverExe(ControlObject *pControl)
{
    (void)pControl;
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_EXIT, 0, 0, Wipeout_PopupOKExit, NULL, GAMESTATE_EXIT);
    return 1;
}

/* 0x208e6c, 0x209058, both size 144: Wipeout_ButtonReviveExe (item 994) and
 * Wipeout_ButtonSpecialReviveExe (item 999, with a buff). PORT: only what they do
 * without a network; what came after a purchase (0x2096c4 to 0x209954) is left out */
static int64_t Wipeout_ButtonReviveExe(ControlObject *pControl)
{
    (void)pControl;
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_NETWORK, 0, NULL, 0);
    return 1;
}

/* 0x208cdc size 400, 0x208efc and 0x2090e8 size 348: Wipeout_DrawGameOver, DrawRevive,
 * DrawSpecialRevive. The first has a line above and one below, the others only below */
static void DrawRow(ControlObject *pControl, int nRow)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    const int w = (int)rect.nW;
    const int h = (int)rect.nH;

    if (nRow == 0)
        MENU_DrawLoc(IMAGE_WINDOW, 3, x, y - 5, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_WINDOW, 3, x, y + h - 5, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pControl))
        GRPX_FillRectRGBAlpha(x, y + 2, w, h - 3, 0xff, 0x82, 0x3b, 0x1e);
    else
        GRPX_FillRectRGBAlpha(x, y + 2, w, h - 3, 0x59, 0x55, 0x4f, 0x14);
    X_TEXTCTRL_DrawTextControl(&s_aText[nRow], x + 0x30, y + 0x12);
    MENU_DrawLoc(IMAGE_ARROW, 0x18, x + 0x16, y + h / 2, GRPX_ALIGN_CENTER, 1);
}

static void Wipeout_DrawGameOver(ControlObject *pControl)
{
    DrawRow(pControl, 0);
}

static void Wipeout_DrawRevive(ControlObject *pControl)
{
    DrawRow(pControl, 1);
}

static void Wipeout_DrawSpecialRevive(ControlObject *pControl)
{
    DrawRow(pControl, 2);
}

/* 0x208c50 size 88 */
static void UIWipeout_MenuListScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    int i;

    (void)pControl;
    (void)nPosition;
    for (i = 0; i < ControlObject_GetCount(s_pGroup); i++)
        ControlButton_Draw(s_apButton[i]);
}

/* ---- arrow keys ------------------------------------------------------------------ */

/* 0x209a7c size 128, with 0x209afc size 264 (UIWipeout_AdjustScrollPosition) and
 * 0x209ccc size 108 (UIWipeout_SetScrollPosition), which are SHOPUI's */
static void UIWipeout_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    SHOPUI_OnEnterNode(pNode);
    if (pNode != NULL && pNode->pControl != NULL)
        SHOPUI_AdjustScrollPosition(s_pScroll, pNode->pControl);
}

/* 0x209c64 size 104; OnExitNode (0x209c04 size 96) is SHOPUI's */
static void UIWipeout_InitGraph(void)
{
    int i;

    s_Graph.pCurrent = &s_aNode[0];
    s_Graph.fpOnSelect = UIWipeout_OnEnterNode;
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode;
    for (i = 0; i < ROW_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aNode[i], &s_aNode[(i + 1) % ROW_COUNT]);
    UIWipeout_OnEnterNode(s_Graph.pCurrent);
}

/* 0x209954 size 52 */
static void UIWipeout_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aNode, 0, sizeof s_aNode);
}

/* 0x209988 size 156 */
static void UIWipeout_PressButtonEvent(void)
{
    if (!KEY_bPressed)
        return;
    s_bPressed = 1;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP))
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN))
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
}

/* 0x209a24 size 88: the key that was still down when the party died does nothing */
static void UIWipeout_ReleaseButtonEvent(void)
{
    if (KEY_bReleased && s_bPressed && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
}

/* ---- the screen -------------------------------------------------------------------- */

/* 0x208730 size 1312: also notes the wipe-out in the settings, so that loading the
 * game costs experience (SAVE_Load) */
void Scene_Init_POPUP_SC_WIPEOUT(void)
{
    static const uint8_t aText[ROW_COUNT] = { TEXTDATA_GAMEOVER, TEXTDATA_REVIVE, TEXTDATA_SPECIAL_REVIVE };
    static const CONTROL_EXECUTEPROC afpExe[ROW_COUNT] = { Wipeout_ButtonGameOverExe, Wipeout_ButtonReviveExe,
                                                           Wipeout_ButtonReviveExe };
    static const CONTROL_DRAWPROC afpDraw[ROW_COUNT] = { Wipeout_DrawGameOver, Wipeout_DrawRevive,
                                                         Wipeout_DrawSpecialRevive };
    UIRECT rect;
    int64_t nHeight = 0;
    int64_t y = 0;
    int nFont, i;

    UI_SetRefreshLCDFlag(1);
    s_pBase = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    rect = ControlObject_GetAbsoluteRect(s_pBase);
    s_pWindow = UI_CreateGroupBaseControl(s_pBase, (rect.nW - WINDOW_WIDTH) / 2, (rect.nH - WINDOW_HEIGHT) / 2,
                                          WINDOW_WIDTH, WINDOW_HEIGHT);
    for (i = 0; i < ROW_COUNT; i++) {
        X_TEXTCTRL_InitTextControl(&s_aText[i]);
        X_TEXTCTRL_SetTextControl(&s_aText[i], MEMORYTEXT_GetText(TEXTDATABASE_GET(aText[i])->nText), TEXT_WIDTH,
                                  GRPX_ALIGN_LEFT, 1, COLOR_TEXT);
        nHeight += s_aText[i].nHeight + ROW_MARGIN;
    }

    nFont = GRPX_GetFontHeight(1);
    s_pScroll = ControlScroll_Create(s_pWindow, CONTROLSCROLL_VERTICAL, UIWipeout_MenuListScrollDraw);
    ControlObject_SetRect(s_pScroll, 0, nFont + 0x27, WINDOW_WIDTH, 0x173 - nFont);
    ControlScroll_SetBarData(s_pScroll, 0x1c2, 2, 0x16f - nFont);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    s_pGroup = UI_CreateGroupBaseControl(s_pScroll, 0, 0, WINDOW_WIDTH, nHeight);
    ControlScroll_SetOption(s_pScroll, nHeight, 0x38);
    ControlScroll_SetMinVariation(s_pScroll, 12);
    ControlScroll_SetTargetGroup(s_pScroll, s_pGroup);
    for (i = 0; i < ROW_COUNT; i++) {
        const int64_t h = s_aText[i].nHeight + ROW_MARGIN;

        s_apButton[i] = ControlButton_Create(s_pGroup, afpExe[i]);
        ControlObject_SetControlEventCallType(s_apButton[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apButton[i], 10, y, 0x1ba, h);
        ControlButton_SetDrawType(s_apButton[i], 5);
        ControlButton_SetDrawProc(s_apButton[i], afpDraw[i]);
        ControlButton_SetScrollControl(s_apButton[i], s_pScroll);
        s_aNode[i].pControl = s_apButton[i];
        y += h;
    }

    if (GAMEINFO_nActiveSlot < 4)
        APPINFO_nEtcInfo |= (uint8_t)(1 << (GAMEINFO_nActiveSlot + 1));
    APPINFO_Save();
    UIWipeout_InitGraph();
    s_bPressed = 0;
}

/* 0x2094ac size 532 */
static void Scene_Draw_POPUP_SC_WIPEOUT(void)
{
    UIRECT rect;
    int x, y;

    SHOPUI_DrawBackground();
    GRPX_Start();
    rect = ControlObject_GetAbsoluteRect(s_pWindow);
    x = (int)rect.nX + (int)rect.nW / 2;
    y = (int)rect.nY;
    UI_DrawBorderRect((int)rect.nX, y, rect.nW, rect.nH);
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_TITLE)->nText), x, y + 0x19,
                            GRPX_ALIGN_CENTER, 1);
    ControlScroll_Draw(s_pScroll);
    MENU_DrawLoc(IMAGE_WINDOW, 2, x, y + GRPX_GetFontHeight(1) + 0x27, GRPX_ALIGN_CENTER, 1);
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (KEY_usingInputCategory == 0) { /* over the message too (sic) */
        rect = ControlObject_GetAbsoluteRect(s_Graph.pCurrent->pControl);
        if (ControlObject_GetCursor(s_pGroup) != NULL)
            GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY + 2, (int)rect.nW, (int)rect.nH - 3, 0xff, 0x82, 0x3b,
                                  0xf);
    }
    GRPX_End();
}

/* 0x209244 size 36 */
void Scene_Process_POPUP_SC_WIPEOUT(void)
{
    ControlScroll_Process(s_pScroll);
    Scene_Draw_POPUP_SC_WIPEOUT();
}

/* 0x209268 size 116 */
void Scene_Terminate_POPUP_SC_WIPEOUT(void)
{
    int i;

    UIWipeout_Terminate();
    TouchHandle_DeleteControl(s_pBase);
    for (i = 0; i < ROW_COUNT; i++)
        X_TEXTCTRL_DestroyTextControl(&s_aText[i]);
}

/* 0x2092dc size 28 */
void Scene_Resume_POPUP_SC_WIPEOUT(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x2093f8 size 68 */
static void Scene_Event_KeyPress_POPUP_SC_WIPEOUT(void)
{
    if (!KEY_bPressed)
        return;
    if (KEY_usingInputCategory == 0)
        UIWipeout_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x20943c size 112 */
static void Scene_Event_KeyRelease_POPUP_SC_WIPEOUT(void)
{
    if (!KEY_bReleased)
        return;
    if (KEY_usingInputCategory == 0)
        UIWipeout_ReleaseButtonEvent();
    KEY_ResetReleased();
}

/* 0x2092f8 size 256. PORT: the original did nothing while a purchase was going on */
int64_t Scene_Event_POPUP_SC_WIPEOUT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_WIPEOUT();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_WIPEOUT();
    return 1;
}
