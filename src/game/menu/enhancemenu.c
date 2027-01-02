/* enhancemenu.c - PORT: the scene ENHANCE of the armour sellers (item/armortrait.h), on the whole screen: whose armour
 * and the pieces at the left, the smith and below him the attributes in the middle, and what the chosen one costs at
 * the right. The window is not in the original, but its frames, slots, rings and buttons are, and so is the smith. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/player.h"
#include "game/event/forge.h"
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
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

/* Places on the screen, which is 640 high */
#define EDGE          4
#define GAP           4
#define TAB_Y         92 /* below the back button */
#define PIECES_X      84 /* the frames of the owners go a little into this panel, as in the original */
#define CELL          78 /* of a piece */
#define SLOT          74
#define COLUMNS_MAX   4
#define ROWS          6
#define PAGE_MAX      (COLUMNS_MAX * ROWS)
#define PIECES_MAX    (INVEN_BAG_COUNT * INVEN_SLOT_COUNT)
#define PANEL_W_MIN   330
#define PANEL_W_WIDE  380
#define PAD           20
#define BAND_H        38
#define ICON          64 /* of an attribute */
#define FRAME         8 /* of a panel, to its inner side */
#define FORGE_PANEL_H (FORGE_H + 2 * FRAME)
#define TEXT_H        100 /* in the panel */
#define COST_Y        (PAD + SLOT + 10 + BAND_H + 10 + TEXT_H + 58) /* the materials, from the top of the panel */
#define TRAIT_COLUMNS 4
#define TRAIT_ROWS    (ARMORTRAIT_COUNT / TRAIT_COLUMNS)
#define DONE_FRAMES   32 /* so long the finished piece is shown */

/* Sounds: a blow on a shield, and what the original plays when something is made */
#define SOUND_BLOW 56
#define SOUND_DONE 9

/* Pictures of IMGSYS_UI_003 and IMGSYS_UI_004 */
#define LOC_DISC     5
#define LOC_BAG      6
#define LOC_ARROW    0x24
#define LOC_ARROW_ON 0x25
#define LOC_SLOT_ON  0x26
#define LOC_SLOT     0x29
#define LOC_OWNER_ON 0x13
#define LOC_OWNER    0x17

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
#define COLOR_OFF   0x6c655b
#define COLOR_NONE  0xf08070

#define TAB_BAG  PARTY_MAX
#define TABS     (PARTY_MAX + 1)

enum { FOCUS_TABS, FOCUS_PIECES, FOCUS_TRAITS }; /* where the keys move */

static ControlObject *s_pScene, *s_pBack, *s_pEnhance, *s_apPage[2];
static ControlObject *s_apTab[TABS], *s_apPiece[PAGE_MAX], *s_apTrait[ARMORTRAIT_COUNT], *s_apStuff[ARMORTRAIT_STUFF];
static int64_t s_nScreenW, s_nScreenH;
static UIRECT s_Pieces, s_Forge, s_Traits, s_Panel;
static int s_nColumns, s_nRows;
static int s_nFont; /* of the texts in there, with more room a larger one */
static ITEM *s_apItem[PIECES_MAX]; /* of this owner */
static int s_nItems;
static int s_nTab, s_nPage, s_nItem, s_nTrait, s_nFocus;
static int s_nStuff; /* the material that the panel tells about, -1: it tells about the attribute */
static int s_nDone; /* frames since a piece was finished, -1 none */
static X_TEXTCTRL s_Text;

static int enhancemenu_GetPageSize(void)
{
    return s_nColumns * s_nRows;
}

static ITEM *enhancemenu_GetItem(void)
{
    return s_nItem < s_nItems ? s_apItem[s_nItem] : NULL;
}

static int enhancemenu_GetPages(void)
{
    return MATH_Max((s_nItems + enhancemenu_GetPageSize() - 1) / enhancemenu_GetPageSize(), 1);
}

/* What is only hidden still takes touches: the tabs of nobody lie under that of the bags */
static void enhancemenu_SetVisible(ControlObject *pControl, int bVisible)
{
    ControlObject_SetActive(pControl, bVisible);
    ControlObject_SetShow(pControl, bVisible);
}

