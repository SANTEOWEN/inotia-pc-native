/* main.c - entry point. Until decompiled game code lands in src/game/, this
 * runs a shim test scene: everything is drawn with the GLES1 API exactly the
 * way the game uses it (GL_FIXED client arrays, glOrthox/glTranslatex/
 * glRotatex, glColor4x, glTexEnvx) through gles1_compat. No game assets.
 *
 *   inotia4 --frames 10 --screenshot shot.png   # headless proof
 */
#include <GLES/gl.h>
#include <android/log.h>

#include "platform/platform.h"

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

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_config_defaults(&cfg);
    int r = plat_parse_args(&cfg, argc, argv);
    if (r != 0) return r > 0 ? 0 : 2;

    static Scene scene;
    plat_app app;
    memset(&app, 0, sizeof app);
    app.title = "Inotia 4 PC (shim test scene)";
    app.user = &scene;
    app.init = scene_init;
    app.update = scene_update;
    app.render = scene_render;
    app.input = scene_input;
    app.shutdown = scene_shutdown;
    return plat_run(&app, &cfg);
}
