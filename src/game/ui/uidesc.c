/* UIDesc_*: the item and skill description box. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/data/tables.h"
#include "game/item/act.h"
#include "game/menu/gamemenu.h"
#include "game/sgl/grpx.h"
#include "game/shop/dealsystem.h"
#include "game/sys/cal.h"
#include "game/sys/memorytext.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"

#define IMAGE_FRAME      15
#define LOC_CLOSE        23
#define LOC_CLOSE_GLOW   38
#define TEXT_WIDTH       UIDESC_TEXT_WIDTH
#define DESC_TEXT_SIZE   1024 /* PORT: 512; the comparison needs more */
enum { /* SYMBOLBASE rows */
    SYMBOL_LEVEL        = 0x10,
    SYMBOL_DEFENSE      = 0x14,
    SYMBOL_SKILL_LEVEL  = 0x25,
    SYMBOL_MANA         = 0x62,
    SYMBOL_COOLTIME     = 0x65,
    SYMBOL_SECOND       = 0x66,
    SYMBOL_ENCHANT_LEFT = 0x87,
    SYMBOL_SOCKET       = 0x88,
    SYMBOL_DAMAGE       = 0x89,
    SYMBOL_MAGIC_DAMAGE = 0x8a,
    SYMBOL_CLASS_34     = 0x8b, /* ITEMCLASSBASE.nAttr34 */
    SYMBOL_CLASS_09     = 0x8c,
    SYMBOL_HIGHEST      = 0x8d,
    SYMBOL_NEED_LEARNED = 0x8e, /* with a %d */
    SYMBOL_NEED_POINT   = 0x8f,
    SYMBOL_NEED_LEVEL   = 0x90
};
enum { /* ITEMOPTINFOBASE rows whose names the bonuses of the item class use */
    ITEMOPT_ID_CRITICAL = 5,
    ITEMOPT_ID_MPREGEN  = 0xd
};
#define ITEMOPTINFO_PERMILLE 1 /* ITEMOPTINFOBASE.nFlags */
#define ITEMOPTINFO_SKILL    2 /* ITEMOPTINFOBASE.nKind: the value is a SKILLTRAINBASE id */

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
static char           g_szNextText[DESC_TEXT_SIZE]; /* 0x2e2458 */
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
        /* PORT: the line ignores the clip area; keep it inside when scrolled */
        if (y + 10 >= rect.nY && y + 10 < rect.nY + rect.nH)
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

/* PORT: the bytes left at pOut, which is inside one of the two text buffers. */
static size_t Desc_GetSpace(const char *pOut)
{
    uintptr_t nNext = (uintptr_t)pOut - (uintptr_t)g_szNextText;

    if (nNext < sizeof(g_szNextText))
        return sizeof(g_szNextText) - nNext;
    return sizeof(g_szText) - (size_t)(pOut - g_szText);
}

/* Writes at *ppOut, which moves behind the text. PORT: the original writes on
 * without a limit. */
static void Desc_Print(char **ppOut, const char *szFormat, ...)
{
    size_t  nSpace = Desc_GetSpace(*ppOut);
    va_list args;
    int     nLength;

    va_start(args, szFormat);
    nLength = vsnprintf(*ppOut, nSpace, szFormat, args);
    va_end(args);
    if (nLength > 0)
        *ppOut += (size_t)nLength < nSpace ? (size_t)nLength : nSpace - 1;
}

const char *UIDesc_GetText(void)
{
    return g_szText;
}

const char *UIDesc_GetNextText(void)
{
    return g_szNextText;
}

static const char *Desc_GetSymbol(int nSymbol)
{
    return MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText);
}

/* Shows g_szText in the scroll control. */
static void Desc_ShowText(int64_t nWidth)
{
    X_TEXTCTRL_SetTextControl(&g_sText, g_szText, nWidth, GRPX_ALIGN_LEFT, 0, 0xffffffff);
    ControlScroll_SetOption(g_pScroll, g_sText.nHeight, GRPX_GetFontHeight(0));
    UIDesc_SetOn();
}

/* ---- PORT: the comparison with what is worn, not in the original ------------------- */

