/* MEMORYTEXT: the text tables (current language, _E common, _Def default). */
#include "game/sys/memorytext.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "game/core/exceldata.h"

static uint8_t *MEMORYTEXT_pData; /* 0x3012e0 */
static uint16_t MEMORYTEXT_nRecordCount;
static uint8_t *MEMORYTEXT_pData_E; /* 0x3012f0 */
static uint16_t MEMORYTEXT_nRecordCount_E;
static uint8_t *MEMORYTEXT_pData_Def; /* 0x301300 */
static uint16_t MEMORYTEXT_nRecordCount_Def;

/* ---- PORT: offline ------------------------------------------------------------------
 * Three texts also speak of what is not there any more. Each is made shorter in
 * place, in the same way in every language. */

#define TEXT_HUD_BUTTONS 35309 /* the help: "save, the shop, the menu" */
#define TEXT_DELETE_SLOT 35329 /* a question, then a word about bought items */
#define TEXT_SLOT_INFO   35487 /* three lines, the last about the data backup */
#define LINE_BREAK       "&N"

/* The first of the separators in the text; its length goes to *pnLength */
static char *memorytext_Find(char *szText, const char *const *pszSeparator, size_t *pnLength)
{
    char *pFirst = NULL;

    for (; *pszSeparator != NULL; pszSeparator++) {
        char *pFound = strstr(szText, *pszSeparator);

        if (pFound != NULL && (pFirst == NULL || pFound < pFirst)) {
            pFirst = pFound;
            *pnLength = strlen(*pszSeparator);
        }
    }
    return pFirst;
}

static void memorytext_RemoveOnline(void)
{
    static const char *const aszComma[] = { ",", "\xe3\x80\x81", "\xef\xbc\x8c", NULL }; /* U+3001, U+FF0C */
    static const char *const aszQuestion[] = { "?", "\xef\xbc\x9f", NULL };                /* U+FF1F */
    char *pText, *pFirst, *pSecond;
    size_t nLength;

    if (MEMORYTEXT_nRecordCount <= TEXT_SLOT_INFO)
        return;
    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_HUD_BUTTONS);
    pFirst = memorytext_Find(pText, aszComma, &nLength);
    pSecond = pFirst == NULL ? NULL : memorytext_Find(pFirst + nLength, aszComma, &nLength);
    if (pSecond != NULL)
        memmove(pFirst, pSecond, strlen(pSecond) + 1);

    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_DELETE_SLOT);
    pFirst = memorytext_Find(pText, aszQuestion, &nLength);
    if (pFirst != NULL)
        pFirst[nLength] = '\0';

    pText = (char *)EXCELDATA_GetMemoryText(MEMORYTEXT_pData, TEXT_SLOT_INFO);
    pFirst = strstr(pText, LINE_BREAK);
    pSecond = pFirst == NULL ? NULL : strstr(pFirst + strlen(LINE_BREAK), LINE_BREAK);
    if (pSecond != NULL)
        *pSecond = '\0';
}

/* 0x1cb120 size 20 */
void MEMORYTEXT_Create(const char *szFile)
{
    EXCELDATA_LoadMemoryText(szFile, &MEMORYTEXT_pData, &MEMORYTEXT_nRecordCount);
    memorytext_RemoveOnline(); /* PORT: offline */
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
