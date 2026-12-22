/* pact.c - fixed-point 3D layer over OpenGL ES 1.1 (0x238b20..0x23f1a0).
 * See pact.h. */
#include "pact.h"
#include "sgl_extern.h"
#include "../todo.h"

#include <math.h>
#include <string.h>

/* ---- globals (addresses in the original) ---- */
intptr_t       g_errorCode;                 /* 0x330c88 */
intptr_t       g_originW;                   /* 0x330c90 */
intptr_t       g_originH;                   /* 0x330c98 */
P3D_MALLOC_FN  P3D_MALLOC;                  /* 0x330ca0 */
P3D_FREE_FN    P3D_FREE;                    /* 0x330ca8 */
P3D_POINTER_FN P3D_POINTER;                 /* 0x330cb0 */
intptr_t       g_shadowTexCoord;            /* 0x330d00 */
intptr_t       g_shadowTexCoordCnt;         /* 0x330d08 */
intptr_t       g_vpX;                       /* 0x330d48 */
intptr_t       g_vpY;                       /* 0x330d50 */
intptr_t       g_vpW;                       /* 0x330d58 */
intptr_t       g_vpH;                       /* 0x330d60 */
intptr_t       g_vpHalfW;                   /* 0x330d68 */
intptr_t       g_vpHalfH;                   /* 0x330d70 */
uint64_t       g_p3dAttrib;                 /* 0x330d78 */
uint16_t       g_p3dAlpha;                  /* 0x330d80, 0..31 */
uint16_t       g_toonLevel;                 /* 0x330d84 */
intptr_t       g_stackAttrib;               /* 0x330d88 */
intptr_t       g_curTexID;                  /* 0x330d90 */
intptr_t       g_shadowTextureData;         /* 0x330dd0 */
uint16_t       g_faceColor16;               /* 0x330e18, RGB565 */
GLfixed        g_lgtAmb[4];                 /* 0x330e1c */
GLfixed        g_lgtDif[4];                 /* 0x330e2c */
GLfixed        g_lgtPos[3];                 /* 0x330e3c */
intptr_t       g_dstScrH;                   /* 0x330e50 */
intptr_t       g_dstScrW;                   /* 0x330e58 */
intptr_t       g_dstScrOrthoH;              /* 0x330e60 */
intptr_t       g_dstScrOrthoW;              /* 0x330e68 */
intptr_t       g_fov;                       /* 0x330e70 */
intptr_t       g_aspect;                    /* 0x330e78 */
PACT_ATTRIB    g_p3dAttribList[256];        /* 0x330e80 */
uint16_t       g_colorKey16;                /* 0x334680 */
intptr_t       g_flatLighting;              /* 0x334688 */
intptr_t       g_alphaMapTexCoord;          /* 0x334698 */
GLuint         g_shadowTexture = 0xffffffffu; /* 0x2d7b84 */
GLenum         g_activeTexture = 0x84c0;    /* 0x2d7ba0, GL_TEXTURE0 */
uint8_t        g_isScissorEnabled = 1;      /* 0x2d7ba4 */

/* ---- quarter-wave sine table ----
 * The original reads a 4096-entry table at 0xc4c64 (also addressed through
 * 0xbec64/0xc0c64/0xc2c64 with biased indices). Its entries are
 * min(round(sin(i * pi / 8192) * 65536), 65535); it is rebuilt here. */
static uint16_t s_sinTable[0x1000];
static int      s_sinTableReady;

static unsigned sub_sin(unsigned i)
{
    if (!s_sinTableReady) {
        for (int k = 0; k < 0x1000; k++) {
            long v = lround(sin(k * 3.14159265358979323846 / 8192.0) * 65536.0);
            s_sinTable[k] = (uint16_t)(v > 0xffff ? 0xffff : v);
        }
        s_sinTableReady = 1;
    }
    return s_sinTable[i];
}

/* The original masks (angle >> 2) with 0xffffffffc0003fff, so a negative
 * angle indexes outside the table; here it wraps instead. */
static unsigned sub_angle(intptr_t angle)
{
    return (unsigned)((angle >> 2) & 0x3fff);
}

static GLfixed sub_clamp_fixed_one(GLfixed v)
{
    return v > 0xfffe ? 0xffff : v;
}

static uint16_t sub_rgb565_from_fixed(GLfixed r, GLfixed g, GLfixed b)
{
    r = sub_clamp_fixed_one(r);
    g = sub_clamp_fixed_one(g);
    b = sub_clamp_fixed_one(b);
    return (uint16_t)((r & 0xf800) | (((uint32_t)g >> 5) & 0x7e0) | ((uint32_t)b >> 11));
}

static uint16_t sub_alpha5_from_fixed(GLfixed a)
{
    return (uint16_t)(((uint32_t)sub_clamp_fixed_one(a) >> 11) & 0xff);
}

