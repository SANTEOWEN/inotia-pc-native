/* controlsedit.c - see controlsedit.h. The controls are drawn as in the game, by the code of the
 * play screen. A finger takes them itself, only the buttons of the box are ControlObjects. */
#include "game/menu/controlsedit.h"

#include <stddef.h>
#include <stdio.h>

#include "game/core/autosave.h"
#include "game/hud/controllayout.h"
#include "game/hud/hud.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* The box with the buttons; the places in it are from its upper left corner */
#define BOX_W      720
#define BOX_H      178
#define BOX_Y      8
#define ROW_1      34 /* the middle of its rows: the size, the opacity, the plates */
#define ROW_2      86
#define ROW_3      141
#define NAME_X     24
#define REMOVE_W   156
#define LABEL_X    206
#define MINUS_X    306
#define SLIDER_X   376
#define SLIDER_W   182
#define PLUS_X     576
#define STEP_W     52
#define STEP_H     44
#define PERCENT_X  698 /* the right end of the number */
#define PLATE_W    174
#define PLATE_H    54
#define PLATE_SIZE 58 /* percent */

#define PERCENT_STEP 5
#define KEY_STEP     5 /* an arrow key moves so far */
#define DRAG_MIN     8 /* less is a tap */

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_LABEL 0xa79c8a
#define COLOR_OFF   0x756a55

enum { DRAG_NONE, DRAG_CONTROL, DRAG_SIZE, DRAG_OPACITY, DRAG_BOX, DRAG_BUTTON };

enum {
    BUTTON_MINUS,
    BUTTON_PLUS,
    BUTTON_FAINTER,
    BUTTON_CLEARER,
    BUTTON_REMOVE,
    BUTTON_ADD,
    BUTTON_CANCEL,
    BUTTON_RESET,
    BUTTON_DONE,
    BUTTON_COUNT
};

static const char *const s_aszName[CONTROLLAYOUT_COUNT] = {
    "Direction pad", "Attack / OK", "Skill 1", "Skill 2", "Skill 3", "Skill 4",
    "Skill 5", "Skill 6", "Other skills", "Save", "Menu", "Skill 7", "Skill 8",
    "Skill 9", "Skill 10", "Skill 11", "Skill 12", "Map", "Parry"};

static ControlObject *s_pRoot;
static ControlObject *s_apButton[BUTTON_COUNT];
static int            s_bOpen;
static CONTROLPLACE   s_aPlace[CONTROLLAYOUT_COUNT]; /* counts only after "Done" */
static int            s_nChosen;                     /* or -1: all the buttons */
static int            s_nBoxX, s_nBoxY;              /* from its usual place */
static int            s_nDrag;                       /* DRAG_* */
static int            s_bMoved;                      /* the finger went far enough */
static int            s_nTouchX, s_nTouchY;          /* where it began */
static int            s_nStartX, s_nStartY;          /* the middle of the control, or the box, then */

/* ---- places ------------------------------------------------------------------------- */

/* With auto-save the game has no button for saving */
static int controlsedit_IsThere(int nControl)
{
    return !s_aPlace[nControl].bHidden && (nControl != CONTROLLAYOUT_SAVE || !AUTOSAVE_IsOn());
}

/* The first skill button that can still be added, or -1 */
static int controlsedit_FindFree(void)
{
    for (int i = CONTROLLAYOUT_EXTRA; i < CONTROLLAYOUT_EXTRA + CONTROLLAYOUT_EXTRA_COUNT; i++) {
        if (s_aPlace[i].bHidden) {
            return i;
        }
    }
    return -1;
}

static void controlsedit_GetMiddle(int nControl, int *pnX, int *pnY)
{
    const UIRECT rect = CONTROLLAYOUT_GetRect(nControl, s_aPlace[nControl], 1);

    *pnX = (int)(rect.nX + rect.nW / 2);
    *pnY = (int)(rect.nY + rect.nH / 2);
}

