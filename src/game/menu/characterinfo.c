/* characterinfo.c - the first tab of the menu: who the character is, life, mana
 * and experience, the stats and what comes of them. The points of new levels are
 * distributed here (hero only): StatDivide_*. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/data/tables.h"
#include "game/hud/hud_extern.h"
#include "game/menu/entername.h"
#include "game/menu/gamemenu.h"
#include "game/menu/herolookmenu.h"
#include "game/menu/menu.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/uiporting.h"

#define IMAGE IMGSYS_UI_003
#define LEFT  GRPX_ALIGN_LEFT
#define RIGHT GRPX_ALIGN_RIGHT

#define SYMBOL_EXPERIENCE  0x26
#define SYMBOL_LIFE        0x27
#define SYMBOL_MANA        0x28
#define SYMBOL_STATUSPOINT 0x37
#define SYMBOL_SKILLPOINT  0x50

#define TEXTDATA_APPLY_POINTS 0x38

#define COLOR_LABEL() GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e)
#define COLOR_VALUE() GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff)

static ControlObject *s_pBase;                       /* 0x303e30 */
static ControlObject *s_pBack;                       /* 0x303e38 */
static ControlObject *s_pMenuGroup;                  /* 0x303e40 */
static ControlObject *s_pMain;                       /* 0x303e48 */
static ControlObject *s_pPartyGroup;                 /* 0x303e50 */
static ControlObject *s_apParty[PARTY_MAX];          /* 0x303e58 */
static UI_BUTTON_NODE s_aPartyNode[PARTY_MAX];       /* 0x303e70 */
static ControlObject *s_pInfoGroup;                  /* 0x303ee8 */
static ControlObject *s_pOpenAdjust;                 /* 0x303ef0 */
static UI_BUTTON_NODE s_OpenAdjustNode;              /* 0x303ef8 */
static ControlObject *s_pAdjustGroup;                /* 0x303f20 */
static ControlObject *s_pCloseAdjust;                /* 0x303f28 */
static UI_BUTTON_NODE s_CloseAdjustNode;             /* 0x303f30 */
static UI_BUTTON_NODE s_aMinusNode[CHAR_STAT_COUNT]; /* 0x303f58 */
static UI_BUTTON_NODE s_aPlusNode[CHAR_STAT_COUNT];  /* 0x304020 */
static ControlObject *s_pMinusGroup;                 /* 0x304110 */
static ControlObject *s_apMinus[CHAR_STAT_COUNT];    /* 0x304118 */
static ControlObject *s_pPlusGroup;                  /* 0x304140 */
static ControlObject *s_apPlus[CHAR_STAT_COUNT];     /* 0x304148 */
static UI_BUTTON_GRAPH s_InfoGraph;                  /* 0x304178 */
static UI_BUTTON_GRAPH s_AdjustGraph;                /* 0x304190 */
static ControlObject *s_pLook, *s_pName;             /* PORT: "Change look", "Change name" */
static int s_bNaming;                                /* PORT: ENTERNAME is created */
static int s_bSkipOK;                                /* PORT: Enter closed another screen and is still down */
static uint8_t s_bOther;                             /* 0x3041a8 not the hero: nothing to change */
static uint8_t s_bAdjust;                            /* 0x3041a9 the points are being given out */
static int64_t s_nPoint;                             /* 0x3041b0 left */
static int64_t s_anAdd[CHAR_STAT_COUNT];             /* 0x3041c0 given to each stat */

/* ---- StatDivide ---------------------------------------------------------------------------
 * PORT: the original compares the points with a hidden copy before each use and
 * ends the program when they differ; that is left out. The copy itself is kept
 * up to date for the test in SAVE. */

/* 0x201020 size 104 */
void StatDivide_Init(void)
{
    s_nPoint = CHAR_GetStatusPoint(PLAYER_pMainPlayer);
    SV_InfoStatPointSet((int)s_nPoint);
    memset(s_anAdd, 0, sizeof s_anAdd);
}

/* 0x200cfc size 136 */
void StatDivide_SubtractStat(int64_t nStat)
{
    if (nStat < 0 || nStat >= CHAR_STAT_COUNT || s_anAdd[nStat] <= 0)
        return;
    s_anAdd[nStat]--;
    s_nPoint++;
    SV_InfoStatPointSet((int)s_nPoint);
    SOUNDSYSTEM_Play(2);
}

/* 0x200d84 size 140 */
void StatDivide_AddStat(int64_t nStat)
{
    if (nStat < 0 || nStat >= CHAR_STAT_COUNT || s_nPoint <= 0)
        return;
    s_nPoint--;
    s_anAdd[nStat]++;
    SV_InfoStatPointSet((int)s_nPoint);
    SOUNDSYSTEM_Play(2);
}

