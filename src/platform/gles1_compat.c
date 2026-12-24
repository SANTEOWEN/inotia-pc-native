/*
 * gles1_compat.c - OpenGL ES 1.1 -> desktop OpenGL 2.1 (compat) shim.
 * See gles1_compat.h for the overview.
 *
 * On Android the driver is OpenGL ES 1.1 itself (S.es): the same code runs, with
 * the float variants of the double functions, and the offscreen framebuffer is
 * presented as a textured quad because ES 1.1 has no glBlitFramebuffer.
 */
#define GLES1_COMPAT_NO_REMAP
#include "gles1_compat.h"
#include "gles1_texdecode.h"
#include "log.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Desktop GL entry points use __stdcall on 32-bit Windows. */
#if defined(_WIN32) && !defined(_WIN64)
#define GLAPIENTRY __stdcall
#else
#define GLAPIENTRY
#endif

#define TAG "gles1"

typedef double GLdouble;

/* Desktop-only enums used internally */
#define GL_FRAMEBUFFER                0x8D40
#define GL_READ_FRAMEBUFFER           0x8CA8
#define GL_DRAW_FRAMEBUFFER           0x8CA9
#define GL_RENDERBUFFER               0x8D41
#define GL_COLOR_ATTACHMENT0          0x8CE0
#define GL_DEPTH_ATTACHMENT           0x8D00
#define GL_STENCIL_ATTACHMENT         0x8D20
#define GL_DEPTH24_STENCIL8           0x88F0
#define GL_DEPTH_COMPONENT16          0x81A5
#define GL_FRAMEBUFFER_COMPLETE       0x8CD5
#define GL_RGBA8                      0x8058
#define GL_DRAW_FRAMEBUFFER_BINDING   0x8CA6
#define GL_MAX_TEXTURE_COORDS         0x8871

