/* menu.h - the screens behind the main menu: settings (UIOption_*), the save
 * slots (SaveSlot_*) and the choice of a class (SelectCharacter_*). Their Scene_*
 * entry points are declared in ui/popup.h. */
#ifndef INOTIA_GAME_MENU_MENU_H
#define INOTIA_GAME_MENU_MENU_H

#include <stdint.h>

#include "game/draw/imgsys.h"
#include "game/sgl/grpx.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- helpers (names invented) --------------------------------------------- */

/* nMode: 1 normal, 2 additive (the glow of a pressed button) */
static inline void MENU_DrawLoc(int nImage, int nLoc, int x, int y, int nAlign, int nMode)
{
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc), nAlign, nMode, 0);
}

static inline int MENU_IsPressed(const ControlObject *pButton)
{
    return ((const CONTROLBUTTON *)ControlObject_GetData(pButton))->nState == CONTROLBUTTON_PRESSED;
}

/* ---- settings: also used by the in-game system menu ------------------------ */

/* pParent: a group of UIOPTION_WIDTH x UIOPTION_HEIGHT */
#define UIOPTION_WIDTH  0x2d2
#define UIOPTION_HEIGHT 0x1ad
void UIOption_CreateMainControl(ControlObject *pParent);
void UIOption_Enter(void);
void UIOption_Exit(void); /* loads the language when it was changed */
void UIOption_Process(void);
void UIOption_Draw(void);
void UIOption_PressKey(int64_t nCode);
void UIOption_ReleaseKey(int64_t nCode);

#ifdef __cplusplus
}
#endif
#endif
