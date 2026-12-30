/* uiskill.c - the third tab of the menu: the skills of a party member on three
 * pages - the skills themselves with a description, how often they are used
 * without the player, and the settings. PORT: the settings had a button
 * "initialize skill points" for gems; here "Reset" beside the points does it for money. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/char/skillreset.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/hud/hud.h"
#include "game/hud/hud_extern.h"
#include "game/core/util.h"
#include "game/item/act.h"
#include "game/item/item.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/cal.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"
#include "game/ui/uiporting.h"

#define IMAGE IMGSYS_UI_005 /* icon frames */
#define LEFT  GRPX_ALIGN_LEFT

#define AUTOATTACK_COUNT 3 /* CHAR_SetAutoAttack: never, low, high */

#define SYMBOL_SKILL_POINT     0x50
#define SYMBOL_DEFAULT_ATTACK  0x54
#define SYMBOL_MANA            0x62
#define SYMBOL_LEVEL           0x25

/* PORT: the button "Reset", in the bar with the points */
#define RESET_KEY      46 /* Android's key code of R, as "Sort All" has it in the bags */
#define RESET_KEY_NAME "R"
#define RESET_WIDTH    0x7e
#define RESET_HEIGHT   0x27

#define KEYSET_NEXT_PAGE  0x1b /* names invented */
#define KEYSET_DESC_DOWN  0xc
#define KEYSET_DESC_UP    0xd
#define KEYSET_SHORTCUT_5 (KEYSET_SHORTCUT + 4) /* "put on the bar" in the description */

static ControlObject  *s_pMain;                      /* 0x2e9550 */
static ControlObject  *s_pPartyGroup;                /* 0x2e9558 */
static ControlObject  *s_apParty[PARTY_MAX];         /* 0x2e9560 */
static UI_BUTTON_NODE  s_aPartyNode[PARTY_MAX];      /* 0x2e9578 */
static ControlObject  *s_pTabGroup;                  /* 0x2e95f0 */
static ControlObject  *s_apTab[UISKILL_PAGE_COUNT];  /* 0x2e95f8 */
static UI_BUTTON_NODE  s_aTabNode[UISKILL_PAGE_COUNT]; /* 0x2e9610 */
static ControlObject  *s_pSkillPage;                 /* 0x2e9688 */
static ControlObject  *s_pSkillScroll;               /* 0x2e9690 */
static ControlObject  *s_pSkillGroup;                /* 0x2e9698 */
static UI_BUTTON_NODE  s_aSkillNode[UISKILL_COUNT];  /* 0x2e96a0 */
static ControlObject  *s_pAIPage;                    /* 0x2e9948 */
static ControlObject  *s_pAIScroll;                  /* 0x2e9950 */
static ControlObject  *s_pAIGroup;                   /* 0x2e9958 the icons, then the buttons */
static ControlObject  *s_apAI[UISKILL_AI_COUNT];     /* 0x2e9960 */
static UI_BUTTON_NODE  s_aAINode[UISKILL_AI_COUNT];  /* 0x2e99a8 */
static ControlObject  *s_apAIButton[UISKILL_AI_COUNT]; /* 0x2e9b10 */
static UI_BUTTON_NODE  s_aAIButtonNode[UISKILL_AI_COUNT]; /* 0x2e9b58 */
static ControlObject  *s_pSettingPage;               /* 0x2e9cc0 */
static ControlObject  *s_pAutoGroup;                 /* 0x2e9cc8 */
static ControlObject  *s_apAuto[AUTOATTACK_COUNT]; /* 0x2e9cd0 */
static UI_BUTTON_NODE  s_aSettingNode[AUTOATTACK_COUNT]; /* 0x2e9cf0 */
static ControlObject  *s_pReset;                     /* PORT */
static ControlObject  *s_pSub;                       /* 0x2e9d90 */
static uint8_t         s_nPage;                      /* 0x2e9d98 UISKILL_PAGE_* */
static uint8_t         s_bMercenary;                 /* 0x2e9d99 not the hero */
static int64_t         s_nSelected;                  /* 0x2e9da0 the described skill */
static ControlObject  *s_pLearn;                     /* 0x2e9da8 */
static UI_BUTTON_NODE  s_LearnNode;                  /* 0x2e9db0 */
static UI_BUTTON_NODE  s_ShortcutNode;               /* 0x2e9dd8 */
static ControlObject  *s_pRemoveShortcut;            /* 0x2e9e00 */
static ControlObject  *s_pShortcut;                  /* 0x2e9e08 */
static UI_BUTTON_GRAPH s_SkillGraph;                 /* 0x2e9e10 */
static UI_BUTTON_GRAPH s_AIGraph;                    /* 0x2e9e28 */
static UI_BUTTON_GRAPH s_AIButtonGraph;              /* 0x2e9e40 moves with s_AIGraph */
static UI_BUTTON_GRAPH s_SettingGraph;               /* 0x2e9e58 */

/* scene */
static ControlObject *s_pBase;      /* 0x3045e8 */
static ControlObject *s_pBack;      /* 0x3045f0 */
static ControlObject *s_pMenuGroup; /* 0x3045f8 */

/* Button pictures of the uses 0 "not use", 1 "low", 2 "high": 0xb3688 */
static const uint8_t s_aUsageLoc[3] = {9, 8, 7};

/* Name invented: draws loc nLoc of the pictures with text in them */
static void DrawButtonLoc(int nGroup, int nLoc, int x, int y, int nMode, int nAlpha)
{
    GAMEMENU_DrawAlpha((int)UI_GetButtonImgGroup(nGroup), nLoc, x, y, LEFT, nMode, nAlpha);
}

/* Name invented */
static const SKILLTRAINBASE_Record *GetTrain(const SKILLINFO *pInfo)
{
    return SKILLTRAINBASE_GET(ACTDATABASE_GET(pInfo->nActID)->nLevelStep);
}

/* Name invented: slot nSlot of the first page */
static SKILLINFO *GetSkillInfo(int nSlot)
{
    return ControlSkill_GetSkillInfo(ControlObject_GetChild(s_pSkillGroup, (unsigned)nSlot));
}

/* PORT: with no skill chosen the original goes on with a NULL pointer */
static ControlObject *GetSelectedSkill(void)
{
    return s_nSelected >= 0 && s_nSelected < UISKILL_COUNT
               ? ControlObject_GetChild(s_pSkillGroup, (unsigned)s_nSelected)
               : NULL;
}

/* ---- controls ---------------------------------------------------------------------- */

/* Name invented: a scrolling page and the group in it */
static ControlObject *CreateScroll(ControlObject *pPage, CONTROL_SCROLLDRAWPROC fpDraw,
                                   ControlObject **ppGroup)
{
    ControlObject *pScroll = ControlScroll_Create(pPage, CONTROLSCROLL_VERTICAL, fpDraw);

    ControlObject_SetRect(pScroll, 0x15, 0x12, 0x176, 0x18a);
    ControlScroll_SetOption(pScroll, 0x22a, 0x2c);
    ControlScroll_SetMinVariation(pScroll, 0xc);
    ControlScroll_SetBarData(pScroll, 0x174, 2, 0x186);
    ControlScroll_SetBarDrawType(pScroll, 0, 0);
    *ppGroup = UI_CreateGroupBaseControl(pScroll, 10, 0, 0x16c, 0x22a);
    return pScroll;
}

/* Name invented */
static ControlObject *CreateSkill(ControlObject *pGroup, int x, int y,
                                  CONTROL_EXECUTEPROC fpExecute, CONTROL_DRAWPROC fpDraw,
                                  ControlObject *pScroll)
{
    ControlObject *pSkill = ControlSkill_Create(pGroup, x, y, fpExecute);

    ControlSkill_SetDrawProc(pSkill, fpDraw);
    ControlSkill_SetScrollControl(pSkill, pScroll);
    return pSkill;
}

