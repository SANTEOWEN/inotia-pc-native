/* wardrobemenu.c - see wardrobemenu.h. A stage: the hero in the light in the middle wears what is
 * chosen, those beside him the pieces before and after it. The row moves with the finger. The heroes
 * and the light are drawn by the software renderer, the frames, slots and plates are the pictures
 * of the bags and the dialogues. */
#include "game/menu/wardrobemenu.h"

#include <stddef.h>
#include <stdio.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/herolook.h"
#include "game/core/util.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

#define CHOICE_MAX 128
#define FIRST_ITEM 2 /* after "as worn" and "hidden" */
#define ONE        256 /* one place in the row */
#define SIDE_MAX   3   /* how many are seen on each side */

/* On the screen, from its middle */
#define FRAME_X   (-470)
#define FRAME_Y   (-244)
#define FRAME_W   940
#define FRAME_H   440
#define TITLE_Y   (-280)
#define FEET_Y    106
#define NAME_Y    160
#define NAME_W    360
#define SLOT_X    (-452)
#define SLOT_Y    (-204)
#define SLOT_SIZE 75
#define SLOT_STEP 124
#define ARROW_X   280 /* from the middle to an arrow */
#define ARROW_W   70
#define BUTTON_Y  214
#define BUTTON_W  230
#define BUTTON_H  66
#define DRAG_MIN  24
#define DRAG_STEP 165 /* so far a finger moves for one place */
#define TOUCH_MID 95  /* half of the width of the one in the middle */
#define TOUCH_1   225

/* Pictures */
#define LOC_TITLE    0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_ARROW    0x24 /* of IMGSYS_UI_003, to the left */
#define LOC_ARROW_ON 0x25
#define LOC_SLOT     0x29
#define LOC_SLOT_ON  0x27
#define BUTTON_SCALE 76

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_LABEL 0xa79c8a

static const struct {
    const char *szName;
    const char *szHidden;
    const char *szNone;
    uint8_t     nLoc; /* the picture of the empty slot, IMGSYS_UI_005 */
} s_aWear[HEROLOOK_WEAR_COUNT] = {
    {"Helmet", "No helmet", "Every helmet you find is added here.", 2},
    {"Armor", "Your own clothes", "Every armor you find is added here.", 7},
    {"Cloak", "No cloak", "Every cloak you find is added here.", 8},
};

static ControlObject     *s_pRoot;
static ControlObject     *s_pSlotGroup;
static ControlObject     *s_pArrow[2];
static ControlObject     *s_pBack, *s_pWorn, *s_pHide, *s_pDone;
static int                s_bOpen;
static const struct CHAR *s_pChar;
static HEROLOOK           s_Look;
static int                s_nWear;
static int                s_nChoice;
static int                s_nPos;  /* which place is in the middle, times ONE */
static int                s_nTurn;
static int                s_bDrag;
static int                s_nDragX, s_nDragPos; /* where it began */
static int                s_nDragWay;           /* the farthest from there */
static int16_t            s_anItem[CHOICE_MAX];
static int                s_nItemCount;

/* ---- the choices ----------------------------------------------------------------- */

static int wardrobemenu_GetCount(void)
{
    return FIRST_ITEM + s_nItemCount;
}

static int wardrobemenu_GetShown(int nChoice)
{
    return nChoice >= FIRST_ITEM ? s_anItem[nChoice - FIRST_ITEM] : nChoice == 1 ? HEROLOOK_HIDDEN : HEROLOOK_AS_WORN;
}

static int wardrobemenu_FindChoice(void)
{
    const ITEMDATABASE_Record *pShown;

    for (int i = 0; i < wardrobemenu_GetCount(); i++) {
        if (wardrobemenu_GetShown(i) == s_Look.anWear[s_nWear]) {
            return i;
        }
    }
    pShown = ITEMDATABASE_GET(s_Look.anWear[s_nWear]); /* another item with the same look stands for it */
    for (int i = FIRST_ITEM; i < wardrobemenu_GetCount(); i++) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(wardrobemenu_GetShown(i));

        if (pData->nCostumePiece == pShown->nCostumePiece && pData->nCostumePalette == pShown->nCostumePalette) {
            return i;
        }
    }
    return 0;
}

