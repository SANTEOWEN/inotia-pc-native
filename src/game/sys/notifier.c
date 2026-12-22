/* notifier.c - NOTIFIER: calls a function some frames later. */
#include "game/sys/notifier.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"

#define NOTIFIER_GROW 64

NOTIFIER *g_pNotifierPool;
int       g_nNotifierPoolSize;
int       g_nNotifierPoolMaxSize;
int       g_nNotifierPoolIndex;
int64_t   g_nNotifierTimeCounterList[3];

/* 0x001d20f4 size 264 : makes room for nCount more */
void NOTIFIER_CheckCapacity(int nCount)
{
    while (g_nNotifierPoolMaxSize - nCount < g_nNotifierPoolSize) {
        int nMax = g_nNotifierPoolMaxSize + NOTIFIER_GROW;
        NOTIFIER *pPool = MEM_Malloc((size_t)nMax * sizeof *pPool);

        if (pPool == NULL) {
            return; /* PORT: the original tries for ever */
        }
        if (g_pNotifierPool != NULL) {
            memcpy(pPool, g_pNotifierPool, (size_t)g_nNotifierPoolMaxSize * sizeof *pPool);
            MEM_Free(g_pNotifierPool);
        }
        for (int i = g_nNotifierPoolMaxSize; i < nMax; i++) {
            memset(&pPool[i], 0, sizeof pPool[i]);
            pPool[i].nTime = -1;
            pPool[i].bIdle = 1;
        }
        g_pNotifierPool = pPool;
        g_nNotifierPoolMaxSize = nMax;
    }
}

/* 0x001d21fc size 196 */
NOTIFIER *NOTIFIER_GetSlot(void)
{
    NOTIFIER_CheckCapacity(1);
    for (int i = 0; i < g_nNotifierPoolMaxSize; i++) {
        NOTIFIER *pNotifier = &g_pNotifierPool[g_nNotifierPoolIndex];

        g_nNotifierPoolIndex = (g_nNotifierPoolIndex + 1) % g_nNotifierPoolMaxSize;
        if (pNotifier->nTime < 0) {
            g_nNotifierPoolSize++;
            return pNotifier;
        }
    }
    return NULL;
}

/* 0x001d22c0 size 256 */
NOTIFIER *NOTIFIER_Create(int nKind, int nDelay, NOTIFIER_PROC pfnProc, void *pParam)
{
    NOTIFIER *pNotifier = NOTIFIER_GetSlot();

    if (pNotifier != NULL) {
        pNotifier->nKind = (uint8_t)nKind;
        pNotifier->nTime = (int32_t)g_nNotifierTimeCounterList[nKind] + nDelay;
        pNotifier->pfnProc = pfnProc;
        pNotifier->pParam = pParam;
    }
    return pNotifier;
}

/* 0x001d23c0 size 12 */
void NOTIFIER_AddTail(NOTIFIER *pNotifier)
{
    if (pNotifier != NULL) {
        pNotifier->bIdle = 0;
    }
}

/* 0x001d23cc size 44 */
void NOTIFIER_Remove(NOTIFIER *pNotifier)
{
    if (pNotifier != NULL) {
        pNotifier->nTime = -1;
        pNotifier->bIdle = 1;
        g_nNotifierPoolSize--;
    }
}

/* 0x001d23f8 size 296 : the clock stands still while nothing is waiting */
int NOTIFIER_Process(int nKind)
{
    int nWaiting = 0;

    if (g_nNotifierPoolSize == 0) {
        return 0;
    }
    for (int i = 0; i < g_nNotifierPoolMaxSize; i++) {
        NOTIFIER *pNotifier = &g_pNotifierPool[i];

        if (pNotifier->bIdle || pNotifier->nKind != nKind) {
            continue;
        }
        nWaiting++;
        if (pNotifier->nTime == g_nNotifierTimeCounterList[nKind]) {
            if (pNotifier->pfnProc != NULL) {
                pNotifier->pfnProc(pNotifier);
            }
            /* PORT: looked up again, the function may have made the pool grow */
            NOTIFIER_Remove(&g_pNotifierPool[i]);
        }
    }
    g_nNotifierTimeCounterList[nKind]++;
    return nWaiting;
}

/* 0x001d2520 size 24 */
int NOTIFIER_IsEmpty(void)
{
    return g_nNotifierPoolSize == 0;
}

/* 0x001d2538 size 116 */
void NOTIFIER_RemoveAll(int nKind)
{
    for (int i = 0; i < g_nNotifierPoolMaxSize; i++) {
        /* PORT: the original counts free entries of this kind down again as well, after
         * which the pool never is empty and items could not be picked up */
        if (g_pNotifierPool[i].nKind == nKind && g_pNotifierPool[i].nTime >= 0) {
            NOTIFIER_Remove(&g_pNotifierPool[i]);
        }
    }
}

/* 0x001d25ac size 84 */
void NOTIFIER_Destroy(void)
{
    MEM_Free(g_pNotifierPool);
    g_pNotifierPool = NULL;
    g_nNotifierPoolSize = 0;
    g_nNotifierPoolMaxSize = 0;
    g_nNotifierPoolIndex = 0;
}

/* 0x001d2600 size 264 */
NOTIFIER *NOTIFIER_Add(int nKind, int nDelay, NOTIFIER_PROC pfnProc, void *pParam)
{
    NOTIFIER *pNotifier = NOTIFIER_Create(nKind, nDelay, pfnProc, pParam);

    NOTIFIER_AddTail(pNotifier);
    return pNotifier;
}