/* 0x175bd8 size 2380 */
void UISkill_CreateMain(ControlObject *pMain)
{
    /* columns of the skill page: first slot, x and distance of the rows */
    static const struct {
        uint8_t nCount, nX, nStep;
    } s_aColumn[] = {{6, 0, 0x59}, {3, 0x5b, 0xb2}, {6, 0xb6, 0x59}};
    int nSlot = 0;

    s_pMain = pMain;
    s_pPartyGroup = UI_CreateGroupBaseControl(pMain, 8, 0x31, GAMEMENU_PARTY_BUTTON_W, 0x154);
    for (int i = 0; i < PARTY_MAX; i++)
        s_aPartyNode[i].pControl = s_apParty[i] = GAMEMENU_CreateButton(
            s_pPartyGroup, UISkill_ButtonPartyExe, UISkill_DrawPartyButton, CONTROL_CALL_ON_PRESS, 0,
            i * GAMEMENU_PARTY_BUTTON_H, GAMEMENU_PARTY_BUTTON_W, GAMEMENU_PARTY_BUTTON_H);

    s_pTabGroup = UI_CreateGroupBaseControl(pMain, 0x1e6, 0x26, 0x2e, 0x162);
    for (int i = 0; i < UISKILL_PAGE_COUNT; i++)
        s_aTabNode[i].pControl = s_apTab[i] =
            GAMEMENU_CreateButton(s_pTabGroup, UISkill_ButtonTabExe, UISkill_DrawTabButton,
                                  CONTROL_CALL_ON_PRESS, 0, i * 0x76, 0x2e, 0x76);

    s_pSkillPage = UI_CreateGroupBaseControl(pMain, 0x55, 0, 0x199, 0x1af);
    s_pSkillScroll = CreateScroll(s_pSkillPage, UISkill_SkillScrollDraw, &s_pSkillGroup);
    for (size_t i = 0; i < sizeof s_aColumn / sizeof s_aColumn[0]; i++)
        for (int j = 0; j < s_aColumn[i].nCount; j++)
            s_aSkillNode[nSlot++].pControl =
                CreateSkill(s_pSkillGroup, s_aColumn[i].nX, 0x14 + j * s_aColumn[i].nStep,
                            UISkill_SkillMainExe, UISkill_SkillDrawIcon, s_pSkillScroll);
    for (int j = 0; nSlot < UISKILL_COUNT; j++)
        s_aSkillNode[nSlot++].pControl =
            CreateSkill(s_pSkillGroup, 0x111, 0x14 + j * 0xb2, UISkill_SkillMainExe,
                        UISkill_SkillDrawIcon, s_pSkillScroll);
    UISkill_InitGraph();
    UISkill_InitAIGraph();
    UISkill_InitSettingGraph();
    ControlScroll_SetTargetGroup(s_pSkillScroll, s_pSkillGroup);

    s_pAIPage = UI_CreateGroupBaseControl(pMain, 0x55, 0, 0x199, 0x1af);
    s_pAIScroll = CreateScroll(s_pAIPage, UISkill_AIScrollDraw, &s_pAIGroup);
    for (int i = 0; i < UISKILL_AI_COUNT; i++)
        s_aAINode[i].pControl = s_apAI[i] =
            CreateSkill(s_pAIGroup, i < 6 ? 0 : 0xb6, 0x14 + (i < 6 ? i * 0x59 : (i - 6) * 0xb2),
                        UISkill_AIMainExe, UISkill_AIDrawIcon, s_pAIScroll);
    for (int i = 0; i < UISKILL_AI_COUNT; i++) {
        s_aAIButtonNode[i].pControl = s_apAIButton[i] = GAMEMENU_CreateButton(
            s_pAIGroup, UISkill_ButtonAIExe, UISkill_DrawAIButton, CONTROL_CALL_ON_RELEASE,
            i < 6 ? 0x55 : 0x10b, 0x24 + (i < 6 ? i * 0x59 : (i - 6) * 0xb2), 0x52, 0x2a);
        ControlButton_SetScrollControl(s_apAIButton[i], s_pAIScroll);
    }
    ControlScroll_SetTargetGroup(s_pAIScroll, s_pAIGroup);

    s_pSettingPage = UI_CreateGroupBaseControl(pMain, 0x55, 0, 0x199, 0x1af);
    s_pAutoGroup = UI_CreateGroupBaseControl(s_pSettingPage, 0x3e, 0x6e, 0x11e, 0x2a);
    for (int i = 0; i < AUTOATTACK_COUNT; i++)
        s_aSettingNode[i].pControl = s_apAuto[i] =
            GAMEMENU_CreateButton(s_pAutoGroup, UISkill_ButtonAutoExe, UISkill_DrawAutoButton,
                                  CONTROL_CALL_ON_RELEASE, i * 0x66, 0, 0x52, 0x2a);
    {
        const UIRECT main = ControlObject_GetRelativeRect(pMain);

        ControlObject_SetRect(s_pReset, main.nX + 0x219 + 0x199 - RESET_WIDTH - 10,
                              main.nY + (0x35 - RESET_HEIGHT) / 2, RESET_WIDTH, RESET_HEIGHT);
    }
}

/* 0x177af0 size 12 */
void UISkill_SetSceneSubControl(ControlObject *pSub)
{
    s_pSub = pSub;
}

/* 0x17888c size 164 */
void UISkill_SetPartyButton(void)
{
    GAMEMENU_SetPartyButton(s_pPartyGroup, s_apParty);
}

/* 0x177afc size 128: only the shown page takes input */
void UISkill_ResetState(void)
{
    ControlObject_SetActive(s_pSkillPage,
                            s_nPage != UISKILL_PAGE_SETTING && s_nPage != UISKILL_PAGE_AI);
    ControlObject_SetActive(s_pAIPage, s_nPage == UISKILL_PAGE_AI);
    ControlObject_SetActive(s_pSettingPage, s_nPage == UISKILL_PAGE_SETTING);
    UISkill_InitGraph();
    UISkill_InitAIGraph();
    UISkill_InitSettingGraph();
}

/* Name invented: with keys the first icon of the page is chosen */
static void EnterPage(void)
{
    if (s_nPage == UISKILL_PAGE_AI) {
        if (s_aAINode[0].pControl != NULL)
            UISkill_OnEnterSkillAIIconNode(&s_aAINode[0]);
    } else if (s_nPage == UISKILL_PAGE_SKILL) {
        if (s_aSkillNode[0].pControl != NULL)
            UISkill_OnEnterSkillIconNode(&s_aSkillNode[0]);
    } else if (s_aSettingNode[0].pControl != NULL) {
        UISkill_OnEnterSkillSettingButtonNode(&s_aSettingNode[0]);
    }
}

/* Name invented: the first page of the chosen member */
static void ShowMember(void)
{
    CHAR *pChar = PARTY_GetMenuCharacter();

    s_nPage = UISKILL_PAGE_SKILL;
    s_bMercenary = pChar != PLAYER_pMainPlayer;
    ControlObject_SetActive(s_pReset, !s_bMercenary);
    UISkill_ResetState();
    UISkill_MakeSkillInfo(pChar);
    UISkill_MakeAIInfo(pChar);
}

/* Name invented */
static void CreateDesc(int nType)
{
    UIDesc_CreateControl(s_pSub, (uint64_t)nType);
    UIDesc_SetSkillDescControlRect();
    UIDesc_SetOff();
    UISkill_ResetSkillControlState();
}

/* 0x177b7c size 260 */
void UISkill_Enter(void)
{
    UISkill_SetPartyButton();
    ShowMember();
    CreateDesc(UIDESC_SKILL);
    PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
    if (KEY_usingInputCategory == 0)
        EnterPage();
}

/* 0x176524 size 332 */
int64_t UISkill_ButtonPartyExe(ControlObject *pButton)
{
    int64_t nIndex = ControlObject_GetCursorIndex(s_pPartyGroup);

    (void)pButton;
    SOUNDSYSTEM_Play(1);
    UIDesc_SetOff();
    if (nIndex == PARTY_nMenuIndex)
        return CONTROL_HANDLED;
    PARTY_SetMenuIndex((int)nIndex);
    ShowMember();
    UIDesc_ResetParentControl();
    CreateDesc(UIDESC_SKILL);
    ControlScroll_ResetResultPoint(s_pSkillScroll);
    ControlObject_DeleteCursor(s_pSkillGroup);
    PLAYER_MakeShortcut(PARTY_GetMenuCharacter());
    if (KEY_usingInputCategory == 0)
        EnterPage();
    return CONTROL_HANDLED;
}

/* 0x17675c size 320.
 * PORT: on the settings page the original calls UIDesc_SetSkillDescControlRect
 * with the old, deleted controls; here the description is made anew there too. */
int64_t UISkill_ButtonTabExe(ControlObject *pButton)
{
    int64_t nPage = UI_GetChildIndex(pButton, s_pTabGroup);

    SOUNDSYSTEM_Play(1);
    if (nPage == s_nPage || nPage < 0)
        return CONTROL_HANDLED;
    s_nPage = (uint8_t)nPage;
    UISkill_ResetState();
    UIDesc_ResetParentControl();
    CreateDesc(nPage == UISKILL_PAGE_AI ? UIDESC_SKILL_TALL : UIDESC_SKILL);
    if (nPage == UISKILL_PAGE_SETTING) {
        UISkill_ResetAutoAttackButtonState();
        EnterPage(); /* (sic) for touch as well */
        return CONTROL_HANDLED;
    }
    if (nPage == UISKILL_PAGE_AI) {
        ControlScroll_ResetResultPoint(s_pAIScroll);
        UISkill_ResetAIButtonState();
    } else {
        ControlScroll_ResetResultPoint(s_pSkillScroll);
        ControlObject_DeleteCursor(s_pSkillGroup);
    }
    if (KEY_usingInputCategory == 0)
        EnterPage();
    return CONTROL_HANDLED;
}

