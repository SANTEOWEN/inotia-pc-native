/* appinfo.c - APPINFO_*. Source: /tmp/work/decomp_raw/src/APPINFO.c. */
#include "game/core/appinfo.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/encrypt.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/sgl/sgl.h"
#include "platform/cs/jni.h"
#include "platform/platform.h"

_Static_assert(sizeof(APPENV) == APPENV_SIZE, "envinfo.dat record");

uint8_t  APPINFO_nEtcInfo;
uint8_t  APPINFO_nEtcInfo2;
uint8_t  APPINFO_nExecuteType;
uint16_t APPINFO_nTimer;
uint16_t ITEMUID_nIndex;
uint64_t ITEMUID_nTime;
uint64_t ITEMUID_nUserCode;
APPENV   g_sEnv;
/* DAT_002eab04: set at the end of a successful APPINFO_Initialize. */
static uint8_t s_bInitialized;

#define APPINFO_ETC_WIPEOUT_MASK 0x1e /* bits APPINFO_InitWipeout clears */
#define APPINFO_ETC2_WIPEOUT_MASK 0x06 /* PORT: of the slots after the fourth */
#define ITEMUID_TIME_MASK        0x3fffff
#define ITEMUID_EPOCH_MINUTES    0x13ca040 /* minutes since 1970 at 2009-06-15 */

/* User code for item ids: the digits of the phone number ("000..." = 0). */
static void appinfo_SetUserCodeFromPhoneNumber(void)
{
    const char *szPhone = UTIL_GetPhoneNumber();
    int n = (int)strlen(szPhone);
    int i;

    for (i = 0; i < n && szPhone[i] == '0'; i++)
        ;
    ITEMUID_nUserCode = 0;
    for (; i < n; i++)
        if (szPhone[i] >= '0' && szPhone[i] <= '9')
            ITEMUID_nUserCode = ITEMUID_nUserCode * 10 + (uint64_t)(szPhone[i] & 0xf);
}

/* Reads envinfo.dat into g_sEnv. A short file (6..69 bytes) keeps the six
 * settings and drops the key. */
static int appinfo_ReadEnvFile(int *pbRead)
{
    uint8_t *pData = NULL;
    int nSize = 0;

    *pbRead = 0;
    if (!UTIL_ReadFile("envinfo.dat", &pData, &nSize))
        return 0;
    if (pData == NULL || nSize < 6) {
        if (pData != NULL)
            MEM_Free(pData);
        return 1;
    }
    memset(&g_sEnv, 0, sizeof g_sEnv);
    if (nSize < APPENV_SIZE)
        memcpy(&g_sEnv, pData, offsetof(APPENV, szKey));
    else
        memcpy(&g_sEnv, pData, APPENV_SIZE);
    g_sEnv.szKey[APPINFO_KEY_SIZE - 1] = '\0';
    MEM_Free(pData);
    *pbRead = 1;
    return 1;
}

/* 0x00182fa8 size 668 */
int APPINFO_Initialize(void)
{
    int bRead;

    appinfo_SetUserCodeFromPhoneNumber();
    ITEMUID_nTime = 0;
    ITEMUID_nIndex = 0;
    if (!APPINFO_Load()) {
        APPINFO_nEtcInfo &= 0xe0;
        APPINFO_nEtcInfo2 &= (uint8_t)~(1 | APPINFO_ETC2_WIPEOUT_MASK); /* PORT: only bit 0 in the original */
        if (!APPINFO_Save())
            return 0;
    }
    appinfo_ReadEnvFile(&bRead);
    if (!bRead) {
        APPINFO_SetDefaultEnv();
        if (g_sEnv.szKey[0] == '\0')
            APPINFO_SetKey();
        APPINFO_SaveEnv();
    } else if (g_sEnv.szKey[0] == '\0') {
        APPINFO_SetKey();
        APPINFO_SaveEnv();
    }
    s_bInitialized = 1;
    APPINFO_nTimer = 60;
    return 1;
}

/* 0x00183244 size 16 */
void APPINFO_SetTimer(uint16_t nTimer)
{
    APPINFO_nTimer = nTimer;
}

/* 0x00183254 size 224: appinfo.dat = 2 bytes + ENCRYPT trailer, keyed with the phone number. */
int APPINFO_Load(void)
{
    uint8_t *pData = NULL;
    const uint8_t *p;
    int nSize = 0;

    if (!UTIL_ReadFile("appinfo.dat", &pData, &nSize))
        return 0;
    if (nSize < ENCRYPT_TRAILER_SIZE ||
        !ENCRYPT_Process2(pData, nSize - ENCRYPT_TRAILER_SIZE, 1, UTIL_GetPhoneNumber()))
        return 0; /* the original leaks pData here */
    p = pData;
    APPINFO_nEtcInfo = MEM_ReadUint8_S(&p);
    APPINFO_nEtcInfo2 = MEM_ReadUint8_S(&p);
    MEM_Free(pData);
    return 1;
}

