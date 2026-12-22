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

/* game.dat table globals (*BASE_pData/_nRecordCount/_nRecordSize), owned by
 * src/game/data (lane D). */
#include "game/data/tables.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- CS kernel (src/platform/cs, lane A) --------------------------------
 * Prototypes copied verbatim from lane A's src/platform/cs/cs.h so both can
 * be included together. CS_knlAlloc returns the block itself; the original's
 * "id + CS_GETDPTR(id)" pair collapses to the pointer. */
void    *CS_knlAlloc(size_t n);
void    *CS_knlCalloc(size_t n);
void     CS_knlFree(void *p);
intptr_t CS_knlGetFreeMemory(void);
intptr_t CS_knlSprintk(char *out, const char *fmt, ...);
int64_t  CS_knlCurrentTime(void);
intptr_t CS_knlGetCurProgramID(void);
/* Read-only APK asset by name: id (or a negative CS_E_* code) and size. */
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out);
/* Copies the whole asset into buf; 0 on success. */
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size);
void     CS_knlFreeResource(intptr_t id);

/* ---- CS file system: names are relative to the app's private dir -------- */
intptr_t CS_fsOpen(const char *name, intptr_t mode, intptr_t access);
intptr_t CS_fsSeek(intptr_t fd, intptr_t offset, int whence);
intptr_t CS_fsRead(intptr_t fd, void *buf, size_t n);
intptr_t CS_fsWrite(intptr_t fd, const void *buf, size_t n);
intptr_t CS_fsClose(intptr_t fd);
intptr_t CS_fsRemove(const char *name, intptr_t access);
intptr_t CS_fsIsExist(const char *name, intptr_t access);
intptr_t CS_fsRename(const char *from, const char *to, intptr_t access);
intptr_t CS_fsMkDir(const char *name, intptr_t access);
intptr_t CS_fsAvailable(void);
/* APK asset lookup for File::Open: [0] = offset, [1] = length in the fd. */
intptr_t CS_fsGetFileDescriptor(const char *name, int32_t out_offset_length[2], int close_after);
/* PC helper: absolute host path for a CS_fs name. */
int      CS_fsResolvePath(const char *name, char *out, size_t out_size);

/* ---- CS helpers -------------------------------------------------------- */
intptr_t CS_hlpGetCountryCodeEx(unsigned kind, char *out, intptr_t out_size);
intptr_t CS_hlpGetLanguageCodeEx(int kind, char *out, intptr_t out_size);
intptr_t CS_hlpGetAppProperty(const char *key, char *out, intptr_t out_size, const char *def);
intptr_t CS_hlpSetAppProperty(const char *key, const char *value);

/* ---- j* Java bridge (lane A) ------------------------------------------- */
int  jGetInitialLanguage(char *out, int out_size);
int  jGetInitialCountry(char *out, int out_size);

/* ---- GRP (renderer, lane B) --------------------------------------------- */
extern int GRP_nBPP; /* bytes per pixel of the screen format (2 = RGB565) */
/* Converts nCount RGB565 little-endian colours at pSrc to screen pixels. */
extern void (*GRP_procConvertPalette)(void *pDst, const void *pSrc, int nCount);
extern unsigned int (*GRP_procGetPixelFromRGB)(int r, int g, int b);
/* For a palette of nColors: pixel mask and the shift of the first pixel in a
 * byte (8 - bits per pixel). */
void GRP_GetMaskAndShift(unsigned nColors, int *pnMask, int *pnShift);

/* ---- COLOR (fixed colour table, COLOR_Initialize) ----------------------- */
extern int COLOR_nValue[31];
#define COLOR_KEY 13 /* COLOR_nValue index of the sprite colour key RGB(0x20,0x90,0x20) */

/* ---- SNASYS drawing half (renderer) ------------------------------------- */
void SNASYS_DrawAnimationAsPaletteID(int nPack, int nAnimation, int nFrame, int x, int y,
                                     int nFlags, int nPaletteID);

intptr_t CS_knlPrintk(const char *fmt, ...);
int64_t  CS_knlCurrentTime2(void);
/* MD5 of n bytes into a 16-byte digest (jGenerateHash on Android). */
void     CC_MD5(const void *pData, uint32_t nSize, uint8_t aDigest[16]);
intptr_t CS_knlGetSystemProperty(const char *name, char *out, size_t out_size);

/* ---- GRP drawing (renderer, lane B) ------------------------------------- */
extern int     GRP_nDisplayW;
extern int     GRP_nDisplayH;
extern uint64_t GRP_nColor; /* current colour (pixel value) */
void GRP_FillRect(int x, int y, int w, int h);
void GRP_DrawString(const char *szText, int x, int y, int nAnchor);
void GRP_Flush(void);
int  FONT_GetStringWidth(const char *szText);
int  FONT_GetSubStringWidth(const char *szText, intptr_t nBegin, intptr_t nEnd);

