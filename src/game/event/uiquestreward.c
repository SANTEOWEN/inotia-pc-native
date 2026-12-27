/* uiquestreward.c - PORT: UIQuestReward (questreward.h): what a quest gives, as a list in
 * the window of the NPC and in the quest menu. A touch on an item opens the box that
 * describes it, with the comparison to what the hero wears. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/data/tables.h"
#include "game/event/extraquest.h"
#include "game/event/quest.h"
#include "game/event/questreward.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/shop/money.h"
#include "game/sys/cal.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/ui.h"
#include "game/ui/uidesc.h"

#define HEADER_HEIGHT 32
#define NOTE_HEIGHT   22
#define ROW_HEIGHT    46
#define ROW_STEP      50
#define ICON_PERCENT  75 /* of 64 */
#define ICON_X        4
#define TEXT_X        58
#define NAME_Y        5  /* above the line with the level */
#define KIND_Y        27
#define COIN_PERCENT  70
#define DESC_HEIGHT   0x1af

#define IMAGE_COINS 0xf
#define SYMBOL_LEVEL 0x10

#define NO_ITEM (-1)
#define NOTE_VALUES "The exact values are rolled when you get it."
#define NOTE_Y 376 /* in the box, where other menus have buttons */

typedef struct UIQUESTREWARD {
    ControlObject *pGroup;
    ControlObject *pDesc;
    ControlObject *apButton[QUESTREWARD_MAX];
    const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX]; /* without the money */
    int            nCount;
    int            nQuestID;  /* -1 none */
    int            nMoney;
    int            nFocus;    /* chosen with the keys, or NO_ITEM */
    int            bOKDown;   /* the press of OK was for the list */
    ITEM          *pItem;     /* in the box; belongs to it */
} UIQUESTREWARD;

static UIQUESTREWARD s_UI;

/* ---- the box ------------------------------------------------------------------------ */

int UIQuestReward_IsDescOn(void)
{
    return s_UI.pDesc != NULL && s_UI.pItem != NULL && UIDesc_IsOn();
}

static void uiquestreward_FreeItem(void)
{
    if (s_UI.pItem != NULL)
        ITEMPOOL_Free(s_UI.pItem);
    s_UI.pItem = NULL;
}

void UIQuestReward_CloseDesc(void)
{
    if (s_UI.pDesc != NULL)
        UIDesc_SetOff();
    uiquestreward_FreeItem();
}

/* A piece like the one the quest will give. Chance decides about the values of that one within
 * a range (NOTE_VALUES says so); here they are the same each time the box opens, and what comes
 * after in the game does not depend on whether somebody has looked. */
static ITEM *uiquestreward_MakeItem(int nItemID)
{
    const int64_t nSeed = MATH_GetRandomSeed();
    ITEM *pItem;

    MATH_SetRandom(nItemID);
    pItem = ITEMSYSTEM_CreateItem(nItemID);
    MATH_SetRandom(nSeed);
    if (pItem != NULL && (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_WEAPON))
        pItem->nMagicRate = (uint8_t)((ITEM_GetClass(pItem)->nMagicRateMin + ITEM_GetClass(pItem)->nMagicRateMax) / 2);
    return pItem;
}

static void uiquestreward_OpenDesc(int nIndex)
{
    if (s_UI.pDesc == NULL || nIndex < 0 || nIndex >= s_UI.nCount)
        return;
    uiquestreward_FreeItem();
    s_UI.pItem = uiquestreward_MakeItem(s_UI.apRow[nIndex]->nItemID);
    if (s_UI.pItem == NULL)
        return;
    SOUNDSYSTEM_Play(2);
    UIDesc_MakeItem(s_UI.pItem, PLAYER_pMainPlayer);
}