/* ------------------------------------------------------------------------ */
/* Real driver entry points                                                 */
/* ------------------------------------------------------------------------ */
/* X(required, ret, name, params). required: 0, 1 or only by one of the two APIs */
#define DESKTOP_ONLY 2
#define ES_ONLY 3
#define REAL_FUNCS(X) \
  X(0, void, glActiveTexture, (GLenum)) \
  X(1, void, glAlphaFunc, (GLenum, GLclampf)) \
  X(1, void, glBindTexture, (GLenum, GLuint)) \
  X(1, void, glBlendFunc, (GLenum, GLenum)) \
  X(1, void, glClear, (GLbitfield)) \
  X(1, void, glClearColor, (GLclampf, GLclampf, GLclampf, GLclampf)) \
  X(DESKTOP_ONLY, void, glClearDepth, (GLdouble)) \
  X(1, void, glClearStencil, (GLint)) \
  X(0, void, glClientActiveTexture, (GLenum)) \
  X(1, void, glColor4f, (GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(1, void, glColor4ub, (GLubyte, GLubyte, GLubyte, GLubyte)) \
  X(1, void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) \
  X(1, void, glColorPointer, (GLint, GLenum, GLsizei, const GLvoid *)) \
  X(0, void, glCompressedTexImage2D, (GLenum, GLint, GLenum, GLsizei, GLsizei, GLint, GLsizei, const GLvoid *)) \
  X(0, void, glCompressedTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLsizei, const GLvoid *)) \
  X(1, void, glCopyTexImage2D, (GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint)) \
  X(1, void, glCopyTexSubImage2D, (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei)) \
  X(1, void, glCullFace, (GLenum)) \
  X(1, void, glDeleteTextures, (GLsizei, const GLuint *)) \
  X(1, void, glDepthFunc, (GLenum)) \
  X(1, void, glDepthMask, (GLboolean)) \
  X(DESKTOP_ONLY, void, glDepthRange, (GLdouble, GLdouble)) \
  X(1, void, glDisable, (GLenum)) \
  X(1, void, glDisableClientState, (GLenum)) \
  X(1, void, glDrawArrays, (GLenum, GLint, GLsizei)) \
  X(1, void, glDrawElements, (GLenum, GLsizei, GLenum, const GLvoid *)) \
  X(1, void, glEnable, (GLenum)) \
  X(1, void, glEnableClientState, (GLenum)) \
  X(1, void, glFinish, (void)) \
  X(1, void, glFlush, (void)) \
  X(1, void, glFogf, (GLenum, GLfloat)) \
  X(1, void, glFogfv, (GLenum, const GLfloat *)) \
  X(1, void, glFrontFace, (GLenum)) \
  X(DESKTOP_ONLY, void, glFrustum, (GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble)) \
  X(1, void, glGenTextures, (GLsizei, GLuint *)) \
  X(1, GLenum, glGetError, (void)) \
  X(1, void, glGetBooleanv, (GLenum, GLboolean *)) \
  X(1, void, glGetFloatv, (GLenum, GLfloat *)) \
  X(1, void, glGetIntegerv, (GLenum, GLint *)) \
  X(1, const GLubyte *, glGetString, (GLenum)) \
  X(1, void, glGetTexEnviv, (GLenum, GLenum, GLint *)) \
  X(1, void, glHint, (GLenum, GLenum)) \
  X(1, GLboolean, glIsEnabled, (GLenum)) \
  X(1, GLboolean, glIsTexture, (GLuint)) \
  X(1, void, glLightf, (GLenum, GLenum, GLfloat)) \
  X(1, void, glLightfv, (GLenum, GLenum, const GLfloat *)) \
  X(1, void, glLightModelf, (GLenum, GLfloat)) \
  X(1, void, glLightModelfv, (GLenum, const GLfloat *)) \
  X(1, void, glLineWidth, (GLfloat)) \
  X(1, void, glLoadIdentity, (void)) \
  X(1, void, glLoadMatrixf, (const GLfloat *)) \
  X(1, void, glLogicOp, (GLenum)) \
  X(1, void, glMaterialf, (GLenum, GLenum, GLfloat)) \
  X(1, void, glMaterialfv, (GLenum, GLenum, const GLfloat *)) \
  X(1, void, glMatrixMode, (GLenum)) \
  X(1, void, glMultMatrixf, (const GLfloat *)) \
  X(0, void, glMultiTexCoord4f, (GLenum, GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(1, void, glNormal3f, (GLfloat, GLfloat, GLfloat)) \
  X(1, void, glNormalPointer, (GLenum, GLsizei, const GLvoid *)) \
  X(DESKTOP_ONLY, void, glOrtho, (GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble)) \
  X(1, void, glPixelStorei, (GLenum, GLint)) \
  X(1, void, glPointSize, (GLfloat)) \
  X(1, void, glPolygonOffset, (GLfloat, GLfloat)) \
  X(1, void, glPopMatrix, (void)) \
  X(1, void, glPushMatrix, (void)) \
  X(1, void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid *)) \
  X(1, void, glRotatef, (GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(0, void, glSampleCoverage, (GLclampf, GLboolean)) \
  X(1, void, glScalef, (GLfloat, GLfloat, GLfloat)) \
  X(1, void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
  X(1, void, glShadeModel, (GLenum)) \
  X(1, void, glStencilFunc, (GLenum, GLint, GLuint)) \
  X(1, void, glStencilMask, (GLuint)) \
  X(1, void, glStencilOp, (GLenum, GLenum, GLenum)) \
  X(1, void, glTexCoordPointer, (GLint, GLenum, GLsizei, const GLvoid *)) \
  X(1, void, glTexEnvf, (GLenum, GLenum, GLfloat)) \
  X(1, void, glTexEnvfv, (GLenum, GLenum, const GLfloat *)) \
  X(1, void, glTexEnvi, (GLenum, GLenum, GLint)) \
  X(1, void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *)) \
  X(1, void, glTexParameterf, (GLenum, GLenum, GLfloat)) \
  X(1, void, glTexParameteri, (GLenum, GLenum, GLint)) \
  X(1, void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid *)) \
  X(1, void, glTranslatef, (GLfloat, GLfloat, GLfloat)) \
  X(1, void, glVertexPointer, (GLint, GLenum, GLsizei, const GLvoid *)) \
  X(1, void, glViewport, (GLint, GLint, GLsizei, GLsizei)) \
  /* what ES 1.1 has in place of the double functions */ \
  X(ES_ONLY, void, glClearDepthf, (GLclampf)) \
  X(ES_ONLY, void, glDepthRangef, (GLclampf, GLclampf)) \
  X(ES_ONLY, void, glFrustumf, (GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(ES_ONLY, void, glOrthof, (GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat)) \
  /* framebuffer objects (GL 3.0 / ARB_framebuffer_object; EXT fallback) */ \
  X(0, void, glGenFramebuffers, (GLsizei, GLuint *)) \
  X(0, void, glDeleteFramebuffers, (GLsizei, const GLuint *)) \
  X(0, void, glBindFramebuffer, (GLenum, GLuint)) \
  X(0, void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
  X(0, void, glFramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint)) \
  X(0, GLenum, glCheckFramebufferStatus, (GLenum)) \
  X(0, void, glGenRenderbuffers, (GLsizei, GLuint *)) \
  X(0, void, glDeleteRenderbuffers, (GLsizei, const GLuint *)) \
  X(0, void, glBindRenderbuffer, (GLenum, GLuint)) \
  X(0, void, glRenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei)) \
  X(0, void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum))

#define REAL_DECL_(req, ret, name, params) \
  typedef ret (GLAPIENTRY *PFN_##name) params; static PFN_##name r_##name;
REAL_FUNCS(REAL_DECL_)
#undef REAL_DECL_

/* ------------------------------------------------------------------------ */
/* Shim state                                                               */
/* ------------------------------------------------------------------------ */
#define MAX_TEX_UNITS 4

typedef struct {
    GLboolean   enabled;     /* by the game */
    GLboolean   driver_on;   /* in the driver, which gets only arrays that have a pointer */
    GLint       size;
    GLenum      type;
    GLsizei     stride;
    const void *ptr;
    float      *scratch;     /* converted floats */
    size_t      scratch_cap; /* in floats */
} ClientArray;

static struct {
    int         loaded;
    int         es;              /* the driver is OpenGL ES 1.1 */
    int         has_multitex;
    ClientArray vertex, normal, color, texcoord[MAX_TEX_UNITS];
    int         client_active_unit;
    int         active_unit;
    GLboolean   texture_2d[MAX_TEX_UNITS]; /* GL_TEXTURE_2D is enabled */
    int         max_units;

    /* "ES default framebuffer" */
    int         use_fbo;
    int         drawn;               /* something since the last present */
    GLuint      fbo, fbo_color, fbo_depth;
    int         fbo_tex_w, fbo_tex_h; /* powers of two with ES */
    int         logical_w, logical_h;
    int         render_w, render_h;  /* size of the picture in the FBO */
    int         lb_x, lb_y, lb_w, lb_h; /* letterbox rect in window pixels */
    float       fallback_scale;          /* only when !use_fbo */
    int         viewport[4];             /* of the game */
    char        info[256];
} S;

/* ------------------------------------------------------------------------ */
/* Loader                                                                   */
/* ------------------------------------------------------------------------ */
static void *load_one(gles1_getproc_fn gp, const char *name)
{
    char buf[96];
    void *p;
    if (S.es && strstr(name, "buffer")) { /* the plain names belong to ES 2 */
        snprintf(buf, sizeof buf, "%sOES", name);
        if ((p = gp(buf)) != NULL) return p;
    }
    if ((p = gp(name)) != NULL) return p;
    snprintf(buf, sizeof buf, "%sARB", name);
    if ((p = gp(buf)) != NULL) return p;
    snprintf(buf, sizeof buf, "%sEXT", name);
    if ((p = gp(buf)) != NULL) return p;
    snprintf(buf, sizeof buf, "%sOES", name);
    return gp(buf);
}

int gles1_compat_init(gles1_getproc_fn getproc)
{
    int missing = 0;
    const char *version;
    memset(&S, 0, sizeof S);
    /* The version string decides: some loaders give an address for every name. */
    r_glGetString = (PFN_glGetString)getproc("glGetString");
    version = r_glGetString ? (const char *)r_glGetString(GL_VERSION) : NULL;
    S.es = version && strncmp(version, "OpenGL ES", 9) == 0;
#define REAL_LOAD_(req, ret, name, params) \
    r_##name = (PFN_##name)load_one(getproc, #name); \
    if (!r_##name && (req == 1 || req == (S.es ? ES_ONLY : DESKTOP_ONLY))) { plat_log_error(TAG, "missing required GL function %s", #name); missing++; }
    REAL_FUNCS(REAL_LOAD_)
#undef REAL_LOAD_
    if (missing) return -1;

    S.has_multitex = r_glActiveTexture && r_glClientActiveTexture && r_glMultiTexCoord4f;
    S.max_units = 1;
    if (S.has_multitex) {
        GLint n = 1;
        r_glGetIntegerv(GL_MAX_TEXTURE_UNITS, &n);
        S.max_units = n < 1 ? 1 : (n > MAX_TEX_UNITS ? MAX_TEX_UNITS : n);
    }
    for (int i = 0; i < MAX_TEX_UNITS; i++) {
        S.texcoord[i].size = 4; S.texcoord[i].type = GL_FLOAT;
    }
    S.vertex.size = 4; S.vertex.type = GL_FLOAT;
    S.color.size = 4;  S.color.type = GL_FLOAT;
    S.normal.size = 3; S.normal.type = GL_FLOAT;
    S.fallback_scale = 1.0f;

    snprintf(S.info, sizeof S.info, "%s | %s | %s",
             (const char *)r_glGetString(GL_VENDOR),
             (const char *)r_glGetString(GL_RENDERER),
             (const char *)r_glGetString(GL_VERSION));
    S.loaded = 1;
    plat_log_info(TAG, "%s: %s (tex units %d)", S.es ? "OpenGL ES" : "desktop GL", S.info, S.max_units);
    return 0;
}

const char *gles1_driver_info(void) { return S.info; }

static void free_scratch(ClientArray *a) { free(a->scratch); a->scratch = NULL; a->scratch_cap = 0; }

void gles1_compat_shutdown(void)
{
    if (!S.loaded) return;
    if (S.fbo) r_glDeleteFramebuffers(1, &S.fbo);
    if (S.fbo_depth) r_glDeleteRenderbuffers(1, &S.fbo_depth);
    if (S.fbo_color) r_glDeleteTextures(1, &S.fbo_color);
    free_scratch(&S.vertex); free_scratch(&S.normal); free_scratch(&S.color);
    for (int i = 0; i < MAX_TEX_UNITS; i++) free_scratch(&S.texcoord[i]);
    memset(&S, 0, sizeof S);
}

/* ------------------------------------------------------------------------ */
/* Offscreen default framebuffer + letterbox present                        */
/* ------------------------------------------------------------------------ */
static void apply_viewport(void);

int gles1_backbuffer_setup(int logical_w, int logical_h, int w, int h)
{
    S.logical_w = logical_w; S.logical_h = logical_h;
    S.render_w = w; S.render_h = h;
    if (!(r_glGenFramebuffers && r_glBindFramebuffer && r_glFramebufferTexture2D &&
          r_glFramebufferRenderbuffer && r_glCheckFramebufferStatus && r_glGenRenderbuffers &&
          r_glBindRenderbuffer && r_glRenderbufferStorage && (S.es || r_glBlitFramebuffer))) {
        plat_log_warn(TAG, "no framebuffer objects; rendering straight to window (glCopyTex* may be off)");
        S.use_fbo = 0;
        return 0;
    }
    if (!S.fbo) {
        r_glGenFramebuffers(1, &S.fbo);
        r_glGenTextures(1, &S.fbo_color);
        r_glGenRenderbuffers(1, &S.fbo_depth);
    }
    GLint prev_tex = 0;
    S.fbo_tex_w = w;
    S.fbo_tex_h = h;
    if (S.es) {
        while (r_glGetError() != GL_NO_ERROR) {}
        for (S.fbo_tex_w = 1; S.fbo_tex_w < w; S.fbo_tex_w *= 2) {}
        for (S.fbo_tex_h = 1; S.fbo_tex_h < h; S.fbo_tex_h *= 2) {}
    }
    r_glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev_tex);
    r_glBindTexture(GL_TEXTURE_2D, S.fbo_color);
    r_glTexImage2D(GL_TEXTURE_2D, 0, S.es ? GL_RGBA : GL_RGBA8, S.fbo_tex_w, S.fbo_tex_h, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, NULL);
    r_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    r_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    r_glBindTexture(GL_TEXTURE_2D, (GLuint)prev_tex);

    r_glBindRenderbuffer(GL_RENDERBUFFER, S.fbo_depth);
    r_glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, S.fbo_tex_w, S.fbo_tex_h);
    r_glBindRenderbuffer(GL_RENDERBUFFER, 0);

    r_glBindFramebuffer(GL_FRAMEBUFFER, S.fbo);
    r_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, S.fbo_color, 0);
    r_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, S.fbo_depth);
    r_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, S.fbo_depth);
    GLenum st = r_glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (st != GL_FRAMEBUFFER_COMPLETE && S.es) {
        /* GL_OES_packed_depth_stencil is optional: try 16 bit depth, no stencil */
        r_glBindRenderbuffer(GL_RENDERBUFFER, S.fbo_depth);
        r_glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, S.fbo_tex_w, S.fbo_tex_h);
        r_glBindRenderbuffer(GL_RENDERBUFFER, 0);
        r_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, 0);
        while (r_glGetError() != GL_NO_ERROR) {}
        st = r_glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    if (st != GL_FRAMEBUFFER_COMPLETE) {
        plat_log_warn(TAG, "FBO incomplete (0x%x); falling back to window rendering. %s", st,
                      (const char *)r_glGetString(GL_EXTENSIONS));
        r_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        S.use_fbo = 0;
        return 0;
    }
    S.use_fbo = 1;
    if (S.viewport[2] > 0) { /* the size changed while the game runs */
        apply_viewport();
    } else {
        r_glViewport(0, 0, w, h);
    }
    plat_log_info(TAG, "offscreen ES framebuffer %dx%d", w, h);
    return 1;
}

