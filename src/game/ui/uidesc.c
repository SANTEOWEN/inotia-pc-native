/* UIDesc_*: the item and skill description box. */
#include <stdio.h>
#include <string.h>

#include "game/data/tables.h"
#include "game/sgl/grpx.h"
#include "game/todo.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"

#define IMAGE_FRAME      15
#define LOC_CLOSE        23
#define LOC_CLOSE_GLOW   38
#define TEXT_WIDTH       358
#define DESC_TEXT_SIZE   512
#define CLASS_EQUIPMENT  1    /* ITEMCLASSBASE.nFlags: worn or wielded */
#define SYMBOL_LEVEL     0x10 /* SYMBOLBASE row */
#define ACT_PASSIVE      4    /* ACTDATABASE +0xb: costs no mana, no cooldown */

static X_TEXTCTRL     g_sText;                  /* 0x2e1220 */
static X_TEXTCTRL     g_sNextText;              /* 0x2e1a18: the skill's next level */
static ControlObject *g_pParent;                /* 0x2e2210 */
static ControlObject *g_pScroll;                /* 0x2e2218 */
static ControlObject *g_pCloseButton;           /* 0x2e2220 */
static ControlObject *g_pMenuGroup;             /* 0x2e2228 */
static uint8_t        g_nType;                  /* 0x2e2230 UIDESC_* */
static void          *g_pData;                  /* 0x2e2238 */
static uint8_t        g_bBuyPrice;              /* 0x2e2240 */
static void          *g_pChar;                  /* 0x2e2248 */
static char           g_szText[DESC_TEXT_SIZE]; /* 0x2e2250 */
static int64_t        g_nItemID;                /* 0x2e2450 */
static int64_t        g_nAbilityHeight;         /* 0x2e2658 of the ability table below */

/* 0x153e8c size 36 */
void UIDesc_Init(void)
{
    X_TEXTCTRL_InitTextControl(&g_sText);
    X_TEXTCTRL_InitTextControl(&g_sNextText);
}

static void Desc_CreateScroll(int64_t w, int64_t h, int bBar)
{
    g_pScroll = ControlScroll_Create(g_pParent, CONTROLSCROLL_VERTICAL, UIDesc_DrawTextScroll);
    ControlObject_SetRect(g_pScroll, 20, 60, w, h);
    if (bBar) {
        ControlScroll_SetOption(g_pScroll, 0, 0);
        ControlScroll_SetBarData(g_pScroll, w + 6, 2, h - 4);
        ControlScroll_SetBarDrawType(g_pScroll, 0, 0);
    }
}