static const char *wardrobemenu_GetName(int nChoice)
{
    return nChoice >= FIRST_ITEM ? ITEMSYSTEM_GetSimpleName(s_anItem[nChoice - FIRST_ITEM])
           : nChoice == 1        ? s_aWear[s_nWear].szHidden
                                 : "As worn";
}

static void wardrobemenu_SetWear(int nWear)
{
    s_nWear = nWear;
    s_nItemCount = HEROLOOK_GetWardrobe(nWear, s_anItem, CHOICE_MAX);
    s_nChoice = wardrobemenu_FindChoice();
    s_nPos = s_nChoice * ONE;
    s_nTurn = nWear == HEROLOOK_CLOAK ? 2 : 0; /* a cloak is seen from behind */
    s_bDrag = 0;
}

static void wardrobemenu_Choose(int nChoice)
{
    const int nLast = wardrobemenu_GetCount() - 1;

    nChoice = nChoice < 0 ? 0 : nChoice > nLast ? nLast : nChoice;
    if (nChoice != s_nChoice) {
        SOUNDSYSTEM_Play(2);
        s_nChoice = nChoice;
        s_Look.anWear[s_nWear] = (int16_t)wardrobemenu_GetShown(nChoice);
    }
}

/* ---- buttons ---------------------------------------------------------------------- */

static int64_t wardrobemenu_SlotExe(ControlObject *pControl)
{
    const int nWear = (int)UI_GetChildIndex(pControl, s_pSlotGroup);

    if (nWear != s_nWear) {
        SOUNDSYSTEM_Play(2);
        wardrobemenu_SetWear(nWear);
    }
    return CONTROL_HANDLED;
}

static int64_t wardrobemenu_ArrowExe(ControlObject *pControl)
{
    wardrobemenu_Choose(s_nChoice + (pControl == s_pArrow[1] ? 1 : -1));
    return CONTROL_HANDLED;
}

static int64_t wardrobemenu_WornExe(ControlObject *pControl)
{
    (void)pControl;
    wardrobemenu_Choose(0);
    return CONTROL_HANDLED;
}

static int64_t wardrobemenu_HideExe(ControlObject *pControl)
{
    (void)pControl;
    wardrobemenu_Choose(1);
    return CONTROL_HANDLED;
}

static int64_t wardrobemenu_BackExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    s_bOpen = 0;
    return CONTROL_HANDLED;
}

static int64_t wardrobemenu_DoneExe(ControlObject *pControl)
{
    HEROLOOK_Set(&s_Look);
    return wardrobemenu_BackExe(pControl);
}

/* ---- the finger on the stage ----------------------------------------------------------- */

static void wardrobemenu_Drag(int64_t nType, const TOUCHPOINT *pPoint)
{
    const int x = (int)pPoint->nX - SGL_GetScreenWidth() / 2, y = (int)pPoint->nY - SGL_GetScreenHeight() / 2;
    const int nLast = (wardrobemenu_GetCount() - 1) * ONE;
    int nWay;

    if (nType == CONTROL_INPUT_PRESS) {
        s_bDrag = x > SLOT_X + SLOT_SIZE + 14 && x < FRAME_X + FRAME_W && y > FRAME_Y && y < NAME_Y - 24;
        s_nDragX = x;
        s_nDragPos = s_nPos;
        s_nDragWay = 0;
        return;
    }
    if (!s_bDrag) {
        return;
    }
    nWay = x - s_nDragX;
    s_nDragWay = MATH_Max(s_nDragWay, MATH_Abs(nWay));
    if (s_nDragWay >= DRAG_MIN) {
        s_nPos = s_nDragPos - nWay * ONE / DRAG_STEP;
        s_nPos = s_nPos < -ONE / 3 ? -ONE / 3 : s_nPos > nLast + ONE / 3 ? nLast + ONE / 3 : s_nPos;
        wardrobemenu_Choose((s_nPos + ONE / 2) / ONE);
    }
    if (nType != CONTROL_INPUT_RELEASE) {
        return;
    }
    s_bDrag = 0;
    if (s_nDragWay >= DRAG_MIN) {
        return;
    }
    if (MATH_Abs(x) < TOUCH_MID) {
        s_nTurn = (s_nTurn + 1) % 4;
    } else {
        wardrobemenu_Choose(s_nChoice + (x < 0 ? -1 : 1) * (MATH_Abs(x) < TOUCH_1 ? 1 : 2));
    }
}

/* ---- drawing: the software renderer ------------------------------------------------- */

