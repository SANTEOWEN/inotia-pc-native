/* exceldata.h - EXCELDATA_*: the game's table files (docs/formats.md 4-6).
 *
 * A data table is "u32 record_count, u16 record_size, records". Callers get
 * the record pointer and the count/size truncated to u16/u8, as the original
 * stores them. game.dat is a directory of 100 such tables. Files are looked
 * up first in the app's private dir (installed, unwrapped copies; see
 * FILEPACK) and then as APK resources (wrapped, docs/formats.md 2.1). */
#ifndef INOTIA_GAME_CORE_EXCELDATA_H
#define INOTIA_GAME_CORE_EXCELDATA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EXCELDATA_TABLE_HEADER_SIZE 6 /* u32 count + u16 record size */
#define EXCELDATA_GAMEDATA_TABLE_COUNT 100

extern uint8_t *EXCELDATA_pData; /* the whole of game.dat */

int  EXCELDATA_Create(void);
int  EXCELDATA_LoadFullFile(const char *szName, uint8_t **ppData);
int  EXCELDATA_LoadFullResource(const char *szName, uint8_t **ppData);
int  EXCELDATA_LoadFileDataTable(const char *szName, uint8_t **ppData, uint16_t *pnRecordCount,
                                 uint8_t *pnRecordSize);
int  EXCELDATA_LoadResourceDataTable(const char *szName, uint8_t **ppData,
                                     uint16_t *pnRecordCount, uint8_t *pnRecordSize);
int  EXCELDATA_LoadDataTable(const char *szName, uint8_t **ppData, uint16_t *pnRecordCount,
                             uint8_t *pnRecordSize);
void EXCELDATA_FreeDataTable(uint8_t **ppData, uint16_t *pnRecordCount, uint8_t *pnRecordSize);
int  EXCELDATA_LoadMemoryText(const char *szName, uint8_t **ppText, uint16_t *pnCount);
void EXCELDATA_FreeMemoryText(uint8_t **ppText, uint16_t *pnCount);
const char *EXCELDATA_GetMemoryText(const uint8_t *pText, int nIndex);
int  EXCELDATA_AccessFileText(const char *szName, int nIndex, unsigned *pnLength);
int  EXCELDATA_AllocateFileText(const char *szName, int nIndex, char **ppText, unsigned *pnLength);
int  EXCELDATA_LoadFileText(const char *szName, int nIndex, char *szBuffer, int nBufferSize);
int  EXCELDATA_OpenFile(const char *szName, uint32_t *pnRecordCount, unsigned *pnRecordSize);
int  EXCELDATA_ReadFileRecordDirect(int hFile, void *pRecord, int nRecordSize);
int  EXCELDATA_SeekFileRecord(int hFile, int nIndex, int nRecordSize);
int  EXCELDATA_LoadGameData(void);
void EXCELDATA_UnloadGameData(void);
int  EXCELDATA_CreateGameData(int nTable, uint8_t **ppData, uint16_t *pnRecordCount,
                              uint8_t *pnRecordSize);

#ifdef __cplusplus
}
#endif
#endif