static void Desc_CreateCloseButton(int64_t x)
{
    g_pCloseButton = ControlButton_Create(g_pParent, UIDesc_ButtonExe);
    ControlObject_SetFocusType(g_pCloseButton, 0);
    ControlObject_SetControlEventCallType(g_pCloseButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(g_pCloseButton, x, -6, 67, 67);
    ControlButton_SetDrawType(g_pCloseButton, 5);
    ControlButton_SetDrawProc(g_pCloseButton, UIDesc_DrawButton);
}

/* 0x153eb0 size 892 */
void UIDesc_CreateControl(ControlObject *pParent, uint64_t nType)
{
    g_pParent = pParent;
    switch (nType) {
    case UIDESC_ITEM:
    case UIDESC_ITEM_STORE:
        Desc_CreateScroll(TEXT_WIDTH, 258, 1);
        Desc_CreateCloseButton(349);
        g_pMenuGroup = UI_CreateGroupBaseControl(pParent, 15, 362, 377, 55);
        break;
    case UIDESC_SKILL: /* the bar: UIDesc_ResetSkillScrollControlRect */
        Desc_CreateScroll(TEXT_WIDTH, 298, 0);
        g_pMenuGroup = UI_CreateGroupBaseControl(pParent, 15, 362, 377, 55);
        break;
    case UIDESC_SKILL_BOX:
    case UIDESC_SKILL_TALL:
        Desc_CreateScroll(TEXT_WIDTH, 357, 1);
        if (nType == UIDESC_SKILL_BOX)
            Desc_CreateCloseButton(349);
        g_pMenuGroup = NULL;
        break;
    case UIDESC_ITEM_INAPP:
        Desc_CreateScroll(290, 234, 1);
        Desc_CreateCloseButton(281);
        g_pMenuGroup = UI_CreateGroupBaseControl(pParent, 15, 378, 309, 55);
        break;
    default:
        break;
    }
    g_nType = (uint8_t)nType;
    ControlScroll_SetKey(g_pScroll, 0, 1);
    ControlScroll_SetKeyStepVariation(g_pScroll, 120);
}

static int Desc_IsSkill(void)
{
    return g_nType >= UIDESC_SKILL && g_nType <= UIDESC_SKILL_TALL;
}

/* 0x15422c size 320: a skill's second text follows below a dotted line,
 * then the ability table */
void UIDesc_DrawTextScroll(ControlObject *pControl, int64_t nPosition)
{
    UIRECT  rect = ControlObject_GetAbsoluteRect(pControl);
    int64_t y = rect.nY + nPosition;

    if (g_nType > UIDESC_ITEM_INAPP)
        return;
    X_TEXTCTRL_DrawTextControl(&g_sText, (int)rect.nX, (int)y);
    if (!Desc_IsSkill())
        return;
    if (g_sNextText.nHeight > 0) {
        y += g_sText.nHeight;
        UI_DrawHDotLine(rect.nX + 5, (int)y + 10, rect.nW - 10, (int)0xff8caece);
        y += 20;
        X_TEXTCTRL_DrawTextControl(&g_sNextText, (int)rect.nX, (int)y);
    }
    if (g_nAbilityHeight > 0)
        UISkill_DrawDescAbility(g_pData, rect.nX, y + g_sNextText.nHeight + 5, rect.nW,
                                GRPX_GetFontHeight(0) + 4);
}

/* 0x15436c size 64 */
int64_t UIDesc_ButtonExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    UIDesc_SetOff();
    return CONTROL_HANDLED;
}

static void Desc_DrawFramePart(int nLoc, int64_t x, int64_t y, int nMode)
{
    GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), (int)x, (int)y, IMGSYS_GetLoc(IMAGE_FRAME, nLoc),
                  GRPX_ALIGN_LEFT, nMode, 0);
}

/* 0x1543ac size 244 */
void UIDesc_DrawButton(ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);

    Desc_DrawFramePart(LOC_CLOSE, rect.nX, rect.nY, 1);
    if (pData->nState == CONTROLBUTTON_PRESSED)
        Desc_DrawFramePart(LOC_CLOSE_GLOW, rect.nX - 6, rect.nY - 6, 2);
}

/* 0x1544a0 size 12 */
ControlObject *UIDesc_GetControl(void)
{
    return g_pParent;
}

/* 0x1544ac size 12 */
void UIDesc_FreeParentControl(void)
{
    g_pParent = NULL;
}

/* 0x1544b8 size 20 */
void UIDesc_ResetParentControl(void)
{
    if (g_pParent != NULL)
        ControlObject_DeleteChild(g_pParent);
}

/* 0x1544cc size 60 */
void UIDesc_SetOn(void)
{
    ControlObject_SetActive(g_pParent, 1);
    ControlObject_SetShow(g_pParent, 1);
    ControlScroll_ResetResultPoint(g_pScroll);
}

/* 0x154508 size 48 */
void UIDesc_SetOff(void)
{
    ControlObject_SetActive(g_pParent, 0);
    ControlObject_SetShow(g_pParent, 0);
}

/* 0x154538 size 40 */
int UIDesc_IsOn(void)
{
    return g_pParent != NULL && ControlObject_GetActive(g_pParent) == CONTROL_ACTIVE_ON;
}