/* ---- game modules not in core ------------------------------------------- */
int         MATH_GetRandom(int nMin, int nMax);
int         MATH_GetDistance(int x1, int y1, int x2, int y2);
int         MATH_Abs(int n);
const char *MEMORYTEXT_GetText_E(int nTextID);

/* ---- systems SAVE uses ----------------------------------------------------- */
extern uint8_t GAMEINFO_nActiveSlot;
extern int64_t GAMEINFO_nConnectCount;
extern int64_t GAMEINFO_nCreateTime;
int   HubSave_BackupFile(const char *szName);
int   HubSave_MigrateLegacySlot(int nSlot);
int   MAP_IsNoSave(int nMapID);
void  UIPopupMsg_CreateOKFromTextData(int nText, int nParam, void *pCallback, int nFlags);
extern int UIPopupMsg_i32EventWaitFrame;
void  KEY_ResetActive(void);
void  KEY_SetActive(void);
void  Tutorialchecksave(void);

/* ---- systems MAP_Load drives (gameplay modules) --------------------------
 * CHAR: only the position fields map loading writes are known here. */
typedef struct CHAR_POSITION {
    uint8_t unk_0[2];
    int16_t nX; /* +2 pixels */
    int16_t nY; /* +4 pixels */
} CHAR_POSITION;
extern CHAR_POSITION *PLAYER_pActivePlayer;
void *CHARSYSTEM_Produce(int nType, int nID);
void  CHARSYSTEM_RemoveMap(void);
void  CHAR_SetDirection(void *pChar, int nDirection);
void  CHARLOCSYSTEM_Load(void);
void  ITEMLOCSYSTEM_Load(int nMapID);
int   MAPFEATURESYSTEM_Create(int nCount);
int   MAPFEATURESYSTEM_AddLayer(int nLayer, int nCount);
int   MAPFEATURESYSTEM_Add(int nLayer, int x, int y, int nID, int nFlag);
void  MAPFEATURESYSTEM_Load(void);
void  MAPPALETTE_InitializeTilePalette(void);
int   MAPPALETTE_LoadTilePalette(int nMapID);
void  MAPPALETTE_DestroyTilePalette(void);
int   MAPPALETTE_GetTileGroupID(int nTile);
const struct SNAPAL *MAPPALETTE_GetTilePalette(int nGroup);
int   MAPTRASHSYSTEM_Find(int nMapID, int nKind, int nID);
void  MAPTRASHSYSTEM_Apply(void);
int   GENSYSTEM_Add(int nType, int nMonster, int x, int y, int nInterval);
void  WEATHERSYSTEM_Initialize(void);
int   WEATHERSYSTEM_Add(int nID, int x, int y);
void  SOUNDSYSTEM_StopAll(void);
void  SOUNDSYSTEM_SetBGM(int nBGM, int nFade);
void  NOTIFIER_RemoveAll(int nKind);
void  QUESTSYSTEM_LoadGenInfo(void);
void  EVTSYSTEM_CheckOnMapLoad(void);
void  ACTTRANSSYSTEM_Initialize(void);
void  MAPITEMPICKUPMSG_Create(void);
void  MAPITEMPICKUPMSG_ResetCount(void);
void  MAPITEMSYSTEM_CreateDrop(void);
void  UIPlay_MakeMinimap(void);
/* the gameplay half of the MAP module */
void  MAP_SetFocus(int x, int y);
int   MAP_AddNPCItemLocation(int nMapID, int nID, int x, int y);
void  MAP_ProduceNPCItem(void);
void  MAP_LoadDeadMercenary(void);
/* MAPSYSTEM: links of the current map */
struct MAPLINK;
extern struct MAPLINK *MAPSYSTEM_pLink;
extern uint8_t MAPSYSTEM_nLinkCount;
extern uint8_t MAPSYSTEM_nQuestLinkCount;
void  MAPSYSTEM_AddQuestLinkAsQuest(int nQuestID);
/* QUESTSYSTEM: quests in progress (12-byte records) and a state per quest id */
typedef struct QUESTSYSTEM_ENTRY {
    uint16_t nQuestID;
    uint8_t  unk_2[10];
} QUESTSYSTEM_ENTRY;
extern QUESTSYSTEM_ENTRY *QUESTSYSTEM_pPool;
extern uint8_t  QUESTSYSTEM_nCount;
extern uint8_t *QUESTSYSTEM_pState;

#ifdef __cplusplus
}
#endif
#endif
