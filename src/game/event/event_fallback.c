/* event_fallback.c - stand-ins for the foreign symbols of event_extern.h until
 * their owners land. NOT decompiled code; see cmake/inotia_fallback.cmake. The
 * event areas of the map and the frame of the game menu do work. */
#include "game/event/event_extern.h"

#include <stddef.h>
#include <string.h>

#include "game/core/map.h"
#include "game/event/event.h"
#include "game/sgl/sgl.h"
#include "game/todo.h"
#include "game/ui/ui.h"

/* ---- the map ---------------------------------------------------------------------- */

typedef struct EVENTAREA { /* an entry of MAP_sEventList */
    int nEvent, nBX, nBY, nEX, nEY;
} EVENTAREA;
#define EVENTAREA_COUNT ((int)(320 / sizeof(EVENTAREA)))

#ifndef INOTIA_HAVE_MAP_AddEventID
int MAP_AddEventID(int nEvent, int nBX, int nBY, int nEX, int nEY)
{
    const EVENTAREA area = { nEvent, nBX, nBY, nEX, nEY };

    if (MAP_nEventCount >= EVENTAREA_COUNT)
        return -1;
    memcpy((uint8_t *)MAP_sEventList + MAP_nEventCount * sizeof area, &area, sizeof area);
    return ++MAP_nEventCount;
}
#endif

#ifndef INOTIA_HAVE_MAP_GetEventID
int MAP_GetEventID(int nCX, int nCY, int nWhen)
{
    for (int i = 0; i < MAP_nEventCount; i++) {
        EVENTAREA area;

        memcpy(&area, (const uint8_t *)MAP_sEventList + i * (int)sizeof area, sizeof area);
        if (nCX >= area.nBX && nCX <= area.nEX && nCY >= area.nBY && nCY <= area.nEY &&
            !EVTSYSTEM_GetEventState(area.nEvent) && EVTSYSTEM_CheckCondition(area.nEvent, nWhen))
            return area.nEvent;
    }
    return -1;
}
#endif

#ifndef INOTIA_HAVE_MAP_SetEventAreaOff
void MAP_SetEventAreaOff(int nBX, int nBY, int nEX, int nEY)
{
    for (int nCY = nBY; nCY <= nEY; nCY++) {
        for (int nCX = nBX; nCX <= nEX; nCX++)
            MAP_nBaseInfo[nCY][nCX] &= (uint8_t)~MAP_INFO_EVENT;
    }
}
#endif

#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Add
int MAPTRASHSYSTEM_Add(int nMapID, int nKind, int nID)
{
    (void)nMapID;
    (void)nKind;
    (void)nID;
    INOTIA_TODO("MAPTRASHSYSTEM_Add");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Remove
int MAPTRASHSYSTEM_Remove(int nMapID, int nKind, int nID)
{
    (void)nMapID;
    (void)nKind;
    (void)nID;
    INOTIA_TODO("MAPTRASHSYSTEM_Remove");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_MONSYSTEM_GetQuestItemDropRate
int MONSYSTEM_GetQuestItemDropRate(int nMonster, int nItemID)
{
    (void)nMonster;
    (void)nItemID;
    INOTIA_TODO("MONSYSTEM_GetQuestItemDropRate");
    return 0;
}
#endif

/* ---- messages ------------------------------------------------------------------------ */

#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_nTipCount
int8_t INSTANTMSGSYSTEM_nTipCount;
#endif

#ifndef INOTIA_HAVE_INSTANTSYSTEM_DestroyType
void INSTANTSYSTEM_DestroyType(int nType)
{
    (void)nType;
    INOTIA_TODO("INSTANTSYSTEM_DestroyType");
}
#endif

/* ---- the game menu ----------------------------------------------------------------------- */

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

#ifndef INOTIA_HAVE_UIGameMenu_AddButtonToGroup
void UIGameMenu_AddButtonToGroup(ControlObject *pGroup, ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute)
{
    *ppButton = ControlButton_Create(pGroup, fpExecute);
    ControlObject_SetControlEventCallType(*ppButton, CONTROL_CALL_ON_RELEASE);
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

#ifndef INOTIA_HAVE_UIEquip_RefreshItemArea
void UIEquip_RefreshItemArea(void) {}
#endif

#ifndef INOTIA_HAVE_UIEquip_RestoreCurNode
void UIEquip_RestoreCurNode(void) {}
#endif
