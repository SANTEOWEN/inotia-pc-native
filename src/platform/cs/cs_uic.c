/* cs_uic.c - CS_uic* / CS_im* text input and the CTextInput / CUserInput
 * replacements (juic*, jCreateUserInput*).
 *
 * In libgame.so the WIPI component calls (CS_uicCreate, InsertText, ...) are
 * all empty: the game's TEXTINPUTSYSTEM draws its own soft keyboard. Only the
 * Android overlays (CTextInput = EditText over the GL view, CUserInput = a
 * modal entry dialog) did real work; on PC both collect SDL text input. */
#include "cs_internal.h"
#include "platform/input.h"

#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAG "cs_uic"
#define TEXT_MAX 1024

/* ---- WIPI component API (empty in the original) -------------------------- */

/* 0x0022df18 size 8 */
intptr_t CS_uicCreateApplicationContext(void) { return 0; }
/* 0x0022df20 size 8 */
intptr_t CS_uicGetClass(void) { return 0; }
/* 0x0022df28 size 8 */
intptr_t CS_uicCreate(void) { return 0; }
/* 0x0022df30 size 4 */
void CS_uicDestroy(intptr_t component) { (void)component; }
/* 0x0022df34 size 4 */
void CS_uicPaint(void) {}
/* 0x0022df38 size 8 */
intptr_t CS_uicHandleEvent(intptr_t component, intptr_t type, intptr_t p1, intptr_t p2)
{
    (void)component; (void)type; (void)p1; (void)p2;
    return 0;
}
/* 0x0022df40 size 4 */
void CS_uicConfigure(void) {}
/* 0x0022df44 size 4 */
void CS_uicSetEnable(intptr_t component, intptr_t enable) { (void)component; (void)enable; }
/* 0x0022df48 size 8 */
intptr_t CS_uicSetCallback(void) { return 0; }
/* 0x0022df50 size 8 */
intptr_t CS_uicSetTimeMask(void) { return 0; }
/* 0x0022df58 size 4 */
void CS_uicSetTime(void) {}
/* 0x0022df5c size 4 */
void CS_uicSetTimeLong(void) {}
/* 0x0022e1a4 size 8 */
intptr_t CS_uicInsertText(intptr_t component, intptr_t pos, const char *text, intptr_t len)
{
    (void)component; (void)pos; (void)text; (void)len;
    return 0;
}
/* 0x0022e1ac size 4 */
void CS_uicDeleteText(intptr_t component, intptr_t from, intptr_t to) { (void)component; (void)from; (void)to; }
/* 0x0022e1b0 size 8 */
intptr_t CS_uicSetMaxTextSize(intptr_t component, intptr_t size) { (void)component; (void)size; return 0; }
/* 0x0022e1b8 size 8 */
intptr_t CS_uicGetTextSize(intptr_t component) { (void)component; return 0; }
/* 0x0022e1c0 size 8 */
intptr_t CS_uicGetText(intptr_t component, intptr_t pos, char *out, intptr_t out_size)
{
    (void)component; (void)pos; (void)out; (void)out_size;
    return 0;
}

/* 0x0022df60 size 580: civil time of CS_knlCurrentTime() (already local). */
void CS_uicGetTime(intptr_t unused, int out[6])
{
    int64_t ms = CS_knlCurrentTime();
    time_t t = (time_t)(ms / 1000);
    struct tm tmv;
    (void)unused;
#ifdef _WIN32
    gmtime_s(&tmv, &t);
#else
    gmtime_r(&t, &tmv);
#endif
    out[0] = tmv.tm_sec;
    out[1] = tmv.tm_min;
    out[2] = tmv.tm_hour;
    out[3] = tmv.tm_mday;
    out[4] = tmv.tm_mon + 1;
    out[5] = tmv.tm_year + 1900;
}

/* ---- input method modes ------------------------------------------------------ */

static const char *const g_imModes[] = { "EN", "N123" };   /* PTR_DAT_002d7b70 */

/* 0x0022da08 size 8 */
intptr_t CS_imSetCurrentMode(intptr_t mode) { (void)mode; return 1; }
/* 0x0022da10 size 8 */
intptr_t CS_imHandleInput(void) { return 0; }
/* 0x0022da18 size 8 */
intptr_t CS_imGetSurpportModeCount(void) { return 2; }
/* 0x0022da20 size 12 */
const char *const *CS_imGetSupportedModes(void) { return g_imModes; }

