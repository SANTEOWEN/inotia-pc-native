/* event_extern.h - foreign functions and globals src/game/event uses whose
 * owners have no header yet. event_fallback.c holds a stand-in for each; CMake
 * drops it as soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_EVENT_EXTERN_H
#define INOTIA_GAME_EVENT_EXTERN_H

#include "game/core/map.h"
#include "game/draw/maptrash.h"
#include "game/hud/instantmsg.h"
#include "game/menu/gamemenu.h"
#include "game/monster/monsystem.h"
#endif