/* 0x201088 size 60 */
int StatDivide_IsStatPlus(void)
{
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        if (s_anAdd[i] > 0)
            return 1;
    return 0;
}

/* Name invented: the end of OKApply and CancelApply */
static void StartOver(void)
{
    StatDivide_Init();
    if (s_bAdjust)
        CharacterInfo_SetDivedeButtonState();
    if (tutorialstate == 9)
        tutorialdraw = 1;
}

/* 0x2010c4 size 432 */
void StatDivide_OKApply(intptr_t nParam)
{
    (void)nParam;
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        CHAR_SetStatMain(PLAYER_pMainPlayer, i,
                         CHAR_GetStatMain(PLAYER_pMainPlayer, i) + (int)s_anAdd[i]);
    SV_MainCharacterSet(PLAYER_pMainPlayer);
    CHAR_SetStatusPoint(PLAYER_pMainPlayer, (int)s_nPoint);
    SV_TStatPointSet((int)s_nPoint);
    StartOver();
}

/* 0x201274 size 160 */
void StatDivide_CancelApply(intptr_t nParam)
{
    (void)nParam;
    StartOver();
}

/* ---- the state of the screen ---------------------------------------------------------------- */

/* 0x200eb4 size 168 */
void CharacterInfo_ResetState(void)
{
    if (PARTY_GetMenuCharacter() == PLAYER_pMainPlayer) {
        s_bOther = 0;
        ControlObject_SetActive(s_pInfoGroup, 1);
        if (KEY_usingInputCategory == 0 && s_OpenAdjustNode.pControl != NULL) {
            s_InfoGraph.pCurrent = &s_OpenAdjustNode;
            UICharInfo_OnEnterInfoButtonNode(&s_OpenAdjustNode);
        }
    } else {
        s_bOther = 1;
        ControlObject_SetActive(s_pInfoGroup, 0);
    }
    ControlObject_SetActive(s_pAdjustGroup, 0);
    s_bAdjust = 0;
    ControlObject_SetActive(s_pLook, !s_bOther); /* PORT */
    ControlObject_SetActive(s_pName, !s_bOther);
}

/* 0x201314 size 328 */
void CharacterInfo_SetDivedeButtonState(void)
{
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        ControlButton_SetOn(s_apPlus[i], s_nPoint > 0);
        ControlButton_SetOn(s_apMinus[i], s_anAdd[i] > 0);
    }
    if (KEY_usingInputCategory == 0 && s_AdjustGraph.pCurrent != NULL)
        UICharInfo_OnEnterStatAdjustButtonNode(s_AdjustGraph.pCurrent);
}

/* 0x200e10 size 164 */
void CharacterInfo_SetPartyButton(void)
{
    GAMEMENU_SetPartyButton(s_pPartyGroup, s_apParty);
}

/* 0x20145c size 100: leaving with points given out: apply them? */
void CharacterInfo_ProcessExitAdjustStat(void)
{
    if (!StatDivide_IsStatPlus())
        return;
    s_bAdjust = 0;
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_APPLY_POINTS, 0, 0, StatDivide_OKApply,
                                       StatDivide_CancelApply, 0);
}

/* ---- buttons ---------------------------------------------------------------------------------- */

/* 0x1fea68 size 192 */
int64_t CharacterInfo_ButtonBackExe(ControlObject *pButton)
{
    SOUNDSYSTEM_Play(0);
    if (StatDivide_IsStatPlus()) {
        CharacterInfo_ButtonCloseAdjustExe(pButton);
        return CONTROL_HANDLED;
    }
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

/* 0x1feb28 size 304 */
int64_t CharacterInfo_ButtonPartyExe(ControlObject *pButton)
{
    int64_t nIndex = ControlObject_GetCursorIndex(s_pPartyGroup);

    (void)pButton;
    SOUNDSYSTEM_Play(1);
    if (nIndex != PARTY_nMenuIndex) {
        PARTY_SetMenuIndex((int)nIndex);
        CharacterInfo_ResetState();
        StatDivide_Init();
    }
    return CONTROL_HANDLED;
}

/* 0x1fec58 size 236 */
void CharacterInfo_DrawPartyButton(ControlObject *pButton)
{
    GAMEMENU_DrawPartyButton(pButton, s_pPartyGroup);
}

/* 0x1fed44 size 176 */
int64_t CharacterInfo_ButtonOpenAdjustExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    if (tutorialstate == 8) {
        tutorialstate = 9;
        tutorialdraw = 0;
    }
    s_bAdjust = 1;
    ControlObject_SetActive(s_pInfoGroup, 0);
    ControlObject_SetActive(s_pAdjustGroup, 1);
    if (KEY_usingInputCategory == 0 && s_CloseAdjustNode.pControl != NULL) {
        UICharInfo_OnEnterStatAdjustButtonNode(&s_CloseAdjustNode);
        s_AdjustGraph.pCurrent = &s_CloseAdjustNode;
    }
    CharacterInfo_SetDivedeButtonState();
    return CONTROL_HANDLED;
}

