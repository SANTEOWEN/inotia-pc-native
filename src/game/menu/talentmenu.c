/* talentmenu.c - PORT: the scene TALENTS, the talents of Fire as a tree (char/firetalent.h). Nothing here is
 * in the original. The frame, the title and the back button are those of the settings. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/firetalent.h"
#include "game/event/trialart.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/char/char_extern.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen */
#define SIDE_MIN    84 /* for the back button */
#define FRAME_W_MAX 900
#define FRAME_TOP   84
#define FRAME_END   26
#define TITLE_Y     46
#define PAD         14
#define TREE_SHARE  52 /* percent of the width, the rest is for the text */
#define NODE_SIZE   88
#define ICON_SIZE   64
#define NAME_STEP   14 /* below a node */
#define BUTTON_H    58
#define BUTTON_GAP  12
#define TEXT_LINE   26

/* Pictures */
#define LOC_TITLE   0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_BACK_ON 2    /* of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK    3

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_FIRE  0xff9a3c
#define COLOR_DIM   0xa39c8e
#define COLOR_NONE  0xf08070

enum { BUTTON_LEARN, BUTTON_RESET, BUTTON_COUNT };

static const struct {
    int nColumn; /* 0..4, the middle is 2 */
    int nRow;
} s_aPlace[FIRETALENT_COUNT] = {{2, 0}, {1, 1}, {3, 1}, {3, 2}, {1, 2}};

static ControlObject *s_pScene;
static ControlObject *s_pBack;
static ControlObject *s_apNode[FIRETALENT_COUNT];
static ControlObject *s_apButton[BUTTON_COUNT];
static int64_t s_nScreenW, s_nScreenH;
static int s_nFrameX, s_nFrameW, s_nFrameH;
static int s_nSelected;
static X_TEXTCTRL s_Text;

static void talentmenu_SetText(void)
{
    const FIRETALENTINFO *pInfo = FIRETALENT_GetInfo(s_nSelected);
    const int nRank = FIRETALENT_GetRank(s_nSelected);
    char szText[256];

    snprintf(szText, sizeof szText, pInfo->szText, pInfo->aszValue[nRank > 0 ? nRank - 1 : 0]);
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, szText, s_nFrameW * (100 - TREE_SHARE) / 100 - 2 * PAD - 16, 0, 1, 0xffffffff);
}

static void talentmenu_Select(int nTalent)
{
    s_nSelected = nTalent;
    talentmenu_SetText();
}

static int64_t talentmenu_Close(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    return CONTROL_HANDLED;
}

static int64_t talentmenu_ButtonNodeExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    talentmenu_Select((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t talentmenu_ButtonLearnExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(FIRETALENT_Learn(s_nSelected) ? 9 : 0);
    talentmenu_SetText();
    return CONTROL_HANDLED;
}

static int64_t talentmenu_ButtonResetExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    FIRETALENT_Reset();
    talentmenu_SetText();
    return CONTROL_HANDLED;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static void talentmenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

static void talentmenu_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nColor)
{
    SELECTMODE_DrawText(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont, nColor);
}

/* From a talent to the one that needs it: down, across, down. Bright once it is open */
static void talentmenu_DrawLine(int nTalent)
{
    const int nNeed = FIRETALENT_GetInfo(nTalent)->nNeed;
    const int bOpen = FIRETALENT_IsOpen(nTalent);
    const int r = bOpen ? 246 : 92, g = bOpen ? 136 : 80, b = bOpen ? 44 : 66;
    UIRECT from, to;
    int nX1, nX2, nY1, nY2;

    if (nNeed < 0) {
        return;
    }
    from = ControlObject_GetAbsoluteRect(s_apNode[nNeed]);
    to = ControlObject_GetAbsoluteRect(s_apNode[nTalent]);
    nX1 = (int)(from.nX + from.nW / 2);
    nX2 = (int)(to.nX + to.nW / 2);
    nY1 = (int)(from.nY + from.nH / 2);
    nY2 = (int)to.nY;
    if (nX1 != nX2) { /* out of the side of the first one */
        GRPX_FillRectRGBAlpha(nX1 < nX2 ? nX1 : nX2, nY1 - 2, (nX1 < nX2 ? nX2 - nX1 : nX1 - nX2) + 2, 4, r, g, b, 100);
        nY1 -= 2;
    }
    GRPX_FillRectRGBAlpha(nX2 - 2, nY1, 4, nY2 - nY1, r, g, b, 100);
}