void gles1_backbuffer_bind(void)
{
    if (S.use_fbo) r_glBindFramebuffer(GL_FRAMEBUFFER, S.fbo);
}

/* A length of the game in pixels of the framebuffer, which can have more or less of them */
#define RENDER_X(x) ((x) * S.render_w / S.logical_w)
#define RENDER_Y(y) ((y) * S.render_h / S.logical_h)

static void apply_viewport(void)
{
    const int *v = S.viewport;
    const float s = S.fallback_scale;

    if (S.logical_w == 0) { r_glViewport(v[0], v[1], v[2], v[3]); return; }
    if (S.use_fbo) {
        r_glViewport(RENDER_X(v[0]), RENDER_Y(v[1]), RENDER_X(v[2]), RENDER_Y(v[3]));
        return;
    }
    r_glViewport(S.lb_x + (GLint)((float)v[0] * s), S.lb_y + (GLint)((float)v[1] * s),
                 (GLsizei)((float)v[2] * s + 0.5f), (GLsizei)((float)v[3] * s + 0.5f));
}

static void compute_letterbox(int ww, int wh)
{
    const int old[4] = { S.lb_x, S.lb_y, S.lb_w, S.lb_h };

    int lw = S.logical_w > 0 ? S.logical_w : ww;
    int lh = S.logical_h > 0 ? S.logical_h : wh;
    /* fit preserving aspect ratio */
    if ((long long)ww * lh <= (long long)wh * lw) {
        S.lb_w = ww;
        S.lb_h = (int)((long long)ww * lh / lw);
    } else {
        S.lb_h = wh;
        S.lb_w = (int)((long long)wh * lw / lh);
    }
    S.lb_x = (ww - S.lb_w) / 2;
    S.lb_y = (wh - S.lb_h) / 2;
    S.fallback_scale = (float)S.lb_w / (float)lw;
    /* The game sets its viewport once, the window can still change. */
    if (!S.use_fbo && S.viewport[2] > 0 &&
        (old[0] != S.lb_x || old[1] != S.lb_y || old[2] != S.lb_w || old[3] != S.lb_h))
        apply_viewport();
}

/* ES 1.1: the picture as a quad over the letterbox rect, which is the viewport.
 * All state it changes is put back. */
static void present_quad(int linear)
{
    static const GLenum caps[] = { GL_ALPHA_TEST, GL_BLEND, GL_COLOR_LOGIC_OP, GL_CULL_FACE, GL_DEPTH_TEST,
                                   GL_FOG, GL_LIGHTING, GL_STENCIL_TEST };
    static const GLfloat xy[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
    const GLfloat u = (GLfloat)S.render_w / (GLfloat)S.fbo_tex_w, v = (GLfloat)S.render_h / (GLfloat)S.fbo_tex_h;
    const GLfloat uv[] = { 0, 0, u, 0, 0, v, u, v };
    GLboolean on[sizeof caps / sizeof caps[0]], unit_on[MAX_TEX_UNITS] = { 0 };
    GLfloat matrix[3][16], color[4];
    GLint mode, unit = GL_TEXTURE0, tex, env;

    for (size_t i = 0; i < sizeof caps / sizeof caps[0]; i++) {
        on[i] = r_glIsEnabled(caps[i]);
        if (on[i]) r_glDisable(caps[i]);
    }
    if (S.has_multitex) {
        r_glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
        for (int i = S.max_units - 1; i >= 0; i--) {
            r_glActiveTexture(GL_TEXTURE0 + (GLenum)i);
            unit_on[i] = r_glIsEnabled(GL_TEXTURE_2D);
            if (i > 0 && unit_on[i]) r_glDisable(GL_TEXTURE_2D);
            r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)i);
            if (i > 0 && S.texcoord[i].driver_on) r_glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }
    } else {
        unit_on[0] = r_glIsEnabled(GL_TEXTURE_2D);
    }
    r_glEnable(GL_TEXTURE_2D);
    r_glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
    r_glBindTexture(GL_TEXTURE_2D, S.fbo_color);
    r_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    r_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    r_glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &env);
    r_glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    r_glGetFloatv(GL_CURRENT_COLOR, color);
    r_glGetIntegerv(GL_MATRIX_MODE, &mode);
    r_glGetFloatv(GL_MODELVIEW_MATRIX, matrix[0]);
    r_glGetFloatv(GL_PROJECTION_MATRIX, matrix[1]);
    r_glGetFloatv(GL_TEXTURE_MATRIX, matrix[2]);
    for (GLenum m = 0; m < 3; m++) {
        r_glMatrixMode(GL_MODELVIEW + m); /* MODELVIEW, PROJECTION, TEXTURE */
        r_glLoadIdentity();
    }

    r_glDisableClientState(GL_COLOR_ARRAY);
    r_glDisableClientState(GL_NORMAL_ARRAY);
    r_glEnableClientState(GL_VERTEX_ARRAY);
    r_glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    r_glVertexPointer(2, GL_FLOAT, 0, xy);
    r_glTexCoordPointer(2, GL_FLOAT, 0, uv);
    r_glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    for (GLenum m = 0; m < 3; m++) {
        r_glMatrixMode(GL_MODELVIEW + m);
        r_glLoadMatrixf(matrix[m]);
    }
    r_glMatrixMode((GLenum)mode);
    r_glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, env);
    r_glBindTexture(GL_TEXTURE_2D, (GLuint)tex);
    if (!unit_on[0]) r_glDisable(GL_TEXTURE_2D);
    for (int i = 1; i < S.max_units; i++) {
        r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)i);
        if (S.texcoord[i].driver_on) r_glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        r_glActiveTexture(GL_TEXTURE0 + (GLenum)i);
        if (unit_on[i]) r_glEnable(GL_TEXTURE_2D);
    }
    if (S.has_multitex) {
        r_glClientActiveTexture(GL_TEXTURE0);
        r_glActiveTexture((GLenum)unit);
    }
    if (!S.texcoord[0].driver_on) r_glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    if (S.has_multitex) r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)S.client_active_unit);
    if (!S.vertex.driver_on) r_glDisableClientState(GL_VERTEX_ARRAY);
    if (S.normal.driver_on) r_glEnableClientState(GL_NORMAL_ARRAY);
    if (S.color.driver_on) r_glEnableClientState(GL_COLOR_ARRAY);
    r_glColor4f(color[0], color[1], color[2], color[3]);
    for (size_t i = 0; i < sizeof caps / sizeof caps[0]; i++)
        if (on[i]) r_glEnable(caps[i]);
}