/* 0x1fedf4 size 328 */
void CharacterInfo_DrawOpenAdjustButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)rect.nX, y = (int)rect.nY;

    MENU_DrawLoc(IMAGE, 0x1a, x, y, LEFT, 1);
    if (MENU_IsPressed(pButton) || (tutorialdraw && tutorialstate == 8 && g_nGlobalFrame % 10 < 4))
        MENU_DrawLoc(IMAGE, 0x26, x - 6, y - 6, LEFT, 2);
}

/* 0x1fef3c size 312 */
int64_t CharacterInfo_ButtonCloseAdjustExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    s_bAdjust = 0;
    ControlObject_SetActive(s_pInfoGroup, 1);
    ControlObject_SetActive(s_pAdjustGroup, 0);
    CharacterInfo_ProcessExitAdjustStat();
    CharacterInfo_ResetState();
    return CONTROL_HANDLED;
}

/* 0x1ff074 size 244 */
void CharacterInfo_DrawCloseAdjustButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    x = (int)rect.nX, y = (int)rect.nY;

    MENU_DrawLoc(IMAGE, 0x19, x, y, LEFT, 1);
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(IMAGE, 0x26, x - 6, y - 6, LEFT, 2);
}

/* 0x1ff168 size 136 */
int64_t CharacterInfo_ButtonStatMinusExe(ControlObject *pButton)
{
    StatDivide_SubtractStat(UI_GetChildIndex(pButton, s_pMinusGroup));
    CharacterInfo_SetDivedeButtonState();
    return CONTROL_HANDLED;
}

/* 0x1ff31c size 140 */
int64_t CharacterInfo_ButtonStatPlusExe(ControlObject *pButton)
{
    StatDivide_AddStat(UI_GetChildIndex(pButton, s_pPlusGroup));
    CharacterInfo_SetDivedeButtonState();
    return CONTROL_HANDLED;
}

/* Name invented: how strongly the light on a stat button covers it, or -1: with
 * keys an unusable button can be the chosen one */
static int GetStatButtonGlow(const ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);

    if (pData->nState != CONTROLBUTTON_PRESSED)
        return -1;
    if (pData->bOn)
        return 0;
    return KEY_usingInputCategory == 0 ? 75 : -1;
}

/* 0x1ff1f0 size 300 */
void CharacterInfo_DrawStatMinusButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    bOn = ((const CONTROLBUTTON *)ControlObject_GetData(pButton))->bOn;
    int    nGlow = GetStatButtonGlow(pButton);

    GAMEMENU_DrawAlpha(IMAGE, 0x24, (int)rect.nX, (int)rect.nY, LEFT, 1, bOn ? 0 : 80);
    if (nGlow >= 0)
        GAMEMENU_DrawAlpha(IMAGE, 0x25, (int)rect.nX, (int)rect.nY, LEFT, 2, nGlow);
}

/* 0x1ff3a8 size 320: the same picture, mirrored */
void CharacterInfo_DrawStatPlusButton(ControlObject *pButton)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);
    int    bOn = ((const CONTROLBUTTON *)ControlObject_GetData(pButton))->bOn;
    int    nGlow = GetStatButtonGlow(pButton);
    int    x = (int)(rect.nX + rect.nW), y = (int)rect.nY;

    GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE), x, y, IMGSYS_GetLoc(IMAGE, 0x24), LEFT, 1,
                      bOn ? 0 : 80, 0);
    if (nGlow >= 0)
        GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE), x, y, IMGSYS_GetLoc(IMAGE, 0x25), LEFT, 2, nGlow,
                          0);
}

/* ---- keys ---------------------------------------------------------------------------------------- */

