/* uimercenary.c - the mercenaries, scene MERCENARY_MANAGER (uimercenary.h). On the
 * left two pages of nine places, on the right three tabs about the chosen one.
 *
 * The places are MERCENARYSYSTEM slots 1..18; 1..6 are open from the start. The
 * others were for sale: PORT: offline, all are open (MERCENARYSYSTEM_OpenAll), and
 * UIMercenary_OpenSlot{Next,UIInApp,End}Process (0x1633e0, 0x1634cc, 0x16352c)
 * are left out. */
#include "game/shop/uimercenary.h"

#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/menu/heroface.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/shop/shop_extern.h"
#include "game/shop/shopui.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"
#include "game/ui/uiporting.h"

#define SKILL_COUNT      17 /* 15 of the class, 2 for the whole group */
#define CLASS_SKILLS     15
#define SKILL_VIEW       0x18a
#define SKILL_CONTENT    0x22a

#define IMAGE_LIST_CLASS IMGSYS_UI_004 /* 0x10 pictures of the classes, pages */
#define IMAGE_LIST_FRAME IMGSYS_UI_005 /* 0x11 frames of the places and skills */

enum { /* TEXTDATABASE rows */
    TEXTDATA_BAG_FULL     = 6,
    TEXTDATA_DISCHARGE    = 0x19,
    TEXTDATA_DEAD_EXCLUDE = 0x2b
};

enum { /* SYMBOLBASE rows */
    SYMBOL_EXPERIENCE = 0x26,
    SYMBOL_LIFE       = 0x27,
    SYMBOL_MANA       = 0x28
};

enum { /* KEYSET_nData rows of this screen (names invented) */
    KEYSET_MERC_MENU1 = 9, /* the first button below the list, and the next */
    KEYSET_MERC_MENU2 = 10,
    KEYSET_MERC_PAGE  = 0x1a,
    KEYSET_MERC_TAB   = 0x1b
};

static uint8_t        s_nState;                       /* 0x2e4370 UIMERCENARY_* */
static ControlObject *s_pMain;                        /* 0x2e4378 */
static ControlObject *s_pPageButton;                  /* 0x2e4380 */
static UI_BUTTON_NODE s_DescNode;                     /* 0x2e4388 the button of a description */
static UI_BUTTON_NODE s_PageNode;                     /* 0x2e43b0 */
static UI_BUTTON_NODE s_aMenuNode[2];                 /* 0x2e43d8 */
static UI_BUTTON_NODE s_aTabNode[3];                  /* 0x2e4428 */
static ControlObject *s_pListGroup;                   /* 0x2e44a0 */
static ControlObject *s_apListButton[UIMERCENARY_PAGE_SIZE]; /* 0x2e44a8 */
static UI_BUTTON_NODE s_aListNode[UIMERCENARY_PAGE_SIZE]; /* 0x2e44f0 */
static UI_BUTTON_NODE s_aEquipNode[CHAR_EQUIP_COUNT]; /* 0x2e4658 */
static UI_BUTTON_NODE s_aSkillNode[SKILL_COUNT];      /* 0x2e47e8 */
static ControlObject *s_pTabGroup;                    /* 0x2e4a90 */
static ControlObject *s_apTab[3];                     /* 0x2e4a98 */
static ControlObject *s_pMenuGroup;                   /* 0x2e4ab0 the buttons below the list */
static ControlObject *s_pInfoGroup;                   /* 0x2e4ab8 */
static ControlObject *s_pEquipGroup;                  /* 0x2e4ac0 */
static ControlObject *s_pEquipItemGroup;              /* 0x2e4ac8 */
static ControlObject *s_pSkillGroup;                  /* 0x2e4ad0 */
static ControlObject *s_pSkillScroll;                 /* 0x2e4ad8 */
static ControlObject *s_pSkillIconGroup;              /* 0x2e4ae0 */
static ControlObject *s_pSub;                         /* 0x2e4ae8 */
static CHAR          *s_apChar[UIMERCENARY_COUNT];    /* 0x2e4af0 */
static UI_BUTTON_GRAPH s_Graph;                       /* 0x2e4b80 */
static UI_BUTTON_NODE *s_pListReturn;                 /* 0x2e4b98 where the cursor was in the list */
static uint8_t        s_nSelected;                    /* 0x2e4ba0 in s_apChar */
static ControlObject *s_pExcludeButton;               /* 0x2e4ba8 */
static ControlObject *s_pDischargeButton;             /* 0x2e4bb0 */
static ControlObject *s_pIncludeButton;               /* 0x2e4bb8 */
static uint8_t        s_nPage;                        /* 0x2e4bc0 */
static ControlObject *s_pWithdrawButton;              /* 0x2e4bc8 */
static uint8_t        s_nCursorState = UIMERC_CURSOR_LIST; /* 0x2d72c0 */

static void UIMerc_InitGraph(void);
static void UIMerc_OnEnterMercElemNode(UI_BUTTON_NODE *pNode);
static void UIMerc_BackToMerc(void);

static MERCENARYSLOT *UIMercenary_GetSlot(int nIndex) /* inlined, name invented */
{
    return &MERCENARYSYSTEM_pSlotList[nIndex + 1];
}

/* ---- which part is on --------------------------------------------------------------- */

/* 0x160600 size 136 */
static void UIMercenary_ResetActiveControl(int64_t nState)
{
    ControlObject_SetActive(s_pInfoGroup, nState == UIMERCENARY_INFO);
    ControlObject_SetActive(s_pEquipGroup, nState == UIMERCENARY_EQUIP);
    ControlObject_SetActive(s_pSkillGroup, nState == UIMERCENARY_SKILL);
    ControlObject_SetActive(s_pSub, 0);
    ControlObject_SetShow(s_pSub, 0);
}

/* 0x1605ec size 20 */
static void UIMercenary_SetState(int nState)
{
    s_nState = (uint8_t)nState;
    UIMercenary_ResetActiveControl(nState);
}

/* 0x160688 size 12 */
uint8_t UIMercenary_GetState(void)
{
    return s_nState;
}

/* 0x161a54 size 12 */
void UIMercenary_SetSceneSubControl(ControlObject *pSub)
{
    s_pSub = pSub;
}

/* 0x161a60 size 80 */
void UIMercenary_SetSubControl(int64_t nState)
{
    UIDesc_ResetParentControl();
    if (nState == UIMERCENARY_EQUIP)
        UIDesc_CreateControl(s_pSub, UIDESC_ITEM);
    else if (nState == UIMERCENARY_SKILL)
        UIDesc_CreateControl(s_pSub, UIDESC_SKILL_BOX);
}

/* ---- the characters -------------------------------------------------------------------- */

/* 0x161ab0 size 184: from the pool or the saved game */
void UIMercenary_CreateList(void)
{
    int i;

    for (i = 0; i < UIMERCENARY_COUNT; i++) {
        MERCENARYSLOT *pSlot = UIMercenary_GetSlot(i);

        s_apChar[i] = NULL;
        if (!(pSlot->nFlags & MERCENARYSLOT_USED))
            continue;
        s_apChar[i] = SAVE_LoadCharacterEx(GAMEINFO_nActiveSlot, i + 1);
        if (s_apChar[i] != NULL && pSlot->nExperience > 0) {
            CHAR_AddExperience(s_apChar[i], pSlot->nExperience, 0);
            pSlot->nExperience = 0;
        }
    }
}