enum { /* COMPAREVALUES.aValue: options by their ITEMOPTINFOBASE row, then */
    COMPARE_OPTION_MAX = 64,
    COMPARE_CLASS_34   = COMPARE_OPTION_MAX, /* ITEMCLASSBASE.nAttr34 */
    COMPARE_CLASS_09,
    COMPARE_DAMAGE,
    COMPARE_MAGIC_DAMAGE,
    COMPARE_DEFENSE,
    COMPARE_COUNT
};

typedef struct COMPAREVALUES {
    int aValue[COMPARE_COUNT];
} COMPAREVALUES;

/* What putting pItem on would take off: for a two-handed weapon both hands. Returns how
 * many, or -1 when there is nothing to compare: it is worn, or not for this class. */
static int Desc_GetReplaced(ITEM *pItem, CHAR *pChar, const ITEM *apWorn[2])
{
    const ITEMCLASSBASE_Record *pClass = ITEM_GetClass(pItem);
    const ITEM *pWeapon;
    int nSlot, nCount = 0;

    if (pChar == NULL || !(pClass->nFlags & ITEMCLASS_EQUIP) || !(pClass->nClassMask >> (pChar->nClass & 0x1f) & 1) ||
        CHAR_FindSlotInEquip(pChar, pItem) >= 0)
        return -1;
    nSlot = CHAR_FindEquipSlot(pChar, pItem);
    if (nSlot < 0) /* its level is too high as yet */
        nSlot = pClass->nEquipSlot;
    if (nSlot < 0 || nSlot >= CHAR_EQUIP_COUNT)
        return -1;
    pWeapon = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);
    if (pClass->nFlags & ITEMCLASS_TWOHANDED) {
        const ITEM *pOffhand = CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND);

        if (pWeapon != NULL)
            apWorn[nCount++] = pWeapon;
        if (pOffhand != NULL)
            apWorn[nCount++] = pOffhand;
        return nCount;
    }
    if (nSlot == CHAR_EQUIP_OFFHAND && pWeapon != NULL && (ITEM_GetClass(pWeapon)->nFlags & ITEMCLASS_TWOHANDED))
        nSlot = CHAR_EQUIP_WEAPON;
    apWorn[0] = CHAR_GetEquipItem(pChar, nSlot);
    return apWorn[0] != NULL;
}

/* Adds nSign times what pItem gives */
static void Desc_AddValues(COMPAREVALUES *pValues, const ITEM *pItem, int nSign)
{
    const ITEMCLASSBASE_Record *pClass = ITEM_GetClass(pItem);
    int *aValue = pValues->aValue;

    if (ITEM_IsRealBroken(pItem))
        return;
    if (pClass->nFlags & ITEMCLASS_WEAPON) {
        aValue[COMPARE_DAMAGE] += nSign * ITEM_GetDamage(pItem);
        aValue[COMPARE_MAGIC_DAMAGE] += nSign * ITEM_GetMagicDamage(pItem);
    } else if (pClass->nFlags & ITEMCLASS_ARMOUR) {
        aValue[COMPARE_DEFENSE] += nSign * ITEM_GetDefense(pItem);
    }
    if (UIDesc_IsItemClassOption(pItem)) {
        aValue[ITEMOPT_ID_CRITICAL] += nSign * pClass->nCriticalRate;
        aValue[ITEMOPT_ID_MPREGEN] += nSign * pClass->nMPRegen;
        aValue[COMPARE_CLASS_34] += nSign * pClass->nAttr34;
        aValue[COMPARE_CLASS_09] += nSign * pClass->nAttr09;
    }
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const int nID = ITEMOPT_GetID(pOption);

        if (nID < COMPARE_OPTION_MAX && ITEMOPTINFOBASE_GET(nID)->nKind != ITEMOPTINFO_SKILL)
            aValue[nID] += nSign * ITEM_GetOptionValue(pItem, pOption);
    }
}

static COMPAREVALUES s_Difference; /* what pChar would win or lose; what was shown is 0 again */

