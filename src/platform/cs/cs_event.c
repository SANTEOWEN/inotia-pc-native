/* cs_event.c - the CEventHandler input ring and its native consumer.
 *
 * Android shared two direct ByteBuffers between Java and native
 * (nativeEventHandlerInitialize(mgr, queue, 8, 256)): `mgr` holds the write
 * and read indices (two 64-bit values) and `queue` 256 records of 8 bytes in
 * Java (big-endian) byte order: s16 type, s16 p1, s16 p2, u8 p3, u8 p4.
 * Java's touch listener and key handlers were the producers; jProcessEvent
 * (run by nativeProcess on the GL thread) drains the ring and dispatches each
 * record through handleCletEvent_Wrapper/_MV/_CS by jWD_GetEventType().
 *
 * On PC the producer is the SDL input translation in main.c
 * (jEventQueuePush), so the record format and the consumer stay as they were. */
#include "cs_internal.h"
#include "cs_extern.h"

#include <SDL.h>
#include <string.h>

#define EVENT_RECORD_SIZE 8
#define EVENT_RECORD_COUNT 256

typedef struct {
    int64_t write_index;
    int64_t read_index;
} EventRingManager;

static EventRingManager g_eventMgr;                        /* DAT_00338cb0 */
static unsigned char g_eventQueue[EVENT_RECORD_SIZE * EVENT_RECORD_COUNT]; /* DAT_00338cb8 */
static SDL_mutex *g_eventLock;                             /* DAT_00338c70 */

/* Touch state kept by the dispatchers: pointer count of the last touch
 * record and the last drag position (for the relative drag event). */
static int g_touchCount;    /* DAT_00338ccc */
static int g_lastTouchX;    /* DAT_00338cd0 */
static int g_lastTouchY;    /* DAT_00338cd4 */

static void lock(void)
{
    if (!g_eventLock) g_eventLock = SDL_CreateMutex();
    if (g_eventLock) SDL_LockMutex(g_eventLock);
}

static void unlock(void)
{
    if (g_eventLock) SDL_UnlockMutex(g_eventLock);
}

static void put_be16(unsigned char *p, int v)
{
    p[0] = (unsigned char)((unsigned)v >> 8);
    p[1] = (unsigned char)v;
}

static int get_be16(const unsigned char *p) { return (int16_t)(p[0] << 8 | p[1]); }

/* CEventHandler.addEvent: the Java producer. Returns 0, or -1 if the ring is
 * full (Java dropped the event too). */
int jEventQueuePush(int type, int p1, int p2, int p3, int p4)
{
    int64_t w, next;
    unsigned char *rec;

    lock();
    w = g_eventMgr.write_index;
    next = (w + 1) % EVENT_RECORD_COUNT;
    if (next == g_eventMgr.read_index) {
        unlock();
        return -1;
    }
    rec = g_eventQueue + w * EVENT_RECORD_SIZE;
    put_be16(rec, type);
    put_be16(rec + 2, p1);
    put_be16(rec + 4, p2);
    rec[6] = (unsigned char)p3;
    rec[7] = (unsigned char)p4;
    g_eventMgr.write_index = next;
    unlock();
    return 0;
}

/* CEventHandler.nativeRemoveAll */
void jEventQueueClear(void)
{
    lock();
    g_eventMgr.read_index = g_eventMgr.write_index;
    unlock();
}

/* 0x0026eb3c size 396 */
void jProcessEvent(void)
{
    int64_t w, r;

    lock();
    w = g_eventMgr.write_index;
    r = g_eventMgr.read_index;
    while (r != w) {
        const unsigned char *rec = g_eventQueue + r * EVENT_RECORD_SIZE;
        int type = (uint16_t)get_be16(rec);
        int p1 = get_be16(rec + 2);
        int p2 = get_be16(rec + 4);
        unsigned p3 = rec[6];
        int p4 = rec[7];

        switch (jWD_GetEventType()) {
        case 0: handleCletEvent_Wrapper(type, p1, p2, p3, p4); break;
        case 1: handleCletEvent_MV(type, p1, p2, p3, p4); break;
        case 2: handleCletEvent_CS(type, p1, p2, p3, p4); break;
        default: break;
        }
        r = (r + 1) % EVENT_RECORD_COUNT;
        g_eventMgr.read_index = r;
    }
    unlock();
}

/* Game event codes (WIPI MH_* style) produced by the dispatchers. */
enum {
    CLET_KEY_PRESS = 2,
    CLET_KEY_RELEASE = 3,
    CLET_POINTER_PRESS = 0x17,
    CLET_POINTER_RELEASE = 0x18,
    CLET_POINTER_DRAG = 0x19,
    CLET_TOUCH_PRESS_XY = (int)0x80000001,
    CLET_TOUCH_DRAG_DELTA = (int)0x80000002,
    CLET_TOUCH_RELEASE_XY = (int)0x80000003,
    CLET_MULTI_PRESS = (int)0x80000004,
    CLET_MULTI_DRAG = (int)0x80000005,
    CLET_MULTI_RELEASE = (int)0x80000006
};

