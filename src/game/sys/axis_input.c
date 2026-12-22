/* Game-pad sticks, d-pad hats and triggers turned into key events. The key
 * codes 1000..1015 match the rows of KEYSET type 0 (key.c). */
#include "game/sys/axis_input.h"

#include "platform/cs/jni.h"

static float KEY_axisLX, KEY_axisLY; /* 0x2eb968 */
static float KEY_axisRX, KEY_axisRY; /* 0x2eb970 */
static float KEY_dpadX, KEY_dpadY;   /* 0x2eb978 */
static float KEY_LT, KEY_RT;         /* 0x2eb980 */
static int CurStickInputR;           /* 0x2eb95c: the direction being held */
static int CurStickInputL;           /* 0x2eb960 */
static int CurDpadInput;             /* 0x2eb964 */
static unsigned char bIsPressedRT;   /* 0x2eb95a */
static unsigned char bIsPressedLT;   /* 0x2eb95b */

/* 0x1c024c size 44: the pointer table at 0x2c1498 */
void SettingMotionInputValue(unsigned nAxis, float fValue)
{
    switch (nAxis) {
    case AXIS_X: KEY_axisLX = fValue; break;
    case AXIS_Y: KEY_axisLY = fValue; break;
    case AXIS_Z: KEY_axisRX = fValue; break;
    case AXIS_RZ: KEY_axisRY = fValue; break;
    case AXIS_HAT_X: KEY_dpadX = fValue; break;
    case AXIS_HAT_Y: KEY_dpadY = fValue; break;
    case AXIS_LTRIGGER: KEY_LT = fValue; break;
    case AXIS_RTRIGGER: KEY_RT = fValue; break;
    default: break;
    }
}

/* Press or release the key of a trigger when it crosses the middle. */
static void ConvertTriggerInputToKeyInput(float fValue, unsigned char *pbPressed, int nKeyCode)
{
    if (fValue < 0.5f) {
        if (*pbPressed != 1)
            return;
        *pbPressed = 0;
        handleCletEvent(3, nKeyCode, 0);
    } else if (*pbPressed == 0) {
        *pbPressed = 1;
        handleCletEvent(2, nKeyCode, 0);
    }
}

/* 0x1c0278 size 164 */
void ConvertMotionInputToKeyInput(unsigned nAxis)
{
    switch (nAxis) {
    case AXIS_X:
    case AXIS_Y:
    case AXIS_Z:
    case AXIS_RZ:
    case AXIS_HAT_X:
    case AXIS_HAT_Y:
        ConvertAxisInputToKeyInput(nAxis);
        break;
    case AXIS_LTRIGGER:
        ConvertTriggerInputToKeyInput(KEY_LT, &bIsPressedLT, 1015);
        break;
    case AXIS_RTRIGGER:
        ConvertTriggerInputToKeyInput(KEY_RT, &bIsPressedRT, 1014);
        break;
    default:
        break;
    }
}

/* 0x1c031c size 340 */
void ConvertAxisInputToKeyInput(unsigned nAxis)
{
    int *pnCurrent;
    float x, y;
    int nDirection;

    switch (nAxis) {
    case AXIS_X:
    case AXIS_Y:
        pnCurrent = &CurStickInputL;
        x = KEY_axisLX;
        y = KEY_axisLY;
        break;
    case AXIS_Z:
    case AXIS_RZ:
        pnCurrent = &CurStickInputR;
        x = KEY_axisRX;
        y = KEY_axisRY;
        break;
    case AXIS_HAT_X:
    case AXIS_HAT_Y:
        pnCurrent = &CurDpadInput;
        x = KEY_dpadX;
        y = KEY_dpadY;
        break;
    default:
        return;
    }

    if (x * x + y * y < 0.25f) { /* dead zone */
        if (*pnCurrent != AXIS_DIR_NONE) {
            handleCletEvent(3, GetKeyCodeWithMotionDirection(nAxis, (unsigned)*pnCurrent), 0);
            *pnCurrent = AXIS_DIR_NONE;
        }
        return;
    }
    nDirection = CalculateAxisDirection(x, y);
    if (*pnCurrent != AXIS_DIR_NONE && nDirection != *pnCurrent)
        handleCletEvent(3, GetKeyCodeWithMotionDirection(nAxis, (unsigned)*pnCurrent), 0);
    if (*pnCurrent != nDirection) {
        *pnCurrent = nDirection;
        handleCletEvent(2, GetKeyCodeWithMotionDirection(nAxis, (unsigned)nDirection), 0);
    }
}

/* 0x1800d0 size 140: tables at 0xad860, 0xad370, 0xad570 */
int GetKeyCodeWithMotionDirection(unsigned nAxis, unsigned nDirection)
{
    static const int aStickL[4] = { 1006, 1005, 1008, 1007 };
    static const int aStickR[4] = { 1001, 1000, 1003, 1002 };
    static const int aDpad[4] = { 1011, 1010, 1013, 1012 };

    if (nDirection == AXIS_DIR_NONE || nDirection > AXIS_DIR_LEFT)
        return -1;
    switch (nAxis) {
    case AXIS_X:
    case AXIS_Y:
        return aStickL[nDirection - 1];
    case AXIS_Z:
    case AXIS_RZ:
        return aStickR[nDirection - 1];
    case AXIS_HAT_X:
    case AXIS_HAT_Y:
        return aDpad[nDirection - 1];
    default:
        return -1;
    }
}

/* 0x18015c size 96 */
int CalculateAxisDirection(float x, float y)
{
    float fAbsX = x < 0.0f ? -x : x;
    float fAbsY = y < 0.0f ? -y : y;

    if (fAbsY <= fAbsX) {
        if (x > 0.0f)
            return AXIS_DIR_RIGHT;
        if (x < 0.0f)
            return AXIS_DIR_LEFT;
    } else {
        if (y > 0.0f)
            return AXIS_DIR_DOWN;
        if (y < 0.0f)
            return AXIS_DIR_UP;
    }
    return AXIS_DIR_NONE;
}
