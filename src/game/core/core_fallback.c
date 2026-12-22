/* core_fallback.c - stand-in definitions for the foreign symbols declared in
 * core_extern.h, so src/game/core builds and runs before their owners land.
 *
 * NOT decompiled code: host glue on top of src/platform (vfs, core_os).
 * Each definition sits inside "#ifndef INOTIA_HAVE_<name>". The build
 * (cmake/inotia_core.cmake) defines INOTIA_HAVE_<name> as soon as another
 * source file under src/ defines <name>, so the real implementation always
 * wins and this file shrinks to nothing as the other lanes land. */
#include "game/core/core_extern.h"
#include "game/core/exceldata.h"
#include "game/core/map.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/core_os.h"
#include "platform/vfs.h"

#define FALLBACK_PATH_MAX 1024

/* ---- kernel memory ------------------------------------------------------ */
#ifndef INOTIA_HAVE_CS_knlAlloc
void *CS_knlAlloc(size_t n) { return calloc(1, n ? n : 1); }
#endif
#ifndef INOTIA_HAVE_CS_knlCalloc
void *CS_knlCalloc(size_t n) { return calloc(1, n ? n : 1); }
#endif
#ifndef INOTIA_HAVE_CS_knlFree
void CS_knlFree(void *p) { free(p); }
#endif
#ifndef INOTIA_HAVE_CS_knlGetFreeMemory
intptr_t CS_knlGetFreeMemory(void) { return (intptr_t)256 << 20; }
#endif
#ifndef INOTIA_HAVE_CS_knlSprintk
intptr_t CS_knlSprintk(char *out, const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsprintf(out, fmt, ap);
    va_end(ap);
    return n;
}
#endif
#ifndef INOTIA_HAVE_CS_knlCurrentTime
int64_t CS_knlCurrentTime(void)
{
    int64_t sec, usec;
    core_os_gettimeofday(&sec, &usec);
    return sec * 1000 + usec / 1000;
}
#endif
#ifndef INOTIA_HAVE_CS_knlGetCurProgramID
intptr_t CS_knlGetCurProgramID(void) { return 1; }
#endif

/* ---- read-only resources (APK assets -> vfs data dir) -------------------
 * An id is 1 + an index into a small table of looked-up names. */
#if !defined(INOTIA_HAVE_CS_knlGetResourceID) || !defined(INOTIA_HAVE_CS_knlGetResource)
#define FALLBACK_RES_MAX 1024
static char *s_aResName[FALLBACK_RES_MAX];
static int s_nResName;
#endif

#ifndef INOTIA_HAVE_CS_knlGetResourceID
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out)
{
    VfsFile *f;
    int64_t nSize;
    int i;

    if (name == NULL || (f = vfs_open(name)) == NULL)
        return -1;
    nSize = vfs_size(f);
    vfs_close(f);
    if (nSize < 0)
        return -1;
    if (size_out != NULL)
        *size_out = (uintptr_t)nSize;
    for (i = 0; i < s_nResName; i++)
        if (strcmp(s_aResName[i], name) == 0)
            return i + 1;
    if (s_nResName == FALLBACK_RES_MAX)
        return -1;
    s_aResName[s_nResName] = (char *)malloc(strlen(name) + 1);
    if (s_aResName[s_nResName] == NULL)
        return -1;
    strcpy(s_aResName[s_nResName], name);
    return ++s_nResName;
}
#endif

#ifndef INOTIA_HAVE_CS_knlGetResource
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size)
{
    VfsFile *f;
    size_t nRead;

    if (id < 1 || id > s_nResName || buf == NULL)
        return -1;
    f = vfs_open(s_aResName[id - 1]);
    if (f == NULL)
        return -1;
    nRead = vfs_read(f, buf, (size_t)buf_size);
    vfs_close(f);
    return nRead == (size_t)buf_size ? 0 : -1;
}
#endif

#ifndef INOTIA_HAVE_CS_knlFreeResource
void CS_knlFreeResource(intptr_t id) { (void)id; }
#endif

/* ---- private-dir file system (vfs save dir) ----------------------------- */
#ifndef INOTIA_HAVE_CS_fsResolvePath
int CS_fsResolvePath(const char *name, char *out, size_t out_size)
{
    return vfs_save_path(name, out, out_size) == 0 ? 0 : -1;
}
#endif

