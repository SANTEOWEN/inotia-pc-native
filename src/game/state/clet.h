/* The Clet: staged start-up, the frame loop, events, pause and resume. The
 * CS side of it (startClet and friends) is src/platform/cs/cs_kernel.c. */
#ifndef INOTIA_GAME_STATE_CLET_H
#define INOTIA_GAME_STATE_CLET_H

#include <stdint.h>

#include "game/sys/global.h"
#include "platform/cs/cs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Clet event types (names invented) */
enum {
    EVENT_KEY_PRESS = 2,       /* p1: Android key code */
    EVENT_KEY_RELEASE = 3,
    EVENT_POINTER_PRESS = 23,  /* p1: x << 16 | y on a 480x320 screen */
    EVENT_POINTER_RELEASE = 24,
    EVENT_POINTER_MOVE = 25,
    EVENT_POINTER_26 = 26,
    EVENT_MOTION = 0x100,      /* p1: axis, p2: value * 1000 */
    EVENT_PAUSE = 0x4001,
    EVENT_RESUME = 0x4002
};

extern int64_t g_nGlobalFrame;         /* 0x305fd8: frames since start */
extern int64_t g_nGlobalCoolTimeCount; /* 0x305fe0: frames of play time */
extern EVENT_PARAM g_Pointer;          /* 0x2ea950: last pointer position, UI pixels */
extern void (*callback)(void *pParam); /* 0x2ea930: run once by the next frame */

typedef struct MAINTHREADDATA {
    const char *pData;
    int32_t     nSize;
} MAINTHREADDATA;
void PushMainThreadEvent(void (*fpEvent)(void *pParam), const MAINTHREADDATA *pData);

/* cs_kernel.c */
extern CS_Timer g_MainTimer;
extern CS_Timer g_StartTimer;
extern int64_t g_StartCletCnt;
extern int g_nPauseResumeFlag;
void DelegateCall_startClet(void);

void StartCletProcess(CS_Timer *pTimer, void *pParam);
void paintClet(void);
void MainProcess(CS_Timer *pTimer, void *pParam);
void handleCletEventImpl(int nType, intptr_t nParam1, intptr_t nParam2);
void handleCletEventOriginal2Device(int nType, unsigned nParam1, int nParam2);
void ProcessPause(int *pnPauseResumeFlag);
void ProcessResume(int *pnPauseResumeFlag);
void installtimerset(void);   /* 1 ms frames while installing and loading */
void installtimerunset(void); /* back to 10 ms */
void GAME_Destory(void);

void UIPlay_CreateMiniMapMemory(void);
void UIPlay_DestroyMiniMapMemory(void);

#ifdef __cplusplus
}
#endif
#endif
