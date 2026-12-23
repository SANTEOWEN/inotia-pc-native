/* uirolldice.c - UIRollDice: rolls the hero's stats again, for an item each time. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/player.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/event_extern.h"
#include "game/event/questmenu.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"

#define IMAGE_FRAME 0x13
#define IMAGE_ARROW 0x14
#define LOC_TITLE   7
#define LOC_ARROW   7
enum { /* locs of UI_GetButtonImgGroup(3) (names invented) */
    LOC_ROLL     = 1,
    LOC_ROLL_OFF = 2,
    LOC_APPLY    = 6,
    LOC_CANCEL   = 7,
    LOC_ON       = 8
};
#define LOC_ROLL_ON 10 /* of UI_GetButtonImgGroup(0) */

enum { /* TEXTDATABASE rows (names invented) */
    TEXTDATA_ROLL_FAILED = 0xc,
    TEXTDATA_NOT_ROLLED  = 0x27,
    TEXTDATA_APPLY       = 0x28,
    TEXTDATA_CANCEL      = 0x29
};

#define STATUSDICE_ROLLED 1 /* STATUSDICE_nInfo */
#define STAT_COUNT        5
#define ROW_STEP          0x2c
#define COLOR_MORE        0xfffefe00u /* 0xAABBGGRR */
#define COLOR_SAME        0xff9ecbe2u
#define COLOR_LESS        0xff0000bfu

ControlObject *UIRollDice_Buttons[3];

static ControlObject *s_pBase;   /* 0x2e9490 */
static ControlObject *s_pWindow; /* 0x2e9498 */
static ControlObject *s_pRoll;   /* 0x2e94a0 */
static ControlObject *s_pApply;  /* 0x2e94a8 */
static ControlObject *s_pCancel; /* 0x2e94b0 */

/* 0x00174664 size 164 */
static int64_t UIRollDice_ButtonRollExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (!STATUSDICE_Roll(PLAYER_pMainPlayer->nClass, STATUSDICE_nType)) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_ROLL_FAILED, UIPOPUPMSG_BANNER, NULL, 0);
        return 1;
    }
    INVEN_RemoveItemData(STATUSDICE_GetItemID(), 1);
    SAVE_Save();
    STATUSDICE_nInfo |= STATUSDICE_ROLLED;
    if (INVEN_GetItemCount(STATUSDICE_GetItemID()) < 1)
        ControlObject_SetActive(s_pRoll, 0);
    UIEquip_RefreshItemArea();
    return 1;
}

/* 0x00174708 size 324 */
static void UIRollDice_DrawRollButton(ControlObject *pButton)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int x = (int)rect.nX - 0xc, y = (int)rect.nY - 9;

    if (ControlObject_GetActive(pButton) != CONTROL_ACTIVE_ON) {
        MENU_DrawLoc((int)UI_GetButtonImgGroup(3), LOC_ROLL_OFF, x, y, GRPX_ALIGN_LEFT, 1);
        return;
    }
    MENU_DrawLoc((int)UI_GetButtonImgGroup(3), LOC_ROLL, x, y, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc((int)UI_GetButtonImgGroup(0), LOC_ROLL_ON, x, y, GRPX_ALIGN_LEFT, 2);
}

/* The original passes STATUSDICE_Apply itself */
static void uirolldice_Apply(intptr_t nChar)
{
    STATUSDICE_Apply((CHAR *)nChar);
}

/* 0x0017484c size 108 */
static int64_t UIRollDice_ButtonApplyExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (STATUSDICE_nInfo & STATUSDICE_ROLLED)
        UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_APPLY, 0, UIPOPUPMSG_BANNER, uirolldice_Apply, NULL,
                                           (intptr_t)PLAYER_pMainPlayer);
    else
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NOT_ROLLED, UIPOPUPMSG_BANNER, NULL, 0);
    return 1;
}

/* 0x001748b8 size 260 */
static void UIRollDice_DrawApplyCancelButton(ControlObject *pButton)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int nImage = (int)UI_GetButtonImgGroup(3);
    const int x = (int)rect.nX - 0xe, y = (int)rect.nY - 0xd;

    MENU_DrawLoc(nImage, (int)ControlButton_GetDrawID(pButton), x, y, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(nImage, LOC_ON, x, y, GRPX_ALIGN_LEFT, 2);
}

/* 0x001749bc size 120 */
static int64_t UIRollDice_ButtonCancelExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (STATUSDICE_nInfo & STATUSDICE_ROLLED)
        UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_CANCEL, 0, UIPOPUPMSG_BANNER, UIRollDice_Free, NULL, 0);
    else
        UIRollDice_Free(0);
    return 1;
}

/* inlined, name invented */
static ControlObject *uirolldice_CreateButton(int64_t x, int64_t y, int64_t w, CONTROL_EXECUTEPROC fpExecute,
                                              CONTROL_DRAWPROC fpDraw)
{
    ControlObject *pButton = ControlButton_Create(s_pWindow, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, x, y, w, 0x37);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    return pButton;
}

