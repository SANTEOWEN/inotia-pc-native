/* enhancemenu.c - PORT: the scene ENHANCE of the armour sellers (item/armortrait.h), on the whole screen: whose armour
 * at the top, the pieces at the left, the attributes in the middle, and what the chosen one costs at the right.
 * Nothing here is in the original. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/player.h"
#include "game/event/trialart.h"
#include "game/item/armortrait.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/pill.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/shop/money.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen, which is 640 high */
#define EDGE         4
#define TOP_H        84 /* the back button and the owners */
#define TAB_W_MAX    230
#define CELL         80 /* of a piece */
#define COLUMNS      3
#define ROWS         6
#define PAGE         (COLUMNS * ROWS)
#define PIECES_MAX   (INVEN_BAG_COUNT * INVEN_SLOT_COUNT)
#define PANEL_W_MIN  330
#define PANEL_W_MAX  440
#define PANEL_W_WIDE 360
#define PAD          20
#define BUTTON_H     58
#define ICON         64
#define TRAIT_COLUMNS 2
#define TRAIT_ROWS   (ARMORTRAIT_COUNT / TRAIT_COLUMNS)

/* Pictures of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK_ON 2
#define LOC_BACK    3

#define IMAGE_COINS 0xe /* as in money.c */
#define COIN_W      40

/* RGB */
#define COLOR_GOLD  0xe2cb9e
#define COLOR_TEXT  0xffffff
#define COLOR_BONUS 0x7ddc6a
#define COLOR_DIM   0xa39c8e
#define COLOR_OFF   0x5c564e
#define COLOR_NONE  0xf08070

#define TAB_BAG  PARTY_MAX
#define TABS     (PARTY_MAX + 1)

enum { FOCUS_TABS, FOCUS_PIECES, FOCUS_TRAITS }; /* where the keys move */

static ControlObject *s_pScene, *s_pBack, *s_pEnhance, *s_apPage[2];
static ControlObject *s_apTab[TABS], *s_apPiece[PAGE], *s_apTrait[ARMORTRAIT_COUNT];
static int64_t s_nScreenW, s_nScreenH;
static UIRECT s_Panel;
static int s_nFont; /* of the texts in there, with more room a larger one */
static ITEM *s_apItem[PIECES_MAX]; /* of this owner */
static int s_nItems;
static int s_nTab, s_nPage, s_nItem, s_nTrait, s_nFocus;
static X_TEXTCTRL s_Text;

static ITEM *enhancemenu_GetItem(void)
{
    return s_nItem < s_nItems ? s_apItem[s_nItem] : NULL;
}

/* A page of the bags needs buttons below only when there are more */
static int enhancemenu_GetPages(void)
{
    return MATH_Max((s_nItems + PAGE - 1) / PAGE, 1);
}

static void enhancemenu_ShowControls(void)
{
    for (int i = 0; i < PAGE; i++) {
        ControlObject_SetShow(s_apPiece[i], s_nPage * PAGE + i < s_nItems);
    }
    for (int i = 0; i < 2; i++) {
        ControlObject_SetShow(s_apPage[i], enhancemenu_GetPages() > 1);
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        ControlObject_SetShow(s_apTab[i], PARTY_GetMember(i) != NULL);
    }
}

static void enhancemenu_SelectItem(int nItem)
{
    int nTrait;

    s_nItem = MATH_Max(MATH_Min(nItem, s_nItems - 1), 0);
    s_nPage = s_nItem / PAGE;
    nTrait = ARMORTRAIT_FromItem(enhancemenu_GetItem(), NULL);
    s_nTrait = nTrait >= 0 ? nTrait : s_nTrait; /* most come to make it better */
    enhancemenu_ShowControls();
}

static void enhancemenu_SelectTab(int nTab)
{
    s_nTab = nTab;
    s_nItems = 0;
    for (int i = 0; nTab != TAB_BAG && i < CHAR_EQUIP_COUNT; i++) {
        ITEM *pItem = CHAR_GetEquipItem(PARTY_GetMember(nTab), i);

        if (ARMORTRAIT_IsArmor(pItem)) {
            s_apItem[s_nItems++] = pItem;
        }
    }
    for (int i = 0; nTab == TAB_BAG && i < PIECES_MAX; i++) {
        ITEM *pItem = INVEN_pItem[i / INVEN_SLOT_COUNT][i % INVEN_SLOT_COUNT];

        if (ARMORTRAIT_IsArmor(pItem)) {
            s_apItem[s_nItems++] = pItem;
        }
    }
    enhancemenu_SelectItem(0);
}

