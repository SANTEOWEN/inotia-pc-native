/* GLOBAL: the parameters of the event being handled, kept for text input. */
#ifndef INOTIA_GAME_SYS_GLOBAL_H
#define INOTIA_GAME_SYS_GLOBAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A pointer event's position in UI pixels (g_Pointer, 24 bytes). Pointer
 * events (0x17..0x1a) carry its address as their parameter, key events the key
 * code itself, both in an intptr_t. Name invented; nZ is never written. */
typedef struct EVENT_PARAM {
    int64_t nX; /* +0x00 */
    int64_t nY; /* +0x08 */
    int64_t nZ; /* +0x10 */
} EVENT_PARAM;

/* The last event's parameter word (in nX) */
EVENT_PARAM *GLOBAL_GetPointer(void);
void GLOBAL_SetPointer(const int *pnType, const EVENT_PARAM *pParam);

#ifdef __cplusplus
}
#endif
#endif
