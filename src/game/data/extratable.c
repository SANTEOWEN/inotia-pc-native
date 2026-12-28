/* extratable.c - see extratable.h. */
#include "game/data/extratable.h"

#include <string.h>

#include "game/core/mem.h"

void *EXTRATABLE_AddRow(EXTRATABLE *pTable, uint8_t **ppData, uint16_t *pnRecordCount, size_t nRecordSize,
                        size_t nSize)
{
    const size_t nOld = *pnRecordCount * nSize;

    if (*ppData == NULL || nRecordSize != nSize) {
        return NULL;
    }
    pTable->ppData = ppData;
    pTable->pnRecordCount = pnRecordCount;
    pTable->pOld = *ppData;
    pTable->pNew = MEM_Malloc(nOld + nSize);
    if (pTable->pNew == NULL) {
        return NULL;
    }
    memcpy(pTable->pNew, pTable->pOld, nOld);
    memset(pTable->pNew + nOld, 0, nSize);
    *ppData = pTable->pNew;
    ++*pnRecordCount;
    return pTable->pNew + nOld;
}

void EXTRATABLE_RemoveRow(EXTRATABLE *pTable)
{
    if (pTable->pNew == NULL) {
        return;
    }
    if (*pTable->ppData == pTable->pNew) { /* or the tables were loaded again */
        *pTable->ppData = pTable->pOld;
        --*pTable->pnRecordCount;
    }
    MEM_Free(pTable->pNew);
    pTable->pNew = NULL;
}