static void talentmenu_DrawNode(ControlObject *pControl)
{
    static const uint8_t aTop[3] = {58, 48, 36}, aBottom[3] = {20, 17, 16};
    static const uint8_t aOnTop[3] = {126, 58, 26}, aOnBottom[3] = {48, 18, 16};
    static const uint8_t aEdge[3] = {112, 90, 58}, aLit[3] = {255, 226, 150};
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nTalent = (int)ControlObject_GetID(pControl);
    const int nRank = FIRETALENT_GetRank(nTalent);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const int bOn = nTalent == s_nSelected || MENU_IsPressed(pControl);

    SELECTMODE_FillCard(x, y, w, h, bOn ? aLit : aEdge, bOn ? aLit : aEdge, 100);
    SELECTMODE_FillCard(x + 3, y + 3, w - 6, h - 6, nRank > 0 ? aOnTop : aTop, nRank > 0 ? aOnBottom : aBottom, 100);
    TRIALICON_Draw(TRIALICON_TALENTS + nTalent, x + (w - ICON_SIZE) / 2, y + (h - ICON_SIZE) / 2 - 5, GRPX_ALIGN_LEFT, 0,
                   !FIRETALENT_IsOpen(nTalent));
    for (int i = 0; i < FIRETALENT_RANKS; i++) { /* a light for each rank */
        const int nLeft = x + w / 2 - 27 + i * 19;

        GRPX_FillRectRGBAlpha(nLeft, y + h - 14, 16, 7, 0, 0, 0, 100);
        if (i < nRank) {
            GRPX_FillRectRGBAlpha(nLeft + 1, y + h - 13, 14, 5, 255, 178, 60, 100);
        }
    }
    talentmenu_DrawText(FIRETALENT_GetInfo(nTalent)->szName, x + w / 2, y + h + NAME_STEP, GRPX_ALIGN_CENTER, 0,
                        FIRETALENT_IsOpen(nTalent) ? COLOR_TEXT : COLOR_DIM);
}

static void talentmenu_DrawLearn(ControlObject *pControl)
{
    GAMEMENU_DrawTextButton(pControl, "Learn", FIRETALENT_CanLearn(s_nSelected));
}

static void talentmenu_DrawReset(ControlObject *pControl)
{
    GAMEMENU_DrawTextButton(pControl, "Reset all", 1);
}

/* The chosen talent, right of the tree */
static void talentmenu_DrawInfo(void)
{
    const FIRETALENTINFO *pInfo = FIRETALENT_GetInfo(s_nSelected);
    const int nRank = FIRETALENT_GetRank(s_nSelected);
    const int x = s_nFrameX + s_nFrameW * TREE_SHARE / 100 + PAD;
    int y = FRAME_TOP + PAD + 18;
    char szText[96];

    talentmenu_DrawText(pInfo->szName, x, y, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    snprintf(szText, sizeof szText, "Rank %d / %d", nRank, FIRETALENT_RANKS);
    talentmenu_DrawText(szText, s_nFrameX + s_nFrameW - PAD - 8, y, GRPX_ALIGN_RIGHT, 0, COLOR_TEXT);
    y += 24;
    X_TEXTCTRL_DrawTextControl(&s_Text, x, y);
    y += s_Text.nHeight + 24;
    for (int i = 0; i < FIRETALENT_RANKS; i++) {
        snprintf(szText, sizeof szText, "Rank %d:  %s", i + 1, pInfo->aszValue[i]);
        talentmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, 0, i + 1 == nRank ? COLOR_FIRE : i < nRank ? COLOR_TEXT : COLOR_DIM);
        y += TEXT_LINE;
    }
    y += 8;
    if (!FIRETALENT_IsOpen(s_nSelected)) {
        snprintf(szText, sizeof szText, "Learn %s first", FIRETALENT_GetInfo(pInfo->nNeed)->szName);
        talentmenu_DrawText(szText, x, y, GRPX_ALIGN_LEFT, 0, COLOR_NONE);
    } else if (nRank < FIRETALENT_RANKS && FIRETALENT_GetPoints() == 0) {
        talentmenu_DrawText("Clear the Fire trial for a point", x, y, GRPX_ALIGN_LEFT, 0, COLOR_NONE);
    }
}