static uint16_t *wardrobemenu_GetRow(int y)
{
    return (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (GRP_nDisplayBY + y) +
                                (ptrdiff_t)GRP_nBPP * GRP_nDisplayBX);
}

/* Black, nAlpha percent */
static void wardrobemenu_Darken(int x, int y, int w, int h, int nAlpha)
{
    const int nLeft = SGL_UiToWorldPosX(x), nTop = SGL_UiToWorldPosY(y);

    GRP_AddAlpha(nAlpha);
    GRP_nColor = 0;
    GRP_FillRect(nLeft, nTop, SGL_UiToWorldPosX(x + w) - nLeft, SGL_UiToWorldPosY(y + h) - nTop);
    GRP_RemoveFilter();
}

/* Gold light onto a pixel, n of 256 */
static void wardrobemenu_Light(uint16_t *pPixel, int n)
{
    const int r = MATH_Min(31, (*pPixel >> 11) + 31 * n / 256);
    const int g = MATH_Min(63, (*pPixel >> 5 & 63) + 50 * n / 256);
    const int b = MATH_Min(31, (*pPixel & 31) + 17 * n / 256);

    *pPixel = (uint16_t)(r << 11 | g << 5 | b);
}

/* The light from above and its ring on the floor around (nMidX, nMidY); the ring turns slowly */
static void wardrobemenu_DrawLight(int nMidX, int nMidY, int nTop)
{
    enum { RX = 62, RY = 15, MARKS = 12 };

    for (int y = nTop; y < nMidY; y++) {
        const int nHalf = 16 + (RX - 16) * (y - nTop) / (nMidY - nTop);
        uint16_t *pRow = wardrobemenu_GetRow(y);

        for (int x = -nHalf; x <= nHalf; x++) {
            wardrobemenu_Light(&pRow[nMidX + x], 34 * (nHalf - MATH_Abs(x)) / nHalf);
        }
    }
    for (int y = -RY; y <= RY; y++) {
        uint16_t *pRow = wardrobemenu_GetRow(nMidY + y);

        for (int x = -RX; x <= RX; x++) {
            const int nFar = (x * x * 1000) / (RX * RX) + (y * y * 1000) / (RY * RY); /* 1000 is the edge */

            if (nFar <= 1000) {
                const int bRing = nFar > 900 || (nFar > 560 && nFar < 640);

                wardrobemenu_Light(&pRow[nMidX + x], bRing ? 150 : 70 - nFar * 50 / 1000);
            }
        }
    }
    for (int i = 0; i < MARKS; i++) {
        const int nDegree = (int)(((unsigned)g_nGlobalFrame + (unsigned)(i * 360 / MARKS)) % 360);
        const int x = nMidX + MATH_Sin100((nDegree + 90) % 360) * RX * 88 / 10000;
        const int y = nMidY + MATH_Sin100(nDegree) * RY * 88 / 10000;

        for (int k = -1; k <= 1; k++) {
            wardrobemenu_Light(&wardrobemenu_GetRow(y)[x + k], 220);
        }
        wardrobemenu_Light(&wardrobemenu_GetRow(y - 1)[x], 160);
        wardrobemenu_Light(&wardrobemenu_GetRow(y + 1)[x], 160);
    }
}

/* nZoom and nLight: of 256 */
static void wardrobemenu_PutSnap(const HEROSNAP *pSnap, int nFeetX, int nFeetY, int nZoom, int nLight)
{
    const int nLeft = nFeetX - HEROSNAP_FEET_X * nZoom / 256, nTop = nFeetY - HEROSNAP_FEET_Y * nZoom / 256;

    for (int y = 0; y < HEROSNAP_H * nZoom / 256; y++) {
        const int nRow = y * 256 / nZoom;
        uint16_t *pRow;

        if (nTop + y < 0 || nTop + y >= GRP_nDisplayH) {
            continue;
        }
        pRow = wardrobemenu_GetRow(nTop + y);
        for (int x = 0; x < HEROSNAP_W * nZoom / 256; x++) {
            const int nColumn = x * 256 / nZoom;
            const unsigned nColor = pSnap->aColor[nRow][nColumn];

            if (pSnap->aSolid[nRow][nColumn] && nLeft + x >= 0 && nLeft + x < GRP_nDisplayW) {
                pRow[nLeft + x] = (uint16_t)(((nColor >> 11) * (unsigned)nLight >> 8) << 11 |
                                             ((nColor >> 5 & 63) * (unsigned)nLight >> 8) << 5 |
                                             ((nColor & 31) * (unsigned)nLight >> 8));
            }
        }
    }
}

