/* rendercore.h - RenderCore: shows the 16-bit software frame buffer through
 * OpenGL ES 1.1 textures (renderer type 0, 0x261fc0..0x262e74), and the
 * __util* helpers it shares with the CSOGL backend. */
#ifndef INOTIA_RENDERCORE_H
#define INOTIA_RENDERCORE_H

#include <GLES/gl.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern intptr_t g_fbWidth;      /* frame buffer size in pixels */
extern intptr_t g_fbHeight;
extern intptr_t g_fbGLWidth;    /* the same rounded up to powers of two */
extern intptr_t g_fbGLHeight;
extern void    *g_frmBufID;     /* CS_knlCalloc block, g_fbGLWidth x g_fbGLHeight RGB565 */
extern GLuint   g_glFrmBufName;
extern GLuint   g_glFrmBufName2;
extern GLuint   g_glFrmBufName3;
extern GLuint   g_glFrmBufName4;
extern GLfloat  g_vtx[8];       /* triangle strip: (x0,y0) (x0,y1) (x1,y0) (x1,y1) */
extern GLfloat  g_tex[8];

void RenderCoreInitialize(int width, int height, int orientation);
void RenderCoreFlush(int x, int y, int w, int h, const void *pixels);
void RendercoreFinalize(void);

uintptr_t __utilGetGLSize(uintptr_t size);

#ifdef __cplusplus
}
#endif
#endif