int gles1_backbuffer_present(int ww, int wh, int linear)
{
    const int drawn = S.drawn;

    S.drawn = 0;
    compute_letterbox(ww, wh);
    if (!S.use_fbo) return drawn; /* swapping buffers again would show an older picture */

    GLboolean scissor = r_glIsEnabled(GL_SCISSOR_TEST);
    GLfloat cc[4];
    GLboolean cmask[4];
    r_glGetFloatv(GL_COLOR_CLEAR_VALUE, cc);
    r_glGetBooleanv(GL_COLOR_WRITEMASK, cmask);
    if (scissor) r_glDisable(GL_SCISSOR_TEST);
    r_glColorMask(1, 1, 1, 1);

    r_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    r_glViewport(0, 0, ww, wh);
    r_glClearColor(0, 0, 0, 1);
    r_glClear(GL_COLOR_BUFFER_BIT);
    if (S.es) {
        r_glViewport(S.lb_x, S.lb_y, S.lb_w, S.lb_h);
        present_quad(linear);
    } else {
        r_glBindFramebuffer(GL_READ_FRAMEBUFFER, S.fbo);
        r_glBlitFramebuffer(0, 0, S.render_w, S.render_h,
                            S.lb_x, S.lb_y, S.lb_x + S.lb_w, S.lb_y + S.lb_h,
                            GL_COLOR_BUFFER_BIT, linear ? GL_LINEAR : GL_NEAREST);
        r_glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    }

    r_glClearColor(cc[0], cc[1], cc[2], cc[3]);
    r_glColorMask(cmask[0], cmask[1], cmask[2], cmask[3]);
    if (scissor) r_glEnable(GL_SCISSOR_TEST);
    /* The game's viewport lives in FBO space; restore it on next bind. */
    return 1;
}

void gles1_get_letterbox(int *x, int *y, int *w, int *h)
{
    if (x) *x = S.lb_x;
    if (y) *y = S.lb_y;
    if (w) *w = S.lb_w;
    if (h) *h = S.lb_h;
}

void gles1_read_pixels_rgba(int x, int y, int w, int h, void *out)
{
    r_glPixelStorei(GL_PACK_ALIGNMENT, 1);
    r_glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out);
    r_glPixelStorei(GL_PACK_ALIGNMENT, 4);
}

/* ------------------------------------------------------------------------ */
/* Client arrays: GL_FIXED / GL_BYTE -> float at draw time                  */
/* ------------------------------------------------------------------------ */
static size_t type_size(GLenum t)
{
    switch (t) {
    case GL_BYTE: case GL_UNSIGNED_BYTE: return 1;
    case GL_SHORT: case GL_UNSIGNED_SHORT: return 2;
    case GL_FIXED: case GL_FLOAT: case GL_INT: case GL_UNSIGNED_INT: return 4;
    default: return 4;
    }
}

static void set_array(ClientArray *a, GLint size, GLenum type, GLsizei stride, const void *ptr)
{
    a->size = size; a->type = type; a->stride = stride; a->ptr = ptr;
}

/* Does the driver accept this type for this array kind? ES has no BYTE and SHORT colors. */
enum { ARR_VERTEX, ARR_NORMAL, ARR_COLOR, ARR_TEXCOORD };
static int native_ok(int kind, GLenum type)
{
    switch (type) {
    case GL_FLOAT: return 1;
    case GL_SHORT: return !(S.es && kind == ARR_COLOR);
    case GL_UNSIGNED_BYTE: return kind == ARR_COLOR;
    case GL_BYTE: return kind == ARR_NORMAL || (kind == ARR_COLOR && !S.es);
    default: return 0; /* GL_FIXED never */
    }
}

static const float *convert_array(ClientArray *a, GLint first, GLsizei count)
{
    size_t comps = (size_t)a->size;
    size_t need = (size_t)(first + count) * comps;
    if (need > a->scratch_cap) {
        size_t cap = need + need / 2 + 64;
        float *p = (float *)realloc(a->scratch, cap * sizeof(float));
        if (!p) return NULL;
        a->scratch = p; a->scratch_cap = cap;
    }
    size_t esz = type_size(a->type);
    size_t stride = a->stride ? (size_t)a->stride : esz * comps;
    const unsigned char *base = (const unsigned char *)a->ptr;
    float *dst = a->scratch + (size_t)first * comps;
    for (GLint i = first; i < first + count; i++) {
        const unsigned char *src = base + (size_t)i * stride;
        for (size_t c = 0; c < comps; c++) {
            float v;
            switch (a->type) {
            case GL_FIXED: { int32_t x; memcpy(&x, src + c * 4, 4); v = (float)x * (1.0f / 65536.0f); } break;
            case GL_BYTE:  v = (float)((const int8_t *)src)[c]; break;
            case GL_UNSIGNED_BYTE: v = (float)src[c]; break;
            case GL_SHORT: { int16_t s; memcpy(&s, src + c * 2, 2); v = (float)s; } break;
            default: { memcpy(&v, src + c * 4, 4); } break;
            }
            *dst++ = v;
        }
    }
    return a->scratch;
}

/* Texture coordinates of a unit without a texture have no effect, but the ES 1.1
 * driver of the Android emulator still reads the old texture with them. */
static GLboolean array_wanted(const ClientArray *a)
{
    if (!a->enabled || !a->ptr) return GL_FALSE;
    if (a >= S.texcoord && a < S.texcoord + MAX_TEX_UNITS) return S.texture_2d[a - S.texcoord];
    return GL_TRUE;
}

/* The game leaves arrays enabled that never got a pointer. Drivers may refuse to draw then. */
static void sync_array(ClientArray *a, GLenum array)
{
    const GLboolean on = array_wanted(a);

    if (on == a->driver_on) return;
    if (on) r_glEnableClientState(array);
    else r_glDisableClientState(array);
    a->driver_on = on;
}

static void sync_texcoord_array(int unit)
{
    if (array_wanted(&S.texcoord[unit]) == S.texcoord[unit].driver_on) return;
    if (S.has_multitex) r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)unit);
    sync_array(&S.texcoord[unit], GL_TEXTURE_COORD_ARRAY);
    if (S.has_multitex) r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)S.client_active_unit);
}