/* ---- CTextInput (juic*) ------------------------------------------------------ */

typedef struct TextInput {
    intptr_t id;
    juicTextInputCB cb;
    void *param;
    struct TextInput *next;
    char text[TEXT_MAX];
    char placeholder[256];
    int32_t frame[4];
    intptr_t max_len, align_h, vertical, text_color, back_color, keyboard_type, return_type;
    intptr_t secure, focus, text_size, autocap, always_show, text_type;
} TextInput;

static TextInput *g_inputs;
static intptr_t g_nextInputId = 1;
static int g_keyDown; /* Enter or Back, pressed since the field has the focus */

static TextInput *ti_find(intptr_t id)
{
    for (TextInput *t = g_inputs; t; t = t->next)
        if (t->id == id) return t;
    return NULL;
}

static TextInput *ti_focused(void)
{
    for (TextInput *t = g_inputs; t; t = t->next)
        if (t->focus) return t;
    return NULL;
}

static void ti_notify(TextInput *t, intptr_t event)
{
    if (t->cb) t->cb(t->id, event, t->param);
}

static void ti_sdl_text(int on, const int32_t *frame)
{
    input_set_typing(on);
    if (on) {
        SDL_Rect r = { 0, 0, 0, 0 };
        if (frame) { r.x = frame[0]; r.y = frame[1]; r.w = frame[2]; r.h = frame[3]; }
        SDL_SetTextInputRect(&r);
        SDL_StartTextInput();
    } else {
        SDL_StopTextInput();
    }
}

/* CTextInput.create(x, y, w, h, textType) + the native callback list node. */
intptr_t juicCreateTextInput(intptr_t *id_out, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                             intptr_t text_type, juicTextInputCB cb, void *param)
{
    TextInput *t = (TextInput *)calloc(1, sizeof *t);
    if (!t) return CS_E_ERROR;
    t->id = g_nextInputId++;
    t->cb = cb;
    t->param = param;
    t->frame[0] = (int32_t)x; t->frame[1] = (int32_t)y;
    t->frame[2] = (int32_t)w; t->frame[3] = (int32_t)h;
    t->text_type = text_type;
    t->max_len = TEXT_MAX - 1;
    t->text_color = (intptr_t)0xff000000;
    t->back_color = (intptr_t)0xffffffff;
    t->next = g_inputs;
    g_inputs = t;
    *id_out = t->id;
    return 0;
}

intptr_t juicDestroyTextInput(intptr_t id)
{
    for (TextInput **pp = &g_inputs; *pp; pp = &(*pp)->next) {
        if ((*pp)->id == id) {
            TextInput *t = *pp;
            if (t->focus) ti_sdl_text(0, NULL);
            *pp = t->next;
            free(t);
            return 0;
        }
    }
    return CS_E_ERROR;
}

intptr_t juicTextInputRequestReturnEventForcedly(intptr_t id)
{
    TextInput *t = ti_find(id);
    if (!t) return CS_E_ERROR;
    ti_notify(t, CS_TEXTINPUT_RETURN);
    return 0;
}

#define TI_OR_FAIL(id) TextInput *t = ti_find(id); if (!t) return CS_E_ERROR

static intptr_t put_string(char *out, intptr_t out_size, const char *s)
{
    intptr_t n = (intptr_t)strlen(s);
    if (n >= out_size) return CS_E_SHORTBUF;
    memcpy(out, s, (size_t)n + 1);
    return 0;
}

static void utf8_truncate(char *s, intptr_t max_chars)
{
    intptr_t chars = 0;
    for (char *p = s; *p; p++) {
        if (((unsigned char)*p & 0xc0) != 0x80) {
            if (chars == max_chars) { *p = 0; return; }
            chars++;
        }
    }
}

static intptr_t utf8_length(const char *s)
{
    intptr_t n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xc0) != 0x80) n++;
    return n;
}

