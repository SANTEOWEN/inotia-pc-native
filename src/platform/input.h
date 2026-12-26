/* input.h - SDL input translated into the touch/key events an Android game
 * expects. Mouse = single touch pointer, keyboard/gamepad = Android keycodes.
 * Coordinates are in the game's logical resolution (letterbox removed). */
#ifndef INOTIA_PLAT_INPUT_H
#define INOTIA_PLAT_INPUT_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Android KeyEvent keycodes the game is likely to check. */
enum {
    AKEY_BACK = 4, AKEY_0 = 7, AKEY_1 = 8, AKEY_9 = 16, AKEY_STAR = 17, AKEY_POUND = 18,
    AKEY_DPAD_UP = 19, AKEY_DPAD_DOWN = 20, AKEY_DPAD_LEFT = 21, AKEY_DPAD_RIGHT = 22,
    AKEY_DPAD_CENTER = 23, AKEY_VOLUME_UP = 24, AKEY_VOLUME_DOWN = 25,
    AKEY_A = 29, AKEY_Z = 54, AKEY_SPACE = 62, AKEY_ENTER = 66, AKEY_DEL = 67,
    AKEY_MENU = 82, AKEY_SEARCH = 84,
    AKEY_BUTTON_A = 96, AKEY_BUTTON_B = 97, AKEY_BUTTON_X = 99, AKEY_BUTTON_Y = 100,
    AKEY_BUTTON_L1 = 102, AKEY_BUTTON_R1 = 103, AKEY_BUTTON_START = 108, AKEY_BUTTON_SELECT = 109,
    AKEY_ESCAPE = 111
};

typedef enum {
    PIN_NONE = 0,
    PIN_TOUCH_DOWN,  /* x, y, pointer */
    PIN_TOUCH_MOVE,
    PIN_TOUCH_UP,
    PIN_KEY_DOWN,    /* key = Android keycode, repeat */
    PIN_KEY_UP,
    PIN_TEXT         /* text (UTF-8), for name entry */
} plat_input_type;

typedef struct {
    plat_input_type type;
    int  x, y, pointer;
    int  key, repeat;
    char text[32];
} plat_input_event;

void input_init(void);
void input_shutdown(void);
/* Update logical<->window mapping (letterbox rect in window pixels). */
void input_set_mapping(int logical_w, int logical_h, int lb_x, int lb_y, int lb_w, int lb_h,
                       int window_h_pixels, float pixel_ratio);
/* Translate one SDL event; returns 1 and fills *out if it produced a game event. */
int  input_translate(const SDL_Event *ev, plat_input_event *out);
/* While a text is typed only Enter, Backspace and Back are keys; the rest is PIN_TEXT. */
void input_set_typing(int on);
/* SDL keycode -> Android keycode (0 if unmapped). */
int  input_map_key(SDL_Keycode k);

#ifdef __cplusplus
}
#endif
#endif
