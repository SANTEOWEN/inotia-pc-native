/* herolookmenu.c - see herolookmenu.h. From left to right: what is changed, the choices, and the
 * hero as chosen. The characters are drawn by the software renderer; the frames, plates and texts
 * above them are the pictures of the bags, the class selection and the dialogues. */
#include "game/menu/herolookmenu.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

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

#define TAB_COUNT     (HEROLOOK_STYLE_COUNT + HEROLOOK_WEAR_COUNT)
#define COLUMNS       4
#define ROWS          4
#define CELL_COUNT    (COLUMNS * ROWS)
#define CHOICE_MAX    128
#define FIRST_ITEM    2 /* after "As worn" and "Hidden" */

/* On the screen, from its middle */
#define FRAME_Y   (-244)
#define FRAME_H   440
#define TAB_X     (-470)
#define TAB_W     188
#define TAB_H     46
#define TAB_Y     (FRAME_Y + 13)
#define GRID_X    (-276)
#define GRID_W    456
#define CELL_W    108
#define CELL_H    103
#define CELL_X    (GRID_X + (GRID_W - COLUMNS * CELL_W) / 2)
#define CELL_Y    (FRAME_Y + (FRAME_H - ROWS * CELL_H) / 2)
#define CELL_IN   9 /* from the button to what is inside of its frame */
#define PANEL_X   186
#define PANEL_W   284
#define TITLE_Y   (-280)
#define NAME_Y    (FRAME_Y + FRAME_H + 6)
#define BUTTON_Y  232
#define BUTTON_W  214
#define BUTTON_H  66
#define TURN_SIZE 64

#define ZOOM     3
#define ZOOM_MAX 100 /* pixels of the framebuffer that are enlarged, in each direction */
#define HEAD_Y   15  /* from the feet up to the lowest line of a cell with the head only */
#define FACE_Y   12  /* the same where the face matters */

/* Pictures */
#define LOC_TITLE       0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_ARROW       0x24 /* of IMGSYS_UI_003, to the left */
#define LOC_ARROW_ON    0x25
#define LOC_CELL        0    /* of IMGSYS_UI_005 */
#define LOC_CELL_ON     1
#define LOC_FACE_FRAME  0x13 /* of IMGSYS_UI_004 */
#define LOC_FACE        0    /* the original hero's */
#define CELL_SCALE      76   /* percent */
#define TAB_SCALE       60
#define BUTTON_SCALE    75

/* RGB */
#define COLOR_GOLD   0xe2cb9e
#define COLOR_TEXT   0xffffff
#define COLOR_LABEL  0xa79c8a

static const char *const s_aszTab[TAB_COUNT] = {"Hair",     "Hair color", "Skin",  "Eyes", "Clothes",
                                                "Portrait", "Helmet",     "Armor", "Cloak"};

static ControlObject *s_pRoot;
static ControlObject *s_pTabGroup;
static ControlObject *s_pCellGroup;
static ControlObject *s_pTurn[2];
static ControlObject *s_pPage[2];
static ControlObject *s_pPreview;
static ControlObject *s_pBack, *s_pReset, *s_pRandom, *s_pDone;

static int               s_bOpen;
static const struct CHAR *s_pChar;
static void            (*s_pfnDone)(void);
static HEROLOOK          s_Look;
static int               s_nTab;
static int               s_nPage;
static int               s_bTabFocus; /* the arrow keys move between the tabs */
static int               s_nTurn;
static int               s_bWalk;
static int16_t           s_anItem[CHOICE_MAX]; /* of the wardrobe */
static int               s_nItemCount;

/* ---- the choices ----------------------------------------------------------------- */

static int herolookmenu_GetTabCount(void)
{
    return s_pfnDone != NULL ? HEROLOOK_STYLE_COUNT : TAB_COUNT; /* there is nothing to wear yet */
}

static int herolookmenu_IsWardrobe(void)
{
    return s_nTab >= HEROLOOK_STYLE_COUNT;
}

static int herolookmenu_GetChoiceCount(void)
{
    return herolookmenu_IsWardrobe() ? FIRST_ITEM + s_nItemCount : HEROLOOK_GetStyleCount(s_nTab);
}

