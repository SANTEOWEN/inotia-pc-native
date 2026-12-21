/* wrapper_kernel.c - host side of wrapper_kernel.h (mostly stubs). */
#include "wrapper_kernel.h"
#include "log.h"
#include "platform.h"
#include "vfs.h"

#include <SDL.h>
#include <string.h>

#define TAG "wk"

int wk_get_screen_width(void) { int w; plat_get_logical_size(&w, NULL); return w; }
int wk_get_screen_height(void) { int h; plat_get_logical_size(NULL, &h); return h; }
uint32_t wk_get_tick_ms(void) { return (uint32_t)SDL_GetTicks(); }

void *wk_asset_load(const char *path, size_t *size) { return vfs_read_all(path, size); }
int   wk_save_write(const char *name, const void *data, size_t size) { return vfs_save_write_all(name, data, size); }
void *wk_save_read(const char *name, size_t *size) { return vfs_save_read_all(name, size); }

int wk_font_measure(const char *utf8, int size_px, int *w, int *h)
{
    /* TODO: real font backend. Rough monospace estimate so layouts don't break. */
    int n = utf8 ? (int)strlen(utf8) : 0;
    if (w) *w = n * size_px / 2;
    if (h) *h = size_px;
    return 0;
}

int wk_font_render_rgba(const char *utf8, int size_px, uint32_t argb, void *dst, int dst_w, int dst_h, int dst_pitch)
{
    (void)utf8; (void)size_px; (void)argb; (void)dst; (void)dst_w; (void)dst_h; (void)dst_pitch;
    return -1; /* TODO */
}

int  wk_sound_play(int id, int loop) { (void)id; (void)loop; return -1; /* TODO */ }
void wk_sound_stop(int id) { (void)id; }
void wk_sound_set_volume(int bgm, int sfx) { (void)bgm; (void)sfx; }
void wk_sound_pause_all(int paused) { (void)paused; }

void wk_vibrate(int ms) { (void)ms; }
void wk_open_url(const char *url) { if (url) SDL_OpenURL(url); }
const char *wk_get_language(void) { return "en"; /* TODO: SDL_GetPreferredLocales + config */ }

int wk_http_request(const char *method, const char *url, const void *body, size_t len, wk_http_cb cb, void *user)
{
    (void)body; (void)len; (void)cb; (void)user;
    plat_log_info(TAG, "offline: dropping %s %s", method ? method : "?", url ? url : "?");
    return -1;
}
