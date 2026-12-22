/* RenderCore.c - presents the CSFB software frame buffer with OpenGL ES 1.1.
 *
 * The RGB565 frame buffer is copied into g_frmBufID (power-of-two pitch) and
 * uploaded to textures that are drawn as one screen-sized quad. For the
 * frame buffer heights 320, 400 and 640 the texture is split into horizontal
 * strips whose heights are powers of two (256+64, 256+128+16, 512+128), so no
 * texture is taller than needed; 240 gets strips at initialisation
 * (128+64+32+16) but is flushed like any other height, as one texture.
 */
#include "rendercore.h"
#include "sgl_extern.h"

#include <string.h>

intptr_t g_fbWidth;          /* 0x3383c0 */
intptr_t g_fbHeight;         /* 0x3383c8 */
intptr_t g_fbGLWidth;        /* 0x3383d0 */
intptr_t g_fbGLHeight;       /* 0x3383d8 */
void    *g_frmBufID;         /* 0x3383e0 */
GLfloat  g_vtx[8];           /* 0x3383e8 */
GLfloat  g_tex[8];           /* 0x338408 */
GLuint   g_glFrmBufName;     /* 0x338428 */
GLuint   g_glFrmBufName2;    /* 0x33842c */
GLuint   g_glFrmBufName3;    /* 0x338430 */
GLuint   g_glFrmBufName4;    /* 0x338434 */

/* jWD_GetInterpolateType() value for nearest-neighbour scaling */
#define RENDERCORE_INTERPOLATE_NEAREST 2

/* Creates one RGB565 texture strip of the frame buffer width. */
static void RenderCore_CreateStrip(GLuint *name, int height, GLint filter)
{
    glGenTextures(1, name);
    glBindTexture(GL_TEXTURE_2D, *name);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (GLsizei)g_fbGLWidth, height, 0, GL_RGB,
                 GL_UNSIGNED_SHORT_5_6_5, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/* 0x00261fc0 size 1796
 * orientation 0..3 turns the frame buffer by 0, 90, 180, 270 degrees in the
 * projection; other values leave those matrix entries unset (sic: zero here). */
void RenderCoreInitialize(int width, int height, int orientation)
{
    GLfloat m[16];
    GLfloat sx, sy;
    GLint filter = jWD_GetInterpolateType() == RENDERCORE_INTERPOLATE_NEAREST ? GL_NEAREST
                                                                              : GL_LINEAR;

    g_fbWidth = width;
    g_fbHeight = height;
    g_fbGLWidth = (intptr_t)__utilGetGLSize((uintptr_t)(intptr_t)width);
    g_fbGLHeight = (intptr_t)__utilGetGLSize((uintptr_t)(intptr_t)height);
    g_frmBufID = CS_knlCalloc((size_t)(g_fbGLHeight * g_fbGLWidth * 2));

    switch (g_fbHeight) {
    case 240:
        RenderCore_CreateStrip(&g_glFrmBufName, 128, filter);
        RenderCore_CreateStrip(&g_glFrmBufName2, 64, filter);
        RenderCore_CreateStrip(&g_glFrmBufName3, 32, filter);
        RenderCore_CreateStrip(&g_glFrmBufName4, 16, filter);
        break;
    case 320:
        RenderCore_CreateStrip(&g_glFrmBufName, 256, filter);
        RenderCore_CreateStrip(&g_glFrmBufName2, 64, filter);
        break;
    case 400:
        RenderCore_CreateStrip(&g_glFrmBufName, 256, filter);
        RenderCore_CreateStrip(&g_glFrmBufName2, 128, filter);
        RenderCore_CreateStrip(&g_glFrmBufName3, 16, filter);
        break;
    case 640:
        RenderCore_CreateStrip(&g_glFrmBufName, 512, filter);
        RenderCore_CreateStrip(&g_glFrmBufName2, 128, filter);
        break;
    default:
        RenderCore_CreateStrip(&g_glFrmBufName, (int)g_fbGLHeight, filter);
        break;
    }

    glDisableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glVertexPointer(2, GL_FLOAT, 0, g_vtx);
    glTexCoordPointer(2, GL_FLOAT, 0, g_tex);

    /* Projection: frame buffer pixels (y down) to clip space. */
    memset(m, 0, sizeof(m));
    sx = 2.0f / (GLfloat)width;
    sy = -2.0f / (GLfloat)height;
    switch (orientation) {
    case 0:
        m[0] = sx;
        m[5] = sy;
        m[12] = -1.0f;
        m[13] = 1.0f;
        break;
    case 1:
        m[1] = -sx;
        m[4] = sy;
        m[12] = 1.0f;
        m[13] = 1.0f;
        break;
    case 2:
        m[0] = -sx;
        m[5] = -sy;
        m[12] = 1.0f;
        m[13] = -1.0f;
        break;
    case 3:
        m[1] = -sx;
        m[4] = -sy;
        m[12] = -1.0f;
        m[13] = -1.0f;
        break;
    default:
        break;
    }
    m[10] = -0.01f;
    m[15] = 1.0f;
    glLoadMatrixf(m);
}

/* 0x002626c4 size 176 */
void RendercoreFinalize(void)
{
    glDeleteTextures(1, &g_glFrmBufName);
    switch (g_fbHeight) {
    case 240:
        glDeleteTextures(1, &g_glFrmBufName2);
        glDeleteTextures(1, &g_glFrmBufName3);
        glDeleteTextures(1, &g_glFrmBufName4);
        break;
    case 400:
        glDeleteTextures(1, &g_glFrmBufName2);
        glDeleteTextures(1, &g_glFrmBufName3);
        break;
    case 320:
    case 640:
        glDeleteTextures(1, &g_glFrmBufName2);
        break;
    default:
        break;
    }
    CS_knlFree(g_frmBufID);
}

/* Sets the quad: x from left to right, y from top to bottom, with the given
 * texture coordinates. */
static void RenderCore_SetQuad(GLfloat left, GLfloat top, GLfloat right, GLfloat bottom,
                               GLfloat u0, GLfloat v0, GLfloat u1, GLfloat v1)
{
    g_vtx[0] = left;
    g_vtx[1] = top;
    g_vtx[2] = left;
    g_vtx[3] = bottom;
    g_vtx[4] = right;
    g_vtx[5] = top;
    g_vtx[6] = right;
    g_vtx[7] = bottom;
    g_tex[0] = u0;
    g_tex[1] = v0;
    g_tex[2] = u0;
    g_tex[3] = v1;
    g_tex[4] = u1;
    g_tex[5] = v0;
    g_tex[6] = u1;
    g_tex[7] = v1;
}

/* Uploads rows top..top+height of g_frmBufID to one strip and draws it over
 * columns left..right. */
static void RenderCore_DrawStrip(GLuint name, int top, int height, int left, int right)
{
    const unsigned char *pixels = (const unsigned char *)CS_GETDPTR(g_frmBufID);
    GLfloat glWidth = (GLfloat)g_fbGLWidth;

    glBindTexture(GL_TEXTURE_2D, name);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)g_fbGLWidth, height, GL_RGB,
                    GL_UNSIGNED_SHORT_5_6_5, pixels + g_fbGLWidth * top * 2);
    RenderCore_SetQuad((GLfloat)left, (GLfloat)top, (GLfloat)right, (GLfloat)(top + height),
                       (GLfloat)left / glWidth, 0.0f, (GLfloat)right / glWidth, 1.0f);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

