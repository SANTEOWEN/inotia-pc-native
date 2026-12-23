/* uihelp.h - UIHelp_*: the help pages. A part of the system menu (SystemMenu_ButtonHelpExe,
 * scene SYSTEMMENU): it has no scene of its own. */
#ifndef INOTIA_GAME_SHOP_UIHELP_H
#define INOTIA_GAME_SHOP_UIHELP_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { /* UIHelp_ui8State: what is on the right (names invented) */
    UIHELP_CONTROLS = 0, /* a picture whose parts are explained one after the other */
    UIHELP_GAMEMENU = 1, /* another one */
    UIHELP_TEXT     = 2,
    UIHELP_NOTHING  = 3
};

extern uint8_t UIHelp_ui8State;

void UIHelp_SetState(int64_t nState);
ControlObject *UIHelp_CreateMainControl(ControlObject *pParent); /* the group it made */
void UIHelp_Enter(void);
void UIHelp_Exit(void);
void UIHelp_Process(void);
void UIHelp_Draw(void);
void UIHelp_ImageDraw(void);
void UIHelp_PressButtonEvent(void);
void UIHelp_ReleaseButtonEvent(void);
void UIHelp_Terminate(void);

#ifdef __cplusplus
}
#endif
#endif