/* g_faceColor16 / g_p3dAlpha back to fixed point (full channels give 1.0) */
static void sub_face_color_to_fixed(GLfixed out[4])
{
    unsigned fc = g_faceColor16;
    out[0] = (fc >> 11) >= 0x1f ? 0x10000 : (GLfixed)(fc & 0xf800);
    out[1] = (fc & 0x7e0) == 0x7e0 ? 0x10000 : (GLfixed)((fc << 5) & 0xfc00);
    out[2] = (fc & 0x1f) == 0x1f ? 0x10000 : (GLfixed)((fc << 11) & 0xf800);
    out[3] = g_p3dAlpha == 0x1f ? 0x10000 : (GLfixed)((unsigned)g_p3dAlpha << 11 | 0x7ff);
}

static void sub_blend_func_for_mode(unsigned mode)
{
    switch (mode) {
    case 1:
    case 4: glBlendFunc(GL_SRC_ALPHA, GL_ONE); break;
    case 2: glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
    case 3: glBlendFunc(GL_ONE, GL_ONE); break;
    case 5: glBlendFunc(GL_DST_COLOR, GL_ZERO); break;
    case 7: glBlendFunc(GL_ONE_MINUS_DST_COLOR, GL_ONE); break;
    default: break;
    }
}

/* 0x238b20 size 28 */
void pactVersion(char *out)
{
    if (out != NULL)
        memcpy(out, "2.4.7", 6);
}

/* 0x238b3c size 296 */
intptr_t pactInitialize(const P3D_ALLOCATOR *alloc, int width, int height, intptr_t option)
{
    static const GLfixed white[4] = { 0x10000, 0x10000, 0x10000, 0x10000 };

    g_originW = width;
    g_originH = height;
    if (alloc == NULL)
        return -1;
    P3D_MALLOC = alloc->pfnMalloc;
    P3D_FREE = alloc->pfnFree;
    P3D_POINTER = alloc->pfnPointer;
    pactViewport(0, 0, width, height);
    _pactCreate(width, height, option);
    pactEnable(GL_LIGHT0);
    pactEnableClientState(GL_VERTEX_ARRAY);
    pactEnableClientState(GL_NORMAL_ARRAY);
    pactEnableClientState(GL_TEXTURE_COORD_ARRAY);
    pactLightxv(GL_LIGHT0, GL_AMBIENT, white);
    pactLightxv(GL_LIGHT0, GL_DIFFUSE, white);
    g_errorCode = 0;
    return 0;
}

/* 0x238c64 size 24 */
intptr_t pactFinalize(void)
{
    _pactDelete();
    return 0;
}

/* 0x238c7c size 252 */
void pact2DBegin(void)
{
    pactPushAttrib();
    pactColor4x(0x10000, 0x10000, 0x10000, 0x10000);
    pactEnableClientState(GL_VERTEX_ARRAY);
    pactDisableClientState(GL_TEXTURE_COORD_ARRAY);
    pactDisableClientState(GL_COLOR_ARRAY);
    pactDisableClientState(GL_NORMAL_ARRAY);
    pactDisable(GL_DEPTH_TEST);
    pactDisable(GL_LIGHTING);
    pactMatrixMode(GL_PROJECTION);
    pactPushMatrix();
    pactLoadIdentity();
    pactOrthox(0, (GLfixed)(g_originW << 16), (GLfixed)(g_originH << 16), 0,
               (GLfixed)0xff9c0000, 0x640000);
    pactMatrixMode(GL_TEXTURE);
    pactLoadIdentity();
    pactActiveTexture(GL_TEXTURE1);
    pactMatrixMode(GL_TEXTURE);
    pactLoadIdentity();
    pactActiveTexture(GL_TEXTURE0);
    pactMatrixMode(GL_MODELVIEW);
    pactPushMatrix();
    pactLoadIdentity();
    pactViewport(0, -1, jWD_GetDisplayWidth(), jWD_GetDisplayHeight() + 1);
}

/* 0x238d78 size 188 */
void pact2DEnd(void)
{
    GLfixed vp[4];

    pactActiveTexture(GL_TEXTURE1);
    pactMatrixMode(GL_TEXTURE);
    pactLoadIdentity();
    pactActiveTexture(GL_TEXTURE0);
    pactMatrixMode(GL_TEXTURE);
    pactLoadIdentity();
    pactMatrixMode(GL_PROJECTION);
    pactPopMatrix();
    pactMatrixMode(GL_MODELVIEW);
    pactPopMatrix();
    pactPopAttrib();
    pactGetFixedv(GL_VIEWPORT, vp);
    /* undo the one-pixel shift pact2DBegin applied */
    pactViewport((int16_t)(vp[0] >> 16), (int16_t)(vp[1] >> 16) + 1,
                 (int16_t)(vp[2] >> 16), (int16_t)(vp[3] >> 16) - 1);
}

/* 0x238e34 size 4 */
void pactSetRotateView(void)
{
}

/* 0x238e38 size 464 */
GLfixed pactACosx(GLfixed x)
{
    (void)x;
    INOTIA_TODO("pactACosx");
    return 0;
}