#ifndef INOTIA_HAVE_CS_fsOpen
intptr_t CS_fsOpen(const char *name, intptr_t mode, intptr_t access)
{
    char szPath[FALLBACK_PATH_MAX];
    int nFlags;
    int fd;

    if (access != 1)
        return -24;
    if (name == NULL || CS_fsResolvePath(name, szPath, sizeof szPath) != 0)
        return -3;
    switch (mode) {
    case 1: nFlags = CORE_OS_O_RDONLY; break;
    case 2: nFlags = CORE_OS_O_WRONLY | CORE_OS_O_CREAT; break;
    case 4: nFlags = CORE_OS_O_WRONLY | CORE_OS_O_CREAT | CORE_OS_O_TRUNC; break;
    case 8: nFlags = CORE_OS_O_RDWR | CORE_OS_O_CREAT; break;
    default: return -16;
    }
    fd = core_os_open(szPath, nFlags, 0644);
    if (fd < 0)
        return core_os_errno() == CORE_OS_ENOENT ? -12 : -1;
    if (mode == 2)
        core_os_lseek(fd, 0, SEEK_END);
    return fd;
}
#endif

#ifndef INOTIA_HAVE_CS_fsSeek
intptr_t CS_fsSeek(intptr_t fd, intptr_t offset, int whence)
{
    int64_t nPos = core_os_lseek((int)fd, offset, whence);
    return nPos < 0 ? -1 : (intptr_t)nPos;
}
#endif
#ifndef INOTIA_HAVE_CS_fsRead
intptr_t CS_fsRead(intptr_t fd, void *buf, size_t n)
{
    int64_t nRead = core_os_read((int)fd, buf, n);
    return nRead < 0 ? -1 : (intptr_t)nRead;
}
#endif
#ifndef INOTIA_HAVE_CS_fsWrite
intptr_t CS_fsWrite(intptr_t fd, const void *buf, size_t n)
{
    int64_t nWritten = core_os_write((int)fd, buf, n);
    return nWritten < 0 ? -1 : (intptr_t)nWritten;
}
#endif
#ifndef INOTIA_HAVE_CS_fsClose
intptr_t CS_fsClose(intptr_t fd) { return core_os_close((int)fd) == 0 ? 0 : -1; }
#endif

#ifndef INOTIA_HAVE_CS_fsRemove
intptr_t CS_fsRemove(const char *name, intptr_t access)
{
    char szPath[FALLBACK_PATH_MAX];
    if (access != 1 || CS_fsResolvePath(name, szPath, sizeof szPath) != 0)
        return -3;
    return core_os_remove(szPath) == 0 ? 0 : -12;
}
#endif
#ifndef INOTIA_HAVE_CS_fsIsExist
intptr_t CS_fsIsExist(const char *name, intptr_t access)
{
    char szPath[FALLBACK_PATH_MAX];
    CoreOsStat st;
    /* like lane A: 0 = exists, negative = error */
    if (access != 1 || CS_fsResolvePath(name, szPath, sizeof szPath) != 0)
        return -1;
    return core_os_stat(szPath, &st) == 0 ? 0 : -1;
}
#endif
#ifndef INOTIA_HAVE_CS_fsRename
intptr_t CS_fsRename(const char *from, const char *to, intptr_t access)
{
    char szFrom[FALLBACK_PATH_MAX], szTo[FALLBACK_PATH_MAX];
    if (access != 1 || CS_fsResolvePath(from, szFrom, sizeof szFrom) != 0
        || CS_fsResolvePath(to, szTo, sizeof szTo) != 0)
        return -3;
    return core_os_rename(szFrom, szTo) == 0 ? 0 : -1;
}
#endif
#ifndef INOTIA_HAVE_CS_fsMkDir
intptr_t CS_fsMkDir(const char *name, intptr_t access)
{
    char szPath[FALLBACK_PATH_MAX];
    if (access != 1 || CS_fsResolvePath(name, szPath, sizeof szPath) != 0)
        return -3;
    return core_os_mkdir(szPath) == 0 ? 0 : -1;
}
#endif
#ifndef INOTIA_HAVE_CS_fsAvailable
intptr_t CS_fsAvailable(void)
{
    int64_t n = core_os_free_space(vfs_save_dir());
    if (n < 0)
        return -1;
    return n > 0x7fffffff ? 0x7fffffff : (intptr_t)n;
}
#endif