static int herolookmenu_GetPageCount(void)
{
    return (herolookmenu_GetChoiceCount() + CELL_COUNT - 1) / CELL_COUNT;
}

static void herolookmenu_Apply(HEROLOOK *pLook, int nChoice)
{
    if (!herolookmenu_IsWardrobe()) {
        pLook->aStyle[s_nTab] = (uint8_t)nChoice;
    } else {
        pLook->anWear[s_nTab - HEROLOOK_STYLE_COUNT] = nChoice == 0   ? HEROLOOK_AS_WORN
                                                       : nChoice == 1 ? HEROLOOK_HIDDEN
                                                                      : s_anItem[nChoice - FIRST_ITEM];
    }
}

static int herolookmenu_GetChoice(void)
{
    int nItemID;

    if (!herolookmenu_IsWardrobe()) {
        return s_Look.aStyle[s_nTab];
    }
    nItemID = s_Look.anWear[s_nTab - HEROLOOK_STYLE_COUNT];
    if (nItemID == HEROLOOK_AS_WORN || nItemID == HEROLOOK_HIDDEN) {
        return nItemID == HEROLOOK_HIDDEN;
    }
    for (int i = 0; i < s_nItemCount; i++) {
        if (s_anItem[i] == nItemID) {
            return FIRST_ITEM + i;
        }
    }
    return -1; /* the same look is there as another item */
}

static const char *herolookmenu_GetChoiceName(int nChoice)
{
    if (!herolookmenu_IsWardrobe()) {
        return HEROLOOK_GetStyleName(s_nTab, nChoice);
    }
    return nChoice < 0                ? ""
           : nChoice == 0             ? "As worn"
           : nChoice == 1             ? "Hidden"
                                      : ITEMSYSTEM_GetSimpleName(s_anItem[nChoice - FIRST_ITEM]);
}

static void herolookmenu_SetPage(int nPage)
{
    const int nCount = herolookmenu_GetPageCount();

    s_nPage = nPage < 0 ? 0 : nPage >= nCount ? nCount - 1 : nPage;
    for (int i = 0; i < CELL_COUNT; i++) {
        ControlObject *pCell = ControlObject_GetChild(s_pCellGroup, (unsigned)i);
        const int bUsed = s_nPage * CELL_COUNT + i < herolookmenu_GetChoiceCount();

        ControlObject_SetActive(pCell, bUsed);
        ControlObject_SetShow(pCell, bUsed);
    }
    for (int i = 0; i < 2; i++) {
        ControlObject_SetActive(s_pPage[i], nCount > 1);
        ControlObject_SetShow(s_pPage[i], nCount > 1);
    }
}

static void herolookmenu_SetTab(int nTab)
{
    s_nTab = nTab;
    s_nItemCount = 0;
    if (herolookmenu_IsWardrobe()) {
        s_nItemCount = HEROLOOK_GetWardrobe(nTab - HEROLOOK_STYLE_COUNT, s_anItem, CHOICE_MAX);
    }
    herolookmenu_SetPage(MATH_Max(0, herolookmenu_GetChoice()) / CELL_COUNT);
}

static void herolookmenu_Choose(int nChoice)
{
    if (nChoice < 0 || nChoice >= herolookmenu_GetChoiceCount() || nChoice == herolookmenu_GetChoice()) {
        return;
    }
    SOUNDSYSTEM_Play(2);
    herolookmenu_Apply(&s_Look, nChoice);
    herolookmenu_SetPage(nChoice / CELL_COUNT);
}

/* ---- buttons ---------------------------------------------------------------------- */