/* How nID changes: " (+5)" in green or " (-5)" in red; nothing for 0 */
static void Desc_PrintDifference(char **ppOut, int nID, int bPermille)
{
    const int nValue = s_Difference.aValue[nID];
    const int nAbs = nValue < 0 ? -nValue : nValue;

    if (nValue == 0)
        return;
    Desc_Print(ppOut, " $%c(%c", nValue > 0 ? 'M' : 'R', nValue > 0 ? '+' : '-');
    if (bPermille)
        Desc_Print(ppOut, "%d.%d%%)$B", nAbs / 10, nAbs % 10);
    else
        Desc_Print(ppOut, "%d)$B", nAbs);
    s_Difference.aValue[nID] = 0;
}

/* The end of the comparison: with what, and what the new item does not have at all */
static void Desc_PrintLosses(char **ppOut, const ITEM *const apWorn[2], int nWorn)
{
    static const struct {
        uint8_t nID, nSymbol, bPermille;
    } s_aOther[] = { { COMPARE_DAMAGE, SYMBOL_DAMAGE, 0 },
                     { COMPARE_MAGIC_DAMAGE, SYMBOL_MAGIC_DAMAGE, 0 },
                     { COMPARE_DEFENSE, SYMBOL_DEFENSE, 0 },
                     { COMPARE_CLASS_34, SYMBOL_CLASS_34, 1 },
                     { COMPARE_CLASS_09, SYMBOL_CLASS_09, 1 } };

    if (nWorn < 1) /* the brackets say it all */
        return;
    Desc_Print(ppOut, "&N&NCompared with %s%s%s", ITEMSYSTEM_GetSimpleName(ITEM_GetID(apWorn[0])),
               nWorn > 1 ? " and " : "", nWorn > 1 ? ITEMSYSTEM_GetSimpleName(ITEM_GetID(apWorn[1])) : "");
    for (size_t i = 0; i < sizeof s_aOther / sizeof s_aOther[0]; i++) {
        if (s_Difference.aValue[s_aOther[i].nID] != 0) {
            Desc_Print(ppOut, "&N%s", Desc_GetSymbol(s_aOther[i].nSymbol));
            Desc_PrintDifference(ppOut, s_aOther[i].nID, s_aOther[i].bPermille);
        }
    }
    for (int i = 0; i < ITEMOPTINFOBASE_nRecordCount && i < COMPARE_OPTION_MAX; i++) {
        const ITEMOPTINFOBASE_Record *pInfo = ITEMOPTINFOBASE_GET(i);

        if (s_Difference.aValue[i] != 0) {
            Desc_Print(ppOut, "&N%s", MEMORYTEXT_GetText(pInfo->nNameText));
            Desc_PrintDifference(ppOut, i, pInfo->nFlags & ITEMOPTINFO_PERMILLE);
        }
    }
}

/* What changes when pChar puts pItem on; as Desc_GetReplaced */
static int Desc_Compare(ITEM *pItem, CHAR *pChar, const ITEM *apWorn[2])
{
    const int nWorn = Desc_GetReplaced(pItem, pChar, apWorn);

    memset(&s_Difference, 0, sizeof s_Difference);
    if (nWorn >= 0)
        Desc_AddValues(&s_Difference, pItem, 1);
    for (int i = 0; i < nWorn; i++)
        Desc_AddValues(&s_Difference, apWorn[i], -1);
    return nWorn;
}