/* 0x154560 size 12 */
void *UIDesc_GetData(void)
{
    return g_pData;
}

/* 0x15456c size 12 */
int UIDesc_GetType(void)
{
    return g_nType;
}

/* The size stays. */
static void Desc_MoveTo(int64_t x, int64_t y)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(g_pParent);

    ControlObject_SetRect(g_pParent, x, y, rect.nW, rect.nH);
}

/* 0x154578 size 164 */
void UIDesc_SetItemDescControlRect(int64_t nSide)
{
    g_bBuyPrice = (uint8_t)nSide;
    if (g_nType == UIDESC_ITEM)
        Desc_MoveTo(nSide != 0 ? 496 : 85, 133);
    else
        Desc_MoveTo(nSide != 0 ? 484 : 71, 133);
}

/* 0x15461c size 104 */
void UIDesc_SetSkillDescControlRect(void)
{
    Desc_MoveTo(537, 133);
}

/* 0x154684 size 104 */
void UIDesc_SetMercenaryMenuDescControlRect(void)
{
    Desc_MoveTo(65, 133);
}

/* 0x1546ec size 148 */
void UIDesc_SetMixDescControlRect(int64_t nSide)
{
    if (nSide == 0 || nSide == 1)
        Desc_MoveTo(nSide == 1 ? 484 : 73, 0);
}

/* 0x154780 size 148 */
void UIDesc_SetInAppItemDescControlRect(int64_t nSide)
{
    if (nSide == 0 || nSide == 1)
        Desc_MoveTo(nSide == 1 ? 491 : 128, 120);
}

/* 0x154814 size 228 */
void UIDesc_ResetSkillScrollControlRect(void)
{
    const CONTROLSCROLL *pData = ControlObject_GetData(g_pScroll);
    int64_t h = g_pMenuGroup == NULL || ControlObject_GetCount(g_pMenuGroup) == 0 ? 357 : 298;

    ControlObject_SetRect(g_pScroll, 20, 60, TEXT_WIDTH, h);
    ControlScroll_SetOption(g_pScroll, pData->nContentSize, GRPX_GetFontHeight(0));
    ControlScroll_SetBarData(g_pScroll, TEXT_WIDTH + 6, 2, h - 4);
    ControlScroll_SetBarDrawType(g_pScroll, 0, 0);
}

static const ITEMCLASSBASE_Record *Desc_GetItemClass(int64_t nItemID)
{
    return ITEMCLASSBASE_GET(ITEMDATABASE_GET(nItemID)->nItemClass);
}

/* 0x1548f8 size 2664 */
void UIDesc_MakeItem(struct ITEM *pItem, void *pChar)
{
    /* TODO: needs the ITEM layout (level, durability, option list) */
    g_pData = pItem;
    g_pChar = pChar;
    INOTIA_TODO("UIDesc_MakeItem");
}

/* 0x155360 size 380 */
int UIDesc_IsItemClassOption(const struct ITEM *pItem)
{
    const ITEMCLASSBASE_Record *pClass = Desc_GetItemClass(UIITEM_GetID(pItem));

    if (!(pClass->nFlags & CLASS_EQUIPMENT) || !(pClass->nFlags & 4))
        return 0;
    return pClass->nCriticalRate > 0 || pClass->nAttr34 > 0 || pClass->nAttr09 > 0 ||
           pClass->nMPRegen != 0;
}

/* 0x1554dc size 548: only MakeItem uses it */
void UIDesc_AddOption(char **ppOut, int64_t nKind, int64_t nOption, int64_t nValue)
{
    (void)ppOut;
    (void)nKind;
    (void)nOption;
    (void)nValue;
    INOTIA_TODO("UIDesc_AddOption");
}

/* Appends to g_szText. PORT: the original writes on without a limit. */
static void Desc_Append(const char *szFormat, const char *szText)
{
    size_t nLength = strlen(g_szText);

    snprintf(g_szText + nLength, sizeof(g_szText) - nLength, szFormat, szText);
}

