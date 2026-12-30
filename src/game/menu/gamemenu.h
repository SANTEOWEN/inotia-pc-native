/* gamemenu.h - the menu of the running game: six tabs (UIGameMenu_*), each a
 * popup screen of its own. */
#ifndef INOTIA_GAME_MENU_GAMEMENU_H
#define INOTIA_GAME_MENU_GAMEMENU_H

#include <stdint.h>

#include "game/ui/control.h"
#include "game/ui/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

enum { /* the tabs, from left to right (names invented) */
    GAMEMENU_CHARACTER = 0,
    GAMEMENU_EQUIP     = 1,
    GAMEMENU_SKILL     = 2,
    GAMEMENU_MERCENARY = 3,
    GAMEMENU_QUEST     = 4,
    GAMEMENU_SYSTEM    = 5,
    GAMEMENU_COUNT     = 6
};

/* KEYSET_nData rows used in the menu (names invented) */
enum {
    KEYSET_DESC_CLOSE      = 0x0e,
    KEYSET_NEXT_TAB        = 0x18,
    KEYSET_PREV_TAB        = 0x19,
    KEYSET_NEXT_MENUMEMBER = 0x1a
};

extern UI_BUTTON_NODE uiGameMenuButtonNode[GAMEMENU_COUNT];

/* The groups all tabs are made of: the base, 800 wide on every screen, with the
 * tab buttons and the main area below them */
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateSubControl(ControlObject *pParent); /* 0x199 x 0x1af */
void UIGameMenu_InitBackButton(ControlObject *pButton);
void UIGameMenu_DrawBackButton(ControlObject *pButton);
void UIGameMenu_DrawMenuButton(ControlObject *pButton);
void UIGameMenu_AddButtonToGroup(ControlObject *pGroup, ControlObject **ppButton,
                                 CONTROL_EXECUTEPROC fpExecute);
int64_t UIGameMenu_ButtonMenuExe(ControlObject *pButton);
int64_t UIGameMenu_SubEvent(ControlObject *pControl, int64_t nInput, const void *pParam,
                            void *pParam2);
int64_t UIGameMenu_SubControlEvent(ControlObject *pControl, int64_t nEvent,
                                   const TOUCHPOINT *pPoint, void *pParam);
void UIGameMenu_SetCurrentMenu(ControlObject *pMenuGroup, int nMenu); /* GAMEMENU_* */
int  UIGameMenu_GetCurrentMenu(void);
void UIGameMenu_ChangeNextMenu(void);
void UIGameMenu_ChangePrevMenu(void);
/* Letter keys open a tab directly, only on Google Play Games for PC */
const char *UIGameMenu_GetShortcutLabel(uint64_t nMenu); /* or NULL */
int     UIGameMenu_GetShortcutMenuIndex(int64_t nCode);  /* or -1 */
int64_t UIGameMenu_OpenByIndex(int64_t nMenu);           /* 0: no such tab */
int64_t UIGameMenu_OpenFromPlay(int64_t nMenu);
/* PLAYER_nShortcutIndex from before the menu was opened */
void    UIGameMenu_SetGamePlayShortcutIndex(int nIndex);
int64_t UIGameMenu_GetGamePlayShortcutIndex(void);
void UIGameMenu_RealignBackButtons(void);     /* after a change of the resolution */
void UIGameMenu_RefreshForScreenChange(void); /* opens the shown screen anew */
/* nKind: 0 life, 1 mana, 2 experience */
void UIGameMenu_DrawCharacterInfoValueBar(int x, int y, int64_t nWidth, int64_t nKind,
                                          int64_t nValue, int64_t nMax);

/* ---- parts of several tabs, repeated in each in the original (names invented) ---- */
#define GAMEMENU_PARTY_BUTTON_W 0x68
#define GAMEMENU_PARTY_BUTTON_H 0x71
const char *GAMEMENU_GetSymbol(int nSymbol); /* the text of a SYMBOLBASE row */
void GAMEMENU_DrawBackground(void); /* the game, darkened; made once, then kept */
void GAMEMENU_DrawTabs(ControlObject *pBack, ControlObject *pMenuGroup);
void GAMEMENU_DrawCorners(int x, int y, int nRight, int nBottom);
/* A party portrait button; the chosen one is its group's cursor */
void GAMEMENU_DrawPartyButton(ControlObject *pButton, ControlObject *pGroup);
/* All but the chosen one */
void GAMEMENU_DrawOtherPartyButtons(ControlObject *const apButton[]);
/* Hides the buttons without a member and selects the chosen one */
void GAMEMENU_SetPartyButton(ControlObject *pGroup, ControlObject *const apButton[]);
ControlObject *GAMEMENU_CreateButton(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute,
                                     CONTROL_DRAWPROC fpDraw, int nCallType, int64_t x, int64_t y,
                                     int64_t w, int64_t h);
