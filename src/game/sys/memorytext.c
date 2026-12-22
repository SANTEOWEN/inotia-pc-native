/* MEMORYTEXT: the text tables (current language, _E common, _Def default). */
#include "game/sys/memorytext.h"

#include <stddef.h>
#include <stdint.h>

#include "game/core/exceldata.h"

static uint8_t *MEMORYTEXT_pData; /* 0x3012e0 */
static uint16_t MEMORYTEXT_nRecordCount;
static uint8_t *MEMORYTEXT_pData_E; /* 0x3012f0 */
static uint16_t MEMORYTEXT_nRecordCount_E;
static uint8_t *MEMORYTEXT_pData_Def; /* 0x301300 */
static uint16_t MEMORYTEXT_nRecordCount_Def;

/* 0x1cb120 size 20 */
void MEMORYTEXT_Create(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData, &MEMORYTEXT_nRecordCount);
}

/* 0x1cb134 size 20 */
void MEMORYTEXT_Destroy(void)
{
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData, &MEMORYTEXT_nRecordCount);
}

/* 0x1cb148 size 48 */
const char *MEMORYTEXT_GetText(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData, nTextID);
    return NULL;
}

/* 0x1cb178 size 20 */
void MEMORYTEXT_Create_E(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData_E, &MEMORYTEXT_nRecordCount_E);
}

/* 0x1cb18c size 20 */
void MEMORYTEXT_Destroy_E(void)
{
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData_E, &MEMORYTEXT_nRecordCount_E);
}

/* 0x1cb1a0 size 48 */
const char *MEMORYTEXT_GetText_E(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount_E)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData_E, nTextID);
    return NULL;
}

/* 0x1cb1d0 size 20 */
void MEMORYTEXT_Create_Def(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData_Def, &MEMORYTEXT_nRecordCount_Def);
}

/* 0x1cb1e4 size 20 */
void MEMORYTEXT_Destroy_Def(void)
{
    EXCELDATA_FreeMemoryText(&MEMORYTEXT_pData_Def, &MEMORYTEXT_nRecordCount_Def);
}

/* 0x1cb1f8 size 48 */
const char *MEMORYTEXT_GetText_Def(int nTextID)
{
    if (nTextID < MEMORYTEXT_nRecordCount_Def)
        return EXCELDATA_GetMemoryText(MEMORYTEXT_pData_Def, nTextID);
    return NULL;
}
