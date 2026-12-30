/* fairymenu.c - see fairymenu.h. The frame, the title and the back button are those of the
 * settings. */
#include "game/menu/fairymenu.h"

#include <stddef.h>
#include <stdio.h>

#include "game/char/autoassist.h"
#include "game/char/fairy.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/menu/fairyicon.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen */
#define SIDE_MIN    84 /* for the back button */
#define FRAME_W_MAX 900
#define FRAME_TOP   84
#define FRAME_END   26
#define TITLE_Y     46
#define PAD         14
#define GAP         10
#define OPTION_H    62 /* the lowest row: what every fairy does */
#define COLUMNS     2
#define ROWS        ((FAIRY_COUNT + COLUMNS - 1) / COLUMNS)

/* What the keys can stand on after the fairies, the last row */
enum { CURSOR_LOOT = FAIRY_COUNT, CURSOR_POTION, CURSOR_COUNT };

/* Places in a card */
#define NARROW    420 /* a card with less than this has a smaller picture */
#define ICON_SIZE 124
#define ICON_SIZE_NARROW 104
#define LINE_STEP 29
#define BAR_W     150
#define BAR_H     11

/* Places in the lowest row */
#define OPTION_PAD   20
#define OPTION_STEP  26 /* from one line of text to the other */
#define ARROW_EDGE   24 /* from the side to the middle of an arrow */
#define ARROW_SCALE  56 /* percent */
#define POTION_X     82 /* the middle of the picture */
#define POTION_TEXT  118

/* Pictures */
#define LOC_TITLE   0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_CHECK   25   /* of IMGSYS_UI_003 */
#define LOC_BACK_ON 2    /* of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK    3
#define LOC_PREV    9 /* the next one is lit */
#define LOC_NEXT    11

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e
#define COLOR_NONE  0xf08070 /* no potion left */

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_apCard[FAIRY_COUNT];
static ControlObject *s_pLoot;
static ControlObject *s_apPotion[2]; /* the halves of one card: the potion before, the next one */
static int64_t s_nScreenW;
static int64_t s_nScreenH;
static int s_nCursor; /* for the keys */

static int64_t fairymenu_Close(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    return CONTROL_HANDLED;
}

int64_t FAIRYMENU_ButtonCardExe(ControlObject *pControl)
{
    for (int i = 0; i < FAIRY_COUNT; i++) {
        if (s_apCard[i] != pControl) {
            continue;
        }
        s_nCursor = i;
        if (FAIRY_Has(i)) {
            SOUNDSYSTEM_Play(2);
            FAIRY_SetActive(FAIRY_GetActive() == i ? FAIRY_NONE : i);
        }
    }
    return CONTROL_HANDLED;
}

int64_t FAIRYMENU_ButtonLootExe(ControlObject *pControl)
{
    (void)pControl;
    s_nCursor = CURSOR_LOOT;
    SOUNDSYSTEM_Play(2);
    FAIRY_SetLooting(!FAIRY_IsLooting());
    return CONTROL_HANDLED;
}