void UIQuestReward_CreateDesc(ControlObject *pBase)
{
    s_UI.pDesc = UIGameMenu_CreateSubControl(pBase);
    ControlObject_SetAnchor(s_UI.pDesc, CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    UIDesc_CreateControl(s_UI.pDesc, UIDESC_ITEM);
    UIDesc_SetOff();
}

void UIQuestReward_SetDescPoint(int64_t x, int64_t y)
{
    ControlObject_SetRect(s_UI.pDesc, x, y, UIQUESTREWARD_DESC_WIDTH, DESC_HEIGHT);
}

/* ---- the list ----------------------------------------------------------------------- */

static int64_t uiquestreward_ButtonExe(ControlObject *pButton)
{
    s_UI.nFocus = NO_ITEM;
    uiquestreward_OpenDesc((int)UI_GetChildIndex(pButton, s_UI.pGroup));
    return CONTROL_HANDLED;
}

static void uiquestreward_DrawText(const char *szText, int x, int y, int nFont, unsigned nColor)
{
    GRPX_SetFontColor(nColor);
    GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_LEFT, nFont);
}

/* "Lv 30  Gloves", or nothing for what is not worn */
static void uiquestreward_DrawKind(int nItemID, int x, int y)
{
    const ITEMCLASSBASE_Record *pClass = ITEMDATA_GetClass(ITEMDATABASE_GET(nItemID));
    char szText[128];

    snprintf(szText, sizeof szText, "%s %d  %s", MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_LEVEL)->nText),
             ITEMSYSTEM_GetEquipLevel(nItemID), MEMORYTEXT_GetText(pClass->nNameText));
    uiquestreward_DrawText(szText, x, y, 0, 0xffa4aeb4);
}

static void uiquestreward_DrawButton(ControlObject *pButton)
{
    const int nIndex = (int)UI_GetChildIndex(pButton, s_UI.pGroup);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, h = (int)rect.nH;
    const intptr_t nScale = GRPX_Scale;
    const int bOn = nIndex == s_UI.nFocus || MENU_IsPressed(pButton);
    int nItemID, bEquip, nTextY;
    char szName[256];

    if (nIndex < 0 || nIndex >= s_UI.nCount)
        return;
    nItemID = s_UI.apRow[nIndex]->nItemID;
    bEquip = (ITEMDATA_GetClass(ITEMDATABASE_GET(nItemID))->nFlags & ITEMCLASS_EQUIP) != 0;
    if (bOn)
        UI_FillRoundRect2(x, y, w, h, 0x32);
    else
        UI_FillRoundRect(x, y, w, h, 0x32);
    GRPX_Scale = ICON_PERCENT;
    ITEM_DrawByIDPorting(nItemID, x + ICON_X + 32, y + (h - 64 * ICON_PERCENT / 100) / 2 + 30, 0, 0, 0);
    GRPX_Scale = nScale;
    if (s_UI.apRow[nIndex]->nCount > 1)
        snprintf(szName, sizeof szName, "%s x%d", ITEMSYSTEM_GetSimpleName(nItemID), s_UI.apRow[nIndex]->nCount);
    else
        snprintf(szName, sizeof szName, "%s", ITEMSYSTEM_GetSimpleName(nItemID));
    nTextY = y + (bEquip ? NAME_Y : (h - (int)GRPX_GetFontHeight(1)) / 2);
    UI_DrawStringInWidthWithFont(szName, x + TEXT_X, nTextY, w - TEXT_X - 6, 1, 0, 0,
                                 UIDesc_GetColorAsItemGradeByID(nItemID));
    if (bEquip)
        uiquestreward_DrawKind(nItemID, x + TEXT_X, y + KIND_Y);
}

/* The coins there are, from the right. Returns where they begin */
static int uiquestreward_DrawMoney(int nRight, int y)
{
    static const uint8_t aLoc[3] = {0x2f, 0x33, 0x3e}; /* as MONEY_DrawWithUnit */
    const int anCoin[3] = {(int)MONEY_GetGold(s_UI.nMoney), (int)MONEY_GetSilver(s_UI.nMoney),
                           (int)MONEY_GetCooper(s_UI.nMoney)};
    const intptr_t nScale = GRPX_Scale;

    for (int i = 2; i >= 0; i--) {
        const GRPX_PART *pCoin = IMGSYS_GetLoc(IMAGE_COINS, aLoc[i]);
        char szText[16];

        if (anCoin[i] == 0)
            continue;
        snprintf(szText, sizeof szText, "%d", anCoin[i]);
        nRight -= GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1);
        uiquestreward_DrawText(szText, nRight, y, 1, 0xffffffff);
        nRight -= pCoin->nWidth * COIN_PERCENT / 100 + 3;
        GRPX_Scale = COIN_PERCENT;
        GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_COINS), nRight,
                      y + ((int)GRPX_GetFontHeight(1) - pCoin->nHeight * COIN_PERCENT / 100) / 2, pCoin, GRPX_ALIGN_LEFT,
                      1, 0);
        GRPX_Scale = nScale;
        nRight -= 10;
    }
    return nRight;
}

