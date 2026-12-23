/* ui_scene_fallback.c - link-time stand-ins for the popup screens (popup.h)
 * whose modules are not written yet; each is compiled out as soon as another
 * source file defines the function. A screen without its module closes itself. */
#include "game/menu/gamemenu.h"
#include "game/todo.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_SAVESLOT
void Scene_Init_POPUP_SC_SAVESLOT(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_SAVESLOT");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_SAVESLOT
void Scene_Process_POPUP_SC_SAVESLOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_SAVESLOT
void Scene_Terminate_POPUP_SC_SAVESLOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_SAVESLOT
void Scene_Resume_POPUP_SC_SAVESLOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_SAVESLOT
int64_t Scene_Event_POPUP_SC_SAVESLOT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_SELECT_CHARACTER
void Scene_Init_POPUP_SC_SELECT_CHARACTER(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_SELECT_CHARACTER");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_SELECT_CHARACTER
void Scene_Process_POPUP_SC_SELECT_CHARACTER(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_SELECT_CHARACTER
void Scene_Terminate_POPUP_SC_SELECT_CHARACTER(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_SELECT_CHARACTER
void Scene_Resume_POPUP_SC_SELECT_CHARACTER(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_SELECT_CHARACTER
int64_t Scene_Event_POPUP_SC_SELECT_CHARACTER(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_OPTION_MMENU
void Scene_Init_POPUP_SC_OPTION_MMENU(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_OPTION_MMENU");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_OPTION_MMENU
void Scene_Process_POPUP_SC_OPTION_MMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_OPTION_MMENU
void Scene_Terminate_POPUP_SC_OPTION_MMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_OPTION_MMENU
void Scene_Resume_POPUP_SC_OPTION_MMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_OPTION_MMENU
int64_t Scene_Event_POPUP_SC_OPTION_MMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_CHARACTER_INFO
void Scene_Init_POPUP_SC_CHARACTER_INFO(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_CHARACTER_INFO");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_CHARACTER_INFO
void Scene_Process_POPUP_SC_CHARACTER_INFO(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_CHARACTER_INFO
void Scene_Terminate_POPUP_SC_CHARACTER_INFO(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_CHARACTER_INFO
void Scene_Resume_POPUP_SC_CHARACTER_INFO(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_CHARACTER_INFO
int64_t Scene_Event_POPUP_SC_CHARACTER_INFO(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_EQUIP
void Scene_Init_POPUP_SC_EQUIP(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_EQUIP");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_EQUIP
void Scene_Process_POPUP_SC_EQUIP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_EQUIP
void Scene_Terminate_POPUP_SC_EQUIP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_EQUIP
void Scene_Resume_POPUP_SC_EQUIP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_EQUIP
int64_t Scene_Event_POPUP_SC_EQUIP(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_SKILL
void Scene_Init_POPUP_SC_SKILL(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_SKILL");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_SKILL
void Scene_Process_POPUP_SC_SKILL(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_SKILL
void Scene_Terminate_POPUP_SC_SKILL(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_SKILL
void Scene_Resume_POPUP_SC_SKILL(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_SKILL
int64_t Scene_Event_POPUP_SC_SKILL(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_QUESTMENU
void Scene_Init_POPUP_SC_QUESTMENU(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_QUESTMENU");
    GAMEMENU_EmptyTab_Init(GAMEMENU_QUEST);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_QUESTMENU
void Scene_Process_POPUP_SC_QUESTMENU(void)
{
    GAMEMENU_EmptyTab_Process();
}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_QUESTMENU
void Scene_Terminate_POPUP_SC_QUESTMENU(void)
{
    GAMEMENU_EmptyTab_Terminate();
}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_QUESTMENU
void Scene_Resume_POPUP_SC_QUESTMENU(void)
{
    UI_SetRefreshLCDFlag(1);
}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_QUESTMENU
int64_t Scene_Event_POPUP_SC_QUESTMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return GAMEMENU_EmptyTab_Event(nType, nParam);
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_MERCENARY_MANAGER
void Scene_Init_POPUP_SC_MERCENARY_MANAGER(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_MERCENARY_MANAGER");
    GAMEMENU_EmptyTab_Init(GAMEMENU_MERCENARY);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_MERCENARY_MANAGER
void Scene_Process_POPUP_SC_MERCENARY_MANAGER(void)
{
    GAMEMENU_EmptyTab_Process();
}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_MERCENARY_MANAGER
void Scene_Terminate_POPUP_SC_MERCENARY_MANAGER(void)
{
    GAMEMENU_EmptyTab_Terminate();
}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_MERCENARY_MANAGER
void Scene_Resume_POPUP_SC_MERCENARY_MANAGER(void)
{
    UI_SetRefreshLCDFlag(1);
}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_MERCENARY_MANAGER
int64_t Scene_Event_POPUP_SC_MERCENARY_MANAGER(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    return GAMEMENU_EmptyTab_Event(nType, nParam);
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_SYSTEMMENU
void Scene_Init_POPUP_SC_SYSTEMMENU(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_SYSTEMMENU");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_SYSTEMMENU
void Scene_Process_POPUP_SC_SYSTEMMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_SYSTEMMENU
void Scene_Terminate_POPUP_SC_SYSTEMMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_SYSTEMMENU
void Scene_Resume_POPUP_SC_SYSTEMMENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_SYSTEMMENU
int64_t Scene_Event_POPUP_SC_SYSTEMMENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_SHORTCUT_MENU
void Scene_Init_POPUP_SC_SHORTCUT_MENU(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_SHORTCUT_MENU");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_SHORTCUT_MENU
void Scene_Process_POPUP_SC_SHORTCUT_MENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_SHORTCUT_MENU
void Scene_Terminate_POPUP_SC_SHORTCUT_MENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_SHORTCUT_MENU
void Scene_Resume_POPUP_SC_SHORTCUT_MENU(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_SHORTCUT_MENU
int64_t Scene_Event_POPUP_SC_SHORTCUT_MENU(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INPUT_ITEMCOUNT
void Scene_Init_POPUP_SC_INPUT_ITEMCOUNT(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INPUT_ITEMCOUNT");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INPUT_ITEMCOUNT
void Scene_Process_POPUP_SC_INPUT_ITEMCOUNT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INPUT_ITEMCOUNT
void Scene_Terminate_POPUP_SC_INPUT_ITEMCOUNT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INPUT_ITEMCOUNT
void Scene_Resume_POPUP_SC_INPUT_ITEMCOUNT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INPUT_ITEMCOUNT
int64_t Scene_Event_POPUP_SC_INPUT_ITEMCOUNT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_NPC
void Scene_Init_POPUP_SC_NPC(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_NPC");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_NPC
void Scene_Process_POPUP_SC_NPC(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_NPC
void Scene_Terminate_POPUP_SC_NPC(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_NPC
void Scene_Resume_POPUP_SC_NPC(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_NPC
int64_t Scene_Event_POPUP_SC_NPC(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_NPC_QUEST
void Scene_Init_POPUP_SC_NPC_QUEST(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_NPC_QUEST");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_NPC_QUEST
void Scene_Process_POPUP_SC_NPC_QUEST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_NPC_QUEST
void Scene_Terminate_POPUP_SC_NPC_QUEST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_NPC_QUEST
void Scene_Resume_POPUP_SC_NPC_QUEST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_NPC_QUEST
int64_t Scene_Event_POPUP_SC_NPC_QUEST(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_NPC_REST
void Scene_Init_POPUP_SC_NPC_REST(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_NPC_REST");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_NPC_REST
void Scene_Process_POPUP_SC_NPC_REST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_NPC_REST
void Scene_Terminate_POPUP_SC_NPC_REST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_NPC_REST
void Scene_Resume_POPUP_SC_NPC_REST(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_NPC_REST
int64_t Scene_Event_POPUP_SC_NPC_REST(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_NPC_REVIVE
void Scene_Init_POPUP_SC_NPC_REVIVE(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_NPC_REVIVE");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_NPC_REVIVE
void Scene_Process_POPUP_SC_NPC_REVIVE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_NPC_REVIVE
void Scene_Terminate_POPUP_SC_NPC_REVIVE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_NPC_REVIVE
void Scene_Resume_POPUP_SC_NPC_REVIVE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_NPC_REVIVE
int64_t Scene_Event_POPUP_SC_NPC_REVIVE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_STORE
void Scene_Init_POPUP_SC_STORE(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_STORE");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_STORE
void Scene_Process_POPUP_SC_STORE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_STORE
void Scene_Terminate_POPUP_SC_STORE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_STORE
void Scene_Resume_POPUP_SC_STORE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_STORE
int64_t Scene_Event_POPUP_SC_STORE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_CHOICE
void Scene_Init_POPUP_SC_CHOICE(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_CHOICE");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_CHOICE
void Scene_Process_POPUP_SC_CHOICE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_CHOICE
void Scene_Terminate_POPUP_SC_CHOICE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_CHOICE
void Scene_Resume_POPUP_SC_CHOICE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_CHOICE
int64_t Scene_Event_POPUP_SC_CHOICE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_MIX
void Scene_Init_POPUP_SC_MIX(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_MIX");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_MIX
void Scene_Process_POPUP_SC_MIX(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_MIX
void Scene_Terminate_POPUP_SC_MIX(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_MIX
void Scene_Resume_POPUP_SC_MIX(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_MIX
int64_t Scene_Event_POPUP_SC_MIX(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_WIPEOUT
void Scene_Init_POPUP_SC_WIPEOUT(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_WIPEOUT");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_WIPEOUT
void Scene_Process_POPUP_SC_WIPEOUT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_WIPEOUT
void Scene_Terminate_POPUP_SC_WIPEOUT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_WIPEOUT
void Scene_Resume_POPUP_SC_WIPEOUT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_WIPEOUT
int64_t Scene_Event_POPUP_SC_WIPEOUT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_WORLDMAP
void Scene_Init_POPUP_SC_WORLDMAP(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_WORLDMAP");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_WORLDMAP
void Scene_Process_POPUP_SC_WORLDMAP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_WORLDMAP
void Scene_Terminate_POPUP_SC_WORLDMAP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_WORLDMAP
void Scene_Resume_POPUP_SC_WORLDMAP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_WORLDMAP
int64_t Scene_Event_POPUP_SC_WORLDMAP(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_HOT
void Scene_Init_POPUP_SC_INAPP_HOT(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_HOT");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_HOT
void Scene_Process_POPUP_SC_INAPP_HOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_HOT
void Scene_Terminate_POPUP_SC_INAPP_HOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_HOT
void Scene_Resume_POPUP_SC_INAPP_HOT(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_HOT
int64_t Scene_Event_POPUP_SC_INAPP_HOT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_GEMSHOP
void Scene_Init_POPUP_SC_INAPP_GEMSHOP(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_GEMSHOP");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_GEMSHOP
void Scene_Process_POPUP_SC_INAPP_GEMSHOP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_GEMSHOP
void Scene_Terminate_POPUP_SC_INAPP_GEMSHOP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_GEMSHOP
void Scene_Resume_POPUP_SC_INAPP_GEMSHOP(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_GEMSHOP
int64_t Scene_Event_POPUP_SC_INAPP_GEMSHOP(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_GOODS
void Scene_Init_POPUP_SC_INAPP_GOODS(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_GOODS");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_GOODS
void Scene_Process_POPUP_SC_INAPP_GOODS(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_GOODS
void Scene_Terminate_POPUP_SC_INAPP_GOODS(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_GOODS
void Scene_Resume_POPUP_SC_INAPP_GOODS(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_GOODS
int64_t Scene_Event_POPUP_SC_INAPP_GOODS(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_WEAPON
void Scene_Init_POPUP_SC_INAPP_WEAPON(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_WEAPON");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_WEAPON
void Scene_Process_POPUP_SC_INAPP_WEAPON(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_WEAPON
void Scene_Terminate_POPUP_SC_INAPP_WEAPON(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_WEAPON
void Scene_Resume_POPUP_SC_INAPP_WEAPON(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_WEAPON
int64_t Scene_Event_POPUP_SC_INAPP_WEAPON(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_ARMOR
void Scene_Init_POPUP_SC_INAPP_ARMOR(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_ARMOR");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_ARMOR
void Scene_Process_POPUP_SC_INAPP_ARMOR(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_ARMOR
void Scene_Terminate_POPUP_SC_INAPP_ARMOR(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_ARMOR
void Scene_Resume_POPUP_SC_INAPP_ARMOR(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_ARMOR
int64_t Scene_Event_POPUP_SC_INAPP_ARMOR(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_INAPP_PACKAGE
void Scene_Init_POPUP_SC_INAPP_PACKAGE(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_INAPP_PACKAGE");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_INAPP_PACKAGE
void Scene_Process_POPUP_SC_INAPP_PACKAGE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_INAPP_PACKAGE
void Scene_Terminate_POPUP_SC_INAPP_PACKAGE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_INAPP_PACKAGE
void Scene_Resume_POPUP_SC_INAPP_PACKAGE(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_INAPP_PACKAGE
int64_t Scene_Event_POPUP_SC_INAPP_PACKAGE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_Scene_Init_POPUP_SC_DAILY_REWARD
void Scene_Init_POPUP_SC_DAILY_REWARD(void)
{
    INOTIA_TODO("Scene_Init_POPUP_SC_DAILY_REWARD");
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
}
#endif
#ifndef INOTIA_HAVE_Scene_Process_POPUP_SC_DAILY_REWARD
void Scene_Process_POPUP_SC_DAILY_REWARD(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Terminate_POPUP_SC_DAILY_REWARD
void Scene_Terminate_POPUP_SC_DAILY_REWARD(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Resume_POPUP_SC_DAILY_REWARD
void Scene_Resume_POPUP_SC_DAILY_REWARD(void) {}
#endif
#ifndef INOTIA_HAVE_Scene_Event_POPUP_SC_DAILY_REWARD
int64_t Scene_Event_POPUP_SC_DAILY_REWARD(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
#endif