#if defined(__SANITIZE_ADDRESS__)
/* The driver is not built with the address sanitizer: read what it will read. */
static void check_array(const ClientArray *a, GLint first, GLsizei count)
{
    const int size = a->size * type_size(a->type);
    const int stride = a->stride ? a->stride : size;
    volatile GLubyte sum = 0;

    if (!a->enabled || !a->ptr) return;
    for (GLsizei i = first; i < first + count; i++)
        for (int k = 0; k < size; k++) sum = (GLubyte)(sum + ((const GLubyte *)a->ptr)[i * stride + k]);
}
#endif

static void apply_arrays(GLint first, GLsizei count)
{
    ClientArray *a;
    sync_array(&S.vertex, GL_VERTEX_ARRAY);
    sync_array(&S.normal, GL_NORMAL_ARRAY);
    sync_array(&S.color, GL_COLOR_ARRAY);
    for (int u = 0; u < S.max_units; u++) sync_texcoord_array(u);
    S.drawn = 1;
#if defined(__SANITIZE_ADDRESS__)
    check_array(&S.vertex, first, count);
    check_array(&S.normal, first, count);
    check_array(&S.color, first, count);
    for (int u = 0; u < S.max_units; u++)
        if (array_wanted(&S.texcoord[u])) check_array(&S.texcoord[u], first, count);
#endif
    a = &S.vertex;
    if (a->enabled && a->ptr) {
        if (native_ok(ARR_VERTEX, a->type)) r_glVertexPointer(a->size, a->type, a->stride, a->ptr);
        else r_glVertexPointer(a->size, GL_FLOAT, 0, convert_array(a, first, count));
    }
    a = &S.normal;
    if (a->enabled && a->ptr) {
        if (native_ok(ARR_NORMAL, a->type)) r_glNormalPointer(a->type, a->stride, a->ptr);
        else { a->size = 3; r_glNormalPointer(GL_FLOAT, 0, convert_array(a, first, count)); }
    }
    a = &S.color;
    if (a->enabled && a->ptr) {
        if (native_ok(ARR_COLOR, a->type)) r_glColorPointer(a->size, a->type, a->stride, a->ptr);
        else r_glColorPointer(a->size, GL_FLOAT, 0, convert_array(a, first, count));
    }
    for (int u = 0; u < S.max_units; u++) {
        a = &S.texcoord[u];
        if (!(a->enabled && a->ptr)) continue;
        if (S.has_multitex) r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)u);
        if (native_ok(ARR_TEXCOORD, a->type)) r_glTexCoordPointer(a->size, a->type, a->stride, a->ptr);
        else r_glTexCoordPointer(a->size, GL_FLOAT, 0, convert_array(a, first, count));
    }
    if (S.has_multitex) r_glClientActiveTexture(GL_TEXTURE0 + (GLenum)S.client_active_unit);
}

static ClientArray *array_for_cap(GLenum array)
{
    switch (array) {
    case GL_VERTEX_ARRAY: return &S.vertex;
    case GL_NORMAL_ARRAY: return &S.normal;
    case GL_COLOR_ARRAY: return &S.color;
    case GL_TEXTURE_COORD_ARRAY: return &S.texcoord[S.client_active_unit];
    default: return NULL;
    }
}

void gles1_glEnableClientState(GLenum array)
{
    ClientArray *a = array_for_cap(array);
    if (a) a->enabled = GL_TRUE;
    else r_glEnableClientState(array);
}
void gles1_glDisableClientState(GLenum array)
{
    ClientArray *a = array_for_cap(array);
    if (a) a->enabled = GL_FALSE;
    else r_glDisableClientState(array);
}
void gles1_glVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)
{ set_array(&S.vertex, size, type, stride, ptr); }
void gles1_glNormalPointer(GLenum type, GLsizei stride, const GLvoid *ptr)
{ set_array(&S.normal, 3, type, stride, ptr); }
void gles1_glColorPointer(GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)
{ set_array(&S.color, size, type, stride, ptr); }
void gles1_glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const GLvoid *ptr)
{ set_array(&S.texcoord[S.client_active_unit], size, type, stride, ptr); }

void gles1_glClientActiveTexture(GLenum texture)
{
    int u = (int)(texture - GL_TEXTURE0);
    if (u < 0 || u >= MAX_TEX_UNITS) return;
    S.client_active_unit = u;
    if (r_glClientActiveTexture) r_glClientActiveTexture(texture);
}
void gles1_glActiveTexture(GLenum texture)
{
    int u = (int)(texture - GL_TEXTURE0);
    if (u >= 0 && u < MAX_TEX_UNITS) S.active_unit = u;
    if (r_glActiveTexture) r_glActiveTexture(texture);
}

void gles1_glDrawArrays(GLenum mode, GLint first, GLsizei count)
{
    if (count <= 0) return;
    apply_arrays(first, count);
    r_glDrawArrays(mode, first, count);
}

void gles1_glDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices)
{
    if (count <= 0 || !indices) return;
    GLsizei maxi = 0;
    for (GLsizei i = 0; i < count; i++) {
        GLsizei v;
        if (type == GL_UNSIGNED_BYTE) v = ((const GLubyte *)indices)[i];
        else if (type == GL_UNSIGNED_SHORT) v = ((const GLushort *)indices)[i];
        else v = (GLsizei)((const GLuint *)indices)[i];
        if (v > maxi) maxi = v;
    }
    apply_arrays(0, maxi + 1);
    r_glDrawElements(mode, count, type, indices);
}

void gles1_glGetPointerv(GLenum pname, GLvoid **params)
{
    switch (pname) {
    case GL_VERTEX_ARRAY_POINTER: *params = (GLvoid *)S.vertex.ptr; break;
    case GL_NORMAL_ARRAY_POINTER: *params = (GLvoid *)S.normal.ptr; break;
    case GL_COLOR_ARRAY_POINTER: *params = (GLvoid *)S.color.ptr; break;
    case GL_TEXTURE_COORD_ARRAY_POINTER: *params = (GLvoid *)S.texcoord[S.client_active_unit].ptr; break;
    default: *params = NULL; break;
    }
}

/* ------------------------------------------------------------------------ */
/* Queries                                                                  */
/* ------------------------------------------------------------------------ */
static int shim_query_int(GLenum pname, GLint *out)
{
    ClientArray *tc = &S.texcoord[S.client_active_unit];
    switch (pname) {
    case GL_IMPLEMENTATION_COLOR_READ_TYPE_OES:   *out = GL_UNSIGNED_BYTE; return 1;
    case GL_IMPLEMENTATION_COLOR_READ_FORMAT_OES: *out = GL_RGBA; return 1;
    case GL_NUM_COMPRESSED_TEXTURE_FORMATS:       *out = 11; return 1;
    case GL_COMPRESSED_TEXTURE_FORMATS:
        for (int i = 0; i < 10; i++) out[i] = (GLint)(GL_PALETTE4_RGB8_OES + (GLenum)i);
        out[10] = GL_ETC1_RGB8_OES;
        return 1;
    case GL_MAX_TEXTURE_UNITS: *out = S.max_units; return 1;
    case GL_CLIENT_ACTIVE_TEXTURE: *out = (GLint)(GL_TEXTURE0 + (GLenum)S.client_active_unit); return 1;
    case GL_VERTEX_ARRAY_SIZE: *out = S.vertex.size; return 1;
    case GL_VERTEX_ARRAY_TYPE: *out = (GLint)S.vertex.type; return 1;
    case GL_VERTEX_ARRAY_STRIDE: *out = S.vertex.stride; return 1;
    case GL_NORMAL_ARRAY_TYPE: *out = (GLint)S.normal.type; return 1;
    case GL_NORMAL_ARRAY_STRIDE: *out = S.normal.stride; return 1;
    case GL_COLOR_ARRAY_SIZE: *out = S.color.size; return 1;
    case GL_COLOR_ARRAY_TYPE: *out = (GLint)S.color.type; return 1;
    case GL_COLOR_ARRAY_STRIDE: *out = S.color.stride; return 1;
    case GL_TEXTURE_COORD_ARRAY_SIZE: *out = tc->size; return 1;
    case GL_TEXTURE_COORD_ARRAY_TYPE: *out = (GLint)tc->type; return 1;
    case GL_TEXTURE_COORD_ARRAY_STRIDE: *out = tc->stride; return 1;
    default: return 0;
    }
}

