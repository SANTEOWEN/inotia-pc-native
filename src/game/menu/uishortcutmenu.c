/* uishortcutmenu.c - putting a skill or an item on the shortcut bar: the bar
 * over the darkened game; a tap on a place puts it there. */
#include <stddef.h>

#include "game/char/player.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/hud/hud.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"

#define IMAGE  IMGSYS_UI_015
#define CENTER GRPX_ALIGN_CENTER

#define PLACE_COUNT 6 /* on a page of the bar */
#define PAGE_COUNT  2

/* As on the screen while playing, from the right and the bottom edge
 * (inline in the original) */
static const int16_t s_aPlace[PLACE_COUNT][2] = {{0x1ce, 0x59}, {0x16a, 0x59}, {0x106, 0x59},
                                                 {0xf9, 0xb3},  {0xb5, 0xf2},  {0x57, 0xf5}};

static ControlObject *s_pBase;                /* 0x2e94d8 */
static ControlObject *s_pClose;               /* 0x2e94e0 */
static ControlObject *s_pPlaceGroup;          /* 0x2e94e8 */
static ControlObject *s_apPlace[PLACE_COUNT]; /* 0x2e94f0 */
static ControlObject *s_pScroll;              /* 0x2e9520 */
static int   UIShortcutMenu_i32Page;
static uint8_t UIShortcutMenu_bSuccessFlag;
static int   UIShortcutMenu_i32PressedIndex; /* 0..5, -1 none */
static int   UIShortcutMenu_i32Type;         /* SHORTCUTMENU_* */
static void *UIShortcutMenu_pData;
static uint8_t bExit; /* closing already */

/* 0x174ecc size 648 */
void UIShortcutMenu_CreateControl(void)
{
    int64_t w = SGL_GetScreenWidth(), h = SGL_GetScreenHeight();
    int     nAnchor = CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER);

    s_pBase = UI_CreateGroupBaseControl(InputLayer_GetMenu(), CalcResolutionWidth(),
                                        CalcResolutionHeight(), w, h);
    ControlObject_SetAnchor(s_pBase, nAnchor);
    s_pClose = ControlButton_Create(s_pBase, UIShortcutMenu_ButtonCloseExe);
    UIGameMenu_InitBackButton(s_pClose);
    s_pPlaceGroup = UI_CreateGroupBaseControl(s_pBase, w - CalcResolutionWidth() - 0x1ce,
                                              h - CalcResolutionHeight() - 0xf5, 0, 0);
    ControlObject_SetAnchor(s_pPlaceGroup, nAnchor);
    for (int i = 0; i < PLACE_COUNT; i++) {
        ControlObject *pPlace = ControlObject_AddControlObject(s_pPlaceGroup, 0, 0, 3,
                                                               UIShortcutMenu_Shortcut_EventProc);

        ControlObject_SetControlProc(pPlace, UIShortcutMenu_Shortcut_ControlEventProc);
        ControlObject_SetRect(pPlace, 0x1ce - s_aPlace[i][0], 0xf5 - s_aPlace[i][1], 0x50, 0x50);
        TouchHandle_UnuseControlEventMove(pPlace);
        TouchHandle_UnuseControlEventOn(pPlace);
        TouchHandle_UnuseControlEventMovePointer(pPlace);
        s_apPlace[i] = pPlace;
    }
    s_pScroll = GAMEMENU_CreateButton(s_pBase, UIShortcutMenu_ButtonScrollExe,
                                      UIShortcutMenu_DrawScrollButton, CONTROL_CALL_ON_RELEASE,
                                      w - CalcResolutionWidth() - 0x4e,
                                      h - CalcResolutionHeight() - 0x147, 0x4b, 0x4b);
    ControlObject_SetFocusType(s_pScroll, 0);
    ControlObject_SetAnchor(s_pScroll, nAnchor);
}

/* 0x175154 size 84 */
int64_t UIShortcutMenu_ButtonCloseExe(ControlObject *pButton)
{
    (void)pButton;
    if (bExit)
        return CONTROL_HANDLED;
    bExit = 1;
    if (UIShortcutMenu_i32Type == SHORTCUTMENU_SKILL)
        UISkill_RefreshSelectedDescMenu();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    return CONTROL_HANDLED;
}