intptr_t juicSetTextInputPropertyText(intptr_t id, const char *utf8)
{
    TI_OR_FAIL(id);
    SDL_strlcpy(t->text, utf8 ? utf8 : "", sizeof t->text);
    utf8_truncate(t->text, t->max_len);
    return 0;
}
intptr_t juicSetTextInputPropertyMaxTextLength(intptr_t id, intptr_t n)
{
    TI_OR_FAIL(id);
    t->max_len = n > 0 && n < TEXT_MAX ? n : TEXT_MAX - 1;
    utf8_truncate(t->text, t->max_len);
    return 0;
}
intptr_t juicSetTextInputPropertyAlignmentHorizontal(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->align_h = v; return 0; }
intptr_t juicSetTextInputPropertyVertical(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->vertical = v; return 0; }
intptr_t juicSetTextInputPropertyFrame(intptr_t id, const int32_t *xywh)
{
    TI_OR_FAIL(id);
    memcpy(t->frame, xywh, sizeof t->frame);
    if (t->focus) ti_sdl_text(1, t->frame);
    return 0;
}
intptr_t juicSetTextInputPropertyTextColor(intptr_t id, uintptr_t argb) { TI_OR_FAIL(id); t->text_color = (intptr_t)argb; return 0; }
intptr_t juicSetTextInputPropertyBackColor(intptr_t id, uintptr_t argb) { TI_OR_FAIL(id); t->back_color = (intptr_t)argb; return 0; }
intptr_t juicSetTextInputPropertyKeyboardType(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->keyboard_type = v; return 0; }
intptr_t juicSetTextInputPropertyReturnKeyType(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->return_type = v; return 0; }
intptr_t juicSetTextInputPropertySecure(intptr_t id, int v) { TI_OR_FAIL(id); t->secure = v; return 0; }
intptr_t juicSetTextInputPropertyFocus(intptr_t id, int v)
{
    TI_OR_FAIL(id);
    g_keyDown = 0;
    if (v && !t->focus) {
        TextInput *old = ti_focused();
        if (old) { old->focus = 0; ti_notify(old, CS_TEXTINPUT_FOCUS_OUT); }
        t->focus = 1;
        ti_sdl_text(1, t->frame);
        ti_notify(t, CS_TEXTINPUT_FOCUS_IN);
    } else if (!v && t->focus) {
        t->focus = 0;
        ti_sdl_text(0, NULL);
        ti_notify(t, CS_TEXTINPUT_FOCUS_OUT);
    }
    return 0;
}
intptr_t juicSetTextInputPropertyTextSize(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->text_size = v; return 0; }
intptr_t juicSetTextInputPropertyAutoCapitalizationType(intptr_t id, intptr_t v) { TI_OR_FAIL(id); t->autocap = v; return 0; }
intptr_t juicSetTextInputPropertyPlaceHolder(intptr_t id, const char *utf8)
{
    TI_OR_FAIL(id);
    SDL_strlcpy(t->placeholder, utf8 ? utf8 : "", sizeof t->placeholder);
    return 0;
}
intptr_t juicSetTextInputPropertyKeyboardAlwaysShow(intptr_t id, int v) { TI_OR_FAIL(id); t->always_show = v; return 0; }

intptr_t juicGetTextInputPropertyText(intptr_t id, char *out, intptr_t out_size)
{
    TI_OR_FAIL(id);
    return put_string(out, out_size, t->text);
}
intptr_t juicGetTextInputPropertyTextLength(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = utf8_length(t->text); return 0; }
intptr_t juicGetTextInputPropertyTextBytes(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = (intptr_t)strlen(t->text); return 0; }
intptr_t juicGetTextInputPropertyMaxTextLength(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->max_len; return 0; }
intptr_t juicGetTextInputPropertyAlignmentHorizontal(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->align_h; return 0; }
intptr_t juicGetTextInputPropertyVertical(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->vertical; return 0; }
intptr_t juicGetTextInputPropertyFrame(intptr_t id, int32_t *xywh) { TI_OR_FAIL(id); memcpy(xywh, t->frame, sizeof t->frame); return 0; }
intptr_t juicGetTextInputPropertyTextColor(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->text_color; return 0; }
intptr_t juicGetTextInputPropertyBackColor(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->back_color; return 0; }
intptr_t juicGetTextInputPropertyKeyboardType(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->keyboard_type; return 0; }
intptr_t juicGetTextInputPropertyReturnKeyType(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->return_type; return 0; }
intptr_t juicGetTextInputPropertySecure(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->secure; return 0; }
intptr_t juicGetTextInputPropertyFocus(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->focus; return 0; }
intptr_t juicGetTextInputPropertyTextSize(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->text_size; return 0; }
intptr_t juicGetTextInputPropertyAutoCapitalizationType(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->autocap; return 0; }
intptr_t juicGetTextInputPropertyPlaceHolder(intptr_t id, char *out, intptr_t out_size)
{
    TI_OR_FAIL(id);
    return put_string(out, out_size, t->placeholder);
}
intptr_t juicGetTextInputPropertyKeyboardAlwaysShow(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->always_show; return 0; }
intptr_t juicGetTextInputPropertyTextType(intptr_t id, intptr_t *out) { TI_OR_FAIL(id); *out = t->text_type; return 0; }