/* 0x161b68 size 292 */
void UIMercenary_DestroyList(void)
{
    memset(s_apChar, 0, sizeof s_apChar);
}

/* 0x161e28 size 24 */
CHAR *UIMercenary_GetSelectedCharList(void)
{
    return s_apChar[s_nSelected];
}

/* ---- the buttons below the list ---------------------------------------------------------- */

/* 0x161e40 size 44 */
static void UIMercenary_ResetListMenuGroup(void)
{
    ControlObject_DeleteChild(s_pMenuGroup);
    s_aMenuNode[0].pControl = NULL;
    s_aMenuNode[1].pControl = NULL;
}

/* 0x162288 size 212 */
static void UIMercenary_SetListMenuRect(void)
{
    int i;

    for (i = 0; i < ControlObject_GetCount(s_pMenuGroup); i++)
        ControlObject_SetRect(ControlObject_GetChild(s_pMenuGroup, (unsigned)i), i == 0 ? 0 : 0xca, 0, 0xc5, 0x34);
}

/* 0x1620a4 size 316 */
static void UIMercenary_DrawListMenuButton(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nImage = (int)UI_GetButtonImgGroup(ControlButton_GetDrawID(pControl));
    const int nLoc = (int)ControlButton_GetDrawSubID(pControl);
    const int x = (int)rect.nX - 14;
    const int y = (int)rect.nY - 13;

    if (ControlObject_GetActive(pControl) != CONTROL_ACTIVE_ON) {
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc), GRPX_ALIGN_LEFT, 1, 0x28);
        return;
    }
    MENU_DrawLoc(nImage, nLoc, x, y, GRPX_ALIGN_LEFT, 1);
    if (MENU_IsPressed(pControl))
        MENU_DrawLoc((int)UI_GetButtonImgGroup(0), 0, x, y, GRPX_ALIGN_LEFT, 2);
}

static void UIMercenary_AddListMenuButton(ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute,
                                          int nSubID) /* inlined, name invented */
{
    UIGameMenu_AddButtonToGroup(s_pMenuGroup, ppButton, fpExecute);
    ControlButton_SetDrawType(*ppButton, 5);
    ControlButton_SetDrawProc(*ppButton, UIMercenary_DrawListMenuButton);
    ControlButton_SetDrawID(*ppButton, 0);
    ControlButton_SetDrawSubID(*ppButton, nSubID);
}

static int64_t UIMercenary_ButtonIncludeExe(ControlObject *pControl);
static int64_t UIMercenary_ButtonExcludeExe(ControlObject *pControl);
static int64_t UIMercenary_ButtonDischargeExe(ControlObject *pControl);

/* 0x161e6c size 424: nobody in the party can be discharged */
static void UIMercenary_SetListMenuButton(int64_t nIndex)
{
    const int bParty = CHAR_GetPartyIndex(s_apChar[nIndex]) != -1;
    ControlObject **ppFirst = bParty ? &s_pExcludeButton : &s_pIncludeButton;

    UIMercenary_AddListMenuButton(ppFirst, bParty ? UIMercenary_ButtonExcludeExe : UIMercenary_ButtonIncludeExe,
                                  bParty ? 4 : 3);
    UIMercenary_AddListMenuButton(&s_pDischargeButton, UIMercenary_ButtonDischargeExe, 1);
    if (bParty)
        ControlObject_SetActive(s_pDischargeButton, 0);
    s_aMenuNode[0].pControl = *ppFirst;
    s_aMenuNode[1].pControl = s_pDischargeButton;
    UIMercenary_SetListMenuRect();
}

/* 0x162014 size 144 */
static int64_t UIMercenary_ButtonExcludeExe(ControlObject *pControl)
{
    CHAR *pChar = s_apChar[s_nSelected];

    (void)pControl;
    SOUNDSYSTEM_Play(2);
    if (pChar->nState == CHAR_STATE_DEAD) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_DEAD_EXCLUDE, UIPOPUPMSG_BANNER, NULL, 0);
    } else if (MERCENARYSYSTEM_ExcludeParty(pChar)) {
        UIMercenary_ResetListMenuGroup();
        UIMercenary_SetListMenuButton(s_nSelected);
        PARTY_SetDefaultMenuIndex();
    }
    return CONTROL_HANDLED;
}

/* 0x162220 size 104 */
static int64_t UIMercenary_ButtonIncludeExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    if (MERCENARYSYSTEM_IncludeParty(s_apChar[s_nSelected])) {
        UIMercenary_ResetListMenuGroup();
        UIMercenary_SetListMenuButton(s_nSelected);
    }
    return CONTROL_HANDLED;
}

/* 0x161c8c size 260 */
static void UIMercenary_ReleaseListIndex(intptr_t nIndex)
{
    MERCENARYSLOT *pSlot = UIMercenary_GetSlot((int)nIndex);

    pSlot->nGroupSkill1 = -1;
    pSlot->nGroupSkill2 = -1;
    pSlot->nFlags &= ~(MERCENARYSLOT_USED | MERCENARYSLOT_FLAG_2);
    CHARSYSTEM_Free(s_apChar[nIndex]);
    s_apChar[nIndex] = NULL;
    UIMercenary_ResetListMenuGroup();
    UIMercenary_SetState(UIMERCENARY_NONE);
    if (KEY_usingInputCategory == 0) {
        s_Graph.pCurrent = &s_aListNode[0];
        s_pListReturn = NULL;
        UIMerc_OnEnterMercElemNode(s_Graph.pCurrent);
    }
}

/* 0x1621e0 size 64 */
static int64_t UIMercenary_ButtonDischargeExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_DISCHARGE, 0, UIPOPUPMSG_BANNER, UIMercenary_ReleaseListIndex,
                                       NULL, s_nSelected);
    return CONTROL_HANDLED;
}

/* ---- the list ---------------------------------------------------------------------------------- */

/* 0x160c44 size 184 */
static int64_t UIMercenary_ButtonPageExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(1);
    s_nPage = !(s_nPage & 1);
    ControlObject_DeleteCursor(s_pListGroup);
    UIMercenary_ResetListMenuGroup();
    UIMercenary_SetState(UIMERCENARY_NONE);
    return CONTROL_HANDLED;
}