/* 0x239008 size 200 */
GLfixed pactCos16(intptr_t angle)
{
    unsigned a = sub_angle(angle);

    if (a == 0)
        return 0x10000;
    if (a < 0x1000)
        return (GLfixed)sub_sin(0x1000 - a);
    if (a == 0x1000)
        return 0;
    if (a < 0x2000)
        return -(GLfixed)sub_sin(a - 0x1000);
    if (a == 0x2000)
        return -0x10000;
    if (a < 0x3000)
        return -(GLfixed)sub_sin(0x3000 - a);
    if (a == 0x3000)
        return 0;
    return (GLfixed)sub_sin(a - 0x3000);
}

/* 0x2390d0 size 176 */
GLfixed pactSin16(intptr_t angle)
{
    unsigned a = sub_angle(angle);

    if (a < 0x1000)
        return (GLfixed)sub_sin(a);
    if (a == 0x1000)
        return 0x10000;
    if (a < 0x2000)
        return (GLfixed)sub_sin(0x2000 - a);
    if (a == 0x2000)
        return 0;
    if (a < 0x3000)
        return -(GLfixed)sub_sin(a - 0x2000);
    if (a == 0x3000)
        return -0x10000;
    return -(GLfixed)sub_sin(0x4000 - a);
}

/* 0x239180 size 264 */
GLfixed pactTan16(intptr_t angle)
{
    unsigned a = sub_angle(angle);
    int64_t s, c;

    if (a < 0x1000) {
        s = sub_sin(a);
        c = a == 0 ? 0x10000 : sub_sin(0x1000 - a);
    } else if (a == 0x1000) {
        return -1;
    } else if (a < 0x2000) {
        s = sub_sin(0x2000 - a);
        c = -(int64_t)sub_sin(a - 0x1000);
    } else if (a == 0x2000) {
        s = 0;
        c = -0x10000;
    } else if (a < 0x3000) {
        c = -(int64_t)sub_sin(0x3000 - a);
        s = -(int64_t)sub_sin(a - 0x2000);
    } else if (a == 0x3000) {
        return -1;
    } else {
        c = sub_sin(a - 0x3000);
        s = -(int64_t)sub_sin(0x4000 - a);
    }
    if (c == 0)
        return -1;
    return (GLfixed)((s * 0x4000 / c) * 4);
}

/* 0x239288 size 272 */
GLfixed pactCot16(intptr_t angle)
{
    unsigned a = sub_angle(angle);
    int64_t s, c;

    if (a < 0x1000) {
        s = sub_sin(a);
        c = a == 0 ? 0x10000 : sub_sin(0x1000 - a);
    } else if (a == 0x1000) {
        c = 0;
        s = 0x10000;
    } else if (a < 0x2000) {
        s = sub_sin(0x2000 - a);
        c = -(int64_t)sub_sin(a - 0x1000);
    } else if (a == 0x2000) {
        return -1;
    } else if (a < 0x3000) {
        c = -(int64_t)sub_sin(0x3000 - a);
        s = -(int64_t)sub_sin(a - 0x2000);
    } else if (a == 0x3000) {
        c = 0;
        s = -0x10000;
    } else {
        c = sub_sin(a - 0x3000);
        s = -(int64_t)sub_sin(0x4000 - a);
    }
    if (s == 0)
        return -1;
    return (GLfixed)((c * 0x100 / s) * 0x100);
}

/* 0x239398 size 900 */
GLfixed pactSqrtx(GLfixed x)
{
    (void)x;
    INOTIA_TODO("pactSqrtx");
    return 0;
}

/* 0x23bcb8 size 140 */
void pactSetShader(int shader)
{
    if (shader == 0) {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (GLfloat)GL_MODULATE);
    } else if (shader == 3) {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (GLfloat)GL_COMBINE);
        glTexEnvf(GL_TEXTURE_ENV, GL_COMBINE_RGB, (GLfloat)GL_REPLACE);
        glTexEnvf(GL_TEXTURE_ENV, GL_SRC0_RGB, (GLfloat)GL_PREVIOUS);
        glTexEnvf(GL_TEXTURE_ENV, GL_OPERAND0_RGB, (GLfloat)GL_SRC_COLOR);
    }
}

/* 0x23bd44 size 1788 */
intptr_t _pactCreate(int width, int height, intptr_t option)
{
    (void)width; (void)height; (void)option;
    /* builds the shadow texture (g_shadowTexture/g_shadowTextureData,
     * 256x16 RGB565) and g_shadowTexCoord */
    INOTIA_TODO("_pactCreate");
    return 1;
}

/* 0x23c440 size 28 */
uint16_t __util_getRGB565FromLuminance(unsigned luminance)
{
    unsigned r5 = (luminance >> 3) & 0x1f;
    return (uint16_t)((r5 << 11) | ((luminance << 3) & 0x7e0) | r5);
}

