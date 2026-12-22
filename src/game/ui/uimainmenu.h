/* uimainmenu.h - UIMainMenu_*: parts shared by the screens of the main menu
 * (save slots, class selection). */
#ifndef INOTIA_GAME_UI_UIMAINMENU_H
#define INOTIA_GAME_UI_UIMAINMENU_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

void UIMainMenu_InitBackButton(ControlObject *pButton); /* makes pButton the "back" button */
void UIMainMenu_DrawBackButton(ControlObject *pButton);

void UIMainMenu_DrawSaveSlotButtons(ControlObject *pParent);
void UIMainMenu_DrawSaveSlotChar(int x, int y, void *pChar);

/* The two boxes of the class selection: the class text and the five stats */
void UIMainMenu_SetClassDesc(int64_t nClass);
void UIMainMenu_FreeClassDesc(void);
void UIMainMenu_DrawClassDescBack(void);
void UIMainMenu_DrawClassDesc(void);
void UIMainMenu_DrawAbilityBack(void);
void UIMainMenu_DrawAbility(void *pChar);

#ifdef __cplusplus
}
#endif
#endif
