/* uidesc.h - UIDesc_*: the description box of an item or a skill, shared by the
 * equipment, store, mix, skill and shop screens. One box exists at a time: the
 * screen creates a parent control and hands it to UIDesc_CreateControl. */
#ifndef INOTIA_GAME_UI_UIDESC_H
#define INOTIA_GAME_UI_UIDESC_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

enum { /* what the box is used for; decides its size and parts */
    UIDESC_ITEM           = 0, /* with the sell price */
    UIDESC_ITEM_STORE     = 1, /* with the sell or the buy price */
    UIDESC_SKILL          = 2, /* no frame of its own; two texts */
    UIDESC_SKILL_BOX      = 3, /* framed, with a close button */
    UIDESC_SKILL_TALL     = 4,
    UIDESC_ITEM_INAPP     = 5  /* with the sell and the gem price */
};

#define UIDESC_TEXT_WIDTH 358 /* of all but the UIDESC_ITEM_INAPP box */

void UIDesc_Init(void);
void UIDesc_CreateControl(ControlObject *pParent, uint64_t nType);
ControlObject *UIDesc_GetControl(void); /* the parent */
void UIDesc_FreeParentControl(void);    /* forgets it */
void UIDesc_ResetParentControl(void);   /* deletes its children */
void UIDesc_SetOn(void);
void UIDesc_SetOff(void);
int  UIDesc_IsOn(void);
void *UIDesc_GetData(void); /* the struct ITEM or SKILLINFO shown; NULL = by item ID */
int  UIDesc_GetType(void);
const char *UIDesc_GetText(void); /* PORT: the marked-up text, for the tests */
const char *UIDesc_GetNextText(void); /* PORT: the same of the skill's next level */

/* Where the box stands; nSide 0 = left, 1 = right */
void UIDesc_SetItemDescControlRect(int64_t nSide); /* 1 also: the buy price */
void UIDesc_SetSkillDescControlRect(void);
void UIDesc_SetMercenaryMenuDescControlRect(void);
void UIDesc_SetMixDescControlRect(int64_t nSide);
void UIDesc_SetInAppItemDescControlRect(int64_t nSide);
void UIDesc_ResetSkillScrollControlRect(void); /* after buttons were added or removed */

/* Fill the box and show it. pChar: who would use it (red text when they cannot),
 * or NULL. */
void UIDesc_MakeItem(struct ITEM *pItem, struct CHAR *pChar);
void UIDesc_MakeItemByID(int64_t nItemID, struct CHAR *pChar);
void UIDesc_MakeSkill(SKILLINFO *pSkill, struct CHAR *pChar);
int64_t UIDesc_MakeSkillAbility(char *szOut, const char *szLabel, const char *szFormat,
                                const char *szExpr, int bPermille, int bNewLine, struct CHAR *pChar,
                                int nActID, int64_t nLevel); /* the length written */
int64_t UIDesc_GetSkillAbilityHeight(const SKILLINFO *pSkill);
int  UIDesc_IsItemClassOption(const struct ITEM *pItem);
void UIDesc_AddOption(char **ppOut, int64_t nKind, int64_t nOption, int64_t nValue);
int  UIDesc_GetTextCtrlColorCode(const struct ITEM *pItem); /* the letter of a $ code */
/* 0xAABBGGRR as X_TEXTCTRL */
unsigned UIDesc_GetColorAsItemGrade(const struct ITEM *pItem);
unsigned UIDesc_GetColorAsItemGradeByID(int64_t nItemID);

/* the row of buttons below the text */
void UIDesc_ResetMenuGroup(void);
void UIDesc_AddMenuButton(ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute, int bActive);
void UIDesc_SetMenuButtonRect(void); /* lines them up */
void UIDesc_DrawMenuButton(ControlObject *pButton);

int64_t UIDesc_ButtonExe(ControlObject *pButton); /* the close button */
void UIDesc_DrawButton(ControlObject *pButton);
void UIDesc_DrawTextScroll(ControlObject *pControl, int64_t nPosition);
void UIDesc_Process(void);
void UIDesc_Draw(void);
void UIDesc_ScrollKeyEvent(int64_t nKeyCode);

#ifdef __cplusplus
}
#endif
#endif
