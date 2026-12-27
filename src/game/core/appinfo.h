/* appinfo.h - APPINFO_*: per-install settings (appinfo.dat, envinfo.dat)
 * and item unique ids. Source: /tmp/work/decomp_raw/src/APPINFO.c. */
#ifndef INOTIA_GAME_CORE_APPINFO_H
#define INOTIA_GAME_CORE_APPINFO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define APPINFO_KEY_SIZE 64

/* envinfo.dat, stored as is (70 bytes). */
typedef struct APPENV {
    uint8_t nVolume;
    uint8_t bVibration;
    uint8_t nSound;
    uint8_t bAutoSave; /* PORT: bit 0; above it APPENV_PLAY_* */
    uint8_t nGraphic;  /* APPENV_GRAPHIC_* bits */
    uint8_t nLang;     /* 100 = not chosen yet */
    char    szKey[APPINFO_KEY_SIZE]; /* install key: MD5 hex, see APPINFO_SetKey */
} APPENV;

#define APPENV_SIZE 70
#define APPENV_GRAPHIC_CRITICAL_EFFECT 0x01
#define APPENV_GRAPHIC_WEATHER         0x02
#define APPENV_GRAPHIC_SHADOW          0x04
#define APPENV_GRAPHIC_RESOLUTION      0x38 /* PORT: APPENV_RESOLUTION_*, 0 in older files */
#define APPENV_GRAPHIC_SYSTEM_FONT     0x40 /* PORT: APPENV_FONT_SYSTEM */
#define APPENV_GRAPHIC_AUTO_SAVE       0x80 /* PORT: bAutoSave is 1 in every older file */
#define APPENV_LANG_UNSET              100
/* PORT: in bAutoSave, which is 1 in every older file */
#define APPENV_PLAY_UNUSED             0x0e /* settings of versions 1.15 and 1.16 */
#define APPENV_PLAY_ORIGINAL_FONT      0x10 /* APPENV_FONT_ORIGINAL */

/* PORT: the fonts, as CS_FONT_* */
enum {
    APPENV_FONT_SILVER   = 0,
    APPENV_FONT_ORIGINAL = 1, /* the serif font, with which the original draws */
    APPENV_FONT_SYSTEM   = 2,
    APPENV_FONT_COUNT    = 3
};

/* PORT: the lines of the picture */
enum {
    APPENV_RESOLUTION_UNSET = 0, /* not chosen yet: 720 */
    APPENV_RESOLUTION_480   = 1,
    APPENV_RESOLUTION_720   = 2,
    APPENV_RESOLUTION_1080  = 3,
    APPENV_RESOLUTION_FULL  = 4, /* as many as the screen has */
    APPENV_RESOLUTION_COUNT = 5
};

extern uint8_t  APPINFO_nEtcInfo;
extern uint8_t  APPINFO_nEtcInfo2;
extern uint8_t  APPINFO_nExecuteType;
extern uint16_t APPINFO_nTimer;
extern uint16_t ITEMUID_nIndex;
extern uint64_t ITEMUID_nTime;
extern uint64_t ITEMUID_nUserCode;
extern APPENV   g_sEnv;

int      APPINFO_Initialize(void);
void     APPINFO_SetTimer(uint16_t nTimer);
int      APPINFO_Load(void);
int      APPINFO_Save(void);
void     APPINFO_InitWipeout(void);
/* PORT: is the price of a wipe-out in a save slot still to be paid (bits of APPINFO_nEtcInfo in
 * the original, which has room for 4 slots) */
void     APPINFO_SetWipeout(int nSlot, int bOn);
int      APPINFO_IsWipeout(int nSlot);
void     APPINFO_SetItemUserCode(void);
uint64_t APPINFO_GetItemUID(void);
uint64_t APPINFO_AllocateItemUID(void);
APPENV  *APPINFO_GetEnv(void);
void     APPINFO_SetDefaultEnv(void);
int      APPINFO_SetAutoSave(int bOn);
int      APPINFO_SetShadow(int bOn);
int      APPINFO_SetWeather(int bOn);
int      APPINFO_SetCriticalEffect(int bOn);
int      APPINFO_SaveEnv(void);
int      APPINFO_LoadEnv(void);
int      APPINFO_GetLang(void);
int      APPINFO_SetLang(int nLang);
int      APPINFO_GetVolume(void);
int      APPINFO_SetVolume(int nVolume);
int      APPINFO_GetAutoSave(void);
int      APPINFO_GetSound(void);
int      APPINFO_SetSound(int nSound);
int      APPINFO_GetVibration(void);
int      APPINFO_SetVibration(int bOn);
int      APPINFO_GetGraphicValue(int nMask);
int      APPINFO_SetGraphicValue(int nMask, int bOn);
int      APPINFO_GetShadow(void);
int      APPINFO_GetWeather(void);
int      APPINFO_GetCriticalEffect(void);
/* PORT: not in the original */
int      APPINFO_GetResolution(void); /* one that the screen has, never APPENV_RESOLUTION_UNSET */
int      APPINFO_GetResolutionLines(int nResolution);
void     APPINFO_StepResolution(int nStep); /* 1 or -1: the next one that the screen has */
int      APPINFO_GetFont(void);       /* APPENV_FONT_* */
void     APPINFO_StepFont(int nStep); /* 1 or -1, over those that are not there */
void     APPINFO_ApplyDisplay(void); /* resolution and font */
char    *APPINFO_GetKey(void);
char    *APPINFO_EnsureKey(void);
char    *APPINFO_SetKey(void);
int      APPINFO_MD5(const char *szText, char *szHex, int nHexSize);

#ifdef __cplusplus
}
#endif
#endif
