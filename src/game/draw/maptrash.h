/* maptrash.h - MAPTRASHSYSTEM: which people and monsters events have taken
 * off a map for good. Saved with the game. */
#ifndef INOTIA_GAME_DRAW_MAPTRASH_H
#define INOTIA_GAME_DRAW_MAPTRASH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAPTRASHSYSTEM_COUNT 256

/* nKind (names invented) */
enum { MAPTRASH_KIND_MONSTER = 1, MAPTRASH_KIND_NPC = 2 };

/* Bit 31: in use, 21-30 map, 16-20 kind, 0-15 table row. The memory and the
 * saved games have MAPTRASHSYSTEM_COUNT * 8 bytes, of which the second half is
 * never used (the entries were longs in the 32-bit version). */
extern int32_t *MAPTRASHSYSTEM_pTrash;

void MAPTRASHSYSTEM_Create(void);
void MAPTRASHSYSTEM_Destroy(void);
void MAPTRASHSYSTEM_Initialize(void);
int  MAPTRASHSYSTEM_Find(int nMapID, int nKind, int nID); /* -1: not there */
int  MAPTRASHSYSTEM_FindEmptySlot(void);                  /* -1: full */
int  MAPTRASHSYSTEM_SetTrash(int nSlot, int nMapID, int nKind, int nID);
int  MAPTRASHSYSTEM_Add(int nMapID, int nKind, int nID);
int  MAPTRASHSYSTEM_Remove(int nMapID, int nKind, int nID);
void MAPTRASHSYSTEM_Apply(void);

#ifdef __cplusplus
}
#endif
#endif