/* 0x160cfc size 152 */
static void UIMercenary_DrawPageButton(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    MENU_DrawLoc(IMAGE_LIST_CLASS, 0x1e + s_nPage, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
}

/* 0x160d94 size 428 */
static int64_t UIMercenary_ButtonListExe(ControlObject *pControl)
{
    const int nIndex = s_nPage * UIMERCENARY_PAGE_SIZE + (int)UI_GetChildIndex(pControl, s_pListGroup);
    const uint8_t nFlags = UIMercenary_GetSlot(nIndex)->nFlags;

    SOUNDSYSTEM_Play(2);
    UIMercenary_ResetListMenuGroup();
    if (!(nFlags & MERCENARYSLOT_FLAG_4))
        return CONTROL_HANDLED; /* PORT: opened the shop to buy the place */
    if ((nFlags & MERCENARYSLOT_USED) && s_apChar[nIndex] != NULL) { /* PORT: second check */
        s_nSelected = (uint8_t)nIndex;
        UIMercenary_SetListMenuButton(nIndex);
        UIMercenary_SetState(UIMERCENARY_INFO);
    } else {
        UIMercenary_SetState(UIMERCENARY_NONE);
    }
    return CONTROL_HANDLED;
}

/* 0x160f40 size 492 */
static void UIMercenary_DrawListButton(ControlObject *pControl)
{
    static const uint8_t aClassLoc[CHAR_CLASS_COUNT] = { 0x14, 0x15, 0x16, 0x18, 0x19, 0x1a };
    const int nIndex = s_nPage * UIMERCENARY_PAGE_SIZE + (int)UI_GetChildIndex(pControl, s_pListGroup);
    const MERCENARYSLOT *pSlot = UIMercenary_GetSlot(nIndex);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    const int nFace = (int)rect.nH - 4; /* PORT */
    const CHAR *pChar = s_apChar[nIndex];

    MENU_DrawLoc(IMAGE_LIST_FRAME, 0xe, x, y, GRPX_ALIGN_LEFT, 1);
    if (!(pSlot->nFlags & MERCENARYSLOT_FLAG_4)) /* a lock */
        GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_LIST_FRAME), x + 0x1c, y + 0xd, IMGSYS_GetLoc(IMAGE_LIST_FRAME, 0xc),
                      GRPX_ALIGN_LEFT, 1, MENU_IsPressed(pControl) ? 0 : 0x28);
    else if (!(pSlot->nFlags & MERCENARYSLOT_USED))
        MENU_DrawLoc(IMAGE_LIST_FRAME, 0xd, x, y, GRPX_ALIGN_LEFT, 1);
    else if (pChar != NULL && HEROFACE_DrawMember(pChar, x + ((int)rect.nW - nFace) / 2, y + 4, nFace, 0,
                                                  pChar->nState == CHAR_STATE_DEAD, 0))
        ; /* PORT: everybody's own head, not one for each class */
    else if (pSlot->nClass < CHAR_CLASS_COUNT) /* PORT: check */
        MENU_DrawLoc(IMAGE_LIST_CLASS, aClassLoc[pSlot->nClass], x, y, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_LIST_FRAME, 0, x - 7, y - 7, GRPX_ALIGN_LEFT, 1);
}

/* ---- the equipment ------------------------------------------------------------------------------ */

/* 0xb34c0 */
static const uint8_t s_aEquipSlot[CHAR_EQUIP_COUNT] = { 0, 7, 8, 9, 3, 2, 5, 6, 1, 4 };

/* 0x16235c size 148 */
static void UIMercenary_UpdateCharEquip(void)
{
    int i;

    for (i = 0; i < ControlObject_GetCount(s_pEquipItemGroup) && i < CHAR_EQUIP_COUNT; i++)
        ControlItem_SetItem(ControlObject_GetChild(s_pEquipItemGroup, (unsigned)i),
                            CHAR_GetEquipItem(s_apChar[s_nSelected], s_aEquipSlot[i]));
}

/* 0x163344 size 156 */
static int64_t UIMercenary_ButtonWithdrawExe(ControlObject *pControl)
{
    CHAR *pChar = s_apChar[s_nSelected];
    const ControlObject *pCursor = ControlObject_GetCursor(s_pEquipItemGroup);
    ITEM *pItem = pCursor == NULL ? NULL : ControlItem_GetItem(pCursor); /* PORT: check */
    int nSlot;

    (void)pControl;
    if (pItem == NULL)
        return CONTROL_HANDLED;
    nSlot = CHAR_FindSlotInEquip(pChar, pItem);
    if (nSlot < 0)
        return CONTROL_HANDLED;
    if (!INVEN_SaveItem(pItem)) {
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_BAG_FULL, UIPOPUPMSG_BANNER, NULL, 0);
        return CONTROL_HANDLED;
    }
    CHAR_ResetEquipItem(pChar, nSlot);
    UIMercenary_UpdateCharEquip();
    UIDesc_SetOff();
    return CONTROL_HANDLED;
}

/* 0x1612ec size 240 */
static int64_t UIMercenary_CharEquipControlEventProc(ControlObject *pControl, int64_t nEvent,
                                                     const TOUCHPOINT *pPoint, void *pParam)
{
    ITEM *pItem;

    (void)pPoint;
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        if (KEY_usingInputCategory != 0)
            return CONTROL_HANDLED;
        break;
    case CONTROL_EVENT_FOCUS:
        if (KEY_usingInputCategory == 0) {
            UIDesc_SetOff();
            return CONTROL_HANDLED;
        }
        break;
    case CONTROL_EVENT_RELEASE:
    case CONTROL_EVENT_UNFOCUS:
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
    pItem = ControlItem_GetItem(pControl);
    if (pItem == NULL) {
        UIDesc_SetOff();
        return CONTROL_HANDLED;
    }
    UIDesc_MakeItem(pItem, s_apChar[s_nSelected]);
    UIDesc_SetMercenaryMenuDescControlRect();
    UIDesc_ResetMenuGroup();
    UIDesc_AddMenuButton(&s_pWithdrawButton, UIMercenary_ButtonWithdrawExe, 1);
    ControlButton_SetDrawID(s_pWithdrawButton, 0);
    ControlButton_SetDrawSubID(s_pWithdrawButton, 0xc);
    s_DescNode.pControl = s_pWithdrawButton;
    UIDesc_SetMenuButtonRect();
    return CONTROL_HANDLED;
}

/* ---- the skills ---------------------------------------------------------------------------------- */

static SKILLINFO *UIMercenary_InitSkillInfo(int nSkill) /* inlined, name invented */
{
    SKILLINFO *pInfo = ControlSkill_GetSkillInfo(ControlObject_GetChild(s_pSkillIconGroup, (unsigned)nSkill));

    SKILLINFO_Initialize(pInfo);
    return pInfo;
}