/* Between the values for 0, 1, 2 and 3 places from the middle */
static int wardrobemenu_Between(const int16_t *pValue, int nFar)
{
    const int i = nFar / ONE;

    return i >= SIDE_MAX ? pValue[SIDE_MAX] : pValue[i] + (pValue[i + 1] - pValue[i]) * (nFar % ONE) / ONE;
}

static int wardrobemenu_GetPlaceX(int nChoice)
{
    static const int16_t aX[SIDE_MAX + 1] = {0, 165, 282, 360};
    const int nWay = nChoice * ONE - s_nPos;

    return (nWay < 0 ? -1 : 1) * wardrobemenu_Between(aX, MATH_Abs(nWay));
}

static void wardrobemenu_DrawPlace(int nChoice)
{
    static const int16_t aZoom[SIDE_MAX + 1] = {840, 520, 390, 280};
    static const int16_t aLight[SIDE_MAX + 1] = {256, 150, 84, 0};
    static const uint8_t aDirection[4] = {DIR_DOWN, DIR_LEFT, DIR_UP, DIR_RIGHT};
    static HEROSNAP snap;
    const int nFar = MATH_Abs(nChoice * ONE - s_nPos);
    const int bMiddle = nChoice == s_nChoice;
    HEROLOOK look = s_Look;

    look.anWear[s_nWear] = (int16_t)wardrobemenu_GetShown(nChoice);
    if (HEROLOOK_Snap(s_pChar, &look, bMiddle ? aDirection[s_nTurn] : s_nWear == HEROLOOK_CLOAK ? DIR_UP : DIR_DOWN,
                      ACT_STAND_TOWN, bMiddle ? (int)(g_nGlobalFrame >> 1 & 0xffff) : 0, 0, &snap)) {
        wardrobemenu_PutSnap(&snap, SGL_UiToWorldPosX(SGL_GetScreenWidth() / 2 + wardrobemenu_GetPlaceX(nChoice)),
                             SGL_UiToWorldPosY(SGL_GetScreenHeight() / 2 + FEET_Y - 22 * MATH_Min(nFar, 2 * ONE) / ONE),
                             wardrobemenu_Between(aZoom, nFar), wardrobemenu_Between(aLight, nFar));
    }
}

static void wardrobemenu_DrawScene(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;

    wardrobemenu_Darken(-8, -8, SGL_GetScreenWidth() + 16, SGL_GetScreenHeight() + 16, 50);
    wardrobemenu_Darken(nMidX + FRAME_X + 4, nMidY + FRAME_Y + 4, FRAME_W - 8, FRAME_H - 8, 75);
    if (GRP_nBPP != 2) {
        return;
    }
    wardrobemenu_DrawLight(SGL_UiToWorldPosX(nMidX), SGL_UiToWorldPosY(nMidY + FEET_Y),
                           SGL_UiToWorldPosY(nMidY + FRAME_Y + 6));
    for (int nFar = SIDE_MAX * ONE; nFar >= 0; nFar--) { /* the farthest first */
        for (int nSide = -1; nSide <= 1; nSide += 2) {
            const int n = s_nPos + nSide * nFar;

            if (n >= 0 && n % ONE == 0 && n / ONE < wardrobemenu_GetCount() && (nSide > 0 || nFar > 0)) {
                wardrobemenu_DrawPlace(n / ONE);
            }
        }
    }
}

/* ---- drawing: texts and pictures ------------------------------------------------------- */

static void wardrobemenu_SetColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB(nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff);
}

