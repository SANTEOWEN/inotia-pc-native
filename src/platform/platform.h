/* platform.h - window, GL context, main loop, config.
 *
 * The loop runs `update` at a fixed rate (default 30 Hz, what most GLES1-era
 * Android titles ticked at) decoupled from rendering. If the app supplies no
 * `render` callback, `update` is expected to draw (the original game's
 * process() both simulates and renders); the platform then re-presents the
 * offscreen ES framebuffer every display frame. */
#ifndef INOTIA_PLATFORM_H
#define INOTIA_PLATFORM_H

#include <stddef.h>

#include "input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *data_dir;        /* --data DIR, env INOTIA_DATA_DIR, default "data" */
    const char *save_dir;        /* --save DIR, default SDL_GetPrefPath */
    const char *screenshot_path; /* --screenshot FILE (.png or .ppm) */
    int  max_frames;             /* --frames N: quit after N rendered frames (0 = run) */
    int  window_w, window_h;     /* --window WxH */
    int  logical_w, logical_h;   /* --logical WxH (game resolution); 0: the shape of the screen */
    int  fullscreen;             /* --fullscreen */
    int  vsync;                  /* --no-vsync clears */
    int  linear_filter;          /* --nearest clears */
    int  update_hz;              /* --hz N */
    int  verbose;                /* -v */
    int  gles;                   /* --gles: an OpenGL ES 1.1 context, always on Android */
} plat_config;

typedef struct {
    const char *title;
    void *user;
    int  (*init)(void *user);                       /* GL ready; return 0 on success */
    void (*update)(void *user, double dt);          /* fixed step */
    void (*render)(void *user, double alpha);       /* optional, per display frame */
    void (*input)(void *user, const plat_input_event *ev);
    void (*pause)(void *user, int paused);          /* focus lost / minimised */
    void (*shutdown)(void *user);
} plat_app;

void plat_config_defaults(plat_config *cfg);
/* Returns 0 to continue, 1 if --help was printed, -1 on bad args. */
int  plat_parse_args(plat_config *cfg, int argc, char **argv);
/* Runs the app until quit; returns process exit code. */
int  plat_run(const plat_app *app, const plat_config *cfg);
void plat_request_quit(void);
/* Seconds since start (monotonic). */
double plat_time(void);
void plat_get_logical_size(int *w, int *h);
/* The lines of the picture; the game's coordinates stay as they are. 0: as many
 * as the screen has. window: on a PC the window changes too, to that size or to
 * the whole screen. Takes effect before the next frame. */
void plat_set_resolution(int lines, int window);
#ifdef __ANDROID__
const char *plat_android_version(void);   /* of the app */
void plat_android_check_update(void);     /* opens the dialogs of Updater.java */
void plat_android_install_update(void);   /* the version of the last offer */
int inotia_engine_test(const char *data_dir, const char *save_dir);   /* main.c */
#endif
/* A newer version of the game can be downloaded; Android looks for one when it is online
 * (Updater.java), a PC never does. Set on any thread. */
int  plat_update_ready(void);
void plat_set_update_ready(int ready);
/* The version that the player looked for, until the game takes it: the title and the notes of its
 * window (game/menu/patchnotes.h). take returns 0 when there is none. */
void plat_set_update_offer(const char *title, const char *notes);
int  plat_take_update_offer(char *title, size_t title_size, char *notes, size_t notes_size);
int  plat_get_screen_lines(void); /* of the whole screen */
int  plat_has_resolutions(void);  /* 0: the driver can only draw as many lines as the screen has */

#ifdef __cplusplus
}
#endif
#endif