/* PORT: a plain button with a text, for what the original has no picture of.
 * bEnabled 0: greyed out */
void GAMEMENU_DrawTextButton(ControlObject *pButton, const char *szText, int bEnabled);
/* A picture with its middle at a place, nScale percent; nMode 2 adds its light */
void GAMEMENU_DrawPicture(int nImage, int nLoc, int nMidX, int nMidY, int nScale, int nMode, int bMirror);
/* The "!" of the quests: a newer version of the game can be downloaded */
void GAMEMENU_DrawUpdateMark(int nMidX, int nMidY);
/* A button that is the plate of the names in a dialogue, 288x82 at 100 percent; bLit: brighter */
void GAMEMENU_DrawPlate(ControlObject *pControl, const char *szText, int nScale, int bLit, unsigned nRGB);
void GAMEMENU_DrawPlateAt(int nMidX, int nMidY, const char *szText, int nScale, int bLit, unsigned nRGB);
/* Where a line of text has to begin so that its capitals are in the middle */
int GAMEMENU_GetTextTop(int nMidY, int nFont);
/* The rows of KEYSET that change the tab; pressed keys */
void GAMEMENU_PressTabKeys(void);
/* KEYSET_DESC_CLOSE, the B button. PORT: also KEYSET_BACK: that button is in both
 * sets, Escape only in the second and could not leave a description */
int  GAMEMENU_IsCloseKey(void);
/* Released keys: 1 when a tab was opened directly */
int  GAMEMENU_ReleaseTabKeys(void);
/* The arrow keys in a graph */
void GAMEMENU_PressGraphKeys(UI_BUTTON_GRAPH *pGraph);
/* The cursor of pParent goes to pChild */
void GAMEMENU_SetCursorToChild(ControlObject *pParent, const ControlObject *pChild);
/* MENU_DrawLoc with a transparency in percent */
void GAMEMENU_DrawAlpha(int nImage, int nLoc, int x, int y, int nAlign, int nMode, int nAlpha);

/* A tab whose screen is not written yet: only the tabs and the back button.
 * For ui/ui_scene_fallback.c; not in the original. */
void    GAMEMENU_EmptyTab_Init(int nMenu); /* GAMEMENU_* */
void    GAMEMENU_EmptyTab_Process(void);
void    GAMEMENU_EmptyTab_Terminate(void);
int64_t GAMEMENU_EmptyTab_Event(int64_t nType, intptr_t nParam);

/* ---- tab "character" ------------------------------------------------------------------ */
int64_t CharacterInfo_ButtonBackExe(ControlObject *pButton);
int64_t CharacterInfo_ButtonPartyExe(ControlObject *pButton);
void    CharacterInfo_DrawPartyButton(ControlObject *pButton);
int64_t CharacterInfo_ButtonOpenAdjustExe(ControlObject *pButton);
void    CharacterInfo_DrawOpenAdjustButton(ControlObject *pButton);
int64_t CharacterInfo_ButtonCloseAdjustExe(ControlObject *pButton);
void    CharacterInfo_DrawCloseAdjustButton(ControlObject *pButton);
int64_t CharacterInfo_ButtonStatMinusExe(ControlObject *pButton);
void    CharacterInfo_DrawStatMinusButton(ControlObject *pButton);
int64_t CharacterInfo_ButtonStatPlusExe(ControlObject *pButton);
void    CharacterInfo_DrawStatPlusButton(ControlObject *pButton);
void    CharacterInfo_DrawInfoValue(int x, int y, int nValue, int nMax);
void    CharacterInfo_DrawInfoValuePercent(int x, int y, int64_t nValue, int64_t nMax);
void    CharacterInfo_InfoDraw(int x, int y);
void    CharacterInfo_SetPartyButton(void);
void    CharacterInfo_SetDivedeButtonState(void);
void    CharacterInfo_ProcessExitAdjustStat(void);
void    UICharInfo_OnEnterStatAdjustButtonNode(UI_BUTTON_NODE *pNode);
void    UICharInfo_OnExitStatAdjustButtonNode(UI_BUTTON_NODE *pNode);
void    UICharInfo_OnEnterInfoButtonNode(UI_BUTTON_NODE *pNode);
void    UICharInfo_OnExitInfoButtonNode(UI_BUTTON_NODE *pNode);
void    UICharInfo_InitInfoButtonGraph(void);
void    UICharInfo_InitStatAdjustButtonGraph(void);
void    UICharInfo_PressButtonEvent(void);
void    UICharInfo_ReleaseButtonEvent(void);
/* Points being distributed; they count only after OKApply */
void    StatDivide_Init(void);
void    StatDivide_SubtractStat(int64_t nStat);
void    StatDivide_AddStat(int64_t nStat);
int     StatDivide_IsStatPlus(void);
void    StatDivide_OKApply(intptr_t nParam);
void    StatDivide_CancelApply(intptr_t nParam);