void gles1_glGetIntegerv(GLenum pname, GLint *params)
{
    if (shim_query_int(pname, params)) return;
    r_glGetIntegerv(pname, params);
}

void gles1_glGetBooleanv(GLenum pname, GLboolean *params)
{
    GLint v[16];
    if (pname != GL_COMPRESSED_TEXTURE_FORMATS && shim_query_int(pname, v)) { *params = v[0] != 0; return; }
    r_glGetBooleanv(pname, params);
}

/* Number of values glGet returns for a pname (only the ones that matter). */
static int get_count(GLenum pname)
{
    switch (pname) {
    case GL_MODELVIEW_MATRIX: case GL_PROJECTION_MATRIX: case GL_TEXTURE_MATRIX: return 16;
    case GL_VIEWPORT: case GL_SCISSOR_BOX: case GL_COLOR_CLEAR_VALUE: case GL_COLOR_WRITEMASK:
    case GL_CURRENT_COLOR: case GL_CURRENT_TEXTURE_COORDS: case GL_LIGHT_MODEL_AMBIENT:
    case GL_FOG_COLOR: return 4;
    case GL_CURRENT_NORMAL: return 3;
    case GL_DEPTH_RANGE: case GL_ALIASED_POINT_SIZE_RANGE: case GL_ALIASED_LINE_WIDTH_RANGE:
    case GL_SMOOTH_POINT_SIZE_RANGE: case GL_SMOOTH_LINE_WIDTH_RANGE: case GL_MAX_VIEWPORT_DIMS: return 2;
    default: return 1;
    }
}

void gles1_glGetFloatv(GLenum pname, GLfloat *params)
{
    GLint v[16];
    if (pname != GL_COMPRESSED_TEXTURE_FORMATS && shim_query_int(pname, v)) { *params = (GLfloat)v[0]; return; }
    r_glGetFloatv(pname, params);
}

void gles1_glGetFixedv(GLenum pname, GLfixed *params)
{
    GLfloat f[16];
    int n = get_count(pname);
    gles1_glGetFloatv(pname, f);
    for (int i = 0; i < n; i++) params[i] = (GLfixed)(f[i] * 65536.0f);
}

GLboolean gles1_glIsEnabled(GLenum cap)
{
    ClientArray *a = array_for_cap(cap);
    if (a) return a->enabled;
    return r_glIsEnabled(cap);
}

const GLubyte *gles1_glGetString(GLenum name)
{
    static const char ver[] = "OpenGL ES-CM 1.1 (inotia-pc-native gles1_compat)";
    static const char ext[] =
        "GL_OES_compressed_paletted_texture GL_OES_compressed_ETC1_RGB8_texture "
        "GL_OES_read_format GL_OES_element_index_uint GL_OES_point_sprite "
        "GL_OES_byte_coordinates GL_OES_fixed_point GL_OES_single_precision "
        "GL_OES_matrix_get GL_EXT_texture_format_BGRA8888";
    if (name == GL_VERSION) return (const GLubyte *)ver;
    if (name == GL_EXTENSIONS) return (const GLubyte *)ext;
    return r_glGetString(name);
}

GLenum gles1_glGetError(void) { return r_glGetError(); }

/* ------------------------------------------------------------------------ */
/* Textures                                                                 */
/* ------------------------------------------------------------------------ */
void gles1_glBindTexture(GLenum target, GLuint texture) { r_glBindTexture(target, texture); }
void gles1_glGenTextures(GLsizei n, GLuint *t) { r_glGenTextures(n, t); }
void gles1_glDeleteTextures(GLsizei n, const GLuint *t) { r_glDeleteTextures(n, t); }
GLboolean gles1_glIsTexture(GLuint t) { return r_glIsTexture(t); }

void gles1_glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei w, GLsizei h,
                        GLint border, GLenum format, GLenum type, const GLvoid *pixels)
{
    /* ES requires internalformat == format; desktop accepts the same unsized
     * enums. BGRA_EXT as internal format is not valid on desktop. */
    if (internalformat == (GLint)GL_BGRA_EXT) internalformat = GL_RGBA;
    r_glTexImage2D(target, level, internalformat, w, h, border, format, type, pixels);
}

void gles1_glTexSubImage2D(GLenum target, GLint level, GLint xo, GLint yo, GLsizei w, GLsizei h,
                           GLenum format, GLenum type, const GLvoid *pixels)
{ r_glTexSubImage2D(target, level, xo, yo, w, h, format, type, pixels); }