/* 0x00183334 size 212 */
int APPINFO_Save(void)
{
    uint8_t aBuffer[8];
    uint8_t *p = aBuffer;
    int nSize;
    int hFile;

    MEM_WriteUint8_S(&p, APPINFO_nEtcInfo);
    MEM_WriteUint8_S(&p, APPINFO_nEtcInfo2);
    nSize = (int)(p - aBuffer);
    if (!ENCRYPT_Process2(aBuffer, nSize, 0, UTIL_GetPhoneNumber()))
        return 0;
    hFile = FILE_Open("appinfo.dat", 4, 1);
    if (hFile < 0)
        return 0;
    FILE_Write(hFile, aBuffer, nSize + ENCRYPT_TRAILER_SIZE);
    FILE_Close(hFile);
    return 1;
}

/* 0x00183408 size 24 */
void APPINFO_InitWipeout(void)
{
    APPINFO_nEtcInfo &= (uint8_t)~APPINFO_ETC_WIPEOUT_MASK;
    APPINFO_nEtcInfo2 &= (uint8_t)~APPINFO_ETC2_WIPEOUT_MASK; /* PORT */
}

/* The byte with the bit of a slot, and the bit; NULL: there is no such slot */
static uint8_t *appinfo_GetWipeoutBit(int nSlot, uint8_t *pnBit)
{
    if (nSlot < 0 || nSlot >= SAVE_SLOT_COUNT)
        return NULL;
    /* above the bits of the 4 slots, APPINFO_nEtcInfo has the number of the active one */
    *pnBit = (uint8_t)(1 << (nSlot % 4 + 1));
    return nSlot < 4 ? &APPINFO_nEtcInfo : &APPINFO_nEtcInfo2;
}

void APPINFO_SetWipeout(int nSlot, int bOn)
{
    uint8_t nBit;
    uint8_t *pByte = appinfo_GetWipeoutBit(nSlot, &nBit);

    if (pByte != NULL)
        *pByte = (uint8_t)(bOn ? *pByte | nBit : *pByte & ~nBit);
}

int APPINFO_IsWipeout(int nSlot)
{
    uint8_t nBit;
    const uint8_t *pByte = appinfo_GetWipeoutBit(nSlot, &nBit);

    return pByte != NULL && (*pByte & nBit) != 0;
}

/* 0x00183420 size 160 */
void APPINFO_SetItemUserCode(void)
{
    appinfo_SetUserCodeFromPhoneNumber();
}

/* 0x001834c0 size 52: user code (high 32) | index (10 bits at 22) | minutes (22 bits). */
uint64_t APPINFO_GetItemUID(void)
{
    return ITEMUID_nUserCode << 32 | (uint64_t)ITEMUID_nIndex << 22 | (ITEMUID_nTime & ITEMUID_TIME_MASK);
}

/* 0x001834f4 size 192
 * A new item id. Within one minute the index counts up (wrapping to 0 at
 * 1024); a new minute starts the index at the current second. */
uint64_t APPINFO_AllocateItemUID(void)
{
    uint64_t nNow = (uint64_t)CS_knlCurrentTime();
    uint64_t nMinute = nNow / 60000 - ITEMUID_EPOCH_MINUTES;
    unsigned nIndex;

    if (nMinute == ITEMUID_nTime) {
        nIndex = (ITEMUID_nIndex + 1u) & 0xfc00 ? 0 : ITEMUID_nIndex + 1u;
    } else {
        nIndex = (unsigned)(nNow / 1000 % 60);
        ITEMUID_nTime = nMinute;
    }
    ITEMUID_nIndex = (uint16_t)nIndex;
    return ITEMUID_nUserCode << 32 | (uint64_t)(nIndex & 0xffff) << 22 | (nMinute & ITEMUID_TIME_MASK);
}

/* 0x001835b4 size 12 */
APPENV *APPINFO_GetEnv(void)
{
    return &g_sEnv;
}

/* 0x001835c0 size 44 */
void APPINFO_SetDefaultEnv(void)
{
    g_sEnv.nVolume = 6;
    g_sEnv.bVibration = 0;
    g_sEnv.nSound = 2;
    g_sEnv.bAutoSave = 1;
    g_sEnv.nLang = APPENV_LANG_UNSET;
    g_sEnv.nGraphic |= APPENV_GRAPHIC_CRITICAL_EFFECT | APPENV_GRAPHIC_WEATHER | APPENV_GRAPHIC_SHADOW;
}

