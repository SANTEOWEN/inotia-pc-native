/* gameplay.h - GAMEPLAY_* and the keys while the game is played. */
#ifndef INOTIA_GAME_STATE_GAMEPLAY_H
#define INOTIA_GAME_STATE_GAMEPLAY_H

#include "game/char/char.h"
#include "game/core/map.h"

#ifdef __cplusplus
extern "C" {
#endif

int  GAMEPLAY_GoMapLink(const MAPLINK *pLink); /* 1: on the way to another map, or asked first */
void GAMEPLAY_AlaramSaveNotice(intptr_t nMapID);
/* From a cell. bDirection: only a link that is entered in the direction pChar looks */
int  GAMEPLAY_GoMapLinkByChar(CHAR *pChar, int nCX, int nCY, int bDirection);

void GAMESTATE_PressKeyPlay(int nCode); /* every frame while a key is held */

#ifdef __cplusplus
}
#endif
#endif