/* 0x00262774 size 1792
 * Copies the dirty rectangle of `pixels` (g_fbWidth pitch) into g_frmBufID
 * and redraws the whole screen. Row r of g_frmBufID receives row r + 1 of
 * the source (sic), and the last dirty row is not copied. */
void RenderCoreFlush(int x, int y, int w, int h, const void *pixels)
{
    int left = x < 0 ? 0 : x;
    int top = y < 0 ? 0 : y;
    int right = x + w <= g_fbWidth ? x + w : (int)g_fbWidth;
    int bottom = y + h <= g_fbHeight ? y + h : (int)g_fbHeight;
    unsigned char *dst = (unsigned char *)CS_GETDPTR(g_frmBufID);
    const unsigned char *src = (const unsigned char *)pixels;
    int row;

    for (row = top; row + 1 < bottom; row++)
        memcpy(dst + ((intptr_t)row * g_fbGLWidth + left) * 2,
               src + ((intptr_t)(row + 1) * g_fbWidth + left) * 2, (size_t)(right - left) * 2);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(0, 0, (GLsizei)jWD_GetDisplayWidth(), (GLsizei)jWD_GetDisplayHeight());

    switch (g_fbHeight) {
    case 640:
        RenderCore_DrawStrip(g_glFrmBufName, 0, 512, left, right);
        RenderCore_DrawStrip(g_glFrmBufName2, 512, 128, left, right);
        break;
    case 400:
        RenderCore_DrawStrip(g_glFrmBufName, 0, 256, left, right);
        RenderCore_DrawStrip(g_glFrmBufName2, 256, 128, left, right);
        RenderCore_DrawStrip(g_glFrmBufName3, 384, 16, left, right);
        break;
    case 320:
        RenderCore_DrawStrip(g_glFrmBufName, 0, 256, left, right);
        RenderCore_DrawStrip(g_glFrmBufName2, 256, 64, left, right);
        break;
    default:
        /* One texture, already bound; only the dirty rectangle is drawn. */
        RenderCore_SetQuad((GLfloat)left, (GLfloat)top, (GLfloat)right, (GLfloat)bottom,
                           (GLfloat)left / (GLfloat)g_fbGLWidth, (GLfloat)top / (GLfloat)g_fbGLHeight,
                           (GLfloat)right / (GLfloat)g_fbGLWidth,
                           (GLfloat)bottom / (GLfloat)g_fbGLHeight);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)g_fbGLWidth, (GLsizei)g_fbGLHeight, GL_RGB,
                        GL_UNSIGNED_SHORT_5_6_5, CS_GETDPTR(g_frmBufID));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        break;
    }
}