/* 0x179e78 size 276: the nodes of the tabs, the icons, the settings; the party's
 * and the description's stay */
void UISKill_Terminate(void)
{
    memset(s_aTabNode, 0, sizeof s_aTabNode);
    memset(&s_SkillGraph, 0, sizeof s_SkillGraph);
    memset(s_aSkillNode, 0, sizeof s_aSkillNode);
    memset(&s_AIGraph, 0, sizeof s_AIGraph);
    memset(s_aAINode, 0, sizeof s_aAINode);
    memset(&s_AIButtonGraph, 0, sizeof s_AIButtonGraph);
    memset(s_aAIButtonNode, 0, sizeof s_aAIButtonNode);
    memset(&s_SettingGraph, 0, sizeof s_SettingGraph);
    memset(s_aSettingNode, 0, sizeof s_aSettingNode);
    /* PORT: these point to deleted buttons, too */
    s_LearnNode.pControl = NULL;
    s_ShortcutNode.pControl = NULL;
}

/* ---- the skills of the member ----------------------------------------------------------- */

/* 0x1e132c size 20 */
void SKILLINFO_Initialize(SKILLINFO *pInfo)
{
    memset(pInfo, 0, sizeof *pInfo);
    pInfo->nMaxLevel = 4;
}

/* 0x1789b8 size 264 */
int64_t UISkill_GetLearnedPoint(void)
{
    int64_t nPoint = 0;

    for (int i = 0; i < UISKILL_TRAIN_COUNT; i++) {
        const SKILLINFO *pInfo = GetSkillInfo(i);

        if (pInfo != NULL && (pInfo->nFlags & SKILLINFO_VALID) && pInfo->nLevel != 0)
            nPoint += SKILLTRAINPOINTBASE_GET(GetTrain(pInfo)->nTrainPointStart + pInfo->nLevel - 1)
                          ->nTotalPoint;
    }
    return nPoint;
}

/* Name invented: one of a mercenary's two group skills */
static void SetGroupSkill(int nSlot, int nActID)
{
    SKILLINFO *pInfo = GetSkillInfo(nSlot);

    SKILLINFO_Initialize(pInfo);
    if (nActID >= 0) {
        pInfo->nActID = (uint16_t)nActID;
        pInfo->nFlags |= SKILLINFO_VALID | SKILLINFO_LEARNED;
    }
}

/* Name invented: fills the slot of one SKILLTRAINBASE record */
static void MakeTrainInfo(CHAR *pChar, const SKILLTRAINBASE_Record *pTrain)
{
    SKILLINFO *pInfo = GetSkillInfo(pTrain->nSlot);
    const ACT *pAct;
    int        bMaxed;

    SKILLINFO_Initialize(pInfo);
    if (!CHAR_IsSkillOpen(pChar, pTrain->nSlot))
        return;
    pInfo->nActID = pTrain->nActID;
    pInfo->nFlags |= SKILLINFO_VALID;
    pAct = CHAR_FindAction(pChar, pTrain->nActID);
    if (pAct != NULL)
        pInfo->nFlags |= SKILLINFO_LEARNED;
    pInfo->nLevel = pAct != NULL ? pAct->nLevel : 0;
    if (pTrain->unk_3 == 0)
        pInfo->nFlags |= SKILLINFO_SHORTCUT;
    if (pChar == PLAYER_pMainPlayer) {
        bMaxed = pInfo->nLevel >= pTrain->nMaxLevel; /* PORT: points stopped at nInitLevel, 4 or 3 */
    } else {
        pInfo->nMaxLevel = (uint8_t)CHAR_GetActMaxLevel(pChar, pTrain->nActID);
        pInfo->nNextLevel = (uint8_t)MERCENARYSYSTEM_CheckLevelForNextSkillLevel(
            pChar, pTrain->nActID, pInfo->nLevel);
        bMaxed = pInfo->nLevel >= pInfo->nMaxLevel;
    }
    if (bMaxed)
        pInfo->nFlags |= SKILLINFO_MAXED;
    else
        pInfo->nFlags &= (uint8_t)~SKILLINFO_MAXED;
    if (pInfo->nLevel >= pTrain->nMaxLevel)
        pInfo->nFlags |= SKILLINFO_HIGHEST;
}

/* 0x177c80 size 900 */
void UISkill_MakeSkillInfo(CHAR *pChar)
{
    int nFound = 0;

    for (int i = 0; i < SKILLTRAINBASE_nRecordCount && nFound < UISKILL_TRAIN_COUNT; i++) {
        if (SKILLTRAINBASE_GET(i)->nClass == pChar->nClass) {
            nFound++;
            MakeTrainInfo(pChar, SKILLTRAINBASE_GET(i));
        }
    }
    if (pChar == PLAYER_pMainPlayer) {
        for (int i = 0; i < UISKILL_TRAIN_COUNT; i++) {
            SKILLINFO *pInfo = GetSkillInfo(i);

            if (!(pInfo->nFlags & SKILLINFO_VALID))
                continue;
            pInfo->nFlags &= (uint8_t)~SKILLINFO_CAN_LEARN;
            if (!(pInfo->nFlags & SKILLINFO_MAXED) &&
                UISkill_GetLearnedPoint() >= GetTrain(pInfo)->nLevelStep &&
                CHAR_GetSkillPoint(pChar) >=
                    SKILLTRAINPOINTBASE_GET(GetTrain(pInfo)->nTrainPointStart + pInfo->nLevel)
                        ->nNeedPoint)
                pInfo->nFlags |= SKILLINFO_CAN_LEARN;
        }
    }
    if (pChar->nMercenarySlot >= 0 && pChar->nMercenarySlot < MERCENARYSYSTEM_nSlotCount) {
        const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot];

        SetGroupSkill(UISKILL_TRAIN_COUNT, pSlot->nGroupSkill1);
        SetGroupSkill(UISKILL_TRAIN_COUNT + 1, pSlot->nGroupSkill2);
    }
}

/* 0x17802c size 316. (sic) The level stays 0, so the description on this page is
 * always that of level 1. */
void UISkill_MakeAIInfo(CHAR *pChar)
{
    int nFound = 0;

    for (int i = 0; i < SKILLTRAINBASE_nRecordCount && nFound < UISKILL_AI_COUNT; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        SKILLINFO *pInfo;
        const ACT *pAct;

        if (pTrain->nClass != pChar->nClass)
            continue;
        nFound++;
        if (pTrain->nSlot >= UISKILL_AI_COUNT) /* PORT: check added */
            continue;
        pInfo = ControlSkill_GetSkillInfo(s_apAI[pTrain->nSlot]);
        SKILLINFO_Initialize(pInfo);
        if (!CHAR_IsSkillOpen(pChar, pTrain->nSlot))
            continue;
        pInfo->nFlags |= SKILLINFO_VALID;
        pInfo->nActID = pTrain->nActID;
        pAct = CHAR_FindAction(pChar, pTrain->nActID);
        if (pAct != NULL) {
            pInfo->nUsage = pAct->nUsage;
            pInfo->nFlags |= SKILLINFO_LEARNED;
        }
        ControlObject_SetActive(s_apAIButton[pTrain->nSlot], pAct != NULL);
    }
}

/* ---- the description --------------------------------------------------------------------- */

/* 0x178930 size 44 */
void UISkill_SetSkillControlState(ControlObject *pSkill, int nState)
{
    UISkill_ResetSkillControlState();
    ContorlSkill_SetState(pSkill, nState);
}

/* 0x178d24 size 480 */
void UISkill_ResetSkillControlState(void)
{
    for (unsigned i = 0; i < UISKILL_COUNT; i++)
        ContorlSkill_SetState(ControlObject_GetChild(s_pSkillGroup, i), 0);
    for (int i = 0; i < UISKILL_AI_COUNT; i++)
        ContorlSkill_SetState(s_apAI[i], 0);
}