static int64_t herolookmenu_TabExe(ControlObject *pControl)
{
    const int nTab = (int)UI_GetChildIndex(pControl, s_pTabGroup);

    if (nTab != s_nTab) {
        SOUNDSYSTEM_Play(2);
        herolookmenu_SetTab(nTab);
    }
    s_bTabFocus = 0;
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_CellExe(ControlObject *pControl)
{
    herolookmenu_Choose(s_nPage * CELL_COUNT + (int)UI_GetChildIndex(pControl, s_pCellGroup));
    s_bTabFocus = 0;
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_PageExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(2);
    herolookmenu_SetPage(s_nPage + (pControl == s_pPage[1] ? 1 : -1));
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_TurnExe(ControlObject *pControl)
{
    s_nTurn = (s_nTurn + (pControl == s_pTurn[1] ? 1 : 3)) % 4;
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_PreviewExe(ControlObject *pControl)
{
    (void)pControl;
    s_bWalk = !s_bWalk;
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_ResetExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    memset(&s_Look, 0, sizeof s_Look);
    herolookmenu_SetPage(0);
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_RandomExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    for (int i = 0; i < HEROLOOK_STYLE_COUNT; i++) {
        s_Look.aStyle[i] = (uint8_t)MATH_GetRandom(0, HEROLOOK_GetStyleCount(i) - 1);
    }
    herolookmenu_SetPage(MATH_Max(0, herolookmenu_GetChoice()) / CELL_COUNT);
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_BackExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    s_bOpen = 0;
    return CONTROL_HANDLED;
}

static int64_t herolookmenu_DoneExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    s_bOpen = 0;
    if (s_pfnDone != NULL) {
        HEROLOOK_SetForNewGame(&s_Look);
        s_pfnDone();
    } else {
        HEROLOOK_Set(&s_Look);
    }
    return CONTROL_HANDLED;
}

/* ---- drawing: the software renderer ------------------------------------------------- */

/* Black, nAlpha percent */
static void herolookmenu_Darken(int x, int y, int w, int h, int nAlpha)
{
    const int nLeft = SGL_UiToWorldPosX(x), nTop = SGL_UiToWorldPosY(y);

    GRP_AddAlpha(nAlpha);
    GRP_nColor = 0;
    GRP_FillRect(nLeft, nTop, SGL_UiToWorldPosX(x + w) - nLeft, SGL_UiToWorldPosY(y + h) - nTop);
    GRP_RemoveFilter();
}

static UIRECT herolookmenu_GetCellRect(int nCell)
{
    return ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pCellGroup, (unsigned)nCell));
}

/* The hero with pLook in the middle of a rectangle of the screen, each pixel nZoom times as large.
 * nBelow: how many of his pixels are below its lower edge */
