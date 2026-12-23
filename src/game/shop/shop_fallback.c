/* shop_fallback.c - stand-ins for the foreign symbols of shop_extern.h until
 * their owners land. NOT decompiled code; see cmake/inotia_fallback.cmake. The
 * UIGameMenu ones do enough for the shop screens to work. */
#include "game/shop/shop_extern.h"

#include <stddef.h>

#include "game/sgl/sgl.h"
#include "game/todo.h"
#include "game/ui/ui.h"

#ifndef INOTIA_HAVE_IMGFONT_GetStringLength
int IMGFONT_GetStringLength(const char *szText, int nFont)
{
    (void)szText;
    (void)nFont;
    INOTIA_TODO("IMGFONT_GetStringLength");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UINpc_pGameStateNpc
CHAR *UINpc_pGameStateNpc;
#endif

#ifndef INOTIA_HAVE_NPCTASKLIST_nSelectedID
uint16_t NPCTASKLIST_nSelectedID;
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateBaseControl
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent)
{
    ControlObject *pBase = UI_CreateGroupBaseControl(pParent, CalcResolutionWidth(), CalcResolutionHeight(),
                                                     SGL_GetScreenWidth(), SGL_GetScreenHeight());

    ControlObject_SetAnchor(pBase, CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER));
    return pBase;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateMainControl
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0, 0x85, SGL_GetScreenWidth(), 0x1af);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateSubControl
ControlObject *UIGameMenu_CreateSubControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0, 0, 0x199, 0x1af);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateMenuGroupControl
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0x76, 0, 0x310, 0x62); /* without the tabs */
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_InitBackButton
void UIGameMenu_InitBackButton(ControlObject *pButton)
{
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, -CalcResolutionWidth(), 6, 0x4e, 0x56);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_SetCurrentMenu
void UIGameMenu_SetCurrentMenu(ControlObject *pGroup, int nMenu)
{
    ControlObject_SetCursor(pGroup, nMenu);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_GetShortcutMenuIndex
int UIGameMenu_GetShortcutMenuIndex(int64_t nCode)
{
    (void)nCode;
    return -1;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_OpenByIndex
int64_t UIGameMenu_OpenByIndex(int64_t nMenu)
{
    (void)nMenu;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_ChangeNextMenu
void UIGameMenu_ChangeNextMenu(void)
{
    INOTIA_TODO("UIGameMenu_ChangeNextMenu");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_ChangePrevMenu
void UIGameMenu_ChangePrevMenu(void)
{
    INOTIA_TODO("UIGameMenu_ChangePrevMenu");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_DrawCharacterInfoValueBar
void UIGameMenu_DrawCharacterInfoValueBar(int x, int y, int64_t nWidth, int64_t nKind, int64_t nValue,
                                          int64_t nMax)
{
    (void)x;
    (void)y;
    (void)nWidth;
    (void)nKind;
    (void)nValue;
    (void)nMax;
    INOTIA_TODO("UIGameMenu_DrawCharacterInfoValueBar");
}
#endif