/* 0x001835ec size 28; the setters return the previous value. */
int APPINFO_SetAutoSave(int bOn)
{
    int bOld = g_sEnv.bAutoSave;
    g_sEnv.bAutoSave = (uint8_t)bOn;
    return bOld;
}

/* 0x00183608 size 40 */
int APPINFO_SetShadow(int bOn)
{
    return APPINFO_SetGraphicValue(APPENV_GRAPHIC_SHADOW, bOn);
}

/* 0x00183630 size 40 */
int APPINFO_SetWeather(int bOn)
{
    return APPINFO_SetGraphicValue(APPENV_GRAPHIC_WEATHER, bOn);
}

/* 0x00183658 size 36 */
int APPINFO_SetCriticalEffect(int bOn)
{
    return APPINFO_SetGraphicValue(APPENV_GRAPHIC_CRITICAL_EFFECT, bOn);
}

/* 0x0018367c size 244: written to envinfo.dat.tmp, then renamed. */
int APPINFO_SaveEnv(void)
{
    APPENV sCopy = g_sEnv;
    char szTemp[64];
    int hFile;
    int nWritten;

    CS_knlSprintk(szTemp, "%s%s", "envinfo.dat", ".tmp");
    hFile = FILE_Open(szTemp, 4, 1);
    if (hFile < 0)
        return 0;
    nWritten = FILE_Write(hFile, &sCopy, APPENV_SIZE);
    if (FILE_Close(hFile) >= 0 && nWritten == APPENV_SIZE && CS_fsRename(szTemp, "envinfo.dat", 1) == 0)
        return 1;
    CS_fsRemove(szTemp, 1);
    return 0;
}

/* 0x00183770 size 288 */
int APPINFO_LoadEnv(void)
{
    int bRead;

    if (!appinfo_ReadEnvFile(&bRead))
        return 0;
    return bRead;
}

/* 0x00183890 size 16 */
int APPINFO_GetLang(void) { return g_sEnv.nLang; }

/* 0x001838a0 size 28 */
int APPINFO_SetLang(int nLang)
{
    int nOld = g_sEnv.nLang;
    g_sEnv.nLang = (uint8_t)nLang;
    return nOld;
}

/* 0x001838bc size 16 */
int APPINFO_GetVolume(void) { return g_sEnv.nVolume; }

/* 0x001838cc size 28 */
int APPINFO_SetVolume(int nVolume)
{
    int nOld = g_sEnv.nVolume;
    g_sEnv.nVolume = (uint8_t)nVolume;
    return nOld;
}

/* 0x001838e8 size 16 */
int APPINFO_GetAutoSave(void) { return g_sEnv.bAutoSave; }

/* 0x001838f8 size 16 */
int APPINFO_GetSound(void) { return g_sEnv.nSound; }

/* 0x00183908 size 28 */
int APPINFO_SetSound(int nSound)
{
    int nOld = g_sEnv.nSound;
    g_sEnv.nSound = (uint8_t)nSound;
    return nOld;
}

/* 0x00183924 size 16 */
int APPINFO_GetVibration(void) { return g_sEnv.bVibration; }

/* 0x00183934 size 28 */
int APPINFO_SetVibration(int bOn)
{
    int bOld = g_sEnv.bVibration;
    g_sEnv.bVibration = (uint8_t)bOn;
    return bOld;
}

/* 0x00183950 size 20 */
int APPINFO_GetGraphicValue(int nMask) { return g_sEnv.nGraphic & nMask; }

/* 0x00183964 size 40: returns the old masked bits. */
int APPINFO_SetGraphicValue(int nMask, int bOn)
{
    int nOld = g_sEnv.nGraphic & nMask;

    if (bOn)
        g_sEnv.nGraphic |= (uint8_t)nMask;
    else
        g_sEnv.nGraphic &= (uint8_t)~nMask;
    return nOld;
}

/* 0x0018398c size 20 */
int APPINFO_GetShadow(void) { return g_sEnv.nGraphic >> 2 & 1; }

/* 0x001839a0 size 20 */
int APPINFO_GetWeather(void) { return g_sEnv.nGraphic >> 1 & 1; }

/* 0x001839b4 size 20 */
int APPINFO_GetCriticalEffect(void) { return g_sEnv.nGraphic & 1; }

/* ---- PORT: resolution and font, not in the original ------------------------------ */

#define RESOLUTION_SHIFT 3

int APPINFO_GetResolutionLines(int nResolution)
{
    switch (nResolution) {
    case APPENV_RESOLUTION_480:
        return 480;
    case APPENV_RESOLUTION_720:
        return 720;
    case APPENV_RESOLUTION_1080:
        return 1080;
    default:
        return plat_get_screen_lines();
    }
}

