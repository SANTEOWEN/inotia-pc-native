/* wrapper_kernel.h - PLACEHOLDER interface between the decompiled game code
 * and the host, modelled on the Com2uS "wrapper kernel" layer that sat
 * between the Java activity (JNI) and the native engine.
 *
 * Two directions:
 *   host -> game : wk_game_*  (the game implements these; on Android they were
 *                  reached from JNI natives such as nativeInit/nativeRender)
 *   game -> host : wk_*       (the platform implements these; on Android they
 *                  were JNI up-calls into Java: sound, fonts, http, ...)
 *
 * TODO(mapping): the real symbol list/signatures are being mapped from the
 * APK's .so exports and JNI RegisterNatives table (docs/platform-layer.md).
 * Rename/re-shape these once that lands; keep this header the single place
 * where decompiled code meets the platform.
 */
#ifndef INOTIA_WRAPPER_KERNEL_H
#define INOTIA_WRAPPER_KERNEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================== */
/* host -> game (implemented by decompiled code in src/game/)          */
/* ===================================================================== */
int  wk_game_start(int screen_w, int screen_h);   /* TODO: nativeInit args */
void wk_game_process(void);                       /* one tick: simulate + draw */
void wk_game_pause(void);
void wk_game_resume(void);
void wk_game_stop(void);
void wk_game_surface_changed(int w, int h);       /* GL context (re)created */

/* Input events, Android semantics (MotionEvent actions / KeyEvent codes). */
enum { WK_TOUCH_DOWN = 0, WK_TOUCH_UP = 1, WK_TOUCH_MOVE = 2 };
void wk_game_touch(int action, int x, int y, int pointer_id);
void wk_game_key(int down, int android_keycode);
void wk_game_text(const char *utf8);              /* TODO: IME / name entry flow */

/* ===================================================================== */
/* game -> host (implemented by the platform)                             */
/* ===================================================================== */
/* --- screen --- */
int  wk_get_screen_width(void);
int  wk_get_screen_height(void);

/* --- time --- */
uint32_t wk_get_tick_ms(void);

/* --- files: asset reads go through the VFS (vfs.h); these mirror what the
 *     kernel exposed. TODO: confirm whether the game used AAssetManager
 *     directly or its own pack-file reader. --- */
void *wk_asset_load(const char *path, size_t *size);   /* free() result */
int   wk_save_write(const char *name, const void *data, size_t size);
void *wk_save_read(const char *name, size_t *size);    /* free() result */

/* --- fonts: Android rendered text in Java (Paint/Canvas) into a bitmap the
 *     engine uploaded as a texture. TODO: SDL_ttf or stb_truetype with a
 *     user-supplied CJK-capable font. --- */
int  wk_font_measure(const char *utf8, int size_px, int *w, int *h);
int  wk_font_render_rgba(const char *utf8, int size_px, uint32_t argb,
                         void *dst, int dst_w, int dst_h, int dst_pitch);

/* --- sound: TODO: SDL_mixer / miniaudio backend; ids come from the game's
 *     sound table. --- */
int  wk_sound_play(int id, int loop);
void wk_sound_stop(int id);
void wk_sound_set_volume(int bgm_0_100, int sfx_0_100);
void wk_sound_pause_all(int paused);

/* --- misc device services --- */
void wk_vibrate(int ms);                               /* no-op on PC */
void wk_open_url(const char *url);
const char *wk_get_language(void);                     /* "en", "ko", ... */

/* --- network: the original talked to Com2uS servers (login, IAP, ranking).
 *     The PC port runs offline; every call fails gracefully. --- */
typedef void (*wk_http_cb)(void *user, int status, const void *body, size_t len);
int  wk_http_request(const char *method, const char *url, const void *body, size_t len,
                     wk_http_cb cb, void *user);       /* stub: returns -1 */

#ifdef __cplusplus
}
#endif
#endif
