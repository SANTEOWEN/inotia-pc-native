/* test_char_systems.h - the pools MAP_Load needs to put characters on a map,
 * created as GAMELOADER_LoadStep does. */
#ifndef INOTIA_TEST_CHAR_SYSTEMS_H
#define INOTIA_TEST_CHAR_SYSTEMS_H

#include "game/char/act.h"
#include "game/char/astar.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/draw/effect.h"
#include "game/draw/gobj.h"
#include "game/draw/maptrash.h"
#include "game/event/event.h"
#include "game/event/quest.h"
#include "game/item/acttrans.h"
#include "game/item/item.h"
#include "game/monster/gensystem.h"

static inline void test_create_char_systems(void)
{
    CHARSYSTEM_Create();
    ACTSYSTEM_Create();
    BUFFSYSTEM_Create();
    HATESYSTEM_Create();
    PATHPOOL_Create();
    CHARSTATEPOOL_Create();
    EFFECTSYSTEM_Create();
    GOBJSYSTEM_Create();
    ASSYSTEM_Create();
    CHARLOCSYSTEM_Create();
    NAMEHIDESYSTEM_Create();
    ITEMSYSTEM_Create();
    INVEN_Initialize();
    ACTTRANSSYSTEM_Create();
    GENSYSTEM_Create();
    MAPTRASHSYSTEM_Create();
    MERCENARYGROUPSKILLSYSTEM_Initialize();
    EVTSYSTEM_Create(); /* after EXCELDATA_Create: one bit for each event */
    QUESTSYSTEM_Create();
}

#endif