/* Class, level, enchants left, sockets, speed, damage or defense (inline in the original) */
static void Desc_PrintEquip(char **ppOut, const ITEM *pItem, const CHAR *pChar)
{
    const ITEMCLASSBASE_Record *pClass = ITEM_GetClass(pItem);
    int bClassFits = pChar != NULL && (pClass->nClassMask >> (pChar->nClass & 0x1f) & 1);
    int nLevel = ITEM_GetEquipLevel(pItem);

    Desc_Print(ppOut, "%s%s$B", bClassFits ? "$B" : "$R", MEMORYTEXT_GetText(pClass->nNameText));
    Desc_Print(ppOut, "&N%s %s%d$B", Desc_GetSymbol(SYMBOL_LEVEL),
               pChar == NULL || nLevel <= pChar->nLevel ? "$B" : "$R", nLevel);
    if (pClass->nFlags & (ITEMCLASS_WEAPON | ITEMCLASS_ARMOUR))
        Desc_Print(ppOut, "&N%s %d", Desc_GetSymbol(SYMBOL_ENCHANT_LEFT), ITEM_GetEnchantLeft(pItem));
    Desc_Print(ppOut, "&N%s %d", Desc_GetSymbol(SYMBOL_SOCKET), ITEM_GetSocketCount(pItem));
    if (pClass->nFlags & ITEMCLASS_WEAPON) {
        Desc_Print(ppOut, "&N%s", ITEM_GetAttackFrameDesc(pItem));
        Desc_Print(ppOut, "&N&N%s %d", Desc_GetSymbol(SYMBOL_DAMAGE), ITEM_GetDamage(pItem));
        Desc_PrintDifference(ppOut, COMPARE_DAMAGE, 0); /* PORT, and those below */
        Desc_Print(ppOut, "&N%s %d", Desc_GetSymbol(SYMBOL_MAGIC_DAMAGE), ITEM_GetMagicDamage(pItem));
        Desc_PrintDifference(ppOut, COMPARE_MAGIC_DAMAGE, 0);
    } else if (pClass->nFlags & ITEMCLASS_ARMOUR) {
        Desc_Print(ppOut, "&N&N%s %d", Desc_GetSymbol(SYMBOL_DEFENSE), ITEM_GetDefense(pItem));
        Desc_PrintDifference(ppOut, COMPARE_DEFENSE, 0);
    }
}

/* What every item of the class gives (inline in the original) */
static void Desc_PrintClassOption(char **ppOut, const ITEMCLASSBASE_Record *pClass)
{
    Desc_Print(ppOut, "&N");
    /* PORT: the original has one $C for all lines; the differences end it */
    if (pClass->nCriticalRate > 0) {
        Desc_Print(ppOut, "&N$C%s: %d.%d%%",
                   MEMORYTEXT_GetText(ITEMOPTINFOBASE_GET(ITEMOPT_ID_CRITICAL)->nNameText),
                   pClass->nCriticalRate / 10, pClass->nCriticalRate % 10);
        Desc_PrintDifference(ppOut, ITEMOPT_ID_CRITICAL, 1);
    }
    if (pClass->nAttr34 > 0) {
        Desc_Print(ppOut, "&N$C%s: %d.%d%%", Desc_GetSymbol(SYMBOL_CLASS_34), pClass->nAttr34 / 10,
                   pClass->nAttr34 % 10);
        Desc_PrintDifference(ppOut, COMPARE_CLASS_34, 1);
    }
    if (pClass->nAttr09 > 0) {
        Desc_Print(ppOut, "&N$C%s: %d.%d%%", Desc_GetSymbol(SYMBOL_CLASS_09), pClass->nAttr09 / 10,
                   pClass->nAttr09 % 10);
        Desc_PrintDifference(ppOut, COMPARE_CLASS_09, 1);
    }
    if (pClass->nMPRegen != 0) {
        Desc_Print(ppOut, "&N$C%s %d",
                   MEMORYTEXT_GetText(ITEMOPTINFOBASE_GET(ITEMOPT_ID_MPREGEN)->nNameText),
                   pClass->nMPRegen);
        Desc_PrintDifference(ppOut, ITEMOPT_ID_MPREGEN, 0);
    }
    Desc_Print(ppOut, "$B");
}