/* 0x23c45c size 4 */
void pactGenTextures(GLsizei n, GLuint *textures)
{
    (void)n; (void)textures;
}

/* 0x23c460 size 4 */
void pactBindTexture(GLenum target, GLuint texture)
{
    (void)target; (void)texture;
}

/* 0x23c464 size 4 */
void pactTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width,
                    GLsizei height, GLint border, GLenum format, GLenum type,
                    const void *pixels)
{
    (void)target; (void)level; (void)internalformat; (void)width; (void)height;
    (void)border; (void)format; (void)type; (void)pixels;
}

/* 0x23c468 size 4 */
void pactTexParameterx(GLenum target, GLenum pname, GLfixed param)
{
    glTexParameterx(target, pname, param);
}

/* 0x23c46c size 108 */
void pactShadeModel(GLenum mode)
{
    g_p3dAttrib &= ~(uint64_t)(PACT_ATTR_SHADE_TOON | PACT_ATTR_SHADE_FLAT | PACT_ATTR_SHADE_SMOOTH);
    if (mode == GL_FLAT) {
        g_p3dAttrib |= PACT_ATTR_SHADE_FLAT;
    } else if (mode == 0x1d02) {    /* toon, pact's own */
        g_p3dAttrib |= PACT_ATTR_SHADE_TOON;
        return;
    } else if (mode == GL_SMOOTH) {
        g_p3dAttrib |= PACT_ATTR_SHADE_SMOOTH;
    } else {
        return;
    }
    glShadeModel(mode);
}

/* 0x23c4d8 size 84 */
intptr_t _pactDelete(void)
{
    if (g_shadowTextureData != 0)
        P3D_FREE(g_shadowTextureData);
    if (g_shadowTexCoord != 0)
        P3D_FREE(g_shadowTexCoord);
    return 1;
}

/* 0x23c52c size 4 */
void pactDeleteTextures(GLsizei n, const GLuint *textures)
{
    (void)n; (void)textures;
}

/* 0x23c530 size 4 */
void pactNormalPointer(GLenum type, GLsizei stride, const void *pointer)
{
    glNormalPointer(type, stride, pointer);
}

/* 0x23c534 size 4 */
void pactColorPointer(GLint size, GLenum type, GLsizei stride, const void *pointer)
{
    glColorPointer(size, type, stride, pointer);
}

/* 0x23c538 size 4 */
void pactTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *pointer)
{
    glTexCoordPointer(size, type, stride, pointer);
}

/* 0x23c53c size 4 */
void pactVertexPointer(GLint size, GLenum type, GLsizei stride, const void *pointer)
{
    glVertexPointer(size, type, stride, pointer);
}

/* 0x23c540 size 140 */
void pactLightxv(GLenum light, GLenum pname, const GLfixed *params)
{
    if (pname == GL_DIFFUSE || pname == GL_AMBIENT) {
        if (params != NULL)
            memcpy(pname == GL_DIFFUSE ? g_lgtDif : g_lgtAmb, params, sizeof(GLfixed) * 4);
        glLightxv(light, pname, params);
        return;
    }
    glLightxv(light, pname, params);
    if (pname == GL_POSITION)
        memcpy(g_lgtPos, params, sizeof(GLfixed) * 3);
}

/* 0x23c5cc size 256 */
void pactFrustumx(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)
{
    GLint vp[4];
    int sy = (t >> 8) != 0 ? (int)((uint32_t)n << 8) / (t >> 8) : 0;
    int sx;

    glGetIntegerv(GL_VIEWPORT, vp);
    sx = (r >> 8) != 0 ? (int)((uint32_t)n << 8) / (r >> 8) : 0;
    g_dstScrH = (int32_t)((uint32_t)(vp[3] >> 1) * (uint32_t)sy) >> 16;
    g_dstScrW = (int32_t)((uint32_t)(vp[2] >> 1) * (uint32_t)sx) >> 16;
    glFrustumx(l, r, b, t, n, f);
    g_p3dAttrib = (g_p3dAttrib & ~(uint64_t)PACT_ATTR_PROJ_MASK) | PACT_ATTR_PROJ_PERSP;
}

/* 0x23c6cc size 72 */
void pactOrthox(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f)
{
    g_dstScrOrthoH = 0x100;
    g_dstScrOrthoW = 0x100;
    glOrthox(l, r, b, t, n, f);
    g_p3dAttrib = (g_p3dAttrib & ~(uint64_t)PACT_ATTR_PROJ_MASK) | PACT_ATTR_PROJ_ORTHO;
}

