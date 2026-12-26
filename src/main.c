/* main.c - entry point.
 *
 * With game code linked (INOTIA_HAVE_GAME) it runs the Android wrapper
 * lifecycle on top of the CS platform layer, in the CWrapperActivity /
 * CWrapperKernel order (docs/platform-layer.md sections 2-3):
 *   CWrapperData init + screen size -> nativeStart -> nativeStartClet ->
 *   nativeProcess every tick (input ring, timers, deferred SDK answers) ->
 *   nativePauseClet/nativeResumeClet on minimise -> nativeDestroyClet ->
 *   nativeDestroy.
 *
 * `--test-scene` (or a build without game code) runs the shim test scene
 * instead: everything drawn with the GLES1 API exactly the way the game uses
 * it (GL_FIXED client arrays, glOrthox/glTranslatex/glRotatex, glColor4x,
 * glTexEnvx) through gles1_compat. No game assets.
 *
 *   inotia4 --test-scene --frames 10 --screenshot shot.png   # headless proof
 */
#include <GLES/gl.h>
#include <android/log.h>

#include "platform/platform.h"
#ifdef __ANDROID__
#include "platform/crash.h"
#endif
#ifdef INOTIA_HAVE_GAME
#include "cs_internal.h"
#include "game/core/autosave.h"
#endif
#if defined(__ANDROID__) && defined(INOTIA_HAVE_GAME)
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/mem.h"
#include "game/sys/memorytext.h"
#include "platform/vfs.h"
#endif

#include <SDL.h>
#include <stdlib.h>
#include <string.h>

#define F(x) ((GLfixed)((x) * 65536))

typedef struct {
    GLuint tex;
    int    tick;
    int    touch_x, touch_y, touching;
} Scene;

static int scene_init(void *user)
{
    Scene *s = (Scene *)user;
    /* 64x64 RGBA checker generated in code (8x8 cells, orange/teal). */
    enum { N = 64, CELL = 8 };
    static unsigned char px[N * N * 4];
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            int on = ((x / CELL) + (y / CELL)) & 1;
            unsigned char *p = px + (y * N + x) * 4;
            p[0] = on ? 240 : 20;  p[1] = on ? 140 : 160;
            p[2] = on ? 30 : 170;  p[3] = 255;
        }
    glGenTextures(1, &s->tex);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    __android_log_print(ANDROID_LOG_INFO, "scene", "GL_VERSION reported to game: %s",
                        (const char *)glGetString(GL_VERSION));
    return glGetError() == GL_NO_ERROR ? 0 : -1;
}

static void scene_update(void *user, double dt)
{
    (void)dt;
    ((Scene *)user)->tick++;
}

