/* SOUNDSYSTEM, SOUNDPLAY, SOUNDPLAYER: effects, background music, ambience. */
#include "game/sys/soundsystem.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/core/appinfo.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/core/map.h"
#include "game/sys/memorytext.h"
#include "platform/cs/cs.h"

static intptr_t g_sndBGM;                     /* 0x302728 */
static intptr_t g_sndFx[SOUND_EFFECT_COUNT];  /* 0x302730 */
static int64_t g_curBGMIndex = -1;            /* 0x2d79b8: row of SOUNDBGMBASE */
static int64_t g_sndBGMAmbient = -1;          /* 0x2d79c0: row of SOUNDEFFECTBASE */

unsigned char SOUNDSYSTEM_bBGM;
signed char SOUNDSYSTEM_nWaitFrame;
unsigned char SOUNDSYSTEM_nBGMID;
static unsigned char SOUNDSYSTEM_bPlay;
static unsigned char SOUNDSYSTEM_nPlayID;
static SOUNDPLAYER SOUNDSYSTEM_Player;
static unsigned char SOUNDSYSTEM_bLoop;
static unsigned char SOUNDSYSTEM_bReserved;
static unsigned char SOUNDSYSTEM_nReservedID;
static signed char SOUNDSYSTEM_nReservedPriority;

/* ---- SOUNDPLAYER --------------------------------------------------------- */
/* The CS_mda clip functions take no arguments here: they are empty in the
 * Android build (cs_mda.c). */

/* 0x1ecc24 size 20 */
void SOUNDPLAYER_Initialize(SOUNDPLAYER *pPlayer)
{
    pPlayer->nClip = 0;
    pPlayer->nVolume = 50;
    pPlayer->pCallback = NULL;
}

/* 0x1ecc38 size 36 */
void SOUNDPLAYER_SetVolume(SOUNDPLAYER *pPlayer, unsigned nVolume)
{
    pPlayer->nVolume = nVolume <= 100 ? (int)nVolume : 50;
    if (pPlayer->nClip != 0)
        CS_mdaClipSetVolume();
}

/* 0x1ecc5c size 24 */
void SOUNDPLAYER_PlayDirect(SOUNDPLAYER *pPlayer)
{
    if (pPlayer->nVolume != 0)
        CS_mdaPlay();
}

/* 0x1ecc74 size 168 */
void SOUNDPLAYER_Play(SOUNDPLAYER *pPlayer, const SOUNDCLIP *pClip)
{
    intptr_t nClip;

    if (pPlayer->nVolume == 0)
        return;
    SOUNDPLAYER_Stop(pPlayer);
    nClip = CS_mdaClipCreate(); /* "Yamaha_MA2" */
    if (nClip == 0)
        return;
    CS_mdaClipPutData(nClip, pClip->pData, pClip->nSize);
    CS_mdaClipSetVolume();
    CS_mdaPlay();
    CS_mdaClipSetVolume();
    pPlayer->nClip = nClip;
}

/* 0x1ecd1c size 56 */
void SOUNDPLAYER_Stop(SOUNDPLAYER *pPlayer)
{
    if (pPlayer->nClip == 0)
        return;
    CS_mdaStop();
    CS_mdaClipFree();
    pPlayer->nClip = 0;
}

/* ---- SOUNDSYSTEM --------------------------------------------------------- */

/* 0x1ecd54 size 32: start the music of the current state after nWaitFrame frames */
void SOUNDSYSTEMPorting_SetBGM(int nWaitFrame)
{
    SOUNDSYSTEM_bBGM = 1;
    SOUNDSYSTEM_nWaitFrame = (signed char)nWaitFrame;
}

/* 0x1ecd74 size 44 */
void SOUNDSYSTEM_SetBGM(int nBGM, int nWaitFrame)
{
    SOUNDSYSTEM_bBGM = 1;
    SOUNDSYSTEM_nBGMID = (unsigned char)nBGM;
    SOUNDSYSTEM_nWaitFrame = (signed char)nWaitFrame;
}

/* 0x1ecda0 size 16 */
void SOUNDSYSTEM_ResetBGM(void)
{
    SOUNDSYSTEM_bBGM = 0;
}

/* 0x1ecdb0 size 32 */
void SOUNDSYSTEM_SetPlay(int nID)
{
    SOUNDSYSTEM_bPlay = 1;
    SOUNDSYSTEM_nPlayID = (unsigned char)nID;
}

/* 0x1ecdd0 size 16 */
void SOUNDSYSTEM_ResetPlay(void)
{
    SOUNDSYSTEM_bPlay = 0;
}

