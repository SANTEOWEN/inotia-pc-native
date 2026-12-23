/* monster_fallback.c - see monster_extern.h. */
#include "game/monster/monster_extern.h"

#include "game/todo.h"

#ifndef INOTIA_HAVE_EVTSYSTEM_CheckCondition
int EVTSYSTEM_CheckCondition(int nEvent, int nWhen)
{
    (void)nEvent;
    (void)nWhen;
    INOTIA_TODO("EVTSYSTEM_CheckCondition");
    return 0;
}
#endif
