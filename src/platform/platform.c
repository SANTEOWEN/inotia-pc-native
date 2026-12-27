/* platform.c - SDL2 window + desktop GL 2.1 or GLES 1.1 context + fixed-timestep loop. */
#include "platform.h"
#include "gles1_compat.h"
#include "log.h"
#include "screenshot.h"
#include "vfs.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "platform"

static struct {
    SDL_Window   *win;
    SDL_GLContext gl;
    int quit;
    int lw, lh;
    int lines;                 /* of the picture */
    int has_fbo;
    int new_lines, new_window; /* plat_set_resolution; new_lines -1: nothing to do */
    int fixed;                 /* --frames: the picture and the window stay as they are */
    Uint64 t0;
} P;

static SDL_atomic_t s_update_ready;
static SDL_atomic_t s_update_offer; /* 1: the texts are there, for the game thread only */
static char s_offer_title[48], s_offer_notes[4096];

void plat_config_defaults(plat_config *c)
{
    memset(c, 0, sizeof *c);
    c->data_dir = getenv("INOTIA_DATA_DIR");
    if (!c->data_dir || !*c->data_dir) c->data_dir = "data";
    c->window_w = 1280; c->window_h = 768;
    c->logical_w = 800; c->logical_h = 480; /* TODO: confirm the game's native resolution */
    c->vsync = 1;
    c->linear_filter = 1;
    c->update_hz = 30;
#ifdef __ANDROID__
    c->gles = 1;
    c->fullscreen = 1;
    c->logical_w = c->logical_h = 0;
#endif
}

static void usage(const char *argv0)
{
    printf("usage: %s [options]\n"
           "  --data DIR         decoded asset directory (default ./data, env INOTIA_DATA_DIR)\n"
           "  --save DIR         save directory (default: per-user pref path)\n"
           "  --window WxH       initial window size (default 1280x768)\n"
           "  --logical WxH      game render resolution (default 800x480; \"screen\": the shape of the window)\n"
           "  --fullscreen       start fullscreen (toggle: F11 / Alt+Enter)\n"
           "  --hz N             fixed update rate (default 30)\n"
           "  --nearest          nearest-neighbour upscaling\n"
           "  --no-vsync         disable vsync\n"
           "  --frames N         quit after N frames (deterministic: one update per frame)\n"
           "  --screenshot FILE  save the last frame (.png or .ppm) before quitting\n"
           "  --gles             use an OpenGL ES 1.1 driver, as on Android\n"
           "  -v                 verbose logging\n", argv0);
}

static int parse_wh(const char *s, int *w, int *h)
{
    return sscanf(s, "%dx%d", w, h) == 2 && *w > 0 && *h > 0 ? 0 : -1;
}

int plat_parse_args(plat_config *c, int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : NULL;
#define NEED_ARG() do { if (!v) { fprintf(stderr, "%s needs a value\n", a); return -1; } i++; } while (0)
        if (!strcmp(a, "-h") || !strcmp(a, "--help")) { usage(argv[0]); return 1; }
        else if (!strcmp(a, "--data")) { NEED_ARG(); c->data_dir = v; }
        else if (!strcmp(a, "--save")) { NEED_ARG(); c->save_dir = v; }
        else if (!strcmp(a, "--screenshot")) { NEED_ARG(); c->screenshot_path = v; }
        else if (!strcmp(a, "--frames")) { NEED_ARG(); c->max_frames = atoi(v); }
        else if (!strcmp(a, "--hz")) { NEED_ARG(); c->update_hz = atoi(v); }
        else if (!strcmp(a, "--window")) { NEED_ARG(); if (parse_wh(v, &c->window_w, &c->window_h)) return -1; }
        else if (!strcmp(a, "--logical")) { NEED_ARG(); if (!strcmp(v, "screen")) c->logical_w = c->logical_h = 0; else if (parse_wh(v, &c->logical_w, &c->logical_h)) return -1; }
        else if (!strcmp(a, "--fullscreen")) c->fullscreen = 1;
        else if (!strcmp(a, "--nearest")) c->linear_filter = 0;
        else if (!strcmp(a, "--no-vsync")) c->vsync = 0;
        else if (!strcmp(a, "--gles")) c->gles = 1;
        else if (!strcmp(a, "-v")) c->verbose = 1;
        else { fprintf(stderr, "unknown option %s\n", a); usage(argv[0]); return -1; }
#undef NEED_ARG
    }
    if (c->update_hz <= 0) c->update_hz = 30;
    return 0;
}