/* 0x1751a8 size 4 */
int64_t UIShortcutMenu_Shortcut_EventProc(ControlObject *pControl, int64_t nInput,
                                          const void *pParam, void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* Name invented: puts what the menu was opened for on place nIndex, 0..11 */
static void PutShortcut(int nIndex)
{
    if (UIShortcutMenu_i32Type == SHORTCUTMENU_ITEM) {
        PLAYER_PutShortcut(PARTY_GetMenuCharacter(), nIndex, CHAR_SHORTCUT_ITEM,
                           ITEM_GetID(UIShortcutMenu_pData));
    } else {
        SOUNDSYSTEM_Play(0x12);
        PLAYER_PutShortcut(PARTY_GetMenuCharacter(), nIndex, CHAR_SHORTCUT_ACT,
                           ((const SKILLINFO *)UIShortcutMenu_pData)->nActID);
    }
}

/* 0x1751ac size 476: put there when touched, closed when let go; the finger
 * leaving the place takes it back */
int64_t UIShortcutMenu_Shortcut_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                                 const TOUCHPOINT *pPoint, void *pParam)
{
    int nIndex = (int)UI_GetChildIndex(pControl, s_pPlaceGroup);

    (void)pPoint;
    (void)pParam;
    if (nIndex < 0) /* PORT: check added */
        return CONTROL_NOT_HANDLED;
    nIndex += UIShortcutMenu_i32Page * PLACE_COUNT;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        PutShortcut(nIndex);
        UIShortcutMenu_bSuccessFlag = 1;
        UIShortcutMenu_i32PressedIndex = nIndex % PLACE_COUNT;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        if (PLAYER_ShortcutBar[nIndex].nType != CHAR_SHORTCUT_NONE) {
            UIShortcutMenu_bSuccessFlag = 1;
            PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
            UIShortcutMenu_ButtonCloseExe(NULL);
        }
        break;
    case CONTROL_EVENT_FOCUS:
        return CONTROL_HANDLED;
    case CONTROL_EVENT_UNFOCUS:
        if (!UIShortcutMenu_bSuccessFlag)
            PLAYER_RemoveShortcut(PARTY_GetMenuCharacter(), nIndex);
        if (nIndex % PLACE_COUNT != UIShortcutMenu_i32PressedIndex)
            return CONTROL_HANDLED;
        break;
    default:
        return CONTROL_NOT_HANDLED;
    }
    UIShortcutMenu_i32PressedIndex = -1;
    return CONTROL_HANDLED;
}

/* 0x175388 size 36 */
int64_t UIShortcutMenu_ButtonScrollExe(ControlObject *pButton)
{
    (void)pButton;
    UIShortcutMenu_i32Page = (UIShortcutMenu_i32Page + 1) % PAGE_COUNT;
    return CONTROL_HANDLED;
}

/* 0x1753ac size 272 */
void UIShortcutMenu_DrawScrollButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMAGE, 3, x, y, CENTER, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(IMAGE, 4, x, y, CENTER, 2);
}

/* 0x1754bc size 12 */
ControlObject *UIShortcutMenu_GetBaseControl(void)
{
    return s_pBase;
}

/* 0x1754c8 size 104 */
void UIShortcutMenu_Create(int nType, void *pData)
{
    bExit = 0;
    UIShortcutMenu_i32Page = 0;
    UIShortcutMenu_bSuccessFlag = 0;
    UIShortcutMenu_i32PressedIndex = -1;
    UIShortcutMenu_i32Type = nType;
    UIShortcutMenu_pData = pData;
    UIShortcutMenu_CreateControl();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_SHORTCUT_MENU);
}

/* 0x175530 size 12 */
void UIShortcutMenu_Free(void)
{
    TouchHandle_DeleteControl(s_pBase);
}

/* Name invented: the round place and in it the item or the icon of the skill */
static void DrawPlace(int x, int y, int nType, int nItemID, int nIcon)
{
    MENU_DrawLoc(IMAGE, 5, x, y, CENTER, 1);
    MENU_DrawLoc(IMAGE, 0xb, x, y, CENTER, 1);
    if (nType == CHAR_SHORTCUT_ITEM) {
        ITEM_DrawByIDPorting(nItemID, x, y, 0, 0, 0);
    } else if (nType == CHAR_SHORTCUT_ACT) {
        int nImage = CONVERTSKILL_GetIconGroup(nIcon);
        int nLoc = CONVERTSKILL_GetIconIndex(nIcon);

        if (nImage != -1 && nLoc != -1)
            GAMEMENU_DrawAlpha(nImage, nLoc, x, y, CENTER, 1, 20);
    }
}

