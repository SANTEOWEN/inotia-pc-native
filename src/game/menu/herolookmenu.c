/* herolookmenu.c - see herolookmenu.h. From left to right: what is changed, the choices, and the
 * hero as chosen. The panels and the characters are drawn by the software renderer, the texts and
 * frames above them. */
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
#define COLUMNS       5
#define ROWS          4
#define CELL_COUNT    (COLUMNS * ROWS)
#define CHOICE_MAX    128
#define FIRST_ITEM    2 /* after "As worn" and "Hidden" */

/* On the screen, from its middle */
#define TAB_X     (-450)
#define TAB_W     152
#define TAB_H     52
#define GRID_X    (-286)
#define CELL_W    88
#define CELL_H    104
#define PANEL_X   168
#define PANEL_W   282
#define PANEL_Y   (-236)
#define PANEL_H   (ROWS * CELL_H)
#define NAME_Y    (PANEL_Y + PANEL_H + 8)
#define BUTTON_Y  226
#define BUTTON_W  150
#define BUTTON_H  52
#define TURN_SIZE 56

#define ZOOM     3
#define ZOOM_MAX 100 /* pixels of the framebuffer that are enlarged, in each direction */

/* RGB */
#define COLOR_BACK   0x15120f
#define COLOR_PANEL  0x211c17
#define COLOR_CELL   0x2c261f
#define COLOR_CHOSEN 0x4a3b26
#define COLOR_LINE   0x5a4c36
#define COLOR_GOLD   0xe2cb9e
#define COLOR_TEXT   0xffffff
#define COLOR_LABEL  0xa79c8a

static const char *const s_aszTab[TAB_COUNT] = {"Hair",    "Hair color", "Skin",  "Eyes",
                                                "Clothes", "Helmet",     "Armor", "Cloak"};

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