/* 0x1623f0 size 584 */
static void UIMercenary_MakeSkillInfo(CHAR *pChar)
{
    int i, nFound = 0;

    for (i = 0; i < SKILLTRAINBASE_nRecordCount && nFound < CLASS_SKILLS; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        SKILLINFO *pInfo;
        const ACT *pAct;

        if (pTrain->nClass != pChar->nClass)
            continue;
        nFound++;
        pInfo = UIMercenary_InitSkillInfo(pTrain->nSlot);
        if (!CHAR_IsSkillOpen(pChar, pTrain->nSlot))
            continue;
        pInfo->nActID = pTrain->nActID;
        pInfo->nFlags |= SKILLINFO_VALID;
        pAct = CHAR_FindAction(pChar, pTrain->nActID);
        if (pAct != NULL)
            pInfo->nFlags |= SKILLINFO_LEARNED;
        pInfo->nLevel = pAct != NULL ? pAct->nLevel : 0;
        if (pChar == PLAYER_pMainPlayer) { /* never: the hero is not in the list */
            if (pInfo->nLevel >= pTrain->nMaxLevel)
                pInfo->nFlags |= SKILLINFO_MAXED;
        } else {
            pInfo->nMaxLevel = (uint8_t)CHAR_GetActMaxLevel(pChar, pTrain->nActID);
            pInfo->nNextLevel =
                (uint8_t)MERCENARYSYSTEM_CheckLevelForNextSkillLevel(pChar, pTrain->nActID, pInfo->nLevel);
            if (pInfo->nLevel >= pInfo->nMaxLevel)
                pInfo->nFlags |= SKILLINFO_MAXED;
        }
    }
    if (pChar->nMercenarySlot >= 0 && pChar->nMercenarySlot < MERCENARYSYSTEM_nSlotCount) {
        const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot];

        for (i = 0; i < 2; i++) {
            SKILLINFO *pInfo = UIMercenary_InitSkillInfo(CLASS_SKILLS + i);
            const int nActID = i == 0 ? pSlot->nGroupSkill1 : pSlot->nGroupSkill2;

            if (nActID >= 0) {
                pInfo->nActID = (uint16_t)nActID;
                pInfo->nFlags |= SKILLINFO_VALID | SKILLINFO_LEARNED;
            }
        }
    }
}

/* 0x16179c size 96 */
static int64_t UIMercenary_SkillExe(ControlObject *pControl)
{
    SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pControl);

    if (pInfo->nFlags & SKILLINFO_VALID) {
        SOUNDSYSTEM_Play(2);
        UIDesc_MakeSkill(pInfo, s_apChar[s_nSelected]);
        UIDesc_SetMercenaryMenuDescControlRect();
        UIDesc_ResetMenuGroup();
    } else {
        UIDesc_SetOff();
    }
    return CONTROL_HANDLED;
}

static int UIMercenary_IsGroupSkill(const SKILLINFO *pInfo) /* inlined, name invented */
{
    return ACTDATABASE_GET(pInfo->nActID)->nMercenaryGroupSkill >= 0;
}

/* 0x1617fc size 600 */
static void UIMercenary_DrawSkillIcon(ControlObject *pControl)
{
    static const uint8_t aLevelLoc[] = { 24, 29, 30, 34, 35, 40, 43, 44, 45 }; /* 0xb34f2 */
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pControl);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    const int bValid = pInfo != NULL && (pInfo->nFlags & SKILLINFO_VALID);
    const int bLearned = bValid && (pInfo->nFlags & SKILLINFO_LEARNED);

    if (bValid) {
        const int nIcon = ACTDATABASE_GET(pInfo->nActID)->nIcon;

        MENU_DrawLoc(CONVERTSKILL_GetIconGroup(nIcon), CONVERTSKILL_GetIconIndex(nIcon), x, y, GRPX_ALIGN_LEFT, 1);
    }
    if (!bLearned)
        MENU_DrawLoc(IMAGE_LIST_FRAME, 0xb, x, y, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE_LIST_FRAME, 0x12, x - 9, y - 9, GRPX_ALIGN_LEFT, 1);
    if (bLearned && !UIMercenary_IsGroupSkill(pInfo)) {
        MENU_DrawLoc(IMAGE_LIST_FRAME, 0xf, x + 0x39, y + 0x33, GRPX_ALIGN_LEFT, 1);
        if (pInfo->nLevel < sizeof aLevelLoc) /* PORT: check */
            MENU_DrawLoc(IMAGE_FRAME, aLevelLoc[pInfo->nLevel], x + 0x3f, y + 0x39, GRPX_ALIGN_LEFT, 1);
    }
}

/* 0x1613dc size 960 */
static void UIMercenary_SkillScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    static const int16_t anHeight[4] = { 0x1e7, 0x18d, 0x1e7, 0xd9 };
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pSkillIconGroup);
    const UIRECT view = ControlObject_GetAbsoluteRect(pControl);
    const ControlObject *pCursor = ControlObject_GetCursor(s_pSkillIconGroup);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    int i;

    (void)nPosition;
    for (i = 0; i < 4; i++) /* the names of the columns */
        MENU_DrawLoc((int)UI_GetButtonImgGroup(0), 0x14 + i, x + 1 + i * 0x5b, y, GRPX_ALIGN_LEFT, 1);
    for (i = 0; i < 4; i++) {
        /* PORT: ends at the bottom of the view; SGL_grpFillRect clips what sticks out
         * at both ends only at one, and the stripes went on below the frame */
        const int nTop = y + 0x27;
        int nBottom = nTop + anHeight[i];

        if (nBottom > view.nY + view.nH)
            nBottom = (int)(view.nY + view.nH);
        GRPX_FillRectRGBAlpha(x + 0x13 + i * 0x5b, nTop, 0x25, nBottom - nTop, 0x6f, 0x6f, 0x6f, 0x1e);
    }
    for (i = 0; i < SKILL_COUNT; i++)
        ControlSkill_Draw(ControlObject_GetChild(s_pSkillIconGroup, (unsigned)i));
    if (pCursor != NULL) {
        const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pCursor);
        const UIRECT cursor = ControlObject_GetAbsoluteRect(pCursor);
        const int bPlate = pInfo->nFlags >= (SKILLINFO_VALID | SKILLINFO_LEARNED) && !UIMercenary_IsGroupSkill(pInfo);

        MENU_DrawLoc(IMAGE_LIST_FRAME, bPlate ? 0x11 : 0x14, (int)cursor.nX - 14, (int)cursor.nY - 14,
                     GRPX_ALIGN_LEFT, 2);
    }
}

/* ---- the tabs ------------------------------------------------------------------------------------ */

/* 0x16112c size 448 */
static int64_t UIMercenary_ButtonTabExe(ControlObject *pControl)
{
    const int64_t nTab = UI_GetChildIndex(pControl, s_pTabGroup);

    UIDesc_SetOff();
    if (s_nState == UIMERCENARY_NONE || nTab == s_nState)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(1);
    if (nTab == UIMERCENARY_SKILL) {
        UIMercenary_SetState(UIMERCENARY_SKILL);
        UIMercenary_MakeSkillInfo(s_apChar[s_nSelected]);
        ControlScroll_ResetResultPoint(s_pSkillScroll);
        UIDesc_ResetParentControl();
        UIDesc_CreateControl(s_pSub, UIDESC_SKILL_BOX);
        ControlObject_DeleteCursor(s_pSkillIconGroup);
    } else if (nTab == UIMERCENARY_EQUIP) {
        UIMercenary_SetState(UIMERCENARY_EQUIP);
        UIMercenary_UpdateCharEquip();
        UIDesc_ResetParentControl();
        UIDesc_CreateControl(s_pSub, UIDESC_ITEM);
        ControlObject_DeleteCursor(s_pEquipItemGroup);
    } else if (nTab == UIMERCENARY_INFO) {
        UIMercenary_SetState(UIMERCENARY_INFO);
    }
    return CONTROL_HANDLED;
}

/* ---- controls --------------------------------------------------------------------------------------- */

