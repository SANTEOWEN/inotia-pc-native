/* Shared test setup: the CS_* layer needs its user dir and display config
 * before any game code runs (main.c does the same in game_init). */
#ifndef INOTIA_TEST_PLATFORM_H
#define INOTIA_TEST_PLATFORM_H
#include "cs_extern.h"
#include "cs_internal.h"

static inline int test_platform_init(int nWidth, int nHeight)
{
    cs_config cfg;

    cs_config_defaults(&cfg);
    cfg.no_dialogs = 1;
    if (nWidth > 0 && nHeight > 0) {
        cfg.display_w = cfg.device_w = nWidth;
        cfg.display_h = cfg.device_h = nHeight;
    }
    if (cs_platform_init(&cfg) != 0)
        return -1;
    OriginalDisplay_ConfigInfo(-1, &OriginalDisplay_Info); /* startClet does this */
    return 0;
}
#endif
