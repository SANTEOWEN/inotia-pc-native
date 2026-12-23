/* shop_extern.h - functions and globals the shop screens use whose modules are
 * not decompiled yet. shop_fallback.c holds a stand-in for each; CMake drops a
 * stand-in as soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_SHOP_EXTERN_H
#define INOTIA_GAME_SHOP_EXTERN_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- IMGFONT -------------------------------------------------------------- */
int IMGFONT_GetStringLength(const char *szText, int nFont); /* pixels; -1 for "" */

/* ---- the frame of the game menu (UIGameMenu) ------------------------------- */
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent); /* below the tabs, 0x1af high */
ControlObject *UIGameMenu_CreateSubControl(ControlObject *pParent);  /* for a description box */
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent); /* the six tabs */
void UIGameMenu_InitBackButton(ControlObject *pButton);
void UIGameMenu_SetCurrentMenu(ControlObject *pGroup, int nMenu);
int  UIGameMenu_GetShortcutMenuIndex(int64_t nCode);
int64_t UIGameMenu_OpenByIndex(int64_t nMenu); /* 0: no such menu */
void UIGameMenu_ChangeNextMenu(void);
void UIGameMenu_ChangePrevMenu(void);
void UIGameMenu_DrawCharacterInfoValueBar(int x, int y, int64_t nWidth, int64_t nKind, int64_t nValue,
                                          int64_t nMax); /* nKind: 0 life, 1 mana, 2 experience */

/* ---- parts of the character screens (CharacterInfo, UIEquip, CONVERTSKILL) ------ */
void CharacterInfo_DrawInfoValue(int64_t x, int64_t y, int nValue, int64_t nMax); /* "1/2", x: the slash */
void CharacterInfo_DrawInfoValuePercent(int64_t x, int64_t y, int64_t nValue, int64_t nMax);
void UIEquip_DrawEquipBackground(int x, int y, int w, int h, char bCorners);
int  CONVERTSKILL_GetIconGroup(unsigned nIcon); /* IMGSYS id for ACTDATABASE nIcon, -1 none */
int  CONVERTSKILL_GetIconIndex(unsigned nIcon); /* the loc in it */
void SKILLINFO_Initialize(SKILLINFO *pInfo);

/* ---- the tutorial --------------------------------------------------------------- */
extern uint8_t t_inappitemsaveinfo;
void TutorialMenuDescription(void); /* the hint for tutorialstate over a menu */

/* ---- the NPC being talked to (UINpc) ---------------------------------------- */
extern CHAR    *UINpc_pGameStateNpc;
extern uint16_t NPCTASKLIST_nSelectedID; /* NPCTASK_* */

#ifdef __cplusplus
}
#endif
#endif