/* 0x17895c size 92 */
void UISkill_MakeDesc(ControlObject *pSkill)
{
    SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pSkill);

    if (!(pInfo->nFlags & SKILLINFO_VALID)) {
        UIDesc_SetOff();
        return;
    }
    UIDesc_MakeSkill(pInfo, PARTY_GetMenuCharacter());
    if (s_nPage == UISKILL_PAGE_SKILL)
        UISkill_SetDescMenu(pSkill);
    UIDesc_ResetSkillScrollControlRect();
}

/* 0x178ac0 size 280 */
void UISkill_SetDescMenu(ControlObject *pSkill)
{
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pSkill);

    UIDesc_ResetMenuGroup();
    if (pInfo == NULL || !(pInfo->nFlags & SKILLINFO_VALID))
        return;
    s_LearnNode.pControl = NULL;
    s_ShortcutNode.pControl = NULL;
    if (!s_bMercenary) {
        UIDesc_AddMenuButton(&s_pLearn, UISkill_ButtonLearnExe,
                             (pInfo->nFlags & SKILLINFO_CAN_LEARN) != 0);
        ControlButton_SetDrawID(s_pLearn, 0);
        ControlButton_SetDrawSubID(s_pLearn, 0x10);
        s_LearnNode.pControl = s_pLearn;
    }
    if (pInfo->nFlags & SKILLINFO_SHORTCUT) {
        int bLearned = (pInfo->nFlags & SKILLINFO_LEARNED) != 0;

        if (PLAYER_FindShortcut(CHAR_SHORTCUT_ACT, pInfo->nActID) == -1) {
            UIDesc_AddMenuButton(&s_pShortcut, UISkill_ButtonShortcutExe, bLearned);
            ControlButton_SetDrawID(s_pShortcut, 0);
            ControlButton_SetDrawSubID(s_pShortcut, 0x11);
            s_ShortcutNode.pControl = s_pShortcut;
        } else {
            UIDesc_AddMenuButton(&s_pRemoveShortcut, UISkill_ButtonRemoveShortcutExe, bLearned);
            ControlButton_SetDrawID(s_pRemoveShortcut, 0);
            ControlButton_SetDrawSubID(s_pRemoveShortcut, 0x12);
            s_ShortcutNode.pControl = s_pRemoveShortcut;
        }
    }
    UIDesc_SetMenuButtonRect();
}

/* 0x178d00 size 36 */
void UISkill_RefreshSelectedDescMenu(void)
{
    UISkill_SetDescMenu(GetSelectedSkill());
}

/* 0x178bd8 size 128 */
int64_t UISkill_ButtonLearnExe(ControlObject *pButton)
{
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(GetSelectedSkill());

    (void)pButton;
    SOUNDSYSTEM_Play(0x12);
    if (pInfo != NULL && (pInfo->nFlags & SKILLINFO_CAN_LEARN))
        UIPopupMsg_CreateYesNoFromTextData(0x7d, 0, 0, UISkill_ButtonLearnOK, NULL, 0);
    else
        UIPopupMsg_CreateOKFromTextData(0x7e, 0, NULL, 0);
    return CONTROL_HANDLED;
}

/* 0x179028 size 440 */
void UISkill_ButtonLearnOK(intptr_t nParam)
{
    CHAR      *pChar = PARTY_GetMenuCharacter();
    SKILLINFO *pInfo = ControlSkill_GetSkillInfo(GetSelectedSkill());

    (void)nParam;
    if (pInfo == NULL || CHAR_LearnAction(pChar, pInfo->nActID, pInfo->nLevel + 1) == NULL)
        return;
    CHAR_SetSkillPoint(
        pChar, CHAR_GetSkillPoint(pChar) -
                   SKILLTRAINPOINTBASE_GET(GetTrain(pInfo)->nTrainPointStart + pInfo->nLevel)
                       ->nNeedPoint);
    SV_TSkillPointSet(CHAR_GetSkillPoint(PLAYER_pMainPlayer));
    UISkill_MakeSkillInfo(pChar);
    UISkill_MakeDesc(GetSelectedSkill());
}

/* PORT: nPrice is what was asked for */
static void UISkill_ResetOK(intptr_t nPrice)
{
    CHAR *pChar = PLAYER_pMainPlayer;

    if (!INVEN_MinusMoney(nPrice))
        return;
    SKILLRESET_Do(pChar);
    UISkill_MakeSkillInfo(pChar);
    UISkill_MakeAIInfo(pChar);
    PLAYER_MakeShortcut(pChar);
    if (s_nPage == UISKILL_PAGE_SKILL && UIDesc_IsOn() && GetSelectedSkill() != NULL) {
        UISkill_MakeDesc(GetSelectedSkill());
    } else {
        UIDesc_SetOff();
        UISkill_ResetSkillControlState();
    }
    UIPopupMsg_CreateOK("Your skills have been reset.", UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, NULL, 0);
}

int64_t UISkill_ButtonResetExe(ControlObject *pButton)
{
    CHAR   *pChar = PLAYER_pMainPlayer;
    int     nPoint = SKILLRESET_GetPoints(pChar);
    int64_t nPrice = SKILLRESET_GetPrice(pChar);
    char    szText[160];

    (void)pButton;
    if (s_bMercenary)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    if (nPoint == 0) {
        UIPopupMsg_CreateOK("You have not spent any skill points yet.", UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, NULL,
                            0);
    } else if (INVEN_GetMoney() < nPrice) {
        UIPopupMsg_CreateOK("Not enough money. Resetting your skills costs this much.", UTIL_TEXT_COPY,
                            UIPOPUPMSG_BANNER_MONEY, NULL, (intptr_t)nPrice);
    } else {
        snprintf(szText, sizeof szText,
                 "Reset all your skills? You get %d skill point%s back. Your first skill stays at level 1.",
                 nPoint, nPoint == 1 ? "" : "s");
        UIPopupMsg_CreateYesNo(szText, UTIL_TEXT_COPY, 0, UIPOPUPMSG_BANNER_MONEY, UISkill_ResetOK, NULL,
                               (intptr_t)nPrice);
    }
    return CONTROL_HANDLED;
}

void UISkill_DrawResetButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Reset (" RESET_KEY_NAME ")" : "Reset",
                            SKILLRESET_GetPoints(PLAYER_pMainPlayer) > 0);
}

/* 0x178c58 size 104 */
int64_t UISkill_ButtonRemoveShortcutExe(ControlObject *pButton)
{
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(GetSelectedSkill());

    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (pInfo != NULL)
        PLAYER_RemoveShortcutAll(PARTY_GetMenuCharacter(), CHAR_SHORTCUT_ACT, pInfo->nActID);
    UISkill_RefreshSelectedDescMenu();
    return CONTROL_HANDLED;
}

/* 0x178cc0 size 64 */
int64_t UISkill_ButtonShortcutExe(ControlObject *pButton)
{
    SKILLINFO *pInfo = ControlSkill_GetSkillInfo(GetSelectedSkill());

    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (pInfo != NULL)
        UIShortcutMenu_Create(SHORTCUTMENU_SKILL, pInfo);
    return CONTROL_HANDLED;
}

/* ---- the first page ------------------------------------------------------------------------ */

/* Name invented: the end of all clicks on an icon */
static void SelectSkill(ControlObject *pSkill)
{
    UISkill_SetSkillControlState(pSkill, 1);
    UISkill_MakeDesc(pSkill);
}

/* 0x176cec size 184 */
int64_t UISkill_SkillMainExe(ControlObject *pSkill)
{
    s_nSelected = ControlObject_GetCursorIndex(s_pSkillGroup);
    if ((s_nSelected < UISKILL_TRAIN_COUNT || s_bMercenary) && !ControlSkill_GetState(pSkill)) {
        SOUNDSYSTEM_Play(2);
        SelectSkill(pSkill);
    }
    return CONTROL_HANDLED;
}

/* Name invented: the icon of the skill, a darker one before it is learned */
static void DrawSkillIcon(const SKILLINFO *pInfo, int x, int y)
{
    int bValid = pInfo != NULL && (pInfo->nFlags & SKILLINFO_VALID);

    if (bValid) {
        int nIcon = ACTDATABASE_GET(pInfo->nActID)->nIcon;
        int nImage = CONVERTSKILL_GetIconGroup(nIcon);

        if (nImage >= 0) /* PORT: check added */
            MENU_DrawLoc(nImage, CONVERTSKILL_GetIconIndex(nIcon), x, y, LEFT, 1);
    }
    if (!bValid || !(pInfo->nFlags & SKILLINFO_LEARNED))
        MENU_DrawLoc(IMAGE, 0xb, x, y, LEFT, 1);
    MENU_DrawLoc(IMAGE, 0x12, x - 9, y - 9, LEFT, 1);
}

