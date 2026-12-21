/* tm.c - the timer list behind CS_knlDefTimer/SetTimer/UnsetTimer.
 *
 * One node per armed CS_Timer. TM_Run (called every tick from the main loop,
 * as nativeProcess did) fires every armed timer whose deadline has passed,
 * disarms it before the callback (callbacks re-arm themselves with
 * CS_knlSetTimer) and keeps the overshoot (elapsed mod interval) so periodic
 * timers do not drift. Disarmed nodes are freed during the walk. */
#include "cs_internal.h"

#include <stdlib.h>

typedef struct TM_Node {
    CS_Timer *timer;        /* +0x00 */
    void     *param;        /* +0x08 */
    uint8_t   armed;        /* +0x10 */
    int64_t   deadline;     /* +0x18 ms */
    int64_t   overshoot;    /* +0x20 ms carried into the next deadline */
    struct TM_Node *next;   /* +0x28 */
} TM_Node;

static TM_Node *__timerListHead;
int64_t gCurFrameTime;

int TM_Initialize(void)
{
    __timerListHead = NULL;
    return 0;
}

void TM_Uninitialize(void)
{
    TM_Node *n = __timerListHead;
    while (n) {
        TM_Node *next = n->next;
        free(n);
        n = next;
    }
    __timerListHead = NULL;
}

void TM_Define(CS_Timer *timer, CS_TimerCB cb)
{
    timer->interval = 0;
    timer->reserved1 = 0;
    timer->reserved2 = 0;
    timer->callback = cb;
}

/* Returns -5 if the timer is already armed (the original keeps the new
 * interval/param but reports the double arm). */
int TM_Set(CS_Timer *timer, int64_t interval_ms, void *param)
{
    TM_Node *last = NULL;
    for (TM_Node *n = __timerListHead; n; n = n->next) {
        last = n;
        if (n->timer != timer) continue;
        timer->interval = interval_ms;
        n->param = param;
        n->deadline = gCurFrameTime + interval_ms;
        n->overshoot = 0;
        if (n->armed == 1) return -5;
        if (n->armed == 0) { n->armed = 1; return 0; }
    }
    timer->interval = interval_ms;
    TM_Node *n = (TM_Node *)malloc(sizeof *n);
    if (!n) return CS_E_ERROR;
    n->timer = timer;
    n->param = param;
    n->armed = 1;
    n->deadline = CS_knlCurrentTime() + interval_ms;
    n->overshoot = 0;
    n->next = NULL;
    if (last) last->next = n; else __timerListHead = n;
    return 0;
}

void TM_Unset(CS_Timer *timer)
{
    for (TM_Node *n = __timerListHead; n; n = n->next) {
        if (n->timer == timer) { n->armed = 0; return; }
    }
}

void TM_Run(void)
{
    TM_Node *prev = NULL;
    TM_Node *n = __timerListHead;
    while (n) {
        gCurFrameTime = CS_knlCurrentTime();
        int64_t late = gCurFrameTime - n->deadline + n->overshoot;
        if (late >= 0 && n->armed == 1) {
            CS_Timer *t = n->timer;
            n->armed = 0;
            if (t->callback) t->callback(t, n->param);
            n->overshoot = t->interval != 0 ? late % t->interval : 0;
        }
        TM_Node *next = n->next;
        if (n->armed == 0) {
            if (prev) prev->next = next; else __timerListHead = next;
            free(n);
        } else {
            prev = n;
        }
        n = next;
    }
}
