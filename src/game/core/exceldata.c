/* exceldata.c - EXCELDATA_*: table loading. */
#include "game/core/exceldata.h"

#include <stdio.h>
#include <string.h>

#include "game/char/bossrescale.h"
#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/lzma.h"
#include "game/core/mem.h"
#include "game/core/res.h"

#define EXCELDATA_WRAP_LZMA 1
#define EXCELDATA_TEXT_INDEX_SIZE 5 /* u24 offset + u16 length */

uint8_t *EXCELDATA_pData;

/* Binds game.dat table N to the BASE_pData / BASE_nRecordCount /
 * BASE_nRecordSize globals of its owner module. */
#define EXCELDATA_CREATE_TABLE(n, BASE) \
    EXCELDATA_CreateGameData((n), &BASE##_pData, &BASE##_nRecordCount, &BASE##_nRecordSize)

/* 0x0013ad24 size 4040 */
int EXCELDATA_Create(void)
{
    if (!EXCELDATA_LoadGameData())
        return 0;
    if (!EXCELDATA_CREATE_TABLE(0, CHARCLASSBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(1, STATUSINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(2, STATUSASSIGNBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(3, STATUSDICEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(4, ATTRINITBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(5, PORTRAITBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(6, PORTRAITCLASSBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(7, CHARACTERSTATEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(8, CHARACTERSTATECHANGEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(9, CONDITIONBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(10, EXPRESSBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(11, CONSTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(12, STATUSBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(13, ITEMDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(14, ITEMCLASSBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(15, ITEMMIXLINKBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(16, MANAGEMBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(17, ITEMRARITYGRADEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(18, ITEMGRADEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(19, ITEMENCHANTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(20, ITEMSTATICBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(21, ITEMRECOVERBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(22, ITEMBUFFBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(23, ITEMOPTINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(24, ITEMSTATICOPTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(25, DEALINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(26, RECIPEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(27, MIXTUREBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(28, ACTDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(29, ACTUNITBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(30, ACTTRANSMITBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(31, BUFFDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(32, BUFFUNITBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(33, ACTTRANSMIT_ADDBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(34, SKILLDESCBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(35, SKILLTRAINPOINTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(36, SKILLTRAINBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(37, CHARACTERCOSTUMEGROUPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(38, CHARACTERCOSTUMEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(39, CHARACTERCOSTUMEPALETTEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(40, IMAGEFILEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(41, ANIMATIONAREABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(42, ANIMATIONTYPEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(43, ANIMATIONDEFINEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(44, MONSTERCOSTUMEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(45, MONSKILLTYPEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(46, MONSKILLBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(47, MONDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(48, MONAIINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(49, QUESTDROPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(50, NPCFUNCBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(51, NPCINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(52, NPCFUNCLINKBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(53, NPCDESCBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(54, NPCABILITYBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(55, NPCCOSTUMEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(56, MAPFEATUREINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(57, MAPCOLORBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(58, MAPINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(59, EVTINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(60, EVTCONDBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(61, EVTCMDBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(62, EFFECTINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(63, CHOICEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(64, QUESTGROUPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(65, QUESTINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(66, QUESTLINKBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(67, QUESTCOMPLETEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(68, QUESTOBJECTCHANGEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(69, QUESTPREPAREBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(70, QUESTREWARDBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(71, QUESTGENBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(72, SYMBOLBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(73, TEXTDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(74, TIPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(75, MONSTERDROPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(76, OPENITEMBOXBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(77, DROPINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(78, DROPDETAILINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(79, DROPEVTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(80, SOUNDINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(81, HELPTEXTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(82, MAXLEVELBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(83, INSTALLBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(84, CASHITEMGROUPBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(85, CASHITEMBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(86, ITEMPACKBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(87, PORTALINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(88, ITEMDESCBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(89, COLORRATEBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(90, COLORRATEDATABASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(91, MERCENARYINFOBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(92, MERCENARYSKILLBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(93, MERCENARYGROUPSKILLBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(94, CHEATCHARBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(95, CHEATCHARITEMBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(96, SOUNDEFFECTBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(97, SOUNDBGMBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(98, CHARGEDITEMBASE))
        return 0;
    if (!EXCELDATA_CREATE_TABLE(99, CHARGEDITEMPRODUCTBASE))
        return 0;
    BOSSRESCALE_Apply(); /* PORT: in the memory just loaded */
    return 1;
}

/* 0x001afc74 size 284 */
int EXCELDATA_LoadFullFile(const char *szName, uint8_t **ppData)
{
    uint8_t *pDecoded = NULL;
    int nDecoded;
    int hFile;
    int nSize;
    uint8_t nKind;
    uint8_t *pRaw;

    hFile = FILE_Open(szName, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return -1;
    nSize = FILE_GetSizeFromHandle(hFile) - 1;
    nKind = FILE_ReadUint8(hFile);
    pRaw = (uint8_t *)MEM_Malloc((size_t)nSize);
    if (pRaw == NULL) {
        FILE_Close(hFile);
        return -1;
    }
    FILE_Read(hFile, pRaw, nSize);
    FILE_Close(hFile);
    if (nKind != EXCELDATA_WRAP_LZMA) {
        *ppData = pRaw;
        return nSize;
    }
    if (LZMA_Decode(pRaw, nSize, &pDecoded, &nDecoded)) {
        MEM_Free(pRaw);
        *ppData = pDecoded;
        return nDecoded;
    }
    MEM_Free(pRaw);
    if (pDecoded != NULL)
        MEM_Free(pDecoded);
    return -1;
}

/* 0x001afd90 size 244 */
int EXCELDATA_LoadFullResource(const char *szName, uint8_t **ppData)
{
    uint8_t *pData = NULL;
    int nDataSize;
    int nSize;
    intptr_t hRes;
    uint8_t *pRes;

    hRes = RES_LoadToHeap(szName, &nSize);
    if (RES_IsError(hRes))
        return -1; /* PORT: the original dereferenced the error code */
    pRes = (uint8_t *)hRes;
    if (pRes[0] == EXCELDATA_WRAP_LZMA) {
        if (LZMA_Decode(pRes + 1, nSize - 1, &pData, &nDataSize)) {
            CS_knlFree(pRes);
            *ppData = pData;
            return nDataSize;
        }
    } else {
        nDataSize = nSize - 1;
        pData = (uint8_t *)MEM_Malloc((size_t)nDataSize);
        if (pData != NULL) {
            memcpy(pData, pRes + 1, (size_t)nDataSize);
            CS_knlFree(pRes);
            *ppData = pData;
            return nDataSize;
        }
    }
    CS_knlFree(pRes);
    if (pData != NULL)
        MEM_Free(pData);
    return -1;
}

/* Reads a table header and hands back the records. */
static void EXCELDATA_ReadTableHeader(const uint8_t *pTable, uint8_t **ppData,
                                      uint16_t *pnRecordCount, uint8_t *pnRecordSize)
{
    *pnRecordCount = (uint16_t)MEM_ReadUint32_S(&pTable);
    *pnRecordSize = (uint8_t)MEM_ReadUint16_S(&pTable);
    *ppData = (uint8_t *)pTable;
}

/* 0x001afe84 size 140 */
int EXCELDATA_LoadFileDataTable(const char *szName, uint8_t **ppData, uint16_t *pnRecordCount,
                                uint8_t *pnRecordSize)
{
    uint8_t *pTable;

    if (EXCELDATA_LoadFullFile(szName, &pTable) < 0)
        return 0;
    EXCELDATA_ReadTableHeader(pTable, ppData, pnRecordCount, pnRecordSize);
    return 1;
}

/* 0x001aff10 size 140 */
int EXCELDATA_LoadResourceDataTable(const char *szName, uint8_t **ppData,
                                    uint16_t *pnRecordCount, uint8_t *pnRecordSize)
{
    uint8_t *pTable;

    if (EXCELDATA_LoadFullResource(szName, &pTable) < 0)
        return 0;
    EXCELDATA_ReadTableHeader(pTable, ppData, pnRecordCount, pnRecordSize);
    return 1;
}

/* 0x001aff9c size 180 */
int EXCELDATA_LoadDataTable(const char *szName, uint8_t **ppData, uint16_t *pnRecordCount,
                            uint8_t *pnRecordSize)
{
    uint8_t *pTable;
    int nSize;

    if (FILE_IsExist(szName))
        nSize = EXCELDATA_LoadFullFile(szName, &pTable);
    else
        nSize = EXCELDATA_LoadFullResource(szName, &pTable);
    if (nSize < 0)
        return 0;
    EXCELDATA_ReadTableHeader(pTable, ppData, pnRecordCount, pnRecordSize);
    return 1;
}

/* 0x001b0050 size 60 */
void EXCELDATA_FreeDataTable(uint8_t **ppData, uint16_t *pnRecordCount, uint8_t *pnRecordSize)
{
    *pnRecordCount = 0;
    *pnRecordSize = 0;
    if (ppData != NULL) {
        MEM_Free(*ppData - EXCELDATA_TABLE_HEADER_SIZE);
        *ppData = NULL;
    }
}

/* 0x001b008c size 164 */
int EXCELDATA_LoadMemoryText(const char *szName, uint8_t **ppText, uint16_t *pnCount)
{
    uint8_t *pText = NULL;
    const uint8_t *p;
    int nSize;

    if (FILE_IsExist(szName))
        nSize = EXCELDATA_LoadFullFile(szName, &pText);
    else
        nSize = EXCELDATA_LoadFullResource(szName, &pText);
    if (nSize < 0)
        return 0;
    *ppText = pText;
    p = pText;
    *pnCount = (uint16_t)MEM_ReadUint32_S(&p);
    return 1;
}

/* 0x001b0130 size 52 */
void EXCELDATA_FreeMemoryText(uint8_t **ppText, uint16_t *pnCount)
{
    *pnCount = 0;
    if (ppText != NULL) {
        MEM_Free(*ppText);
        *ppText = NULL;
    }
}

/* 0x001b0164 size 48 */
const char *EXCELDATA_GetMemoryText(const uint8_t *pText, int nIndex)
{
    return (const char *)pText + MEM_ReadUint24(pText + nIndex * 3 + 4);
}

/* Opens a text file and positions it at string nIndex; returns the handle. */
static int EXCELDATA_OpenFileText(const char *szName, int nIndex, unsigned *pnLength)
{
    int hFile;
    uint32_t nOffset;

    hFile = FILE_Open(szName, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile < 0)
        return -1;
    FILE_Seek(hFile, nIndex * EXCELDATA_TEXT_INDEX_SIZE + 4, SEEK_SET);
    nOffset = FILE_ReadUint24(hFile);
    *pnLength = FILE_ReadUint16(hFile);
    FILE_Seek(hFile, (int)nOffset, SEEK_SET);
    return hFile;
}

/* 0x001b0194 size 132 */
int EXCELDATA_AccessFileText(const char *szName, int nIndex, unsigned *pnLength)
{
    return EXCELDATA_OpenFileText(szName, nIndex, pnLength);
}

/* 0x001b0218 size 212 */
int EXCELDATA_AllocateFileText(const char *szName, int nIndex, char **ppText, unsigned *pnLength)
{
    unsigned nLength;
    char *pText;
    int hFile;

    *ppText = NULL;
    hFile = EXCELDATA_OpenFileText(szName, nIndex, &nLength);
    if (hFile < 0)
        return 0;
    pText = (char *)MEM_Malloc(nLength + 1);
    if (pText == NULL) {
        FILE_Close(hFile);
        return 0;
    }
    FILE_Read(hFile, pText, (int)nLength);
    pText[nLength] = '\0';
    if (pnLength != NULL)
        *pnLength = nLength;
    *ppText = pText;
    FILE_Close(hFile);
    return 1;
}

/* 0x001b02ec size 180 */
int EXCELDATA_LoadFileText(const char *szName, int nIndex, char *szBuffer, int nBufferSize)
{
    unsigned nLength;
    int nCopy;
    int hFile;

    hFile = EXCELDATA_OpenFileText(szName, nIndex, &nLength);
    if (hFile < 0)
        return 0;
    nCopy = (int)nLength;
    if (nBufferSize <= nCopy)
        nCopy = nBufferSize - 1;
    FILE_Read(hFile, szBuffer, nCopy);
    szBuffer[nCopy] = '\0';
    FILE_Close(hFile);
    return 1;
}

/* 0x001b03a0 size 104 */
int EXCELDATA_OpenFile(const char *szName, uint32_t *pnRecordCount, unsigned *pnRecordSize)
{
    int hFile;
    uint32_t nCount;
    uint16_t nSize;

    hFile = FILE_Open(szName, FILE_MODE_READ, FILE_TYPE_PRIVATE);
    if (hFile >= 0) {
        nCount = FILE_ReadUint32(hFile);
        nSize = FILE_ReadUint16(hFile);
        if (pnRecordCount != NULL)
            *pnRecordCount = nCount;
        if (pnRecordSize != NULL)
            *pnRecordSize = nSize;
    }
    return hFile;
}

/* 0x001b0408 size 24 */
int EXCELDATA_ReadFileRecordDirect(int hFile, void *pRecord, int nRecordSize)
{
    FILE_Read(hFile, pRecord, nRecordSize);
    return 1;
}

/* 0x001b0420 size 36 */
int EXCELDATA_SeekFileRecord(int hFile, int nIndex, int nRecordSize)
{
    FILE_Seek(hFile, nRecordSize * nIndex + EXCELDATA_TABLE_HEADER_SIZE, SEEK_SET);
    return 1;
}

/* 0x001b0444 size 156 */
int EXCELDATA_LoadGameData(void)
{
    uint8_t *pData = NULL;
    int nSize;

    if (FILE_IsExist("game.dat"))
        nSize = EXCELDATA_LoadFullFile("game.dat", &pData);
    else
        nSize = EXCELDATA_LoadFullResource("game.dat", &pData);
    if (nSize < 0)
        return 0;
    EXCELDATA_pData = pData;
    return 1;
}

/* 0x001b04e0 size 48 */
void EXCELDATA_UnloadGameData(void)
{
    if (EXCELDATA_pData != NULL) {
        MEM_Free(EXCELDATA_pData);
        EXCELDATA_pData = NULL;
    }
}

/* 0x001b0510 size 256 */
int EXCELDATA_CreateGameData(int nTable, uint8_t **ppData, uint16_t *pnRecordCount,
                             uint8_t *pnRecordSize)
{
    const uint8_t *p;
    uint16_t nTables;
    uint32_t nOffset;

    if (nTable < 0 || EXCELDATA_pData == NULL)
        return 0;
    p = EXCELDATA_pData;
    nTables = MEM_ReadUint16_S(&p);
    if ((unsigned)nTable >= nTables)
        return 0;
    MEM_Skip_S(&p, nTable * 3);
    nOffset = MEM_ReadUint24_S(&p);
    MEM_ReadUint24_S(&p); /* the next table's offset, unused */
    p = EXCELDATA_pData;
    /* u16 count + (count + 1) u24 offsets precede the tables */
    MEM_Skip_S(&p, nTables * 3 + (int)nOffset + 5);
    EXCELDATA_ReadTableHeader(p, ppData, pnRecordCount, pnRecordSize);
    return 1;
}