/* Name invented: shows a node of pGroup as chosen */
static void EnterNode(const UI_BUTTON_NODE *pNode, ControlObject *pGroup)
{
    if (pNode == NULL || pGroup == NULL || pNode->pControl == NULL ||
        ControlObject_GetActive(pNode->pControl) != CONTROL_ACTIVE_ON)
        return;
    GAMEMENU_SetCursorToChild(s_pMain, pGroup);
    TouchHandle_SetCursor(pGroup, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
    ControlButton_SetState(pNode->pControl, CONTROLBUTTON_PRESSED);
}

/* Name invented */
static void ExitNode(const UI_BUTTON_NODE *pNode)
{
    if (pNode->pControl != NULL)
        ControlButton_SetState(pNode->pControl, CONTROLBUTTON_NORMAL);
}

/* 0x200c38 size 196 */
void UICharInfo_OnEnterStatAdjustButtonNode(UI_BUTTON_NODE *pNode)
{
    EnterNode(pNode, s_pAdjustGroup);
}

/* 0x20192c size 32 */
void UICharInfo_OnExitStatAdjustButtonNode(UI_BUTTON_NODE *pNode)
{
    ExitNode(pNode);
}

/* 0x200f5c size 196 */
void UICharInfo_OnEnterInfoButtonNode(UI_BUTTON_NODE *pNode)
{
    EnterNode(pNode, s_pInfoGroup);
}

/* 0x20190c size 32 */
void UICharInfo_OnExitInfoButtonNode(UI_BUTTON_NODE *pNode)
{
    ExitNode(pNode);
}

/* 0x20194c size 44 */
void UICharInfo_InitInfoButtonGraph(void)
{
    s_InfoGraph.pCurrent = &s_OpenAdjustNode;
    s_InfoGraph.fpOnSelect = UICharInfo_OnEnterInfoButtonNode;
    s_InfoGraph.fpOnDeselect = UICharInfo_OnExitInfoButtonNode;
}

/* 0x201978 size 336: close button and the two columns, in a ring. PORT:
 * offline, "initialize stat points" for gems was a button below them. */
void UICharInfo_InitStatAdjustButtonGraph(void)
{
    const int nLast = CHAR_STAT_COUNT - 1;

    s_AdjustGraph.pCurrent = &s_CloseAdjustNode;
    s_AdjustGraph.fpOnSelect = UICharInfo_OnEnterStatAdjustButtonNode;
    s_AdjustGraph.fpOnDeselect = UICharInfo_OnExitStatAdjustButtonNode;
    UI_BUTTON_NODE_LinkNodeUpDown(&s_CloseAdjustNode, &s_aPlusNode[0]);
    UI_BUTTON_NODE_LinkNodeToUp(&s_CloseAdjustNode, &s_aMinusNode[0]);
    for (int i = 0; i < nLast; i++) {
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aMinusNode[i], &s_aMinusNode[i + 1]);
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aPlusNode[i], &s_aPlusNode[i + 1]);
    }
    UI_BUTTON_NODE_LinkNodeUpDown(&s_aPlusNode[nLast], &s_CloseAdjustNode);
    UI_BUTTON_NODE_LinkNodeToDown(&s_aMinusNode[nLast], &s_CloseAdjustNode);
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aMinusNode[i], &s_aPlusNode[i]);
        UI_BUTTON_NODE_LinkNodeLeftRight(&s_aPlusNode[i], &s_aMinusNode[i]);
    }
}

/* 0x201660 size 384 */
void UICharInfo_PressButtonEvent(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER)) {
        int nSize = PARTY_GetSize();

        UI_BUTTON_NODE_PressNode(
            &s_aPartyNode[nSize != 0 ? (PARTY_nMenuIndex + 1) % nSize : PARTY_nMenuIndex + 1]);
        SOUNDSYSTEM_Play(1);
    }
    if (KEY_bPressed)
        GAMEMENU_PressGraphKeys(s_bAdjust ? &s_AdjustGraph : &s_InfoGraph);
}

/* 0x2017e0 size 300 */
void UICharInfo_ReleaseButtonEvent(void)
{
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_NEXT_MENUMEMBER)) {
        UI_BUTTON_NODE_ReleaseNode(&s_aPartyNode[PARTY_nMenuIndex]);
        CharacterInfo_ResetState();
    }
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK))
        UI_BUTTON_GRAPH_ReleaseSelectedObject(s_bAdjust ? &s_AdjustGraph : &s_InfoGraph);
}

/* ---- drawing ---------------------------------------------------------------------------------------- */

/* 0x20094c size 120: "nValue / nMax", x is the middle of the stroke */
void CharacterInfo_DrawInfoValue(int x, int y, int nValue, int nMax)
{
    GRPX_DrawStringWithFont("/", x, y, GRPX_ALIGN_CENTER, 0);
    UIPorting_DrawNumber(nValue, x - 7, y, RIGHT, 0);
    UIPorting_DrawNumber(nMax, x + 6, y, LEFT, 0);
}

/* 0x2009c4 size 36 */
void CharacterInfo_DrawInfoValuePercent(int x, int y, int64_t nValue, int64_t nMax)
{
    UIPorting_DrawNumberPercent(nMax != 0 ? nValue * 100 / nMax : 0, x, y, LEFT, 0);
}