void plat_request_quit(void) { P.quit = 1; }
int  plat_update_ready(void) { return SDL_AtomicGet(&s_update_ready); }
void plat_set_update_ready(int ready) { SDL_AtomicSet(&s_update_ready, ready); }

void plat_set_update_offer(const char *title, const char *notes)
{
    if (SDL_AtomicGet(&s_update_offer)) return; /* one is waiting */
    SDL_strlcpy(s_offer_title, title, sizeof s_offer_title);
    SDL_utf8strlcpy(s_offer_notes, notes, sizeof s_offer_notes);
    SDL_AtomicSet(&s_update_offer, 1);
}

int plat_take_update_offer(char *title, size_t title_size, char *notes, size_t notes_size)
{
    if (!SDL_AtomicGet(&s_update_offer)) return 0;
    SDL_strlcpy(title, s_offer_title, title_size);
    SDL_utf8strlcpy(notes, s_offer_notes, notes_size);
    SDL_AtomicSet(&s_update_offer, 0);
    return 1;
}
double plat_time(void)
{
    return (double)(SDL_GetPerformanceCounter() - P.t0) / (double)SDL_GetPerformanceFrequency();
}
void plat_get_logical_size(int *w, int *h) { if (w) *w = P.lw; if (h) *h = P.lh; }

int plat_get_screen_lines(void)
{
    SDL_DisplayMode mode;
    int i = P.win ? SDL_GetWindowDisplayIndex(P.win) : 0;

    if (SDL_GetDesktopDisplayMode(i < 0 ? 0 : i, &mode) != 0 || mode.w <= 0 || mode.h <= 0) return P.lh;
    return mode.w < mode.h ? mode.w : mode.h; /* Android: maybe not turned to landscape yet */
}

int plat_has_resolutions(void)
{
#ifdef __ANDROID__
    return P.has_fbo;
#else
    return 1; /* at least the window can change */
#endif
}

void plat_set_resolution(int lines, int window)
{
    P.new_lines = lines;
    P.new_window = window;
}

static void setup_backbuffer(int lines)
{
    /* without a larger framebuffer the game's own size is still possible */
    P.has_fbo = gles1_backbuffer_setup(P.lw, P.lh, (P.lw * lines / P.lh + 1) & ~1, lines);
    if (!P.has_fbo && lines != P.lh) {
        P.has_fbo = gles1_backbuffer_setup(P.lw, P.lh, P.lw, P.lh);
        lines = P.lh;
    }
    P.lines = lines;
}

