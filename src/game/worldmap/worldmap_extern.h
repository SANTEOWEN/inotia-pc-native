/* worldmap_extern.h - functions of the game menu and the play screen that the world
 * map uses; stand-ins in worldmap_fallback.c. */
#ifndef INOTIA_GAME_WORLDMAP_WORLDMAP_EXTERN_H
#define INOTIA_GAME_WORLDMAP_WORLDMAP_EXTERN_H

#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int8_t UIPlay_i8MapMode; /* 0x2d72cc: 0 none, 1 the small map */

ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent);
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent);
void           UIGameMenu_InitBackButton(ControlObject *pButton);
ControlObject *UIPlay_GetInstance(void);

#ifdef __cplusplus
}
#endif
#endif