#ifndef INOTIA_HAVE_CS_fsGetFileDescriptor
/* PC assets are plain files in the data dir: never inside a container. */
intptr_t CS_fsGetFileDescriptor(const char *name, int64_t out_offset_length[2])
{
    (void)name;
    if (out_offset_length != NULL)
        out_offset_length[0] = out_offset_length[1] = 0;
    return -1;
}
#endif

/* ---- helpers ------------------------------------------------------------ */
static inline intptr_t fallback_copy(char *out, intptr_t out_size, const char *s)
{
    if (out == NULL || out_size < (intptr_t)strlen(s) + 1)
        return -18;
    strcpy(out, s);
    return 0;
}
#ifndef INOTIA_HAVE_CS_hlpGetCountryCodeEx
intptr_t CS_hlpGetCountryCodeEx(unsigned kind, char *out, intptr_t out_size)
{
    (void)kind;
    return fallback_copy(out, out_size, "US");
}
#endif
#ifndef INOTIA_HAVE_CS_hlpGetLanguageCodeEx
intptr_t CS_hlpGetLanguageCodeEx(int kind, char *out, intptr_t out_size)
{
    (void)kind;
    return fallback_copy(out, out_size, "en");
}
#endif
#ifndef INOTIA_HAVE_CS_hlpGetAppProperty
intptr_t CS_hlpGetAppProperty(const char *key, char *out, intptr_t out_size, const char *def)
{
    (void)key;
    return fallback_copy(out, out_size, def != NULL ? def : "");
}
#endif
#ifndef INOTIA_HAVE_CS_hlpSetAppProperty
intptr_t CS_hlpSetAppProperty(const char *key, const char *value)
{
    (void)key;
    (void)value;
    return 0;
}
#endif
#ifndef INOTIA_HAVE_jGetInitialLanguage
int jGetInitialLanguage(char *out, int out_size) { return (int)fallback_copy(out, out_size, "en"); }
#endif
#ifndef INOTIA_HAVE_jGetInitialCountry
int jGetInitialCountry(char *out, int out_size) { return (int)fallback_copy(out, out_size, "US"); }
#endif

/* ---- GRP / COLOR -------------------------------------------------------- */
#ifndef INOTIA_HAVE_GRP_nBPP
int GRP_nBPP = 2;
#endif
#ifndef INOTIA_HAVE_GRP_procConvertPalette
static void fallback_ConvertPalette565(void *pDst, const void *pSrc, int nCount)
{
    memcpy(pDst, pSrc, (size_t)nCount * 2);
}
void (*GRP_procConvertPalette)(void *pDst, const void *pSrc, int nCount) =
    fallback_ConvertPalette565;
#endif
#ifndef INOTIA_HAVE_GRP_procGetPixelFromRGB
static int fallback_GetPixelFromRGB565(int r, int g, int b)
{
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | ((b & 0xf8) >> 3);
}
int (*GRP_procGetPixelFromRGB)(int r, int g, int b) = fallback_GetPixelFromRGB565;
#endif
#ifndef INOTIA_HAVE_GRP_GetMaskAndShift
void GRP_GetMaskAndShift(int nColors, unsigned *pnMask, int *pnShift)
{
    int nBits = nColors <= 2 ? 1 : nColors <= 4 ? 2 : nColors <= 16 ? 4 : 8;
    *pnMask = (1u << nBits) - 1;
    *pnShift = 8 - nBits;
}
#endif
#ifndef INOTIA_HAVE_COLOR_nValue
int COLOR_nValue[31] = { [COLOR_KEY] = 0x2484 }; /* RGB565 of (0x20,0x90,0x20) */
#endif