/* 0x176da4 size 600 */
void UISkill_SkillDrawIcon(ControlObject *pSkill)
{
    static const uint8_t s_aLevelLoc[] = {24, 29, 30, 34, 35, 40, 43, 44, 45}; /* 0xb3678 */
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pSkill);
    UIRECT rect = ControlObject_GetAbsoluteRect(pSkill);
    int    x = (int)rect.nX, y = (int)rect.nY;

    DrawSkillIcon(pInfo, x, y);
    if (pInfo != NULL && (pInfo->nFlags & SKILLINFO_VALID) && (pInfo->nFlags & SKILLINFO_LEARNED) &&
        ACTDATABASE_GET(pInfo->nActID)->nMercenaryGroupSkill < 0) {
        MENU_DrawLoc(IMAGE, 0xf, x + 0x39, y + 0x33, LEFT, 1);
        if (pInfo->nLevel < sizeof s_aLevelLoc)
            MENU_DrawLoc(IMGSYS_UI_003, s_aLevelLoc[pInfo->nLevel], x + 0x3f, y + 0x39, LEFT, 1);
    }
}

/* Name invented: the grey band behind a column */
static void DrawColumn(int x, int y, int h)
{
    GRPX_FillRectRGBAlpha(x, y, 0x25, h, 0x6f, 0x6f, 0x6f, 0x1e);
}

/* 0x1769a0 size 844 */
void UISkill_SkillScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    UIRECT         rect = ControlObject_GetAbsoluteRect(s_pSkillGroup);
    int            x = (int)rect.nX, y = (int)rect.nY;
    ControlObject *pCursor;

    (void)pControl;
    (void)nPosition;
    DrawButtonLoc(0, 0x14, x + 1, y, 1, 0);
    DrawButtonLoc(0, 0x15, x + 0x5c, y, 1, 0);
    DrawButtonLoc(0, 0x16, x + 0xb7, y, 1, 0);
    if (s_bMercenary)
        DrawButtonLoc(0, 0x17, x + 0x112, y, 1, 0);
    DrawColumn(x + 0x13, y + 0x27, 0x1e7);
    DrawColumn(x + 0x6e, y + 0x27, 0x18d);
    DrawColumn(x + 0xc9, y + 0x27, 0x1e7);
    if (s_bMercenary)
        DrawColumn(x + 0x124, y + 0x27, 0xd9);
    for (unsigned i = 0; i < UISKILL_COUNT; i++)
        if (i < UISKILL_TRAIN_COUNT || s_bMercenary)
            ControlSkill_Draw(ControlObject_GetChild(s_pSkillGroup, i));
    pCursor = ControlObject_GetCursor(s_pSkillGroup);
    if (ControlObject_GetCursor(s_pMain) == s_pSkillPage && pCursor != NULL &&
        (ControlObject_GetCursorIndex(s_pSkillGroup) < UISKILL_TRAIN_COUNT || s_bMercenary)) {
        const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(pCursor);
        int bLevel = pInfo->nFlags >= (SKILLINFO_VALID | SKILLINFO_LEARNED) &&
                     ACTDATABASE_GET(pInfo->nActID)->nMercenaryGroupSkill < 0;

        rect = ControlObject_GetAbsoluteRect(pCursor);
        MENU_DrawLoc(IMAGE, bLevel ? 0x11 : 0x14, (int)rect.nX - 0xe, (int)rect.nY - 0xe, LEFT, 2);
    }
}

/* ---- the page of the AI --------------------------------------------------------------------- */

/* 0x17730c size 136 */
int64_t UISkill_AIMainExe(ControlObject *pSkill)
{
    if (!ControlSkill_GetState(pSkill)) {
        SOUNDSYSTEM_Play(2);
        SelectSkill(pSkill);
    }
    return CONTROL_HANDLED;
}

/* 0x177394 size 400 */
void UISkill_AIDrawIcon(ControlObject *pSkill)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pSkill);

    DrawSkillIcon(ControlSkill_GetSkillInfo(pSkill), (int)rect.nX, (int)rect.nY);
}

/* Name invented: the icon a button belongs to */
static ControlObject *GetSkillOfAIButton(ControlObject *pButton)
{
    int64_t nIndex = UI_GetChildIndex(pButton, s_pAIGroup) - UISKILL_AI_COUNT;

    return nIndex >= 0 ? ControlObject_GetChild(s_pAIGroup, (unsigned)nIndex) : NULL;
}

/* 0x177524 size 252: not use, low, high */
int64_t UISkill_ButtonAIExe(ControlObject *pButton)
{
    ControlObject *pSkill = GetSkillOfAIButton(pButton);
    SKILLINFO     *pInfo = ControlSkill_GetSkillInfo(pSkill);

    SOUNDSYSTEM_Play(2);
    if (pInfo == NULL) /* PORT: check added */
        return CONTROL_HANDLED;
    if (pInfo->nFlags >= (SKILLINFO_VALID | SKILLINFO_LEARNED)) {
        ACT *pAct = CHAR_FindAction(PARTY_GetMenuCharacter(), pInfo->nActID);

        pInfo->nUsage = (uint8_t)((pInfo->nUsage + 1) % 3);
        if (pAct != NULL)
            pAct->nUsage = pInfo->nUsage;
    }
    if (!ControlSkill_GetState(pSkill))
        SelectSkill(pSkill);
    return CONTROL_HANDLED;
}

/* 0x177620 size 380 */
void UISkill_DrawAIButton(ControlObject *pButton)
{
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(GetSkillOfAIButton(pButton));
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)rect.nX - 0xc, y = (int)rect.nY - 0xc;
    int    nLoc;

    if (pInfo == NULL || !(pInfo->nFlags & SKILLINFO_VALID))
        return;
    nLoc = s_aUsageLoc[pInfo->nUsage % 3];
    if (ControlObject_GetActive(pButton) != CONTROL_ACTIVE_ON) {
        DrawButtonLoc(0, nLoc, x, y, 1, 40);
        return;
    }
    DrawButtonLoc(0, nLoc, x, y, 1, 0);
    if (MENU_IsPressed(pButton))
        DrawButtonLoc(0, 6, x, y, 2, 0);
}

/* 0x176ffc size 784 */
void UISkill_AIScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pAIGroup);
    int    x = (int)rect.nX, y = (int)rect.nY;

    (void)pControl;
    (void)nPosition;
    DrawButtonLoc(0, 0x14, x + 1, y, 1, 0);
    DrawButtonLoc(0, 0x15, x + 0xb7, y, 1, 0);
    DrawColumn(x + 0x13, y + 0x27, 0x1e7);
    DrawColumn(x + 0xc9, y + 0x27, 0x18d);
    for (int i = 0; i < UISKILL_AI_COUNT; i++) {
        ControlSkill_Draw(s_apAI[i]);
        ControlButton_Draw(s_apAIButton[i]);
    }
    for (int i = 0; i < UISKILL_AI_COUNT; i++) {
        if (ControlSkill_GetState(s_apAI[i]) == 1) {
            rect = ControlObject_GetAbsoluteRect(s_apAI[i]);
            MENU_DrawLoc(IMAGE, 0x14, (int)rect.nX - 0xe, (int)rect.nY - 0xe, LEFT, 2);
            break;
        }
    }
}

/* 0x178f04 size 136 */
void UISkill_ResetAIButtonState(void)
{
    for (int i = 0; i < UISKILL_AI_COUNT; i++)
        ControlButton_SetState(s_apAIButton[i], CONTROLBUTTON_NORMAL);
}

/* ---- the page of the settings ------------------------------------------------------------------ */

/* 0x17779c size 68 */
int64_t UISkill_ButtonAutoExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    CHAR_SetAutoAttack(PARTY_GetMenuCharacter(), (int)ControlObject_GetCursorIndex(s_pAutoGroup));
    UISkill_ResetAutoAttackButtonState();
    return CONTROL_HANDLED;
}

/* 0x178f8c size 156 */
void UISkill_ResetAutoAttackButtonState(void)
{
    int nAuto = CHAR_GetAutoAttack(PARTY_GetMenuCharacter());

    for (int i = 0; i < AUTOATTACK_COUNT; i++)
        ControlButton_SetOn(ControlObject_GetChild(s_pAutoGroup, (unsigned)i), i == nAuto);
}

/* 0x1777e0 size 320 */
void UISkill_DrawAutoButton(ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);
    int64_t nIndex = UI_GetChildIndex(pButton, s_pAutoGroup);
    UIRECT  rect = ControlObject_GetAbsoluteRect(pButton);
    int     x = (int)rect.nX - 0xc, y = (int)rect.nY - 0xc;

    if (nIndex < 0)
        return;
    DrawButtonLoc(0, s_aUsageLoc[nIndex], x, y, 1, pData->bOn ? 0 : 40);
    if (pData->nState == CONTROLBUTTON_PRESSED)
        DrawButtonLoc(0, 6, x, y, 2, 0);
}

