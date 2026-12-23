/* hud_fallback.c - stand-ins for hud_extern.h, see there. CMake drops one as
 * soon as another source file defines the symbol. */
#include "game/hud/hud_extern.h"

#include <stddef.h>

#ifndef INOTIA_HAVE_TutorialDescription
int TutorialDescription(void)
{
    return 0;
}
#endif

#ifndef INOTIA_HAVE_TutorialSkillButtonDraw
void TutorialSkillButtonDraw(int x, int y)
{
    (void)x;
    (void)y;
}
#endif

/* 0: the lesson about potions, which locks the swap button, never starts */
#ifndef INOTIA_HAVE_Tutorialpotioncheck
int Tutorialpotioncheck(void)
{
    return 0;
}
#endif

#ifndef INOTIA_HAVE_TutorialMenuDescription
void TutorialMenuDescription(void)
{
}
#endif

#ifndef INOTIA_HAVE_UIChoice_PrepareRefresh
void UIChoice_PrepareRefresh(void)
{
}
#endif

#ifndef INOTIA_HAVE_t_inappitemsaveinfo
uint8_t t_inappitemsaveinfo;
#endif

#ifndef INOTIA_HAVE_UIRollDice_Buttons
struct ControlObject *UIRollDice_Buttons[3];
#endif

#ifndef INOTIA_HAVE_UIRollDice_CreateBaseControl
struct ControlObject *UIRollDice_CreateBaseControl(struct ControlObject *pParent)
{
    (void)pParent;
    return NULL;
}
#endif

/* Nothing happens; the dice are not used up. */
#ifndef INOTIA_HAVE_UIRollDice_Create
void UIRollDice_Create(void)
{
}
#endif

#ifndef INOTIA_HAVE_UIRollDice_Free
void UIRollDice_Free(void)
{
}
#endif

#ifndef INOTIA_HAVE_UIRollDice_IsOn
int UIRollDice_IsOn(void)
{
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UIRollDice_Draw
void UIRollDice_Draw(void)
{
}
#endif