/* ---- CS_uic text input front end ---------------------------------------------- */

/* 0x0022da80 size 4 */
intptr_t CS_uicCreateTextInput(intptr_t *id_out, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                               intptr_t text_type, CS_TextInputCB cb, void *param)
{
    return juicCreateTextInput(id_out, x, y, w, h, text_type, cb, param);
}

/* 0x0022da84 size 4 */
intptr_t CS_uicDestroyTextInput(intptr_t id) { return juicDestroyTextInput(id); }

/* 0x0022df14 size 4 */
intptr_t CS_uicTextInputRequestReturnEventForcedly(intptr_t id)
{
    return juicTextInputRequestReturnEventForcedly(id);
}

/* 0x0022da88 size 856: property ids and their range checks. */
intptr_t CS_uicSetTextInputProperty(intptr_t id, int prop, intptr_t value)
{
    intptr_t cur = 0;
    switch (prop) {
    case 0:  return juicSetTextInputPropertyText(id, (const char *)value);
    case 3:  return juicSetTextInputPropertyMaxTextLength(id, value);
    case 4:  return value >= 2 && value <= 4 ? juicSetTextInputPropertyAlignmentHorizontal(id, value) : CS_E_ERROR;
    case 5:  return value >= 0 && value <= 2 ? juicSetTextInputPropertyVertical(id, value) : CS_E_ERROR;
    case 7:  return juicSetTextInputPropertyFrame(id, (const int32_t *)value);
    case 8:  return juicSetTextInputPropertyTextColor(id, (uintptr_t)value);
    case 9:  return juicSetTextInputPropertyBackColor(id, (uintptr_t)value);
    case 10:
        juicGetTextInputPropertySecure(id, &cur);
        if (value != 4 && cur == 1) return CS_E_NOTSUP;
        return value >= 0 && value < 5 ? juicSetTextInputPropertyKeyboardType(id, value) : CS_E_ERROR;
    case 11:
        if (value < 0 || value >= 5) return CS_E_ERROR;
        return value == 2 ? CS_E_NOTSUP : juicSetTextInputPropertyReturnKeyType(id, value);
    case 12:
        juicGetTextInputPropertyTextType(id, &cur);
        if (cur == 1) return CS_E_NOTSUP;
        return juicSetTextInputPropertySecure(id, value == 1);
    case 13: return juicSetTextInputPropertyFocus(id, value == 1);
    case 14:
        if (value < 0 || value >= 0x100) value = *(const intptr_t *)value;
        return juicSetTextInputPropertyTextSize(id, value);
    case 15: return value >= 0 && value < 2 ? juicSetTextInputPropertyAutoCapitalizationType(id, value) : CS_E_NOTSUP;
    case 16: return juicSetTextInputPropertyPlaceHolder(id, (const char *)value);
    case 17: return juicSetTextInputPropertyKeyboardAlwaysShow(id, value == 1);
    default: return CS_E_ERROR;
    }
}

/* 0x0022dde0 size 308 */
intptr_t CS_uicGetTextInputProperty(intptr_t id, int prop, void *out, uintptr_t out_size)
{
    intptr_t *v = (intptr_t *)out;
    if (prop == 0) return juicGetTextInputPropertyText(id, (char *)out, (intptr_t)out_size);
    if (prop == 16) return juicGetTextInputPropertyPlaceHolder(id, (char *)out, (intptr_t)out_size);
    if (prop == 17) return juicGetTextInputPropertyKeyboardAlwaysShow(id, v);
    if (prop == 6 || prop < 0 || prop > 17) return CS_E_ERROR;
    if (prop == 7) return out_size >= 32 ? juicGetTextInputPropertyFrame(id, (int32_t *)out) : CS_E_SHORTBUF;
    if (out_size < 8) return CS_E_SHORTBUF;
    switch (prop) {
    case 1:  return juicGetTextInputPropertyTextLength(id, v);
    case 2:  return juicGetTextInputPropertyTextBytes(id, v);
    case 3:  return juicGetTextInputPropertyMaxTextLength(id, v);
    case 4:  return juicGetTextInputPropertyAlignmentHorizontal(id, v);
    case 5:  return juicGetTextInputPropertyVertical(id, v);
    case 8:  return juicGetTextInputPropertyTextColor(id, v);
    case 9:  return juicGetTextInputPropertyBackColor(id, v);
    case 10: return juicGetTextInputPropertyKeyboardType(id, v);
    case 11: return juicGetTextInputPropertyReturnKeyType(id, v);
    case 12: return juicGetTextInputPropertySecure(id, v);
    case 13: return juicGetTextInputPropertyFocus(id, v);
    case 14: return juicGetTextInputPropertyTextSize(id, v);
    default: return juicGetTextInputPropertyAutoCapitalizationType(id, v);
    }
}