static void herolookmenu_Fill(int x, int y, int w, int h, unsigned nRGB)
{
    const int nLeft = SGL_UiToWorldPosX(x), nTop = SGL_UiToWorldPosY(y);

    GRP_nColor = GRP_GetPixelFromRGB_565((int)(nRGB >> 16 & 0xff), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
    GRP_FillRect(nLeft, nTop, SGL_UiToWorldPosX(x + w) - nLeft, SGL_UiToWorldPosY(y + h) - nTop);
}

static UIRECT herolookmenu_GetCellRect(int nCell)
{
    return ControlObject_GetAbsoluteRect(ControlObject_GetChild(s_pCellGroup, (unsigned)nCell));
}

static void herolookmenu_DrawCellHero(int nCell, int nChoice)
{
    const UIRECT rect = herolookmenu_GetCellRect(nCell);
    const int x = SGL_UiToWorldPosX((int)rect.nX + 3), y = SGL_UiToWorldPosY((int)rect.nY + 3);
    HEROLOOK look = s_Look;

    herolookmenu_Apply(&look, nChoice);
    if (s_nTab == HEROLOOK_HAIR) {
        look.anWear[HEROLOOK_HEAD] = HEROLOOK_HIDDEN;
    } else if (s_nTab == HEROLOOK_CLOTHES) {
        look.anWear[HEROLOOK_BODY] = HEROLOOK_HIDDEN;
        look.anWear[HEROLOOK_CLOAK] = HEROLOOK_HIDDEN;
    }
    GRP_SetClip(x, y, SGL_UiToWorldPosX((int)(rect.nX + rect.nW) - 3) - 1,
                SGL_UiToWorldPosY((int)(rect.nY + rect.nH) - 3) - 1);
    HEROLOOK_DrawPreview(s_pChar, &look, SGL_UiToWorldPosX((int)(rect.nX + rect.nW / 2)),
                         SGL_UiToWorldPosY((int)(rect.nY + rect.nH) - 8),
                         s_nTab == HEROLOOK_STYLE_COUNT + HEROLOOK_CLOAK ? DIR_UP : DIR_DOWN, ACT_STAND_TOWN, 0, 0);
    GRP_ResetClip();
}

/* Draws the hero in the panel, then makes what is around the feet ZOOM times as large */
static void herolookmenu_DrawLargeHero(void)
{
    static const uint8_t aDirection[4] = {DIR_DOWN, DIR_LEFT, DIR_UP, DIR_RIGHT};
    static uint16_t aPixel[ZOOM_MAX][ZOOM_MAX];
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pPreview);
    const int nLeft = SGL_UiToWorldPosX((int)rect.nX), nTop = SGL_UiToWorldPosY((int)rect.nY);
    const int nWidth = SGL_UiToWorldPosX((int)(rect.nX + rect.nW)) - nLeft;
    const int nHeight = SGL_UiToWorldPosY((int)(rect.nY + rect.nH)) - nTop;
    const int w = MATH_Min(nWidth / ZOOM, ZOOM_MAX), h = MATH_Min(nHeight / ZOOM, ZOOM_MAX);
    const int x = nLeft + (nWidth - w) / 2, y = nTop + (nHeight - h) / 2;
    uint8_t *const pScreen = (uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * GRP_nDisplayBY +
                             (ptrdiff_t)GRP_nBPP * GRP_nDisplayBX;

    if (GRP_nBPP != 2 || nLeft < 0 || nTop < 0 || nLeft + nWidth > GRP_nDisplayW || nTop + nHeight > GRP_nDisplayH) {
        return;
    }
    GRP_SetClip(x, y, x + w - 1, y + h - 1);
    HEROLOOK_DrawPreview(s_pChar, &s_Look, x + w / 2, y + h - 4, aDirection[s_nTurn],
                         s_bWalk ? ACT_WALK_TOWN : ACT_STAND_TOWN,
                         (int)((s_bWalk ? g_nGlobalFrame : g_nGlobalFrame >> 1) & 0xffff), 0);
    GRP_ResetClip();
    for (int i = 0; i < h; i++) {
        memcpy(aPixel[i], pScreen + (ptrdiff_t)GRP_nBPL * (y + i) + 2 * x, (size_t)w * 2);
    }
    for (int i = 0; i < h * ZOOM; i++) {
        uint16_t *pDst = (uint16_t *)(void *)(pScreen + (ptrdiff_t)GRP_nBPL * (nTop + i + (nHeight - h * ZOOM) / 2)) +
                         nLeft + (nWidth - w * ZOOM) / 2;

        for (int k = 0; k < w * ZOOM; k++) {
            pDst[k] = aPixel[i / ZOOM][k / ZOOM];
        }
    }
}

static void herolookmenu_DrawScene(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;
    const int nFirst = s_nPage * CELL_COUNT;

    herolookmenu_Fill(-8, -8, SGL_GetScreenWidth() + 16, SGL_GetScreenHeight() + 16, COLOR_BACK);
    herolookmenu_Fill(nMidX + PANEL_X, nMidY + PANEL_Y, PANEL_W, PANEL_H, COLOR_PANEL);
    for (int i = 0; i < CELL_COUNT && nFirst + i < herolookmenu_GetChoiceCount(); i++) {
        const UIRECT rect = herolookmenu_GetCellRect(i);

        herolookmenu_Fill((int)rect.nX + 3, (int)rect.nY + 3, (int)rect.nW - 6, (int)rect.nH - 6,
                          nFirst + i == herolookmenu_GetChoice() ? COLOR_CHOSEN : COLOR_CELL);
        if (s_nTab != HEROLOOK_HAIR_COLOR && s_nTab != HEROLOOK_SKIN && s_nTab != HEROLOOK_EYES) {
            herolookmenu_DrawCellHero(i, nFirst + i);
        }
    }
    herolookmenu_DrawLargeHero();
}

/* ---- drawing: texts and frames --------------------------------------------------------- */

static void herolookmenu_SetColor(unsigned nRGB)
{
    GRPX_SetFontColorFromRGB(nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff);
}

static void herolookmenu_FillX(int x, int y, int w, int h, unsigned nRGB)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16 & 0xff, nRGB >> 8 & 0xff, nRGB & 0xff, 100);
}

static void herolookmenu_DrawFrame(int x, int y, int w, int h, int nThick, unsigned nRGB)
{
    herolookmenu_FillX(x, y, w, nThick, nRGB);
    herolookmenu_FillX(x, y + h - nThick, w, nThick, nRGB);
    herolookmenu_FillX(x, y + nThick, nThick, h - 2 * nThick, nRGB);
    herolookmenu_FillX(x + w - nThick, y + nThick, nThick, h - 2 * nThick, nRGB);
}