/* ---- values of a skill -------------------------------------------------------------------------- */

/* 0x1791e0 size 164: "szNow -> szNext". No callers; the original repeats it inline */
void UISkill_DrawValueCompare(int x, int y, const char *szNow, const char *szNext, int64_t nDistance)
{
    MENU_DrawLoc(IMGSYS_UI_008, 7, x, y + 0xb, GRPX_ALIGN_CENTER, 1);
    GRPX_DrawStringWithFont(szNow, x - (int)(nDistance / 2), y, GRPX_ALIGN_RIGHT, 0);
    GRPX_DrawStringWithFont(szNext, x + (int)(nDistance / 2), y, LEFT, 0);
}

/* PORT: where the second line of a label starts that is wider than the description
 * box, or 0. The original draws it in one line, and the box cuts off both ends. */
int UISkill_GetLabelBreak(const char *szLabel)
{
    int nBreak = 0;

    if (szLabel == NULL ||
        GRPX_GetTextWidthWithFont(szLabel, strlen(szLabel), 0) <= UIDESC_TEXT_WIDTH)
        return 0;
    for (int i = 0; szLabel[i] != '\0'; i++)
        if (szLabel[i] == ' ' && i > 0) {
            if (GRPX_GetTextWidthWithFont(szLabel, (size_t)i, 0) > UIDESC_TEXT_WIDTH)
                break;
            nBreak = i + 1;
        }
    return nBreak;
}

/* Name invented: one line of a label */
static void DrawLabelLine(const char *szText, size_t nLength, int x, int y)
{
    char szLine[128];

    snprintf(szLine, sizeof szLine, "%.*s", (int)nLength, szText);
    GRPX_DrawStringWithFont(szLine, x - GRPX_GetTextWidthWithFont(szLine, strlen(szLine), 0) / 2, y,
                            LEFT, 0);
}

/* 0x179284 size 628: label, below it the value at nLevel and at the next. 0 when
 * there is nothing to show. PORT: values are cut to 32 characters (16); a wide label
 * gets two lines, and the number of lines is returned instead of 1. */
int UISkill_DrawAbility(int x, int y, int nLineHeight, const char *szLabel, const char *szFormat,
                        const char *szExpr, int bPermille, CHAR *pChar, int nActID, int nLevel)
{
    int  anParam[4];
    int  nBreak;
    char szNow[32], szNext[32];

    if (szLabel == NULL || szFormat == NULL || szExpr == NULL || *szExpr == '\0')
        return 0;
    if (nLevel >= 1) {
        if (!ACTSYSTEM_GetSkillParam(pChar, nActID, nLevel, anParam))
            return 0;
        ACTSYSTEM_FormatSkill(szNow, sizeof szNow, szFormat, pChar, nActID, szExpr, anParam, bPermille);
    } else if (bPermille) {
        snprintf(szNow, sizeof szNow, szFormat, 0, 0);
    } else {
        snprintf(szNow, sizeof szNow, szFormat, 0);
    }
    if (!ACTSYSTEM_GetSkillParam(pChar, nActID, nLevel + 1, anParam))
        return 0;
    ACTSYSTEM_FormatSkill(szNext, sizeof szNext, szFormat, pChar, nActID, szExpr, anParam, bPermille);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    nBreak = UISkill_GetLabelBreak(szLabel);
    if (nBreak != 0) {
        DrawLabelLine(szLabel, (size_t)nBreak - 1, x, y);
        y += nLineHeight;
    }
    DrawLabelLine(szLabel + nBreak, strlen(szLabel + nBreak), x, y);
    GRPX_SetFontColorFromRGB(0xff, 0, 0);
    UISkill_DrawValueCompare(x, y + nLineHeight, szNow, szNext, 24);
    return nBreak != 0 ? 3 : 2;
}

/* Name invented: the three abilities below each other */
static void DrawAbilities(const SKILLINFO *pInfo, int x, int y, int nLineHeight)
{
    const SKILLDESCBASE_Record *pDesc = SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pInfo->nActID));

    for (int i = 0; i < 3; i++)
        y += nLineHeight *
             UISkill_DrawAbility(x, y, nLineHeight, MEMORYTEXT_GetText(pDesc->nAbilityText[i]),
                                 MEMORYTEXT_GetText(pDesc->nAbilityText[3 + i]),
                                 MEMORYTEXT_GetText_E(pDesc->nValueExpr[i]), pDesc->nFlags4 >> i & 1,
                                 PARTY_GetMenuCharacter(), pInfo->nActID, pInfo->nLevel);
}

/* Name invented: "12 -> 14" for the mana */
static void DrawManaCompare(const SKILLINFO *pInfo, int x, int y)
{
    char szNow[12], szNext[12];

    snprintf(szNow, sizeof szNow, "%d",
             ACT_GetMana(PARTY_GetMenuCharacter(), pInfo->nActID, pInfo->nLevel));
    snprintf(szNext, sizeof szNext, "%d",
             ACT_GetMana(PARTY_GetMenuCharacter(), pInfo->nActID, pInfo->nLevel + 1));
    UISkill_DrawValueCompare(x, y, szNow, szNext, 24);
}

/* 0x1794f8 size 948: at the end of the description, what the next level changes */
void UISkill_DrawDescAbility(void *pSkill, int64_t x, int64_t y, int64_t w, int64_t nLineHeight)
{
    const SKILLINFO *pInfo = pSkill;
    int              nCenter = (int)(x + w / 2);

    if (!(ACTDATABASE_GET(pInfo->nActID)->nFlags & ACT_FLAG_PASSIVE)) {
        GRPX_SetFontColorFromRGB(0xf, 0x7c, 0xf9);
        GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(SYMBOL_MANA), nCenter, (int)y, GRPX_ALIGN_CENTER,
                                0);
        DrawManaCompare(pInfo, nCenter, (int)(y + nLineHeight));
        y += 2 * nLineHeight;
    }
    DrawAbilities(pInfo, nCenter, (int)y, (int)nLineHeight);
}

/* 0x1799e8 size 1168: the same in a popup, with the fonts of the phone version.
 * No callers; the colours were globals of GRP (0x302de8, 0x302e24). */
void UISkill_DrawConfirmLearn(void)
{
    const SKILLINFO *pInfo = ControlSkill_GetSkillInfo(ControlObject_GetCursor(s_pSkillGroup));
    UIRECT rect = ControlObject_GetAbsoluteRect(UIPopupMsg_GetMainControl());
    int    x = (int)(rect.nX + rect.nW / 2), y = (int)rect.nY + 0x24;
    const ACTDATABASE_Record *pAct;
    char   szText[80];

    if (pInfo == NULL)
        return;
    pAct = ACTDATABASE_GET(pInfo->nActID);
    snprintf(szText, sizeof szText, "%s %s%d", MEMORYTEXT_GetText(pAct->nNameText),
             GAMEMENU_GetSymbol(SYMBOL_LEVEL), pInfo->nLevel + 1);
    GRP_nColor = GRP_procGetPixelFromRGB(0xff, 0xff, 0xff);
    MW_Graphic_DrawString(rect.nX + 0x12, rect.nY + 0x10, szText, 0, 4);
    UI_DrawHDotLineIno3(rect.nX + 0x12, (int)rect.nY + 0x1f, rect.nW - 0x28,
                        GRP_procGetPixelFromRGB(0x9c, 0x6d, 0x5a));
    if (!(pAct->nFlags & ACT_FLAG_PASSIVE)) {
        GRP_DrawString(GAMEMENU_GetSymbol(SYMBOL_MANA), x, y, 2);
        DrawManaCompare(pInfo, x, (int)rect.nY + 0x33);
        y = (int)rect.nY + 0x42;
    }
    DrawAbilities(pInfo, x, y, 0xf);
}

/* ---- drawing ------------------------------------------------------------------------------------------ */

/* 0x176670 size 236 */
void UISkill_DrawPartyButton(ControlObject *pButton)
{
    GAMEMENU_DrawPartyButton(pButton, s_pPartyGroup);
}

