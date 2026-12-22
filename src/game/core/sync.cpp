/* sync.cpp - Mutex, MutexBlock, Event, Thread on core_os.
 * Source: /tmp/work/decomp_raw/src/{Mutex,MutexBlock,Event__2,Thread,ThreadProc}.c.
 * The original kept pthread objects inline and tested "all zero" for
 * validity; here the core_os handles are pointers and NULL means invalid. */
#include "game/core/sync.h"

/* ---- Mutex --------------------------------------------------------------- */

/* 0x00265438 size 148 */
Mutex::Mutex() : m_pMutex(core_os_mutex_create()) {}

/* 0x002654e0 size 176 */
Mutex::~Mutex()
{
    Close();
}

/* 0x002654cc size 20 */
void Mutex::reset()
{
    m_pMutex = nullptr;
}

/* 0x00265644 size 108 */
bool Mutex::isValid() const
{
    return m_pMutex != nullptr;
}

/* 0x00265594 size 140 */
int Mutex::Close()
{
    if (m_pMutex != nullptr) {
        core_os_mutex_destroy(m_pMutex);
        reset();
    }
    return 1;
}

/* 0x00264ad4 size 360 */
int Mutex::Wait(unsigned long nTimeoutMs)
{
    long nLeft;

    if (!isValid())
        return SYNC_WAIT_FAILED;
    if (nTimeoutMs == SYNC_INFINITE)
        return core_os_mutex_lock(m_pMutex) == 0 ? 0 : SYNC_WAIT_FAILED;
    if (nTimeoutMs == 0) {
        int nResult = core_os_mutex_trylock(m_pMutex);

        if (nResult == 0)
            return 0;
        return nResult == CORE_OS_EBUSY ? SYNC_WAIT_TIMEOUT : SYNC_WAIT_FAILED;
    }
    for (nLeft = (long)(int)nTimeoutMs; nLeft > 0; nLeft -= 10) {
        if (core_os_mutex_trylock(m_pMutex) == 0)
            return 0;
        core_os_sleep_ms(10);
    }
    return SYNC_WAIT_TIMEOUT;
}

/* 0x00264ccc size 136 */
bool Mutex::Release()
{
    return isValid() && core_os_mutex_unlock(m_pMutex) == 0;
}

/* ---- MutexBlock ----------------------------------------------------------- */

/* 0x00264aac size 40 */
MutexBlock::MutexBlock(Mutex *pMutex, unsigned long nTimeoutMs) : m_pMutex(pMutex)
{
    m_pMutex->Wait(nTimeoutMs);
}

/* 0x00264c3c size 140 */
MutexBlock::~MutexBlock()
{
    m_pMutex->Release();
}

/* ---- Event ------------------------------------------------------------------ */

/* 0x00264d78 size 232 */
Event::Event() : m_pCond(nullptr), m_pMutex(nullptr), m_bSignalled(0)
{
    m_pCond = core_os_cond_create();
    if (m_pCond == nullptr)
        return;
    m_pMutex = core_os_mutex_create();
    if (m_pMutex == nullptr) {
        core_os_cond_destroy(m_pCond);
        reset();
    }
}

/* 0x00264e60 size 24 */
void Event::reset()
{
    m_pCond = nullptr;
    m_pMutex = nullptr;
    m_bSignalled = 0;
}

/* 0x00264e78 size 36 */
Event::~Event()
{
    Close();
}

/* 0x002650b4 size 180 */
bool Event::isValid() const
{
    return m_pCond != nullptr && m_pMutex != nullptr;
}

/* 0x00264ea0 size 256 */
int Event::Close()
{
    if (m_pMutex != nullptr)
        core_os_mutex_destroy(m_pMutex);
    if (m_pCond != nullptr)
        core_os_cond_destroy(m_pCond);
    reset();
    return 1;
}

/* 0x00264fc4 size 240 */
bool Event::Set()
{
    if (!isValid())
        return false;
    core_os_mutex_lock(m_pMutex);
    m_bSignalled = 1;
    core_os_cond_signal(m_pCond);
    core_os_mutex_unlock(m_pMutex);
    return true;
}

/* 0x00265168 size 228 */
bool Event::Reset()
{
    if (!isValid())
        return false;
    core_os_mutex_lock(m_pMutex);
    m_bSignalled = 0;
    core_os_mutex_unlock(m_pMutex);
    return true;
}

