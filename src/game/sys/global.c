/* GLOBAL: the parameters of the event being handled, kept for text input. */
#include "game/sys/global.h"

static EVENT_PARAM g_sGlobalPointer;

/* 0x14b164 size 12 */
EVENT_PARAM *GLOBAL_GetPointer(void)
{
    return &g_sGlobalPointer;
}

/* 0x14b170 size 28: the type is ignored */
void GLOBAL_SetPointer(const int *pnType, const EVENT_PARAM *pParam)
{
    (void)pnType;
    g_sGlobalPointer = *pParam;
}