/* A screen has those with fewer lines than its own, and its own */
static int appinfo_HasResolution(int nResolution)
{
    return nResolution == APPENV_RESOLUTION_FULL ||
           (plat_has_resolutions() && nResolution > APPENV_RESOLUTION_UNSET &&
            nResolution < APPENV_RESOLUTION_FULL && APPINFO_GetResolutionLines(nResolution) < plat_get_screen_lines());
}

int APPINFO_GetResolution(void)
{
    int nResolution = (g_sEnv.nGraphic & APPENV_GRAPHIC_RESOLUTION) >> RESOLUTION_SHIFT;

    if (nResolution == APPENV_RESOLUTION_UNSET)
        nResolution = APPENV_RESOLUTION_720;
    return appinfo_HasResolution(nResolution) ? nResolution : APPENV_RESOLUTION_FULL;
}

void APPINFO_StepResolution(int nStep)
{
    int nResolution = APPINFO_GetResolution();

    do {
        nResolution = (nResolution + nStep + APPENV_RESOLUTION_COUNT) % APPENV_RESOLUTION_COUNT;
    } while (!appinfo_HasResolution(nResolution));
    g_sEnv.nGraphic = (uint8_t)((g_sEnv.nGraphic & ~APPENV_GRAPHIC_RESOLUTION) | nResolution << RESOLUTION_SHIFT);
}

int APPINFO_GetFont(void)
{
    if (g_sEnv.bAutoSave & APPENV_PLAY_ORIGINAL_FONT)
        return APPENV_FONT_ORIGINAL;
    return APPINFO_GetGraphicValue(APPENV_GRAPHIC_SYSTEM_FONT) ? APPENV_FONT_SYSTEM : APPENV_FONT_SILVER;
}

void APPINFO_StepFont(int nStep)
{
    int nFont = APPINFO_GetFont();
    int i;

    for (i = 0; i < APPENV_FONT_COUNT; i++) {
        nFont = (nFont + nStep + APPENV_FONT_COUNT) % APPENV_FONT_COUNT;
        if (cs_font_has(nFont))
            break;
    }
    APPINFO_SetGraphicValue(APPENV_GRAPHIC_SYSTEM_FONT, nFont == APPENV_FONT_SYSTEM);
    g_sEnv.bAutoSave = (uint8_t)((g_sEnv.bAutoSave & ~APPENV_PLAY_ORIGINAL_FONT) |
                                 (nFont == APPENV_FONT_ORIGINAL ? APPENV_PLAY_ORIGINAL_FONT : 0));
}

void APPINFO_ApplyDisplay(void)
{
    const int nResolution = APPINFO_GetResolution();

    /* until the player chooses one the window stays as it was opened */
    plat_set_resolution(nResolution == APPENV_RESOLUTION_FULL ? 0 : APPINFO_GetResolutionLines(nResolution),
                        (g_sEnv.nGraphic & APPENV_GRAPHIC_RESOLUTION) != 0);
    cs_font_choose(APPINFO_GetFont());
    SGL_clearStringCache();
}

/* 0x001839c8 size 16 */
char *APPINFO_GetKey(void) { return g_sEnv.szKey; }

/* 0x001839d8 size 212: the install key, created (and saved) on first use;
 * NULL before APPINFO_Initialize. */
char *APPINFO_EnsureKey(void)
{
    if (!s_bInitialized)
        return NULL;
    if (g_sEnv.szKey[0] == '\0') {
        APPINFO_SetKey();
        APPINFO_SaveEnv();
        if (g_sEnv.szKey[0] == '\0')
            return NULL;
    }
    return g_sEnv.szKey;
}

/* 0x00183aac size 156
 * key = MD5 hex of the program id as decimal. The original also formats the
 * current time ("%lld") into the output buffer first, which APPINFO_MD5
 * then overwrites. */
char *APPINFO_SetKey(void)
{
    char szProgram[64];
    char szKey[APPINFO_KEY_SIZE];

    CS_knlSprintk(szKey, "%lld", (long long)CS_knlCurrentTime2());
    CS_knlSprintk(szProgram, "%d", (int)CS_knlGetCurProgramID());
    APPINFO_MD5(szProgram, szKey, sizeof szKey);
    memcpy(g_sEnv.szKey, szKey, sizeof g_sEnv.szKey);
    return g_sEnv.szKey;
}

/* 0x00183b48 size 584: lower-case hex MD5 of szText (33 bytes needed). */
int APPINFO_MD5(const char *szText, char *szHex, int nHexSize)
{
    uint8_t aDigest[16];
    int i;

    szHex[0] = '\0';
    if (szText == NULL || nHexSize <= 32)
        return 0;
    CC_MD5(szText, (uint32_t)strlen(szText), aDigest);
    for (i = 0; i < 16; i++)
        sprintf(szHex + i * 2, "%02x", aDigest[i]);
    return 1;
}