/* 0x1548f8 size 2664: nothing but the box for a broken item */
void UIDesc_MakeItem(struct ITEM *pItem, struct CHAR *pChar)
{
    char *pOut = g_szText;

    memset(g_szText, 0, sizeof(g_szText));
    g_pData = pItem;
    g_pChar = pChar;
    if (DEALSYSTEM_IsFairy(pItem)) { /* PORT */
        Desc_Print(&pOut, "$C%s$B&N&N$SIt follows the hero. One fairy at a time can be out.$B",
                   FAIRY_GetInfo(FAIRY_GOLD)->szBonus);
    } else if (!ITEM_IsRealBroken(pItem)) {
        const ITEM    *apWorn[2] = { NULL, NULL };
        const int      nWorn = Desc_Compare(pItem, pChar, apWorn); /* PORT */
        const ITEMOPT *pOption;
        int            nDesc;

        if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP)
            Desc_PrintEquip(&pOut, pItem, pChar);
        if (UIDesc_IsItemClassOption(pItem))
            Desc_PrintClassOption(&pOut, ITEM_GetClass(pItem));
        else if (ITEMSYSTEM_IsJewel(ITEM_GetID(pItem)))
            UIDesc_AddOption(&pOut, ITEMOPT_KIND_JEWEL, ITEM_GetValueBits(pItem, 23, 18),
                             ITEM_GetValueBits(pItem, 10, 0));
        if (pItem->pOption != NULL && g_szText[0] != '\0')
            Desc_Print(&pOut, "&N&N");
        for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
            UIDesc_AddOption(&pOut, ITEMOPT_GetKind(pOption), ITEMOPT_GetID(pOption),
                             ITEM_GetOptionValue(pItem, pOption));
            if (ITEMOPT_GetID(pOption) < COMPARE_OPTION_MAX) /* PORT */
                Desc_PrintDifference(&pOut, ITEMOPT_GetID(pOption),
                                     ITEMOPTINFOBASE_GET(ITEMOPT_GetID(pOption))->nFlags & ITEMOPTINFO_PERMILLE);
            if (pOption->pNext != NULL)
                Desc_Print(&pOut, "&N");
        }
        Desc_PrintLosses(&pOut, apWorn, nWorn); /* PORT */
        nDesc = ITEMSYSTEM_FindDescID(ITEM_GetID(pItem));
        if (nDesc >= 0)
            Desc_Print(&pOut, g_szText[0] != '\0' ? "&N&N$S%s$B" : "$S%s$B",
                       MEMORYTEXT_GetText(ITEMDESCBASE_GET(nDesc)->nDescText));
    }
    Desc_ShowText(ControlObject_GetAbsoluteRect(g_pScroll).nW);
}

/* 0x155360 size 380 */
int UIDesc_IsItemClassOption(const struct ITEM *pItem)
{
    const ITEMCLASSBASE_Record *pClass = Desc_GetItemClass(ITEM_GetID(pItem));

    if (!(pClass->nFlags & ITEMCLASS_EQUIP) || !(pClass->nFlags & ITEMCLASS_ARMOUR))
        return 0;
    return pClass->nCriticalRate > 0 || pClass->nAttr34 > 0 || pClass->nAttr09 > 0 ||
           pClass->nMPRegen != 0;
}

/* 0x1554dc size 548: nKind is an ITEMOPT_KIND_* */
void UIDesc_AddOption(char **ppOut, int64_t nKind, int64_t nOption, int64_t nValue)
{
    const ITEMOPTINFOBASE_Record *pInfo = ITEMOPTINFOBASE_GET(nOption);
    int nColorID;

    if (pInfo->nKind == ITEMOPTINFO_SKILL) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(nValue);

        Desc_Print(ppOut, "%s(%s)", MEMORYTEXT_GetText(ACTDATABASE_GET(pTrain->nActID)->nNameText),
                   MEMORYTEXT_GetText(CHARCLASSBASE_GET(pTrain->nClass)->nNameText));
        return;
    }
    nColorID = nKind == ITEMOPT_KIND_JEWEL ? 0 : nKind == ITEMOPT_KIND_2 ? 7 : 12;
    Desc_Print(ppOut, "$%c", TEXTCTRL2_GetCodeFromColorID(nColorID));
    if (pInfo->nFlags & ITEMOPTINFO_PERMILLE)
        Desc_Print(ppOut, "%s: %d.%d%%", MEMORYTEXT_GetText(pInfo->nNameText), (int)(nValue / 10),
                   (int)(nValue % 10));
    else
        Desc_Print(ppOut, "%s: %d", MEMORYTEXT_GetText(pInfo->nNameText), (int)nValue);
    Desc_Print(ppOut, "$B");
}