/* 0x2009e8 size 564: eleven lines of attributes */
void CharacterInfo_InfoDraw(int x, int y)
{
    static const uint8_t s_aSymbol[] = {41, 42, 45, 46, 47, 43, 48, 49, 50, 51, 52}; /* 0xb40d8 */
    CHAR *pChar = PARTY_GetMenuCharacter();

    for (size_t i = 0; i < sizeof s_aSymbol; i++) {
        int nValue = 0;
        int bNumber = 0; /* else per mille */

        COLOR_LABEL();
        GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(s_aSymbol[i]), x, y, LEFT, 1);
        COLOR_VALUE();
        switch (i) {
        case 0:
            nValue = CHAR_GetNormalDamage(pChar);
            bNumber = 1;
            break;
        case 1:
            nValue = CHAR_GetNormalMagicDamage(pChar);
            bNumber = 1;
            break;
        case 2:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_RATE);
            break;
        case 3:
            nValue = CHAR_GetHitRate1000(pChar, NULL);
            break;
        case 4:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_DMG);
            break;
        case 5:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE);
            nValue = (CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE_RATE) + 1000) * nValue / 1000;
            bNumber = 1;
            break;
        case 6:
            nValue = CHAR_GetDisplayDamageReduceRate(pChar);
            break;
        case 7:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_MAGIC_RESIST);
            break;
        case 8:
            nValue = CHAR_GetNormalEvasionRate1000(pChar);
            break;
        case 9:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_WEAPON_BLOCK_RATE);
            break;
        default:
            nValue = CHAR_GetAttr(pChar, CHAR_ATTR_SHIELD_BLOCK_RATE);
            break;
        }
        if (bNumber)
            UIPorting_DrawNumber(nValue, x + 0xbb, y, RIGHT, 1);
        else
            UIPorting_DrawNumberPercent2(nValue, x + 0xbb, y, RIGHT, 1);
        y += (int)GRPX_GetFontHeight(1) + 10;
    }
}

/* ---- PORT: another look and name for the hero, not in the original --------------------------------- */

#define LOOK_KEY       40 /* Android's key codes of L and N; this tab has no other use for them */
#define NAME_KEY       42
#define CHANGE_WIDTH   202
#define CHANGE_HEIGHT  44

static int64_t CharacterInfo_ButtonLookExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(2);
    HEROLOOKMENU_OpenInGame(PLAYER_pMainPlayer);
    return CONTROL_HANDLED;
}

static void CharacterInfo_OnName(void)
{
    HERONAME_Rename(MAINMENU_szHeroName);
}

static int64_t CharacterInfo_ButtonNameExe(ControlObject *pButton)
{
    (void)pButton;
    if (s_bNaming)
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(2);
    ENTERNAME_Create(CharacterInfo_OnName); /* only now: it has a text field of the system */
    ENTERNAME_OpenInGame();
    s_bNaming = 1;
    return CONTROL_HANDLED;
}

static void CharacterInfo_CloseName(void)
{
    if (s_bNaming)
        ENTERNAME_Destroy();
    s_bNaming = 0;
}

static void CharacterInfo_DrawLookButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Change look (L)" : "Change look", 1);
}

static void CharacterInfo_DrawNameButton(ControlObject *pButton)
{
    GAMEMENU_DrawTextButton(pButton, APP_IsGooglePlayGamesPC() ? "Change name (N)" : "Change name", 1);
}

static void CharacterInfo_CreateChangeControl(void)
{
    const int y = (int)ControlObject_GetRelativeRect(s_pMain).nY + 0x1af + 12;

    s_pLook = GAMEMENU_CreateButton(s_pBase, CharacterInfo_ButtonLookExe, CharacterInfo_DrawLookButton,
                                    CONTROL_CALL_ON_RELEASE, 0x55, y, CHANGE_WIDTH, CHANGE_HEIGHT);
    s_pName = GAMEMENU_CreateButton(s_pBase, CharacterInfo_ButtonNameExe, CharacterInfo_DrawNameButton,
                                    CONTROL_CALL_ON_RELEASE, 0x55 + 0x199 - CHANGE_WIDTH, y, CHANGE_WIDTH,
                                    CHANGE_HEIGHT);
    ControlObject_SetFocusType(s_pLook, 0);
    ControlObject_SetFocusType(s_pName, 0);
}

/* Name invented: the width of a SYMBOLBASE text */
static int GetSymbolWidth(int nSymbol)
{
    const char *szText = GAMEMENU_GetSymbol(nSymbol);

    return GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 0);
}

