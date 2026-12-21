/* core_extern.h - prototypes of functions and globals that src/game/core
 * uses but other modules own (the CS_* and j* platform layer, game systems,
 * data tables). This is the only place core code declares foreign symbols.
 *
 * Until the owning module lands, src/game/core/core_fallback.c provides a
 * definition for each of these; CMake drops a fallback as soon as another
 * source file defines the symbol (see INOTIA_HAVE_<name> in CMakeLists.txt). */
#ifndef INOTIA_GAME_CORE_EXTERN_H
#define INOTIA_GAME_CORE_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- CS kernel (src/platform/cs, lane A) --------------------------------
 * Memory "IDs" are the allocation addresses (CS_GETDPTR is the identity). */
intptr_t CS_knlAlloc(size_t nSize);
intptr_t CS_knlCalloc(size_t nSize);
void     CS_knlFree(intptr_t hMem);
void    *CS_GETDPTR(intptr_t hMem);
int64_t  CS_knlGetFreeMemory(void);
int      CS_knlSprintk(char *szDst, const char *szFormat, ...);
int64_t  CS_knlCurrentTime(void);
int64_t  CS_knlGetResourceID(const char *szName, size_t *pnSize);
int64_t  CS_knlGetResource(int64_t nID, void *pBuffer, int64_t nSize);

/* ---- CS file system: names are relative to the app's private dir -------- */
int64_t CS_fsOpen(const char *szName, int64_t nMode, int64_t nType);
int64_t CS_fsRead(int64_t hFile, void *pBuffer, int64_t nSize);
int64_t CS_fsWrite(int64_t hFile, const void *pBuffer, int64_t nSize);
int64_t CS_fsClose(int64_t hFile);
int64_t CS_fsSeek(int64_t hFile, int64_t nOffset, int nWhence);
int64_t CS_fsAvailable(void);
int64_t CS_fsRemove(const char *szName, int64_t nType);
int64_t CS_fsRename(const char *szOld, const char *szNew, int64_t nType);
int64_t CS_fsIsExist(const char *szName, int64_t nType);
int64_t CS_fsMkDir(const char *szName, int64_t nType);
/* Asset lookup: fills pInfo[0] = offset, pInfo[1] = fd (or -1). */
int64_t CS_fsGetFileDescriptor(const char *szName, int *pInfo, int nFlag);

/* ---- CS helpers -------------------------------------------------------- */
int64_t CS_hlpGetCountryCodeEx(int nType, char *szBuffer, int64_t nSize);
int64_t CS_hlpGetLanguageCodeEx(int nType, char *szBuffer, int64_t nSize);

/* ---- j* Java bridge (lane A) ------------------------------------------- */
int jGetInitialCountry(char *szBuffer, int nSize);
int jGetInitialLanguage(char *szBuffer, int nSize);

/* ---- game modules not in core ------------------------------------------- */
int         MATH_GetRandom(int nMin, int nMax);
const char *MEMORYTEXT_GetText_E(int nTextID);

/* ---- game.dat tables (owned by src/game/data, lane D) -------------------
 * Bound by EXCELDATA_Create; index = game.dat table number. */