static void enhancemenu_ShowControls(void)
{
    for (int i = 0; i < PAGE_MAX; i++) {
        enhancemenu_SetVisible(s_apPiece[i], i < enhancemenu_GetPageSize() && s_nPage * enhancemenu_GetPageSize() + i < s_nItems);
    }
    for (int i = 0; i < 2; i++) {
        enhancemenu_SetVisible(s_apPage[i], enhancemenu_GetPages() > 1);
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        enhancemenu_SetVisible(s_apTab[i], PARTY_GetMember(i) != NULL);
    }
}

static void enhancemenu_SelectItem(int nItem)
{
    int nTrait;

    s_nDone = -1;
    s_nStuff = -1;
    s_nItem = MATH_Max(MATH_Min(nItem, s_nItems - 1), 0);
    s_nPage = s_nItem / enhancemenu_GetPageSize();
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
    if (FORGE_IsWorking()) {
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_PIECES;
    enhancemenu_SelectTab((int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonPieceExe(ControlObject *pControl)
{
    if (FORGE_IsWorking()) {
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_PIECES;
    enhancemenu_SelectItem(s_nPage * enhancemenu_GetPageSize() + (int)ControlObject_GetID(pControl));
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonPageExe(ControlObject *pControl)
{
    const int nPages = enhancemenu_GetPages();

    if (FORGE_IsWorking()) {
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(1);
    enhancemenu_SelectItem((s_nPage + (ControlObject_GetID(pControl) != 0 ? 1 : nPages - 1)) % nPages * enhancemenu_GetPageSize());
    return CONTROL_HANDLED;
}

static int64_t enhancemenu_ButtonTraitExe(ControlObject *pControl)
{
    if (FORGE_IsWorking()) {
        return CONTROL_HANDLED;
    }
    SOUNDSYSTEM_Play(1);
    s_nFocus = FOCUS_TRAITS;
    s_nDone = -1;
    s_nStuff = -1;
    s_nTrait = (int)ControlObject_GetID(pControl);
    return CONTROL_HANDLED;
}

/* What it is for and where it is; once more: the attribute again */
static int64_t enhancemenu_ButtonStuffExe(ControlObject *pControl)
{
    const int nStuff = (int)ControlObject_GetID(pControl);

    SOUNDSYSTEM_Play(1);
    s_nStuff = nStuff == s_nStuff ? -1 : nStuff;
    return CONTROL_HANDLED;
}

/* Of the chosen attribute, 0: there is no next level. The touch areas are where DrawCost puts the materials */
static int enhancemenu_GetCost(ARMORTRAITCOST *pCost)
{
    const ITEM *pItem = enhancemenu_GetItem();

    return pItem != NULL && ARMORTRAIT_GetCost(pItem, s_nTrait, pCost);
}

static void enhancemenu_PlaceStuff(void)
{
    const int x = (int)s_Panel.nX + PAD, w = (int)s_Panel.nW - 2 * PAD;
    ARMORTRAITCOST Cost;
    const int nStuff = enhancemenu_GetCost(&Cost) ? Cost.nStuff : 0;

    for (int i = 0; i < ARMORTRAIT_STUFF; i++) {
        enhancemenu_SetVisible(s_apStuff[i], i < nStuff);
        if (i < nStuff) {
            ControlObject_SetRect(s_apStuff[i], x + w * i / nStuff, s_Panel.nY + COST_Y, w / nStuff, SLOT + 28);
        }
    }
    if (s_nStuff >= nStuff) {
        s_nStuff = -1;
    }
}

static int enhancemenu_CanEnhance(void)
{
    ARMORTRAITCOST Cost;

    return !FORGE_IsWorking() && enhancemenu_GetCost(&Cost) && ARMORTRAIT_CanPay(&Cost);
}

/* The smith gets to work; with his last blow it is paid and done */
static int64_t enhancemenu_ButtonEnhanceExe(ControlObject *pControl)
{
    (void)pControl;
    if (enhancemenu_CanEnhance()) {
        s_nDone = -1;
        FORGE_Work();
    } else if (!FORGE_IsWorking()) {
        SOUNDSYSTEM_Play(0);
    }
    return CONTROL_HANDLED;
}

static void enhancemenu_ProcessForge(void)
{
    const int nEvent = FORGE_Process();

    if (s_nDone >= 0 && ++s_nDone >= DONE_FRAMES) {
        s_nDone = -1;
    }
    if (nEvent == FORGE_NOTHING) {
        return;
    }
    SOUNDSYSTEM_Play(SOUND_BLOW);
    if (nEvent == FORGE_LAST_BLOW && enhancemenu_GetItem() != NULL && ARMORTRAIT_Enhance(enhancemenu_GetItem(), s_nTrait)) {
        SOUNDSYSTEM_Play(SOUND_DONE);
        s_nDone = 0;
    }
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

/* A frame as around the bags, dark inside */
static void enhancemenu_DrawFrame(const UIRECT *pRect, int bDark)
{
    const int x = (int)pRect->nX, y = (int)pRect->nY, w = (int)pRect->nW, h = (int)pRect->nH;

    if (bDark) {
        enhancemenu_Fill(x + FRAME, y + FRAME, w - 2 * FRAME, h - 2 * FRAME, 0, 60);
    }
    UI_DrawBorderFrame(x, y, w, h);
}

static void enhancemenu_DrawCorners(const UIRECT *pRect)
{
    const int x = (int)pRect->nX, y = (int)pRect->nY;

    GAMEMENU_DrawCorners(x - 2, y - 2, x + (int)pRect->nW - 39, y + (int)pRect->nH - 39);
}

/* The brown band of the original with a text at each end, or one in the middle */
static void enhancemenu_DrawBand(int x, int y, int w, const char *szLeft, const char *szRight, unsigned nColor)
{
    UI_FillRoundRect2(x, y, w, BAND_H, 70);
    if (szRight == NULL) {
        enhancemenu_DrawText(szLeft, x + w / 2, y + BAND_H / 2, GRPX_ALIGN_CENTER, s_nFont, nColor);
    } else {
        enhancemenu_DrawText(szLeft, x + 14, y + BAND_H / 2, GRPX_ALIGN_LEFT, s_nFont, COLOR_TEXT);
        enhancemenu_DrawText(szRight, x + w - 14, y + BAND_H / 2, GRPX_ALIGN_RIGHT, s_nFont, nColor);
    }
}

/* An empty slot of the bags, and the piece in it with its level */
static void enhancemenu_DrawSlot(const ITEM *pItem, int x, int y, int bOn)
{
    int nLevel;

    MENU_DrawLoc(IMGSYS_UI_003, LOC_SLOT, x, y, GRPX_ALIGN_LEFT, 1);
    if (pItem != NULL) {
        ITEM_DrawPorting(pItem, x, y, 0, 0);
        if (ARMORTRAIT_FromItem(pItem, &nLevel) >= 0) {
            PILL_DrawBadge(nLevel, x + SLOT - 14, y + SLOT - 14);
        }
    }
    if (bOn) {
        GAMEMENU_DrawPicture(IMGSYS_UI_003, LOC_SLOT_ON, x + SLOT / 2, y + SLOT / 2, 100, 2, 0);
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
    const int nTab = (int)ControlObject_GetID(pControl), bOn = nTab == s_nTab;
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY;

    MENU_DrawLoc(IMGSYS_UI_004, bOn ? LOC_OWNER_ON : LOC_OWNER, x, y, GRPX_ALIGN_LEFT, 1);
    if (nTab == TAB_BAG) {
        GAMEMENU_DrawAlpha(IMGSYS_UI_003, LOC_BAG, x + 9 + 20, y + 9 + 25, GRPX_ALIGN_LEFT, 1, bOn ? 0 : 50);
    } else {
        UIPortrait_DrawPortPartyButton(PARTY_GetMember(nTab), x + 9, y + 9, bOn ? 0 : 60);
    }
    if (bOn && s_nFocus == FOCUS_TABS) {
        enhancemenu_Fill(x + 30, y + 104, 44, 3, COLOR_TEXT, 100);
    }
}

static void enhancemenu_DrawPiece(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nItem = s_nPage * enhancemenu_GetPageSize() + (int)ControlObject_GetID(pControl);

    if (nItem < s_nItems) {
        enhancemenu_DrawSlot(s_apItem[nItem], (int)rect.nX, (int)rect.nY, nItem == s_nItem || MENU_IsPressed(pControl));
    }
}

static void enhancemenu_DrawPage(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    GAMEMENU_DrawPicture(IMGSYS_UI_003, MENU_IsPressed(pControl) ? LOC_ARROW_ON : LOC_ARROW, (int)(rect.nX + rect.nW / 2),
                         (int)(rect.nY + rect.nH / 2), 90, 1, ControlObject_GetID(pControl) != 0);
}

static void enhancemenu_DrawPieces(void)
{
    const int x = (int)s_Pieces.nX + PAD, y = (int)s_Pieces.nY + PAD, w = (int)s_Pieces.nW - 2 * PAD;
    char szText[32];

    enhancemenu_DrawFrame(&s_Pieces, 1);
    enhancemenu_DrawBand(x, y, w, s_nTab == TAB_BAG ? "Bags" : CHAR_GetName(PARTY_GetMember(s_nTab)), NULL, COLOR_GOLD);
    for (int i = 0; i < enhancemenu_GetPageSize(); i++) {
        if (s_nPage * enhancemenu_GetPageSize() + i < s_nItems) {
            ControlButton_Draw(s_apPiece[i]);
        } else {
            enhancemenu_DrawSlot(NULL, x + i % s_nColumns * CELL + 2, y + BAND_H + 12 + i / s_nColumns * CELL, 0);
        }
    }
    if (enhancemenu_GetPages() > 1) {
        ControlButton_Draw(s_apPage[0]);
        ControlButton_Draw(s_apPage[1]);
        snprintf(szText, sizeof szText, "%d / %d", s_nPage + 1, enhancemenu_GetPages());
        enhancemenu_DrawText(szText, x + w / 2, (int)(s_Pieces.nY + s_Pieces.nH) - 42, GRPX_ALIGN_CENTER, 0, COLOR_DIM);
    }
}

/* Round and in the ring of a skill; the badge has the level that the piece already has */
static void enhancemenu_DrawTrait(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nTrait = (int)ControlObject_GetID(pControl), nMidX = (int)(rect.nX + rect.nW / 2);
    const int nMidY = (int)(rect.nY + rect.nH / 2) - 14, bOn = nTrait == s_nTrait || MENU_IsPressed(pControl);
    int nLevel;

    GAMEMENU_DrawPicture(IMGSYS_UI_003, LOC_DISC, nMidX, nMidY, 92, 1, 0);
    TRIALICON_Draw(TRIALICON_TRAITS + nTrait, nMidX, nMidY - ICON / 2, GRPX_ALIGN_CENTER, 0);
    PILL_DrawRing(nMidX, nMidY, 112, bOn);
    if (ARMORTRAIT_FromItem(enhancemenu_GetItem(), &nLevel) == nTrait) {
        PILL_DrawBadge(nLevel, nMidX + 32, nMidY + 30);
    }
    enhancemenu_DrawText(ARMORTRAIT_GetInfo(nTrait)->szName, nMidX, nMidY + 60, GRPX_ALIGN_CENTER, 0, bOn ? COLOR_TEXT : COLOR_GOLD);
}

/* The smith, and over the anvil what he has just finished */
static void enhancemenu_DrawForge(void)
{
    const int x = (int)s_Forge.nX, y = (int)s_Forge.nY, w = (int)s_Forge.nW, h = (int)s_Forge.nH;
    const ITEM *pItem = enhancemenu_GetItem();
    char szText[48];
    int nX, nY, nLevel, nTrait;

    enhancemenu_Fill(x + FRAME, y + FRAME, w - 2 * FRAME, h - 2 * FRAME, 0x0c090a, 100);
    FORGE_Draw(x + FRAME, y + FRAME, w - 2 * FRAME, h - 2 * FRAME, &nX, &nY);
    nTrait = ARMORTRAIT_FromItem(pItem, &nLevel);
    if (s_nDone >= 0 && nTrait >= 0) {
        const int nRise = MATH_Min(s_nDone * 9, 72), nFade = MATH_Max(s_nDone - DONE_FRAMES + 8, 0) * 12;
        const int nMidY = nY - 20 - nRise;

        if (s_nDone < 6) {
            enhancemenu_Fill(x + FRAME, y + FRAME, w - 2 * FRAME, h - 2 * FRAME, 0xffe0a0, 30 - 5 * s_nDone);
        }
        GAMEMENU_DrawAlpha(IMGSYS_UI_003, LOC_SLOT, nX - SLOT / 2, nMidY - SLOT / 2, GRPX_ALIGN_LEFT, 1, nFade);
        ITEM_DrawPorting(pItem, nX - SLOT / 2, nMidY - SLOT / 2, nFade, 0);
        GAMEMENU_DrawAlpha(IMGSYS_UI_003, LOC_SLOT_ON, nX - 39, nMidY - 39, GRPX_ALIGN_LEFT, 2, nFade);
        if (s_nDone > 5 && nFade < 50) {
            snprintf(szText, sizeof szText, "%s %d", ARMORTRAIT_GetInfo(nTrait)->szName, nLevel);
            if (nX + 50 + GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1) < x + w - FRAME) {
                enhancemenu_DrawText(szText, nX + 50, nMidY, GRPX_ALIGN_LEFT, 1, COLOR_TEXT);
            } else { /* a narrow screen: above the piece */
                enhancemenu_DrawText(szText, x + w / 2, nMidY - 56, GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
            }
        }
    }
    enhancemenu_DrawFrame(&s_Forge, 0);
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

        MENU_DrawLoc(IMGSYS_UI_003, LOC_SLOT, nMidX - SLOT / 2, y, GRPX_ALIGN_LEFT, 1);
        ITEM_DrawByIDPorting(nItemID, nMidX, y + 35, 0, 0, 0);
        if (i == s_nStuff) {
            GAMEMENU_DrawPicture(IMGSYS_UI_003, LOC_SLOT_ON, nMidX, y + SLOT / 2, 100, 2, 0);
        }
        snprintf(szText, sizeof szText, "%d / %d", nHave, nNeed);
        enhancemenu_DrawText(szText, nMidX, y + SLOT + 16, GRPX_ALIGN_CENTER, s_nFont, nHave < nNeed ? COLOR_NONE : COLOR_TEXT);
    }
    enhancemenu_DrawPrice(pCost->nGold, x + w / 2, y + SLOT + 46);
}

/* Where the material of its own is that this piece takes */
static void enhancemenu_DrawPlaces(const ITEM *pItem, int nMidX, int y)
{
    const int nPiece = ARMORTRAIT_GetPiece(pItem);
    char szText[48];

    if (nPiece >= 0) {
        snprintf(szText, sizeof szText, "%s: dropped in", ARMORTRAIT_GetText(ARMORTRAIT_COUNT + ARMORTRAIT_PIECE + nPiece));
        enhancemenu_DrawText(szText, nMidX, y, GRPX_ALIGN_CENTER, 0, COLOR_DIM);
        enhancemenu_DrawText(ARMORTRAIT_GetPlaces(nPiece), nMidX, y + 22, GRPX_ALIGN_CENTER, 0, COLOR_GOLD);
    }
}

static void enhancemenu_DrawPanel(void)
{
    const int x = (int)s_Panel.nX + PAD, w = (int)s_Panel.nW - 2 * PAD, nTextX = x + SLOT + 12;
    const ITEM *pItem = enhancemenu_GetItem();
    const ARMORTRAIT *pTrait = ARMORTRAIT_GetInfo(s_nTrait);
    ARMORTRAITCOST Cost;
    char szText[256], szValue[16], szAll[32] = "";
    const char *szName = pTrait->szName, *szAbout = pTrait->szText;
    int y = (int)s_Panel.nY + PAD, nLevel, nHas;

    enhancemenu_DrawFrame(&s_Panel, 1);
    enhancemenu_DrawCorners(&s_Panel);
    if (pItem == NULL) {
        enhancemenu_DrawText("No armor here", x + w / 2, y + 40, GRPX_ALIGN_CENTER, 1, COLOR_DIM);
        return;
    }
    enhancemenu_DrawSlot(pItem, x, y, 0);
    ITEM_GetName(pItem, szText);
    while (strlen(szText) > 3 && GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), s_nFont) > w - SLOT - 12) {
        szText[strlen(szText) - 1] = '\0';
    }
    enhancemenu_DrawText(szText, nTextX, y + 24, GRPX_ALIGN_LEFT, s_nFont, COLOR_GOLD);
    snprintf(szText, sizeof szText, "Level %d", ITEM_GetAbilityLevel(pItem));
    enhancemenu_DrawText(szText, nTextX, y + 52, GRPX_ALIGN_LEFT, 0, COLOR_DIM);
    y += SLOT + 10;
    if (s_nTab != TAB_BAG) {
        snprintf(szAll, sizeof szAll, "All: %s",
                 enhancemenu_Percent(ARMORTRAIT_GetValue(PARTY_GetMember(s_nTab), s_nTrait), szValue, sizeof szValue));
    }
    if (s_nStuff >= 0 && enhancemenu_GetCost(&Cost) && s_nStuff < Cost.nStuff) {
        const int nItemID = Cost.aStuff[s_nStuff].nItemID, nDesc = ITEMSYSTEM_FindDescID(nItemID);

        szName = MEMORYTEXT_GetText(ITEMDATABASE_GET(nItemID)->nNameText);
        szAbout = nDesc >= 0 ? MEMORYTEXT_GetText(ITEMDESCBASE_GET(nDesc)->nDescText) : "";
        enhancemenu_DrawBand(x, y, w, szName, NULL, COLOR_GOLD);
    } else {
        enhancemenu_DrawBand(x, y, w, szName, szAll, COLOR_GOLD);
    }
    y += BAND_H + 10;
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    X_TEXTCTRL_InitTextControl(&s_Text);
    X_TEXTCTRL_SetTextControl(&s_Text, szAbout, w - 4, 0, szAbout == pTrait->szText ? s_nFont : 0, 0xffffffff);
    X_TEXTCTRL_DrawTextControl(&s_Text, x + 2, y);
    y += TEXT_H;
    if (szAbout == pTrait->szText) { /* what is said about a material needs the room */
        enhancemenu_DrawValues(pItem, x, y + 14, w);
    }
    y += 58;
    nHas = ARMORTRAIT_FromItem(pItem, &nLevel);
    if (!ARMORTRAIT_GetCost(pItem, s_nTrait, &Cost)) {
        const int bDone = nLevel >= ARMORTRAIT_LEVELS;

        snprintf(szText, sizeof szText, bDone ? "This is the highest level" : "More needs armor of level %d", nLevel * ARMORTRAIT_TIER_STEP);
        enhancemenu_DrawText(szText, x + w / 2, y + 40, GRPX_ALIGN_CENTER, s_nFont, bDone ? COLOR_BONUS : COLOR_NONE);
        return;
    }
    enhancemenu_DrawCost(&Cost, x, y, w);
    enhancemenu_DrawPlaces(pItem, x + w / 2, y + SLOT + 78);
    if (nHas >= 0 && nHas != s_nTrait) {
        snprintf(szText, sizeof szText, "Replaces %s %d", ARMORTRAIT_GetInfo(nHas)->szName, nLevel);
        enhancemenu_DrawText(szText, x + w / 2, y + SLOT + 124, GRPX_ALIGN_CENTER, 0, COLOR_NONE);
    }
}

static void enhancemenu_DrawEnhance(ControlObject *pControl)
{
    PILL_Draw(pControl, "Enhance", enhancemenu_CanEnhance(), 1);
}

static void enhancemenu_Draw(void)
{
    enhancemenu_Fill(0, 0, (int)s_nScreenW, (int)s_nScreenH, 0x08060a, 55);
    ControlButton_Draw(s_pBack);
    for (int i = 0; i < TABS; i++) { /* the chosen one lies over the panel */
        if (i != s_nTab && (i == TAB_BAG || PARTY_GetMember(i) != NULL)) {
            ControlButton_Draw(s_apTab[i]);
        }
    }
    enhancemenu_DrawPieces();
    ControlButton_Draw(s_apTab[s_nTab]);
    enhancemenu_DrawForge();
    enhancemenu_DrawFrame(&s_Traits, 1);
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        ControlButton_Draw(s_apTrait[i]);
    }
    enhancemenu_DrawPanel();
    ControlButton_Draw(s_pEnhance);
}

/* ---- the scene ------------------------------------------------------------------------------ */

/* Again when the screen has another size */
static void enhancemenu_Layout(void)
{
    const int nForgeMax = FORGE_W + 2 * FRAME;
    int nPlace = 0, nMidX, nMidW, nTraitH;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    s_nColumns = s_nScreenW >= 1300 ? COLUMNS_MAX : s_nScreenW >= 1120 ? 3 : 2;
    s_nRows = ROWS;
    s_Pieces = (UIRECT){PIECES_X, EDGE, s_nColumns * CELL + 2 * PAD, s_nScreenH - 2 * EDGE};
    nMidX = (int)(s_Pieces.nX + s_Pieces.nW) + GAP;
    s_Panel.nW = MATH_Max((int)s_nScreenW * 30 / 100, PANEL_W_MIN);
    nMidW = (int)s_nScreenW - EDGE - (int)s_Panel.nW - GAP - nMidX;
    if (nMidW > nForgeMax) { /* the rest is for the panel */
        s_Panel.nW += nMidW - nForgeMax;
        nMidW = nForgeMax;
    }
    s_Panel.nX = s_nScreenW - EDGE - s_Panel.nW;
    s_Panel.nY = EDGE;
    s_Panel.nH = s_nScreenH - 2 * EDGE;
    s_Forge = (UIRECT){nMidX, EDGE, nMidW, FORGE_PANEL_H};
    s_Traits = (UIRECT){nMidX, EDGE + FORGE_PANEL_H + GAP, nMidW, s_nScreenH - 2 * EDGE - FORGE_PANEL_H - GAP};
    s_nFont = s_Panel.nW >= PANEL_W_WIDE;
    ControlObject_SetRect(s_pScene, 0, 0, s_nScreenW, s_nScreenH);
    for (int i = 0; i < TABS; i++) {
        ControlObject_SetRect(s_apTab[i], 0, TAB_Y + nPlace * GAMEMENU_PARTY_BUTTON_H, GAMEMENU_PARTY_BUTTON_W, GAMEMENU_PARTY_BUTTON_H);
        nPlace += i == TAB_BAG || PARTY_GetMember(i) != NULL;
    }
    for (int i = 0; i < PAGE_MAX; i++) {
        ControlObject_SetRect(s_apPiece[i], s_Pieces.nX + PAD + 2 + i % s_nColumns * CELL,
                              s_Pieces.nY + PAD + BAND_H + 12 + i / s_nColumns * CELL, SLOT, SLOT);
    }
    for (int i = 0; i < 2; i++) {
        ControlObject_SetRect(s_apPage[i], s_Pieces.nX + PAD + i * (s_Pieces.nW - 2 * PAD - 64), s_Pieces.nY + s_Pieces.nH - 70, 64, 58);
    }
    nTraitH = ((int)s_Traits.nH - 2 * FRAME) / TRAIT_ROWS;
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        const int nW = (nMidW - 2 * FRAME) / TRAIT_COLUMNS;

        ControlObject_SetRect(s_apTrait[i], nMidX + FRAME + i % TRAIT_COLUMNS * nW, s_Traits.nY + FRAME + i / TRAIT_COLUMNS * nTraitH, nW,
                              nTraitH);
    }
    ControlObject_SetRect(s_pEnhance, s_Panel.nX + PAD, s_Panel.nY + s_Panel.nH - PAD - PILL_H, s_Panel.nW - 2 * PAD, PILL_H);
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
    IMGSYS_UnitLoad(PILL_IMAGE);
    s_pScene = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = enhancemenu_CreateButton(enhancemenu_Close, enhancemenu_DrawBack, 0);
    ControlObject_SetRect(s_pBack, 0, 2, 74, 81);
    for (int i = 0; i < TABS; i++) {
        s_apTab[i] = enhancemenu_CreateButton(enhancemenu_ButtonTabExe, enhancemenu_DrawTab, i);
    }
    for (int i = 0; i < PAGE_MAX; i++) {
        s_apPiece[i] = enhancemenu_CreateButton(enhancemenu_ButtonPieceExe, enhancemenu_DrawPiece, i);
    }
    for (int i = 0; i < 2; i++) {
        s_apPage[i] = enhancemenu_CreateButton(enhancemenu_ButtonPageExe, enhancemenu_DrawPage, i);
    }
    for (int i = 0; i < ARMORTRAIT_COUNT; i++) {
        s_apTrait[i] = enhancemenu_CreateButton(enhancemenu_ButtonTraitExe, enhancemenu_DrawTrait, i);
    }
    for (int i = 0; i < ARMORTRAIT_STUFF; i++) { /* DrawCost draws them */
        s_apStuff[i] = enhancemenu_CreateButton(enhancemenu_ButtonStuffExe, NULL, i);
    }
    s_pEnhance = enhancemenu_CreateButton(enhancemenu_ButtonEnhanceExe, enhancemenu_DrawEnhance, 0);
    X_TEXTCTRL_InitTextControl(&s_Text);
    s_nTrait = 0;
    s_nFocus = FOCUS_PIECES;
    FORGE_Reset();
    enhancemenu_Layout();
    enhancemenu_SelectTab(MATH_Max(CHAR_GetPartyIndex(PLAYER_pActivePlayer), 0));
}

void Scene_Process_POPUP_SC_ENHANCE(void)
{
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        enhancemenu_Layout();
        enhancemenu_SelectItem(s_nItem);
    }
    enhancemenu_ProcessForge();
    enhancemenu_PlaceStuff();
    GAMEMENU_DrawBackground();
    GRPX_Start();
    enhancemenu_Draw();
    GRPX_End();
}

void Scene_Terminate_POPUP_SC_ENHANCE(void)
{
    X_TEXTCTRL_DestroyTextControl(&s_Text);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLE_SETTINGS_01);
    IMGSYS_UnitUnload(PILL_IMAGE);
    TouchHandle_DeleteControl(s_pScene);
    s_pScene = s_pBack = NULL;
}

void Scene_Resume_POPUP_SC_ENHANCE(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* ---- keys: the owners at the left, then the pieces, then the attributes ---- */

static void enhancemenu_MoveOnTabs(int nDX, int nDY)
{
    if (nDX > 0) {
        s_nFocus = FOCUS_PIECES;
        return;
    }
    for (int i = s_nTab + nDY; nDY != 0 && i >= 0 && i < TABS; i += nDY) {
        if (i == TAB_BAG || PARTY_GetMember(i) != NULL) {
            enhancemenu_SelectTab(i);
            return;
        }
    }
}

static void enhancemenu_MoveOnPieces(int nDX, int nDY)
{
    const int nNext = s_nItem + nDX + nDY * s_nColumns;

    if (nDX > 0 && (s_nItem % s_nColumns == s_nColumns - 1 || nNext >= s_nItems)) {
        s_nFocus = FOCUS_TRAITS;
    } else if (nDX < 0 && s_nItem % s_nColumns == 0) {
        s_nFocus = FOCUS_TABS;
    } else if (nNext >= 0 && nNext < s_nItems) {
        enhancemenu_SelectItem(nNext);
    }
}

static void enhancemenu_MoveOnTraits(int nDX, int nDY)
{
    const int nNext = s_nTrait + nDX + nDY * TRAIT_COLUMNS;

    if (nDX < 0 && s_nTrait % TRAIT_COLUMNS == 0) {
        s_nFocus = FOCUS_PIECES;
    } else if (nNext >= 0 && nNext < ARMORTRAIT_COUNT && (nDX == 0 || nNext / TRAIT_COLUMNS == s_nTrait / TRAIT_COLUMNS)) {
        s_nDone = -1;
        s_nStuff = -1;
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
    } else if (FORGE_IsWorking()) {
        return;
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