/* Name invented: life, mana or experience: name, numbers, bar and percentage */
static void DrawGauge(int x, int y, int nSymbol, int nKind, int nValue, int nMax)
{
    GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(nSymbol), x + 0xa4, y + 6, RIGHT, 0);
    MENU_DrawLoc(IMAGE, 0x32, x + 0xa8, y, LEFT, 1);
    CharacterInfo_DrawInfoValue(x + 0x121, y - 0xf, nValue, nMax);
    UIGameMenu_DrawCharacterInfoValueBar(x + 0xb2, y + 0xc, 0xdf, nKind, nValue, nMax);
    CharacterInfo_DrawInfoValuePercent(x + 0x19c, y + 6, nValue, nMax);
}

/* Name invented: the left half */
static void DrawCharacter(CHAR *pChar)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pMain);
    int    x = (int)rect.nX, y = (int)rect.nY;
    char   szLevel[32];

    GAMEMENU_DrawOtherPartyButtons(s_apParty);
    UI_DrawBorderRect(x + 0x55, y, 0x199, rect.nH);
    GAMEMENU_DrawCorners(x + 0x53, y - 2, x + 0x1c7, y + 0x188);
    UIPortrait_DrawPortChar(pChar, x + 0x5f, y + 10, PORTRAIT_3, 0);
    ControlButton_Draw(s_apParty[PARTY_nMenuIndex]);
    COLOR_LABEL();
    snprintf(szLevel, sizeof szLevel, "Lv. %d", pChar->nLevel); /* 0x2008a8 size 164 */
    GRPX_DrawStringWithFont(szLevel, x + 0x1ca, y + 0x5f, RIGHT, 0);
    GRPX_DrawStringWithFont(MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText),
                            x + 0x1ca, y + 0x78, RIGHT, 0);
    GRPX_DrawStringWithFont(CHAR_GetName(pChar), x + 0x1ca, y + 0x96, RIGHT, 2);
    if (!s_bOther) {
        UI_FillRoundRect(x + 0x76, y + 0xca, 0x157, 0x22, 80);
        GRPX_SetFontColorFromRGB(0, 0, 0);
        GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(SYMBOL_STATUSPOINT), x + 0x88, y + 0xcf, LEFT, 0);
        GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(SYMBOL_SKILLPOINT), x + 0x127, y + 0xcf, LEFT, 0);
        COLOR_VALUE();
        UIPorting_DrawNumber(CHAR_GetStatusPoint(PLAYER_pMainPlayer),
                             x + GetSymbolWidth(SYMBOL_STATUSPOINT) + 0x8a, y + 0xcf, LEFT, 0);
        UIPorting_DrawNumber(CHAR_GetSkillPoint(PLAYER_pMainPlayer),
                             x + GetSymbolWidth(SYMBOL_SKILLPOINT) + 0x129, y + 0xcf, LEFT, 0);
    }
    COLOR_LABEL();
    DrawGauge(x, y + 0x111, SYMBOL_LIFE, 0, pChar->nLife, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP));
    DrawGauge(x, y + 0x13d, SYMBOL_MANA, 1, pChar->nMana, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP));
    DrawGauge(x, y + 0x169, SYMBOL_EXPERIENCE, 2, CHAR_GetExperience(pChar),
              CHAR_GetNextExperience(pChar));
}

/* Name invented: "points to distribute: n" */
static void DrawPoints(int x, int y, int64_t nPoint)
{
    COLOR_LABEL();
    GRPX_DrawStringWithFont(GAMEMENU_GetSymbol(SYMBOL_STATUSPOINT), x, y, LEFT, 0);
    COLOR_VALUE();
    UIPorting_DrawNumber(nPoint, x + GetSymbolWidth(SYMBOL_STATUSPOINT) + 2, y, LEFT, 0);
}

/* Name invented: the right half: stats and attributes */
static void DrawInfo(CHAR *pChar)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pInfoGroup);
    int    x = (int)rect.nX, y = (int)rect.nY;

    UI_FillBorderRect(x, y, 0xe0, 0x35);
    DrawPoints(x + 0x1a, y + 0xe, s_bOther ? 0 : s_nPoint);
    UI_DrawBorderRect(x, y + 0x31, 0xe0, 0x17e);
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        int yLine = y + 0x54 + i * 0x45;

        UI_FillRoundRect(x + 0x11, yLine - 9, 0xbe, 0x30, 50);
        COLOR_LABEL();
        GRPX_DrawStringWithFont(MEMORYTEXT_GetText(STATUSINFOBASE_GET(i)->nNameText), x + 0x1d,
                                yLine + 1, LEFT, 1);
        COLOR_VALUE();
        UIPorting_DrawNumber(CHAR_GetStat(pChar, i), x + 0xbc, yLine, RIGHT, 1);
    }
    UI_DrawBorderRect(x + 0xe2, y, 0xe0, 0x1af);
    if (!s_bOther)
        ControlButton_Draw(s_pOpenAdjust);
    CharacterInfo_InfoDraw(x + 0xf5, y + 0x14);
}