static void UIMercenary_CreateSkills(void) /* the end of CreateMain, name invented */
{
    /* columns of 6, 3, 6 and 2 icons */
    static const uint8_t aColumn[SKILL_COUNT] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3 };
    int64_t y = 0;
    int i;

    s_pSkillScroll = ControlScroll_Create(s_pSkillGroup, CONTROLSCROLL_VERTICAL, UIMercenary_SkillScrollDraw);
    ControlObject_SetRect(s_pSkillScroll, 0x15, 0x12, 0x176, SKILL_VIEW);
    ControlScroll_SetOption(s_pSkillScroll, SKILL_CONTENT, 0x2c);
    ControlScroll_SetMinVariation(s_pSkillScroll, 12);
    ControlScroll_SetBarData(s_pSkillScroll, 0x174, 2, 0x186);
    ControlScroll_SetBarDrawType(s_pSkillScroll, 0, 0);
    s_pSkillIconGroup = UI_CreateGroupBaseControl(s_pSkillScroll, 10, 0, 0x16c, SKILL_CONTENT);
    for (i = 0; i < SKILL_COUNT; i++) {
        ControlObject *pSkill;

        if (i == 0 || aColumn[i] != aColumn[i - 1])
            y = 0x14;
        pSkill = ControlSkill_Create(s_pSkillIconGroup, aColumn[i] * 0x5b, y, UIMercenary_SkillExe);
        ControlSkill_SetDrawProc(pSkill, UIMercenary_DrawSkillIcon);
        ControlSkill_SetScrollControl(pSkill, s_pSkillScroll);
        s_aSkillNode[i].pControl = pSkill;
        y += aColumn[i] % 2 == 0 ? 0x59 : 0xb2;
    }
    ControlScroll_SetTargetGroup(s_pSkillScroll, s_pSkillIconGroup);
}

/* 0x160694 size 1456 */
void UIMercenary_CreateMain(ControlObject *pMain)
{
    /* 0xb3498, in the picture of the character screen */
    static const int16_t aEquipPoint[CHAR_EQUIP_COUNT][2] = { { 214, 160 }, { 297, 160 }, { 131, 201 }, { 380, 201 },
                                                              { 131, 284 }, { 380, 284 }, { 131, 367 }, { 380, 367 },
                                                              { 214, 409 }, { 297, 409 } };
    int i;

    s_pMain = pMain;
    s_pPageButton = ControlButton_Create(pMain, UIMercenary_ButtonPageExe);
    ControlObject_SetControlEventCallType(s_pPageButton, CONTROL_CALL_ON_PRESS);
    ControlObject_SetRect(s_pPageButton, 9, -4, 0x38, 0x38);
    ControlButton_SetDrawType(s_pPageButton, 5);
    ControlButton_SetDrawProc(s_pPageButton, UIMercenary_DrawPageButton);
    s_PageNode.pControl = s_pPageButton;
    s_DescNode.pControl = NULL;
    s_aMenuNode[0].pControl = NULL;
    s_aMenuNode[1].pControl = NULL;

    s_pListGroup = UI_CreateGroupBaseControl(pMain, 0x46, 5, 0, 0);
    for (i = 0; i < UIMERCENARY_PAGE_SIZE; i++) {
        ControlObject *pButton = ControlButton_Create(s_pListGroup, UIMercenary_ButtonListExe);

        ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_PRESS);
        ControlObject_SetRect(pButton, i % 3 * 0x88, i / 3 * 0x7b, 0x7f, 0x72);
        ControlButton_SetDrawType(pButton, 5);
        ControlButton_SetDrawProc(pButton, UIMercenary_DrawListButton);
        s_apListButton[i] = pButton;
        s_aListNode[i].pControl = pButton;
    }

    s_pTabGroup = UI_CreateGroupBaseControl(pMain, 0x372, 0x29, 0x32, 0);
    for (i = 0; i < 3; i++) {
        s_apTab[i] = ControlButton_Create(s_pTabGroup, UIMercenary_ButtonTabExe);
        ControlObject_SetControlEventCallType(s_apTab[i], CONTROL_CALL_ON_PRESS);
        ControlObject_SetRect(s_apTab[i], 0, i * 0x75, 0x32, 0x72);
        s_aTabNode[i].pControl = s_apTab[i];
    }
    s_pMenuGroup = UI_CreateGroupBaseControl(pMain, 0x46, 0x176, 399, 0x34);
    s_pInfoGroup = UI_CreateGroupBaseControl(pMain, 0x1e2, 0, 0x199, 0x1af);
    s_pEquipGroup = UI_CreateGroupBaseControl(pMain, 0x1e2, 0, 0x199, 0x1af);
    s_pEquipItemGroup = UI_CreateGroupBaseControl(s_pEquipGroup, 0, 0, 0x199, 0x1af);
    for (i = 0; i < CHAR_EQUIP_COUNT; i++)
        s_aEquipNode[i].pControl =
            SHOPUI_CreateItem(s_pEquipItemGroup, aEquipPoint[i][0] - 0x55, aEquipPoint[i][1] - 0x85,
                              UIMercenary_CharEquipControlEventProc);
    s_pSkillGroup = UI_CreateGroupBaseControl(pMain, 0x1e2, 0, 0x199, 0x1af);
    UIMercenary_CreateSkills();
}

/* 0x162638 size 284 */
void UIMercenary_Enter(void)
{
    s_nPage = 0;
    UIMercenary_CreateList();
    UIMercenary_SetState(UIMERCENARY_NONE);
    UIDesc_FreeParentControl();
    UIMerc_InitGraph();
}

/* 0x162754 size 104 */
void UIMercenary_Process(void)
{
    if (s_nState == UIMERCENARY_SKILL) {
        ControlScroll_Process(s_pSkillScroll);
        if (ControlScroll_IsRun(s_pSkillScroll) && UIDesc_IsOn())
            UIDesc_SetOff();
    } else if (s_nState != UIMERCENARY_EQUIP) {
        return;
    }
    UIDesc_Process();
}

/* ---- drawing ------------------------------------------------------------------------------------------ */

/* Label, value of value, a bar and the percentage (inlined, name invented) */
static void UIMercenary_DrawBar(int x, int y, int nSymbol, int nKind, int64_t nValue, int64_t nMax)
{
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText), x + 0x4f, y + 0x15,
                            GRPX_ALIGN_RIGHT, 0);
    MENU_DrawLoc(IMAGE_FRAME, 0x32, x + 0x53, y + 0xf, GRPX_ALIGN_LEFT, 1);
    CharacterInfo_DrawInfoValue(x + 0xcc, y, nValue, nMax);
    UIGameMenu_DrawCharacterInfoValueBar(x + 0x5d, y + 0x1b, 0xdf, nKind, nValue, nMax);
    CharacterInfo_DrawInfoValuePercent(x + 0x147, y + 0x15, nValue, nMax);
}

