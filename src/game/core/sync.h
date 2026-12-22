/* sync.h - Mutex, MutexBlock, Event, Thread: the original's pthread
 * wrappers, here on src/platform/core_os. Wait results follow Win32:
 * 0 = signalled, SYNC_WAIT_TIMEOUT, SYNC_WAIT_FAILED.
 * Source: /tmp/work/decomp_raw/src/{Mutex,MutexBlock,Event__2,Thread,ThreadProc}.c. */
#ifndef INOTIA_GAME_CORE_SYNC_H
#define INOTIA_GAME_CORE_SYNC_H

#ifdef __cplusplus
#include <stdint.h>

#include "platform/core_os.h"

#define SYNC_INFINITE     0xffffffffu
#define SYNC_WAIT_TIMEOUT 0x102
#define SYNC_WAIT_FAILED  (-1)

/* Recursive mutex. */
class Mutex {
public:
    Mutex();
    virtual ~Mutex();
    int  Wait(unsigned long nTimeoutMs);  /* SYNC_INFINITE, 0 = try, else polls every 10 ms */
    bool Release();
    int  Close();
    bool isValid() const;

private:
    void reset();
    CoreOsMutex *m_pMutex;
};

/* Locks a Mutex for the lifetime of the object. */
class MutexBlock {
public:
    MutexBlock(Mutex *pMutex, unsigned long nTimeoutMs);
    virtual ~MutexBlock();

private:
    Mutex *m_pMutex;
};

/* Manual-reset event. */
class Event {
public:
    Event();
    virtual ~Event();
    int  Close();
    bool Set();
    bool Reset();
    int  Wait(unsigned long nTimeoutMs);
    bool isValid() const;

private:
    friend class Thread;
    void reset();
    CoreOsCond  *m_pCond;
    CoreOsMutex *m_pMutex;
    int          m_bSignalled;
};

/* A thread running the virtual vfunc_10 (vtable slot 2; its name is not in
 * the binary). Stop() signals the embedded event for the body to poll. */
class Thread {
public:
    Thread();
    virtual ~Thread();
    virtual void vfunc_10(void *pArg) = 0;
    virtual int  Wait(unsigned long nTimeoutMs);
    bool     Run(void *pArg);
    bool     Stop();
    int      IsRunning();
    uint64_t GetId();

protected:
    CoreOsThread *m_pThread;
    uint64_t      m_nId;
    int           m_bRunning;
    Event         m_Event;

    friend void _ThreadProc(void *pArg);
};

void _ThreadProc(void *pArg);
#endif
#endif
