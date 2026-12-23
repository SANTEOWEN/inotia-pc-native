/* evtscene.h - what the scenes NPC, NPC_QUEST, CHOICE and QUESTMENU have in
 * common; inlined in each of them in the original, EVTSCENE_ names invented. */
#ifndef INOTIA_GAME_EVENT_EVTSCENE_H
#define INOTIA_GAME_EVENT_EVTSCENE_H

#include <stdint.h>

#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/control.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Touch goes to the controls below pBase, keys to the two functions */
static inline int64_t EVTSCENE_Event(ControlObject *pBase, int64_t nType, intptr_t nParam,
                                     int64_t (*fpPress)(void), int64_t (*fpRelease)(void))
{
    switch (nType) {
    case CONTROL_INPUT_PRESS:
    case CONTROL_INPUT_RELEASE:
    case CONTROL_INPUT_MOVE:
        TouchHandle_Event(pBase, nType, (const void *)nParam, NULL);
        return 0;
    case CONTROL_INPUT_KEYPRESS:
        return fpPress();
    case CONTROL_INPUT_KEYRELEASE:
        return fpRelease();
    default:
        return 0;
    }
}

static inline int64_t EVTSCENE_PressKey(void (*fpPress)(void))
{
    if (KEY_bPressed) {
        if (KEY_usingInputCategory == 0)
            fpPress();
        KEY_bPressed = 0;
    }
    return 0;
}

/* The back button of a window, or its key */
static inline void EVTSCENE_Close(void)
{
    SOUNDSYSTEM_Play(0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlayPorting_bDrawFlag = 1;
}

static inline int64_t EVTSCENE_ReleaseKey(void (*fpRelease)(void))
{
    if (KEY_bReleased) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK))
            EVTSCENE_Close();
        if (KEY_usingInputCategory == 0)
            fpRelease();
        KEY_ResetReleased();
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
#endif