/* 0x23c714 size 4 */
void pactMatrixMode(GLenum mode) { glMatrixMode(mode); }
/* 0x23c718 size 4 */
void pactLoadIdentity(void) { glLoadIdentity(); }
/* 0x23c71c size 4 */
void pactPushMatrix(void) { glPushMatrix(); }
/* 0x23c720 size 4 */
void pactPopMatrix(void) { glPopMatrix(); }
/* 0x23c724 size 4 */
void pactMultMatrixx(const GLfixed *m) { glMultMatrixx(m); }
/* 0x23c728 size 4 */
void pactLoadMatrixx(const GLfixed *m) { glLoadMatrixx(m); }
/* 0x23c72c size 4 */
void pactTranslatex(GLfixed x, GLfixed y, GLfixed z) { glTranslatex(x, y, z); }
/* 0x23c730 size 4 */
void pactRotatex(GLfixed angle, GLfixed x, GLfixed y, GLfixed z) { glRotatex(angle, x, y, z); }
/* 0x23c734 size 4 */
void pactScalex(GLfixed x, GLfixed y, GLfixed z) { glScalex(x, y, z); }

/* 0x23c738 size 88 */
void pactColor4x(GLfixed r, GLfixed g, GLfixed b, GLfixed a)
{
    g_faceColor16 = sub_rgb565_from_fixed(r, g, b);
    g_p3dAlpha = sub_alpha5_from_fixed(a);
    glColor4x(r, g, b, a);
}

/* 0x23c790 size 4 */
void pactClientActiveTexture(GLenum texture) { glClientActiveTexture(texture); }

/* 0x23c794 size 36 */
void pactEnableClientState(GLenum array)
{
    if (array == GL_COLOR_ARRAY)
        g_p3dAttrib |= PACT_ATTR_COLOR_ARRAY;
    glEnableClientState(array);
}

/* 0x23c7b8 size 36 */
void pactDisableClientState(GLenum array)
{
    if (array == GL_COLOR_ARRAY)
        g_p3dAttrib &= ~(uint64_t)PACT_ATTR_COLOR_ARRAY;
    glDisableClientState(array);
}

/* 0x23c7dc size 4 */
void pactLineWidthx(GLfixed width) { glLineWidthx(width); }
/* 0x23c7e0 size 4 */
void pactPointSizex(GLfixed size) { glPointSizex(size); }
/* 0x23c7e4 size 4 */
void pactClearColorx(GLfixed r, GLfixed g, GLfixed b, GLfixed a) { glClearColorx(r, g, b, a); }

/* 0x23c7e8 size 236 */
void pactGetFixedv(GLenum pname, GLfixed *params)
{
    if (params == NULL)
        return;
    if (pname == GL_VIEWPORT) {
        params[0] = (GLfixed)((uint32_t)g_vpX << 16);
        params[1] = (GLfixed)((uint32_t)g_vpY << 16);
        params[2] = (GLfixed)((uint32_t)g_vpW << 16);
        params[3] = (GLfixed)((uint32_t)g_vpH << 16);
    } else if (pname == GL_CURRENT_COLOR) {
        sub_face_color_to_fixed(params);
    } else {
        glGetFixedv(pname, params);
    }
}

/* 0x23c8d4 size 1412 */
void pactDrawArrays(GLenum mode, GLint first, GLsizei count)
{
    /* the original also emits the toon/flat-lighting and shadow passes */
    INOTIA_TODO("pactDrawArrays");
    glDrawArrays(mode, first, count);
}

/* 0x23d150 size 16 */
void pactActiveTexture(GLenum texture)
{
    g_activeTexture = texture;
    glActiveTexture(texture);
}

/* bit of g_p3dAttrib mirrored by pactEnable/pactDisable, or 0 */
static uint64_t sub_attr_for_cap(GLenum cap)
{
    switch (cap) {
    case GL_CULL_FACE:  return PACT_ATTR_CULL_FACE;
    case GL_LIGHTING:   return PACT_ATTR_LIGHTING;
    case GL_DEPTH_TEST: return PACT_ATTR_DEPTH_TEST;
    case GL_BLEND:      return PACT_ATTR_BLEND;
    case GL_TEXTURE_2D: return PACT_ATTR_TEXTURE_2D;
    default:            return 0;
    }
}

/* 0x23d160 size 232 */
void pactDisable(GLenum cap)
{
    if (cap == 0xbe3) {     /* colour key: pact's own, not passed to GL */
        g_p3dAttrib &= ~(uint64_t)PACT_ATTR_COLOR_KEY;
        return;
    }
    if (cap == GL_SCISSOR_TEST)
        g_isScissorEnabled = 0;
    g_p3dAttrib &= ~sub_attr_for_cap(cap);
    glDisable(cap);
}

/* 0x23d248 size 40 */
void pactGetIntegerv(GLenum pname, GLint *params)
{
    if (params == NULL)
        return;
    if (pname == GL_ACTIVE_TEXTURE)
        *params = (GLint)g_activeTexture;
    else
        glGetIntegerv(pname, params);
}

/* 0x23d270 size 1732 */
void pactDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices)
{
    INOTIA_TODO("pactDrawElements");
    glDrawElements(mode, count, type, indices);
}