/* 0x155700 size 836 */
void UIDesc_MakeItemByID(int64_t nItemID, void *pChar)
{
    const ITEMCLASSBASE_Record *pClass = Desc_GetItemClass(nItemID);
    int nDesc;

    g_pData = NULL;
    g_pChar = pChar;
    g_nItemID = nItemID;
    g_szText[0] = '\0';
    if (pClass->nFlags & CLASS_EQUIPMENT) {
        int  nLevel = ITEMSYSTEM_GetEquipLevel((int)nItemID);
        int  bClassFits = pChar != NULL && (pClass->nClassMask >> UICHAR_GetClass(pChar) & 1);
        int  bLevelFits = pChar == NULL || nLevel <= UICHAR_GetLevel(pChar);
        char szLevel[16];

        snprintf(szLevel, sizeof(szLevel), "%d", nLevel);
        Desc_Append("%s", bClassFits ? "$B" : "$R");
        Desc_Append("%s$B", MEMORYTEXT_GetText(pClass->nNameText));
        Desc_Append("&N%s ", MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_LEVEL)->nText));
        Desc_Append("%s", bLevelFits ? "$B" : "$R");
        Desc_Append("%s$B", szLevel);
    }
    nDesc = ITEMSYSTEM_FindDescID((int)nItemID);
    if (nDesc >= 0) {
        /* the original looks for a text after the end of this one, so it
         * never leaves the blank line; UIDesc_MakeItem does */
        Desc_Append("$S%s$B", MEMORYTEXT_GetText(ITEMDESCBASE_GET(nDesc)->nDescText));
    }
    X_TEXTCTRL_SetTextControl(&g_sText, g_szText, TEXT_WIDTH, GRPX_ALIGN_LEFT, 0, 0xffffffff);
    ControlScroll_SetOption(g_pScroll, g_sText.nHeight, GRPX_GetFontHeight(0));
    UIDesc_SetOn();
}

static const unsigned s_aRarityColor[4] = { 0xff00ff4e, 0xffffb400, 0xff00e6ff, 0xffff009c };

/* 0x155a44 size 80 */
int UIDesc_GetTextCtrlColorCode(const struct ITEM *pItem)
{
    static const uint8_t aRarityColorID[4] = { 13, 3, 4, 5 };
    unsigned nFlags = UIITEM_GetFlags(pItem);
    int      nRarity;

    if (nFlags & UIITEM_FLAG_FIRST)
        return TEXTCTRL2_GetCodeFromColorID(2);
    if (nFlags & UIITEM_FLAG_SECOND)
        return TEXTCTRL2_GetCodeFromColorID(6);
    nRarity = ITEMSYSTEM_GetRarity(pItem);
    return TEXTCTRL2_GetCodeFromColorID(
        nRarity >= 1 && nRarity <= 4 ? aRarityColorID[nRarity - 1] : 8);
}

/* 0x155a94 size 3052 */
void UIDesc_MakeSkill(SKILLINFO *pSkill, void *pChar)
{
    /* TODO: needs ACT_GetMana, CHAR_GetSkillPoint, ACTSYSTEM_GetSkillParam */
    g_pData = pSkill;
    g_pChar = pChar;
    INOTIA_TODO("UIDesc_MakeSkill");
}

/* 0x156680 size 380: only MakeSkill uses it */
int64_t UIDesc_MakeSkillAbility(char *szOut, const char *szLabel, const char *szFormat,
                                const char *szExpr, int bPermille, int bNewLine, void *pChar,
                                int nActID, int64_t nLevel)
{
    (void)szOut;
    (void)szLabel;
    (void)szFormat;
    (void)szExpr;
    (void)bPermille;
    (void)bNewLine;
    (void)pChar;
    (void)nActID;
    (void)nLevel;
    INOTIA_TODO("UIDesc_MakeSkillAbility");
    return 0;
}