/* A round patch of colour */
static void herolookmenu_DrawSwatch(int nMidX, int nMidY, int nRadius, unsigned nRGB)
{
    for (int i = -nRadius; i < nRadius; i += 2) {
        int w = nRadius;

        while (w > 0 && w * w + (i + 1) * (i + 1) > nRadius * nRadius) {
            w--;
        }
        herolookmenu_FillX(nMidX - w, nMidY + i, 2 * w, 2, nRGB);
    }
}

static void herolookmenu_DrawTab(ControlObject *pControl)
{
    const int nTab = (int)UI_GetChildIndex(pControl, s_pTabGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY;
    const int bChosen = nTab == s_nTab;

    if (nTab >= herolookmenu_GetTabCount()) {
        return;
    }
    if (bChosen) {
        herolookmenu_FillX(x, y, (int)rect.nW - 8, (int)rect.nH - 4, s_bTabFocus ? COLOR_CHOSEN : COLOR_PANEL);
        herolookmenu_FillX(x, y, 4, (int)rect.nH - 4, COLOR_GOLD);
    }
    herolookmenu_SetColor(bChosen ? COLOR_GOLD : COLOR_LABEL);
    GRPX_DrawStringWithFont(s_aszTab[nTab], x + 18, y + (int)(rect.nH - 4 - GRPX_GetFontHeight(1)) / 2, GRPX_ALIGN_LEFT,
                            1);
}

static void herolookmenu_DrawCell(ControlObject *pControl)
{
    const int nChoice = s_nPage * CELL_COUNT + (int)UI_GetChildIndex(pControl, s_pCellGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nMidX = (int)(rect.nX + rect.nW / 2), nMidY = (int)(rect.nY + rect.nH / 2);

    if (s_nTab == HEROLOOK_HAIR_COLOR || s_nTab == HEROLOOK_SKIN || s_nTab == HEROLOOK_EYES) {
        const int nRGB = HEROLOOK_GetSwatch(s_nTab, nChoice);

        if (nRGB < 0) {
            herolookmenu_SetColor(COLOR_LABEL);
            GRPX_DrawStringWithFont("Auto", nMidX, nMidY - (int)GRPX_GetFontHeight(1) / 2, GRPX_ALIGN_CENTER, 1);
        } else {
            herolookmenu_DrawSwatch(nMidX, nMidY, 28, COLOR_BACK);
            herolookmenu_DrawSwatch(nMidX, nMidY, 25, (unsigned)nRGB);
        }
    }
    if (herolookmenu_IsWardrobe() && nChoice < FIRST_ITEM) { /* the two may look alike */
        const int nHeight = (int)GRPX_GetFontHeight(0) + 4;
        const int y = (int)(rect.nY + rect.nH) - 3 - nHeight;

        herolookmenu_FillX((int)rect.nX + 3, y, (int)rect.nW - 6, nHeight, COLOR_BACK);
        herolookmenu_SetColor(COLOR_GOLD);
        GRPX_DrawStringWithFont(herolookmenu_GetChoiceName(nChoice), nMidX, y + 2, GRPX_ALIGN_CENTER, 0);
    }
    if (nChoice == herolookmenu_GetChoice()) {
        herolookmenu_DrawFrame((int)rect.nX + 2, (int)rect.nY + 2, (int)rect.nW - 4, (int)rect.nH - 4, 3, COLOR_GOLD);
    }
}

static void herolookmenu_DrawButton(ControlObject *pControl, const char *szText, int bMain)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;

    herolookmenu_FillX(x, y, w, h, bMain ? COLOR_GOLD : COLOR_LINE);
    herolookmenu_FillX(x + 2, y + 2, w - 4, h - 4,
                       MENU_IsPressed(pControl) ? COLOR_LINE : bMain ? COLOR_CHOSEN : COLOR_PANEL);
    herolookmenu_SetColor(bMain ? COLOR_TEXT : COLOR_GOLD);
    GRPX_DrawStringWithFont(szText, x + w / 2, y + (h - (int)GRPX_GetFontHeight(1)) / 2, GRPX_ALIGN_CENTER, 1);
}

/* A triangle to the left or right */
static void herolookmenu_DrawArrow(ControlObject *pControl, int bRight)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nMidX = (int)(rect.nX + rect.nW / 2), nMidY = (int)(rect.nY + rect.nH / 2);

    for (int i = 0; i < 16; i += 2) {
        herolookmenu_FillX(nMidX + (bRight ? 6 - i : i - 8), nMidY - i, 2, 2 * i + 2,
                           MENU_IsPressed(pControl) ? COLOR_TEXT : COLOR_GOLD);
    }
}