static int64_t enhancemenu_Close(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonTabExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_PIECES;
    enhancemenu_SelectTab((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonPieceExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_PIECES;
    enhancemenu_SelectItem(s_nPage * PAGE + (int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonPageExe(ControlObject *pControl)
{
    const int nPages = enhancemenu_GetPages();

    SOUNDSYSTEM_Play(1);
    enhancemenu_SelectItem((s_nPage + (ControlObject_GetID(pControl) != 0 ? 1 : nPages - 1)) % nPages * PAGE);
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonTraitExe(ControlObject *pControl)
{
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_TRAITS;
    s_nTrait = (int)ControlObject_GetID(pControl);
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonEnhanceExe(ControlObject *pControl)
{
    ITEM *pItem = enhancemenu_GetItem();

    (void)pControl;
    SOUNDSYSTEM_Play(pItem != NULL && ARMORTRAIT_Enhance(pItem, s_nTrait) ? 9 : 0);
    return CONTROL_HANDLED;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static void enhancemenu_DrawText(const char *szText, int x, int nMidY, int nAlign, int nFont, unsigned nColor)
{
    SELECTMODE_DrawText(szText, x, GAMEMENU_GetTextTop(nMidY, nFont), nAlign, nFont, nColor);
}

static void enhancemenu_Fill(int x, int y, int w, int h, unsigned nRGB, int nAlpha)
{
    GRPX_FillRectRGBAlpha(x, y, w, h, nRGB >> 16, nRGB >> 8 & 255, nRGB & 255, nAlpha);
}

/* Four corners around what is chosen; white where the keys are */
static void enhancemenu_DrawMark(int x, int y, int nSize, int bKeys)
{
    const unsigned nRGB = bKeys ? COLOR_TEXT : COLOR_GOLD;

    for (int i = 0; i < 4; i++) {
        enhancemenu_Fill(x + (i & 1 ? nSize - 16 : 0), y + (i & 2 ? nSize - 3 : 0), 16, 3, nRGB, 100);
        enhancemenu_Fill(x + (i & 1 ? nSize - 3 : 0), y + (i & 2 ? nSize - 16 : 0), 3, 16, nRGB, 100);
    }
}

/* So many of five small steps are lit */
static void enhancemenu_DrawSteps(int nMidX, int y, int nLevel, int nMax)
{
    for (int i = 0; i < nMax; i++) {
        const int x = nMidX - nMax * 7 + i * 14 + 1;

        enhancemenu_Fill(x - 1, y - 1, 14, 8, 0x0c0a0c, 100);
        enhancemenu_Fill(x + 1, y + 1, 10, 4, i < nLevel ? COLOR_BONUS : 0x4a453e, 100);
    }
}

static void enhancemenu_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2), y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

static void enhancemenu_DrawTab(ControlObject *pControl)
{
    const int nTab = (int)ControlObject_GetID(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    PILL_Draw(pControl, nTab == TAB_BAG ? "Bags" : CHAR_GetName(PARTY_GetMember(nTab)), 1, nTab == s_nTab);
    if (nTab == s_nTab && s_nFocus == FOCUS_TABS) {
        enhancemenu_Fill((int)(rect.nX + rect.nW / 2) - 30, (int)rect.nY + PILL_H + 4, 60, 3, COLOR_TEXT, 100);
    }
}

static void enhancemenu_DrawPiece(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nItem = s_nPage * PAGE + (int)ControlObject_GetID(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY;
    int nLevel;

    if (nItem >= s_nItems) {
        return;
    }
    ITEM_DrawPorting(s_apItem[nItem], x + 3, y - 1, 0, 0);
    if (ARMORTRAIT_FromItem(s_apItem[nItem], &nLevel) >= 0) {
        enhancemenu_DrawSteps(x + CELL / 2, y + CELL - 12, nLevel, nLevel);
    }
    if (nItem == s_nItem || MENU_IsPressed(pControl)) {
        enhancemenu_DrawMark(x + 1, y + 1, CELL - 2, s_nFocus == FOCUS_PIECES);
    }
}

static void enhancemenu_DrawPage(ControlObject *pControl)
{
    PILL_Draw(pControl, ControlObject_GetID(pControl) != 0 ? ">" : "<", 1, 0);
}

static void enhancemenu_DrawTrait(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nTrait = (int)ControlObject_GetID(pControl), nMidX = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + (rect.nH - ICON - 34) / 2);
    const int bOn = nTrait == s_nTrait || MENU_IsPressed(pControl);
    int nLevel;

    TRIALICON_Draw(TRIALICON_TRAITS + nTrait, nMidX, y, GRPX_ALIGN_CENTER, 0);
    if (bOn) {
        enhancemenu_DrawMark(nMidX - ICON / 2 - 7, y - 7, ICON + 14, s_nFocus == FOCUS_TRAITS);
    }
    if (ARMORTRAIT_FromItem(enhancemenu_GetItem(), &nLevel) == nTrait) {
        enhancemenu_DrawSteps(nMidX, y + ICON - 2, nLevel, nLevel);
    }
    enhancemenu_DrawText(ARMORTRAIT_GetInfo(nTrait)->szName, nMidX, y + ICON + 22, GRPX_ALIGN_CENTER, 1, bOn ? COLOR_TEXT : COLOR_GOLD);
}

static const char *enhancemenu_Percent(int nPerMille, char *szText, size_t nSize)
{
    snprintf(szText, nSize, nPerMille % 10 != 0 ? "%d.%d%%" : "%d%%", nPerMille / 10, nPerMille % 10);
    return szText;
}

/* The five values side by side: what it has is green, what this piece can never have is dark */
static void enhancemenu_DrawValues(const ITEM *pItem, int x, int y, int w)
{
    const int nLevel = ARMORTRAIT_GetNextLevel(pItem, s_nTrait) - 1, nMax = ARMORTRAIT_GetMaxLevel(pItem);
    char szText[16];

    for (int i = 1; i <= ARMORTRAIT_LEVELS; i++) {
        const int nMidX = x + w * (2 * i - 1) / (2 * ARMORTRAIT_LEVELS);
        const unsigned nColor = i == nLevel ? COLOR_BONUS : i > nMax ? COLOR_OFF : i == nLevel + 1 ? COLOR_TEXT : COLOR_DIM;

        enhancemenu_DrawText(enhancemenu_Percent(ARMORTRAIT_GetInfo(s_nTrait)->nStep * i, szText, sizeof szText), nMidX, y,
                             GRPX_ALIGN_CENTER, 1, nColor);
        enhancemenu_Fill(nMidX - w / 12, y + 18, w / 6, 4, i <= nLevel ? COLOR_BONUS : i > nMax ? 0x2c2824 : 0x5c564e, 100);
    }
}

/* Gold, silver and copper with their coins */
static void enhancemenu_DrawPrice(int nPrice, int nMidX, int y)
{
    const int aCoin[3] = {(int)MONEY_GetGold(nPrice), (int)MONEY_GetSilver(nPrice), (int)MONEY_GetCooper(nPrice)};
    const unsigned nColor = INVEN_GetMoney() < nPrice ? COLOR_NONE : COLOR_TEXT;
    int nWidth = 0;
    char szText[16];

    for (int bDraw = 0; bDraw < 2; bDraw++) { /* how wide it is comes first */
        int x = nMidX - nWidth / 2;

        nWidth = 0;
        for (int i = 0; i < 3; i++) {
            if (aCoin[i] == 0) {
                continue;
            }
            snprintf(szText, sizeof szText, "%d", aCoin[i]);
            if (bDraw) {
                enhancemenu_DrawText(szText, x + nWidth, y, GRPX_ALIGN_LEFT, 1, nColor);
            }
            nWidth += GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1) + 4;
            if (bDraw) {
                MENU_DrawLoc(IMAGE_COINS, i, x + nWidth, y - 12, GRPX_ALIGN_LEFT, 1);
            }
            nWidth += COIN_W;
        }
    }
}

static void enhancemenu_DrawCost(const ARMORTRAITCOST *pCost, int x, int y, int w)
{
    char szText[32];

    for (int i = 0; i < pCost->nStuff; i++) {
        const int nItemID = pCost->aStuff[i].nItemID, nNeed = pCost->aStuff[i].nCount, nHave = INVEN_GetItemCount(nItemID);
        const int nMidX = x + w * (2 * i + 1) / (2 * pCost->nStuff);

        ITEM_DrawByIDPorting(nItemID, nMidX, y + 30, 0, 0, 0);
        snprintf(szText, sizeof szText, "%d / %d", nHave, nNeed);
        enhancemenu_DrawText(szText, nMidX, y + 78, GRPX_ALIGN_CENTER, s_nFont, nHave < nNeed ? COLOR_NONE : COLOR_TEXT);
    }
    enhancemenu_DrawPrice(pCost->nGold, x + w / 2, y + 114);
}

static void enhancemenu_DrawPanel(void)
{
    const int x = (int)s_Panel.nX + PAD, w = (int)s_Panel.nW - 2 * PAD;
    const ITEM *pItem = enhancemenu_GetItem();
    const ARMORTRAIT *pTrait = ARMORTRAIT_GetInfo(s_nTrait);
    ARMORTRAITCOST Cost;
    char szText[256], szValue[16];
    int y = (int)s_Panel.nY + PAD, nLevel, nHas;

    if (pItem == NULL) {
        enhancemenu_DrawText("No armor here", x + w / 2, y + 40, GRPX_ALIGN_CENTER, 1, COLOR_DIM);
        return;
    }
    ITEM_GetName(pItem, szText);
    while (strlen(szText) > 3 && GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), s_nFont) > w) {
        szText[strlen(szText) - 1] = '\0';
    }
    enhancemenu_DrawText(szText, x + w / 2, y + 14, GRPX_ALIGN_CENTER, s_nFont, COLOR_TEXT);
    snprintf(szText, sizeof szText, "Level %d", ITEM_GetAbilityLevel(pItem));
    enhancemenu_DrawText(szText, x + w / 2, y + 40, GRPX_ALIGN_CENTER, 0, COLOR_DIM);
    enhancemenu_Fill(x, y + 58, w, 2, 0x705a3a, 80);
    TRIALICON_Draw(TRIALICON_TRAITS + s_nTrait, x, y + 72, GRPX_ALIGN_LEFT, 0);
    enhancemenu_DrawText(pTrait->szName, x + ICON + 12, y + 88, GRPX_ALIGN_LEFT, 1, COLOR_GOLD);
    if (s_nTab != TAB_BAG) {
        snprintf(szText, sizeof szText, "All pieces: %s",
                 enhancemenu_Percent(ARMORTRAIT_GetValue(PARTY_GetMember(s_nTab), s_nTrait), szValue, sizeof szValue));
        enhancemenu_DrawText(szText, x + ICON + 12, y + 118, GRPX_ALIGN_LEFT, s_nFont, COLOR_DIM);
    }
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, pTrait->szText, w, 0, s_nFont, 0xffffffff);
    X_TEXTCTRL_DrawTextControl(&s_Text, x, y + 150);
    enhancemenu_DrawValues(pItem, x, y + 236, w);
    nHas = ARMORTRAIT_FromItem(pItem, &nLevel);
    if (!ARMORTRAIT_GetCost(pItem, s_nTrait, &Cost)) {
        const int bDone = nLevel >= ARMORTRAIT_LEVELS;

        snprintf(szText, sizeof szText, bDone ? "This is the highest level" : "More needs armor of level %d", nLevel * ARMORTRAIT_TIER_STEP);
        enhancemenu_DrawText(szText, x + w / 2, y + 310, GRPX_ALIGN_CENTER, s_nFont, bDone ? COLOR_BONUS : COLOR_NONE);
        return;
    }
    enhancemenu_DrawCost(&Cost, x, y + 276, w);
    if (nHas >= 0 && nHas != s_nTrait) {
        snprintf(szText, sizeof szText, "Replaces %s %d", ARMORTRAIT_GetInfo(nHas)->szName, nLevel);
        enhancemenu_DrawText(szText, x + w / 2, y + 426, GRPX_ALIGN_CENTER, s_nFont, COLOR_NONE);
    }
}

static void enhancemenu_DrawEnhance(ControlObject *pControl)
{
    const ITEM *pItem = enhancemenu_GetItem();
    ARMORTRAITCOST Cost;

    PILL_Draw(pControl, "Enhance", pItem != NULL && ARMORTRAIT_GetCost(pItem, s_nTrait, &Cost) && ARMORTRAIT_CanPay(&Cost), 1);
}

static void enhancemenu_Draw(void)
{
    const int x = (int)s_Panel.nX, y = (int)s_Panel.nY, w = (int)s_Panel.nW, h = (int)s_Panel.nH;

    GRPX_FillRectRGBAlpha(0, 0, (int)s_nScreenW, (int)s_nScreenH, 8, 6, 10, 55);
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < TABS; i++) {
        if (i == TAB_BAG || PARTY_GetMember(i) != NULL) {
            ControlButton_Draw(s_apTab[i]);
        }
    }
    for (int i = 0; i < PAGE; i++) {
        ControlButton_Draw(s_apPiece[i]);
    }
    for (int i = 0; i < 2 && enhancemenu_GetPages() > 1; i++) {
        ControlButton_Draw(s_apPage[i]);
    }
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        ControlButton_Draw(s_apTrait[i]);
    }
    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 60);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    enhancemenu_DrawPanel();
    ControlButton_Draw(s_pEnhance);
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void enhancemenu_Layout(void)
{
    const int nGridX = EDGE + 8, nGridW = COLUMNS * CELL;
    int nTabs = 1, nTabW, nMidX, nMidW, nPlace = 0;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    s_Panel.nW = MATH_Min(MATH_Max((int)s_nScreenW * 32 / 100, PANEL_W_MIN), PANEL_W_MAX);
    s_Panel.nX = s_nScreenW - EDGE - s_Panel.nW;
    s_Panel.nY = EDGE;
    s_Panel.nH = s_nScreenH - 2 * EDGE;
    s_nFont = s_Panel.nW >= PANEL_W_WIDE;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    for (int i = 0; i < PARTY_MAX; i++) {
        nTabs += PARTY_GetMember(i) != NULL;
    }
    nTabW = MATH_Min(((int)s_Panel.nX - TOP_H - EDGE) / nTabs, TAB_W_MAX);
    for (int i = 0; i < TABS; i++) {
        ControlObject_SetRect(s_apTab[i], TOP_H + nPlace * nTabW, 14, nTabW, BUTTON_H);
        nPlace += i == TAB_BAG || PARTY_GetMember(i) != NULL;
    }
    for (int i = 0; i < PAGE; i++) {
        ControlObject_SetRect(s_apPiece[i], nGridX + i % COLUMNS * CELL, TOP_H + 8 + i / COLUMNS * CELL, CELL, CELL);
    }
    for (int i = 0; i < 2; i++) {
        ControlObject_SetRect(s_apPage[i], nGridX + i * nGridW / 2, TOP_H + 12 + ROWS * CELL, nGridW / 2, BUTTON_H);
    }
    nMidX = nGridX + nGridW + 12;
    nMidW = MATH_Min((int)s_Panel.nX - nMidX - 8, 560);
    nMidX += ((int)s_Panel.nX - 8 - nMidX - nMidW) / 2;
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        const int nH = ((int)s_nScreenH - TOP_H - EDGE) / TRAIT_ROWS;

        ControlObject_SetRect(s_apTrait[i], nMidX + i % TRAIT_COLUMNS * nMidW / TRAIT_COLUMNS, TOP_H + i / TRAIT_COLUMNS * nH,
                              nMidW / TRAIT_COLUMNS, nH);
    }
    ControlObject_SetRect(s_pEnhance, s_Panel.nX + PAD, s_Panel.nY + s_Panel.nH - PAD - BUTTON_H, s_Panel.nW - 2 * PAD, BUTTON_H);
}

static ControlObject *enhancemenu_CreateButton(CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw, int nID)
{
    ControlObject *pButton = ControlButton_Create(s_pScene, fpExecute);

    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, fpDraw);
    ControlObject_SetID(pButton, (unsigned)nID);
    return pButton;
}

