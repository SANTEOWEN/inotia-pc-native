/* autosave.c - see autosave.h. */
#include "game/core/autosave.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/event/tutorial.h"
#include "game/hud/instantmsg.h"
#include "game/state/state.h"

#define NOTICE_FRAMES 30

static int s_bRequested;

int AUTOSAVE_IsOn(void)
{
    return APPINFO_GetGraphicValue(APPENV_GRAPHIC_AUTO_SAVE) != 0;
}

void AUTOSAVE_Set(int bOn)
{
    APPINFO_SetGraphicValue(APPENV_GRAPHIC_AUTO_SAVE, bOn);
}

void AUTOSAVE_Request(void)
{
    s_bRequested = 1;
}

void AUTOSAVE_Cancel(void)
{
    s_bRequested = 0;
}

/* Never in the middle of an event or a change of map, on a map that forbids saving, or
 * when everybody is dead: loading that would not go on where the player was. */
static int autosave_IsPossible(void)
{
    if (STATE_nState != STATE_GAME || GAMESTATE_nState != GAMESTATE_PLAY || PLAYER_pMainPlayer == NULL ||
        PLAYER_pActivePlayer == NULL || MAP_nID < 0 || !SAVE_IsOK())
        return 0;
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0)
            return 1;
    }
    return 0;
}

int AUTOSAVE_SaveNow(void)
{
    if (!AUTOSAVE_IsOn() || !autosave_IsPossible() || !SAVE_Save())
        return 0;
    Tutorialchecksave();
    s_bRequested = 0;
    return 1;
}

void AUTOSAVE_Process(void)
{
    if (!AUTOSAVE_IsOn())
        return;
    if (tutorialstate == TUTORIAL_1) { /* the lesson about the button that is not there */
        tutorialstate = TutorialGetStateAfterSave();
        tutorialdraw = 1;
    }
    if (!s_bRequested || !autosave_IsPossible())
        return;
    s_bRequested = 0;
    INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, AUTOSAVE_SaveNow() ? "Game saved" : "The game could not be saved", 0, 0, 0,
                         NOTICE_FRAMES, UTIL_TEXT_COPY, NULL);
}