/* 0x17689c size 260 */
void UISkill_DrawTabButton(ControlObject *pButton)
{
    static const uint8_t s_aTab[UISKILL_PAGE_COUNT][2] = {{0, 0xd}, {1, 2}, {1, 9}};
    int64_t nIndex = UI_GetChildIndex(pButton, s_pTabGroup);
    UIRECT  rect = ControlObject_GetAbsoluteRect(pButton);

    if (nIndex >= 0)
        DrawButtonLoc(s_aTab[nIndex][0], s_aTab[nIndex][1], (int)rect.nX - 1, (int)rect.nY - 6, 1,
                      nIndex == s_nPage ? 0 : 60);
}

/* Name invented: a title in the middle of the settings page */
static void DrawTitle(int nSymbol, int x, int y)
{
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(nSymbol), x, y, GRPX_ALIGN_CENTER, 3);
}

/* 0x1784ac size 992 */
void UISkill_Draw(void)
{
    UIRECT rect;

    GAMEMENU_DrawOtherPartyButtons(s_apParty);
    for (int i = 0; i < UISKILL_PAGE_COUNT; i++)
        if (i != s_nPage)
            ControlButton_Draw(s_apTab[i]);
    rect = ControlObject_GetAbsoluteRect(s_pSkillPage);
    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    ControlButton_Draw(s_apParty[PARTY_nMenuIndex]);
    ControlButton_Draw(s_apTab[s_nPage]);
    if (s_nPage == UISKILL_PAGE_SETTING) {
        rect = ControlObject_GetAbsoluteRect(s_pSettingPage);
        DrawTitle(SYMBOL_DEFAULT_ATTACK, (int)(rect.nX + rect.nW / 2), (int)rect.nY + 0x28);
        for (int i = 0; i < AUTOATTACK_COUNT; i++)
            ControlButton_Draw(s_apAuto[i]);
    } else {
        ControlScroll_Draw(s_nPage == UISKILL_PAGE_AI ? s_pAIScroll : s_pSkillScroll);
    }
    rect = ControlObject_GetAbsoluteRect(s_pMain);
    UI_FillBorderRect((int)rect.nX + 0x219, (int)rect.nY, 0x199, 0x35);
    if (!s_bMercenary) {
        const char *szLabel = GAMEMENU_GetSymbol(SYMBOL_SKILL_POINT);

        GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
        GRPX_DrawStringWithFont(szLabel, (int)rect.nX + 0x23f, (int)rect.nY + 0xe, LEFT, 0);
        GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
        UIPorting_DrawNumber(CHAR_GetSkillPoint(PARTY_GetMenuCharacter()),
                             (int)rect.nX + 0x241 +
                                 GRPX_GetTextWidthWithFont(szLabel, strlen(szLabel), 0),
                             (int)rect.nY + 0xe, 0, 0);
        ControlButton_Draw(s_pReset);
    }
    rect = ControlObject_GetAbsoluteRect(UIDesc_GetControl());
    UI_DrawBorderRect((int)rect.nX, (int)rect.nY + 0x31, 0x199, 0x17e);
}

/* 0x17840c size 160: scrolling closes the description */
void UISkill_Process(void)
{
    if (s_nPage == UISKILL_PAGE_AI) {
        ControlScroll_Process(s_pAIScroll);
        if (ControlScroll_IsRun(s_pAIScroll)) {
            if (UIDesc_IsOn()) {
                UIDesc_SetOff();
                UISkill_ResetSkillControlState();
            }
            UISkill_ResetAIButtonState();
        }
    } else if (s_nPage == UISKILL_PAGE_SKILL) {
        ControlScroll_Process(s_pSkillScroll);
        if (ControlScroll_IsRun(s_pSkillScroll) && UIDesc_IsOn()) {
            UIDesc_SetOff();
            UISkill_ResetSkillControlState();
        }
    }
}

/* ---- keys -------------------------------------------------------------------------------------------------- */

/* 0x17aa08 size 108 */
void UISkill_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos)
{
    int64_t nMin;

    if (pScroll == NULL || pScroll->nViewSize >= pScroll->nContentSize)
        return;
    nMin = pScroll->nViewSize - pScroll->nContentSize;
    pScroll->nState = CONTROLSCROLL_IDLE;
    pScroll->nVelocity = 0;
    if (nPos > pScroll->nMaxPos)
        pScroll->nPos = pScroll->nMaxPos;
    else
        pScroll->nPos = nPos < nMin ? nMin : nPos;
    if (pScroll->pTargetGroup != NULL)
        ControlObject_SetPoint(pScroll->pTargetGroup,
                               ControlObject_GetRelativePoint(pScroll->pTargetGroup).nX,
                               pScroll->nPos);
}

/* 0x17a410 size 264: scrolls until pControl is inside. (sic) always compared
 * with the area of the first page; the other's lies in the same place */
void UISkill_AdjustScrollPosition(CONTROLSCROLL *pScroll, ControlObject *pControl)
{
    UIRECT  rect, area;
    int64_t nMove = 0;

    if (pScroll == NULL || pScroll->nViewSize >= pScroll->nContentSize)
        return;
    rect = ControlObject_GetAbsoluteRect(pControl);
    area = ControlObject_GetAbsoluteRect(s_pSkillScroll);
    if (rect.nY < area.nY)
        nMove = area.nY - rect.nY + 0x1e;
    else if (rect.nY + rect.nH > area.nY + area.nH)
        nMove = area.nY + area.nH - (rect.nY + rect.nH) - 0x1e;
    if (nMove != 0)
        UISkill_SetScrollPosition(pScroll, pScroll->nPos + nMove);
}

