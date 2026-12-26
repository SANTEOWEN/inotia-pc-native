/* input.c - see input.h */
#include "input.h"
#include "log.h"

#include <string.h>

#define TAG "input"
#define MAX_FINGERS 10

static struct {
    int lw, lh, lbx, lby, lbw, lbh, win_h;
    float ratio; /* drawable pixels per window coordinate (HiDPI) */
    int touch_down;
    int typing;
    SDL_GameController *pad;
    struct { int down; SDL_FingerID id; } finger[MAX_FINGERS]; /* the index is the pointer of the event */
} I;

void input_init(void)
{
    memset(&I, 0, sizeof I);
    I.ratio = 1.0f;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i) && (I.pad = SDL_GameControllerOpen(i)) != NULL) {
            plat_log_info(TAG, "gamepad: %s", SDL_GameControllerName(I.pad));
            break;
        }
    }
}

void input_shutdown(void)
{
    if (I.pad) SDL_GameControllerClose(I.pad);
    I.pad = NULL;
}

void input_set_mapping(int lw, int lh, int lbx, int lby, int lbw, int lbh, int win_h, float ratio)
{
    I.lw = lw; I.lh = lh; I.lbx = lbx; I.lby = lby; I.lbw = lbw; I.lbh = lbh;
    I.win_h = win_h; I.ratio = ratio > 0 ? ratio : 1.0f;
}

/* window coords (top-left origin) -> logical game coords (top-left origin) */
static void map_point(int wx, int wy, int *gx, int *gy)
{
    float px = (float)wx * I.ratio, py = (float)wy * I.ratio;
    /* letterbox rect is bottom-left origin (GL); convert its top edge */
    float top = (float)(I.win_h - (I.lby + I.lbh));
    float fx = I.lbw ? (px - (float)I.lbx) * (float)I.lw / (float)I.lbw : px;
    float fy = I.lbh ? (py - top) * (float)I.lh / (float)I.lbh : py;
    int x = (int)fx, y = (int)fy;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (I.lw && x >= I.lw) x = I.lw - 1;
    if (I.lh && y >= I.lh) y = I.lh - 1;
    *gx = x; *gy = y;
}

/* SDL's fingers are 0..1 of the window */
static int translate_finger(const SDL_TouchFingerEvent *ev, plat_input_event *out)
{
    SDL_Window *win = SDL_GetWindowFromID(ev->windowID);
    int w = 0, h = 0, slot = -1;

    for (int i = 0; i < MAX_FINGERS && slot < 0; i++)
        if (I.finger[i].down && I.finger[i].id == ev->fingerId) slot = i;
    if (ev->type == SDL_FINGERDOWN) {
        for (int i = 0; i < MAX_FINGERS && slot < 0; i++)
            if (!I.finger[i].down) slot = i;
        if (slot >= 0) {
            I.finger[slot].down = 1;
            I.finger[slot].id = ev->fingerId;
        }
    }
    if (slot < 0) return 0;
    if (ev->type == SDL_FINGERUP) I.finger[slot].down = 0;
    if (!win) win = SDL_GL_GetCurrentWindow();
    if (!win) return 0;
    SDL_GetWindowSize(win, &w, &h);
    out->type = ev->type == SDL_FINGERDOWN ? PIN_TOUCH_DOWN : ev->type == SDL_FINGERUP ? PIN_TOUCH_UP : PIN_TOUCH_MOVE;
    out->pointer = slot;
    map_point((int)(ev->x * (float)w), (int)(ev->y * (float)h), &out->x, &out->y);
    return 1;
}

