/* pact.h - "pact", a thin fixed-point 3D layer over OpenGL ES 1.1
 * (0x238b20..0x23f1a0). It mirrors the GL calls it forwards in a small
 * attribute word (g_p3dAttrib) so pactPushAttrib/pactPopAttrib can restore
 * state, and keeps the viewport and projection scale for the screen/world
 * coordinate helpers.
 *
 * On Android only pactViewport is reached (renderer type 5); the rest is kept
 * because the CSOGL backend links against it.
 *
 * Angles for pactSin16/Cos16/Tan16/Cot16 are 16-bit: 0x10000 is a full turn.
 * Results are 16.16 fixed point.
 */
#ifndef INOTIA_PACT_H
#define INOTIA_PACT_H

#include <GLES/gl.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* bits of g_p3dAttrib */
#define PACT_ATTR_BLEND_MASK     0x7u          /* pactModeBlend mode */
#define PACT_ATTR_CULL_FACE      0x8u
#define PACT_ATTR_COLOR_KEY      0x10u         /* pactEnable(0xbe3) */
#define PACT_ATTR_BLEND          0x20u
#define PACT_ATTR_TEXTURE_2D     0x40u
#define PACT_ATTR_LIGHTING       0x100u
#define PACT_ATTR_DEPTH_TEST     0x200u
#define PACT_ATTR_SHADE_TOON     0x400u
#define PACT_ATTR_SHADE_FLAT     0x800u
#define PACT_ATTR_SHADE_SMOOTH   0x1000u
#define PACT_ATTR_ALPHA_TEST     0x2000u
#define PACT_ATTR_DEPTH_MASK_OFF 0x4000u
#define PACT_ATTR_COLOR_ARRAY    0x8000u
#define PACT_ATTR_MT_SUBTRACT    0x1000000u
#define PACT_ATTR_MT_MULTIPLY    0x2000000u
#define PACT_ATTR_MT_ALPHA_MAP   0x4000000u
#define PACT_ATTR_PROJ_ORTHO     0x10000000u
#define PACT_ATTR_PROJ_PERSP     0x20000000u
#define PACT_ATTR_PROJ_MASK      0x30000000u

/* Allocator triple given to pactInitialize: memory is a handle that
 * get_pointer turns into an address. */
typedef intptr_t (*P3D_MALLOC_FN)(intptr_t size);
typedef void     (*P3D_FREE_FN)(intptr_t handle);
typedef void    *(*P3D_POINTER_FN)(intptr_t handle);

typedef struct P3D_ALLOCATOR {
    P3D_MALLOC_FN  pfnMalloc;
    P3D_FREE_FN    pfnFree;
    P3D_POINTER_FN pfnPointer;
} P3D_ALLOCATOR;

/* one pactPushAttrib entry, 0x38 bytes */
typedef struct PACT_ATTRIB {
    uint64_t attrib;        /* +0x00 g_p3dAttrib */
    uint16_t alpha;         /* +0x08 g_p3dAlpha */
    uint16_t toonLevel;     /* +0x0a */
    uint16_t faceColor16;   /* +0x0c */
    uint16_t colorKey16;    /* +0x0e */
    intptr_t flatLighting;  /* +0x10 */
    intptr_t curTexID;      /* +0x18 GL_TEXTURE_BINDING_2D */
    intptr_t reserved;      /* +0x20 */
    GLfixed  color[4];      /* +0x28 current colour as fixed point */
} PACT_ATTRIB;

extern intptr_t       g_errorCode;
extern intptr_t       g_originW, g_originH;
extern P3D_MALLOC_FN  P3D_MALLOC;
extern P3D_FREE_FN    P3D_FREE;
extern P3D_POINTER_FN P3D_POINTER;
extern intptr_t       g_shadowTexCoord;
extern intptr_t       g_shadowTexCoordCnt;
extern intptr_t       g_shadowTextureData;
extern GLuint         g_shadowTexture;
extern intptr_t       g_vpX, g_vpY, g_vpW, g_vpH, g_vpHalfW, g_vpHalfH;
extern uint64_t       g_p3dAttrib;
extern uint16_t       g_p3dAlpha;
extern uint16_t       g_toonLevel;
extern intptr_t       g_stackAttrib;
extern intptr_t       g_curTexID;
extern uint16_t       g_faceColor16;
extern GLfixed        g_lgtAmb[4], g_lgtDif[4], g_lgtPos[3];
extern intptr_t       g_dstScrH, g_dstScrW, g_dstScrOrthoH, g_dstScrOrthoW;
extern intptr_t       g_fov, g_aspect;
extern PACT_ATTRIB    g_p3dAttribList[256];
extern uint16_t       g_colorKey16;
extern intptr_t       g_flatLighting;
extern intptr_t       g_alphaMapTexCoord;
extern GLenum         g_activeTexture;
extern uint8_t        g_isScissorEnabled;