static void controlsedit_Put(int nControl, int nMidX, int nMidY, int nPercent)
{
    CONTROLPLACE place = CONTROLLAYOUT_MakePlace(nControl, nMidX, nMidY, nPercent);

    place.nOpacity = s_aPlace[nControl].nOpacity;
    place.bHidden = s_aPlace[nControl].bHidden;
    s_aPlace[nControl] = place;
}

/* Of the chosen control, or of all the buttons; *pbSame: they have the same */
static int controlsedit_GetOpacity(int *pbSame)
{
    const int nFirst = s_nChosen < 0 ? 0 : s_nChosen;

    *pbSame = 1;
    for (int i = 0; s_nChosen < 0 && i < CONTROLLAYOUT_COUNT; i++) {
        if (i != CONTROLLAYOUT_MAP && controlsedit_IsThere(i) && s_aPlace[i].nOpacity != s_aPlace[nFirst].nOpacity) {
            *pbSame = 0;
        }
    }
    return s_aPlace[nFirst].nOpacity;
}

static void controlsedit_SetOpacity(int nOpacity)
{
    nOpacity = MATH_Max(CONTROLPLACE_OPACITY_MIN, MATH_Min(100, nOpacity));
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        if (s_nChosen < 0 ? i != CONTROLLAYOUT_MAP : i == s_nChosen) { /* the hidden ones too */
            s_aPlace[i].nOpacity = (uint8_t)nOpacity;
        }
    }
}

static void controlsedit_SetPercent(int nPercent)
{
    int x, y;

    if (s_nChosen < 0) {
        return;
    }
    controlsedit_GetMiddle(s_nChosen, &x, &y);
    nPercent = MATH_Max(CONTROLPLACE_PERCENT_MIN, MATH_Min(CONTROLLAYOUT_GetPercentMax(s_nChosen), nPercent));
    if (nPercent != s_aPlace[s_nChosen].nPercent) {
        controlsedit_Put(s_nChosen, x, y, nPercent);
    }
}

/* The control under a finger, or -1. Of several the one whose middle is nearest for its size: the
 * square of the pad has empty corners. */
static int controlsedit_FindControl(int x, int y)
{
    int nFound = -1, nLeast = 0;

    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        const UIRECT rect = CONTROLLAYOUT_GetRect(i, s_aPlace[i], 1);
        const int nFarX = MATH_Abs(x - (int)(rect.nX + rect.nW / 2)), nFarY = MATH_Abs(y - (int)(rect.nY + rect.nH / 2));
        const int nFar = MATH_Max(nFarX * 2000 / (int)rect.nW, nFarY * 2000 / (int)rect.nH);

        if (controlsedit_IsThere(i) && nFarX * 2 <= rect.nW && nFarY * 2 <= rect.nH && (nFound < 0 || nFar < nLeast)) {
            nFound = i;
            nLeast = nFar;
        }
    }
    return nFound;
}