/* 0x0026524c size 492 */
int Event::Wait(unsigned long nTimeoutMs)
{
    int64_t nSec, nUsec, nNsec;
    int nResult;

    if (!isValid())
        return SYNC_WAIT_FAILED;
    core_os_mutex_lock(m_pMutex);
    if (nTimeoutMs == SYNC_INFINITE) {
        while (m_bSignalled != 1)
            core_os_cond_wait(m_pCond, m_pMutex);
        core_os_mutex_unlock(m_pMutex);
        return 0;
    }
    if (nTimeoutMs == 0) {
        int bSignalled = m_bSignalled == 1;

        core_os_mutex_unlock(m_pMutex);
        return bSignalled ? 0 : SYNC_WAIT_TIMEOUT;
    }
    core_os_gettimeofday(&nSec, &nUsec);
    nNsec = (int64_t)(nTimeoutMs % 1000) * 1000000 + nUsec * 1000;
    nSec += (int64_t)(nTimeoutMs / 1000);
    if (nNsec > 999999999) {
        nSec++;
        nNsec -= 1000000000;
    }
    do {
        if (m_bSignalled == 1) {
            core_os_mutex_unlock(m_pMutex);
            return 0;
        }
        nResult = core_os_cond_timedwait(m_pCond, m_pMutex, nSec, nNsec);
    } while (nResult == 0);
    core_os_mutex_unlock(m_pMutex);
    return nResult == CORE_OS_ETIMEDOUT ? SYNC_WAIT_TIMEOUT : SYNC_WAIT_FAILED;
}

/* ---- Thread ----------------------------------------------------------------- */

/* 0x002656f0 size 36 */
Thread::Thread() : m_pThread(nullptr), m_nId(0), m_bRunning(0) {}

/* 0x00265714 size 268: signals the body to stop, then waits for it. The
 * original calls Wait through the vtable, which from a base destructor
 * runs Thread::Wait. */
Thread::~Thread()
{
    if (m_Event.isValid())
        m_Event.Set();
    Thread::Wait(SYNC_INFINITE);
}

/* 0x00265824 size 240 */
bool Thread::Stop()
{
    return m_Event.Set();
}

/* 0x00265918 size 360 */
int Thread::Wait(unsigned long nTimeoutMs)
{
    if (m_pThread == nullptr || core_os_thread_self_id() == m_nId)
        return SYNC_WAIT_FAILED;
    if (nTimeoutMs == SYNC_INFINITE) {
        int nResult = core_os_thread_join(m_pThread);

        m_pThread = nullptr; /* core_os_thread_join frees it */
        return nResult == 0 ? 0 : SYNC_WAIT_FAILED;
    }
    {
        int64_t nSec, nUsec, nEndSec, nEndNsec;

        core_os_gettimeofday(&nSec, &nUsec);
        nEndNsec = (int64_t)(nTimeoutMs % 1000) * 1000000 + nUsec * 1000;
        nEndSec = nSec + (int64_t)(nTimeoutMs / 1000);
        if (nEndNsec > 999999999) {
            nEndSec++;
            nEndNsec -= 1000000000;
        }
        while (m_bRunning == 1) {
            core_os_gettimeofday(&nSec, &nUsec);
            if (nSec != nEndSec ? nSec >= nEndSec : nUsec * 1000 >= nEndNsec)
                return SYNC_WAIT_TIMEOUT;
            core_os_sleep_ms(10);
        }
    }
    return 0;
}

/* 0x00265a80 size 8 */
int Thread::IsRunning()
{
    return m_bRunning;
}

/* 0x00265a88 size 8 */
uint64_t Thread::GetId()
{
    return m_nId;
}

struct THREADSTART {
    Thread *pThread;
    void   *pArg;
};

/* 0x002656b0 size 64 */
void _ThreadProc(void *pArg)
{
    THREADSTART *pStart = static_cast<THREADSTART *>(pArg);
    Thread *pThread;
    void *pUser;

    if (pStart == nullptr)
        return;
    pThread = pStart->pThread;
    pUser = pStart->pArg;
    delete pStart;
    pThread->m_bRunning = 1;
    pThread->vfunc_10(pUser);
}

/* 0x00265a90 size 112 */
bool Thread::Run(void *pArg)
{
    THREADSTART *pStart = new THREADSTART{ this, pArg };

    m_pThread = core_os_thread_create(_ThreadProc, pStart);
    if (m_pThread == nullptr) {
        delete pStart;
        return false;
    }
    m_nId = core_os_thread_id(m_pThread);
    return true;
}