static void herolookmenu_DrawHero(const HEROLOOK *pLook, int nX, int nY, int nW, int nH, int nZoom, int nBelow,
                                  int nDirection, int nAction, int nFrame)
{
    static uint16_t aPixel[ZOOM_MAX][ZOOM_MAX];
    const int nLeft = SGL_UiToWorldPosX(nX), nTop = SGL_UiToWorldPosY(nY);
    const int nWidth = SGL_UiToWorldPosX(nX + nW) - nLeft, nHeight = SGL_UiToWorldPosY(nY + nH) - nTop;
    const int w = MATH_Min(nWidth / nZoom, ZOOM_MAX), h = MATH_Min(nHeight / nZoom, ZOOM_MAX);
    const int x = nLeft + (nWidth - w) / 2, y = nTop + (nHeight - h) / 2;
    uint8_t *const pScreen = (uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * GRP_nDisplayBY +
                             (ptrdiff_t)GRP_nBPP * GRP_nDisplayBX;

    if (GRP_nBPP != 2 || nLeft < 0 || nTop < 0 || nLeft + nWidth > GRP_nDisplayW || nTop + nHeight > GRP_nDisplayH) {
        return;
    }
    GRP_SetClip(x, y, x + w - 1, y + h - 1);
    HEROLOOK_DrawPreview(s_pChar, pLook, x + w / 2, y + h + nBelow, nDirection, nAction, nFrame, 0);
    GRP_ResetClip();
    if (nZoom == 1) {
        return;
    }
    for (int i = 0; i < h; i++) {
        memcpy(aPixel[i], pScreen + (ptrdiff_t)GRP_nBPL * (y + i) + 2 * x, (size_t)w * 2);
    }
    for (int i = 0; i < h * nZoom; i++) {
        uint16_t *pDst =
            (uint16_t *)(void *)(pScreen + (ptrdiff_t)GRP_nBPL * (nTop + i + (nHeight - h * nZoom) / 2)) + nLeft +
            (nWidth - w * nZoom) / 2;

        for (int k = 0; k < w * nZoom; k++) {
            pDst[k] = aPixel[i / nZoom][k / nZoom];
        }
    }
}

static void herolookmenu_DrawCellHero(int nCell, int nChoice)
{
    const UIRECT rect = herolookmenu_GetCellRect(nCell);
    const int bHead = s_nTab < HEROLOOK_CLOTHES;
    HEROLOOK look = s_Look;

    herolookmenu_Apply(&look, nChoice);
    if (s_nTab < HEROLOOK_CLOTHES) {
        look.anWear[HEROLOOK_HEAD] = HEROLOOK_HIDDEN;
    } else if (s_nTab == HEROLOOK_CLOTHES) {
        look.anWear[HEROLOOK_BODY] = HEROLOOK_HIDDEN;
        look.anWear[HEROLOOK_CLOAK] = HEROLOOK_HIDDEN;
    }
    herolookmenu_DrawHero(&look, (int)rect.nX + CELL_IN, (int)rect.nY + CELL_IN, (int)rect.nW - 2 * CELL_IN,
                          (int)rect.nH - 2 * CELL_IN, bHead ? 2 : 1, bHead ? (s_nTab == HEROLOOK_SKIN || s_nTab == HEROLOOK_EYES ? FACE_Y : HEAD_Y) : -4,
                          s_nTab == HEROLOOK_STYLE_COUNT + HEROLOOK_CLOAK ? DIR_UP : DIR_DOWN, ACT_STAND_TOWN, 0);
}

static void herolookmenu_DrawScene(void)
{
    static const uint8_t aDirection[4] = {DIR_DOWN, DIR_LEFT, DIR_UP, DIR_RIGHT};
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;
    const int nFirst = s_nPage * CELL_COUNT;
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pPreview);

    if (s_pfnDone != NULL) { /* the game has darkened its scene already */
        herolookmenu_Darken(-8, -8, SGL_GetScreenWidth() + 16, SGL_GetScreenHeight() + 16, 55);
    }
    herolookmenu_Darken(nMidX + TAB_X + 4, nMidY + FRAME_Y + 4, TAB_W - 8, FRAME_H - 8, 70);
    herolookmenu_Darken(nMidX + GRID_X + 4, nMidY + FRAME_Y + 4, GRID_W - 8, FRAME_H - 8, 70);
    herolookmenu_Darken(nMidX + PANEL_X + 4, nMidY + FRAME_Y + 4, PANEL_W - 8, FRAME_H - 8, 70);
    if (s_nTab != HEROLOOK_PORTRAIT) {
        for (int i = 0; i < CELL_COUNT && nFirst + i < herolookmenu_GetChoiceCount(); i++) {
            herolookmenu_DrawCellHero(i, nFirst + i);
        }
    }
    herolookmenu_DrawHero(&s_Look, (int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, ZOOM, -4,
                          aDirection[s_nTurn], s_bWalk ? ACT_WALK_TOWN : ACT_STAND_TOWN,
                          (int)((s_bWalk ? g_nGlobalFrame : g_nGlobalFrame >> 1) & 0xffff));
}

/* ---- drawing: texts and pictures ------------------------------------------------------- */

static void herolookmenu_SetColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB(nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff);
}

static void herolookmenu_DrawFrame(int x, int y, int w, int h)
{
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
}

/* The face of a choice of HEROLOOK_PORTRAIT */
static void herolookmenu_DrawFace(int nChoice, int nMidX, int nMidY, int nScale)
{
    const int nClass = HEROLOOK_GetPortraitClassOfStyle(nChoice);

    GAMEMENU_DrawPicture(IMGSYS_UI_004, nClass < 0 ? LOC_FACE : UIPortrait_GetPortClass(nClass, PORTRAIT_MEDIUM),
                             nMidX, nMidY, nScale, 1, 0);
}

static void herolookmenu_DrawTab(int nTab)
{
    const int bChosen = nTab == s_nTab;

    GAMEMENU_DrawPlate(ControlObject_GetChild(s_pTabGroup, (unsigned)nTab), s_aszTab[nTab], TAB_SCALE, bChosen,
                           bChosen && (!s_bTabFocus || g_nGlobalFrame % 16 < 10) ? COLOR_TEXT : COLOR_LABEL);
}

