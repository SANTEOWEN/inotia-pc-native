/* fairymenu.c - see fairymenu.h. The frame, the title and the back button are those of the
 * settings. */
#include "game/menu/fairymenu.h"

#include <stddef.h>
#include <stdio.h>

#include "game/char/autoassist.h"
#include "game/char/fairy.h"
#include "game/menu/fairyicon.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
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
#define NOTE_SPACE  32 /* below the cards */
#define COLUMNS     2
#define ROWS        ((FAIRY_COUNT + COLUMNS - 1) / COLUMNS)

/* Places in a card */
#define NARROW    420 /* a card with less than this has a smaller picture */
#define ICON_SIZE 124
#define ICON_SIZE_NARROW 104
#define LINE_STEP 29
#define BAR_W     150
#define BAR_H     11

/* Pictures */
#define LOC_TITLE   0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_CHECK   25   /* of IMGSYS_UI_003 */
#define LOC_BACK_ON 2    /* of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK    3

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_apCard[FAIRY_COUNT];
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

static void fairymenu_DrawCard(ControlObject *pControl)
{
    static const uint8_t aTop[3] = {58, 48, 36}, aBottom[3] = {20, 17, 16};
    static const uint8_t aOutTop[3] = {104, 82, 48}, aOutBottom[3] = {38, 30, 22};
    static const uint8_t aEdge[3] = {112, 90, 58}, aEdgeOut[3] = {226, 203, 158};
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nFairy = (int)ControlObject_GetID(pControl);
    const FAIRYINFO *pInfo = FAIRY_GetInfo(nFairy);
    const int bHas = FAIRY_Has(nFairy);
    const int bOut = FAIRY_GetActive() == nFairy;
    const int bLit = MENU_IsPressed(pControl) || (KEY_usingInputCategory == 0 && s_nCursor == nFairy);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int nIcon = w < NARROW ? ICON_SIZE_NARROW : ICON_SIZE;
    const int nLeft = x + nIcon - 6;
    const int nLineY = y + h / 2 - LINE_STEP;

    SELECTMODE_FillCard(x, y, w, h, bOut || bLit ? aEdgeOut : aEdge, aEdge, bOut || bLit ? 100 : 60);
    SELECTMODE_FillCard(x + 2, y + 2, w - 4, h - 4, bOut ? aOutTop : aTop, bOut ? aOutBottom : aBottom, 96);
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

static void fairymenu_Draw(void)
{
    const UIRECT first = ControlObject_GetAbsoluteRect(s_apCard[0]);
    const int nMidX = (int)(s_nScreenW / 2);
    const int x = (int)first.nX - PAD, y = (int)first.nY - PAD;
    const int w = (int)(s_nScreenW - 2 * x), h = (int)s_nScreenH - FRAME_END - y;
    char szCount[16], szNote[96];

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
    snprintf(szNote, sizeof szNote, "Every fairy picks up items for you and uses a potion below %d%% HP.",
             AUTOASSIST_POTION_PERCENT);
    SELECTMODE_DrawText(szNote, nMidX, GAMEMENU_GetTextTop(y + h - 12 - NOTE_SPACE / 2, 0), GRPX_ALIGN_CENTER, 0,
                        COLOR_GOLD);
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void fairymenu_Layout(void)
{
    int64_t nFrameW, nCardW, nCardH;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nFrameW = s_nScreenW - 2 * SIDE_MIN < FRAME_W_MAX ? s_nScreenW - 2 * SIDE_MIN : FRAME_W_MAX;
    nCardW = (nFrameW - 2 * PAD - (COLUMNS - 1) * GAP) / COLUMNS;
    nCardH = (s_nScreenH - FRAME_TOP - FRAME_END - 2 * PAD - NOTE_SPACE - (ROWS - 1) * GAP) / ROWS / 2 * 2; /* FillCard draws steps of 2 */
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    for (int i = 0; i < FAIRY_COUNT; i++) {
        ControlObject_SetRect(s_apCard[i], (s_nScreenW - nFrameW) / 2 + PAD + i % COLUMNS * (nCardW + GAP),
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

    if (nNew >= 0 && nNew < FAIRY_COUNT && (nStep % COLUMNS == 0 || nNew / COLUMNS == s_nCursor / COLUMNS)) {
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
            FAIRYMENU_ButtonCardExe(s_apCard[s_nCursor]);
        }
        KEY_bPressed = 0;
    }
    return 1;
}