/* 0x17553c size 672 */
void UIShortcutMenu_Draw(void)
{
    UIRECT rect;

    ControlButton_Draw(s_pClose);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(TEXTDATABASE_GET(0x92)->nText),
                            SGL_GetScreenWidth() / 2, 0x6e, GRPX_ALIGN_CENTER, 3);
    rect = ControlObject_GetAbsoluteRect(s_pPlaceGroup);
    if (UIShortcutMenu_i32Type == SHORTCUTMENU_ITEM)
        DrawPlace((int)rect.nX, (int)rect.nY - 0x14, CHAR_SHORTCUT_ITEM,
                  ITEM_GetID(UIShortcutMenu_pData), 0);
    else
        DrawPlace((int)rect.nX, (int)rect.nY - 0x14, CHAR_SHORTCUT_ACT, 0,
                  ACTDATABASE_GET(((const SKILLINFO *)UIShortcutMenu_pData)->nActID)->nIcon);
    for (unsigned i = 0; i < PLACE_COUNT; i++)
        UIShortcutMenu_DrawShortcutControl(ControlObject_GetChild(s_pPlaceGroup, i));
    ControlButton_Draw(s_pScroll);
}

/* 0x1757dc size 508 */
void UIShortcutMenu_DrawShortcutControl(ControlObject *pControl)
{
    int64_t nIndex =
        UI_GetChildIndex(pControl, s_pPlaceGroup) + UIShortcutMenu_i32Page * PLACE_COUNT;
    const PLAYERSHORTCUT *pShortcut = &PLAYER_ShortcutBar[nIndex];
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    int    x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    DrawPlace(x, y, pShortcut->nType, pShortcut->nID, pShortcut->nIcon);
    /* (sic) the pressed place counts within the page, so never on the second */
    if (UIShortcutMenu_i32PressedIndex >= 0 && UIShortcutMenu_i32PressedIndex == nIndex)
        MENU_DrawLoc(IMAGE, 0x11, x, y, CENTER, 2);
}

/* 0x1759d8 size 4 */
void UIShortcutMenu_PressButtonEvent(void)
{
}

#define KEYSET_CLOSE 0xe /* name invented */

/* 0x1759dc size 508: the keys of the bar */
void UIShortcutMenu_ReleaseButtonEvent(void)
{
    for (int i = PLACE_COUNT - 1; i >= 0; i--) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_SHORTCUT + i)) {
            PutShortcut(i + UIShortcutMenu_i32Page * PLACE_COUNT);
            UIShortcutMenu_i32PressedIndex = -1;
            break;
        }
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_CLOSE)) {
        PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
        UIShortcutMenu_ButtonCloseExe(NULL);
        UIShortcutMenu_i32PressedIndex = -1;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_SCROLL_SHORTCUT))
        UIShortcutMenu_ButtonScrollExe(NULL);
}

/* ---- the scene ------------------------------------------------------------------------- */

/* 0x206f60 size 140 */
static void Scene_Draw_POPUP_SC_SHORTCUT_MENU(void)
{
    GAMEMENU_DrawBackground();
    GRPX_Start();
    UIShortcutMenu_Draw();
    GRPX_End();
}

/* 0x206d9c size 28: the controls are made by UIShortcutMenu_Create */
void Scene_Init_POPUP_SC_SHORTCUT_MENU(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x206db8 size 140 */
void Scene_Process_POPUP_SC_SHORTCUT_MENU(void)
{
    Scene_Draw_POPUP_SC_SHORTCUT_MENU();
}

/* 0x206e44 size 32 */
void Scene_Terminate_POPUP_SC_SHORTCUT_MENU(void)
{
    UIShortcutMenu_Free();
    UI_SetRefreshLCDFlag(1);
}

/* 0x206fec size 28 */
void Scene_Resume_POPUP_SC_SHORTCUT_MENU(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x206ef8 size 52 */
static void Scene_Event_KeyPress_POPUP_SC_SHORTCUT_MENU(void)
{
    if (!KEY_bPressed)
        return;
    UIShortcutMenu_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x206f2c size 52 */
static void Scene_Event_KeyRelease_POPUP_SC_SHORTCUT_MENU(void)
{
    if (!KEY_bReleased)
        return;
    UIShortcutMenu_ReleaseButtonEvent();
    KEY_bPressed = 0;
}

/* 0x206e64 size 148 */
int64_t Scene_Event_POPUP_SC_SHORTCUT_MENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(UIShortcutMenu_GetBaseControl(), nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_SHORTCUT_MENU();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_SHORTCUT_MENU();
    return 0;
}