static void wardrobemenu_DrawSlot(int nWear)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pSlotGroup, (unsigned)nWear));
    const int x = (int)rect.nX, y = (int)rect.nY;
    const int nShown = s_Look.anWear[nWear];

    MENU_DrawLoc(IMGSYS_UI_003, LOC_SLOT, x, y, GRPX_ALIGN_LEFT, 1);
    if (nShown > 0) {
        ITEM_DrawByIDPorting(nShown, x + SLOT_SIZE / 2, y + 36, 0, 0, 0);
    } else {
        MENU_DrawLoc(IMGSYS_UI_005, s_aWear[nWear].nLoc, x + 0xd, y + 0xd, GRPX_ALIGN_LEFT, 1);
    }
    if (nWear == s_nWear) {
        MENU_DrawLoc(IMGSYS_UI_003, LOC_SLOT_ON, x - 5, y - 5, GRPX_ALIGN_LEFT, 2);
    }
    wardrobemenu_SetColor(nWear == s_nWear ? COLOR_TEXT : COLOR_LABEL);
    GRPX_DrawStringWithFont(s_aWear[nWear].szName, x + SLOT_SIZE / 2, y + SLOT_SIZE + 6, GRPX_ALIGN_CENTER, 0);
}

static void wardrobemenu_DrawArrow(int nSide)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pArrow[nSide]);

    if (nSide == 0 ? s_nChoice > 0 : s_nChoice + 1 < wardrobemenu_GetCount()) {
        GAMEMENU_DrawPicture(IMGSYS_UI_003, MENU_IsPressed(s_pArrow[nSide]) ? LOC_ARROW_ON : LOC_ARROW,
                             (int)(rect.nX + rect.nW / 2), (int)(rect.nY + rect.nH / 2), 100, 1, nSide);
    }
}

static void wardrobemenu_DrawTexts(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;
    char szText[32];

    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01); /* not there in the game */
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, nMidY + TITLE_Y, 100, 1, 0);
    wardrobemenu_SetColor(COLOR_TEXT);
    GRPX_DrawStringWithFont("Wardrobe", nMidX, GAMEMENU_GetTextTop(nMidY + TITLE_Y, 1), GRPX_ALIGN_CENTER, 1);
    wardrobemenu_SetColor(COLOR_LABEL);
    GRPX_DrawStringWithFont("Looks only. It changes no stats.", nMidX + FRAME_X + FRAME_W,
                            GAMEMENU_GetTextTop(nMidY + TITLE_Y, 0), GRPX_ALIGN_RIGHT, 0);
    GRPX_DrawStringWithFont(s_nItemCount == 0 ? s_aWear[s_nWear].szNone : "Tap the hero to turn",
                            nMidX + FRAME_X + FRAME_W - 22, nMidY + FRAME_Y + 18, GRPX_ALIGN_RIGHT, 0);
    snprintf(szText, sizeof szText, "%d / %d", s_nChoice + 1, wardrobemenu_GetCount());
    GRPX_DrawStringWithFont(szText, nMidX + FRAME_X + FRAME_W - 22, GAMEMENU_GetTextTop(nMidY + NAME_Y, 0),
                            GRPX_ALIGN_RIGHT, 0);
    for (int i = MATH_Max(0, s_nChoice - 1); i <= s_nChoice + 1 && i < FIRST_ITEM; i++) { /* they may look alike */
        if (i != s_nChoice && s_nPos == s_nChoice * ONE) {
            GRPX_DrawStringWithFont(wardrobemenu_GetName(i), nMidX + wardrobemenu_GetPlaceX(i) + (i < s_nChoice ? -34 : 34),
                                    nMidY + FEET_Y,
                                    GRPX_ALIGN_CENTER, 0);
        }
    }
    UI_DrawTextBackground(nMidX - NAME_W / 2, nMidY + NAME_Y - 17, NAME_W);
    wardrobemenu_SetColor(COLOR_GOLD);
    GRPX_DrawStringWithFont(wardrobemenu_GetName(s_nChoice), nMidX, GAMEMENU_GetTextTop(nMidY + NAME_Y, 1),
                            GRPX_ALIGN_CENTER, 1);
}

void WARDROBEMENU_Draw(void)
{
    const int x = SGL_GetScreenWidth() / 2 + FRAME_X, y = SGL_GetScreenHeight() / 2 + FRAME_Y;
    const int nWay = s_nChoice * ONE - s_nPos;

    if (!s_bDrag || s_nDragWay < DRAG_MIN) {
        s_nPos += MATH_Abs(nWay) < 12 ? nWay : nWay * 2 / 5;
    }
    wardrobemenu_DrawScene();
    GRPX_Start();
    UI_DrawBorderFrame(x, y, FRAME_W, FRAME_H);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + FRAME_W - 39, y + FRAME_H - 39);
    wardrobemenu_DrawTexts();
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        wardrobemenu_DrawSlot(i);
    }
    wardrobemenu_DrawArrow(0);
    wardrobemenu_DrawArrow(1);
    GAMEMENU_DrawPlate(s_pBack, "Back", BUTTON_SCALE, MENU_IsPressed(s_pBack), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pWorn, "As worn", BUTTON_SCALE, MENU_IsPressed(s_pWorn), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pHide, "Hide", BUTTON_SCALE, MENU_IsPressed(s_pHide), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pDone, "Done", BUTTON_SCALE, 1, COLOR_TEXT);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    GRPX_End();
}