static void herolookmenu_DrawCell(int nCell)
{
    const int nChoice = s_nPage * CELL_COUNT + nCell;
    const UIRECT rect = herolookmenu_GetCellRect(nCell);
    const int nMidX = (int)(rect.nX + rect.nW / 2), nMidY = (int)(rect.nY + rect.nH / 2);

    if (s_nTab == HEROLOOK_PORTRAIT) {
        herolookmenu_DrawFace(nChoice, nMidX, nMidY, 84);
    }
    if (herolookmenu_IsWardrobe() && nChoice < FIRST_ITEM) { /* the two may look alike */
        const int nHeight = (int)GRPX_GetFontHeight(0) + 4;
        const int y = (int)(rect.nY + rect.nH) - CELL_IN - nHeight;

        GRPX_FillRectRGBAlpha((int)rect.nX + CELL_IN, y, (int)rect.nW - 2 * CELL_IN, nHeight, 0, 0, 0, 75);
        herolookmenu_SetColor(COLOR_GOLD);
        GRPX_DrawStringWithFont(herolookmenu_GetChoiceName(nChoice), nMidX, y + 2, GRPX_ALIGN_CENTER, 0);
    }
    GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_CELL, nMidX, nMidY, CELL_SCALE, 1, 0);
    if (nChoice == herolookmenu_GetChoice()) {
        GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_CELL_ON, nMidX, nMidY, CELL_SCALE, 2, 0);
    }
}

static void herolookmenu_DrawArrow(ControlObject *pControl, int bRight)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GAMEMENU_DrawPicture(IMGSYS_UI_003, MENU_IsPressed(pControl) ? LOC_ARROW_ON : LOC_ARROW,
                             (int)(rect.nX + rect.nW / 2), (int)(rect.nY + rect.nH / 2), 100, 1, bRight);
}

static void herolookmenu_DrawTexts(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;
    const int nGridMid = nMidX + GRID_X + GRID_W / 2;
    char szText[128];

    IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01); /* not there in the game */
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, nMidY + TITLE_Y, 100, 1, 0);
    herolookmenu_SetColor(COLOR_TEXT);
    GRPX_DrawStringWithFont(s_pfnDone != NULL ? "Create your hero" : "Look and wardrobe", nMidX,
                            nMidY + TITLE_Y - (int)GRPX_GetFontHeight(1) / 2 - 2, GRPX_ALIGN_CENTER, 1);
    herolookmenu_SetColor(COLOR_LABEL);
    GRPX_DrawStringWithFont(s_pfnDone != NULL ? "You can change this later." : "Looks only. It changes no stats.",
                            nMidX + PANEL_X + PANEL_W, nMidY + TITLE_Y - 2, GRPX_ALIGN_RIGHT, 0);

    herolookmenu_SetColor(COLOR_GOLD);
    if (herolookmenu_GetPageCount() > 1) {
        snprintf(szText, sizeof szText, "%s  (%d/%d)", herolookmenu_GetChoiceName(herolookmenu_GetChoice()),
                 s_nPage + 1, herolookmenu_GetPageCount());
    } else {
        snprintf(szText, sizeof szText, "%s", herolookmenu_GetChoiceName(herolookmenu_GetChoice()));
    }
    GRPX_DrawStringWithFont(szText, nGridMid, nMidY + NAME_Y, GRPX_ALIGN_CENTER, 1);
    if (herolookmenu_IsWardrobe() && s_nItemCount == 0) {
        herolookmenu_SetColor(COLOR_LABEL);
        GRPX_DrawStringWithFont("Every piece you find is added here.", nGridMid, nMidY - 20, GRPX_ALIGN_CENTER, 0);
    }
}