/* ---- tab "equipment" ------------------------------------------------------------------ */
struct ITEM;
void    UIEquip_CreatePartyControl(ControlObject *pMain);
void    UIEquip_CreateEquipControl(ControlObject *pMain);
void    UIEquip_CreateInvenControl(ControlObject *pMain);
void    UIEquip_SetSceneSubControl(ControlObject *pSub);
void    UIEquip_SetBaseControl(ControlObject *pBase);
void    UIEquip_SetRollDiceControl(ControlObject *pControl);
void    UIEquip_Enter(void);
void    UIEquip_Process(void);
void    UIEquip_Draw(void);
void    UIEquip_Terminate(void);
void    UIEquip_PressButtonEvent(void);
void    UIEquip_ReleaseButtonEvent(void);
void    UIEquip_ResetSettingWhenUsingKey(void);
void    UIEquip_InitGraph(void);
void    UIEquip_OnEnterEquipElemNode(UI_BUTTON_NODE *pNode);
void    UIEquip_OnExitEquipElemNode(UI_BUTTON_NODE *pNode);
void    UIEquip_RestoreCurNode(void); /* after the dice were rolled */
int64_t UIEquip_EquipControlEventProc(ControlObject *pControl, int64_t nEvent,
                                      const TOUCHPOINT *pPoint, void *pParam);
int64_t UIEquip_CharacterEvent(ControlObject *pControl, int64_t nInput, const void *pParam,
                               void *pParam2);
int64_t UIEquip_CharacterControlEvent(ControlObject *pControl, int64_t nEvent,
                                      const TOUCHPOINT *pPoint, void *pParam);
int64_t UIEquip_InvenItemControlEventProc(ControlObject *pControl, int64_t nEvent,
                                          const TOUCHPOINT *pPoint, void *pParam);
int64_t UIEquip_InvenBagControlEventProc(ControlObject *pControl, int64_t nEvent,
                                         const TOUCHPOINT *pPoint, void *pParam);
int     UIEquip_GetItemSlotIndex(ControlObject *pControl); /* 0x10: none */
int     UIEquip_GetBagSlotIndex(ControlObject *pControl);  /* 6: none */
/* Enchant scrolls, jewels, chaos restorers dropped on another item */
int     UIEquip_IsApplyStuff(struct ITEM *pItem, struct ITEM *pStuff);
void    UIEquip_ApplyStuff(struct ITEM *pItem, struct ITEM *pStuff);
void    UIEquip_MakeDesc(ControlObject *pControl, int64_t nSide); /* 0 left, 1 right */
void    UIEquip_SetDescMenu(struct ITEM *pItem);
void    UIEquip_SetPartyButton(void);
void    UIEquip_UpdateCharEquip(void);
void    UIEquip_RefreshBagArea(void);
void    UIEquip_RefreshItemArea(void);
void    UIEquip_DrawPartyButton(ControlObject *pButton);
void    UIEquip_DrawEquipBackground(int x, int y, int w, int h, int bCorners);
void    UIEquip_DrawEquip(void);
void    UIEquip_DrawInvenBackground(void);
void    UIEquip_DrawInvenItem(void);
void    UIEquip_DrawInvenBag(void);
void    UIEquip_DrawMovingItem(void);
int64_t UIEquip_ButtonPartyExe(ControlObject *pButton);
int64_t UIEquip_ButtonUnequipExe(ControlObject *pButton);
int64_t UIEquip_ButtonDestroyExe(ControlObject *pButton);
int64_t UIEquip_ButtonEquipExe(ControlObject *pButton);
int64_t UIEquip_ButtonUseExe(ControlObject *pButton);
int64_t UIEquip_ButtonRemoveShortCutExe(ControlObject *pButton);
int64_t UIEquip_ButtonShortCutExe(ControlObject *pButton);
int64_t UIEquip_ButtonUseMercenarySealExe(ControlObject *pButton);
int64_t UIEquip_ButtonRollDiceExe(ControlObject *pButton);
int64_t UIEquip_ButtonUseAfterConfirmExe(ControlObject *pButton);
int64_t UIEquip_ButtonReleaseSealedExe(ControlObject *pButton);
int64_t UIEquip_ButtonOpenBoxExe(ControlObject *pButton);
void    UIEquip_OKDestroyItem(intptr_t nParam);
void    UIEquip_ConfirmUseItem(struct CHAR *pChar, struct ITEM *pItem);
void    UIEquip_OKConfrimUseItem(intptr_t nParam); /* the ITEM */
int64_t Equip_ButtonBackExe(ControlObject *pButton);

