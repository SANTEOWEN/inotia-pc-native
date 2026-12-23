/* maptrash.c - see maptrash.h. */
#include "game/draw/maptrash.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/core/util.h"

#define TRASH_USED INT32_MIN

int32_t *MAPTRASHSYSTEM_pTrash;

/* 0x001c8394 size 24. PORT: also the unused second half, which goes into the
 * saved games; check */
void MAPTRASHSYSTEM_Initialize(void)
{
    if (MAPTRASHSYSTEM_pTrash != NULL) {
        memset(MAPTRASHSYSTEM_pTrash, 0, MAPTRASHSYSTEM_COUNT * 8);
    }
}

/* 0x001c83ac size 56 */
void MAPTRASHSYSTEM_Create(void)
{
    MAPTRASHSYSTEM_pTrash = MEM_Malloc(MAPTRASHSYSTEM_COUNT * 8);
    MAPTRASHSYSTEM_Initialize();
}

/* 0x001c83e4 size 48 */
void MAPTRASHSYSTEM_Destroy(void)
{
    if (MAPTRASHSYSTEM_pTrash != NULL) {
        MEM_Free(MAPTRASHSYSTEM_pTrash);
        MAPTRASHSYSTEM_pTrash = NULL;
    }
}

/* 0x001c8414 size 184 */
int MAPTRASHSYSTEM_Find(int nMapID, int nKind, int nID)
{
    if (MAPTRASHSYSTEM_pTrash == NULL) {
        return -1;
    }
    for (int i = 0; i < MAPTRASHSYSTEM_COUNT; i++) {
        const int32_t nTrash = MAPTRASHSYSTEM_pTrash[i];

        if (nTrash < 0 && UTIL_GetBitValue(nTrash, 30, 21) == nMapID &&
            UTIL_GetBitValue(nTrash, 20, 16) == nKind && UTIL_GetBitValue(nTrash, 15, 0) == nID) {
            return i;
        }
    }
    return -1;
}

/* 0x001c84cc size 48 */
int MAPTRASHSYSTEM_FindEmptySlot(void)
{
    if (MAPTRASHSYSTEM_pTrash == NULL) {
        return -1;
    }
    for (int i = 0; i < MAPTRASHSYSTEM_COUNT; i++) {
        if (MAPTRASHSYSTEM_pTrash[i] >= 0) {
            return i;
        }
    }
    return -1;
}

/* 0x001c84fc size 124 */
int MAPTRASHSYSTEM_SetTrash(int nSlot, int nMapID, int nKind, int nID)
{
    int32_t nTrash = UTIL_SetBitValue(0, 30, 21, nMapID);

    nTrash = UTIL_SetBitValue(nTrash, 20, 16, nKind);
    nTrash = UTIL_SetBitValue(nTrash, 15, 0, nID);
    MAPTRASHSYSTEM_pTrash[nSlot] = nTrash | TRASH_USED;
    return 1;
}

/* 0x001c8578 size 308 */
int MAPTRASHSYSTEM_Add(int nMapID, int nKind, int nID)
{
    int nSlot;

    if (MAPTRASHSYSTEM_Find(nMapID, nKind, nID) != -1) {
        return 1;
    }
    nSlot = MAPTRASHSYSTEM_FindEmptySlot();
    if (nSlot == -1) {
        return 0;
    }
    return MAPTRASHSYSTEM_SetTrash(nSlot, nMapID, nKind, nID);
}

/* 0x001c86ac size 204 */
int MAPTRASHSYSTEM_Remove(int nMapID, int nKind, int nID)
{
    const int nSlot = MAPTRASHSYSTEM_Find(nMapID, nKind, nID);

    if (nSlot == -1) {
        return 0;
    }
    MAPTRASHSYSTEM_pTrash[nSlot] = 0;
    return 1;
}

/* 0x001c8778 size 4: empty; MAP_LoadLayer asks MAPTRASHSYSTEM_Find itself */
void MAPTRASHSYSTEM_Apply(void)
{
}
