/* android_texture.c - __android_* texture entry points (0x276c74..0x278084).
 *
 * On Android these route texture uploads through textureStore, a cache that
 * spills pixel data to "texture.store" on external storage (memoryManager,
 * 2 KiB blocks) so __android_rebindAll can recreate every texture after the
 * EGL context is lost. The store is on unless jWD_GetUseSelfTextureCache().
 *
 * Not ported by design: a desktop GL context is never lost, and nothing in
 * libgame.so calls __android_create/__android_bind (only __android_init and
 * __android_rebindAll are reached, from Java.c). The functions below are the
 * store-disabled paths of the originals (flag at 0x338f40 == 0), which are
 * plain GL calls. textureStore::* and memoryManager::* are not ported.
 */
#include "sgl_extern.h"

#include <GLES/gl.h>

void __android_init(void);
void __android_bind(GLuint texture);
void __android_setTextureFilename(const char *name, intptr_t unused, int a, int b);
void __android_create(GLenum target, GLint level, GLint internalformat, GLsizei width,
                      GLsizei height, GLint border, GLenum format, GLenum type,
                      const void *pixels);
void __android_rebindAll(void);
void __android_gentextures(GLsizei n, GLuint *textures);
void __android_texparameterx(GLenum pname, GLfixed param);
void __android_paste(GLint xoffset, GLint yoffset, GLsizei width, GLsizei height,
                     GLenum format, GLenum type, const void *pixels);
void __android_setenable(int enable);
void __android_deletetextures(GLsizei n, const GLuint *textures);

/* 0x338f40: textureStore in use (copied from textureStore+0x38) */
static uint8_t s_bTextureStoreEnabled;

/* 0x276c74 size 76 */
void __android_init(void)
{
    /* original: creates textureStore::g_pTextureCache on first use */
    s_bTextureStoreEnabled = 0;
}

/* 0x276cd4 size 188 */
void __android_bind(GLuint texture)
{
    glBindTexture(GL_TEXTURE_2D, texture);
}

/* 0x276da4 size 192 - stores the name in the current store entry */
void __android_setTextureFilename(const char *name, intptr_t unused, int a, int b)
{
    (void)name; (void)unused; (void)a; (void)b;
}

/* 0x276e78 size 544 */
void __android_create(GLenum target, GLint level, GLint internalformat, GLsizei width,
                      GLsizei height, GLint border, GLenum format, GLenum type,
                      const void *pixels)
{
    GLsizei size;

    /* formats 0x190b/0x190c are the game's tags for paletted data */
    if (format - 0x190bu > 1) {
        glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
        return;
    }
    size = width * height;
    if (type == GL_UNSIGNED_BYTE) {
        size += 0x400;
        internalformat = 0x8b96;        /* GL_PALETTE8_RGB8_OES */
    } else if (type == GL_UNSIGNED_SHORT_4_4_4_4) {
        size += 0x200;
        internalformat = 0x8b98;        /* GL_PALETTE8_RGBA4_OES */
    } else if (type == GL_UNSIGNED_SHORT_5_5_5_1) {
        size += 0x200;
        internalformat = 0x8b99;        /* GL_PALETTE8_RGB5_A1_OES */
    } else if (type == GL_UNSIGNED_SHORT_5_6_5) {
        size += 0x200;
        internalformat = 0x8b97;        /* GL_PALETTE8_R5_G6_B5_OES */
    }
    glCompressedTexImage2D(target, level, (GLenum)internalformat, width, height, border, size,
                           pixels);
}

/* 0x2775b4 size 92 */
void __android_rebindAll(void)
{
    /* textureStore::rebindAll only runs when the store is in use */
}

/* 0x277a78 size 192 */
void __android_gentextures(GLsizei n, GLuint *textures)
{
    glGenTextures(n, textures);
}

/* 0x277b4c size 212 - records filter/wrap in the store entry only */
void __android_texparameterx(GLenum pname, GLfixed param)
{
    (void)pname; (void)param;
}

/* 0x277c34 size 196 */
void __android_paste(GLint xoffset, GLint yoffset, GLsizei width, GLsizei height,
                     GLenum format, GLenum type, const void *pixels)
{
    (void)xoffset; (void)yoffset; (void)width; (void)height;
    (void)format; (void)type; (void)pixels;
}

/* 0x277eb0 size 120 */
void __android_setenable(int enable)
{
    (void)enable;
}

/* 0x277f3c size 304 */
void __android_deletetextures(GLsizei n, const GLuint *textures)
{
    glDeleteTextures(n, textures);
}