static void UIMercenary_DrawInfo(void) /* part of Draw, name invented */
{
    CHAR *pChar = s_apChar[s_nSelected];
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pInfoGroup);
    const int x = (int)rect.nX;
    const int y = (int)rect.nY;
    const int nCenter = x + (int)rect.nW / 2;
    char szLevel[32];
    int i;

    UI_DrawBorderRect(x, y, rect.nW, rect.nH);
    SHOPUI_SetTextColor();
    snprintf(szLevel, sizeof szLevel, "Lv. %d", pChar->nLevel);
    GRPX_DrawStringWithFont(szLevel, nCenter, y + 0x19, GRPX_ALIGN_CENTER, 0);
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText), nCenter, y + 0x32,
                            GRPX_ALIGN_CENTER, 0);
    GRPX_DrawStringWithFont(CHAR_GetName(pChar), nCenter, y + 0x52, GRPX_ALIGN_CENTER, 2);
    UI_FillRoundRect(x + 0x22, y + 0x88, 0x155, 0x65, 0x32);
    for (i = 0; i < CHAR_STAT_COUNT; i++) { /* two columns */
        const int nX = x + 0x3e + i % 2 * 0xaa;
        const int nY = y + 0x92 + i / 2 * 0x1c;

        SHOPUI_SetTextColor();
        GRPX_DrawStringWithFont(MEMORYTEXT_GetText(STATUSINFOBASE_GET(i)->nNameText), nX, nY, GRPX_ALIGN_LEFT, 1);
        GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
        UIPorting_DrawNumber(CHAR_GetStat(pChar, i), nX + 0x6e, nY, 1, 1);
    }
    UIMercenary_DrawBar(x, y + 0x102, SYMBOL_LIFE, 0, pChar->nLife, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP));
    UIMercenary_DrawBar(x, y + 0x12e, SYMBOL_MANA, 1, pChar->nMana, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP));
    UIMercenary_DrawBar(x, y + 0x15a, SYMBOL_EXPERIENCE, 2, CHAR_GetExperience(pChar),
                        CHAR_GetNextExperience(pChar));
}

static void UIMercenary_DrawEquip(void) /* part of Draw, name invented */
{
    static const uint8_t aEmptyLoc[CHAR_EQUIP_COUNT] = { 2, 3, 4, 4, 7, 8, 5, 6, 9, 10 }; /* 0xb34e8 */
    const CHAR *pChar = s_apChar[s_nSelected];
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pEquipGroup);
    char szLevel[64];
    int i;

    UIEquip_DrawEquipBackground((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, 0);
    for (i = 0; i < CHAR_EQUIP_COUNT; i++) {
        ControlObject *pItem = ControlObject_GetChild(s_pEquipItemGroup, (unsigned)i);
        const UIRECT item = ControlObject_GetAbsoluteRect(pItem);

        MENU_DrawLoc(IMAGE_FRAME, 0x29, (int)item.nX, (int)item.nY, GRPX_ALIGN_LEFT, 1);
        ControlItem_Draw(pItem);
        if (ControlItem_GetItem(pItem) == NULL)
            MENU_DrawLoc(IMAGE_LIST_FRAME, aEmptyLoc[i], (int)item.nX + 13, (int)item.nY + 13, GRPX_ALIGN_LEFT, 1);
    }
    if (ControlObject_GetCursor(s_pEquipItemGroup) != NULL)
        SHOPUI_DrawItemCursor(ControlObject_GetCursor(s_pEquipItemGroup));
    UI_DrawTextBackground((int)rect.nX + 0x2e, (int)rect.nY + 0x170, 0x143);
    snprintf(szLevel, sizeof szLevel, "Lv. %d %s", pChar->nLevel,
             MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText));
    SHOPUI_SetTextColor();
    GRPX_DrawStringWithFont(szLevel, (int)rect.nX + (int)rect.nW / 2, (int)rect.nY + 0x177, GRPX_ALIGN_CENTER, 0);
}

static void UIMercenary_DrawTab(int nTab, int nAlpha) /* inlined, name invented */
{
    static const uint8_t aLoc[3] = { 2, 5, 13 }; /* 0xb34d0 */
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_apTab[nTab]);
    const int nImage = (int)UI_GetButtonImgGroup(0);

    GRPX_DrawPart(IMGSYS_GetGroup(nImage), (int)rect.nX, (int)rect.nY - 8, IMGSYS_GetLoc(nImage, aLoc[nTab]),
                  GRPX_ALIGN_LEFT, 1, nAlpha);
}

/* 0x1627bc size 2788 */
void UIMercenary_Draw(void)
{
    UIRECT rect;
    int i;

    ControlButton_Draw(s_pPageButton);
    for (i = 0; i < UIMERCENARY_PAGE_SIZE; i++)
        ControlButton_Draw(s_apListButton[i]);
    if (ControlObject_GetCursor(s_pListGroup) != NULL) {
        rect = ControlObject_GetAbsoluteRect(ControlObject_GetCursor(s_pListGroup));
        MENU_DrawLoc(IMAGE_LIST_FRAME, 1, (int)rect.nX - 7, (int)rect.nY - 7, GRPX_ALIGN_LEFT, 2);
    }
    for (i = 0; i < UIMERCENARY_PAGE_SIZE; i++) { /* a mark on the members of the party */
        const CHAR *pChar = s_apChar[s_nPage * UIMERCENARY_PAGE_SIZE + i];

        if (pChar != NULL && CHAR_GetPartyIndex(pChar) != -1) {
            rect = ControlObject_GetAbsoluteRect(s_apListButton[i]);
            MENU_DrawLoc(IMAGE_LIST_CLASS, 0x1b, (int)rect.nX + 0x44, (int)rect.nY + 0x36, GRPX_ALIGN_LEFT, 1);
        }
    }
    for (i = 0; i < ControlObject_GetCount(s_pMenuGroup); i++)
        ControlButton_Draw(ControlObject_GetChild(s_pMenuGroup, (unsigned)i));

    for (i = 2; i >= 0; i--) {
        if (i != s_nState)
            UIMercenary_DrawTab(i, 0x28);
    }
    if (s_nState == UIMERCENARY_INFO) {
        UIMercenary_DrawInfo();
    } else if (s_nState == UIMERCENARY_EQUIP) {
        UIMercenary_DrawEquip();
    } else if (s_nState == UIMERCENARY_SKILL) {
        rect = ControlObject_GetAbsoluteRect(s_pSkillGroup);
        UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
        ControlScroll_Draw(s_pSkillScroll);
    } else {
        rect = ControlObject_GetAbsoluteRect(s_pMain);
        UI_DrawBorderRect((int)rect.nX + 0x1e2, (int)rect.nY, 0x199, 0x1af);
    }
    if (s_nState < UIMERCENARY_NONE)
        UIMercenary_DrawTab(s_nState, 0);
    if (s_nState == UIMERCENARY_EQUIP || s_nState == UIMERCENARY_SKILL)
        UIDesc_Draw();
}

/* ---- arrow keys -------------------------------------------------------------------------------------- */

/* 0x161d90 size 152 */
static void UIMerc_OnEnterMercElemNode(UI_BUTTON_NODE *pNode)
{
    if (pNode == NULL || pNode->pControl == NULL)
        return;
    SHOPUI_OnEnterNode(pNode);
    if (s_nCursorState == UIMERC_CURSOR_SKILL) {
        SHOPUI_AdjustScrollPosition(s_pSkillScroll, pNode->pControl);
        UI_BUTTON_NODE_ReleaseNode(pNode); /* opens the description */
    }
}