int input_map_key(SDL_Keycode k)
{
    if (k >= SDLK_a && k <= SDLK_z) return AKEY_A + (int)(k - SDLK_a);
    if (k >= SDLK_0 && k <= SDLK_9) return AKEY_0 + (int)(k - SDLK_0);
    switch (k) {
    case SDLK_UP: return AKEY_DPAD_UP;
    case SDLK_DOWN: return AKEY_DPAD_DOWN;
    case SDLK_LEFT: return AKEY_DPAD_LEFT;
    case SDLK_RIGHT: return AKEY_DPAD_RIGHT;
    case SDLK_RETURN: case SDLK_KP_ENTER: return AKEY_ENTER;
    case SDLK_SPACE: return AKEY_ENTER; /* the game does not know DPAD_CENTER */
    case SDLK_ESCAPE: case SDLK_AC_BACK: return AKEY_BACK;
    case SDLK_BACKSPACE: return AKEY_DEL;
    case SDLK_TAB: case SDLK_MENU: return AKEY_MENU;
    case SDLK_KP_MULTIPLY: return AKEY_STAR;
    case SDLK_KP_HASH: return AKEY_POUND;
    default: return 0;
    }
}

static int map_pad_button(Uint8 b)
{
    switch (b) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return AKEY_DPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return AKEY_DPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return AKEY_DPAD_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return AKEY_DPAD_RIGHT;
    case SDL_CONTROLLER_BUTTON_A: return AKEY_ENTER;
    case SDL_CONTROLLER_BUTTON_B: return AKEY_BACK;
    case SDL_CONTROLLER_BUTTON_X: return AKEY_BUTTON_X;
    case SDL_CONTROLLER_BUTTON_Y: return AKEY_BUTTON_Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return AKEY_BUTTON_L1;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return AKEY_BUTTON_R1;
    case SDL_CONTROLLER_BUTTON_START: return AKEY_MENU;
    case SDL_CONTROLLER_BUTTON_BACK: return AKEY_BACK;
    default: return 0;
    }
    /* TODO: analog stick -> dpad / virtual touch once the game's input model is known. */
}

void input_set_typing(int on)
{
    I.typing = on;
}

int input_translate(const SDL_Event *ev, plat_input_event *out)
{
    memset(out, 0, sizeof *out);
    switch (ev->type) {
    case SDL_MOUSEBUTTONDOWN:
        if (ev->button.button != SDL_BUTTON_LEFT || ev->button.which == SDL_TOUCH_MOUSEID) return 0;
        I.touch_down = 1;
        out->type = PIN_TOUCH_DOWN;
        map_point(ev->button.x, ev->button.y, &out->x, &out->y);
        return 1;
    case SDL_MOUSEMOTION:
        if (!I.touch_down || ev->motion.which == SDL_TOUCH_MOUSEID) return 0;
        out->type = PIN_TOUCH_MOVE;
        map_point(ev->motion.x, ev->motion.y, &out->x, &out->y);
        return 1;
    case SDL_MOUSEBUTTONUP:
        if (ev->button.button != SDL_BUTTON_LEFT || ev->button.which == SDL_TOUCH_MOUSEID) return 0;
        I.touch_down = 0;
        out->type = PIN_TOUCH_UP;
        map_point(ev->button.x, ev->button.y, &out->x, &out->y);
        return 1;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        return translate_finger(&ev->tfinger, out);
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
        int k = input_map_key(ev->key.keysym.sym);
        if (I.typing && (ev->key.keysym.sym == SDLK_SPACE || (k != AKEY_ENTER && k != AKEY_BACK && k != AKEY_DEL)))
            return 0;
        if (!k) return 0;
        out->type = ev->type == SDL_KEYDOWN ? PIN_KEY_DOWN : PIN_KEY_UP;
        out->key = k;
        out->repeat = ev->key.repeat;
        return 1;
    }
    case SDL_TEXTINPUT:
        out->type = PIN_TEXT;
        SDL_strlcpy(out->text, ev->text.text, sizeof out->text);
        return 1;
    case SDL_CONTROLLERDEVICEADDED:
        if (!I.pad) {
            I.pad = SDL_GameControllerOpen(ev->cdevice.which);
            if (I.pad) plat_log_info(TAG, "gamepad: %s", SDL_GameControllerName(I.pad));
        }
        return 0;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP: {
        int k = map_pad_button(ev->cbutton.button);
        if (!k) return 0;
        out->type = ev->type == SDL_CONTROLLERBUTTONDOWN ? PIN_KEY_DOWN : PIN_KEY_UP;
        out->key = k;
        return 1;
    }
    default:
        return 0;
    }
}
