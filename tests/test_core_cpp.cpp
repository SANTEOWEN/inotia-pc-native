/* C++ classes of src/game/core: CRC32, ApplicationVersion, LocaleInformation,
 * Mutex/MutexBlock/Event/Thread. Needs no game data. */
#include <stdio.h>
#include <string.h>

#include "game/core/appenv.h"
#include "game/core/crc32.h"
#include "game/core/sync.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

class CountingThread : public Thread {
public:
    Mutex *m_pMutex = nullptr;
    int    m_nCount = 0;
    void vfunc_10(void *pArg) override
    {
        Event *pGo = static_cast<Event *>(pArg);
        pGo->Wait(SYNC_INFINITE);
        for (int i = 0; i < 1000; i++) {
            MutexBlock lock(m_pMutex, SYNC_INFINITE);
            m_nCount++;
        }
        m_bRunning = 0;
    }
};

int main()
{
    CRC32 crc;
    CHECK(crc.update(0xffffffffu, "123456789", 9) == 0x0376e6e7u); /* CRC-32/MPEG-2 check value */
    CHECK(crc.update(5, nullptr, 3) == 0xffffffffu);
    CHECK(crc.update(5, "x", 0) == 5);

    ApplicationVersion version;
    CHECK(version.GetVersion(VERSION_TYPE_0) == 3 && version.GetVersion(VERSION_TYPE_2) == 0);
    CHECK(version.SetVersion(VERSION_TYPE_2, 7) == 0 && version.GetVersion(VERSION_TYPE_2) == 7);
    CHECK(version.SetVersion((VersionType)4, 1) == -1);

    LocaleInformation locale;
    CHECK(strcmp(locale.GetCountryCode(), "US") == 0 && locale.GetCountryCodeNumeric() == 840);
    CHECK(strcmp(locale.GetLanguageCode(), "en") == 0 && strcmp(locale.GetLanguageCode3Letter(), "eng") == 0);
    CHECK(locale.Initialize() == 1);
    printf("locale: %s (%s), %s\n", locale.GetCountryName(), locale.GetCountryCode3Letter(),
           locale.GetLanguageName());

    Mutex mutex;
    CHECK(mutex.isValid());
    CHECK(mutex.Wait(SYNC_INFINITE) == 0 && mutex.Wait(0) == 0); /* recursive */
    CHECK(mutex.Release() && mutex.Release());

    Event go;
    CHECK(go.Wait(0) == SYNC_WAIT_TIMEOUT);
    CHECK(go.Wait(20) == SYNC_WAIT_TIMEOUT);
    {
        CountingThread thread;
        thread.m_pMutex = &mutex;
        CHECK(thread.Run(&go));
        CHECK(go.Set());
        for (int i = 0; i < 1000; i++) {
            MutexBlock lock(&mutex, SYNC_INFINITE);
            thread.m_nCount++;
        }
        CHECK(thread.Wait(SYNC_INFINITE) == 0);
        CHECK(thread.m_nCount == 2000);
    }
    CHECK(go.Wait(0) == 0 && go.Reset() && go.Wait(0) == SYNC_WAIT_TIMEOUT);

    if (s_nFailed != 0) {
        fprintf(stderr, "test_core_cpp: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_core_cpp: ok\n");
    return 0;
}