/* ---- open and close --------------------------------------------------------------------- */

static ControlObject *wardrobemenu_CreateButton(ControlObject *pParent, CONTROL_EXECUTEPROC pfnExecute, int nCall,
                                                int x, int y, int w, int h)
{
    ControlObject *pButton = ControlButton_Create(pParent, pfnExecute);

    ControlObject_SetControlEventCallType(pButton, nCall);
    ControlObject_SetRect(pButton, x, y, w, h);
    return pButton;
}

void WARDROBEMENU_Create(void)
{
    static const CONTROL_EXECUTEPROC s_apExe[4] = {wardrobemenu_BackExe, wardrobemenu_WornExe, wardrobemenu_HideExe,
                                                   wardrobemenu_DoneExe};
    ControlObject **const apButton[4] = {&s_pBack, &s_pWorn, &s_pHide, &s_pDone};
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;

    s_bOpen = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pSlotGroup = UI_CreateGroupBaseControl(s_pRoot, nMidX + SLOT_X, nMidY + SLOT_Y, SLOT_SIZE,
                                             HEROLOOK_WEAR_COUNT * SLOT_STEP);
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        wardrobemenu_CreateButton(s_pSlotGroup, wardrobemenu_SlotExe, CONTROL_CALL_ON_PRESS, 0, i * SLOT_STEP,
                                  SLOT_SIZE, SLOT_SIZE);
    }
    for (int i = 0; i < 2; i++) {
        s_pArrow[i] = wardrobemenu_CreateButton(s_pRoot, wardrobemenu_ArrowExe, CONTROL_CALL_ON_PRESS,
                                                nMidX + (i == 0 ? -ARROW_X : ARROW_X) - ARROW_W / 2,
                                                nMidY + NAME_Y - 28, ARROW_W, 56);
    }
    for (int i = 0; i < 4; i++) {
        *apButton[i] = wardrobemenu_CreateButton(s_pRoot, s_apExe[i], CONTROL_CALL_ON_RELEASE,
                                                 nMidX + FRAME_X + i * FRAME_W / 4 + (FRAME_W / 4 - BUTTON_W) / 2,
                                                 nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    }
    ControlObject_SetActive(s_pRoot, 0);
}

void WARDROBEMENU_Destroy(void)
{
    s_bOpen = 0;
    s_pChar = NULL;
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void WARDROBEMENU_Open(const struct CHAR *pChar)
{
    if (s_pRoot == NULL || pChar == NULL) {
        return;
    }
    s_pChar = pChar;
    HEROLOOK_CollectOwned();
    s_Look = *HEROLOOK_Get();
    ControlObject_SetActive(s_pRoot, 1);
    wardrobemenu_SetWear(HEROLOOK_HEAD);
    s_bOpen = 1;
}

int WARDROBEMENU_IsOpen(void)
{
    return s_bOpen;
}

/* ---- events --------------------------------------------------------------------------------- */

static void wardrobemenu_PressKey(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        wardrobemenu_DoneExe(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        wardrobemenu_Choose(s_nChoice - 1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        wardrobemenu_Choose(s_nChoice + 1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB)) {
        SOUNDSYSTEM_Play(2);
        wardrobemenu_SetWear((s_nWear + HEROLOOK_WEAR_COUNT - 1) % HEROLOOK_WEAR_COUNT);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB)) {
        SOUNDSYSTEM_Play(2);
        wardrobemenu_SetWear((s_nWear + 1) % HEROLOOK_WEAR_COUNT);
    } else {
        return;
    }
    KEY_bPressed = 0;
}

void WARDROBEMENU_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        wardrobemenu_Drag(nType, (const TOUCHPOINT *)nParam);
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            wardrobemenu_BackExe(NULL);
            KEY_ResetReleased();
        }
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        wardrobemenu_PressKey();
    }
}