#ifndef INOTIA_HAVE_SNASYS_DrawAnimationAsPaletteID
void SNASYS_DrawAnimationAsPaletteID(int nPack, int nAnimation, int nFrame, int x, int y,
                                     int nFlags, int nPaletteID)
{
    (void)nPack; (void)nAnimation; (void)nFrame; (void)x; (void)y; (void)nFlags;
    (void)nPaletteID;
}
#endif

/* ---- game modules ------------------------------------------------------- */
#ifndef INOTIA_HAVE_MATH_GetRandom
int MATH_GetRandom(int nMin, int nMax)
{
    static uint32_t s_nSeed = 0x2545f491u;
    if (nMax <= nMin)
        return nMin;
    s_nSeed = s_nSeed * 1103515245u + 12345u;
    return nMin + (int)((s_nSeed >> 8) % (uint32_t)(nMax - nMin + 1));
}
#endif
#ifndef INOTIA_HAVE_MEMORYTEXT_GetText_E
/* Loads memorytext_e.dat on first use (the real MEMORYTEXT module keeps it
 * resident from startup). */
const char *MEMORYTEXT_GetText_E(int nTextID)
{
    static uint8_t *s_pText;
    static uint16_t s_nCount;

    if (s_pText == NULL && !EXCELDATA_LoadMemoryText("memorytext_e.dat", &s_pText, &s_nCount))
        return "";
    if (nTextID < 0 || nTextID >= s_nCount)
        return "";
    return EXCELDATA_GetMemoryText(s_pText, nTextID);
}
#endif

/* ---- CS kernel extras --------------------------------------------------- */
#ifndef INOTIA_HAVE_CS_knlPrintk
intptr_t CS_knlPrintk(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    return n;
}
#endif
#ifndef INOTIA_HAVE_CS_knlGetSystemProperty
intptr_t CS_knlGetSystemProperty(const char *name, char *out, size_t out_size)
{
    (void)name;
    if (out_size > 0)
        out[0] = '\0';
    return -1; /* no such property */
}
#endif

