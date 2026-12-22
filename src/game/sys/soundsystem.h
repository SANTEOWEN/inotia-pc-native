/* SOUNDSYSTEM, SOUNDPLAY, SOUNDPLAYER: effects, background music, ambience.
 *
 * All effects are created at load time; one music track is streamed at a
 * time. The SOUNDPLAYER clip player is a leftover of the phone version. */
#ifndef INOTIA_GAME_SYS_SOUNDSYSTEM_H
#define INOTIA_GAME_SYS_SOUNDSYSTEM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SOUND_EFFECT_COUNT 169 /* rows of SOUNDEFFECTBASE */
#define SOUND_BGM_TITLE 8      /* row of SOUNDBGMBASE */

/* A clip resource for the leftover player (layout from SOUNDPLAYER_Play). */
typedef struct SOUNDCLIP {
    intptr_t nSize;
    const void *pData;
} SOUNDCLIP;

typedef struct SOUNDPLAYER {
    intptr_t nClip;   /* +0x00 */
    int nVolume;      /* +0x08: 0..100 */
    void *pCallback;  /* +0x10 */
} SOUNDPLAYER;

void SOUNDPLAYER_Initialize(SOUNDPLAYER *pPlayer);
void SOUNDPLAYER_SetVolume(SOUNDPLAYER *pPlayer, unsigned nVolume);
void SOUNDPLAYER_PlayDirect(SOUNDPLAYER *pPlayer);
void SOUNDPLAYER_Play(SOUNDPLAYER *pPlayer, const SOUNDCLIP *pClip);
void SOUNDPLAYER_Stop(SOUNDPLAYER *pPlayer);

extern unsigned char SOUNDSYSTEM_bBGM; /* music wanted; started by Process */
extern signed char SOUNDSYSTEM_nWaitFrame;

void SOUNDSYSTEMPorting_SetBGM(int nWaitFrame);
extern unsigned char SOUNDSYSTEM_nBGMID; /* what SOUNDSYSTEM_SetBGM asked for */
void SOUNDSYSTEM_SetBGM(int nBGM, int nWaitFrame);
void SOUNDSYSTEM_ResetBGM(void);
void SOUNDSYSTEM_SetPlay(int nID);
void SOUNDSYSTEM_ResetPlay(void);
void SOUNDSYSTEM_Initialize(void);
void SOUNDSYSTEM_RemoveKeyTone(void);
void SOUNDSYSTEM_RestoreKeyTone(void);
void SOUNDSYSTEM_Create(int *pnProgress);
void SOUNDSYSTEM_Destroy(void);
int  SOUNDSYSTEM_GetVolume(void);
void SOUNDSYSTEM_SetVolume(int nVolume);
int  SOUNDSYSTEM_GetVolumeBGM(void);
void SOUNDSYSTEM_SetVolumeBGM(int nVolume);
int  SOUNDSYSTEM_IsPlayable(void);
void SOUNDSYSTEM_PlayDirect(void);
void SOUNDSYSTEM_PlayEx(void);
void SOUNDSYSTEM_PlayWithVolume(void);
void SOUNDSYSTEM_Play(int nEffect);
void SOUNDSYSTEM_PlayBGM_Ambient(int nEffect);
void SOUNDSYSTEM_Play_BGM_AMBIENT_CURRENT(void);
void SOUNDSYSTEM_PlayBGM_IPHONE(int nBGM);
void SOUNDSYSTEM_PlayBGM(void);
void SOUNDSYSTEM_StopBGM(void);
void SOUNDSYSTEM_StopAmbient(void);
void SOUNDSYSTEM_Stop(void);
void SOUNDSYSTEM_StopAll(void);
void SOUNDSYSTEM_Pause(void);
void SOUNDSYSTEM_Resume(void);
void SOUNDSYSTEM_CallBack(intptr_t nClip, int nStatus);
void SOUNDSYSTEM_CallBackEnd(void);
void SOUNDSYSTEM_Process(void);
void SOUNDSYSTEM_SetReserved(int nID, int nPriority);
void SOUNDSYSTEM_ResetReserved(void);
void SOUNDSYSTEM_PlayReserved(void);
int  SOUNDSYSTEM_GetVolumeValue(int nLevel);
void SOUNDSYSTEM_PlayTestSound(void);

void SOUNDPLAY_MainMenu(void);
/* The two below take the monster's CHAR; only the fields they read are known. */
typedef struct SOUNDPLAY_MONSTER {
    uint8_t unk_0[9];
    uint8_t nType;        /* +0x009: 1 = monster */
    uint16_t nMonsterID;  /* +0x00a: row of MONDATABASE */
    uint8_t unk_c[0x1e4];
    int nHP;              /* +0x1f0 */
} SOUNDPLAY_MONSTER;
void SOUNDPLAY_MonsterAttack(const SOUNDPLAY_MONSTER *pMonster);
void SOUNDPLAY_MonsterDeath(const SOUNDPLAY_MONSTER *pMonster);

#ifdef __cplusplus
}
#endif
#endif