int64_t FAIRYMENU_ButtonPotionExe(ControlObject *pControl)
{
    s_nCursor = CURSOR_POTION;
    SOUNDSYSTEM_Play(2);
    FAIRY_SetPotion(FAIRY_GetNextPotion(pControl == s_apPotion[0] ? -1 : 1));
    return CONTROL_HANDLED;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static void fairymenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

static void fairymenu_DrawProgress(int nFairy, int x, int nMidY)
{
    int nGoal;
    const int nValue = FAIRY_GetProgress(nFairy, &nGoal);
    char szText[32];

    if (nGoal <= 1) {
        return;
    }
    GRPX_FillRectRGBAlpha(x, nMidY - BAR_H / 2, BAR_W, BAR_H, 120, 104, 80, 45);
    UIGameMenu_DrawCharacterInfoValueBar(x, nMidY - BAR_H / 2, BAR_W, 2, nValue, nGoal);
    snprintf(szText, sizeof szText, "%d / %d", nValue, nGoal);
    SELECTMODE_DrawText(szText, x + BAR_W + 12, GAMEMENU_GetTextTop(nMidY, 0), GRPX_ALIGN_LEFT, 0, COLOR_DIM);
}

static void fairymenu_FillCard(int x, int y, int w, int h, int bOut, int bLit)
{
    static const uint8_t aTop[3] = {58, 48, 36}, aBottom[3] = {20, 17, 16};
    static const uint8_t aOutTop[3] = {104, 82, 48}, aOutBottom[3] = {38, 30, 22};
    static const uint8_t aEdge[3] = {112, 90, 58}, aEdgeOut[3] = {226, 203, 158};

    SELECTMODE_FillCard(x, y, w, h, bOut || bLit ? aEdgeOut : aEdge, aEdge, bOut || bLit ? 100 : 60);
    SELECTMODE_FillCard(x + 2, y + 2, w - 4, h - 4, bOut ? aOutTop : aTop, bOut ? aOutBottom : aBottom, 96);
}

static int fairymenu_IsAtCursor(int nCursor)
{
    return KEY_usingInputCategory == 0 && s_nCursor == nCursor;
}

static void fairymenu_DrawCard(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nFairy = (int)ControlObject_GetID(pControl);
    const FAIRYINFO *pInfo = FAIRY_GetInfo(nFairy);
    const int bHas = FAIRY_Has(nFairy);
    const int bOut = FAIRY_GetActive() == nFairy;
    const int bLit = MENU_IsPressed(pControl) || fairymenu_IsAtCursor(nFairy);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int nIcon = w < NARROW ? ICON_SIZE_NARROW : ICON_SIZE;
    const int nLeft = x + nIcon - 6;
    int nLineY = y + h / 2 - LINE_STEP;
    int nGoal;

    FAIRY_GetProgress(nFairy, &nGoal);
    if (!bHas && nGoal > 1) {
        nLineY -= LINE_STEP / 2; /* a fourth line */
    }
    fairymenu_FillCard(x, y, w, h, bOut, bLit);
    FAIRYICON_Draw(nFairy, x + nIcon / 2 - 4, y + h / 2, nIcon, bHas ? 0 : 70);
    SELECTMODE_DrawText(pInfo->szName, nLeft, GAMEMENU_GetTextTop(nLineY, 1), GRPX_ALIGN_LEFT, 1,
                        bHas ? COLOR_GOLD : COLOR_DIM);
    if (bOut) {
        MENU_DrawLoc(IMGSYS_UI_003, LOC_CHECK, x + w - 32, y + 30, GRPX_ALIGN_CENTER, 1);
    }
    SELECTMODE_DrawText(pInfo->szBonus, nLeft, GAMEMENU_GetTextTop(nLineY + LINE_STEP, 0), GRPX_ALIGN_LEFT, 0,
                        bHas ? COLOR_BONUS : COLOR_DIM);
    if (bHas) {
        SELECTMODE_DrawText(bOut ? "Out. Tap to send it away." : "Tap to call it.", nLeft,
                            GAMEMENU_GetTextTop(nLineY + 2 * LINE_STEP, 0), GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
    } else {
        SELECTMODE_DrawText(pInfo->szSource, nLeft, GAMEMENU_GetTextTop(nLineY + 2 * LINE_STEP, 0), GRPX_ALIGN_LEFT, 0,
                            COLOR_TEXT);
        fairymenu_DrawProgress(nFairy, nLeft, nLineY + 3 * LINE_STEP - 4);
    }
}

/* The two lines of a card in the lowest row */
static void fairymenu_DrawOption(int x, int nMidY, const char *szName, const char *szText, unsigned nColor)
{
    SELECTMODE_DrawText(szName, x, GAMEMENU_GetTextTop(nMidY - OPTION_STEP / 2, 1), GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    SELECTMODE_DrawText(szText, x, GAMEMENU_GetTextTop(nMidY + OPTION_STEP / 2, 0), GRPX_ALIGN_LEFT, 0, nColor);
}

static void fairymenu_DrawLoot(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int bOn = FAIRY_IsLooting();

    fairymenu_FillCard(x, y, w, h, 0, MENU_IsPressed(pControl) || fairymenu_IsAtCursor(CURSOR_LOOT));
    fairymenu_DrawOption(x + OPTION_PAD, y + h / 2, "Auto loot", bOn ? "Picks up items near you" : "Leaves items on the ground",
                         COLOR_TEXT);
    SELECTMODE_DrawText(bOn ? "On" : "Off", x + w - OPTION_PAD, GAMEMENU_GetTextTop(y + h / 2, 1), GRPX_ALIGN_RIGHT, 1,
                        bOn ? COLOR_BONUS : COLOR_DIM);
}

static void fairymenu_DrawArrow(ControlObject *pControl, int nLoc, int x, int y)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLE_SETTINGS_01, nLoc + (MENU_IsPressed(pControl) != 0), x, y, ARROW_SCALE, 1, 0);
}

static void fairymenu_DrawPotion(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_apPotion[0]);
    const int x = (int)rect.nX, y = (int)rect.nY, h = (int)rect.nH;
    const int w = 2 * (int)rect.nW;
    const int nPotion = FAIRY_GetPotion();
    char szText[64];

    fairymenu_FillCard(x, y, w, h, 0, fairymenu_IsAtCursor(CURSOR_POTION));
    fairymenu_DrawArrow(s_apPotion[0], LOC_PREV, x + ARROW_EDGE, y + h / 2);
    fairymenu_DrawArrow(s_apPotion[1], LOC_NEXT, x + w - ARROW_EDGE, y + h / 2);
    if (nPotion == FAIRY_POTION_AUTO) {
        snprintf(szText, sizeof szText, "Best fit, below %d%% HP", AUTOASSIST_POTION_PERCENT);
        fairymenu_DrawOption(x + 2 * ARROW_EDGE + 8, y + h / 2, "Auto potion", szText, COLOR_TEXT);
    } else {
        const int nCount = INVEN_GetItemCount(nPotion);

        ITEM_DrawByIDPorting(nPotion, x + POTION_X, y + h / 2 - 2, 0, 0, 0);
        snprintf(szText, sizeof szText, "Below %d%% HP, %d left", AUTOASSIST_POTION_PERCENT, nCount);
        fairymenu_DrawOption(x + POTION_TEXT, y + h / 2, MEMORYTEXT_GetText(ITEMDATABASE_GET(nPotion)->nNameText), szText,
                             nCount > 0 ? COLOR_TEXT : COLOR_NONE);
    }
}

