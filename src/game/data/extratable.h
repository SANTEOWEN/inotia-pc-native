/* extratable.h - PORT: rows of ours behind those of a table of game.dat (tables.h), so that what
 * they describe is like anything of the original everywhere else. All names are invented. */
#ifndef INOTIA_GAME_DATA_EXTRATABLE_H
#define INOTIA_GAME_DATA_EXTRATABLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A table with one more row, in memory of its own. All zero: not in use */
typedef struct EXTRATABLE {
    uint8_t **ppData;
    uint16_t *pnRecordCount;
    uint8_t  *pOld;
    uint8_t  *pNew; /* NULL: not in use */
} EXTRATABLE;

/* The new row, all zero, or NULL: no memory, or the table is not loaded or has rows of another size */
void *EXTRATABLE_AddRow(EXTRATABLE *pTable, uint8_t **ppData, uint16_t *pnRecordCount, size_t nRecordSize,
                        size_t nSize);
#define EXTRATABLE_ADD(pTable, name) \
    ((name##_Record *)EXTRATABLE_AddRow(pTable, &name##_pData, &name##_nRecordCount, name##_nRecordSize, \
                                        sizeof(name##_Record)))
void  EXTRATABLE_RemoveRow(EXTRATABLE *pTable); /* the table as it was */

#ifdef __cplusplus
}
#endif
#endif