/* 0x155700 size 836 */
void UIDesc_MakeItemByID(int64_t nItemID, struct CHAR *pChar)
{
    const ITEMCLASSBASE_Record *pClass = Desc_GetItemClass(nItemID);
    char *pOut = g_szText;
    int   nDesc;

    g_pData = NULL;
    g_pChar = pChar;
    g_nItemID = nItemID;
    g_szText[0] = '\0';
    if (pClass->nFlags & ITEMCLASS_EQUIP) {
        int nLevel = ITEMSYSTEM_GetEquipLevel((int)nItemID);
        int bClassFits = pChar != NULL && (pClass->nClassMask >> (pChar->nClass & 0x1f) & 1);
        int bLevelFits = pChar == NULL || nLevel <= pChar->nLevel;

        Desc_Print(&pOut, "%s%s$B", bClassFits ? "$B" : "$R", MEMORYTEXT_GetText(pClass->nNameText));
        Desc_Print(&pOut, "&N%s %s%d$B", Desc_GetSymbol(SYMBOL_LEVEL), bLevelFits ? "$B" : "$R",
                   nLevel);
    }
    nDesc = ITEMSYSTEM_FindDescID((int)nItemID);
    if (nDesc >= 0) {
        /* the original looks for a text after the end of this one, so it
         * never leaves the blank line; UIDesc_MakeItem does */
        Desc_Print(&pOut, "$S%s$B", MEMORYTEXT_GetText(ITEMDESCBASE_GET(nDesc)->nDescText));
    }
    Desc_ShowText(TEXT_WIDTH);
}

static const unsigned s_aRarityColor[4] = { 0xff00ff4e, 0xffffb400, 0xff00e6ff, 0xffff009c };

/* 0x155a44 size 80 */
int UIDesc_GetTextCtrlColorCode(const struct ITEM *pItem)
{
    static const uint8_t aRarityColorID[4] = { 13, 3, 4, 5 };
    unsigned nFlags = pItem->nEnchant;
    int      nRarity;

    if (nFlags & ITEM_CHAOS_HIGH)
        return TEXTCTRL2_GetCodeFromColorID(2);
    if (nFlags & ITEM_CHAOS)
        return TEXTCTRL2_GetCodeFromColorID(6);
    nRarity = ITEMSYSTEM_GetRarity(pItem);
    return TEXTCTRL2_GetCodeFromColorID(
        nRarity >= 1 && nRarity <= 4 ? aRarityColorID[nRarity - 1] : 8);
}

/* Name invented: how many of SKILLDESCBASE's three abilities the text gets */
#define SKILL_ABILITY_COUNT 3

/* 0x155a94 size 3052: name, level, text and values; below that what the next
 * level needs, with room for the table of UISkill_DrawDescAbility.
 * PORT: both texts are cut to the size of their buffers. */