/* 0x1567fc size 368: two lines for mana and cooldown, two for each ability */
int64_t UIDesc_GetSkillAbilityHeight(const SKILLINFO *pSkill)
{
    /* the original tests the second label for the third ability */
    static const uint8_t aLabel[3] = { 0, 1, 1 };
    const SKILLDESCBASE_Record *pDesc = SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pSkill->nActID));
    int64_t nEntry = GRPX_GetFontHeight(0) * 2 + 8;
    int64_t nHeight = ACTDATABASE_GET(pSkill->nActID)->nFlags & ACT_PASSIVE ? 0 : nEntry;
    int     i;

    for (i = 0; i < 3; i++) {
        const char *szExpr = MEMORYTEXT_GetText_E(pDesc->nValueExpr[i]);

        if (MEMORYTEXT_GetText(pDesc->nAbilityText[aLabel[i]]) != NULL && szExpr != NULL &&
            *szExpr != '\0')
            nHeight += nEntry;
    }
    return nHeight;
}

/* 0x15696c size 20 */
void UIDesc_ResetMenuGroup(void)
{
    if (g_pMenuGroup != NULL)
        ControlObject_DeleteChild(g_pMenuGroup);
}

/* 0x156980 size 92 */
void UIDesc_AddMenuButton(ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute, int bActive)
{
    UIGameMenu_AddButtonToGroup(g_pMenuGroup, ppButton, fpExecute);
    ControlButton_SetDrawType(*ppButton, 5);
    ControlButton_SetDrawProc(*ppButton, UIDesc_DrawMenuButton);
    ControlObject_SetActive(*ppButton, bActive);
}

/* 0x1569dc size 316 */
void UIDesc_DrawMenuButton(ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)rect.nX - 12;
    int    y = (int)rect.nY - 9;
    int    bActive = ControlObject_GetActive(pButton) == CONTROL_ACTIVE_ON;
    int    nImage = (int)UI_GetButtonImgGroup(pData->nDrawID);

    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, (int)pData->nDrawSubID),
                  GRPX_ALIGN_LEFT, 1, bActive ? 0 : 40);
    if (bActive && pData->nState == CONTROLBUTTON_PRESSED) {
        nImage = (int)UI_GetButtonImgGroup(0);
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, 10), GRPX_ALIGN_LEFT, 2,
                      0);
    }
}

/* 0x156b18 size 200 */
void UIDesc_SetMenuButtonRect(void)
{
    int     nCount = ControlObject_GetCount(g_pMenuGroup);
    int64_t h = ControlObject_GetAbsoluteRect(g_pMenuGroup).nH;
    int64_t x = nCount == 3 ? 0 : nCount == 2 ? 64 : 126;
    int     i;

    for (i = 0; i < nCount; i++) {
        ControlObject_SetRect(ControlObject_GetChild(g_pMenuGroup, (unsigned)i), x, 0, 125, h);
        x += 126;
    }
}

/* 0x156be0 size 52 */
void UIDesc_Process(void)
{
    if (UIDesc_IsOn())
        ControlScroll_Process(g_pScroll);
}

static void Desc_DrawBox(const UIRECT *pRect)
{
    GRPX_FillRectAlpha((int)pRect->nX + 10, (int)pRect->nY + 10, (int)pRect->nW - 20,
                       (int)pRect->nH - 20, 0xff000000, 60);
    UI_DrawBorderRect((int)pRect->nX, (int)pRect->nY, pRect->nW, pRect->nH);
}

static void Desc_DrawItemTitle(const UIRECT *pRect)
{
    char     szName[256] = "";
    unsigned nColor;

    if (g_pData == NULL) {
        snprintf(szName, sizeof(szName), "%s", ITEMSYSTEM_GetSimpleName((int)g_nItemID));
        nColor = UIDesc_GetColorAsItemGradeByID(g_nItemID);
    } else {
        ITEM_GetName(g_pData, szName);
        nColor = ITEM_IsRealBroken(g_pData) ? 0xff808080 : UIDesc_GetColorAsItemGrade(g_pData);
    }
    UI_DrawStringInWidthWithFont(szName, pRect->nX + 20, (int)pRect->nY + 22, pRect->nW - 82, 1, 0,
                                 0, nColor);
}

