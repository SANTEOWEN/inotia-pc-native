/* CHECKTIME: wall clock of the current frame and the timed effects. */
#include "game/sys/checktime.h"

#include "game/state/clet.h"

int64_t CHECKTIME_nUnitTick;
int64_t CHECKTIME_nLifeTick;
int64_t CHECKTIME_nPotionTick;
int64_t CHECKTIME_nBuffItemTick;
int64_t CHECKTIME_nSiegeItemTick;
int64_t CHECKTIME_nFreeWillTick;
int64_t CHECKTIME_nCurrentTime;
int64_t CHECKTIME_nLastInputTime;

/* 0x1a7ce4 size 132 */
void CHECKTIME_Initialize(void)
{
    CHECKTIME_nUnitTick = g_nGlobalFrame + 15;
    CHECKTIME_nLifeTick = g_nGlobalCoolTimeCount + 30;
    CHECKTIME_nPotionTick = 0;
    CHECKTIME_nBuffItemTick = 0;
    CHECKTIME_nSiegeItemTick = 0;
    CHECKTIME_nFreeWillTick = 0;
    CHECKTIME_nLastInputTime = CHECKTIME_nCurrentTime;
}
