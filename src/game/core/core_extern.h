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
intptr_t CS_fsGetFileDescriptor(const char *name, int64_t out_offset_length[2]);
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
extern int (*GRP_procGetPixelFromRGB)(int r, int g, int b);
/* For a palette of nColors: pixel mask and the shift of the first pixel in a
 * byte (8 - bits per pixel). */
void GRP_GetMaskAndShift(int nColors, unsigned *pnMask, int *pnShift);

/* ---- COLOR (fixed colour table, COLOR_Initialize) ----------------------- */
extern int COLOR_nValue[31];
#define COLOR_KEY 13 /* COLOR_nValue index of the sprite colour key RGB(0x20,0x90,0x20) */

/* ---- SNASYS drawing half (renderer) ------------------------------------- */
void SNASYS_DrawAnimationAsPaletteID(int nPack, int nAnimation, int nFrame, int x, int y,
                                     int nFlags, int nPaletteID);

/* ---- game modules not in core ------------------------------------------- */
int         MATH_GetRandom(int nMin, int nMax);
const char *MEMORYTEXT_GetText_E(int nTextID);

#ifdef __cplusplus
}
#endif
#endif
