/* STATE_INIT: installs the data on the first start and loads it. */
#include "game/state/state.h"

#include <stddef.h>

#include "game/core/appinfo.h"
#include "game/core/mem.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/state/gameloader.h"
#include "game/state/state_extern.h"
#include "game/sys/hub.h"
#include "game/sys/key.h"
#include "platform/cs/cs.h"

signed char INITSTATE_nState;
int installcount;

static void STATE_FreeInitText(void)
{
    if (GAMELOADER_pText != NULL) {
        MEM_Free(GAMELOADER_pText);
        GAMELOADER_pText = NULL;
    }
}

/* 0x20a87c size 136 */
void STATE_EnterInit(void)
{
    INITSTATE_nState = INITSTATE_PRELOAD;
    APPINFO_nExecuteType = 0;
    GRP_Clear(0, 0, 0);
    GAMELOADER_FlushProgress(NULL, -1, 0);
    installcount = -1;
    nInstallIndex = 0;
    nFilePackIndex = 0;
    GAMELOADER_nProgressCount = 0;
    installtimerset();
}

/* 0x20a904 size 48 */
void STATE_ExitInit(void)
{
    STATE_FreeInitText();
}

/* 0x20a934 size 388 */
void STATE_ProcessInit(void)
{
    GRP_Clear(0, 0, 0);
    installcount++;
    switch (INITSTATE_nState) {
    case INITSTATE_PRELOAD:
        INITSTATE_nState = GAMELOADER_ProcessPreLoad() ? INITSTATE_INSTALL : INITSTATE_ERROR;
        break;
    case INITSTATE_INSTALL:
        if (!GAMELOADER_ProcessInstall(installcount))
            INITSTATE_nState = INITSTATE_ERROR;
        break;
    case INITSTATE_ERROR:
        /* black text on the black screen it was just cleared to, as in the
         * original */
        GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
        if (GAMELOADER_pText == NULL)
            GRP_DrawString("메모리에러", GRP_nDisplayW >> 1, (GRP_nDisplayH >> 1) - 40, 2);
        else
            UI_DrawTextOnCenter(GAMELOADER_pText, 146, 2);
        GRP_DrawString("OK: 종료", GRP_nDisplayW >> 1, GRP_nDisplayH - 30, 2);
        break;
    case INITSTATE_LOAD:
        GAMELOADER_ProcessLoad();
        break;
    case INITSTATE_DONE:
        installtimerunset();
        CS_ActiveUserSetServerId("GLOBAL");
        CS_ActiveUserStartEx(0);
        OpenActivity();
        STATE_Set(STATE_MAINMENU);
        break;
    default:
        break;
    }
}

/* 0x20aab8 size 84 */
void STATE_PressKeyInit(int nKey)
{
    if (nKey != KEY_FIRE || INITSTATE_nState != INITSTATE_ERROR)
        return;
    STATE_FreeInitText();
    CS_knlExit(0);
}