static void scene_render(void *user, double alpha)
{
    (void)alpha;
    Scene *s = (Scene *)user;
    int w, h;
    plat_get_logical_size(&w, &h);

    glViewport(0, 0, w, h);
    glClearColorx(F(0.10), F(0.10), F(0.18), F(1));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* 2D projection in logical pixels, origin top-left (typical for the game). */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthox(0, F(w), F(h), 0, F(-1), F(1));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* Quad 1: GL_FIXED positions + texcoords, glDrawArrays strip, rotating. */
    static const GLfixed quad_v[] = { F(-120), F(-120), F(120), F(-120), F(-120), F(120), F(120), F(120) };
    static const GLfixed quad_t[] = { 0, 0, F(4), 0, 0, F(4), F(4), F(4) };
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(2, GL_FIXED, 0, quad_v);
    glTexCoordPointer(2, GL_FIXED, 0, quad_t);
    glPushMatrix();
    glTranslatex(F(w / 3), F(h / 2), 0);
    glRotatex(F((s->tick * 3) % 360), 0, 0, F(1));
    glColor4x(F(1), F(1), F(1), F(1));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glPopMatrix();

    /* Quad 2: interleaved GL_FIXED xyz+uv with stride, GL_FIXED per-vertex
     * colors, indexed glDrawElements, scaled via glScalex. */
    static const GLfixed inter[] = {
        /*   x        y      z     u     v  */
        F(-1), F(-1), 0, 0,    0,
        F(1),  F(-1), 0, F(1), 0,
        F(1),  F(1),  0, F(1), F(1),
        F(-1), F(1),  0, 0,    F(1),
    };
    static const GLfixed colors[] = {
        F(1), F(0.3), F(0.3), F(1),  F(0.3), F(1), F(0.3), F(1),
        F(0.3), F(0.3), F(1), F(1),  F(1), F(1), F(1), F(0.6),
    };
    static const GLushort idx[] = { 0, 1, 2, 0, 2, 3 };
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FIXED, 5 * sizeof(GLfixed), inter);
    glTexCoordPointer(2, GL_FIXED, 5 * sizeof(GLfixed), inter + 3);
    glColorPointer(4, GL_FIXED, 0, colors);
    glPushMatrix();
    glTranslatex(F(w * 2 / 3), F(h / 2), 0);
    glScalex(F(110), F(110), F(1));
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, idx);
    glPopMatrix();
    glDisableClientState(GL_COLOR_ARRAY);

    /* Untextured touch marker (GL_SHORT vertices = native path). */
    glDisable(GL_TEXTURE_2D);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    if (s->touching) {
        GLshort m[8] = {
            (GLshort)(s->touch_x - 6), (GLshort)(s->touch_y - 6), (GLshort)(s->touch_x + 6), (GLshort)(s->touch_y - 6),
            (GLshort)(s->touch_x - 6), (GLshort)(s->touch_y + 6), (GLshort)(s->touch_x + 6), (GLshort)(s->touch_y + 6),
        };
        glVertexPointer(2, GL_SHORT, 0, m);
        glColor4x(F(1), F(1), 0, F(1));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    glDisableClientState(GL_VERTEX_ARRAY);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) __android_log_print(ANDROID_LOG_ERROR, "scene", "GL error 0x%x", err);
}

static void scene_input(void *user, const plat_input_event *ev)
{
    Scene *s = (Scene *)user;
    switch (ev->type) {
    case PIN_TOUCH_DOWN: case PIN_TOUCH_MOVE:
        s->touching = 1; s->touch_x = ev->x; s->touch_y = ev->y; break;
    case PIN_TOUCH_UP: s->touching = 0; break;
    case PIN_KEY_DOWN:
        __android_log_print(ANDROID_LOG_DEBUG, "scene", "key %d", ev->key);
        if (ev->key == AKEY_BACK) plat_request_quit();
        break;
    default: break;
    }
}

static void scene_shutdown(void *user)
{
    Scene *s = (Scene *)user;
    glDeleteTextures(1, &s->tex);
}

#ifdef INOTIA_HAVE_GAME
/* ---- the game: CWrapperKernel lifecycle ------------------------------------ */

typedef struct {
    int headless;
    int started;
} Game;

static int game_init(void *user)
{
    Game *g = (Game *)user;
    cs_config c;
    int lw, lh;

    plat_get_logical_size(&lw, &lh);
    cs_config_defaults(&c);
    c.display_w = lw;     /* GL drawing size the game sees */
    c.display_h = lh;
    c.device_w = lw;      /* window/letterbox scaling is the platform's job */
    c.device_h = lh;
    c.no_dialogs = g->headless;
    if (cs_platform_init(&c) != 0) return -1;   /* CWrapperData.nativeInitialize + nativeSetScreenSize */
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStart();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStartClet();
    g->started = 1;
    return 0;
}

/* One CWrapperTimer step: the game draws from its timer callbacks. */
static void game_update(void *user, double dt)
{
    (void)user; (void)dt;
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeProcess();
    cs_render_requested(1);
    if (cs_exit_requested()) plat_request_quit();
}

/* CFunction.convertDisplaytoOriginal: touches are queued in the game's
 * original 480x320 coordinates, whatever the size of the display is. */
static void push_touch(int type, const plat_input_event *ev)
{
    int w = (int)jWD_GetDisplayWidth(), h = (int)jWD_GetDisplayHeight();
    int x = ev->x < 0 ? 0 : ev->x > w ? w : ev->x;
    int y = ev->y < 0 ? 0 : ev->y > h ? h : ev->y;

    if (w <= 0 || h <= 0) return;
    jEventQueuePush(type, (int)(x * jWD_GetOriginalWidth() / w), (int)(y * jWD_GetOriginalHeight() / h),
                    ev->pointer + 1, 1);
}

