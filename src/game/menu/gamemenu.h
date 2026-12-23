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
/* The rows of KEYSET that change the tab; pressed keys */
void GAMEMENU_PressTabKeys(void);
/* Released keys: 1 when a tab was opened directly */
int  GAMEMENU_ReleaseTabKeys(void);
/* The arrow keys in a graph */
void GAMEMENU_PressGraphKeys(UI_BUTTON_GRAPH *pGraph);
/* The cursor of pParent goes to pChild */
void GAMEMENU_SetCursorToChild(ControlObject *pParent, const ControlObject *pChild);
/* MENU_DrawLoc with a transparency in percent */
void GAMEMENU_DrawAlpha(int nImage, int nLoc, int x, int y, int nAlign, int nMode, int nAlpha);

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
int64_t CharacterInfo_ButtonStatResetExe(ControlObject *pButton);
void    CharacterInfo_DrawStatResetButton(ControlObject *pButton);
void    CharacterInfo_DrawInfoValue(int x, int y, int nValue, int nMax);
void    CharacterInfo_DrawInfoValuePercent(int x, int y, int64_t nValue, int64_t nMax);
void    CharacterInfo_InfoDraw(int x, int y);
void    CharacterInfo_SetPartyButton(void);
void    CharacterInfo_ResetState(void);
void    CharacterInfo_SetDivedeButtonState(void);
void    CharacterInfo_ProcessExitAdjustStat(void);
void    CharacterInfo_ResetStatNextProcess(void);
void    CharacterInfo_ResetStatUIInAppProcess(void);
void    CharacterInfo_ResetStatEndProcess(void);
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

#ifdef __cplusplus
}
#endif
#endif