/* 0x23d9f8 size 236 */
void pactEnable(GLenum cap)
{
    if (cap == 0xbe3) {
        g_p3dAttrib |= PACT_ATTR_COLOR_KEY;
        return;
    }
    if (cap == GL_SCISSOR_TEST)
        g_isScissorEnabled = 1;
    g_p3dAttrib |= sub_attr_for_cap(cap);
    glEnable(cap);
}

/* 0x23dae4 size 36 - recorded only; _util_setAttrib applies it */
void pactDepthMask(GLboolean flag)
{
    g_p3dAttrib = (g_p3dAttrib & ~(uint64_t)PACT_ATTR_DEPTH_MASK_OFF) |
                  (flag != 1 ? PACT_ATTR_DEPTH_MASK_OFF : 0);
}

/* 0x23db08 size 132 */
void pactShadeModelEx(GLenum mode, uint16_t toonLevel)
{
    if ((mode & 0x1d02) != 0)
        g_toonLevel = toonLevel;
    pactShadeModel(mode);
}

/* 0x23db8c size 196 - writes one 256-pixel row (level 0x20..0x27 -> row
 * 15..8) of the shadow texture, sampling colors in 24.8 steps. */
void pactMakeCustomShadow(int level, const uint16_t *colors, int step)
{
    uint16_t *row;
    intptr_t pos = 0;

    if ((unsigned)(level - 0x20) > 7)
        return;
    row = (uint16_t *)P3D_POINTER(g_shadowTextureData) + (0xf00 - (level - 0x20) * 0x100);
    for (int i = 0; i < 256; i++) {
        row[i] = colors[pos >> 8];
        pos += step;
    }
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

/* 0x23dc50 size 4 */
void pactClear(GLbitfield mask) { glClear(mask); }
/* 0x23dc54 size 4 */
void pactFinish(void) { glFinish(); }
/* 0x23dc58 size 4 */
void pactBlendFunc(GLenum sfactor, GLenum dfactor) { glBlendFunc(sfactor, dfactor); }
/* 0x23dc5c size 4 */
void pactScissor(GLint x, GLint y, GLsizei w, GLsizei h) { glScissor(x, y, w, h); }

/* 0x23dc60 size 28 */
GLboolean pactIsEnabled(GLenum cap)
{
    if (cap == GL_SCISSOR_TEST)
        return g_isScissorEnabled;
    return glIsEnabled(cap);
}

/* 0x23dc7c size 92 */
void pactViewport(intptr_t x, intptr_t y, int w, int h)
{
    g_vpHalfW = w >> 1;
    g_vpHalfH = h >> 1;
    g_vpW = w;
    g_vpH = h;
    g_vpX = x;
    g_vpY = y;
    glViewport((GLint)x, (GLint)y, w, h);
}

/* 0x23dcd8 size 4 */
void pactTexSetCacheEnable(int enable) { (void)enable; }
/* 0x23dcdc size 4 */
void pactTexImage2DEx(void) {}

/* 0x23dce0 size 4 */
void pactCopyTexImage2D(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y,
                        GLsizei width, GLsizei height, GLint border)
{
    glCopyTexImage2D(target, level, internalformat, x, y, width, height, border);
}

/* 0x23dce4 size 4 */
void pactCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                           GLint x, GLint y, GLsizei width, GLsizei height)
{
    glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
}

/* 0x23dce8 size 12 */
void pactTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                       GLsizei width, GLsizei height, GLenum format, GLenum type,
                       const void *pixels)
{
    glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);
}

/* 0x23dcf4 size 4 */
void pactFlush(void) {}
/* 0x23dcf8 size 4 */
GLenum pactGetError(void) { return glGetError(); }
/* 0x23dcfc size 8 */
intptr_t pactGetTotalPolygonDebug(void) { return 0; }
/* 0x23dd04 size 8 */
intptr_t pactGetVisualPolygonDebug(void) { return 0; }
/* 0x23dd0c size 8 */
intptr_t pactGetAttributeDebug(void) { return -1; }

/* 0x23dd14 size 144 */
void pactModeBlend(uintptr_t mode)
{
    g_p3dAttrib = (g_p3dAttrib & ~(uint64_t)PACT_ATTR_BLEND_MASK) | mode;
    sub_blend_func_for_mode((unsigned)mode);
}