void Scene_Init_POPUP_SC_ENHANCE(void)
{
    UI_SetRefreshLCDFlag(1);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLE_SETTINGS_01);
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = enhancemenu_CreateButton(enhancemenu_Close, enhancemenu_DrawBack, 0);
    ControlObject_SetRect(s_pBack, 0, 2, 74, 81);
    for (int i = 0; i < TABS; i++) {
        s_apTab[i] = enhancemenu_CreateButton(enhancemenu_ButtonTabExe, enhancemenu_DrawTab, i);
    }
    for (int i = 0; i < PAGE; i++) {
        s_apPiece[i] = enhancemenu_CreateButton(enhancemenu_ButtonPieceExe, enhancemenu_DrawPiece, i);
    }
    for (int i = 0; i < 2; i++) {
        s_apPage[i] = enhancemenu_CreateButton(enhancemenu_ButtonPageExe, enhancemenu_DrawPage, i);
    }
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        s_apTrait[i] = enhancemenu_CreateButton(enhancemenu_ButtonTraitExe, enhancemenu_DrawTrait, i);
    }
    s_pEnhance = enhancemenu_CreateButton(enhancemenu_ButtonEnhanceExe, enhancemenu_DrawEnhance, 0);
    X_TEXTCTRL_InitTextControl(&s_Text);
    s_nTrait = 0;
    s_nFocus = FOCUS_PIECES;
    enhancemenu_Layout();
    enhancemenu_SelectTab(MATH_Max(CHAR_GetPartyIndex(PLAYER_pActivePlayer), 0));
}