static void uiquestreward_DrawHeader(const UIRECT *pRect)
{
    const int nExp = QUESTINFOBASE_GET(s_UI.nQuestID)->nRewardExp;
    const int y = (int)pRect->nY + 4;
    const int nFairy = EXTRAQUEST_GetFairy(s_UI.nQuestID);
    int nRight = uiquestreward_DrawMoney((int)(pRect->nX + pRect->nW) - 6, y);
    char szHead[48];

    if (nFairy == FAIRY_NONE)
        snprintf(szHead, sizeof szHead, "Reward");
    else
        snprintf(szHead, sizeof szHead, "Reward: %s", FAIRY_GetInfo(nFairy)->szName);
    uiquestreward_DrawText(szHead, (int)pRect->nX + 6, y, 1, 0xff9ecbe2);
    if (nExp != 0) {
        char szText[64];

        snprintf(szText, sizeof szText, "%d XP", nExp);
        uiquestreward_DrawText(szText, nRight - GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1), y, 1,
                               0xffffffff);
    }
}

void UIQuestReward_Draw(void)
{
    UIRECT rect;

    if (s_UI.pGroup == NULL || s_UI.nQuestID < 0)
        return;
    rect = ControlObject_GetAbsoluteRect(s_UI.pGroup);
    if (rect.nH <= 0)
        return;
    GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY, (int)rect.nW, 1, 0x7d, 0x6a, 0x46, 100);
    uiquestreward_DrawHeader(&rect);
    if (QUESTREWARD_IsChoice(s_UI.nQuestID))
        uiquestreward_DrawText("You get one of these, 50/50", (int)rect.nX + 6, (int)rect.nY + HEADER_HEIGHT, 0,
                               0xffa4aeb4);
    for (int i = 0; i < s_UI.nCount; i++)
        ControlButton_Draw(s_UI.apButton[i]);
}

void UIQuestReward_DrawDesc(void)
{
    UIRECT rect;

    if (!UIQuestReward_IsDescOn()) {
        uiquestreward_FreeItem(); /* its own button closed it */
        return;
    }
    rect = ControlObject_GetAbsoluteRect(s_UI.pDesc);
    GRPX_FillRectRGBAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0, 0, 0, 50);
    GRPX_FillRectRGBAlpha((int)rect.nX + 6, (int)rect.nY + 6, (int)rect.nW - 12, (int)rect.nH - 12, 0, 0, 0, 90);
    UIDesc_Draw();
    if (ITEM_GetClass(s_UI.pItem)->nFlags & ITEMCLASS_EQUIP) {
        GRPX_SetFontColor(0xffa4aeb4);
        GRPX_DrawStringWithFont(NOTE_VALUES, (int)(rect.nX + rect.nW / 2), (int)rect.nY + NOTE_Y, GRPX_ALIGN_CENTER, 0);
    }
}

/* ---- set up ------------------------------------------------------------------------- */

void UIQuestReward_Create(ControlObject *pParent)
{
    memset(&s_UI, 0, sizeof s_UI);
    s_UI.nQuestID = -1;
    s_UI.nFocus = NO_ITEM;
    s_UI.pGroup = UI_CreateGroupBaseControl(pParent, 0, 0, 0, 0);
}

void UIQuestReward_Destroy(void)
{
    uiquestreward_FreeItem();
    if (s_UI.pDesc != NULL)
        UIDesc_FreeParentControl();
    memset(&s_UI, 0, sizeof s_UI);
    s_UI.nQuestID = -1;
}

