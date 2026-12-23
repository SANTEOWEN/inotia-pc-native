/* emptytab.c - what the menu shows for a tab whose screen is not written yet.
 * Not in the original; goes away with the last stand-in of ui_scene_fallback.c. */
#include <stddef.h>

#include "game/char/char_extern.h"
#include "game/menu/gamemenu.h"
#include "game/sgl/grpx.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"

static ControlObject *s_pBase;
static ControlObject *s_pBack;
static ControlObject *s_pMenuGroup;

static int64_t EmptyTab_ButtonBackExe(ControlObject *pButton)
{
    (void)pButton;
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
    return CONTROL_HANDLED;
}

void GAMEMENU_EmptyTab_Init(int nMenu)
{
    UI_SetRefreshLCDFlag(1);
    s_pBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pBack = ControlButton_Create(s_pBase, EmptyTab_ButtonBackExe);
    UIGameMenu_InitBackButton(s_pBack);
    s_pMenuGroup = UIGameMenu_CreateMenuGroupControl(s_pBase);
    UIGameMenu_SetCurrentMenu(s_pMenuGroup, nMenu);
}

void GAMEMENU_EmptyTab_Process(void)
{
    GAMEMENU_DrawBackground();
    GRPX_Start();
    GAMEMENU_DrawTabs(s_pBack, s_pMenuGroup);
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

void GAMEMENU_EmptyTab_Terminate(void)
{
    TouchHandle_DeleteControl(s_pBase);
}

int64_t GAMEMENU_EmptyTab_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pBase, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        GAMEMENU_PressTabKeys();
        KEY_bPressed = 0;
    } else if (nType == CONTROL_INPUT_KEYRELEASE && KEY_bReleased && !GAMEMENU_ReleaseTabKeys()) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
            EmptyTab_ButtonBackExe(NULL);
        KEY_bPressed = 0;
    }
    return 0;
}