/* PORT: does typing need a keyboard on the screen, and is it there */
int CS_uicHasScreenKeyboard(void) { return SDL_HasScreenKeyboardSupport() == SDL_TRUE; }
int CS_uicIsScreenKeyboardShown(void)
{
    SDL_Window *win = SDL_GetKeyboardFocus();
    return win != NULL && SDL_IsScreenKeyboardShown(win) == SDL_TRUE;
}

/* ---- CUserInput: modal one-line entry ---------------------------------------- */

static struct {
    int active;
    jUserInputCB cb;
    char text[TEXT_MAX];
    char initial[TEXT_MAX];
} g_user;

void jCreateUserInput(jUserInputCB cb, int type) { jCreateUserInputEx(cb, type, ""); }

void jCreateUserInputEx(jUserInputCB cb, int type, const char *initial)
{
    (void)type;
    g_user.cb = cb;
    g_user.active = 1;
    SDL_strlcpy(g_user.initial, initial ? initial : "", sizeof g_user.initial);
    SDL_strlcpy(g_user.text, g_user.initial, sizeof g_user.text);
    ti_sdl_text(1, NULL);
    plat_log_info(TAG, "text entry open (type the text, Enter to confirm, Esc to cancel)");
}

void jDestroyUserInput(void)
{
    if (g_user.active) ti_sdl_text(0, NULL);
    g_user.active = 0;
}

/* 0x0022e1c8 / 0x0022e1cc / 0x0022e1d0 size 4: tail calls. */
void CS_uicCreateUserInput(CS_UserInputCB cb, int type) { jCreateUserInput(cb, type); }
void CS_uicCreateUserInputEx(CS_UserInputCB cb, int type, const char *initial) { jCreateUserInputEx(cb, type, initial); }
void CS_uicDestroyUserInput(void) { jDestroyUserInput(); }

static void utf8_backspace(char *s)
{
    size_t n = strlen(s);
    while (n > 0) {
        n--;
        if (((unsigned char)s[n] & 0xc0) != 0x80) break;
    }
    s[n] = 0;
}

static void user_finish(int ok)
{
    jUserInputCB cb = g_user.cb;
    const char *res = ok ? g_user.text : g_user.initial;
    jDestroyUserInput();
    /* CUserInput.nativeCallback(byte[]) -> cb(bytes, length) */
    if (cb) cb(res, (intptr_t)strlen(res));
}

int cs_textinput_handle_event(const void *plat_event)
{
    const plat_input_event *ev = (const plat_input_event *)plat_event;
    char *buf;
    size_t cap;
    TextInput *t = NULL;

    if (g_user.active) {
        buf = g_user.text;
        cap = sizeof g_user.text;
    } else if ((t = ti_focused()) != NULL) {
        buf = t->text;
        cap = sizeof t->text;
    } else {
        return 0;
    }
    switch (ev->type) {
    case PIN_TEXT:
        SDL_strlcat(buf, ev->text, cap);
        if (t) utf8_truncate(buf, t->max_len);
        return 1;
    case PIN_KEY_DOWN:
        if (ev->key == AKEY_DEL) { utf8_backspace(buf); return 1; }
        if (ev->key == AKEY_ENTER && g_user.active) user_finish(1);
        else if (ev->key == AKEY_BACK && g_user.active) user_finish(0);
        else if (!ev->repeat) g_keyDown = ev->key;
        return 1;          /* other keys are typed text, not game keys */
    case PIN_KEY_UP:
        /* a field acts only now, so that the game does not see half of the key */
        if (t && ev->key == g_keyDown) {
            g_keyDown = 0;
            if (ev->key == AKEY_ENTER) ti_notify(t, CS_TEXTINPUT_RETURN);
            else if (ev->key == AKEY_BACK) juicSetTextInputPropertyFocus(t->id, 0);
        }
        return 1;
    default:
        return 0;           /* touches still reach the game */
    }
}