typedef struct LINK { /* two nodes, name invented */
    uint8_t nFrom, nTo;
} LINK;

static void UIMerc_Link(UI_BUTTON_NODE *pNode, const LINK *pLink, int nCount, int bUpDown) /* name invented */
{
    int i;

    for (i = 0; i < nCount; i++) {
        if (bUpDown)
            UI_BUTTON_NODE_LinkNodeUpDown(&pNode[pLink[i].nFrom], &pNode[pLink[i].nTo]);
        else
            UI_BUTTON_NODE_LinkNodeLeftRight(&pNode[pLink[i].nFrom], &pNode[pLink[i].nTo]);
    }
}

#define LINKS(a) a, (int)(sizeof(a) / sizeof((a)[0]))

/* 0x163d10 size 868 */
static void UIMerc_InitGraph(void)
{
    static const LINK aEquipLeftRight[] = { { 2, 0 }, { 0, 1 }, { 1, 3 }, { 3, 2 }, { 6, 8 },
                                            { 8, 9 }, { 9, 7 }, { 7, 6 }, { 5, 4 }, { 4, 5 } };
    static const LINK aEquipUpDown[] = { { 0, 8 }, { 1, 9 }, { 8, 0 }, { 9, 1 }, { 2, 4 },
                                         { 4, 6 }, { 6, 2 }, { 3, 5 }, { 5, 7 }, { 7, 3 } };
    static const LINK aSkillLeftRight[] = { { 0, 6 },   { 6, 9 },   { 9, 15 }, { 15, 0 }, { 1, 10 }, { 10, 1 },
                                            { 2, 7 },   { 7, 11 },  { 11, 16 }, { 16, 2 }, { 3, 12 }, { 12, 3 },
                                            { 4, 8 },   { 8, 13 },  { 13, 4 }, { 5, 14 }, { 14, 5 } };
    static const LINK aSkillUpDown[] = { { 0, 1 },   { 1, 2 },   { 2, 3 },   { 3, 4 },   { 4, 5 },  { 5, 0 },
                                         { 6, 7 },   { 7, 8 },   { 8, 6 },   { 9, 10 },  { 10, 11 }, { 11, 12 },
                                         { 12, 13 }, { 13, 14 }, { 14, 9 },  { 15, 16 }, { 16, 15 } };
    int i;

    s_Graph.pCurrent = &s_aListNode[0];
    s_Graph.fpOnSelect = UIMerc_OnEnterMercElemNode;
    s_Graph.fpOnDeselect = SHOPUI_OnExitNode; /* 0x163cb0 size 96 UIMerc_OnExitMercElemNode */
    for (i = 0; i < UIMERCENARY_PAGE_SIZE; i++) {
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aListNode[i], &s_aListNode[i / 3 * 3 + (i + 1) % 3]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aListNode[i], &s_aListNode[(i + 3) % UIMERCENARY_PAGE_SIZE]);
    }
    UIMerc_Link(s_aEquipNode, LINKS(aEquipLeftRight), 0);
    UIMerc_Link(s_aEquipNode, LINKS(aEquipUpDown), 1);
    UIMerc_Link(s_aSkillNode, LINKS(aSkillLeftRight), 0);
    UIMerc_Link(s_aSkillNode, LINKS(aSkillUpDown), 1);
}

/* 0x164074 size 12 */
uint8_t UIMerc_GetCursorState(void)
{
    return s_nCursorState;
}

/* 0x164080 size 164 */
static void UIMerc_BackToMerc(void)
{
    if (s_pListReturn != NULL) {
        s_Graph.pCurrent = s_pListReturn;
        UIMerc_OnEnterMercElemNode(s_Graph.pCurrent);
        s_pListReturn = NULL;
    }
    if (UIDesc_IsOn())
        UIDesc_SetOff();
    if (ControlObject_GetCursor(s_pEquipItemGroup) != NULL)
        ControlObject_DeleteCursor(s_pEquipItemGroup);
    if (ControlObject_GetCursor(s_pSkillIconGroup) != NULL)
        ControlObject_DeleteCursor(s_pSkillIconGroup);
    if (s_nCursorState == UIMERC_CURSOR_SKILL)
        SHOPUI_AdjustScrollPosition(s_pSkillScroll, s_aSkillNode[0].pControl);
    s_nCursorState = UIMERC_CURSOR_LIST;
}

static void UIMerc_GoTo(UI_BUTTON_NODE *pNode) /* inlined, name invented */
{
    s_pListReturn = s_Graph.pCurrent;
    s_Graph.pCurrent = pNode;
    UIMerc_OnEnterMercElemNode(pNode);
}

/* The next tab: 0xb3500 */
static UI_BUTTON_NODE *UIMerc_GetNextTab(void) /* inlined, name invented */
{
    return &s_aTabNode[(s_nState + 1) % 3];
}

/* 0x1636e0 size 812 */
void UIMerc_PressButtonEvent(void)
{
    int bMoved = 0;

    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
        UI_BUTTON_GRAPH_MoveLeft(&s_Graph);
        bMoved = 1;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
        UI_BUTTON_GRAPH_MoveRight(&s_Graph);
        bMoved = 1;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
        bMoved = 1;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
        bMoved = 1;
    }
    if (bMoved && s_nCursorState == UIMERC_CURSOR_LIST) {
        UIMercenary_ResetListMenuGroup();
        UIMercenary_SetState(UIMERCENARY_NONE);
        return;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        if (s_nState == UIMERCENARY_EQUIP && s_nCursorState == UIMERC_CURSOR_LIST) {
            UIMerc_GoTo(&s_aEquipNode[0]);
            s_nCursorState = UIMERC_CURSOR_EQUIP;
        } else if (s_nState == UIMERCENARY_SKILL && s_nCursorState == UIMERC_CURSOR_LIST) {
            UIMerc_GoTo(&s_aSkillNode[0]);
            s_nCursorState = UIMERC_CURSOR_SKILL;
        }
        if (s_nCursorState == UIMERC_CURSOR_EQUIP && UIDesc_IsOn())
            UI_BUTTON_NODE_PressNode(&s_DescNode);
        else
            UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_PAGE)) {
        UI_BUTTON_NODE_PressNode(&s_PageNode);
        s_Graph.pCurrent = &s_aListNode[0];
        s_pListReturn = NULL;
        UIMerc_OnEnterMercElemNode(s_Graph.pCurrent);
        UIMerc_BackToMerc();
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_MENU1))
        UI_BUTTON_NODE_PressNode(&s_aMenuNode[0]);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_MENU2))
        UI_BUTTON_NODE_PressNode(&s_aMenuNode[1]);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_TAB) && s_nState < UIMERCENARY_NONE) {
        UI_BUTTON_NODE_PressNode(UIMerc_GetNextTab());
        SOUNDSYSTEM_Play(1);
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_UP))
        UIDesc_ScrollKeyEvent(0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_DOWN))
        UIDesc_ScrollKeyEvent(1);
}