/* 0x23dda4 size 360 */
void pactPerspectivex(GLfixed fovy, GLfixed aspect, GLfixed zNear, GLfixed zFar)
{
    GLint vp[4];
    GLfixed m[16];
    int64_t half = fovy >> 1;
    int64_t c, s, cot, sx;
    int64_t nf = (int64_t)zNear - zFar;
    int64_t aspect8 = aspect >> 8;

    glGetIntegerv(GL_VIEWPORT, vp);
    c = pactCos16(half);
    s = pactSin16(half);
    cot = s != 0 ? c * 0x10000 / s : 0;

    memset(m, 0, sizeof(m));
    m[10] = nf != 0 ? (GLfixed)((int64_t)(int32_t)(zNear + zFar) * 0x10000 / nf) : 0;
    g_dstScrH = (intptr_t)(cot * (vp[3] >> 1) >> 16);
    sx = aspect8 != 0 ? cot * 0x100 / aspect8 : 0;
    m[0] = aspect != 0 ? (GLfixed)(cot * 0x10000 / aspect) : 0;
    g_dstScrW = (intptr_t)(sx * (vp[2] >> 1) >> 16);
    m[14] = nf != 0 ? (GLfixed)((int64_t)zNear * zFar * 2 / nf) : 0;
    m[5] = (GLfixed)cot;
    m[11] = (GLfixed)0xffff0000;
    glMultMatrixx(m);
    g_fov = fovy;
    g_aspect = aspect;
    g_p3dAttrib = (g_p3dAttrib & ~(uint64_t)PACT_ATTR_PROJ_MASK) | PACT_ATTR_PROJ_PERSP;
}

/* 0x23df0c size 324 */
void pactPushAttrib(void)
{
    PACT_ATTRIB *e;
    GLint tex = 0;

    if (g_stackAttrib >= 0x100)
        return;
    e = &g_p3dAttribList[g_stackAttrib];
    e->attrib = g_p3dAttrib;
    e->alpha = g_p3dAlpha;
    e->toonLevel = g_toonLevel;
    e->faceColor16 = g_faceColor16;
    e->colorKey16 = g_colorKey16;
    e->flatLighting = g_flatLighting;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
    e->curTexID = tex;
    sub_face_color_to_fixed(e->color);
    g_stackAttrib++;
}

/* 0x23e050 size 236 */
void pactPopAttrib(void)
{
    PACT_ATTRIB *e;

    if (g_stackAttrib == 0)
        return;
    g_stackAttrib--;
    e = &g_p3dAttribList[g_stackAttrib];
    g_p3dAttrib = e->attrib;
    g_toonLevel = e->toonLevel;
    g_colorKey16 = e->colorKey16;
    g_flatLighting = e->flatLighting;
    g_curTexID = e->curTexID;
    g_faceColor16 = sub_rgb565_from_fixed(e->color[0], e->color[1], e->color[2]);
    g_p3dAlpha = sub_alpha5_from_fixed(e->color[3]);
    glColor4x(e->color[0], e->color[1], e->color[2], e->color[3]);
    _util_setAttrib();
}

/* 0x23e13c size 252 */
void pactGetScreenCoordinate(const GLfixed *world, GLfixed *screen)
{
    (void)world; (void)screen;
    INOTIA_TODO("pactGetScreenCoordinate");
}

/* 0x23e238 size 676 */
void pactGetWorldCoordinate(const GLfixed *screen, GLfixed *world)
{
    (void)screen; (void)world;
    INOTIA_TODO("pactGetWorldCoordinate");
}

/* 0x23e53c size 372 */
void pactGetScreenCoord(const GLfixed *world, GLfixed *screen)
{
    (void)world; (void)screen;
    INOTIA_TODO("pactGetScreenCoord");
}

/* 0x23e6b0 size 128 - dir points from the light, GL wants the position */
void pactLightVector(const GLfixed *dir)
{
    GLfixed pos[4] = { -dir[0], -dir[1], -dir[2], dir[3] };

    glLightxv(GL_LIGHT0, GL_POSITION, pos);
    memcpy(g_lgtPos, pos, sizeof(g_lgtPos));
}

/* 0x23e730 size 164 */
void pactLightAmbient(GLfixed level)
{
    GLfixed amb[4] = { level, level, level, 0x10000 };
    GLfixed dif[4] = { level, level, level, 0x10000 };

    memcpy(g_lgtAmb, amb, sizeof(g_lgtAmb));
    glLightxv(GL_LIGHT0, GL_AMBIENT, amb);
    memcpy(g_lgtDif, dif, sizeof(g_lgtDif));
    glLightxv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightxv(GL_LIGHT0, GL_SPECULAR, amb);
}

/* 0x23e7d4 size 476 */
void pactLookAtxv(const GLfixed *eye, const GLfixed *center, const GLfixed *up)
{
    (void)eye; (void)center; (void)up;
    INOTIA_TODO("pactLookAtxv");
}

/* ---- multitexture combiner setups ---- */

/* the first stage modulates RGB, takes alpha from the primary colour */
static void sub_env_modulate_primary(void)
{
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_TEXTURE);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_ALPHA);
}

static GLfixed sub_alpha_fixed(void)
{
    return g_p3dAlpha != 0x1f ? (GLfixed)((unsigned)g_p3dAlpha << 11 | 0x7ff) : 0x10000;
}

/* 0x23ea10 size 236 */
void InnerProcessMultiTextureMixAlphaMap(void)
{
    g_activeTexture++;
    glActiveTexture(g_activeTexture);
    glClientActiveTexture(g_activeTexture);
    g_p3dAttrib |= PACT_ATTR_TEXTURE_2D;
    glEnable(GL_TEXTURE_2D);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FIXED, 0, P3D_POINTER(g_alphaMapTexCoord));
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_ALPHA);
}

