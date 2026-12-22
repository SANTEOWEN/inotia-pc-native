/* Game-pad sticks, d-pad hats and triggers turned into key events. */
#ifndef INOTIA_GAME_SYS_AXIS_INPUT_H
#define INOTIA_GAME_SYS_AXIS_INPUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* android.view.MotionEvent axis numbers the game listens to */
enum {
    AXIS_X = 0,
    AXIS_Y = 1,
    AXIS_Z = 11,
    AXIS_RZ = 14,
    AXIS_HAT_X = 15,
    AXIS_HAT_Y = 16,
    AXIS_LTRIGGER = 17,
    AXIS_RTRIGGER = 18
};

/* Result of CalculateAxisDirection (names invented) */
enum { AXIS_DIR_NONE, AXIS_DIR_UP, AXIS_DIR_DOWN, AXIS_DIR_RIGHT, AXIS_DIR_LEFT };

void SettingMotionInputValue(unsigned nAxis, float fValue);
void ConvertMotionInputToKeyInput(unsigned nAxis);
void ConvertAxisInputToKeyInput(unsigned nAxis);
int  CalculateAxisDirection(float x, float y);
int  GetKeyCodeWithMotionDirection(unsigned nAxis, unsigned nDirection);

#ifdef __cplusplus
}
#endif
#endif