static void Desc_DrawPrice(const UIRECT *pRect)
{
    int x = (int)pRect->nX;
    int y = (int)pRect->nY;

    if (g_nType == UIDESC_ITEM_INAPP) {
        UI_DrawTextBackground(x + 16, y + 302, 309);
        MONEY_DrawWithUnit(ITEM_GetSellPrice(g_pData), x + 30, y + 299);
        UIInApp_DrawDescGemPrice();
        return;
    }
    UI_DrawTextBackground(x + 16, y + 327, 377);
    MONEY_DrawWithUnit(g_nType == UIDESC_ITEM_STORE && g_bBuyPrice ? ITEM_GetBuyPrice(g_pData)
                                                                   : ITEM_GetSellPrice(g_pData),
                       x + 66, y + 324);
}

/* 0x156c14 size 696 */
void UIDesc_Draw(void)
{
    UIRECT rect;
    int    nCount;
    int    i;

    if (!UIDesc_IsOn())
        return;
    rect = ControlObject_GetAbsoluteRect(g_pParent);
    switch (g_nType) {
    case UIDESC_ITEM:
    case UIDESC_ITEM_STORE:
    case UIDESC_ITEM_INAPP:
        Desc_DrawBox(&rect);
        Desc_DrawItemTitle(&rect);
        ControlScroll_Draw(g_pScroll);
        ControlButton_Draw(g_pCloseButton);
        Desc_DrawPrice(&rect);
        break;
    case UIDESC_SKILL_BOX:
        Desc_DrawBox(&rect);
        ControlScroll_Draw(g_pScroll);
        ControlButton_Draw(g_pCloseButton);
        break;
    case UIDESC_SKILL:
    case UIDESC_SKILL_TALL:
        ControlScroll_Draw(g_pScroll);
        break;
    default:
        break;
    }
    nCount = ControlObject_GetCount(g_pMenuGroup);
    for (i = 0; i < nCount; i++)
        ControlButton_Draw(ControlObject_GetChild(g_pMenuGroup, (unsigned)i));
}

/* 0x156ecc size 212 */
unsigned UIDesc_GetColorAsItemGrade(const struct ITEM *pItem)
{
    unsigned nFlags = UIITEM_GetFlags(pItem);
    int      nRarity;

    if (!(Desc_GetItemClass(UIITEM_GetID(pItem))->nFlags & CLASS_EQUIPMENT))
        return 0xffffffff;
    if (nFlags & UIITEM_FLAG_FIRST)
        return 0xff0000ff;
    if (nFlags & UIITEM_FLAG_SECOND)
        return 0xff006cff;
    nRarity = ITEMSYSTEM_GetRarity(pItem);
    return nRarity >= 1 && nRarity <= 4 ? s_aRarityColor[nRarity - 1] : 0xffffffff;
}

/* 0x156fa0 size 260 */
unsigned UIDesc_GetColorAsItemGradeByID(int64_t nItemID)
{
    int nGrade = ITEMDATABASE_GET(nItemID)->nGrade;
    int nRarity;

    if (!(Desc_GetItemClass(nItemID)->nFlags & CLASS_EQUIPMENT) || nGrade < 0)
        return 0xffffffff;
    nRarity = ITEMGRADEBASE_GET(nGrade)->nRarity;
    return nRarity >= 1 && nRarity <= 4 ? s_aRarityColor[nRarity - 1] : 0xffffffff;
}

/* 0x1570a4 size 20 */
void UIDesc_ScrollKeyEvent(int64_t nKeyCode)
{
    ControlScroll_KeyEvent(g_pScroll, nKeyCode);
}