/* Name invented: the right half while points are given out */
static void DrawAdjust(CHAR *pChar)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(s_pAdjustGroup);
    int    x = (int)rect.nX, y = (int)rect.nY;

    UI_FillBorderRect(x, y, 0x199, 0x35);
    DrawPoints(x + 0x26, y + 0xe, s_nPoint);
    UI_DrawBorderRect(x, y + 0x31, 0x199, 0x17e);
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        int yLine = y + 0x54 + i * 0x40;

        UI_FillRoundRect(x + 0x17, yLine - 9, 0x16c, 0x30, 50);
        COLOR_LABEL();
        GRPX_DrawStringWithFont(MEMORYTEXT_GetText(STATUSINFOBASE_GET(i)->nNameText), x + 0x23,
                                yLine + 1, LEFT, 1);
        COLOR_VALUE();
        UIPorting_DrawNumber(CHAR_GetStat(pChar, i), x + 0xff, yLine, GRPX_ALIGN_CENTER, 1);
        if (s_anAdd[i] > 0) {
            char szAdd[8];

            snprintf(szAdd, sizeof szAdd, "+%d", (int)s_anAdd[i]);
            GRPX_SetFontColorFromRGB(0xe1, 0x82, 0x3b);
            GRPX_DrawStringWithFont(szAdd, x + 0x11d, yLine, LEFT, 1);
        }
    }
    ControlButton_Draw(s_pCloseAdjust);
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        ControlButton_Draw(s_apMinus[i]);
        ControlButton_Draw(s_apPlus[i]);
    }
}

/* 0x1ff9e4 size 3780 */
static void Scene_Draw_POPUP_SC_CHARACTER_INFO(void)
{
    CHAR *pChar = PARTY_GetMenuCharacter();

    GAMEMENU_DrawBackground();
    if (HEROLOOKMENU_IsOpen()) { /* PORT */
        HEROLOOKMENU_Draw();
        return;
    }
    GRPX_Start();
    if (s_bNaming) { /* PORT */
        ENTERNAME_Draw();
        GRPX_End();
        return;
    }
    GAMEMENU_DrawTabs(s_pBack, s_pMenuGroup);
    DrawCharacter(pChar);
    if (!s_bOther) { /* PORT */
        ControlButton_Draw(s_pLook);
        ControlButton_Draw(s_pName);
    }
    if (s_bAdjust)
        DrawAdjust(pChar);
    else
        DrawInfo(pChar);
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    if (tutorialdraw && (tutorialstate == 8 || tutorialstate == 9 || tutorialstate == 0xb))
        TutorialMenuDescription();
    GRPX_End();
}

/* ---- the scene ------------------------------------------------------------------------------------------ */

/* 0x1fe4c8 size 1440 */
void Scene_Init_POPUP_SC_CHARACTER_INFO(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, CharacterInfo_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    s_pMain = UIGameMenu_CreateMainControl(s_pBase);

    s_pPartyGroup = UI_CreateGroupBaseControl(s_pMain, 8, 0x31, GAMEMENU_PARTY_BUTTON_W, 0x154);
    for (int i = 0; i < PARTY_MAX; i++)
        s_aPartyNode[i].pControl = s_apParty[i] = GAMEMENU_CreateButton(
            s_pPartyGroup, CharacterInfo_ButtonPartyExe, CharacterInfo_DrawPartyButton,
            CONTROL_CALL_ON_PRESS, 0, i * GAMEMENU_PARTY_BUTTON_H, GAMEMENU_PARTY_BUTTON_W,
            GAMEMENU_PARTY_BUTTON_H);

    s_pInfoGroup = UI_CreateGroupBaseControl(s_pMain, 0x1f0, 0, 0x1c2, 0x1af);
    s_OpenAdjustNode.pControl = s_pOpenAdjust = GAMEMENU_CreateButton(
        s_pInfoGroup, CharacterInfo_ButtonOpenAdjustExe, CharacterInfo_DrawOpenAdjustButton,
        CONTROL_CALL_ON_RELEASE, 0xa5, -8, 0x43, 0x43);

    s_pAdjustGroup = UI_CreateGroupBaseControl(s_pMain, 0x1f0, 0, 0x19c, 0x1af);
    s_CloseAdjustNode.pControl = s_pCloseAdjust = GAMEMENU_CreateButton(
        s_pAdjustGroup, CharacterInfo_ButtonCloseAdjustExe, CharacterInfo_DrawCloseAdjustButton,
        CONTROL_CALL_ON_RELEASE, 0x15e, -8, 0x43, 0x43);
    s_pMinusGroup = UI_CreateGroupBaseControl(s_pAdjustGroup, 0x86, 0x46, 0x33, 0x13a);
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        s_aMinusNode[i].pControl = s_apMinus[i] = GAMEMENU_CreateButton(
            s_pMinusGroup, CharacterInfo_ButtonStatMinusExe, CharacterInfo_DrawStatMinusButton,
            CONTROL_CALL_ON_RELEASE, 0, i * 0x40, 0x33, 0x3a);
    s_pPlusGroup = UI_CreateGroupBaseControl(s_pAdjustGroup, 0x146, 0x46, 0x33, 0x13a);
    for (int i = 0; i < CHAR_STAT_COUNT; i++)
        s_aPlusNode[i].pControl = s_apPlus[i] = GAMEMENU_CreateButton(
            s_pPlusGroup, CharacterInfo_ButtonStatPlusExe, CharacterInfo_DrawStatPlusButton,
            CONTROL_CALL_ON_RELEASE, 0, i * 0x40, 0x33, 0x3a);

    CharacterInfo_CreateChangeControl(); /* PORT */
    HEROLOOKMENU_Create();               /* PORT */
    s_bNaming = s_bSkipOK = 0;           /* PORT */

    UICharInfo_InitInfoButtonGraph();
    UICharInfo_InitStatAdjustButtonGraph();
    CharacterInfo_SetPartyButton();
    CharacterInfo_ResetState();
    StatDivide_Init();
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, GAMEMENU_CHARACTER);
}

