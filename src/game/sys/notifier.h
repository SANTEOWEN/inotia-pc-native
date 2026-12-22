/* notifier.h - NOTIFIER: calls a function some frames later. There are
 * three clocks (nKind): 1 runs while the game is played, 2 with the frames of
 * the applet. */
#ifndef INOTIA_GAME_SYS_NOTIFIER_H
#define INOTIA_GAME_SYS_NOTIFIER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct NOTIFIER;
typedef void (*NOTIFIER_PROC)(struct NOTIFIER *pNotifier);

typedef struct NOTIFIER {
    uint8_t       nKind;
    int32_t       nTime;   /* +4 value of the clock when it is due, -1: free */
    void         *pParam;  /* +8 */
    NOTIFIER_PROC pfnProc; /* +0x10 */
    uint8_t       bIdle;   /* +0x18 not waiting (free, or made by NOTIFIER_Create and not added) */
} NOTIFIER;

extern NOTIFIER *g_pNotifierPool;
extern int       g_nNotifierPoolSize;    /* entries in use */
extern int       g_nNotifierPoolMaxSize; /* grows by 64 */
extern int       g_nNotifierPoolIndex;   /* where the search for a free one starts */
extern int64_t   g_nNotifierTimeCounterList[3];

void      NOTIFIER_CheckCapacity(int nCount);
NOTIFIER *NOTIFIER_GetSlot(void);
NOTIFIER *NOTIFIER_Create(int nKind, int nDelay, NOTIFIER_PROC pfnProc, void *pParam);
void      NOTIFIER_AddTail(NOTIFIER *pNotifier);
void      NOTIFIER_Remove(NOTIFIER *pNotifier);
int       NOTIFIER_Process(int nKind); /* one tick of the clock; how many were waiting */
int       NOTIFIER_IsEmpty(void);
void      NOTIFIER_RemoveAll(int nKind);
void      NOTIFIER_Destroy(void);
NOTIFIER *NOTIFIER_Add(int nKind, int nDelay, NOTIFIER_PROC pfnProc, void *pParam); /* nDelay 0: at the next tick */

#ifdef __cplusplus
}
#endif
#endif