/* The box stays on the screen; its buttons go with it */
static void controlsedit_PlaceBox(void)
{
    static const int16_t aPlace[BUTTON_COUNT][4] = {
        {MINUS_X, ROW_1 - STEP_H / 2, STEP_W, STEP_H},
        {PLUS_X, ROW_1 - STEP_H / 2, STEP_W, STEP_H},
        {MINUS_X, ROW_2 - STEP_H / 2, STEP_W, STEP_H},
        {PLUS_X, ROW_2 - STEP_H / 2, STEP_W, STEP_H},
        {NAME_X, ROW_2 - STEP_H / 2, REMOVE_W, STEP_H},
        {BOX_W / 2 - PLATE_W * 2, ROW_3 - PLATE_H / 2, PLATE_W, PLATE_H},
        {BOX_W / 2 - PLATE_W, ROW_3 - PLATE_H / 2, PLATE_W, PLATE_H},
        {BOX_W / 2, ROW_3 - PLATE_H / 2, PLATE_W, PLATE_H},
        {BOX_W / 2 + PLATE_W, ROW_3 - PLATE_H / 2, PLATE_W, PLATE_H}};
    const int nMidX = (SGL_GetScreenWidth() - BOX_W) / 2;
    const int nTop = BOX_Y + SGL_GetSafeInsetLogical(1);

    s_nBoxX = MATH_Max(-nMidX, MATH_Min(nMidX, s_nBoxX));
    s_nBoxY = MATH_Max(0, MATH_Min(SGL_GetScreenHeight() - BOX_H - BOX_Y - nTop, s_nBoxY));
    ControlObject_SetRect(s_pRoot, 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    for (int i = 0; i < BUTTON_COUNT; i++) {
        ControlObject_SetRect(s_apButton[i], nMidX + s_nBoxX + aPlace[i][0], nTop + s_nBoxY + aPlace[i][1],
                              aPlace[i][2], aPlace[i][3]);
        ControlObject_SetInsetShift(s_apButton[i], 0, 0);
        ControlObject_SetAnchor(s_apButton[i], CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    }
}

static void controlsedit_GetBox(int *pnX, int *pnY)
{
    *pnX = (SGL_GetScreenWidth() - BOX_W) / 2 + s_nBoxX;
    *pnY = BOX_Y + SGL_GetSafeInsetLogical(1) + s_nBoxY;
}

/* ---- buttons ----------------------------------------------------------------------------- */

static int64_t controlsedit_Close(void)
{
    SOUNDSYSTEM_Play(0);
    s_bOpen = 0;
    s_nDrag = DRAG_NONE;
    ControlObject_SetActive(s_pRoot, 0);
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonCancelExe(ControlObject *pControl)
{
    (void)pControl;
    return controlsedit_Close();
}

int64_t CONTROLSEDIT_ButtonResetExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        s_aPlace[i] = CONTROLLAYOUT_GetDefault(i);
    }
    s_nChosen = -1; /* it may be gone */
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonDoneExe(ControlObject *pControl)
{
    (void)pControl;
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        CONTROLLAYOUT_Set(i, s_aPlace[i]);
    }
    CONTROLLAYOUT_Save();
    UIPlay_ApplyLayout(); /* the play screen is there from the start of the program */
    return controlsedit_Close();
}

int64_t CONTROLSEDIT_ButtonMinusExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nChosen >= 0) {
        controlsedit_SetPercent((s_aPlace[s_nChosen].nPercent - 1) / PERCENT_STEP * PERCENT_STEP);
    }
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonPlusExe(ControlObject *pControl)
{
    (void)pControl;
    if (s_nChosen >= 0) {
        controlsedit_SetPercent((s_aPlace[s_nChosen].nPercent / PERCENT_STEP + 1) * PERCENT_STEP);
    }
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonFainterExe(ControlObject *pControl)
{
    int bSame;

    (void)pControl;
    controlsedit_SetOpacity((controlsedit_GetOpacity(&bSame) - 1) / PERCENT_STEP * PERCENT_STEP);
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonClearerExe(ControlObject *pControl)
{
    int bSame;

    (void)pControl;
    controlsedit_SetOpacity((controlsedit_GetOpacity(&bSame) / PERCENT_STEP + 1) * PERCENT_STEP);
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonAddExe(ControlObject *pControl)
{
    const int nFree = controlsedit_FindFree();

    (void)pControl;
    if (nFree >= 0) {
        SOUNDSYSTEM_Play(2);
        s_aPlace[nFree].bHidden = 0;
        CONTROLLAYOUT_ClearParry(s_aPlace);
        s_nChosen = nFree;
    }
    return CONTROL_HANDLED;
}

int64_t CONTROLSEDIT_ButtonRemoveExe(ControlObject *pControl)
{
    const int bExtra = s_nChosen >= 0 && s_nChosen != CONTROLLAYOUT_MAP && CONTROLLAYOUT_CanHide(s_nChosen);
    const int nControl = bExtra ? s_nChosen : CONTROLLAYOUT_MAP;

    (void)pControl;
    SOUNDSYSTEM_Play(2);
    s_aPlace[nControl].bHidden = !s_aPlace[nControl].bHidden;
    if (!s_aPlace[nControl].bHidden) {
        s_nChosen = nControl;
    } else if (s_nChosen == nControl) {
        s_nChosen = -1;
    }
    return CONTROL_HANDLED;
}

/* ---- the finger ---------------------------------------------------------------------------- */

static void controlsedit_Slide(int x)
{
    const int bSize = s_nDrag == DRAG_SIZE;
    const int nMin = bSize ? CONTROLPLACE_PERCENT_MIN : CONTROLPLACE_OPACITY_MIN;
    const int nMax = bSize ? CONTROLLAYOUT_GetPercentMax(s_nChosen) : 100;
    int nBoxX, nBoxY, nPercent;

    controlsedit_GetBox(&nBoxX, &nBoxY);
    nPercent = nMin + MATH_Max(0, x - nBoxX - SLIDER_X) * (nMax - nMin) / SLIDER_W;
    nPercent = (nPercent + PERCENT_STEP / 2) / PERCENT_STEP * PERCENT_STEP;
    if (bSize) {
        controlsedit_SetPercent(nPercent);
    } else {
        controlsedit_SetOpacity(nPercent);
    }
}

static void controlsedit_Press(int x, int y)
{
    int nBoxX, nBoxY, nControl;

    s_nTouchX = x;
    s_nTouchY = y;
    s_bMoved = 0;
    controlsedit_GetBox(&nBoxX, &nBoxY);
    if (x >= nBoxX && x < nBoxX + BOX_W && y >= nBoxY && y < nBoxY + BOX_H) {
        const TOUCHPOINT point = {x, y, 0};

        s_nDrag = DRAG_BOX;
        s_nStartX = s_nBoxX;
        s_nStartY = s_nBoxY;
        for (int i = 0; i < BUTTON_COUNT; i++) {
            if (ControlObject_IncludePoint(s_apButton[i], &point)) {
                s_nDrag = DRAG_BUTTON;
            }
        }
        if (s_nDrag == DRAG_BOX && y < nBoxY + ROW_2 + STEP_H / 2 && x > nBoxX + MINUS_X && x < nBoxX + PLUS_X) {
            const int bSize = y < nBoxY + (ROW_1 + ROW_2) / 2;

            if (!bSize || s_nChosen >= 0) {
                s_nDrag = bSize ? DRAG_SIZE : DRAG_OPACITY;
                controlsedit_Slide(x);
            }
        }
        return;
    }
    nControl = controlsedit_FindControl(x, y);
    if (nControl < 0) {
        s_nChosen = -1;
        return;
    }
    if (nControl != s_nChosen) {
        SOUNDSYSTEM_Play(2);
    }
    s_nChosen = nControl;
    s_nDrag = DRAG_CONTROL;
    controlsedit_GetMiddle(nControl, &s_nStartX, &s_nStartY);
}

static void controlsedit_Move(int x, int y)
{
    const int nWayX = x - s_nTouchX, nWayY = y - s_nTouchY;

    if (s_nDrag == DRAG_SIZE || s_nDrag == DRAG_OPACITY) {
        controlsedit_Slide(x);
        return;
    }
    if (MATH_Max(MATH_Abs(nWayX), MATH_Abs(nWayY)) >= DRAG_MIN) {
        s_bMoved = 1;
    }
    if (!s_bMoved) {
        return;
    }
    if (s_nDrag == DRAG_CONTROL) {
        controlsedit_Put(s_nChosen, s_nStartX + nWayX, s_nStartY + nWayY, s_aPlace[s_nChosen].nPercent);
    } else if (s_nDrag == DRAG_BOX) {
        s_nBoxX = s_nStartX + nWayX;
        s_nBoxY = s_nStartY + nWayY;
        controlsedit_PlaceBox();
    }
}

/* ---- drawing ----------------------------------------------------------------------------------- */

static void controlsedit_SetColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB(nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff);
}

static void controlsedit_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nRGB)
{
    controlsedit_SetColor(nRGB);
    GRPX_DrawStringWithFont(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont);
}

/* What else is on the screen in the game and cannot be moved */
static void controlsedit_DrawFixed(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nRight = nWidth - SGL_GetSafeInsetLogical(2);
    const int nTop = SGL_GetSafeInsetLogical(1);
    const struct {
        const char *szName;
        int x, y, w, h;
    } aFixed[] = {{"Enemy", (nWidth - 440) / 2, nTop + 12, 440, 100},
                  {"Party", nRight - 100, nTop + 10, 90, 281}};

    for (size_t i = 0; i < sizeof aFixed / sizeof aFixed[0]; i++) {
        UI_FillSmoothRect(aFixed[i].x, aFixed[i].y, aFixed[i].w, aFixed[i].h, 10, aFixed[i].w, 0x6f6a60, 0x6f6a60, 22);
        controlsedit_DrawText(aFixed[i].szName, aFixed[i].x + aFixed[i].w / 2, aFixed[i].y + aFixed[i].h / 2,
                              GRPX_ALIGN_CENTER, 0, COLOR_LABEL);
    }
}

/* Gold corners around the chosen control */
static void controlsedit_DrawCorners(const UIRECT *pRect)
{
    const int nLong = (int)(pRect->nW / 5);

    for (int i = 0; i < 4; i++) {
        const int bRight = i & 1, bLow = i >> 1;
        const int x = (int)(pRect->nX + (bRight ? pRect->nW : 0)), y = (int)(pRect->nY + (bLow ? pRect->nH : 0));

        GRPX_FillRectRGBAlpha(x - (bRight ? nLong : 0), y - (bLow ? 3 : 0), nLong, 3, COLOR_GOLD >> 16,
                              COLOR_GOLD >> 8 & 0xff, COLOR_GOLD & 0xff, 100);
        GRPX_FillRectRGBAlpha(x - (bRight ? 3 : 0), bLow ? y - nLong : y + 3, 3, nLong - 3, COLOR_GOLD >> 16,
                              COLOR_GOLD >> 8 & 0xff, COLOR_GOLD & 0xff, 100);
    }
}

static void controlsedit_DrawControls(void)
{
    for (int i = 0; i <= CONTROLLAYOUT_COUNT; i++) { /* the chosen one last, over the others */
        const int nControl = i < CONTROLLAYOUT_COUNT ? i : s_nChosen;

        if (nControl >= 0 && controlsedit_IsThere(nControl) && (i == CONTROLLAYOUT_COUNT || i != s_nChosen)) {
            const UIRECT rect = CONTROLLAYOUT_GetRect(nControl, s_aPlace[nControl], 1);

            UIPlayPorting_DrawSample(nControl, &rect, s_aPlace[nControl].nPercent, s_aPlace[nControl].nOpacity,
                                     nControl == s_nChosen);
            if (nControl == s_nChosen) {
                controlsedit_DrawCorners(&rect);
            }
        }
    }
}

static void controlsedit_DrawSlider(int x, int y, int nPercent, int nMin, int nMax)
{
    const int nAt = (nPercent - nMin) * SLIDER_W / (nMax - nMin);

    UI_FillSmoothRect(x - 2, y - 6, SLIDER_W + 4, 12, 6, SLIDER_W + 4, 0x7d6a46, 0x7d6a46, 100);
    UI_FillSmoothRect(x, y - 4, SLIDER_W, 8, 4, SLIDER_W, 0x2c2318, 0x2c2318, 100);
    UI_FillSmoothRect(x, y - 4, SLIDER_W, 8, 4, nAt, 0xffe48a, 0xc9a050, 100);
    UI_FillSmoothRect(x + nAt - 11, y - 11, 22, 22, 11, 22, 0x2c2318, 0x2c2318, 100);
    UI_FillSmoothRect(x + nAt - 9, y - 9, 18, 18, 9, 18, 0xf4e3bd, 0xb89a62, 100);
}

/* A row of the box: what it is, the slider between its two buttons, and the number */
static void controlsedit_DrawRow(int nRow, const char *szLabel, int nMinus, int nPercent, int nMin, int nMax,
                                 int bSame)
{
    char szPercent[16];
    int x, y;

    controlsedit_GetBox(&x, &y);
    controlsedit_DrawText(szLabel, x + LABEL_X, y + nRow, GRPX_ALIGN_LEFT, 0, COLOR_LABEL);
    GAMEMENU_DrawTextButton(s_apButton[nMinus], "-", nPercent > nMin || !bSame);
    GAMEMENU_DrawTextButton(s_apButton[nMinus + 1], "+", nPercent < nMax || !bSame);
    controlsedit_DrawSlider(x + SLIDER_X, y + nRow, nPercent, nMin, nMax);
    snprintf(szPercent, sizeof szPercent, bSame ? "%d%%" : "Mixed", nPercent);
    controlsedit_DrawText(szPercent, x + PERCENT_X, y + nRow, GRPX_ALIGN_RIGHT, 0, COLOR_TEXT);
}

static void controlsedit_DrawBox(void)
{
    const char *szRemove = s_aPlace[CONTROLLAYOUT_MAP].bHidden ? "Show map" : "Hide map";
    int x, y, bSame, nOpacity;

    controlsedit_GetBox(&x, &y);
    GRPX_FillRectRGBAlpha(x + 8, y + 8, BOX_W - 16, BOX_H - 16, 0, 0, 0, 100);
    UI_DrawBorderRect(x, y, BOX_W, BOX_H);
    controlsedit_DrawText(s_nChosen < 0 ? "All buttons" : s_aszName[s_nChosen], x + NAME_X, y + ROW_1,
                          GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    if (s_nChosen < 0) {
        controlsedit_DrawText("Tap a control, then drag it or change its size.", x + LABEL_X, y + ROW_1,
                              GRPX_ALIGN_LEFT, 0, COLOR_TEXT);
    } else {
        controlsedit_DrawRow(ROW_1, "Size", BUTTON_MINUS, s_aPlace[s_nChosen].nPercent, CONTROLPLACE_PERCENT_MIN,
                             CONTROLLAYOUT_GetPercentMax(s_nChosen), 1);
        if (s_nChosen != CONTROLLAYOUT_MAP && CONTROLLAYOUT_CanHide(s_nChosen)) {
            szRemove = "Remove";
        }
    }
    nOpacity = controlsedit_GetOpacity(&bSame);
    controlsedit_DrawRow(ROW_2, "Opacity", BUTTON_FAINTER, nOpacity, CONTROLPLACE_OPACITY_MIN, 100, bSame);
    GAMEMENU_DrawTextButton(s_apButton[BUTTON_REMOVE], szRemove, 1);
    GAMEMENU_DrawPlate(s_apButton[BUTTON_ADD], "Add skill", PLATE_SIZE, MENU_IsPressed(s_apButton[BUTTON_ADD]),
                       controlsedit_FindFree() >= 0 ? COLOR_GOLD : COLOR_OFF);
    GAMEMENU_DrawPlate(s_apButton[BUTTON_CANCEL], "Cancel", PLATE_SIZE, MENU_IsPressed(s_apButton[BUTTON_CANCEL]),
                       COLOR_GOLD);
    GAMEMENU_DrawPlate(s_apButton[BUTTON_RESET], "Reset", PLATE_SIZE, MENU_IsPressed(s_apButton[BUTTON_RESET]),
                       COLOR_GOLD);
    GAMEMENU_DrawPlate(s_apButton[BUTTON_DONE], "Done", PLATE_SIZE, 1, COLOR_TEXT);
    controlsedit_DrawText("You can drag this box too.", x + BOX_W / 2,
                          s_nBoxY > SGL_GetScreenHeight() / 2 ? y - 14 : y + BOX_H + 14, GRPX_ALIGN_CENTER, 0,
                          COLOR_LABEL);
}

void CONTROLSEDIT_Draw(void)
{
    controlsedit_PlaceBox(); /* the screen may have another size now */
    controlsedit_DrawFixed();
    controlsedit_DrawControls();
    controlsedit_DrawBox();
    controlsedit_SetColor(COLOR_TEXT);
}

/* ---- open and close ---------------------------------------------------------------------------------- */

void CONTROLSEDIT_Create(void)
{
    static const CONTROL_EXECUTEPROC s_apExe[BUTTON_COUNT] = {
        CONTROLSEDIT_ButtonMinusExe,  CONTROLSEDIT_ButtonPlusExe, CONTROLSEDIT_ButtonFainterExe,
        CONTROLSEDIT_ButtonClearerExe, CONTROLSEDIT_ButtonRemoveExe, CONTROLSEDIT_ButtonAddExe,
        CONTROLSEDIT_ButtonCancelExe, CONTROLSEDIT_ButtonResetExe, CONTROLSEDIT_ButtonDoneExe};

    s_bOpen = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    for (int i = 0; i < BUTTON_COUNT; i++) {
        s_apButton[i] = ControlButton_Create(s_pRoot, s_apExe[i]);
        ControlObject_SetControlEventCallType(s_apButton[i], CONTROL_CALL_ON_RELEASE);
    }
    ControlObject_SetActive(s_pRoot, 0);
}

void CONTROLSEDIT_Destroy(void)
{
    s_bOpen = 0;
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void CONTROLSEDIT_Open(void)
{
    if (s_pRoot == NULL) {
        return;
    }
    for (int i = 0; i < CONTROLLAYOUT_COUNT; i++) {
        s_aPlace[i] = CONTROLLAYOUT_Get(i);
    }
    s_nChosen = -1;
    s_nDrag = DRAG_NONE;
    s_nBoxX = s_nBoxY = 0;
    ControlObject_SetActive(s_pRoot, 1);
    controlsedit_PlaceBox();
    s_bOpen = 1;
}

int CONTROLSEDIT_IsOpen(void)
{
    return s_bOpen;
}

/* ---- events -------------------------------------------------------------------------------------------- */

static void controlsedit_PressKey(void)
{
    static const int8_t aWay[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}; /* KEYSET_LEFT and so on */
    int x, y;

    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB)) {
        const int nStep = KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB) ? 1 : CONTROLLAYOUT_COUNT - 1;

        s_nChosen = s_nChosen < 0 ? 0 : (s_nChosen + nStep) % CONTROLLAYOUT_COUNT;
        while (!controlsedit_IsThere(s_nChosen)) { /* the pad always is */
            s_nChosen = (s_nChosen + nStep) % CONTROLLAYOUT_COUNT;
        }
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (s_nChosen >= 0 && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT + i)) {
            controlsedit_GetMiddle(s_nChosen, &x, &y);
            controlsedit_Put(s_nChosen, x + aWay[i][0] * KEY_STEP, y + aWay[i][1] * KEY_STEP,
                             s_aPlace[s_nChosen].nPercent);
        }
    }
}