/* 0x00174480 size 484 */
ControlObject *UIRollDice_CreateBaseControl(ControlObject *pParent)
{
    s_pBase = UI_CreateGroupBaseControl(pParent, 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pWindow = UI_CreateGroupBaseControl(s_pBase, 0x110, 0x6c, 0x1a0, 0x1bb);
    ControlObject_SetAnchor(s_pWindow, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    s_pRoll = uirolldice_CreateButton(0x91, 0x6c, 0x7d, UIRollDice_ButtonRollExe, UIRollDice_DrawRollButton);
    s_pApply = uirolldice_CreateButton(0x2b, 0x198, 0x96, UIRollDice_ButtonApplyExe,
                                       UIRollDice_DrawApplyCancelButton);
    ControlButton_SetDrawID(s_pApply, LOC_APPLY);
    s_pCancel = uirolldice_CreateButton(0xdf, 0x198, 0x96, UIRollDice_ButtonCancelExe,
                                        UIRollDice_DrawApplyCancelButton);
    ControlButton_SetDrawID(s_pCancel, LOC_CANCEL);
    UIRollDice_Buttons[0] = s_pRoll;
    UIRollDice_Buttons[1] = s_pApply;
    UIRollDice_Buttons[2] = s_pCancel;
    return s_pBase;
}

/* 0x00174a34 size 88 */
void UIRollDice_Create(void)
{
    ControlObject_SetActive(s_pBase, 1);
    ControlObject_SetShow(s_pBase, 1);
    ControlObject_SetActive(s_pRoll, 1);
    STATUSDICE_nInfo &= (uint8_t)~STATUSDICE_ROLLED;
}

/* 0x00174a8c size 52 */
void UIRollDice_Free(intptr_t nParam)
{
    (void)nParam;
    ControlObject_SetActive(s_pBase, 0);
    ControlObject_SetShow(s_pBase, 0);
    UIEquip_RestoreCurNode();
}

/* 0x00174ac0 size 36 */
int UIRollDice_IsOn(void)
{
    return ControlObject_GetActive(s_pBase) == CONTROL_ACTIVE_ON;
}

static void uirolldice_SetTextColor(void)
{
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
}

/* A stat: now, and what was rolled (inlined, name invented) */
static void uirolldice_DrawStat(int nStat, int x, int y)
{
    const int nNow = CHAR_GetStat(PLAYER_pMainPlayer, nStat);
    const int nNew = STATUSDICE_nStatus[nStat] + CHAR_GetStatWithoutBase(PLAYER_pMainPlayer, nStat);
    char szText[32];

    uirolldice_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(STATUSINFOBASE_GET(nStat)->nNameText), x + 0x5f, y - 2,
                            GRPX_ALIGN_CENTER, 1);
    UTIL_Itoa(nNow, szText);
    GRPX_DrawStringWithFont(szText, x + 0xaf, y - 1, GRPX_ALIGN_RIGHT, 1);
    MENU_DrawLoc(IMAGE_ARROW, LOC_ARROW, x + 0xca, y, GRPX_ALIGN_LEFT, 1);
    if (!(STATUSDICE_nInfo & STATUSDICE_ROLLED)) {
        GRPX_DrawStringWithFont("?", x + 0x11d, y - 1, GRPX_ALIGN_RIGHT, 1);
        return;
    }
    UTIL_Itoa(nNew, szText);
    GRPX_DrawStringWithFont(szText, x + 0x11d, y - 1, GRPX_ALIGN_RIGHT, 1);
    snprintf(szText, sizeof szText, nNew > nNow ? "+%d" : "%d", nNew - nNow);
    GRPX_SetFontColor(nNew > nNow ? COLOR_MORE : nNew == nNow ? COLOR_SAME : COLOR_LESS);
    GRPX_DrawStringWithFont(szText, x + 0x15a, y - 1, GRPX_ALIGN_RIGHT, 1);
}

/* 0x00174ae4 size 1000 */
void UIRollDice_Draw(void)
{
    UIRECT rect;
    char szText[32];
    int x, y, nMidX;

    if (!UIRollDice_IsOn())
        return;
    rect = ControlObject_GetAbsoluteRect(s_pWindow);
    x = (int)rect.nX;
    y = (int)rect.nY;
    nMidX = x + (int)(rect.nW / 2);
    GRPX_FillRectAlpha(x + 10, y + 10, (int)rect.nW - 20, (int)rect.nH - 20, 0xff000000u, 0x3c);
    UI_DrawBorderRect(x, y, rect.nW, rect.nH);
    MENU_DrawLoc(IMAGE_FRAME, LOC_TITLE, nMidX, y + 6, GRPX_ALIGN_CENTER, 1);
    uirolldice_SetTextColor();
    GRPX_DrawStringWithFont(ITEMSYSTEM_GetSimpleName(STATUSDICE_GetItemID()), nMidX,
                            y + 6 - (int)(GRPX_GetFontHeight(1) / 2), GRPX_ALIGN_CENTER, 1);
    ITEM_DrawByIDPorting(STATUSDICE_GetItemID(), nMidX - 0x2c, y + 0x48, 0, 0, 0);
    snprintf(szText, sizeof szText, "x %d", INVEN_GetItemCount(STATUSDICE_GetItemID()));
    uirolldice_SetTextColor();
    GRPX_DrawStringWithFont(szText, nMidX - 2, y + 0x36, GRPX_ALIGN_LEFT, 2);
    ControlButton_Draw(s_pRoll);
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE_FRAME), nMidX, y + 0xa5, 2, 0x44, 0x18e, 0xe, 0, 0, GRPX_ALIGN_CENTER, 1,
                    0);
    for (int i = 0; i < STAT_COUNT; i++)
        uirolldice_DrawStat(i, x, y + 0xc0 + i * ROW_STEP);
    ControlButton_Draw(s_pApply);
    ControlButton_Draw(s_pCancel);
}
