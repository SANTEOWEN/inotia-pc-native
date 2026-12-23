/* menustateutil.c - see menustateutil.h. */
#include "game/core/menustateutil.h"

#include <stddef.h>

/* 0x1f72bc size 180. bCallEnd: a move that is still going gets its end call first. */
void MENUSTATEUTIL_SetSimpleMoveType(SIMPLEMOVE *pMove, int nStartX, int nStartY, int nEndX,
                                     int nEndY, int nStepMax, int bCallEnd)
{
    if (bCallEnd && pMove->fpEnd != NULL) {
        pMove->fpEnd();
    }
    pMove->nStartX = nStartX;
    pMove->nStartY = nStartY;
    pMove->nX = nStartX;
    pMove->nY = nStartY;
    pMove->nEndX = nEndX;
    pMove->nEndY = nEndY;
    pMove->nStepX = nStepMax > 0 ? (nEndX - nStartX) * 1024 / nStepMax : 0;
    pMove->nStepY = nStepMax > 0 ? (nEndY - nStartY) * 1024 / nStepMax : 0;
    pMove->nStep = 0;
    pMove->nStepMax = (uint64_t)(int64_t)nStepMax;
    pMove->fpEnd = NULL;
}

/* 0x1f744c size 8 */
void MENUSTATEUTIL_SetSimpleMoveTypeEndProc(SIMPLEMOVE *pMove, void (*fpEnd)(void))
{
    pMove->fpEnd = fpEnd;
}

/* 0x1f7454 size 108. Because the step is rounded the point can stop one pixel
 * short of the end, as in the original. */
int64_t MENUSTATEUTIL_ProcessSimpleMoveType(SIMPLEMOVE *pMove)
{
    if (pMove->nStep >= pMove->nStepMax) {
        return 0;
    }
    pMove->nStep++;
    pMove->nX = pMove->nStartX + (pMove->nStepX * (int)pMove->nStep >> 10);
    pMove->nY = pMove->nStartY + (pMove->nStepY * (int)pMove->nStep >> 10);
    if (pMove->nStep >= pMove->nStepMax && pMove->fpEnd != NULL) {
        pMove->fpEnd();
    }
    return 1;
}