void gles1_glCompressedTexImage2D(GLenum target, GLint level, GLenum ifmt, GLsizei w, GLsizei h,
                                  GLint border, GLsizei size, const GLvoid *data)
{
    if (ifmt >= GL_PALETTE4_RGB8_OES && ifmt <= GL_PALETTE8_RGB5_A1_OES) {
        /* level <= 0: -level+1 mip levels are packed after the palette */
        int levels = level <= 0 ? 1 - level : 1;
        int base = level <= 0 ? 0 : level;
        unsigned char *rgba = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
        if (!rgba) return;
        for (int l = 0; l < levels; l++) {
            int lw = w >> l, lh = h >> l;
            if (lw < 1) lw = 1;
            if (lh < 1) lh = 1;
            if (texdecode_paletted(ifmt, data, size, w, h, l, rgba) != 0) {
                plat_log_warn(TAG, "paletted texture 0x%x decode failed", ifmt);
                break;
            }
            r_glTexImage2D(target, base + l, GL_RGBA, lw, lh, border, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        }
        free(rgba);
        return;
    }
    if (ifmt == GL_ETC1_RGB8_OES) {
        unsigned char *rgb = (unsigned char *)malloc((size_t)w * (size_t)h * 3);
        if (!rgb) return;
        texdecode_etc1(data, w, h, rgb);
        r_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        r_glTexImage2D(target, level, GL_RGB, w, h, border, GL_RGB, GL_UNSIGNED_BYTE, rgb);
        r_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        free(rgb);
        return;
    }
    if (ifmt >= GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG && ifmt <= GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG) {
        /* TODO: software PVRTC decode (or convert offline in tools/assetx). */
        static int warned;
        if (!warned++) plat_log_warn(TAG, "PVRTC texture uploaded as magenta placeholder");
        unsigned char *px = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
        if (!px) return;
        for (size_t i = 0; i < (size_t)w * (size_t)h; i++) {
            px[i * 4 + 0] = 255; px[i * 4 + 1] = 0; px[i * 4 + 2] = 255; px[i * 4 + 3] = 255;
        }
        r_glTexImage2D(target, level, GL_RGBA, w, h, border, GL_RGBA, GL_UNSIGNED_BYTE, px);
        free(px);
        return;
    }
    if (r_glCompressedTexImage2D)
        r_glCompressedTexImage2D(target, level, ifmt, w, h, border, size, data);
    else
        plat_log_warn(TAG, "unsupported compressed format 0x%x", ifmt);
}

void gles1_glCompressedTexSubImage2D(GLenum target, GLint level, GLint xo, GLint yo, GLsizei w,
                                     GLsizei h, GLenum format, GLsizei size, const GLvoid *data)
{
    if (format == GL_ETC1_RGB8_OES) {
        unsigned char *rgb = (unsigned char *)malloc((size_t)w * (size_t)h * 3);
        if (!rgb) return;
        texdecode_etc1(data, w, h, rgb);
        r_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        r_glTexSubImage2D(target, level, xo, yo, w, h, GL_RGB, GL_UNSIGNED_BYTE, rgb);
        r_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        free(rgb);
        return;
    }
    if (r_glCompressedTexSubImage2D)
        r_glCompressedTexSubImage2D(target, level, xo, yo, w, h, format, size, data);
}

void gles1_glCopyTexImage2D(GLenum target, GLint level, GLenum ifmt, GLint x, GLint y,
                            GLsizei w, GLsizei h, GLint border)
{ r_glCopyTexImage2D(target, level, ifmt, x, y, w, h, border); }

void gles1_glCopyTexSubImage2D(GLenum target, GLint level, GLint xo, GLint yo, GLint x, GLint y,
                               GLsizei w, GLsizei h)
{ r_glCopyTexSubImage2D(target, level, xo, yo, x, y, w, h); }

void gles1_glTexParameterf(GLenum t, GLenum p, GLfloat v) { r_glTexParameterf(t, p, v); }
void gles1_glTexParameteri(GLenum t, GLenum p, GLint v) { r_glTexParameteri(t, p, v); }
/* All GLES1 texture parameters are enums/booleans: the fixed value is the
 * enum itself, not 16.16. */
void gles1_glTexParameterx(GLenum t, GLenum p, GLfixed v) { r_glTexParameteri(t, p, v); }

static int texenv_is_enum(GLenum pname)
{
    return pname != GL_TEXTURE_ENV_COLOR && pname != GL_RGB_SCALE && pname != GL_ALPHA_SCALE;
}
void gles1_glTexEnvf(GLenum t, GLenum p, GLfloat v) { r_glTexEnvf(t, p, v); }
void gles1_glTexEnvi(GLenum t, GLenum p, GLint v) { r_glTexEnvi(t, p, v); }
void gles1_glTexEnvfv(GLenum t, GLenum p, const GLfloat *v) { r_glTexEnvfv(t, p, v); }
void gles1_glTexEnvx(GLenum t, GLenum p, GLfixed v)
{
    if (texenv_is_enum(p) || t == GL_POINT_SPRITE_OES) r_glTexEnvi(t, p, v);
    else r_glTexEnvf(t, p, GLES1_X2F(v));
}
void gles1_glTexEnvxv(GLenum t, GLenum p, const GLfixed *v)
{
    if (p == GL_TEXTURE_ENV_COLOR) {
        GLfloat f[4] = { GLES1_X2F(v[0]), GLES1_X2F(v[1]), GLES1_X2F(v[2]), GLES1_X2F(v[3]) };
        r_glTexEnvfv(t, p, f);
    } else {
        gles1_glTexEnvx(t, p, v[0]);
    }
}

/* ------------------------------------------------------------------------ */
/* Framebuffer-space coordinates (fallback mode remaps onto the window)     */
/* ------------------------------------------------------------------------ */
void gles1_glViewport(GLint x, GLint y, GLsizei w, GLsizei h)
{
    S.viewport[0] = x;
    S.viewport[1] = y;
    S.viewport[2] = w;
    S.viewport[3] = h;
    apply_viewport();
}
void gles1_glScissor(GLint x, GLint y, GLsizei w, GLsizei h)
{
    if (S.logical_w == 0) { r_glScissor(x, y, w, h); return; }
    if (S.use_fbo) { r_glScissor(RENDER_X(x), RENDER_Y(y), RENDER_X(w), RENDER_Y(h)); return; }
    float s = S.fallback_scale;
    r_glScissor(S.lb_x + (GLint)(x * s), S.lb_y + (GLint)(y * s), (GLsizei)(w * s + 0.5f), (GLsizei)(h * s + 0.5f));
}
void gles1_glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, GLvoid *pixels)
{ r_glReadPixels(x, y, w, h, format, type, pixels); }

/* ------------------------------------------------------------------------ */
/* Plain state forwarding + fixed-point variants                            */
/* ------------------------------------------------------------------------ */
void gles1_glAlphaFunc(GLenum f, GLclampf r) { r_glAlphaFunc(f, r); }
void gles1_glAlphaFuncx(GLenum f, GLclampx r) { r_glAlphaFunc(f, GLES1_X2F(r)); }
void gles1_glBlendFunc(GLenum s, GLenum d) { r_glBlendFunc(s, d); }
void gles1_glClear(GLbitfield m) { r_glClear(m); }
void gles1_glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) { r_glClearColor(r, g, b, a); }
void gles1_glClearColorx(GLclampx r, GLclampx g, GLclampx b, GLclampx a)
{ r_glClearColor(GLES1_X2F(r), GLES1_X2F(g), GLES1_X2F(b), GLES1_X2F(a)); }
void gles1_glClearDepthf(GLclampf d) { if (S.es) r_glClearDepthf(d); else r_glClearDepth(d); }
void gles1_glClearDepthx(GLclampx d) { gles1_glClearDepthf(GLES1_X2F(d)); }
void gles1_glClearStencil(GLint s) { r_glClearStencil(s); }
void gles1_glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { r_glColor4f(r, g, b, a); }
void gles1_glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) { r_glColor4ub(r, g, b, a); }
void gles1_glColor4x(GLfixed r, GLfixed g, GLfixed b, GLfixed a)
{ r_glColor4f(GLES1_X2F(r), GLES1_X2F(g), GLES1_X2F(b), GLES1_X2F(a)); }
void gles1_glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { r_glColorMask(r, g, b, a); }
void gles1_glCullFace(GLenum m) { r_glCullFace(m); }
void gles1_glDepthFunc(GLenum f) { r_glDepthFunc(f); }
void gles1_glDepthMask(GLboolean f) { r_glDepthMask(f); }
void gles1_glDepthRangef(GLclampf n, GLclampf f) { if (S.es) r_glDepthRangef(n, f); else r_glDepthRange(n, f); }
void gles1_glDepthRangex(GLclampx n, GLclampx f) { gles1_glDepthRangef(GLES1_X2F(n), GLES1_X2F(f)); }
void gles1_glDisable(GLenum c)
{
    if (c == GL_TEXTURE_2D) S.texture_2d[S.active_unit] = GL_FALSE;
    r_glDisable(c);
}
void gles1_glEnable(GLenum c)
{
    if (c == GL_TEXTURE_2D) S.texture_2d[S.active_unit] = GL_TRUE;
    r_glEnable(c);
}
void gles1_glFinish(void) { r_glFinish(); }
void gles1_glFlush(void) { r_glFlush(); }
void gles1_glFrontFace(GLenum m) { r_glFrontFace(m); }
void gles1_glHint(GLenum t, GLenum m) { r_glHint(t, m); }
void gles1_glLogicOp(GLenum o) { r_glLogicOp(o); }
void gles1_glPixelStorei(GLenum p, GLint v) { r_glPixelStorei(p, v); }
void gles1_glShadeModel(GLenum m) { r_glShadeModel(m); }
void gles1_glStencilFunc(GLenum f, GLint r, GLuint m) { r_glStencilFunc(f, r, m); }
void gles1_glStencilMask(GLuint m) { r_glStencilMask(m); }
void gles1_glStencilOp(GLenum a, GLenum b, GLenum c) { r_glStencilOp(a, b, c); }
void gles1_glLineWidth(GLfloat w) { r_glLineWidth(w); }
void gles1_glLineWidthx(GLfixed w) { r_glLineWidth(GLES1_X2F(w)); }
void gles1_glPointSize(GLfloat s) { r_glPointSize(s); }
void gles1_glPointSizex(GLfixed s) { r_glPointSize(GLES1_X2F(s)); }
void gles1_glPolygonOffset(GLfloat f, GLfloat u) { r_glPolygonOffset(f, u); }
void gles1_glPolygonOffsetx(GLfixed f, GLfixed u) { r_glPolygonOffset(GLES1_X2F(f), GLES1_X2F(u)); }
void gles1_glSampleCoverage(GLclampf v, GLboolean i) { if (r_glSampleCoverage) r_glSampleCoverage(v, i); }
void gles1_glSampleCoveragex(GLclampx v, GLboolean i) { gles1_glSampleCoverage(GLES1_X2F(v), i); }
void gles1_glNormal3f(GLfloat x, GLfloat y, GLfloat z) { r_glNormal3f(x, y, z); }
void gles1_glNormal3x(GLfixed x, GLfixed y, GLfixed z) { r_glNormal3f(GLES1_X2F(x), GLES1_X2F(y), GLES1_X2F(z)); }
void gles1_glMultiTexCoord4f(GLenum t, GLfloat s, GLfloat tt, GLfloat r, GLfloat q)
{ if (r_glMultiTexCoord4f) r_glMultiTexCoord4f(t, s, tt, r, q); }
void gles1_glMultiTexCoord4x(GLenum t, GLfixed s, GLfixed tt, GLfixed r, GLfixed q)
{ gles1_glMultiTexCoord4f(t, GLES1_X2F(s), GLES1_X2F(tt), GLES1_X2F(r), GLES1_X2F(q)); }