/* 0x23eafc size 24 */
void InnerMultiTextureAdditiveMixAlphaMap(void)
{
    if (g_p3dAttrib & PACT_ATTR_MT_ALPHA_MAP)
        InnerProcessMultiTextureMixAlphaMap();
}

/* 0x23eb14 size 404 */
void InnerMultiTextureSubtract(void)
{
    GLfixed envColor[4] = { 0, 0, 0, sub_alpha_fixed() };

    sub_env_modulate_primary();
    g_activeTexture = GL_TEXTURE1;
    glActiveTexture(GL_TEXTURE1);
    glClientActiveTexture(GL_TEXTURE1);
    g_p3dAttrib |= PACT_ATTR_TEXTURE_2D;
    glEnable(GL_TEXTURE_2D);
    glTexEnvxv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, envColor);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_CONSTANT);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_ALPHA);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_PREVIOUS);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
    if (g_p3dAttrib & PACT_ATTR_MT_ALPHA_MAP)
        InnerProcessMultiTextureMixAlphaMap();
    glDepthMask(GL_FALSE);
    glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
}

/* 0x23eca8 size 532 */
void InnerMultiTextureMultiply(void)
{
    GLfixed envColor[4] = { 0, 0, 0, sub_alpha_fixed() };

    glTexEnvxv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, envColor);
    sub_env_modulate_primary();
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_TEXTURE);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC1_ALPHA, GL_CONSTANT);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_SRC_ALPHA);
    g_activeTexture = GL_TEXTURE1;
    glActiveTexture(GL_TEXTURE1);
    glClientActiveTexture(GL_TEXTURE1);
    g_p3dAttrib |= PACT_ATTR_TEXTURE_2D;
    glEnable(GL_TEXTURE_2D);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_PREVIOUS);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_ALPHA);
    glTexEnvx(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
    glTexEnvx(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_PREVIOUS);
    glTexEnvx(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    if (g_p3dAttrib & PACT_ATTR_MT_ALPHA_MAP)
        InnerProcessMultiTextureMixAlphaMap();
    glDepthMask(GL_FALSE);
    glBlendFunc(GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA);
}

/* 0x23eebc size 124 */
void InnerMultiTextureMixAlphaMap(void)
{
    sub_env_modulate_primary();
    InnerProcessMultiTextureMixAlphaMap();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* 0x23ef38 size 616 - pushes g_p3dAttrib back into GL */
void _util_setAttrib(void)
{
    uint64_t a = g_p3dAttrib;

    if (a & PACT_ATTR_TEXTURE_2D) glEnable(GL_TEXTURE_2D); else glDisable(GL_TEXTURE_2D);
    if (a & PACT_ATTR_LIGHTING)   glEnable(GL_LIGHTING);   else glDisable(GL_LIGHTING);
    if (a & PACT_ATTR_BLEND)      glEnable(GL_BLEND);      else glDisable(GL_BLEND);
    if (a & PACT_ATTR_DEPTH_TEST) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (a & PACT_ATTR_CULL_FACE)  glEnable(GL_CULL_FACE);  else glDisable(GL_CULL_FACE);
    if (a & PACT_ATTR_ALPHA_TEST) glEnable(GL_ALPHA_TEST); else glDisable(GL_ALPHA_TEST);

    if (a & PACT_ATTR_SHADE_FLAT) {
        g_p3dAttrib &= ~(uint64_t)(PACT_ATTR_SHADE_TOON | PACT_ATTR_SHADE_SMOOTH);
        glShadeModel(GL_FLAT);
    } else if (a & PACT_ATTR_SHADE_SMOOTH) {
        g_p3dAttrib &= ~(uint64_t)(PACT_ATTR_SHADE_TOON | PACT_ATTR_SHADE_FLAT);
        glShadeModel(GL_SMOOTH);
    }
    glDepthMask((g_p3dAttrib & PACT_ATTR_DEPTH_MASK_OFF) == 0);
    sub_blend_func_for_mode((unsigned)(g_p3dAttrib & PACT_ATTR_BLEND_MASK));

    a = g_p3dAttrib;
    if ((a & (PACT_ATTR_MT_SUBTRACT | PACT_ATTR_MT_MULTIPLY | 0x4u)) == 0) {
        if (a & PACT_ATTR_MT_ALPHA_MAP)
            InnerMultiTextureMixAlphaMap();
    } else if (a & PACT_ATTR_MT_SUBTRACT) {
        InnerMultiTextureSubtract();
    } else if (a & PACT_ATTR_MT_MULTIPLY) {
        InnerMultiTextureMultiply();
    } else if ((a & (PACT_ATTR_MT_ALPHA_MAP | 0x4u)) == (PACT_ATTR_MT_ALPHA_MAP | 0x4u)) {
        InnerProcessMultiTextureMixAlphaMap();
    }
}