static void apply_resolution(void)
{
    const int screen = plat_get_screen_lines();
    const int whole = P.new_lines == 0;
    int lines = P.new_lines;

    P.new_lines = -1;
    if (P.fixed) return;
    if (whole || lines > screen) lines = screen;
#ifndef __ANDROID__
    if (P.new_window) {
        SDL_SetWindowFullscreen(P.win, whole ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        if (!whole) {
            SDL_Rect r;
            int w = P.lw * lines / P.lh, h = lines, top = 0;
            SDL_GetWindowBordersSize(P.win, &top, NULL, NULL, NULL);
            if (SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(P.win), &r) == 0) {
                r.h -= top;
                if (h > r.h) { w = w * r.h / h; h = r.h; }
                if (w > r.w) { h = h * r.w / w; w = r.w; }
            }
            SDL_RestoreWindow(P.win); /* a maximised window keeps its size */
            SDL_SetWindowSize(P.win, w, h);
            SDL_SetWindowPosition(P.win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        }
    }
#endif
    if (lines != P.lines) setup_backbuffer(lines);
}

static void *getproc(const char *name) { return SDL_GL_GetProcAddress(name); }

static void toggle_fullscreen(void)
{
    Uint32 f = SDL_GetWindowFlags(P.win);
    SDL_SetWindowFullscreen(P.win, (f & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

static int save_screenshot(const char *path, int dw, int dh)
{
    unsigned char *px = (unsigned char *)malloc((size_t)dw * (size_t)dh * 4);
    if (!px) return -1;
    gles1_read_pixels_rgba(0, 0, dw, dh, px);
    int rc = screenshot_write(path, px, dw, dh, 1);
    free(px);
    if (rc == 0) plat_log_info(TAG, "screenshot %dx%d -> %s", dw, dh, path);
    else plat_log_error(TAG, "screenshot write failed: %s", path);
    return rc;
}

/* The game fits itself to any landscape size. More than 720 lines only cost memory. */
#define SCREEN_LINES_MAX 720

static void logical_size_from_window(void)
{
    int w = 0, h = 0;

    SDL_GL_GetDrawableSize(P.win, &w, &h);
#ifdef __ANDROID__
    {
        /* The bars of the system still take their part of the window now */
        SDL_DisplayMode mode;
        if (SDL_GetDesktopDisplayMode(0, &mode) == 0 && mode.w > 0 && mode.h > 0) { w = mode.w; h = mode.h; }
    }
#endif
    if (w < h) { int t = w; w = h; h = t; } /* Android: not turned to landscape yet */
    if (h <= 0) { w = 800; h = 480; }
    P.lh = h < SCREEN_LINES_MAX ? h : SCREEN_LINES_MAX;
    P.lw = w * P.lh / h & ~1;
    plat_log_info(TAG, "game resolution %dx%d for a %dx%d screen", P.lw, P.lh, w, h);
}

static int create_window(const plat_app *app, const plat_config *cfg)
{
    if (cfg->gles) {
        SDL_SetHint(SDL_HINT_VIDEO_X11_FORCE_EGL, "1"); /* GLX may not know ES 1 */
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    } else {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    if (!cfg->gles) { /* used only in no-FBO fallback */
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    }

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (cfg->fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    P.win = SDL_CreateWindow(app->title ? app->title : "inotia4", SDL_WINDOWPOS_CENTERED,
                             SDL_WINDOWPOS_CENTERED, cfg->window_w, cfg->window_h, flags);
    if (!P.win) { plat_log_error(TAG, "SDL_CreateWindow: %s", SDL_GetError()); return -1; }
    P.gl = SDL_GL_CreateContext(P.win);
    if (!P.gl) { plat_log_error(TAG, "SDL_GL_CreateContext: %s", SDL_GetError()); return -1; }
    SDL_GL_MakeCurrent(P.win, P.gl);
    if (SDL_GL_SetSwapInterval(cfg->vsync ? 1 : 0) != 0 && cfg->vsync)
        plat_log_warn(TAG, "vsync unavailable: %s", SDL_GetError());
    if (gles1_compat_init(getproc) != 0) return -1;
    if (cfg->logical_w <= 0 || cfg->logical_h <= 0) logical_size_from_window();
    setup_backbuffer(P.lh);
    return 0;
}

int plat_run(const plat_app *app, const plat_config *cfg)
{
    memset(&P, 0, sizeof P);
    plat_log_set_level(cfg->verbose ? PLAT_LOG_VERBOSE : PLAT_LOG_INFO);
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"); /* input.c takes the fingers themselves */
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        plat_log_error(TAG, "SDL_Init: %s", SDL_GetError());
        return 1;
    }
    P.t0 = SDL_GetPerformanceCounter();
    P.lw = cfg->logical_w; P.lh = cfg->logical_h;
    P.new_lines = -1;
    P.fixed = cfg->max_frames > 0;
    int rc = 1;

    vfs_init(cfg->data_dir, cfg->save_dir);
    if (create_window(app, cfg) != 0) goto done;
    input_init();
    if (app->init && app->init(app->user) != 0) { plat_log_error(TAG, "app init failed"); goto done_input; }

    const double step = 1.0 / (double)cfg->update_hz;
    const int deterministic = cfg->max_frames > 0;
    double acc = 0.0, prev = plat_time();
    int frames = 0, paused = 0;

    while (!P.quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            plat_input_event pe;
            if (ev.type == SDL_QUIT) P.quit = 1;
            else if (ev.type == SDL_WINDOWEVENT) {
                int pause_now = -1;
                switch (ev.window.event) {
                case SDL_WINDOWEVENT_MINIMIZED: pause_now = 1; break;
                case SDL_WINDOWEVENT_RESTORED: pause_now = 0; break;
                default: break;
                }
                if (pause_now >= 0 && pause_now != paused && !deterministic) {
                    paused = pause_now;
                    if (app->pause) app->pause(app->user, paused);
                    prev = plat_time();
                    acc = 0;
                }
            } else if (ev.type == SDL_KEYDOWN &&
                       (ev.key.keysym.sym == SDLK_F11 ||
                        (ev.key.keysym.sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT)))) {
                toggle_fullscreen();
                continue;
            }
            if (input_translate(&ev, &pe) && app->input) app->input(app->user, &pe);
        }
        if (P.quit) break;
        if (paused) { SDL_WaitEventTimeout(NULL, 100); continue; }

        if (P.new_lines >= 0) apply_resolution();
        int dw, dh, ww, wh;
        SDL_GL_GetDrawableSize(P.win, &dw, &dh);
        SDL_GetWindowSize(P.win, &ww, &wh);

        /* --- fixed-timestep simulation --- */
        gles1_backbuffer_bind();
        if (deterministic) {
            if (app->update) app->update(app->user, step);
            acc = 0;
        } else {
            double now = plat_time();
            double dt = now - prev;
            prev = now;
            if (dt > 0.25) dt = 0.25; /* breakpoint / stall: don't spiral */
            acc += dt;
            int steps = 0;
            while (acc >= step && steps < 8) {
                if (app->update) app->update(app->user, step);
                acc -= step;
                steps++;
            }
            if (steps == 8) acc = 0;
        }

        /* --- render + present --- */
        if (app->render) app->render(app->user, acc / step);
        int changed = gles1_backbuffer_present(dw, dh, cfg->linear_filter);
        {
            int lx, ly, lw2, lh2;
            gles1_get_letterbox(&lx, &ly, &lw2, &lh2);
            input_set_mapping(P.lw, P.lh, lx, ly, lw2, lh2, dh, ww > 0 ? (float)dw / (float)ww : 1.0f);
        }
        frames++;
        int last = deterministic && frames >= cfg->max_frames;
        if (last && cfg->screenshot_path) save_screenshot(cfg->screenshot_path, dw, dh);
        if (changed) SDL_GL_SwapWindow(P.win);
        else SDL_Delay(1);
        if (last) P.quit = 1;
    }
    rc = 0;
    plat_log_info(TAG, "exiting after %d frames", frames);
    if (app->shutdown) app->shutdown(app->user);

done_input:
    input_shutdown();
done:
    gles1_compat_shutdown();
    if (P.gl) SDL_GL_DeleteContext(P.gl);
    if (P.win) SDL_DestroyWindow(P.win);
    vfs_shutdown();
    SDL_Quit();
    plat_log_shutdown();
    return rc;
}