/* 0x1ecde0 size 4 */
void SOUNDSYSTEM_Initialize(void)
{
}

/* 0x1ecde4 size 4 */
void SOUNDSYSTEM_RemoveKeyTone(void)
{
}

/* 0x1ecde8 size 20: arguments (3, SOUNDSYSTEM_nOrgKeyTone) */
void SOUNDSYSTEM_RestoreKeyTone(void)
{
    CS_mdaSetMuteState();
}

/* Row nEffect's file name, or NULL. */
static const char *SOUNDSYSTEM_GetEffectFile(int nEffect)
{
    return MEMORYTEXT_GetText_E(
        MEM_ReadUint16(SOUNDEFFECTBASE_pData + nEffect * SOUNDEFFECTBASE_nRecordSize));
}

/* 0x1ecdfc size 432: loads every effect; the progress bar moves on each 4th */
void SOUNDSYSTEM_Create(int *pnProgress)
{
    char szPath[512];
    int i;

    for (i = 0; i < SOUND_EFFECT_COUNT; i++) {
        const char *szFile = SOUNDSYSTEM_GetEffectFile(i);

        if (szFile == NULL)
            continue;
        CS_knlSprintk(szPath, "SOUND/SE/%s", szFile);
        if (CS_mdaSoundCreate(&g_sndFx[i], szPath, 0, 0, 0) != 0)
            continue;
        CS_mdaSoundPrepare(g_sndFx[i]);
        if ((i & 3) == 0) {
            const char *szText =
                MEMORYTEXT_GetText(MEM_ReadUint16(SYMBOLBASE_pData + 128 * SYMBOLBASE_nRecordSize));
            *pnProgress += 1;
            GAMELOADER_FlushProgress(szText, *pnProgress, GAMELOADER_PROGRESS_MAX);
            *pnProgress += 1;
        }
    }
}

/* 0x1ecfac size 4 */
void SOUNDSYSTEM_Destroy(void)
{
}

/* 0x1ecfb0 size 88 */
int SOUNDSYSTEM_GetVolume(void)
{
    intptr_t nVolume = 0;

    CS_mdaSoundGetVolume(g_sndFx[0], &nVolume);
    return (int)nVolume;
}

/* 0x1ed008 size 4 */
void SOUNDSYSTEM_SetVolume(int nVolume)
{
    (void)nVolume;
}

/* 0x1ed00c size 88. The original calls CS_mdaSoundSetVolume with the address
 * of the result, a bug (nothing calls this function); read the volume. */
int SOUNDSYSTEM_GetVolumeBGM(void)
{
    intptr_t nVolume = 0;

    CS_mdaSoundGetVolume(g_sndBGM, &nVolume);
    return (int)nVolume;
}

/* 0x1ed064 size 20 */
void SOUNDSYSTEM_SetVolumeBGM(int nVolume)
{
    CS_mdaSoundSetVolume(g_sndBGM, nVolume);
}

/* 0x1ed078 size 8 */
int SOUNDSYSTEM_IsPlayable(void)
{
    return 1;
}

/* 0x1ed080 size 4 */
void SOUNDSYSTEM_PlayDirect(void)
{
}

/* 0x1ed084 size 4 */
void SOUNDSYSTEM_PlayEx(void)
{
}

/* 0x1ed088 size 4 */
void SOUNDSYSTEM_PlayWithVolume(void)
{
    APPINFO_GetVolume();
}

/* 0x1ed08c size 84 */
void SOUNDSYSTEM_Play(int nEffect)
{
    if (!APPINFO_GetVolume())
        return;
    if (nEffect < 0 || nEffect >= SOUND_EFFECT_COUNT) /* not checked originally */
        return;
    CS_mdaSoundPlay(g_sndFx[nEffect], 0);
    CS_mdaSoundSetVolume(g_sndFx[nEffect], 100);
}

/* 0x1ed0e0 size 156 */
void SOUNDSYSTEM_PlayBGM_Ambient(int nEffect)
{
    if (!APPINFO_GetVolume() || nEffect == -1 || nEffect == 0xff)
        return;
    if (g_sndBGMAmbient >= 0)
        CS_mdaSoundStop(g_sndFx[g_sndBGMAmbient]);
    if (nEffect < 0 || nEffect >= SOUND_EFFECT_COUNT) { /* not checked originally */
        g_sndBGMAmbient = -1;
        return;
    }
    g_sndBGMAmbient = nEffect;
    SOUNDSYSTEM_Play(nEffect);
}

