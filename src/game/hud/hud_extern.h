/* hud_extern.h - what the on-screen display and the game menu use whose owners
 * have no header yet. hud_fallback.c holds a stand-in for each. */
#ifndef INOTIA_GAME_HUD_EXTERN_H
#define INOTIA_GAME_HUD_EXTERN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the lessons for new players ---- */
int  TutorialDescription(void);  /* draws the text of lesson tutorialstate; 1: there is one */
void TutorialSkillButtonDraw(int x, int y);
void TutorialMenuDescription(void); /* the same in the menu */
extern uint8_t t_inappitemsaveinfo; /* the lesson about bought items is done */
int  Tutorialpotioncheck(void);  /* 1: a potion is on the shown shortcuts */

/* ---- rolling a character's stats, over the equipment screen ---- */
struct ControlObject;
extern struct ControlObject *UIRollDice_Buttons[3];
struct ControlObject *UIRollDice_CreateBaseControl(struct ControlObject *pParent);
void UIRollDice_Create(void); /* shows it */
void UIRollDice_Free(void);   /* hides it */
int  UIRollDice_IsOn(void);
void UIRollDice_Draw(void);

/* ---- the screen of a choice (events) ---- */
void UIChoice_PrepareRefresh(void); /* it will be opened anew, keep its data */

#ifdef __cplusplus
}
#endif
#endif