void CONTROLSEDIT_Event(int64_t nType, intptr_t nParam)
{
    const TOUCHPOINT *pPoint = (const TOUCHPOINT *)nParam;
    int bButton = s_nDrag == DRAG_BUTTON;

    switch (nType) {
    case CONTROL_INPUT_PRESS:
        if (s_nDrag != DRAG_NONE) { /* another finger */
            return;
        }
        controlsedit_Press((int)pPoint->nX, (int)pPoint->nY);
        bButton = s_nDrag == DRAG_BUTTON;
        break;
    case CONTROL_INPUT_MOVE:
        controlsedit_Move((int)pPoint->nX, (int)pPoint->nY);
        break;
    case CONTROL_INPUT_RELEASE:
        if (s_nDrag != DRAG_NONE) {
            controlsedit_Move((int)pPoint->nX, (int)pPoint->nY);
        }
        s_nDrag = DRAG_NONE;
        break;
    case CONTROL_INPUT_KEYPRESS:
        if (KEY_bPressed) {
            controlsedit_PressKey();
            KEY_bPressed = 0;
        }
        return;
    case CONTROL_INPUT_KEYRELEASE:
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            CONTROLSEDIT_ButtonDoneExe(NULL);
        }
        KEY_ResetReleased();
        return;
    default:
        return;
    }
    if (bButton) { /* and not when a control is let go over one */
        TouchHandle_Event(s_pRoot, nType, pPoint, NULL);
    }
}