extern uint8_t *CHARCLASSBASE_pData; extern uint16_t CHARCLASSBASE_nRecordCount; extern uint8_t CHARCLASSBASE_nRecordSize; /* 0 */
extern uint8_t *STATUSINFOBASE_pData; extern uint16_t STATUSINFOBASE_nRecordCount; extern uint8_t STATUSINFOBASE_nRecordSize; /* 1 */
extern uint8_t *STATUSASSIGNBASE_pData; extern uint16_t STATUSASSIGNBASE_nRecordCount; extern uint8_t STATUSASSIGNBASE_nRecordSize; /* 2 */
extern uint8_t *STATUSDICEBASE_pData; extern uint16_t STATUSDICEBASE_nRecordCount; extern uint8_t STATUSDICEBASE_nRecordSize; /* 3 */
extern uint8_t *ATTRINITBASE_pData; extern uint16_t ATTRINITBASE_nRecordCount; extern uint8_t ATTRINITBASE_nRecordSize; /* 4 */
extern uint8_t *PORTRAITBASE_pData; extern uint16_t PORTRAITBASE_nRecordCount; extern uint8_t PORTRAITBASE_nRecordSize; /* 5 */
extern uint8_t *PORTRAITCLASSBASE_pData; extern uint16_t PORTRAITCLASSBASE_nRecordCount; extern uint8_t PORTRAITCLASSBASE_nRecordSize; /* 6 */
extern uint8_t *CHARACTERSTATEBASE_pData; extern uint16_t CHARACTERSTATEBASE_nRecordCount; extern uint8_t CHARACTERSTATEBASE_nRecordSize; /* 7 */
extern uint8_t *CHARACTERSTATECHANGEBASE_pData; extern uint16_t CHARACTERSTATECHANGEBASE_nRecordCount; extern uint8_t CHARACTERSTATECHANGEBASE_nRecordSize; /* 8 */
extern uint8_t *CONDITIONBASE_pData; extern uint16_t CONDITIONBASE_nRecordCount; extern uint8_t CONDITIONBASE_nRecordSize; /* 9 */
extern uint8_t *EXPRESSBASE_pData; extern uint16_t EXPRESSBASE_nRecordCount; extern uint8_t EXPRESSBASE_nRecordSize; /* 10 */
extern uint8_t *CONSTBASE_pData; extern uint16_t CONSTBASE_nRecordCount; extern uint8_t CONSTBASE_nRecordSize; /* 11 */
extern uint8_t *STATUSBASE_pData; extern uint16_t STATUSBASE_nRecordCount; extern uint8_t STATUSBASE_nRecordSize; /* 12 */
extern uint8_t *ITEMDATABASE_pData; extern uint16_t ITEMDATABASE_nRecordCount; extern uint8_t ITEMDATABASE_nRecordSize; /* 13 */
extern uint8_t *ITEMCLASSBASE_pData; extern uint16_t ITEMCLASSBASE_nRecordCount; extern uint8_t ITEMCLASSBASE_nRecordSize; /* 14 */
extern uint8_t *ITEMMIXLINKBASE_pData; extern uint16_t ITEMMIXLINKBASE_nRecordCount; extern uint8_t ITEMMIXLINKBASE_nRecordSize; /* 15 */
extern uint8_t *MANAGEMBASE_pData; extern uint16_t MANAGEMBASE_nRecordCount; extern uint8_t MANAGEMBASE_nRecordSize; /* 16 */
extern uint8_t *ITEMRARITYGRADEBASE_pData; extern uint16_t ITEMRARITYGRADEBASE_nRecordCount; extern uint8_t ITEMRARITYGRADEBASE_nRecordSize; /* 17 */
extern uint8_t *ITEMGRADEBASE_pData; extern uint16_t ITEMGRADEBASE_nRecordCount; extern uint8_t ITEMGRADEBASE_nRecordSize; /* 18 */
extern uint8_t *ITEMENCHANTBASE_pData; extern uint16_t ITEMENCHANTBASE_nRecordCount; extern uint8_t ITEMENCHANTBASE_nRecordSize; /* 19 */
extern uint8_t *ITEMSTATICBASE_pData; extern uint16_t ITEMSTATICBASE_nRecordCount; extern uint8_t ITEMSTATICBASE_nRecordSize; /* 20 */
extern uint8_t *ITEMRECOVERBASE_pData; extern uint16_t ITEMRECOVERBASE_nRecordCount; extern uint8_t ITEMRECOVERBASE_nRecordSize; /* 21 */
extern uint8_t *ITEMBUFFBASE_pData; extern uint16_t ITEMBUFFBASE_nRecordCount; extern uint8_t ITEMBUFFBASE_nRecordSize; /* 22 */
extern uint8_t *ITEMOPTINFOBASE_pData; extern uint16_t ITEMOPTINFOBASE_nRecordCount; extern uint8_t ITEMOPTINFOBASE_nRecordSize; /* 23 */
extern uint8_t *ITEMSTATICOPTBASE_pData; extern uint16_t ITEMSTATICOPTBASE_nRecordCount; extern uint8_t ITEMSTATICOPTBASE_nRecordSize; /* 24 */
extern uint8_t *DEALINFOBASE_pData; extern uint16_t DEALINFOBASE_nRecordCount; extern uint8_t DEALINFOBASE_nRecordSize; /* 25 */
extern uint8_t *RECIPEBASE_pData; extern uint16_t RECIPEBASE_nRecordCount; extern uint8_t RECIPEBASE_nRecordSize; /* 26 */
extern uint8_t *MIXTUREBASE_pData; extern uint16_t MIXTUREBASE_nRecordCount; extern uint8_t MIXTUREBASE_nRecordSize; /* 27 */
extern uint8_t *ACTDATABASE_pData; extern uint16_t ACTDATABASE_nRecordCount; extern uint8_t ACTDATABASE_nRecordSize; /* 28 */
extern uint8_t *ACTUNITBASE_pData; extern uint16_t ACTUNITBASE_nRecordCount; extern uint8_t ACTUNITBASE_nRecordSize; /* 29 */
extern uint8_t *ACTTRANSMITBASE_pData; extern uint16_t ACTTRANSMITBASE_nRecordCount; extern uint8_t ACTTRANSMITBASE_nRecordSize; /* 30 */
extern uint8_t *BUFFDATABASE_pData; extern uint16_t BUFFDATABASE_nRecordCount; extern uint8_t BUFFDATABASE_nRecordSize; /* 31 */
extern uint8_t *BUFFUNITBASE_pData; extern uint16_t BUFFUNITBASE_nRecordCount; extern uint8_t BUFFUNITBASE_nRecordSize; /* 32 */
extern uint8_t *ACTTRANSMIT_ADDBASE_pData; extern uint16_t ACTTRANSMIT_ADDBASE_nRecordCount; extern uint8_t ACTTRANSMIT_ADDBASE_nRecordSize; /* 33 */
extern uint8_t *SKILLDESCBASE_pData; extern uint16_t SKILLDESCBASE_nRecordCount; extern uint8_t SKILLDESCBASE_nRecordSize; /* 34 */
extern uint8_t *SKILLTRAINPOINTBASE_pData; extern uint16_t SKILLTRAINPOINTBASE_nRecordCount; extern uint8_t SKILLTRAINPOINTBASE_nRecordSize; /* 35 */
extern uint8_t *SKILLTRAINBASE_pData; extern uint16_t SKILLTRAINBASE_nRecordCount; extern uint8_t SKILLTRAINBASE_nRecordSize; /* 36 */
extern uint8_t *CHARACTERCOSTUMEGROUPBASE_pData; extern uint16_t CHARACTERCOSTUMEGROUPBASE_nRecordCount; extern uint8_t CHARACTERCOSTUMEGROUPBASE_nRecordSize; /* 37 */
extern uint8_t *CHARACTERCOSTUMEBASE_pData; extern uint16_t CHARACTERCOSTUMEBASE_nRecordCount; extern uint8_t CHARACTERCOSTUMEBASE_nRecordSize; /* 38 */
extern uint8_t *CHARACTERCOSTUMEPALETTEBASE_pData; extern uint16_t CHARACTERCOSTUMEPALETTEBASE_nRecordCount; extern uint8_t CHARACTERCOSTUMEPALETTEBASE_nRecordSize; /* 39 */
extern uint8_t *IMAGEFILEBASE_pData; extern uint16_t IMAGEFILEBASE_nRecordCount; extern uint8_t IMAGEFILEBASE_nRecordSize; /* 40 */
extern uint8_t *ANIMATIONAREABASE_pData; extern uint16_t ANIMATIONAREABASE_nRecordCount; extern uint8_t ANIMATIONAREABASE_nRecordSize; /* 41 */
extern uint8_t *ANIMATIONTYPEBASE_pData; extern uint16_t ANIMATIONTYPEBASE_nRecordCount; extern uint8_t ANIMATIONTYPEBASE_nRecordSize; /* 42 */
extern uint8_t *ANIMATIONDEFINEBASE_pData; extern uint16_t ANIMATIONDEFINEBASE_nRecordCount; extern uint8_t ANIMATIONDEFINEBASE_nRecordSize; /* 43 */
extern uint8_t *MONSTERCOSTUMEBASE_pData; extern uint16_t MONSTERCOSTUMEBASE_nRecordCount; extern uint8_t MONSTERCOSTUMEBASE_nRecordSize; /* 44 */
extern uint8_t *MONSKILLTYPEBASE_pData; extern uint16_t MONSKILLTYPEBASE_nRecordCount; extern uint8_t MONSKILLTYPEBASE_nRecordSize; /* 45 */
extern uint8_t *MONSKILLBASE_pData; extern uint16_t MONSKILLBASE_nRecordCount; extern uint8_t MONSKILLBASE_nRecordSize; /* 46 */
extern uint8_t *MONDATABASE_pData; extern uint16_t MONDATABASE_nRecordCount; extern uint8_t MONDATABASE_nRecordSize; /* 47 */
extern uint8_t *MONAIINFOBASE_pData; extern uint16_t MONAIINFOBASE_nRecordCount; extern uint8_t MONAIINFOBASE_nRecordSize; /* 48 */
extern uint8_t *QUESTDROPBASE_pData; extern uint16_t QUESTDROPBASE_nRecordCount; extern uint8_t QUESTDROPBASE_nRecordSize; /* 49 */
extern uint8_t *NPCFUNCBASE_pData; extern uint16_t NPCFUNCBASE_nRecordCount; extern uint8_t NPCFUNCBASE_nRecordSize; /* 50 */
extern uint8_t *NPCINFOBASE_pData; extern uint16_t NPCINFOBASE_nRecordCount; extern uint8_t NPCINFOBASE_nRecordSize; /* 51 */
extern uint8_t *NPCFUNCLINKBASE_pData; extern uint16_t NPCFUNCLINKBASE_nRecordCount; extern uint8_t NPCFUNCLINKBASE_nRecordSize; /* 52 */
extern uint8_t *NPCDESCBASE_pData; extern uint16_t NPCDESCBASE_nRecordCount; extern uint8_t NPCDESCBASE_nRecordSize; /* 53 */
extern uint8_t *NPCABILITYBASE_pData; extern uint16_t NPCABILITYBASE_nRecordCount; extern uint8_t NPCABILITYBASE_nRecordSize; /* 54 */
extern uint8_t *NPCCOSTUMEBASE_pData; extern uint16_t NPCCOSTUMEBASE_nRecordCount; extern uint8_t NPCCOSTUMEBASE_nRecordSize; /* 55 */
extern uint8_t *MAPFEATUREINFOBASE_pData; extern uint16_t MAPFEATUREINFOBASE_nRecordCount; extern uint8_t MAPFEATUREINFOBASE_nRecordSize; /* 56 */
extern uint8_t *MAPCOLORBASE_pData; extern uint16_t MAPCOLORBASE_nRecordCount; extern uint8_t MAPCOLORBASE_nRecordSize; /* 57 */
extern uint8_t *MAPINFOBASE_pData; extern uint16_t MAPINFOBASE_nRecordCount; extern uint8_t MAPINFOBASE_nRecordSize; /* 58 */
extern uint8_t *EVTINFOBASE_pData; extern uint16_t EVTINFOBASE_nRecordCount; extern uint8_t EVTINFOBASE_nRecordSize; /* 59 */
extern uint8_t *EVTCONDBASE_pData; extern uint16_t EVTCONDBASE_nRecordCount; extern uint8_t EVTCONDBASE_nRecordSize; /* 60 */
extern uint8_t *EVTCMDBASE_pData; extern uint16_t EVTCMDBASE_nRecordCount; extern uint8_t EVTCMDBASE_nRecordSize; /* 61 */
extern uint8_t *EFFECTINFOBASE_pData; extern uint16_t EFFECTINFOBASE_nRecordCount; extern uint8_t EFFECTINFOBASE_nRecordSize; /* 62 */
extern uint8_t *CHOICEBASE_pData; extern uint16_t CHOICEBASE_nRecordCount; extern uint8_t CHOICEBASE_nRecordSize; /* 63 */
extern uint8_t *QUESTGROUPBASE_pData; extern uint16_t QUESTGROUPBASE_nRecordCount; extern uint8_t QUESTGROUPBASE_nRecordSize; /* 64 */
extern uint8_t *QUESTINFOBASE_pData; extern uint16_t QUESTINFOBASE_nRecordCount; extern uint8_t QUESTINFOBASE_nRecordSize; /* 65 */
extern uint8_t *QUESTLINKBASE_pData; extern uint16_t QUESTLINKBASE_nRecordCount; extern uint8_t QUESTLINKBASE_nRecordSize; /* 66 */
extern uint8_t *QUESTCOMPLETEBASE_pData; extern uint16_t QUESTCOMPLETEBASE_nRecordCount; extern uint8_t QUESTCOMPLETEBASE_nRecordSize; /* 67 */
extern uint8_t *QUESTOBJECTCHANGEBASE_pData; extern uint16_t QUESTOBJECTCHANGEBASE_nRecordCount; extern uint8_t QUESTOBJECTCHANGEBASE_nRecordSize; /* 68 */
extern uint8_t *QUESTPREPAREBASE_pData; extern uint16_t QUESTPREPAREBASE_nRecordCount; extern uint8_t QUESTPREPAREBASE_nRecordSize; /* 69 */
extern uint8_t *QUESTREWARDBASE_pData; extern uint16_t QUESTREWARDBASE_nRecordCount; extern uint8_t QUESTREWARDBASE_nRecordSize; /* 70 */
extern uint8_t *QUESTGENBASE_pData; extern uint16_t QUESTGENBASE_nRecordCount; extern uint8_t QUESTGENBASE_nRecordSize; /* 71 */
extern uint8_t *SYMBOLBASE_pData; extern uint16_t SYMBOLBASE_nRecordCount; extern uint8_t SYMBOLBASE_nRecordSize; /* 72 */
extern uint8_t *TEXTDATABASE_pData; extern uint16_t TEXTDATABASE_nRecordCount; extern uint8_t TEXTDATABASE_nRecordSize; /* 73 */
extern uint8_t *TIPBASE_pData; extern uint16_t TIPBASE_nRecordCount; extern uint8_t TIPBASE_nRecordSize; /* 74 */
extern uint8_t *MONSTERDROPBASE_pData; extern uint16_t MONSTERDROPBASE_nRecordCount; extern uint8_t MONSTERDROPBASE_nRecordSize; /* 75 */
extern uint8_t *OPENITEMBOXBASE_pData; extern uint16_t OPENITEMBOXBASE_nRecordCount; extern uint8_t OPENITEMBOXBASE_nRecordSize; /* 76 */
extern uint8_t *DROPINFOBASE_pData; extern uint16_t DROPINFOBASE_nRecordCount; extern uint8_t DROPINFOBASE_nRecordSize; /* 77 */
extern uint8_t *DROPDETAILINFOBASE_pData; extern uint16_t DROPDETAILINFOBASE_nRecordCount; extern uint8_t DROPDETAILINFOBASE_nRecordSize; /* 78 */
extern uint8_t *DROPEVTBASE_pData; extern uint16_t DROPEVTBASE_nRecordCount; extern uint8_t DROPEVTBASE_nRecordSize; /* 79 */
extern uint8_t *SOUNDINFOBASE_pData; extern uint16_t SOUNDINFOBASE_nRecordCount; extern uint8_t SOUNDINFOBASE_nRecordSize; /* 80 */
extern uint8_t *HELPTEXTBASE_pData; extern uint16_t HELPTEXTBASE_nRecordCount; extern uint8_t HELPTEXTBASE_nRecordSize; /* 81 */
extern uint8_t *MAXLEVELBASE_pData; extern uint16_t MAXLEVELBASE_nRecordCount; extern uint8_t MAXLEVELBASE_nRecordSize; /* 82 */
extern uint8_t *INSTALLBASE_pData; extern uint16_t INSTALLBASE_nRecordCount; extern uint8_t INSTALLBASE_nRecordSize; /* 83 */
extern uint8_t *CASHITEMGROUPBASE_pData; extern uint16_t CASHITEMGROUPBASE_nRecordCount; extern uint8_t CASHITEMGROUPBASE_nRecordSize; /* 84 */
extern uint8_t *CASHITEMBASE_pData; extern uint16_t CASHITEMBASE_nRecordCount; extern uint8_t CASHITEMBASE_nRecordSize; /* 85 */
extern uint8_t *ITEMPACKBASE_pData; extern uint16_t ITEMPACKBASE_nRecordCount; extern uint8_t ITEMPACKBASE_nRecordSize; /* 86 */
extern uint8_t *PORTALINFOBASE_pData; extern uint16_t PORTALINFOBASE_nRecordCount; extern uint8_t PORTALINFOBASE_nRecordSize; /* 87 */
extern uint8_t *ITEMDESCBASE_pData; extern uint16_t ITEMDESCBASE_nRecordCount; extern uint8_t ITEMDESCBASE_nRecordSize; /* 88 */
extern uint8_t *COLORRATEBASE_pData; extern uint16_t COLORRATEBASE_nRecordCount; extern uint8_t COLORRATEBASE_nRecordSize; /* 89 */
extern uint8_t *COLORRATEDATABASE_pData; extern uint16_t COLORRATEDATABASE_nRecordCount; extern uint8_t COLORRATEDATABASE_nRecordSize; /* 90 */
extern uint8_t *MERCENARYINFOBASE_pData; extern uint16_t MERCENARYINFOBASE_nRecordCount; extern uint8_t MERCENARYINFOBASE_nRecordSize; /* 91 */
extern uint8_t *MERCENARYSKILLBASE_pData; extern uint16_t MERCENARYSKILLBASE_nRecordCount; extern uint8_t MERCENARYSKILLBASE_nRecordSize; /* 92 */
extern uint8_t *MERCENARYGROUPSKILLBASE_pData; extern uint16_t MERCENARYGROUPSKILLBASE_nRecordCount; extern uint8_t MERCENARYGROUPSKILLBASE_nRecordSize; /* 93 */
extern uint8_t *CHEATCHARBASE_pData; extern uint16_t CHEATCHARBASE_nRecordCount; extern uint8_t CHEATCHARBASE_nRecordSize; /* 94 */
extern uint8_t *CHEATCHARITEMBASE_pData; extern uint16_t CHEATCHARITEMBASE_nRecordCount; extern uint8_t CHEATCHARITEMBASE_nRecordSize; /* 95 */
extern uint8_t *SOUNDEFFECTBASE_pData; extern uint16_t SOUNDEFFECTBASE_nRecordCount; extern uint8_t SOUNDEFFECTBASE_nRecordSize; /* 96 */
extern uint8_t *SOUNDBGMBASE_pData; extern uint16_t SOUNDBGMBASE_nRecordCount; extern uint8_t SOUNDBGMBASE_nRecordSize; /* 97 */
extern uint8_t *CHARGEDITEMBASE_pData; extern uint16_t CHARGEDITEMBASE_nRecordCount; extern uint8_t CHARGEDITEMBASE_nRecordSize; /* 98 */
extern uint8_t *CHARGEDITEMPRODUCTBASE_pData; extern uint16_t CHARGEDITEMPRODUCTBASE_nRecordCount; extern uint8_t CHARGEDITEMPRODUCTBASE_nRecordSize; /* 99 */

#ifdef __cplusplus
}
#endif
#endif