/* Fog: GL_FOG_MODE takes an enum, everything else is a real value. */
void gles1_glFogf(GLenum p, GLfloat v) { r_glFogf(p, v); }
void gles1_glFogfv(GLenum p, const GLfloat *v) { r_glFogfv(p, v); }
void gles1_glFogx(GLenum p, GLfixed v) { r_glFogf(p, p == GL_FOG_MODE ? (GLfloat)v : GLES1_X2F(v)); }
void gles1_glFogxv(GLenum p, const GLfixed *v)
{
    if (p == GL_FOG_COLOR) {
        GLfloat f[4] = { GLES1_X2F(v[0]), GLES1_X2F(v[1]), GLES1_X2F(v[2]), GLES1_X2F(v[3]) };
        r_glFogfv(p, f);
    } else gles1_glFogx(p, v[0]);
}

/* Lighting / materials: all values are reals. */
static int light_param_count(GLenum p)
{
    switch (p) {
    case GL_AMBIENT: case GL_DIFFUSE: case GL_SPECULAR: case GL_POSITION: case GL_EMISSION:
    case GL_AMBIENT_AND_DIFFUSE: case GL_LIGHT_MODEL_AMBIENT: return 4;
    case GL_SPOT_DIRECTION: return 3;
    default: return 1;
    }
}
static void x2f_n(const GLfixed *in, GLfloat *out, int n) { for (int i = 0; i < n; i++) out[i] = GLES1_X2F(in[i]); }

void gles1_glLightf(GLenum l, GLenum p, GLfloat v) { r_glLightf(l, p, v); }
void gles1_glLightfv(GLenum l, GLenum p, const GLfloat *v) { r_glLightfv(l, p, v); }
void gles1_glLightx(GLenum l, GLenum p, GLfixed v) { r_glLightf(l, p, GLES1_X2F(v)); }
void gles1_glLightxv(GLenum l, GLenum p, const GLfixed *v)
{ GLfloat f[4]; x2f_n(v, f, light_param_count(p)); r_glLightfv(l, p, f); }
void gles1_glLightModelf(GLenum p, GLfloat v) { r_glLightModelf(p, v); }
void gles1_glLightModelfv(GLenum p, const GLfloat *v) { r_glLightModelfv(p, v); }
void gles1_glLightModelx(GLenum p, GLfixed v)
{ r_glLightModelf(p, p == GL_LIGHT_MODEL_TWO_SIDE ? (GLfloat)v : GLES1_X2F(v)); }
void gles1_glLightModelxv(GLenum p, const GLfixed *v)
{
    if (p == GL_LIGHT_MODEL_TWO_SIDE) { r_glLightModelf(p, (GLfloat)v[0]); return; }
    GLfloat f[4]; x2f_n(v, f, light_param_count(p)); r_glLightModelfv(p, f);
}
void gles1_glMaterialf(GLenum f, GLenum p, GLfloat v) { r_glMaterialf(f, p, v); }
void gles1_glMaterialfv(GLenum f, GLenum p, const GLfloat *v) { r_glMaterialfv(f, p, v); }
void gles1_glMaterialx(GLenum f, GLenum p, GLfixed v) { r_glMaterialf(f, p, GLES1_X2F(v)); }
void gles1_glMaterialxv(GLenum f, GLenum p, const GLfixed *v)
{ GLfloat fl[4]; x2f_n(v, fl, light_param_count(p)); r_glMaterialfv(f, p, fl); }

/* Matrices */
void gles1_glMatrixMode(GLenum m) { r_glMatrixMode(m); }
void gles1_glLoadIdentity(void) { r_glLoadIdentity(); }
void gles1_glPushMatrix(void) { r_glPushMatrix(); }
void gles1_glPopMatrix(void) { r_glPopMatrix(); }
void gles1_glLoadMatrixf(const GLfloat *m) { r_glLoadMatrixf(m); }
void gles1_glLoadMatrixx(const GLfixed *m) { GLfloat f[16]; x2f_n(m, f, 16); r_glLoadMatrixf(f); }
void gles1_glMultMatrixf(const GLfloat *m) { r_glMultMatrixf(m); }
void gles1_glMultMatrixx(const GLfixed *m) { GLfloat f[16]; x2f_n(m, f, 16); r_glMultMatrixf(f); }
void gles1_glRotatef(GLfloat a, GLfloat x, GLfloat y, GLfloat z) { r_glRotatef(a, x, y, z); }
void gles1_glRotatex(GLfixed a, GLfixed x, GLfixed y, GLfixed z)
{ r_glRotatef(GLES1_X2F(a), GLES1_X2F(x), GLES1_X2F(y), GLES1_X2F(z)); }
void gles1_glScalef(GLfloat x, GLfloat y, GLfloat z) { r_glScalef(x, y, z); }
void gles1_glScalex(GLfixed x, GLfixed y, GLfixed z) { r_glScalef(GLES1_X2F(x), GLES1_X2F(y), GLES1_X2F(z)); }
void gles1_glTranslatef(GLfloat x, GLfloat y, GLfloat z) { r_glTranslatef(x, y, z); }
void gles1_glTranslatex(GLfixed x, GLfixed y, GLfixed z)
{ r_glTranslatef(GLES1_X2F(x), GLES1_X2F(y), GLES1_X2F(z)); }
void gles1_glOrthof(GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f)
{ if (S.es) r_glOrthof(l, r, b, t, n, f); else r_glOrtho(l, r, b, t, n, f); }
void gles1_glOrthox(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)
{ gles1_glOrthof(GLES1_X2F(l), GLES1_X2F(r), GLES1_X2F(b), GLES1_X2F(t), GLES1_X2F(n), GLES1_X2F(f)); }
void gles1_glFrustumf(GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f)
{ if (S.es) r_glFrustumf(l, r, b, t, n, f); else r_glFrustum(l, r, b, t, n, f); }
void gles1_glFrustumx(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)
{ gles1_glFrustumf(GLES1_X2F(l), GLES1_X2F(r), GLES1_X2F(b), GLES1_X2F(t), GLES1_X2F(n), GLES1_X2F(f)); }