void     pactVersion(char *out);
intptr_t pactInitialize(const P3D_ALLOCATOR *alloc, int width, int height, intptr_t option);
intptr_t pactFinalize(void);
void     pact2DBegin(void);
void     pact2DEnd(void);
void     pactSetRotateView(void);
GLfixed  pactACosx(GLfixed x);
GLfixed  pactCos16(intptr_t angle);
GLfixed  pactSin16(intptr_t angle);
GLfixed  pactTan16(intptr_t angle);
GLfixed  pactCot16(intptr_t angle);
GLfixed  pactSqrtx(GLfixed x);
void     pactSetShader(int shader);
intptr_t _pactCreate(int width, int height, intptr_t option);
intptr_t _pactDelete(void);
uint16_t __util_getRGB565FromLuminance(unsigned luminance);
void     pactGenTextures(GLsizei n, GLuint *textures);
void     pactBindTexture(GLenum target, GLuint texture);
void     pactTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width,
                        GLsizei height, GLint border, GLenum format, GLenum type,
                        const void *pixels);
void     pactTexParameterx(GLenum target, GLenum pname, GLfixed param);
void     pactShadeModel(GLenum mode);
void     pactDeleteTextures(GLsizei n, const GLuint *textures);
void     pactNormalPointer(GLenum type, GLsizei stride, const void *pointer);
void     pactColorPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void     pactTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void     pactVertexPointer(GLint size, GLenum type, GLsizei stride, const void *pointer);
void     pactLightxv(GLenum light, GLenum pname, const GLfixed *params);
void     pactFrustumx(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f);
void     pactOrthox(GLfixed l, GLfixed r, GLfixed b, GLfixed t, GLfixed n, GLfixed f);
void     pactMatrixMode(GLenum mode);
void     pactLoadIdentity(void);
void     pactPushMatrix(void);
void     pactPopMatrix(void);
void     pactMultMatrixx(const GLfixed *m);
void     pactLoadMatrixx(const GLfixed *m);
void     pactTranslatex(GLfixed x, GLfixed y, GLfixed z);
void     pactRotatex(GLfixed angle, GLfixed x, GLfixed y, GLfixed z);
void     pactScalex(GLfixed x, GLfixed y, GLfixed z);
void     pactColor4x(GLfixed r, GLfixed g, GLfixed b, GLfixed a);
void     pactClientActiveTexture(GLenum texture);
void     pactEnableClientState(GLenum array);
void     pactDisableClientState(GLenum array);
void     pactLineWidthx(GLfixed width);
void     pactPointSizex(GLfixed size);
void     pactClearColorx(GLfixed r, GLfixed g, GLfixed b, GLfixed a);
void     pactGetFixedv(GLenum pname, GLfixed *params);
void     pactDrawArrays(GLenum mode, GLint first, GLsizei count);
void     pactActiveTexture(GLenum texture);
void     pactDisable(GLenum cap);
void     pactGetIntegerv(GLenum pname, GLint *params);
void     pactDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices);
void     pactEnable(GLenum cap);
void     pactDepthMask(GLboolean flag);
void     pactShadeModelEx(GLenum mode, uint16_t toonLevel);
void     pactMakeCustomShadow(int level, const uint16_t *colors, int step);
void     pactClear(GLbitfield mask);
void     pactFinish(void);
void     pactBlendFunc(GLenum sfactor, GLenum dfactor);
void     pactScissor(GLint x, GLint y, GLsizei w, GLsizei h);
GLboolean pactIsEnabled(GLenum cap);
void     pactViewport(intptr_t x, intptr_t y, int w, int h);
void     pactTexSetCacheEnable(int enable);
void     pactTexImage2DEx(void);
void     pactCopyTexImage2D(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y,
                            GLsizei width, GLsizei height, GLint border);
void     pactCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                               GLint x, GLint y, GLsizei width, GLsizei height);
void     pactTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                           GLsizei width, GLsizei height, GLenum format, GLenum type,
                           const void *pixels);
void     pactFlush(void);
GLenum   pactGetError(void);
intptr_t pactGetTotalPolygonDebug(void);
intptr_t pactGetVisualPolygonDebug(void);
intptr_t pactGetAttributeDebug(void);
void     pactModeBlend(uintptr_t mode);
void     pactPerspectivex(GLfixed fovy, GLfixed aspect, GLfixed zNear, GLfixed zFar);
void     pactPushAttrib(void);
void     pactPopAttrib(void);
void     pactGetScreenCoordinate(const GLfixed *world, GLfixed *screen);
void     pactGetWorldCoordinate(const GLfixed *screen, GLfixed *world);
void     pactGetScreenCoord(const GLfixed *world, GLfixed *screen);
void     pactLightVector(const GLfixed *dir);
void     pactLightAmbient(GLfixed level);
void     pactLookAtxv(const GLfixed *eye, const GLfixed *center, const GLfixed *up);
void     _util_setAttrib(void);

void     InnerProcessMultiTextureMixAlphaMap(void);
void     InnerMultiTextureAdditiveMixAlphaMap(void);
void     InnerMultiTextureSubtract(void);
void     InnerMultiTextureMultiply(void);
void     InnerMultiTextureMixAlphaMap(void);

#ifdef __cplusplus
}
#endif
#endif