static void fairymenu_Draw(void)
{
    const UIRECT first = ControlObject_GetAbsoluteRect(s_apCard[0]);
    const int nMidX = (int)(s_nScreenW / 2);
    const int x = (int)first.nX - PAD, y = (int)first.nY - PAD;
    const int w = (int)(s_nScreenW - 2 * x), h = (int)s_nScreenH - FRAME_END - y;
    char szCount[16];

    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 50);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, TITLE_Y, 100, 1, 0);
    SELECTMODE_DrawText("Fairies", nMidX, GAMEMENU_GetTextTop(TITLE_Y, 1), GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    snprintf(szCount, sizeof szCount, "%d / %d", FAIRY_GetCount(), FAIRY_COUNT);
    SELECTMODE_DrawText(szCount, x + w - 12, GAMEMENU_GetTextTop(TITLE_Y, 1), GRPX_ALIGN_RIGHT, 1, COLOR_GOLD);
    for (int i = 0; i < FAIRY_COUNT; i++) {
        ControlButton_Draw(s_apCard[i]);
    }
    ControlButton_Draw(s_pLoot);
    fairymenu_DrawPotion();
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void fairymenu_Layout(void)
{
    int64_t nFrameW, nCardW, nCardH, nLeft, nTop;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nFrameW = s_nScreenW - 2 * SIDE_MIN < FRAME_W_MAX ? s_nScreenW - 2 * SIDE_MIN : FRAME_W_MAX;
    nCardW = (nFrameW - 2 * PAD - (COLUMNS - 1) * GAP) / COLUMNS;
    nCardH = (s_nScreenH - FRAME_TOP - FRAME_END - 2 * PAD - OPTION_H - ROWS * GAP) / ROWS / 2 * 2; /* FillCard draws steps of 2 */
    nLeft = (s_nScreenW - nFrameW) / 2 + PAD;
    nTop = FRAME_TOP + PAD + ROWS * (nCardH + GAP);
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    ControlObject_SetRect(s_pLoot, nLeft, nTop, nCardW, OPTION_H);
    for (int i = 0; i < 2; i++) {
        ControlObject_SetRect(s_apPotion[i], nLeft + nCardW + GAP + i * (nCardW / 2), nTop, nCardW / 2, OPTION_H);
    }
    for (int i = 0; i < FAIRY_COUNT; i++) {
        ControlObject_SetRect(s_apCard[i], nLeft + i % COLUMNS * (nCardW + GAP),
                              FRAME_TOP + PAD + i / COLUMNS * (nCardH + GAP), nCardW, nCardH);
    }
}

void Scene_Init_POPUP_SC_FAIRIES(void)
{
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01);
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = ControlButton_Create(s_pScene, fairymenu_Close);
    ControlObject_SetControlEventCallType(s_pBack, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    ControlButton_SetDrawType(s_pBack, 5);
    ControlButton_SetDrawProc(s_pBack, fairymenu_DrawBack);
    for (int i = 0; i < FAIRY_COUNT; i++) {
        s_apCard[i] = ControlButton_Create(s_pScene, FAIRYMENU_ButtonCardExe);
        ControlObject_SetControlEventCallType(s_apCard[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetID(s_apCard[i], (unsigned)i);
        ControlButton_SetDrawType(s_apCard[i], 5);
        ControlButton_SetDrawProc(s_apCard[i], fairymenu_DrawCard);
    }
    s_pLoot = ControlButton_Create(s_pScene, FAIRYMENU_ButtonLootExe);
    ControlObject_SetControlEventCallType(s_pLoot, CONTROL_CALL_ON_RELEASE);
    ControlButton_SetDrawType(s_pLoot, 5);
    ControlButton_SetDrawProc(s_pLoot, fairymenu_DrawLoot);
    for (int i = 0; i < 2; i++) {
        s_apPotion[i] = ControlButton_Create(s_pScene, FAIRYMENU_ButtonPotionExe); /* fairymenu_DrawPotion draws both */
        ControlObject_SetControlEventCallType(s_apPotion[i], CONTROL_CALL_ON_RELEASE);
    }
    s_nCursor = FAIRY_GetActive() != FAIRY_NONE ? FAIRY_GetActive() : 0;
    fairymenu_Layout();
}

void Scene_Process_POPUP_SC_FAIRIES(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        fairymenu_Layout();
    }
    GAMEMENU_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pBack);
    fairymenu_Draw();
    if (UIPopupMsg_bOn) {
        UIPopupMsg_Draw();
    }
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_FAIRIES(void)
{
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLESLOT_01);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = s_pBack = NULL;
}

void Scene_Resume_POPUP_SC_FAIRIES(void)
{
}

static void fairymenu_MoveCursor(int nStep)
{
    const int nNew = s_nCursor + nStep;

    if (nNew >= 0 && nNew < CURSOR_COUNT && (nStep % COLUMNS == 0 || nNew / COLUMNS == s_nCursor / COLUMNS)) {
        s_nCursor = nNew;
        SOUNDSYSTEM_Play(1);
    }
}

int64_t Scene_Event_POPUP_SC_FAIRIES(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pScene, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            fairymenu_Close(NULL);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
            fairymenu_MoveCursor(-COLUMNS);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
            fairymenu_MoveCursor(COLUMNS);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
            fairymenu_MoveCursor(-1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
            fairymenu_MoveCursor(1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            if (s_nCursor == CURSOR_LOOT) {
                FAIRYMENU_ButtonLootExe(s_pLoot);
            } else if (s_nCursor == CURSOR_POTION) {
                FAIRYMENU_ButtonPotionExe(s_apPotion[1]);
            } else {
                FAIRYMENU_ButtonCardExe(s_apCard[s_nCursor]);
            }
        }
        KEY_bPressed = 0;
    }
    return 1;
}