/* 0x1ed17c size 408: music (+4) and ambience (+5) of the current map */
void SOUNDSYSTEM_Play_BGM_AMBIENT_CURRENT(void)
{
    const uint8_t *pMapInfo;

    if (!APPINFO_GetVolume()) {
        SOUNDSYSTEM_Pause();
        return;
    }
    pMapInfo = MAPINFOBASE_pData + MAP_nID * MAPINFOBASE_nRecordSize;
    SOUNDSYSTEM_PlayBGM_Ambient(MEM_ReadUint8(pMapInfo + 5));
    SOUNDSYSTEM_PlayBGM_IPHONE(MEM_ReadUint8(pMapInfo + 4));
}

/* 0x1ed314 size 368 */
void SOUNDSYSTEM_PlayBGM_IPHONE(int nBGM)
{
    char szPath[512];

    if (!APPINFO_GetVolume() || nBGM < 0 || nBGM >= SOUNDBGMBASE_nRecordCount ||
        g_curBGMIndex == nBGM)
        return;
    if (g_curBGMIndex != -1) {
        CS_mdaSoundStop(g_sndBGM);
        CS_mdaSoundDestroy(g_sndBGM);
    }
    CS_knlSprintk(szPath, "SOUND/BGM/%s",
                  MEMORYTEXT_GetText_E(
                      MEM_ReadUint16(SOUNDBGMBASE_pData + nBGM * SOUNDBGMBASE_nRecordSize)));
    CS_mdaSoundCreate(&g_sndBGM, szPath, 0, 0, 1);
    CS_mdaSoundPrepare(g_sndBGM);
    CS_mdaSoundPlay(g_sndBGM, 1);
    CS_mdaSoundSetVolume(g_sndBGM, 100);
    g_curBGMIndex = nBGM;
}

/* 0x1ed484 size 4 */
void SOUNDSYSTEM_PlayBGM(void)
{
}

/* 0x1ed488 size 72 */
void SOUNDSYSTEM_StopBGM(void)
{
    if (g_curBGMIndex < 0)
        return;
    CS_mdaSoundStop(g_sndBGM);
    CS_mdaSoundDestroy(g_sndBGM);
    g_curBGMIndex = -1;
}

/* 0x1ed4d0 size 64 */
void SOUNDSYSTEM_StopAmbient(void)
{
    if (g_sndBGMAmbient < 0)
        return;
    CS_mdaSoundStop(g_sndFx[g_sndBGMAmbient]);
    g_sndBGMAmbient = -1;
}

/* 0x1ed510 size 72 */
void SOUNDSYSTEM_Stop(void)
{
    SOUNDSYSTEM_bPlay = 0;
    SOUNDPLAYER_Stop(&SOUNDSYSTEM_Player);
}

/* 0x1ed558 size 124 */
void SOUNDSYSTEM_StopAll(void)
{
    SOUNDSYSTEM_StopBGM();
    SOUNDSYSTEM_StopAmbient();
    SOUNDSYSTEM_bBGM = 0;
}

/* 0x1ed5d4 size 112 */
void SOUNDSYSTEM_Pause(void)
{
    SOUNDSYSTEM_StopBGM();
    SOUNDSYSTEM_StopAmbient();
}

/* 0x1ed644 size 4 */
void SOUNDSYSTEM_Resume(void)
{
    SOUNDSYSTEM_Play_BGM_AMBIENT_CURRENT();
}

/* 0x1ed648 size 132: clip status callback; 3 = finished */
void SOUNDSYSTEM_CallBack(intptr_t nClip, int nStatus)
{
    (void)nClip;
    if (nStatus == 3)
        SOUNDSYSTEM_CallBackEnd();
}

/* 0x1ed6cc size 124 */
void SOUNDSYSTEM_CallBackEnd(void)
{
    SOUNDSYSTEM_bPlay = 0;
    if (SOUNDSYSTEM_bLoop)
        return;
    if (SOUNDSYSTEM_bBGM) {
        if (SOUNDSYSTEM_nPlayID != SOUNDSYSTEM_nBGMID)
            SOUNDSYSTEM_nWaitFrame = 20;
    } else if (SOUNDSYSTEM_bReserved) {
        SOUNDSYSTEM_bReserved = 0;
    }
}

/* 0x1ed748 size 144: once per frame; starts the wanted music when the wait is
 * over, then nWaitFrame = -1 (nothing to do) */
