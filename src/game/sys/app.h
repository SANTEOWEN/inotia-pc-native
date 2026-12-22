/* The application shell under the Clet: InitializeApp and the screen sizes. */
#ifndef INOTIA_GAME_SYS_APP_H
#define INOTIA_GAME_SYS_APP_H

#include <stdint.h>

#include "game/display.h"
#include "platform/cs/cs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The renderer types of the wrapper data (names invented). */
enum {
    RENDERER_FRAMEBUFFER = 0, /* what the game runs with */
    RENDERER_FRAMEBUFFER_1 = 1,
    RENDERER_OPENGL_2 = 2,
    RENDERER_NONE = 3,        /* the caller sets the CS_grp table up */
    RENDERER_OPENGL_4 = 4,
    RENDERER_OPENGL_5 = 5,
    RENDERER_OPENGL_6 = 6,
    RENDERER_COUNT = 7
};

void InitializeApp(intptr_t nX, intptr_t nY, int nDisplayW, int nDisplayH, int nOriginalW,
                   int nOriginalH, intptr_t nUnused, int nFlags, unsigned nRendererType);
void UninitializeApp(void);
int  DrawApp(void);

void APP_PROCESS(CS_Timer *pTimer, void *pParam);
int  APP_IsGooglePlayGamesPC(void);

int  GetScreenWidth(void);  /* display size given to InitializeApp */
int  GetScreenHeight(void);
int  GetDeviceWidth(void);
int  GetDeviceHeight(void);

extern CS_DisplayInfo OriginalDisplay_Info;
void OriginalDisplay_ConfigInfo(int nWhich, CS_DisplayInfo *pInfo);

void Ino3_ReapplyWorldSize(void);
void Ino3_RelayoutForScreenChange(int nOldW, int nOldH, int nNewW, int nNewH, int bImmediate);

#ifdef __cplusplus
}
#endif
#endif
