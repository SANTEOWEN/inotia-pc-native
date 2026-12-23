/* res.h - RES_*: loading read-only game resources through CS_knlGetResource. */
#ifndef INOTIA_GAME_CORE_RES_H
#define INOTIA_GAME_CORE_RES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* RES_LoadToHeap returns the CS_knlCalloc block holding the whole resource
 * (free with CS_knlFree), or one of these small negative errors. */
enum {
    RES_ERROR_NOT_FOUND = -1,
    RES_ERROR_READ      = -2,
    RES_ERROR_NO_MEMORY = -3
};

intptr_t RES_LoadToHeap(const char *szName, int *pnSize);

/* Not `hData < 0`: 64-bit ARM Android puts a tag into the top byte of every heap
 * address (Android 11 and later), which makes good addresses negative. */
static inline int RES_IsError(intptr_t hData)
{
    return (uintptr_t)hData >= (uintptr_t)RES_ERROR_NO_MEMORY;
}

int      RES_LoadToPool(const char *szName, uint8_t **ppData, int *pnSize);
int      RES_MoveToFilePack(int hFile, const char *szName, int bUnwrap);
int      RES_MoveToFileEx(const char *szName, int bUnwrap);

#ifdef __cplusplus
}
#endif
#endif