/* 0x163a0c size 412 */
void UIMerc_ReleaseButtonEvent(void)
{
    if (!KEY_bReleased)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        if (s_nCursorState == UIMERC_CURSOR_EQUIP && UIDesc_IsOn())
            UI_BUTTON_NODE_ReleaseNode(&s_DescNode);
        else
            UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
    }
    if (GAMEMENU_IsCloseKey()) {
        if (s_nState == UIMERCENARY_EQUIP && s_nCursorState == UIMERC_CURSOR_EQUIP) {
            if (UIDesc_IsOn()) /* first the description, then the equipment */
                UIDesc_SetOff();
            else
                UIMerc_BackToMerc();
        } else if (s_nState == UIMERCENARY_SKILL && s_nCursorState == UIMERC_CURSOR_SKILL) {
            UIDesc_SetOff();
            UIMerc_BackToMerc();
        }
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_PAGE))
        UI_BUTTON_NODE_ReleaseNode(&s_PageNode);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_MENU1))
        UI_BUTTON_NODE_ReleaseNode(&s_aMenuNode[0]);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_MENU2))
        UI_BUTTON_NODE_ReleaseNode(&s_aMenuNode[1]);
    /* Where the tab works on the press, this is the one after the new one and does
     * nothing more, as in the original */
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_MERC_TAB) && s_nState < UIMERCENARY_NONE) {
        UI_BUTTON_NODE_ReleaseNode(UIMerc_GetNextTab());
        UIMerc_BackToMerc();
    }
}

/* 0x163544 size 412 */
void UIMerc_Terminate(void)
{
    memset(&s_Graph, 0, sizeof s_Graph);
    memset(s_aListNode, 0, sizeof s_aListNode);
    memset(s_aEquipNode, 0, sizeof s_aEquipNode);
    memset(s_aSkillNode, 0, sizeof s_aSkillNode);
}

/* ---- the scene ------------------------------------------------------------------------------------------ */

static ControlObject *s_pSceneBase; /* 0x304220 */
static ControlObject *s_pSceneBack; /* 0x304228 */
static ControlObject *s_pSceneMenu; /* 0x304230 the tabs of the game menu */
static ControlObject *s_pSceneSub;  /* 0x304238 */
static ControlObject *s_pSceneMain; /* 0x304240 */

/* 0x2025dc size 132 */
static int64_t MercenaryManager_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    if (tutorialstate == 8 || tutorialstate == 9) {
        t_levelupsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    } else if (tutorialstate == 0xb || tutorialstate == 0xc) {
        t_inappitemsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    }
    return CONTROL_HANDLED;
}

/* 0x202544 size 152 */
void Scene_Init_POPUP_SC_MERCENARY_MANAGER(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pSceneBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pSceneBack = ControlButton_Create(s_pSceneBase, MercenaryManager_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pSceneBack);
    s_pSceneMenu = UIGameMenu_CreateMenuGroupControl(s_pSceneBase);
    s_pSceneSub = UIGameMenu_CreateSubControl(s_pSceneBase);
    UIMercenary_SetSceneSubControl(s_pSceneSub);
    s_pSceneMain = UIGameMenu_CreateMainControl(s_pSceneBase);
    UIMercenary_CreateMain(s_pSceneMain);
    UIMercenary_Enter();
    UIGameMenu_SetCurrentMenu(s_pSceneMenu, 3);
}

/* 0x2028f8 size 540 */
static void Scene_Draw_POPUP_SC_MERCENARY_MANAGER(void)
{
    int i;

    SHOPUI_DrawBackground();
    if (UIMercenary_GetState() == UIMERCENARY_EQUIP) { /* the character is drawn below the frame */
        const UIRECT rect = ControlObject_GetAbsoluteRect(s_pSceneMain);

        GRP_AddAlpha(0x3c);
        GRP_nColor = 0;
        GRP_FillRect(SGL_UiToWorldPosX((int)rect.nX + 0x263), SGL_UiToWorldPosY((int)rect.nY + 0x6e),
                     SGL_UiToWorldSizeX(0x9d), SGL_UiToWorldSizeY(0x9d));
        GRP_RemoveFilter();
        CHAR_DrawDefault(UIMercenary_GetSelectedCharList(), SGL_UiToWorldPosX((int)rect.nX + 0x2b1),
                         SGL_UiToWorldPosY((int)rect.nY + 0xdc));
    }
    GRPX_Start();
    ControlButton_Draw(s_pSceneBack);
    for (i = 0; i < 6; i++)
        ControlButton_Draw(ControlObject_GetChild(s_pSceneMenu, (unsigned)i));
    UIMercenary_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && (tutorialstate == 9 || tutorialstate == 0xb))
        TutorialMenuDescription();
    GRPX_End();
}

/* 0x202660 size 28 */
void Scene_Process_POPUP_SC_MERCENARY_MANAGER(void)
{
    UIMercenary_Process();
    Scene_Draw_POPUP_SC_MERCENARY_MANAGER();
}

/* 0x20267c size 40 */
void Scene_Terminate_POPUP_SC_MERCENARY_MANAGER(void)
{
    UIMerc_Terminate();
    UIMercenary_DestroyList();
    TouchHandle_DeleteControl(s_pSceneBase);
}

/* 0x202754 size 108 */
static void Scene_Event_KeyPress_POPUP_SC_MERCENARY_MANAGER(void)
{
    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_TAB))
        UIGameMenu_ChangeNextMenu();
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_PREV_TAB))
        UIGameMenu_ChangePrevMenu();
    UIMerc_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x2027c0 size 312 */
static void Scene_Event_KeyRelease_POPUP_SC_MERCENARY_MANAGER(void)
{
    if (!KEY_bReleased)
        return;
    if (UIGameMenu_OpenByIndex(UIGameMenu_GetShortcutMenuIndex(KEY_nCode)) != 0) {
        KEY_bPressed = 0;
        return;
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK) &&
        (KEY_usingInputCategory != 0 || UIMerc_GetCursorState() == UIMERC_CURSOR_LIST))
        MercenaryManager_ButtonBackExe(NULL);
    UIMerc_ReleaseButtonEvent();
    KEY_bPressed = 0;
}

/* 0x2026a4 size 176 */
int64_t Scene_Event_POPUP_SC_MERCENARY_MANAGER(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    switch (nType) {
    case CONTROL_INPUT_KEYPRESS:
        Scene_Event_KeyPress_POPUP_SC_MERCENARY_MANAGER();
        break;
    case CONTROL_INPUT_KEYRELEASE:
        Scene_Event_KeyRelease_POPUP_SC_MERCENARY_MANAGER();
        break;
    case CONTROL_INPUT_PRESS:
    case CONTROL_INPUT_RELEASE:
    case CONTROL_INPUT_MOVE:
        TouchHandle_Event(s_pSceneBase, nType, (const void *)nParam, NULL);
        break;
    default:
        break;
    }
    return 0;
}

/* 0x202b14 size 28 */
void Scene_Resume_POPUP_SC_MERCENARY_MANAGER(void)
{
    UI_SetRefreshLCDFlag(1);
}