/* Name invented */
static void EnterIconNode(const UI_BUTTON_NODE *pNode, ControlObject *pPage, ControlObject *pScroll)
{
    if (pNode == NULL || pPage == NULL || pNode->pControl == NULL ||
        ControlObject_GetActive(pNode->pControl) != CONTROL_ACTIVE_ON)
        return;
    GAMEMENU_SetCursorToChild(s_pMain, pPage);
    TouchHandle_SetCursor(pScroll, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    UISkill_SkillMainExe(pNode->pControl);
    UISkill_AdjustScrollPosition(ControlObject_GetData(pScroll), pNode->pControl);
    if (ControlObject_GetUserType(pNode->pControl) == CONTROL_USERTYPE_BUTTON)
        ControlButton_SetState(pNode->pControl, CONTROLBUTTON_PRESSED);
}

/* 0x178168 size 240 */
void UISkill_OnEnterSkillIconNode(UI_BUTTON_NODE *pNode)
{
    EnterIconNode(pNode, s_pSkillPage, s_pSkillScroll);
}

/* 0x178258 size 240 */
void UISkill_OnEnterSkillAIIconNode(UI_BUTTON_NODE *pNode)
{
    EnterIconNode(pNode, s_pAIPage, s_pAIScroll);
}

/* 0x178348 size 196 */
void UISkill_OnEnterSkillSettingButtonNode(UI_BUTTON_NODE *pNode)
{
    if (pNode == NULL || s_pSettingPage == NULL || pNode->pControl == NULL ||
        ControlObject_GetActive(pNode->pControl) != CONTROL_ACTIVE_ON)
        return;
    GAMEMENU_SetCursorToChild(s_pMain, s_pSettingPage);
    TouchHandle_SetCursor(s_pSettingPage, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    ControlButton_SetState(pNode->pControl, CONTROLBUTTON_PRESSED);
}

/* 0x17a518, 0x17a920 size 4 each */
void UISkill_OnExitSkillIconNode(UI_BUTTON_NODE *pNode)
{
    (void)pNode;
}
void UISkill_OnExitSkillAIIconNode(UI_BUTTON_NODE *pNode)
{
    (void)pNode;
}

/* 0x17a9cc size 60 */
void UISkill_OnExitSkillSettingButtonNode(UI_BUTTON_NODE *pNode)
{
    if (pNode->pControl != NULL &&
        ControlObject_GetUserType(pNode->pControl) == CONTROL_USERTYPE_BUTTON)
        ControlButton_SetState(pNode->pControl, CONTROLBUTTON_NORMAL);
}

/* Name invented: nodes one after the other, the last one back to the first. A
 * list ends with -1. */
static void LinkRing(UI_BUTTON_NODE *aNode, const int8_t *pList,
                     void (*fpLink)(UI_BUTTON_NODE *, UI_BUTTON_NODE *))
{
    for (int i = 0; pList[i] >= 0; i++)
        fpLink(&aNode[pList[i]], &aNode[pList[pList[i + 1] >= 0 ? i + 1 : 0]]);
}

/* 0x17a51c size 584: slot numbers go down the columns 0..5, 6..8, 9..14, 15..16 */
void UISkill_InitGraph(void)
{
    static const int8_t s_aRow[][6] = {{0, 6, 9, -1},  {1, 10, -1},     {2, 7, 11, -1},
                                       {3, 12, -1},    {4, 8, 13, -1},  {5, 14, -1}};
    static const int8_t s_aMercenaryRow[][6] = {{0, 6, 9, 15, -1}, {1, 10, -1}, {2, 7, 11, 16, -1},
                                                {3, 12, -1},       {4, 8, 13, -1}, {5, 14, -1}};
    static const int8_t s_aColumn[][8] = {
        {0, 1, 2, 3, 4, 5, -1}, {6, 7, 8, -1}, {9, 10, 11, 12, 13, 14, -1}, {15, 16, -1}};

    s_SkillGraph.pCurrent = &s_aSkillNode[0];
    s_SkillGraph.fpOnSelect = UISkill_OnEnterSkillIconNode;
    s_SkillGraph.fpOnDeselect = UISkill_OnExitSkillIconNode;
    for (int i = 0; i < 6; i++)
        LinkRing(s_aSkillNode, s_bMercenary ? s_aMercenaryRow[i] : s_aRow[i],
                 UI_BUTTON_NODE_LinkNodeLeftRight);
    for (int i = 0; i < (s_bMercenary ? 4 : 3); i++)
        LinkRing(s_aSkillNode, s_aColumn[i], UI_BUTTON_NODE_LinkNodeUpDown);
}

/* 0x17a764 size 444 */
void UISkill_InitAIGraph(void)
{
    static const int8_t s_aRow[][3] = {{0, 6, -1}, {2, 7, -1}, {4, 8, -1}};
    static const int8_t s_aColumn[][7] = {{0, 1, 2, 3, 4, 5, -1}, {6, 7, 8, -1}};
    UI_BUTTON_NODE *const s_apNode[2] = {s_aAINode, s_aAIButtonNode};

    s_AIGraph.pCurrent = &s_aAINode[0];
    s_AIGraph.fpOnSelect = UISkill_OnEnterSkillAIIconNode;
    s_AIGraph.fpOnDeselect = UISkill_OnExitSkillAIIconNode;
    s_AIButtonGraph.pCurrent = &s_aAIButtonNode[0];
    s_AIButtonGraph.fpOnSelect = NULL;
    s_AIButtonGraph.fpOnDeselect = NULL;
    for (int n = 0; n < 2; n++) {
        for (int i = 0; i < 3; i++)
            LinkRing(s_apNode[n], s_aRow[i], UI_BUTTON_NODE_LinkNodeLeftRight);
        for (int i = 0; i < 2; i++)
            LinkRing(s_apNode[n], s_aColumn[i], UI_BUTTON_NODE_LinkNodeUpDown);
    }
}

/* 0x17a924 size 168 */
void UISkill_InitSettingGraph(void)
{
    static const int8_t s_aRow[] = {0, 1, 2, -1};

    s_SettingGraph.pCurrent = &s_aSettingNode[0];
    s_SettingGraph.fpOnSelect = UISkill_OnEnterSkillSettingButtonNode;
    s_SettingGraph.fpOnDeselect = UISkill_OnExitSkillSettingButtonNode;
    LinkRing(s_aSettingNode, s_aRow, UI_BUTTON_NODE_LinkNodeLeftRight);
}

/* 0x179f8c size 812 */
void UISkill_PressButtonEvent(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER)) {
        int nSize = PARTY_GetSize();

        UI_BUTTON_NODE_PressNode(
            &s_aPartyNode[nSize != 0 ? (PARTY_nMenuIndex + 1) % nSize : PARTY_nMenuIndex]);
        SOUNDSYSTEM_Play(1);
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_PAGE)) {
        UI_BUTTON_NODE_PressNode(&s_aTabNode[(s_nPage + 1) % UISKILL_PAGE_COUNT]);
        SOUNDSYSTEM_Play(1);
    }
    if (!KEY_bPressed)
        return;
    if (KEY_nCode == RESET_KEY) { /* PORT */
        UISkill_ButtonResetExe(s_pReset);
        return;
    }
    if (s_nPage == UISKILL_PAGE_SETTING) {
        GAMEMENU_PressGraphKeys(&s_SettingGraph);
        return;
    }
    if (s_nPage == UISKILL_PAGE_SKILL) {
        GAMEMENU_PressGraphKeys(&s_SkillGraph);
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
            UI_BUTTON_NODE_PressNode(&s_LearnNode);
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_SHORTCUT_5))
            UI_BUTTON_NODE_PressNode(&s_ShortcutNode);
    } else {
        GAMEMENU_PressGraphKeys(&s_AIGraph);
        GAMEMENU_PressGraphKeys(&s_AIButtonGraph);
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_UP))
        UIDesc_ScrollKeyEvent(0);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DESC_DOWN))
        UIDesc_ScrollKeyEvent(1);
}

/* 0x17a2b8 size 344 */
void UISKill_ReleaseButtonEvent(void)
{
    int bOK = KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK);

    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER))
        UI_BUTTON_NODE_ReleaseNode(&s_aPartyNode[PARTY_nMenuIndex]);
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_PAGE)) /* (sic) by now one too far */
        UI_BUTTON_NODE_ReleaseNode(&s_aTabNode[(s_nPage + 1) % UISKILL_PAGE_COUNT]);
    if (s_nPage == UISKILL_PAGE_SETTING) {
        if (bOK)
            UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_SettingGraph);
    } else if (s_nPage == UISKILL_PAGE_AI) {
        if (bOK)
            UISkill_ButtonAIExe(s_AIButtonGraph.pCurrent->pControl);
    } else {
        if (bOK)
            UI_BUTTON_NODE_ReleaseNode(&s_LearnNode);
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_SHORTCUT_5))
            UI_BUTTON_NODE_ReleaseNode(&s_ShortcutNode);
    }
}

/* ---- the scene ----------------------------------------------------------------------------------------------- */

/* 0x2070a0 size 128 */
int64_t Skill_ButtonBackExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    if (tutorialstate == 8) {
        t_levelupsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    } else if (tutorialstate == 0xb || tutorialstate == 0xc) {
        t_inappitemsaveinfo = 1;
        tutorialstate = Tutorialgetstate();
    }
    return CONTROL_HANDLED;
}

/* 0x207008 size 152 */
void Scene_Init_POPUP_SC_SKILL(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, Skill_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    /* PORT: before the description, which lies over the bar and would take the touch */
    s_pReset = GAMEMENU_CreateButton(s_pBase, UISkill_ButtonResetExe, UISkill_DrawResetButton,
                                     CONTROL_CALL_ON_RELEASE, 0, 0, RESET_WIDTH, RESET_HEIGHT);
    ControlObject_SetFocusType(s_pReset, 0);
    UISkill_SetSceneSubControl(UIGameMenu_CreateSubControl(s_pBase));
    UISkill_CreateMain(UIGameMenu_CreateMainControl(s_pBase));
    UISkill_Enter();
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, GAMEMENU_SKILL);
}

/* 0x207370 size 324 */
static void Scene_Draw_POPUP_SC_SKILL(void)
{
    GAMEMENU_DrawBackground();
    GRPX_Start();
    GAMEMENU_DrawTabs(s_pBack, s_pMenuGroup);
    UISkill_Draw();
    UIDesc_Draw();
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && tutorialstate == 0xb)
        TutorialMenuDescription();
    GRPX_End();
}

/* 0x207120 size 32 */
void Scene_Process_POPUP_SC_SKILL(void)
{
    UISkill_Process();
    UIDesc_Process();
    Scene_Draw_POPUP_SC_SKILL();
}

/* 0x207140 size 72 */
void Scene_Terminate_POPUP_SC_SKILL(void)
{
    UISKill_Terminate();
    TouchHandle_DeleteControl(s_pBase);
    PLAYER_MakeShortcut(PLAYER_pActivePlayer);
    PLAYER_nShortcutIndex = (uint8_t)UIGameMenu_GetGamePlayShortcutIndex();
}

/* 0x2074b4 size 28 */
void Scene_Resume_POPUP_SC_SKILL(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x207238 size 108 */
static void Scene_Event_KeyPress_POPUP_SC_SKILL(void)
{
    if (!KEY_bPressed)
        return;
    GAMEMENU_PressTabKeys();
    UISkill_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x2072a4 size 204 */
static void Scene_Event_KeyRelease_POPUP_SC_SKILL(void)
{
    if (!KEY_bReleased || GAMEMENU_ReleaseTabKeys())
        return;
    UISKill_ReleaseButtonEvent();
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        Skill_ButtonBackExe(NULL);
    KEY_bPressed = 0;
}

/* 0x207188 size 176 */
int64_t Scene_Event_POPUP_SC_SKILL(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_SKILL();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_SKILL();
    return 0;
}