static void talentmenu_Draw(void)
{
    const int nMidX = (int)(s_nScreenW / 2);
    const int x = s_nFrameX, y = FRAME_TOP, w = s_nFrameW, h = s_nFrameH;
    char szPoints[32];

    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 60);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, TITLE_Y, 100, 1, 0);
    talentmenu_DrawText("Fire talents", nMidX, TITLE_Y, GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    snprintf(szPoints, sizeof szPoints, "Points: %d", FIRETALENT_GetPoints());
    talentmenu_DrawText(szPoints, x + w - 12, TITLE_Y, GRPX_ALIGN_RIGHT, 1,
                        FIRETALENT_GetPoints() > 0 ? COLOR_BONUS : COLOR_GOLD);
    GRPX_FillRectRGBAlpha(x + w * TREE_SHARE / 100, y + PAD, 2, h - 2 * PAD, 112, 90, 58, 60);
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        talentmenu_DrawLine(i);
    }
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        ControlButton_Draw(s_apNode[i]);
    }
    talentmenu_DrawInfo();
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlButton_Draw(s_apButton[i]);
    }
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void talentmenu_Layout(void)
{
    int nTreeW, nInfoX, nButtonW, nStep;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    s_nFrameW = (int)(s_nScreenW - 2 * SIDE_MIN < FRAME_W_MAX ? s_nScreenW - 2 * SIDE_MIN : FRAME_W_MAX);
    s_nFrameX = (int)(s_nScreenW - s_nFrameW) / 2;
    s_nFrameH = (int)s_nScreenH - FRAME_TOP - FRAME_END;
    nTreeW = s_nFrameW * TREE_SHARE / 100;
    nStep = (s_nFrameH - 2 * PAD) / 3;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        ControlObject_SetRect(s_apNode[i], s_nFrameX + nTreeW * (2 * s_aPlace[i].nColumn + 1) / 10 - NODE_SIZE / 2,
                              FRAME_TOP + PAD + s_aPlace[i].nRow * nStep + (nStep - NODE_SIZE - 2 * NAME_STEP) / 2,
                              NODE_SIZE, NODE_SIZE);
    }
    nInfoX = s_nFrameX + nTreeW + PAD;
    nButtonW = (s_nFrameW - nTreeW - 2 * PAD - BUTTON_GAP) / 2;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlObject_SetRect(s_apButton[i], nInfoX + i * (nButtonW + BUTTON_GAP),
                              FRAME_TOP + s_nFrameH - PAD - BUTTON_H, nButtonW, BUTTON_H);
    }
    talentmenu_SetText();
}

static ControlObject *talentmenu_CreateButton(CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw)
{
    ControlObject *pButton = ControlButton_Create(s_pScene, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    return pButton;
}

void Scene_Init_POPUP_SC_TALENTS(void)
{
    UI_SetRefreshLCDFlag(1);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01);
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = talentmenu_CreateButton(talentmenu_Close, talentmenu_DrawBack);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        s_apNode[i] = talentmenu_CreateButton(talentmenu_ButtonNodeExe, talentmenu_DrawNode);
        ControlObject_SetID(s_apNode[i], (unsigned)i);
    }
    s_apButton[BUTTON_LEARN] = talentmenu_CreateButton(talentmenu_ButtonLearnExe, talentmenu_DrawLearn);
    s_apButton[BUTTON_RESET] = talentmenu_CreateButton(talentmenu_ButtonResetExe, talentmenu_DrawReset);
    X_TEXTCTRL_InitTextControl(&s_Text);
    s_nSelected = FIRETALENT_KINDLE;
    talentmenu_Layout();
}

void Scene_Process_POPUP_SC_TALENTS(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        talentmenu_Layout();
    }
    GAMEMENU_DrawBackground();
    GRPX_Start();
    ControlButton_Draw(s_pBack);
    talentmenu_Draw();
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_TALENTS(void)
{
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLESLOT_01);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = s_pBack = NULL;
}

void Scene_Resume_POPUP_SC_TALENTS(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* The nearest talent in that direction */
static void talentmenu_MoveCursor(int nDX, int nDY)
{
    int nBest = -1, nBestWay = 100;

    for (int i = 0; i < FIRETALENT_COUNT; i++) {
        const int dx = s_aPlace[i].nColumn - s_aPlace[s_nSelected].nColumn, dy = s_aPlace[i].nRow - s_aPlace[s_nSelected].nRow;
        const int nWay = dx * dx + dy * dy;

        if (dx * nDX + dy * nDY > 0 && nWay < nBestWay) {
            nBest = i;
            nBestWay = nWay;
        }
    }
    if (nBest >= 0) {
        SOUNDSYSTEM_Play(1);
        talentmenu_Select(nBest);
    }
}

int64_t Scene_Event_POPUP_SC_TALENTS(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pScene, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            talentmenu_Close(NULL);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
            talentmenu_MoveCursor(0, -1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
            talentmenu_MoveCursor(0, 1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
            talentmenu_MoveCursor(-1, 0);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
            talentmenu_MoveCursor(1, 0);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            talentmenu_ButtonLearnExe(NULL);
        }
        KEY_bPressed = 0;
    }
    return 1;
}