int64_t UIQuestReward_SetQuest(int nQuestID)
{
    const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX];
    int nRows;

    UIQuestReward_CloseDesc();
    ControlObject_DeleteChild(s_UI.pGroup);
    ControlObject_SetRect(s_UI.pGroup, 0, 0, 0, 0);
    s_UI.nQuestID = -1;
    s_UI.nFocus = NO_ITEM;
    s_UI.nCount = 0;
    s_UI.nMoney = 0;
    if (nQuestID < 0)
        return 0;
    nRows = QUESTREWARD_GetRows(nQuestID, PLAYER_pMainPlayer, apRow);
    for (int i = 0; i < nRows; i++) {
        if (apRow[i]->nItemID == ITEM_MONEY)
            s_UI.nMoney += apRow[i]->nCount;
        else
            s_UI.apRow[s_UI.nCount++] = apRow[i];
    }
    if (s_UI.nCount == 0 && s_UI.nMoney == 0 && QUESTINFOBASE_GET(nQuestID)->nRewardExp == 0)
        return 0;
    s_UI.nQuestID = nQuestID;
    return HEADER_HEIGHT + (QUESTREWARD_IsChoice(nQuestID) ? NOTE_HEIGHT : 0) + s_UI.nCount * ROW_STEP;
}

void UIQuestReward_SetRect(int64_t x, int64_t y, int64_t nWidth)
{
    const int64_t nTop = HEADER_HEIGHT + (QUESTREWARD_IsChoice(s_UI.nQuestID) ? NOTE_HEIGHT : 0);

    ControlObject_SetRect(s_UI.pGroup, x, y, nWidth, nTop + s_UI.nCount * ROW_STEP);
    ControlObject_DeleteChild(s_UI.pGroup);
    for (int i = 0; i < s_UI.nCount; i++) {
        s_UI.apButton[i] = ControlButton_Create(s_UI.pGroup, uiquestreward_ButtonExe);
        ControlObject_SetControlEventCallType(s_UI.apButton[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_UI.apButton[i], 0, nTop + i * ROW_STEP, nWidth, ROW_HEIGHT);
        ControlButton_SetDrawType(s_UI.apButton[i], 5);
        ControlButton_SetDrawProc(s_UI.apButton[i], uiquestreward_DrawButton);
    }
}

void UIQuestReward_Process(void)
{
    if (UIQuestReward_IsDescOn())
        UIDesc_Process();
}

/* ---- the keys ----------------------------------------------------------------------- */

/* Through the items and, unless the box is open, one step at which none is chosen */
static void uiquestreward_MoveFocus(int nStep)
{
    const int bDesc = UIQuestReward_IsDescOn();

    s_UI.nFocus += nStep;
    if (s_UI.nFocus >= s_UI.nCount)
        s_UI.nFocus = bDesc ? 0 : NO_ITEM;
    else if (s_UI.nFocus < (bDesc ? 0 : NO_ITEM))
        s_UI.nFocus = s_UI.nCount - 1;
    if (bDesc)
        uiquestreward_OpenDesc(s_UI.nFocus);
    else
        SOUNDSYSTEM_Play(2);
}

int UIQuestReward_PressKey(void)
{
    const int bDesc = UIQuestReward_IsDescOn();

    if (s_UI.pGroup == NULL || s_UI.nCount == 0)
        return 0;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        uiquestreward_MoveFocus(-1);
        return 1;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        uiquestreward_MoveFocus(1);
        return 1;
    }
    s_UI.bOKDown = (bDesc || s_UI.nFocus != NO_ITEM) && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK);
    if (bDesc) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_MEMBER))
            UIDesc_ScrollKeyEvent(0);
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN) || KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MEMBER))
            UIDesc_ScrollKeyEvent(1);
        return 1;
    }
    return s_UI.bOKDown;
}

int UIQuestReward_ReleaseKey(void)
{
    const int bDesc = UIQuestReward_IsDescOn();

    if (bDesc && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
        SOUNDSYSTEM_Play(0);
        UIQuestReward_CloseDesc();
        return 1;
    }
    if (s_UI.bOKDown && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        s_UI.bOKDown = 0;
        if (bDesc)
            UIQuestReward_CloseDesc();
        else
            uiquestreward_OpenDesc(s_UI.nFocus);
        return 1;
    }
    return bDesc;
}