static intptr_t pack_xy(intptr_t x, intptr_t y) { return (intptr_t)(uint32_t)((uint32_t)x << 16 | ((uint32_t)y & 0xffff)); }

/* 0x0026eecc size 480 (event type 0, the one getWrapperData selects) */
void handleCletEvent_Wrapper(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4)
{
    intptr_t xy;

    if (type < 0x100) {
        xy = pack_xy(p1, p2);
        if (type == 1) {
            g_touchCount = p4;
            handleCletEvent(CLET_POINTER_PRESS, xy, 0);
            handleCletEvent(CLET_TOUCH_PRESS_XY, (int)p1, (int)p2);
            handleCletEvent(CLET_MULTI_PRESS, p3, xy);
            g_lastTouchY = (int)p2;
            g_lastTouchX = (int)p1;
            return;
        }
        if (type == 2) {
            g_touchCount = p4;
            if (p4 == 1) {
                handleCletEvent(CLET_POINTER_DRAG, xy, 0);
                handleCletEvent(CLET_TOUCH_DRAG_DELTA, (int)p1 - g_lastTouchX, (int)p2 - g_lastTouchY);
                g_lastTouchX = (int)p1;
                g_lastTouchY = (int)p2;
            }
            handleCletEvent(CLET_MULTI_DRAG, p3, xy);
            return;
        }
        if (type == 3) {
            g_touchCount = p4;
            handleCletEvent(CLET_POINTER_RELEASE, xy, 0);
            handleCletEvent(CLET_TOUCH_RELEASE_XY, (int)p1, (int)p2);
            handleCletEvent(CLET_MULTI_RELEASE, p3, xy);
            g_lastTouchX = 0;
            g_lastTouchY = 0;
            return;
        }
    } else if (type == 0x1000) {
        type = CLET_KEY_PRESS;
    } else if (type == 0x1001) {
        type = CLET_KEY_RELEASE;
    }
    handleCletEvent(type, p1, p2);
}

/* 0x0026ecf0 size 252 (event type 1) */
void handleCletEvent_MV(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4)
{
    if (type < 0x100) {
        int single, multi;
        if (type == 1) { single = CLET_POINTER_PRESS; multi = CLET_MULTI_PRESS; }
        else if (type == 2) { single = CLET_POINTER_DRAG; multi = CLET_MULTI_DRAG; }
        else if (type == 3) { single = CLET_POINTER_RELEASE; multi = CLET_MULTI_RELEASE; }
        else { handleCletEvent(type, p1, p2); return; }
        g_touchCount = p4;
        if (p4 != 1) handleCletEvent(multi, p3, 0);
        else handleCletEvent(single, pack_xy(p1, p2), 0);
        return;
    }
    if (type != 0x100) {
        if (type == 0x1000) type = CLET_KEY_PRESS;
        else if (type == 0x1001) type = CLET_KEY_RELEASE;
        else { handleCletEvent(type, p1, p2); return; }
        /* BACK (4) becomes the WIPI "clear" key -16. */
        if (p1 == 4) { handleCletEvent(type, -16, 0); return; }
        p2 = 0;
    }
    handleCletEvent(type, p1, p2);
}

/* 0x0026edec size 224 (event type 2) */
void handleCletEvent_CS(int type, intptr_t p1, intptr_t p2, unsigned p3, int p4)
{
    if (type < 0x100) {
        int single, multi;
        if (type == 1) { single = CLET_TOUCH_PRESS_XY; multi = CLET_MULTI_PRESS; }
        else if (type == 2) { single = CLET_TOUCH_DRAG_DELTA; multi = CLET_MULTI_DRAG; }
        else if (type == 3) { single = CLET_TOUCH_RELEASE_XY; multi = CLET_MULTI_RELEASE; }
        else { handleCletEvent(type, p1, p2); return; }
        g_touchCount = p4;
        /* The original passed nothing more for single touches (stale registers). */
        if (p4 == 1) handleCletEvent(single, 0, 0);
        else handleCletEvent(multi, p3, pack_xy(p1, p2));
        return;
    }
    if (type == 0x1000) type = CLET_KEY_PRESS;
    else if (type == 0x1001) { handleCletEvent(CLET_KEY_RELEASE, 0, 0); return; }
    handleCletEvent(type, p1, p2);
}

intptr_t jGetCurrentTouchCount(void) { return g_touchCount; }
