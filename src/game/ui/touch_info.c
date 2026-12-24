/* TouchInfo_*: what the phone reports about its touch screen, and
 * SimulateTouch*: touches made by the game itself. */
#include <string.h>

#include "game/sgl/grp.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"

#define PROPERTY_TOUCH 14 /* TERMSVCOPT */

static TOUCHINFO  g_sTouchInfo;
static TOUCHINFO *g_pTouchInfo;

static void TouchInfo_Init(int nRepeat, int nMoveRange)
{
    memset(&g_sTouchInfo, 0, sizeof(g_sTouchInfo));
    g_sTouchInfo.bSupported =
        C2S_System_GetSystemProperty(PROPERTY_TOUCH, g_sTouchInfo.szProperty, 0x100) == 0;
    g_sTouchInfo.nRepeat = nRepeat;
    g_sTouchInfo.nMoveRange = nMoveRange;
    g_pTouchInfo = &g_sTouchInfo;
}

/* 0x144514 size 76: 1 = no error; otherwise the message in szOut */
int TouchInfo_GetSystemPropertyValue(int64_t nError, char *szOut)
{
    if (nError == 0)
        return 1;
    if (nError == -0x12)
        CS_knlSprintk(szOut, "Error short buffer %d", (int)nError);
    else
        CS_knlSprintk(szOut, "Error %d", (int)nError);
    return 0;
}

/* 0x144560 size 128: sets the two limits, if the information was not read yet */
void TouchInfo_GetInfo(int nRepeat, int nMoveDistance)
{
    if (g_pTouchInfo == NULL)
        TouchInfo_Init(nRepeat, nMoveDistance * nMoveDistance);
}

/* 0x1445e0 size 124 */
TOUCHINFO *TouchInfo_GetInstance(void)
{
    if (g_pTouchInfo == NULL)
        TouchInfo_Init(150, 5 * 5);
    return g_pTouchInfo;
}

/* 0x14465c size 8 */
int TouchInfo_IsSupport(void)
{
    return 1;
}

/* 0x144664 size 120 */
const char *TouchInfo_GetVersion(void)
{
    return TouchInfo_GetInstance()->szVersion;
}

/* 0x1446dc size 120 */
int TouchInfo_EnableDbClick(void)
{
    return TouchInfo_GetInstance()->bDbClick;
}

/* 0x144754 size 136 */
int TouchInfo_GetRepeatMS(void)
{
    return TouchInfo_GetInstance()->nRepeatMS;
}

/* 0x1447dc size 136 */
int TouchInfo_GetFirstRepeatMS(void)
{
    return TouchInfo_GetInstance()->nFirstRepeatMS;
}

/* 0x144864 size 28: 1 = large screen, 2 = small */
int TouchInfo_GetType(void)
{
    return SGL_GetScreenWidth() < 800 ? 2 : 1; /* PORT: not the part of the map shown */
}

/* 0x144880 size 136 */
int TouchInfo_GetMethod(void)
{
    return TouchInfo_GetInstance()->nMethod;
}

/* 0x144908 size 136 */
int TouchInfo_GetSensitivity(void)
{
    return TouchInfo_GetInstance()->nSensitivity;
}

/* ---- SimulateTouch -------------------------------------------------------- */

/* Touch events carry 480x320 coordinates, x in the upper half. */
static intptr_t Touch_PackPoint(int x, int y)
{
    int nW = SGL_GetScreenWidth();
    int nH = SGL_GetScreenHeight();
    int nX = nW != 0 ? x * 480 / nW : 0;
    int nY = nH != 0 ? y * 320 / nH : 0;

    return (int)((unsigned)nX << 16 | (nY & 0xffff));
}

/* 0x1efcb0 size 88 */
void SimulateTouchPress(int x, int y)
{
    handleCletEventImpl(CONTROL_INPUT_PRESS, Touch_PackPoint(x, y), 0);
    KEY_bPressed = 0;
}

/* 0x1efd08 size 76 */
void SimulateTouchRelease(int x, int y)
{
    handleCletEventImpl(CONTROL_INPUT_RELEASE, Touch_PackPoint(x, y), 0);
    KEY_ResetReleased();
}

/* 0x1efd54 size 76 */
void SimulateTouchMove(int x, int y)
{
    handleCletEventImpl(CONTROL_INPUT_MOVE, Touch_PackPoint(x, y), 0);
    KEY_ResetReleased();
}
