/* monster_extern.h - functions this lane's files use whose owners have no
 * header yet; stand-ins in monster_fallback.c. */
#ifndef INOTIA_GAME_MONSTER_EXTERN_H
#define INOTIA_GAME_MONSTER_EXTERN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int EVTSYSTEM_GetEventState(int nEvent);
int EVTSYSTEM_CheckCondition(int nEvent, int nWhen);

#ifdef __cplusplus
}
#endif
#endif