/* ---- tab "skills" ---------------------------------------------------------------------- */
#define UISKILL_COUNT       17 /* the last two: group skills of a mercenary (names invented) */
#define UISKILL_TRAIN_COUNT 15 /* SKILLTRAINBASE.nSlot */
#define UISKILL_AI_COUNT    9
enum { /* the pages (names invented) */
    UISKILL_PAGE_SKILL   = 0,
    UISKILL_PAGE_AI      = 1, /* how often a skill is used without the player */
    UISKILL_PAGE_SETTING = 2, /* default attack, giving back all points */
    UISKILL_PAGE_COUNT   = 3
};
void    SKILLINFO_Initialize(SKILLINFO *pInfo);
void    UISkill_CreateMain(ControlObject *pMain);
void    UISkill_SetSceneSubControl(ControlObject *pSub);
void    UISkill_Enter(void);
void    UISkill_Process(void);
void    UISkill_Draw(void);
void    UISKill_Terminate(void); /* original typo */
void    UISkill_PressButtonEvent(void);
void    UISKill_ReleaseButtonEvent(void); /* original typo */
void    UISkill_InitGraph(void);
void    UISkill_InitAIGraph(void);
void    UISkill_InitSettingGraph(void);
void    UISkill_OnEnterSkillIconNode(UI_BUTTON_NODE *pNode);
void    UISkill_OnExitSkillIconNode(UI_BUTTON_NODE *pNode);
void    UISkill_OnEnterSkillAIIconNode(UI_BUTTON_NODE *pNode);
void    UISkill_OnExitSkillAIIconNode(UI_BUTTON_NODE *pNode);
void    UISkill_OnEnterSkillSettingButtonNode(UI_BUTTON_NODE *pNode);
void    UISkill_OnExitSkillSettingButtonNode(UI_BUTTON_NODE *pNode);
void    UISkill_SetPartyButton(void);
int64_t UISkill_ButtonResetExe(ControlObject *pButton); /* PORT */
void    UISkill_DrawResetButton(ControlObject *pButton);
void    UISkill_ResetState(void);
void    UISkill_MakeSkillInfo(struct CHAR *pChar);
void    UISkill_MakeAIInfo(struct CHAR *pChar);
int64_t UISkill_GetLearnedPoint(void); /* points spent on the shown skills */
void    UISkill_MakeDesc(ControlObject *pSkill);
void    UISkill_SetDescMenu(ControlObject *pSkill);
void    UISkill_RefreshSelectedDescMenu(void);
void    UISkill_SetSkillControlState(ControlObject *pSkill, int nState);
void    UISkill_ResetSkillControlState(void);
void    UISkill_ResetAIButtonState(void);
void    UISkill_ResetAutoAttackButtonState(void);
void    UISkill_SetScrollPosition(CONTROLSCROLL *pScroll, int64_t nPos);
void    UISkill_AdjustScrollPosition(CONTROLSCROLL *pScroll, ControlObject *pControl);
int64_t UISkill_ButtonPartyExe(ControlObject *pButton);
int64_t UISkill_ButtonTabExe(ControlObject *pButton);
int64_t UISkill_SkillMainExe(ControlObject *pSkill);
int64_t UISkill_AIMainExe(ControlObject *pSkill);
int64_t UISkill_ButtonAIExe(ControlObject *pButton);
int64_t UISkill_ButtonAutoExe(ControlObject *pButton);
int64_t UISkill_ButtonLearnExe(ControlObject *pButton);
int64_t UISkill_ButtonRemoveShortcutExe(ControlObject *pButton);
int64_t UISkill_ButtonShortcutExe(ControlObject *pButton);
void    UISkill_ButtonLearnOK(intptr_t nParam);
void    UISkill_DrawPartyButton(ControlObject *pButton);
void    UISkill_DrawTabButton(ControlObject *pButton);
void    UISkill_SkillScrollDraw(ControlObject *pControl, int64_t nPosition);
void    UISkill_SkillDrawIcon(ControlObject *pSkill);
void    UISkill_AIScrollDraw(ControlObject *pControl, int64_t nPosition);
void    UISkill_AIDrawIcon(ControlObject *pSkill);
void    UISkill_DrawAIButton(ControlObject *pButton);
void    UISkill_DrawAutoButton(ControlObject *pButton);
void    UISkill_DrawValueCompare(int x, int y, const char *szNow, const char *szNext,
                                 int64_t nDistance);