void Scene_Process_POPUP_SC_ENHANCE(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        enhancemenu_Layout();
    }
    GAMEMENU_DrawBackground();
    GRPX_Start();
    enhancemenu_Draw();
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_ENHANCE(void)
{
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = s_pBack = NULL;
}

void Scene_Resume_POPUP_SC_ENHANCE(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* ---- keys: tabs above, pieces at the left, attributes at their right ------------------------- */

static void enhancemenu_MoveOnTabs(int nDX, int nDY)
{
    if (nDY > 0) {
        s_nFocus = FOCUS_PIECES;
        return;
    }
    for (int i = s_nTab + nDX; nDX != 0 && i >= 0 && i < TABS; i += nDX) {
        if (i == TAB_BAG || PARTY_GetMember(i) != NULL) {
            enhancemenu_SelectTab(i);
            return;
        }
    }
}

static void enhancemenu_MoveOnPieces(int nDX, int nDY)
{
    const int nNext = s_nItem + nDX + nDY * COLUMNS;

    if (nDX > 0 && (s_nItem % COLUMNS == COLUMNS - 1 || nNext >= s_nItems)) {
        s_nFocus = FOCUS_TRAITS;
    } else if (nDY < 0 && nNext < 0) {
        s_nFocus = FOCUS_TABS;
    } else if (nNext >= 0 && nNext < s_nItems && (nDX == 0 || nNext / COLUMNS == s_nItem / COLUMNS)) {
        enhancemenu_SelectItem(nNext);
    }
}

static void enhancemenu_MoveOnTraits(int nDX, int nDY)
{
    const int nNext = s_nTrait + nDX + nDY * TRAIT_COLUMNS;

    if (nDX < 0 && s_nTrait % TRAIT_COLUMNS == 0) {
        s_nFocus = FOCUS_PIECES;
    } else if (nDY < 0 && nNext < 0) {
        s_nFocus = FOCUS_TABS;
    } else if (nNext >= 0 && nNext < ARMORTRAIT_COUNT && (nDX == 0 || nNext / TRAIT_COLUMNS == s_nTrait / TRAIT_COLUMNS)) {
        s_nTrait = nNext;
    }
}

static void enhancemenu_Move(int nDX, int nDY)
{
    SOUNDSYSTEM_Play(1);
    if (s_nFocus == FOCUS_TABS) {
        enhancemenu_MoveOnTabs(nDX, nDY);
    } else if (s_nFocus == FOCUS_PIECES) {
        enhancemenu_MoveOnPieces(nDX, nDY);
    } else {
        enhancemenu_MoveOnTraits(nDX, nDY);
    }
}

static void enhancemenu_PressKey(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
        enhancemenu_Close(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
        enhancemenu_Move(0, -1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
        enhancemenu_Move(0, 1);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        enhancemenu_Move(-1, 0);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        enhancemenu_Move(1, 0);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK) && s_nFocus == FOCUS_TRAITS) {
        enhancemenu_ButtonEnhanceExe(NULL);
    } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) { /* so that nobody pays by mistake */
        SOUNDSYSTEM_Play(1);
        s_nFocus++;
    }
}

int64_t Scene_Event_POPUP_SC_ENHANCE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pScene, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        enhancemenu_PressKey();
        KEY_bPressed = 0;
    }
    return 1;
}