/* ---- GRP drawing / FONT -------------------------------------------------- */
#ifndef INOTIA_HAVE_GRP_nDisplayW
int GRP_nDisplayW = 480;
#endif
#ifndef INOTIA_HAVE_GRP_nDisplayH
int GRP_nDisplayH = 320;
#endif
#ifndef INOTIA_HAVE_GRP_nColor
int64_t GRP_nColor;
#endif
#ifndef INOTIA_HAVE_GRP_FillRect
void GRP_FillRect(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
#endif
#ifndef INOTIA_HAVE_GRP_DrawString
void GRP_DrawString(const char *szText, int x, int y, int nAnchor)
{
    (void)szText; (void)x; (void)y; (void)nAnchor;
}
#endif
#ifndef INOTIA_HAVE_GRP_Flush
void GRP_Flush(void) {}
#endif
#ifndef INOTIA_HAVE_FONT_GetStringWidth
int FONT_GetStringWidth(const char *szText) { return 6 * (int)strlen(szText); }
#endif
#ifndef INOTIA_HAVE_FONT_GetSubStringWidth
int FONT_GetSubStringWidth(const char *szText, int nBegin, int nEnd)
{
    (void)szText;
    return 6 * (nEnd - nBegin);
}
#endif

/* ---- MATH (the original's integer distance approximation) -------------- */
#ifndef INOTIA_HAVE_MATH_Abs
int MATH_Abs(int n) { return n < 0 ? -n : n; }
#endif
#ifndef INOTIA_HAVE_MATH_GetDistance
int MATH_GetDistance(int x1, int y1, int x2, int y2)
{
    unsigned dx = (unsigned)(x1 - x2 < 0 ? x2 - x1 : x1 - x2);
    unsigned dy = (unsigned)(y1 - y2 < 0 ? y2 - y1 : y1 - y2);
    unsigned m = dy <= dx ? dy : dx;
    return (int)(dy + dx - ((m >> 2) + (m >> 1)) + (m >> 3));
}
#endif

/* ---- gameplay systems driven by MAP_Load: no-ops until they land -------- */
#ifndef INOTIA_HAVE_PLAYER_pActivePlayer
CHAR_POSITION *PLAYER_pActivePlayer;
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Produce
void *CHARSYSTEM_Produce(int nType, int nID) { (void)nType; (void)nID; return NULL; }
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveMap
void CHARSYSTEM_RemoveMap(void) {}
#endif
#ifndef INOTIA_HAVE_CHARLOCSYSTEM_Load
void CHARLOCSYSTEM_Load(void) {}
#endif
#ifndef INOTIA_HAVE_MAPFEATURESYSTEM_Load
void MAPFEATURESYSTEM_Load(void) {}
#endif
#ifndef INOTIA_HAVE_MAPPALETTE_InitializeTilePalette
void MAPPALETTE_InitializeTilePalette(void) {}
#endif
#ifndef INOTIA_HAVE_MAPPALETTE_DestroyTilePalette
void MAPPALETTE_DestroyTilePalette(void) {}
#endif
#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Apply
void MAPTRASHSYSTEM_Apply(void) {}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Initialize
void WEATHERSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_SOUNDSYSTEM_StopAll
void SOUNDSYSTEM_StopAll(void) {}
#endif
#ifndef INOTIA_HAVE_QUESTSYSTEM_LoadGenInfo
void QUESTSYSTEM_LoadGenInfo(void) {}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_CheckOnMapLoad
void EVTSYSTEM_CheckOnMapLoad(void) {}
#endif
#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_Initialize
void ACTTRANSSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMPICKUPMSG_Create
void MAPITEMPICKUPMSG_Create(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMPICKUPMSG_ResetCount
void MAPITEMPICKUPMSG_ResetCount(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_CreateDrop
void MAPITEMSYSTEM_CreateDrop(void) {}
#endif
#ifndef INOTIA_HAVE_UIPlay_MakeMinimap
void UIPlay_MakeMinimap(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_ProduceNPCItem
void MAP_ProduceNPCItem(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_LoadDeadMercenary
void MAP_LoadDeadMercenary(void) {}
#endif
#ifndef INOTIA_HAVE_CHAR_SetDirection
void CHAR_SetDirection(void *pChar, int nDirection) { (void)pChar; (void)nDirection; }
#endif
#ifndef INOTIA_HAVE_ITEMLOCSYSTEM_Load
void ITEMLOCSYSTEM_Load(int nMapID) { (void)nMapID; }
#endif
#ifndef INOTIA_HAVE_MAPFEATURESYSTEM_Create
int MAPFEATURESYSTEM_Create(int nCount) { (void)nCount; return 1; }
#endif
#ifndef INOTIA_HAVE_MAPFEATURESYSTEM_AddLayer
int MAPFEATURESYSTEM_AddLayer(int nLayer, int nCount) { (void)nLayer; (void)nCount; return 1; }
#endif
#ifndef INOTIA_HAVE_MAPFEATURESYSTEM_Add
int MAPFEATURESYSTEM_Add(int nLayer, int x, int y, int nID, int nFlag)
{
    (void)nLayer; (void)x; (void)y; (void)nID; (void)nFlag;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_MAPPALETTE_LoadTilePalette
int MAPPALETTE_LoadTilePalette(int nMapID) { (void)nMapID; return 1; }
#endif
#ifndef INOTIA_HAVE_MAPPALETTE_GetTileGroupID
int MAPPALETTE_GetTileGroupID(int nTile) { (void)nTile; return -1; }
#endif
#ifndef INOTIA_HAVE_MAPPALETTE_GetTilePalette
const struct SNAPAL *MAPPALETTE_GetTilePalette(int nGroup) { (void)nGroup; return NULL; }
#endif
#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Find
int MAPTRASHSYSTEM_Find(int nMapID, int nKind, int nID)
{
    (void)nMapID; (void)nKind; (void)nID;
    return -1;
}
#endif
#ifndef INOTIA_HAVE_GENSYSTEM_Add
int GENSYSTEM_Add(int nType, int nMonster, int x, int y, int nInterval)
{
    (void)nType; (void)nMonster; (void)x; (void)y; (void)nInterval;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Add
int WEATHERSYSTEM_Add(int nID, int x, int y) { (void)nID; (void)x; (void)y; return 1; }
#endif
#ifndef INOTIA_HAVE_SOUNDSYSTEM_SetBGM
void SOUNDSYSTEM_SetBGM(int nBGM, int nFade) { (void)nBGM; (void)nFade; }
#endif
#ifndef INOTIA_HAVE_NOTIFIER_RemoveAll
void NOTIFIER_RemoveAll(int nKind) { (void)nKind; }
#endif
#ifndef INOTIA_HAVE_MAP_SetFocus
void MAP_SetFocus(int x, int y) { MAP_nFocusX = x; MAP_nFocusY = y; }
#endif
#ifndef INOTIA_HAVE_MAP_AddNPCItemLocation
int MAP_AddNPCItemLocation(int nMapID, int nID, int x, int y)
{
    (void)nMapID; (void)nID; (void)x; (void)y;
    return 0;
}
#endif
#ifndef INOTIA_HAVE_MAPSYSTEM_pLink
static MAPLINK s_aFallbackLink[MAP_MAX_LINKS];
struct MAPLINK *MAPSYSTEM_pLink = s_aFallbackLink;
#endif
#ifndef INOTIA_HAVE_MAPSYSTEM_nLinkCount
uint8_t MAPSYSTEM_nLinkCount;
#endif
#ifndef INOTIA_HAVE_MAPSYSTEM_nQuestLinkCount
uint8_t MAPSYSTEM_nQuestLinkCount;
#endif
#ifndef INOTIA_HAVE_MAPSYSTEM_AddQuestLinkAsQuest
void MAPSYSTEM_AddQuestLinkAsQuest(int nQuestID) { (void)nQuestID; }
#endif
#ifndef INOTIA_HAVE_QUESTSYSTEM_pPool
QUESTSYSTEM_ENTRY *QUESTSYSTEM_pPool;
#endif
#ifndef INOTIA_HAVE_QUESTSYSTEM_nCount
uint8_t QUESTSYSTEM_nCount;
#endif
#ifndef INOTIA_HAVE_QUESTSYSTEM_pState
static uint8_t s_aFallbackQuestState[0x400];
uint8_t *QUESTSYSTEM_pState = s_aFallbackQuestState;
#endif

/* ---- systems SAVE uses ---------------------------------------------------- */
#ifndef INOTIA_HAVE_CS_knlCurrentTime2
int64_t CS_knlCurrentTime2(void) { return CS_knlCurrentTime(); }
#endif
#ifndef INOTIA_HAVE_CC_MD5
#include "md5.h"
void CC_MD5(const void *pData, uint32_t nSize, uint8_t aDigest[16])
{
    memcpy(aDigest, md5(pData, (int)nSize), 16);
}
#endif
#ifndef INOTIA_HAVE_GAMEINFO_nActiveSlot
uint8_t GAMEINFO_nActiveSlot;
#endif
#ifndef INOTIA_HAVE_GAMEINFO_nConnectCount
int64_t GAMEINFO_nConnectCount;
#endif
#ifndef INOTIA_HAVE_GAMEINFO_nCreateTime
int64_t GAMEINFO_nCreateTime;
#endif
#ifndef INOTIA_HAVE_HubSave_BackupFile
int HubSave_BackupFile(const char *szName) { (void)szName; return 0; }
#endif
#ifndef INOTIA_HAVE_HubSave_MigrateLegacySlot
int HubSave_MigrateLegacySlot(int nSlot) { (void)nSlot; return 0; }
#endif
#ifndef INOTIA_HAVE_MAP_IsNoSave
int MAP_IsNoSave(int nMapID) { (void)nMapID; return 0; }
#endif
#ifndef INOTIA_HAVE_UIPopupMsg_CreateOKFromTextData
void UIPopupMsg_CreateOKFromTextData(int nText, int nParam, void *pCallback, int nFlags)
{
    (void)nText; (void)nParam; (void)pCallback; (void)nFlags;
}
#endif
#ifndef INOTIA_HAVE_UIPopupMsg_i32EventWaitFrame
int UIPopupMsg_i32EventWaitFrame;
#endif
#ifndef INOTIA_HAVE_KEY_ResetActive
void KEY_ResetActive(void) {}
#endif
#ifndef INOTIA_HAVE_KEY_SetActive
void KEY_SetActive(void) {}
#endif
#ifndef INOTIA_HAVE_Tutorialchecksave
void Tutorialchecksave(void) {}
#endif