int     UISkill_GetLabelBreak(const char *szLabel);
int     UISkill_DrawAbility(int x, int y, int nLineHeight, const char *szLabel,
                            const char *szFormat, const char *szExpr, int bPermille,
                            struct CHAR *pChar, int nActID, int nLevel);
void    UISkill_DrawConfirmLearn(void);
int64_t Skill_ButtonBackExe(ControlObject *pButton);

/* ---- tab "system" ---------------------------------------------------------------------- */
int64_t SystemMenu_ButtonBackExe(ControlObject *pButton);
int64_t SystemMenu_ButtonSaveExe(ControlObject *pButton);
int64_t SystemMenu_ButtonHelpExe(ControlObject *pButton);
int64_t SystemMenu_ButtonFairyExe(ControlObject *pButton); /* PORT: opens the fairies */
int64_t SystemMenu_ButtonWorldMapExe(ControlObject *pButton); /* PORT */
int64_t SystemMenu_ButtonExitExe(ControlObject *pButton);
void    SystemMenu_ButtonListDraw(ControlObject *pButton);
void    SystemMenu_ConfirmExitOK(intptr_t nParam);
void    SystemMenu_ConfirmExitNo(intptr_t nParam);
void    SystemMenu_SetControlState(void);
void    UISystemMenu_Terminate(void);
void    UISystemMenu_InitGraph(void);
void    UISystemMenu_PressButtonEvent(void);
void    UISystemMenu_ReleaseButtonEvent(void);
void    UISystemMenu_OnEnterNode(UI_BUTTON_NODE *pNode);
void    UISystemMenu_OnExitNode(UI_BUTTON_NODE *pNode);

/* ---- putting something on the shortcut bar --------------------------------------------- */
enum { /* names invented */
    SHORTCUTMENU_SKILL = 0, /* pData: SKILLINFO */
    SHORTCUTMENU_ITEM  = 1  /* pData: ITEM */
};
void UIShortcutMenu_Create(int nType, void *pData);
void UIShortcutMenu_CreateControl(void);
void UIShortcutMenu_Free(void);
void UIShortcutMenu_Draw(void);
void UIShortcutMenu_DrawShortcutControl(ControlObject *pControl);
void UIShortcutMenu_DrawScrollButton(ControlObject *pButton);
ControlObject *UIShortcutMenu_GetBaseControl(void);
int64_t UIShortcutMenu_ButtonCloseExe(ControlObject *pButton);
int64_t UIShortcutMenu_ButtonScrollExe(ControlObject *pButton);
int64_t UIShortcutMenu_Shortcut_EventProc(ControlObject *pControl, int64_t nInput,
                                          const void *pParam, void *pParam2);
int64_t UIShortcutMenu_Shortcut_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                                 const TOUCHPOINT *pPoint, void *pParam);
void UIShortcutMenu_PressButtonEvent(void);
void UIShortcutMenu_ReleaseButtonEvent(void);

#ifdef __cplusplus
}
#endif
#endif
