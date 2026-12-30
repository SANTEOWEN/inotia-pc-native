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
/* PORT: 0x2d2 x 0x1ad in the original */
#define UIOPTION_WIDTH  720
#define UIOPTION_HEIGHT 468
#define UIOPTION_TAB_COUNT 3 /* PORT: the categories */
enum { /* PORT: of UIOption_ButtonListExe; the tab with it has to be open */
    UIOPTION_BUTTON_CONTROLS = 13, /* "Edit controls" */
    UIOPTION_BUTTON_NOTES    = 15  /* the patch notes */
};
int64_t UIOption_ButtonListExe(ControlObject *pControl);
int64_t UIOption_ButtonTabExe(ControlObject *pControl); /* PORT */
void UIOption_CreateMainControl(ControlObject *pParent);
void UIOption_Enter(void);
void UIOption_Exit(void); /* loads the language when it was changed */
void UIOption_Process(void);
void UIOption_Draw(void);
void UIOption_PressKey(int64_t nCode);
void UIOption_ReleaseKey(int64_t nCode);

/* ---- class selection --------------------------------------------------------- */
struct CHAR;
extern uint8_t MAINMENU_ui8SelectedClass;
void         MAINMENU_CreateSelectCharList(void); /* a preview character for each class */
struct CHAR *MAINMENU_GetCharSelectList(int64_t nClass);
void         MAINMENU_ReleaseSelectCharList(void);

/* ---- portraits ---------------------------------------------------------------- */
enum { /* nMode (names invented) */
    PORTRAIT_SMALL  = 0,
    PORTRAIT_MEDIUM = 1,
    PORTRAIT_3      = 2, /* DrawPortChar only */
    PORTRAIT_SLOT   = 3  /* large, for the save slots */
};
int UIPortrait_GetNpcPortraitIndex(const struct CHAR *pChar); /* PORTRAITBASE row or -1 */
int UIPortrait_GetPortChar(const struct CHAR *pChar, int nMode);  /* image or loc, or -1 */
int UIPortrait_GetPortClass(int nClass, int nMode);
int UIPortrait_GetWidth(int nPortrait, int nMode);
int UIPortrait_GetHeight(int nPortrait, int nMode);
int UIPortrait_DrawPortChar(const struct CHAR *pChar, int x, int y, int nMode, int nAlign);
int UIPortrait_DrawPortClass(int nClass, int x, int y, int nMode, int nAlign);
/* nRow: a PORTRAITBASE row */
void UIPortrait_DrawPort1(int x, int y, int64_t nRow, int nAlign); /* dialogue; y: the lower edge */
void UIPortrait_DrawPort2(int x, int y, int64_t nRow, int nAlign);
void UIPortrait_DrawPort3(const struct CHAR *pChar, int x, int y, int nAlign);
void UIPortrait_DrawPort4(int x, int y, int64_t nRow, int nAlign, int bChar);
void UIPortrait_DrawPortPartyButton(const struct CHAR *pChar, int x, int y, int nAlpha);
void UIPortrait_DrawPortPlayUI(const struct CHAR *pChar, int x, int y, int64_t nLook);
/* PORT: the face out of a portrait of a dialogue; names invented */
int  UIPortrait_HasFace(const struct CHAR *pChar);
void UIPortrait_DrawFace(const struct CHAR *pChar, int x, int y, int w, int h);
void UIPortrait_UnloadEvent(void); /* the images of DrawPort1 */

/* ---- starting a game ------------------------------------------------------------ */
extern int64_t GAMEINFO_nStartTime;
void GAMEINFO_Create(void);
void GAME_Initialize(void);
void GAME_ExitSaveSlotSelectCharacter(void); /* prepares the class selection */
void GAME_ExitSelectCharacter(void);
void GAME_StartNewGame(int nSlot, int nClass, const char *szName);
void GAME_StartResumeGame(int nSlot);
void GAME_ChangeMap(void); /* unloads the map */
void GAME_Exit(void); /* unloads everything, back to the main menu */

#ifdef __cplusplus
}
#endif
#endif