void HEROLOOKMENU_Draw(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;

    herolookmenu_DrawScene();
    GRPX_Start();
    herolookmenu_DrawFrame(nMidX + TAB_X, nMidY + FRAME_Y, TAB_W, FRAME_H);
    herolookmenu_DrawFrame(nMidX + GRID_X, nMidY + FRAME_Y, GRID_W, FRAME_H);
    herolookmenu_DrawFrame(nMidX + PANEL_X, nMidY + FRAME_Y, PANEL_W, FRAME_H);
    herolookmenu_DrawTexts();
    for (int i = 0; i < herolookmenu_GetTabCount(); i++) {
        herolookmenu_DrawTab(i);
    }
    for (int i = 0; i < CELL_COUNT && s_nPage * CELL_COUNT + i < herolookmenu_GetChoiceCount(); i++) {
        herolookmenu_DrawCell(i);
    }
    GAMEMENU_DrawPicture(IMGSYS_UI_004, LOC_FACE_FRAME, nMidX + PANEL_X + 58, nMidY + FRAME_Y + 62, 76, 1, 0);
    herolookmenu_DrawFace(s_Look.aStyle[HEROLOOK_PORTRAIT], nMidX + PANEL_X + 58, nMidY + FRAME_Y + 62, 76);
    for (int i = 0; i < 2; i++) {
        herolookmenu_DrawArrow(s_pTurn[i], i);
        if (herolookmenu_GetPageCount() > 1) {
            herolookmenu_DrawArrow(s_pPage[i], i);
        }
    }
    GAMEMENU_DrawPlate(s_pBack, "Back", BUTTON_SCALE, MENU_IsPressed(s_pBack), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pReset, "Reset", BUTTON_SCALE, MENU_IsPressed(s_pReset), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pRandom, "Random", BUTTON_SCALE, MENU_IsPressed(s_pRandom), COLOR_GOLD);
    GAMEMENU_DrawPlate(s_pDone, s_pfnDone != NULL ? "Next" : "Done", 100, MENU_IsPressed(s_pDone), COLOR_TEXT);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    GRPX_End();
}

/* ---- open and close --------------------------------------------------------------------- */

static ControlObject *herolookmenu_CreateButton(ControlObject *pParent, CONTROL_EXECUTEPROC pfnExecute, int nCall, int x,
                                                int y, int w, int h)
{
    ControlObject *pButton = ControlButton_Create(pParent, pfnExecute);

    ControlObject_SetControlEventCallType(pButton, nCall);
    ControlObject_SetRect(pButton, x, y, w, h);
    return pButton;
}