/* 0x1ff694 size 24 */
void Scene_Process_POPUP_SC_CHARACTER_INFO(void)
{
    if (!ENTERNAME_IsOpen()) /* PORT */
        CharacterInfo_CloseName();
    Scene_Draw_POPUP_SC_CHARACTER_INFO();
}

/* 0x1ff6ac size 248 */
void Scene_Terminate_POPUP_SC_CHARACTER_INFO(void)
{
    memset(&s_InfoGraph, 0, sizeof s_InfoGraph);
    memset(&s_AdjustGraph, 0, sizeof s_AdjustGraph);
    memset(&s_OpenAdjustNode, 0, sizeof s_OpenAdjustNode);
    memset(&s_CloseAdjustNode, 0, sizeof s_CloseAdjustNode);
    memset(s_aMinusNode, 0, sizeof s_aMinusNode);
    memset(s_aPlusNode, 0, sizeof s_aPlusNode);
    CharacterInfo_ProcessExitAdjustStat();
    HEROLOOKMENU_Destroy();    /* PORT */
    CharacterInfo_CloseName(); /* PORT */
    TouchHandle_DeleteControl(s_pBase);
}

/* 0x200c1c size 28 */
void Scene_Resume_POPUP_SC_CHARACTER_INFO(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x1ff86c size 108 */
static void Scene_Event_KeyPress_POPUP_SC_CHARACTER_INFO(void)
{
    if (!KEY_bPressed)
        return;
    s_bSkipOK = 0; /* PORT */
    GAMEMENU_PressTabKeys();
    UICharInfo_PressButtonEvent();
    KEY_bPressed = 0;
}

/* 0x1ff8d8 size 268 */
static void Scene_Event_KeyRelease_POPUP_SC_CHARACTER_INFO(void)
{
    if (!KEY_bReleased || GAMEMENU_ReleaseTabKeys())
        return;
    if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
        CharacterInfo_ButtonBackExe(NULL);
    if (KEY_nCode == LOOK_KEY && !s_bOther) /* PORT */
        CharacterInfo_ButtonLookExe(NULL);
    if (KEY_nCode == NAME_KEY && !s_bOther) /* PORT */
        CharacterInfo_ButtonNameExe(NULL);
    if (!s_bSkipOK || !KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) /* PORT: check */
        UICharInfo_ReleaseButtonEvent();
    s_bSkipOK = 0; /* PORT */
    KEY_bPressed = 0;
}

/* 0x1ff7a4 size 200 */
int64_t Scene_Event_POPUP_SC_CHARACTER_INFO(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (HEROLOOKMENU_IsOpen()) { /* PORT */
        HEROLOOKMENU_Event(nType, nParam);
        s_bSkipOK = 1;
        return 0;
    }
    if (s_bNaming) { /* PORT */
        ENTERNAME_Event(nType, nParam);
        s_bSkipOK = 1;
        return 0;
    }
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE)
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    else if (nType == CONTROL_INPUT_KEYRELEASE)
        Scene_Event_KeyRelease_POPUP_SC_CHARACTER_INFO();
    else if (nType == CONTROL_INPUT_KEYPRESS)
        Scene_Event_KeyPress_POPUP_SC_CHARACTER_INFO();
    return 0;
}
