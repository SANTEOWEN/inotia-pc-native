/* CHECKTIME: wall clock of the current frame and the next frames at which
 * timed game effects run. */
#ifndef INOTIA_GAME_SYS_CHECKTIME_H
#define INOTIA_GAME_SYS_CHECKTIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int64_t CHECKTIME_nUnitTick;      /* 0x2ead70, in g_nGlobalFrame */
extern int64_t CHECKTIME_nLifeTick;      /* 0x2ead78, in g_nGlobalCoolTimeCount */
extern int64_t CHECKTIME_nPotionTick;    /* 0x2ead80 */
extern int64_t CHECKTIME_nBuffItemTick;  /* 0x2ead88 */
extern int64_t CHECKTIME_nSiegeItemTick; /* 0x2ead90 */
extern int64_t CHECKTIME_nFreeWillTick;  /* 0x2ead98 */
extern int64_t CHECKTIME_nCurrentTime;   /* 0x2eada0: ms, set by MainProcess */
extern int64_t CHECKTIME_nLastInputTime; /* 0x2eada8: ms */

void CHECKTIME_Initialize(void);

#ifdef __cplusplus
}
#endif
#endif