static void herolookmenu_DrawTexts(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2, nMidY = SGL_GetScreenHeight() / 2;
    const int nGridMid = nMidX + GRID_X + COLUMNS * CELL_W / 2;
    char szText[128];

    herolookmenu_SetColor(COLOR_TEXT);
    GRPX_DrawStringWithFont(s_pfnDone != NULL ? "Create your hero" : "Look and wardrobe", nMidX + TAB_X, nMidY - 292,
                            GRPX_ALIGN_LEFT, 2);
    herolookmenu_SetColor(COLOR_LABEL);
    GRPX_DrawStringWithFont(s_pfnDone != NULL ? "You can change this later." : "Looks only. It changes no stats.",
                            nMidX + PANEL_X + PANEL_W, nMidY - 280, GRPX_ALIGN_RIGHT, 0);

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
        GRPX_DrawStringWithFont("Every piece you find is added here.", nGridMid, nMidY - 40, GRPX_ALIGN_CENTER, 0);
    }
}

void HEROLOOKMENU_Draw(void)
{
    herolookmenu_DrawScene();
    GRPX_Start();
    herolookmenu_DrawTexts();
    for (int i = 0; i < herolookmenu_GetTabCount(); i++) {
        herolookmenu_DrawTab(ControlObject_GetChild(s_pTabGroup, (unsigned)i));
    }
    for (int i = 0; i < CELL_COUNT && s_nPage * CELL_COUNT + i < herolookmenu_GetChoiceCount(); i++) {
        herolookmenu_DrawCell(ControlObject_GetChild(s_pCellGroup, (unsigned)i));
    }
    for (int i = 0; i < 2; i++) {
        herolookmenu_DrawArrow(s_pTurn[i], i);
        if (herolookmenu_GetPageCount() > 1) {
            herolookmenu_DrawArrow(s_pPage[i], i);
        }
    }
    herolookmenu_DrawButton(s_pBack, "Back", 0);
    herolookmenu_DrawButton(s_pReset, "Reset", 0);
    herolookmenu_DrawButton(s_pRandom, "Random", 0);
    herolookmenu_DrawButton(s_pDone, s_pfnDone != NULL ? "Next" : "Done", 1);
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
    const int nTurnY = nMidY + PANEL_Y + PANEL_H - TURN_SIZE - 4;

    s_bOpen = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pTabGroup = UI_CreateGroupBaseControl(s_pRoot, nMidX + TAB_X, nMidY + PANEL_Y, TAB_W, TAB_COUNT * TAB_H);
    for (int i = 0; i < TAB_COUNT; i++) {
        herolookmenu_CreateButton(s_pTabGroup, herolookmenu_TabExe, CONTROL_CALL_ON_PRESS, 0, i * TAB_H, TAB_W, TAB_H);
    }
    s_pCellGroup =
        UI_CreateGroupBaseControl(s_pRoot, nMidX + GRID_X, nMidY + PANEL_Y, COLUMNS * CELL_W, ROWS * CELL_H);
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
            i == 0 ? nMidX + GRID_X : nMidX + GRID_X + COLUMNS * CELL_W - TURN_SIZE, nMidY + PANEL_Y + PANEL_H - 2,
            TURN_SIZE, 44);
    }
    s_pPreview = herolookmenu_CreateButton(s_pRoot, herolookmenu_PreviewExe, CONTROL_CALL_ON_PRESS, nMidX + PANEL_X + 4,
                                           nMidY + PANEL_Y + 4, PANEL_W - 8, PANEL_H - TURN_SIZE - 12);
    s_pBack = herolookmenu_CreateButton(s_pRoot, herolookmenu_BackExe, CONTROL_CALL_ON_RELEASE, nMidX + TAB_X,
                                        nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    s_pReset = herolookmenu_CreateButton(s_pRoot, herolookmenu_ResetExe, CONTROL_CALL_ON_RELEASE, nMidX + GRID_X,
                                         nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
    s_pRandom =
        herolookmenu_CreateButton(s_pRoot, herolookmenu_RandomExe, CONTROL_CALL_ON_RELEASE,
                                  nMidX + GRID_X + BUTTON_W + 12, nMidY + BUTTON_Y, BUTTON_W, BUTTON_H);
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
