/* devoptions.c - see devoptions.h. */
#include "game/state/devoptions.h"

#ifdef INOTIA_DEV_OPTIONS
#include <stdio.h>
#include <stdlib.h>

#include "game/char/char.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/ui/ui.h"

void DEVOPTIONS_Process(void)
{
    static int s_bDone;
    const char *szMap = getenv("INOTIA_START_MAP");
    const char *szLevel = getenv("INOTIA_START_LEVEL");
    const char *szPopup = getenv("INOTIA_START_POPUP");
    static int s_nFrames;
    int nMap, nX = 10, nY = 10;

    if (PLAYER_pActivePlayer != NULL && szPopup != NULL && ++s_nFrames == 60) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, atoi(szPopup));
    }
    if (s_bDone || PLAYER_pActivePlayer == NULL) {
        return;
    }
    s_bDone = 1;
    if (szLevel != NULL && atoi(szLevel) > 0) {
        CHAR_SetLevel(PLAYER_pActivePlayer, atoi(szLevel));
        PLAYER_pActivePlayer->nLife = CHAR_GetAttr(PLAYER_pActivePlayer, CHAR_ATTR_MAX_HP);
        PLAYER_pActivePlayer->nMana = CHAR_GetAttr(PLAYER_pActivePlayer, CHAR_ATTR_MAX_MP);
    }
    if (szMap != NULL && sscanf(szMap, "%d,%d,%d", &nMap, &nX, &nY) >= 1 && nMap >= 0 &&
        nMap < MAPINFOBASE_nRecordCount) {
        MAPSYSTEM_ChangeMap(nMap, nX, nY, DIR_DOWN);
    }
}
#endif