void SOUNDSYSTEM_Process(void)
{
    if (GAMESTATE_nState == 1 || !SOUNDSYSTEM_bBGM)
        return;
    if (SOUNDSYSTEM_nWaitFrame >= 1) {
        SOUNDSYSTEM_nWaitFrame--;
    } else if (SOUNDSYSTEM_nWaitFrame == 0) {
        if (STATE_nState == STATE_MAINMENU)
            SOUNDSYSTEM_PlayBGM_IPHONE(SOUND_BGM_TITLE);
        else if (STATE_nState == STATE_GAME)
            SOUNDSYSTEM_Play_BGM_AMBIENT_CURRENT();
        SOUNDSYSTEM_nWaitFrame = -1;
    }
}

/* 0x1ed7d8 size 64 */
void SOUNDSYSTEM_SetReserved(int nID, int nPriority)
{
    if (SOUNDSYSTEM_bReserved && SOUNDSYSTEM_nReservedPriority > nPriority)
        return;
    SOUNDSYSTEM_bReserved = 1;
    SOUNDSYSTEM_nReservedPriority = (signed char)nPriority;
    SOUNDSYSTEM_nReservedID = (unsigned char)nID;
}

/* 0x1ed818 size 16 */
void SOUNDSYSTEM_ResetReserved(void)
{
    SOUNDSYSTEM_bReserved = 0;
}

/* 0x1ed828 size 24: the reserved id (SOUNDSYSTEM_nReservedID) is not played */
void SOUNDSYSTEM_PlayReserved(void)
{
    (void)SOUNDSYSTEM_nReservedID;
    if (SOUNDSYSTEM_bReserved)
        SOUNDSYSTEM_bReserved = 0;
}

/* 0x1ed840 size 12: option level 0..5 -> 0..100 */
int SOUNDSYSTEM_GetVolumeValue(int nLevel)
{
    return nLevel * 20;
}

/* 0x1edad0 size 248: sample sounds of the options menu */
void SOUNDSYSTEM_PlayTestSound(void)
{
    switch (APPINFO_GetSound()) {
    case 0:
        SOUNDSYSTEM_Play(85);
        break;
    case 1:
        SOUNDSYSTEM_Play(20);
        break;
    case 2:
        SOUNDSYSTEM_Play(20);
        SOUNDSYSTEM_SetReserved(85, 0);
        break;
    default:
        break;
    }
}

/* ---- SOUNDPLAY ----------------------------------------------------------- */

/* 0x1ed84c size 8 */
void SOUNDPLAY_MainMenu(void)
{
    SOUNDSYSTEM_PlayBGM_IPHONE(SOUND_BGM_TITLE);
}

/* PORT: new. The original plays the sound at every tick of every burning or
 * poisoned monster, so after a Firestorm it goes on for ten seconds and with
 * several of them all the time. Now it is heard when the burning begins, and
 * again only after nothing has burnt for a while. */
void SOUNDPLAY_TickDamage(void)
{
    enum { QUIET_FRAMES = 45 }; /* the ticks are up to 30 frames apart */
    static int64_t s_nLastFrame = -QUIET_FRAMES;

    if (g_nGlobalFrame - s_nLastFrame >= QUIET_FRAMES)
        SOUNDSYSTEM_Play(SOUND_TICK_DAMAGE);
    s_nLastFrame = g_nGlobalFrame;
}

/* The monster's sound set, MONDATABASE +4. */
static int SOUNDPLAY_GetMonsterSoundType(const CHAR *pMonster)
{
    return MONDATABASE_GET(pMonster->nID)->nSoundType;
}

/* 0x1ed854 size 168: effects 95, 97, ... */
void SOUNDPLAY_MonsterAttack(const CHAR *pMonster)
{
    int nSoundType = SOUNDPLAY_GetMonsterSoundType(pMonster);

    if (nSoundType <= 32 && pMonster->nType == CHAR_TYPE_MONSTER)
        SOUNDSYSTEM_Play(95 + nSoundType * 2);
}

/* 0x1ed8fc size 468: effects 96, 98, ... */
void SOUNDPLAY_MonsterDeath(const CHAR *pMonster)
{
    int nSoundType = SOUNDPLAY_GetMonsterSoundType(pMonster);
    int nEffect;

    if (nSoundType <= 32) {
        nEffect = 96 + nSoundType * 2;
    } else if (nSoundType == 33) {
        if (pMonster->nID > 2)
            return;
        nEffect = 21 + pMonster->nID;
    } else {
        return;
    }
    if (pMonster->nType == CHAR_TYPE_MONSTER && pMonster->nLife < 1)
        SOUNDSYSTEM_Play(nEffect);
}
