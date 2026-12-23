/* menustateutil.h - MENUSTATEUTIL_*: a point that moves along a line in a number
 * of steps. */
#ifndef INOTIA_GAME_CORE_MENUSTATEUTIL_H
#define INOTIA_GAME_CORE_MENUSTATEUTIL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SIMPLEMOVE { /* 0x58 bytes; name and field names invented */
    int64_t  nEndX;         /* 0x00 */
    int64_t  nEndY;         /* 0x08 */
    int64_t  nStartX;       /* 0x10 */
    int64_t  nStartY;       /* 0x18 */
    int64_t  nX;            /* 0x20 where the point is now */
    int64_t  nY;            /* 0x28 */
    int64_t  nStepX;        /* 0x30 in 1/1024 */
    int64_t  nStepY;        /* 0x38 */
    uint64_t nStep;         /* 0x40 steps done */
    uint64_t nStepMax;      /* 0x48 */
    void   (*fpEnd)(void);  /* 0x50 called with the last step */
} SIMPLEMOVE;

void MENUSTATEUTIL_SetSimpleMoveType(SIMPLEMOVE *pMove, int nStartX, int nStartY, int nEndX,
                                     int nEndY, int nStepMax, int bCallEnd);
void MENUSTATEUTIL_SetSimpleMoveTypeEndProc(SIMPLEMOVE *pMove, void (*fpEnd)(void));
int64_t MENUSTATEUTIL_ProcessSimpleMoveType(SIMPLEMOVE *pMove); /* 0: already there */

#ifdef __cplusplus
}
#endif
#endif