void UIDesc_MakeSkill(SKILLINFO *pSkill, struct CHAR *pChar)
{
    const ACTDATABASE_Record   *pAct = ACTDATABASE_GET(pSkill->nActID);
    const SKILLDESCBASE_Record *pDesc = SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pSkill->nActID));
    const char *szName = MEMORYTEXT_GetText(pAct->nNameText);
    const char *szDesc = MEMORYTEXT_GetText(pDesc->nDescText);
    int         nLevel = pSkill->nLevel == 0 ? 1 : pSkill->nLevel;
    char       *pOut = g_szText;

    g_pData = pSkill;
    g_pChar = pChar;
    g_nAbilityHeight = 0;
    memset(g_szText, 0, sizeof(g_szText));
    memset(g_szNextText, 0, sizeof(g_szNextText));
    if (pAct->nMercenaryGroupSkill >= 0) {
        Desc_Print(&pOut, "%s&N", szName);
        Desc_Print(&pOut, "%s&N", szDesc);
    } else {
        Desc_Print(&pOut, "%s (%s %d)&N", szName, Desc_GetSymbol(SYMBOL_SKILL_LEVEL), nLevel);
        if (pChar != PLAYER_pMainPlayer)
            Desc_Print(&pOut, "%s %s %d&N", Desc_GetSymbol(SYMBOL_HIGHEST),
                       Desc_GetSymbol(SYMBOL_SKILL_LEVEL), pSkill->nMaxLevel);
        Desc_Print(&pOut, "%s&N", szDesc);
        if (!(pAct->nFlags & ACT_FLAG_PASSIVE)) {
            Desc_Print(&pOut, "%s: %d&N", Desc_GetSymbol(SYMBOL_MANA),
                       ACT_GetMana(pChar, pSkill->nActID, nLevel));
            Desc_Print(&pOut, "%s: %d%s&N", Desc_GetSymbol(SYMBOL_COOLTIME), pAct->nCoolTime / 10,
                       Desc_GetSymbol(SYMBOL_SECOND));
        }
        for (int i = 0; i < SKILL_ABILITY_COUNT; i++)
            pOut += UIDesc_MakeSkillAbility(
                pOut, MEMORYTEXT_GetText(pDesc->nAbilityText[i]),
                MEMORYTEXT_GetText(pDesc->nAbilityText[SKILL_ABILITY_COUNT + i]),
                MEMORYTEXT_GetText_E(pDesc->nValueExpr[i]), pDesc->nFlags4 >> i & 1,
                pDesc->nFlags5 >> i & 1, pChar, pSkill->nActID, nLevel);
        if (pSkill->nActID == ACT_WHIST) { /* PORT */
            Desc_Print(&pOut, "%s $%c+%d.%d%%$B&N", MEMORYTEXT_GetText(MEMORYTEXT_WHIST_SPEED),
                       TEXTCTRL2_GetCodeFromColorID(3), CHAR_WHIST_SPEED / 10, CHAR_WHIST_SPEED % 10);
        }
        if (!(pSkill->nFlags & SKILLINFO_MAXED)) {
            pOut = g_szNextText;
            Desc_Print(&pOut, "%s (%s %d)&N", szName, Desc_GetSymbol(SYMBOL_SKILL_LEVEL),
                       pSkill->nLevel + 1);
            if (pChar == PLAYER_pMainPlayer) {
                const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(pAct->nLevelStep);
                int nNeed =
                    SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + pSkill->nLevel)->nNeedPoint;
                int bLearned = UISkill_GetLearnedPoint() >= pTrain->nLevelStep;
                int bPoint = CHAR_GetSkillPoint(pChar) >= nNeed;
                char szFormat[56];

                snprintf(szFormat, sizeof szFormat, "%s&N", Desc_GetSymbol(SYMBOL_NEED_LEARNED));
                Desc_Print(&pOut, "%s", bLearned ? "" : "$R");
                Desc_Print(&pOut, szFormat, pTrain->nLevelStep);
                Desc_Print(&pOut, "%s", bLearned ? "" : "$B");
                Desc_Print(&pOut, "%s", bPoint ? "" : "$R");
                Desc_Print(&pOut, "%s %d", Desc_GetSymbol(SYMBOL_NEED_POINT), nNeed);
                Desc_Print(&pOut, "%s", bPoint ? "" : "$B");
            } else {
                Desc_Print(&pOut, "$R%s %s %d$B", Desc_GetSymbol(SYMBOL_NEED_LEVEL),
                           Desc_GetSymbol(SYMBOL_SKILL_LEVEL), pSkill->nNextLevel);
            }
            g_nAbilityHeight = UIDesc_GetSkillAbilityHeight(pSkill);
        }
    }
    X_TEXTCTRL_SetTextControl(&g_sText, g_szText, TEXT_WIDTH, GRPX_ALIGN_LEFT, 0, 0xffffffff);
    if (g_szNextText[0] == '\0')
        X_TEXTCTRL_InitTextControl(&g_sNextText);
    else
        X_TEXTCTRL_SetTextControl(&g_sNextText, g_szNextText, TEXT_WIDTH, GRPX_ALIGN_LEFT, 0,
                                  0xffffffff);
    ControlScroll_SetOption(g_pScroll,
                            g_sNextText.nHeight > 0 ? g_nAbilityHeight + g_sNextText.nHeight +
                                                          g_sText.nHeight + 0x19
                                                    : g_sText.nHeight,
                            GRPX_GetFontHeight(0));
    UIDesc_SetOn();
    ControlScroll_ResetResultPoint(g_pScroll);
}