/* CTouchListener / CWrapperActivity.onKeyDown|Up -> CEventHandler ring. */
static void game_input(void *user, const plat_input_event *ev)
{
    (void)user;
    if (cs_textinput_handle_event(ev)) return;
    switch (ev->type) {
    case PIN_TOUCH_DOWN: push_touch(JEV_TOUCH_PRESS, ev); break;
    case PIN_TOUCH_MOVE: push_touch(JEV_TOUCH_DRAG, ev); break;
    case PIN_TOUCH_UP:   push_touch(JEV_TOUCH_RELEASE, ev); break;
    case PIN_KEY_DOWN:
    case PIN_KEY_UP:
        /* Volume keys stayed with Android; BACK (4) is forwarded. */
        if (ev->key == AKEY_VOLUME_UP || ev->key == AKEY_VOLUME_DOWN) break;
        jEventQueuePush(ev->type == PIN_KEY_DOWN ? JEV_KEY_PRESS : JEV_KEY_RELEASE, ev->key, -1, 0xff, 0xff);
        break;
    default: break;
    }
}

static void game_pause(void *user, int paused)
{
    (void)user;
    if (paused) {
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePauseClet();
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativePause();
        cs_audio_pause_all(1);
    } else {
        cs_audio_pause_all(0);
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResume();
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeResumeClet();
    }
}

static void game_shutdown(void *user)
{
    Game *g = (Game *)user;
    if (!g->started) return;
    AUTOSAVE_SaveNow();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroyClet();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroy();
    cs_platform_shutdown();
}
#endif

#if defined(__ANDROID__) && defined(INOTIA_HAVE_GAME)
/* The trial of an update before it is installed (src/platform/android/update.c): this library,
 * out of the new APK, reads the game's data in a process without a window. 0: all is well,
 * else the step that failed. */
int inotia_engine_test(const char *data_dir, const char *save_dir)
{
    cs_config c;

    vfs_init(data_dir, save_dir);
    cs_config_defaults(&c);
    c.no_dialogs = 1;
    if (cs_platform_init(&c) != 0) return 1;
    MEM_Create();
    if (!EXCELDATA_Create()) return 2;
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    if (MEMORYTEXT_GetText(1)[0] == '\0' && MEMORYTEXT_GetText(2)[0] == '\0') return 3;
    if (!FILEPACK_Create()) return 4;
    for (int i = 0; i < FILEPACK_nCount; i++)
        if (!FILEPACK_Install(i)) return 5;
    FILEPACK_CreateComplete();
    if (!FILEPACK_Load()) return 6;
    if (cs_font_init(NULL) != 0) return 7;
    return 0;
}
#endif

int main(int argc, char **argv)
{
    plat_config cfg;
    int test_scene = 0;
    int nargs = 1;

    /* --test-scene and --crash-report are ours; everything else goes to plat_parse_args. */
    for (int i = 1; i < argc; i++) {
#ifdef __ANDROID__
        if (!strcmp(argv[i], "--crash-report") && i + 1 < argc) { plat_crash_install(argv[++i]); continue; }
#endif
        if (!strcmp(argv[i], "--test-scene")) test_scene = 1;
        else argv[nargs++] = argv[i];
    }
    argc = nargs;
#ifndef INOTIA_HAVE_GAME
    test_scene = 1;
#endif

    plat_config_defaults(&cfg);
    if (!test_scene) cfg.update_hz = 100;   /* the game's main timer is 10 ms */
    int r = plat_parse_args(&cfg, argc, argv);
    if (r != 0) return r > 0 ? 0 : 2;

    plat_app app;
    memset(&app, 0, sizeof app);
#ifdef INOTIA_HAVE_GAME
    if (!test_scene) {
        static Game game;
        game.headless = cfg.max_frames > 0;
        app.title = INOTIA_GAME_NAME; /* game-name.txt */
        app.user = &game;
        app.init = game_init;
        app.update = game_update;
        app.input = game_input;
        app.pause = game_pause;
        app.shutdown = game_shutdown;
        return plat_run(&app, &cfg);
    }
#endif
    static Scene scene;
    app.title = "Inotia 4 PC (shim test scene)";
    app.user = &scene;
    app.init = scene_init;
    app.update = scene_update;
    app.render = scene_render;
    app.input = scene_input;
    app.shutdown = scene_shutdown;
    return plat_run(&app, &cfg);
}
