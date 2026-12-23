/* worldmap_fallback.c - see worldmap_extern.h. */
#include "game/worldmap/worldmap_extern.h"

#include <stddef.h>

#include "game/sgl/sgl.h"
#include "game/todo.h"
#include "game/ui/ui.h"

#ifndef INOTIA_HAVE_UIPlay_i8MapMode
int8_t UIPlay_i8MapMode;
#endif

#ifndef INOTIA_HAVE_UIPlay_GetInstance
ControlObject *UIPlay_GetInstance(void)
{
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateBaseControl
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent)
{
    ControlObject *pBase;

    if (pParent == NULL) {
        return NULL;
    }
    pBase = UI_CreateGroupBaseControl(pParent, CalcResolutionWidth(), CalcResolutionHeight(),
                                      SGL_GetScreenWidth(), SGL_GetScreenHeight());
    ControlObject_SetAnchor(pBase, CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER));
    return pBase;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateMainControl
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent)
{
    return pParent != NULL ? UI_CreateGroupBaseControl(pParent, 0, 133, SGL_GetScreenWidth(), 431)
                           : NULL;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_InitBackButton
void UIGameMenu_InitBackButton(ControlObject *pButton)
{
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, -CalcResolutionWidth(), 6, 78, 86);
    INOTIA_TODO("UIGameMenu_InitBackButton"); /* its picture is missing */
}
#endif