void HEROLOOKMENU_Create(void)
{
    const int nWidth = SGL_GetScreenWidth(), nHeight = SGL_GetScreenHeight();
    const int nMidX = nWidth / 2, nMidY = nHeight / 2;
    const int nRight = nMidX + PANEL_X + PANEL_W;
    const int nTurnY = nMidY + FRAME_Y + FRAME_H - TURN_SIZE - 12;

    s_bOpen = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pTabGroup = UI_CreateGroupBaseControl(s_pRoot, nMidX + TAB_X, nMidY + TAB_Y, TAB_W, TAB_COUNT * TAB_H);
    for (int i = 0; i < TAB_COUNT; i++) {
        herolookmenu_CreateButton(s_pTabGroup, herolookmenu_TabExe, CONTROL_CALL_ON_PRESS, 0, i * TAB_H, TAB_W, TAB_H);
    }
    s_pCellGroup =
        UI_CreateGroupBaseControl(s_pRoot, nMidX + CELL_X, nMidY + CELL_Y, COLUMNS * CELL_W, ROWS * CELL_H);
    for (int i = 0; i < CELL_COUNT; i++) {
        herolookmenu_CreateButton(s_pCellGroup, herolookmenu_CellExe, CONTROL_CALL_ON_PRESS, i % COLUMNS * CELL_W,
                                  i / COLUMNS * CELL_H, CELL_W, CELL_H);
    }
    for (int i = 0; i < 2; i++) {
        s_pTurn[i] = herolookmenu_CreateButton(
            s_pRoot, herolookmenu_TurnExe, CONTROL_CALL_ON_PRESS,
            i == 0 ? nMidX + PANEL_X + 8 : nRight - 8 - TURN_SIZE, nTurnY, TURN_SIZE, TURN_SIZE);
        s_pPage[i] = herolookmenu_CreateButton(
            s_pRoot, herolookmenu_PageExe, CONTROL_CALL_ON_PRESS,
            i == 0 ? nMidX + GRID_X : nMidX + GRID_X + GRID_W - TURN_SIZE, nMidY + FRAME_Y + FRAME_H,
            TURN_SIZE, 36);
    }
    s_pPreview = herolookmenu_CreateButton(s_pRoot, herolookmenu_PreviewExe, CONTROL_CALL_ON_PRESS, nMidX + PANEL_X + 12,
                                           nMidY + FRAME_Y + 90, PANEL_W - 24, FRAME_H - TURN_SIZE - 100);
    s_pBack = herolookmenu_CreateButton(s_pRoot, herolookmenu_BackExe, CONTROL_CALL_ON_RELEASE, nMidX + TAB_X,
                                        nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    s_pReset = herolookmenu_CreateButton(s_pRoot, herolookmenu_ResetExe, CONTROL_CALL_ON_RELEASE, nMidX + TAB_X + BUTTON_W + 6,
                                         nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    s_pRandom =
        herolookmenu_CreateButton(s_pRoot, herolookmenu_RandomExe, CONTROL_CALL_ON_RELEASE,
                                  nMidX + TAB_X + 2 * (BUTTON_W + 6), nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    s_pDone = herolookmenu_CreateButton(s_pRoot, herolookmenu_DoneExe, CONTROL_CALL_ON_RELEASE, nMidX + PANEL_X,
                                        nMidY + BUTTON_Y, PANEL_W, BUTTON_H);
    ControlObject_SetActive(s_pRoot, 0);
}

void HEROLOOKMENU_Destroy(void)
{
    s_bOpen = 0;
    s_pChar = NULL;
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void HEROLOOKMENU_Open(const struct CHAR *pChar, void (*pfnDone)(void))
{
    if (s_pRoot == NULL || pChar == NULL) {
        return;
    }
    s_pChar = pChar;
    s_pfnDone = pfnDone;
    if (pfnDone != NULL) {
        HEROLOOK_GetForNewGame(&s_Look);
    } else {
        HEROLOOK_CollectOwned();
        s_Look = *HEROLOOK_Get();
    }
    s_nTurn = 0;
    s_bWalk = 0;
    s_bTabFocus = 0;
    ControlObject_SetActive(s_pRoot, 1);
    for (int i = 0; i < TAB_COUNT; i++) {
        ControlObject_SetActive(ControlObject_GetChild(s_pTabGroup, (unsigned)i), i < herolookmenu_GetTabCount());
    }
    herolookmenu_SetTab(0);
    s_bOpen = 1;
}

int HEROLOOKMENU_IsOpen(void)
{
    return s_bOpen;
}

/* ---- keys ----------------------------------------------------------------------------------- */

static void herolookmenu_MoveTab(int nStep)
{
    const int nCount = herolookmenu_GetTabCount();

    SOUNDSYSTEM_Play(2);
    herolookmenu_SetTab((s_nTab + nStep + nCount) % nCount);
}

static void herolookmenu_PressKey(void)
{
    const int nChoice = MATH_Max(0, herolookmenu_GetChoice());

    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        herolookmenu_DoneExe(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB)) {
        herolookmenu_MoveTab(1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB)) {
        herolookmenu_MoveTab(-1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
        if (s_bTabFocus) {
            herolookmenu_MoveTab(-1);
        } else {
            herolookmenu_Choose(nChoice - COLUMNS);
        }
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
        if (s_bTabFocus) {
            herolookmenu_MoveTab(1);
        } else {
            herolookmenu_Choose(nChoice + COLUMNS);
        }
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        if (nChoice % COLUMNS == 0) {
            s_bTabFocus = 1;
        } else if (!s_bTabFocus) {
            herolookmenu_Choose(nChoice - 1);
        }
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        if (s_bTabFocus) {
            s_bTabFocus = 0;
        } else {
            herolookmenu_Choose(nChoice + 1);
        }
    } else {
        return;
    }
    KEY_bPressed = 0;
}

void HEROLOOKMENU_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            herolookmenu_BackExe(NULL);
            KEY_ResetReleased();
        }
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        herolookmenu_PressKey();
    }
}