/* 0x156680 size 380: only MakeSkill uses it. The value goes into szFormat, in
 * green; with bPermille as two numbers. bNewLine (sic) is a blank after the label.
 * Returns the length written to szOut. */
int64_t UIDesc_MakeSkillAbility(char *szOut, const char *szLabel, const char *szFormat,
                                const char *szExpr, int bPermille, int bNewLine, struct CHAR *pChar,
                                int nActID, int64_t nLevel)
{
    size_t nSpace = Desc_GetSpace(szOut);
    int    anParam[4];
    char   szColored[64], szValue[100];
    int    nLength;

    if (szLabel == NULL || szFormat == NULL || szExpr == NULL || *szExpr == '\0' ||
        !ACTSYSTEM_GetSkillParam(pChar, nActID, (int)nLevel, anParam))
        return 0;
    snprintf(szColored, sizeof szColored, "$%c%s$B", TEXTCTRL2_GetCodeFromColorID(3), szFormat);
    ACTSYSTEM_FormatSkill(szValue, sizeof szValue, szColored, pChar, nActID, szExpr, anParam, bPermille);
    nLength = snprintf(szOut, nSpace, "%s%s%s&N", szLabel, bNewLine ? " " : "", szValue);
    return (size_t)nLength < nSpace ? nLength : (int64_t)nSpace - 1;
}

/* 0x1567fc size 368: two lines for the mana, two for each ability.
 * PORT: three when the label is broken. */
int64_t UIDesc_GetSkillAbilityHeight(const SKILLINFO *pSkill)
{
    /* the original tests the second label for the third ability */
    static const uint8_t aLabel[3] = { 0, 1, 1 };
    const SKILLDESCBASE_Record *pDesc = SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pSkill->nActID));
    int64_t nEntry = GRPX_GetFontHeight(0) * 2 + 8;
    int64_t nHeight = ACTDATABASE_GET(pSkill->nActID)->nFlags & ACT_FLAG_PASSIVE ? 0 : nEntry;
    int     i;

    for (i = 0; i < 3; i++) {
        const char *szExpr = MEMORYTEXT_GetText_E(pDesc->nValueExpr[i]);

        if (MEMORYTEXT_GetText(pDesc->nAbilityText[aLabel[i]]) != NULL && szExpr != NULL &&
            *szExpr != '\0')
            nHeight += nEntry + (UISkill_GetLabelBreak(MEMORYTEXT_GetText(pDesc->nAbilityText[i])) != 0
                                     ? nEntry / 2
                                     : 0);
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
    unsigned nFlags = pItem->nEnchant;
    int      nRarity;

    if (!(Desc_GetItemClass(ITEM_GetID(pItem))->nFlags & ITEMCLASS_EQUIP))
        return 0xffffffff;
    if (nFlags & ITEM_CHAOS_HIGH)
        return 0xff0000ff;
    if (nFlags & ITEM_CHAOS)
        return 0xff006cff;
    nRarity = ITEMSYSTEM_GetRarity(pItem);
    return nRarity >= 1 && nRarity <= 4 ? s_aRarityColor[nRarity - 1] : 0xffffffff;
}

/* 0x156fa0 size 260 */
unsigned UIDesc_GetColorAsItemGradeByID(int64_t nItemID)
{
    int nGrade = ITEMDATABASE_GET(nItemID)->nGrade;
    int nRarity;

    if (!(Desc_GetItemClass(nItemID)->nFlags & ITEMCLASS_EQUIP) || nGrade < 0)
        return 0xffffffff;
    nRarity = ITEMGRADEBASE_GET(nGrade)->nRarity;
    return nRarity >= 1 && nRarity <= 4 ? s_aRarityColor[nRarity - 1] : 0xffffffff;
}

/* 0x1570a4 size 20 */
void UIDesc_ScrollKeyEvent(int64_t nKeyCode)
{
    ControlScroll_KeyEvent(g_pScroll, nKeyCode);
}
