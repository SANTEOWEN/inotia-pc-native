/* SGL_Device_Android_GL11.cpp - the Android OpenGL ES 1.1 device and its
 * system font (0x26cd04..0x26e534 in libgame.so).
 *
 * SGL_Device_Android_GL11, SGL_Font, SGL_Font_Android, and the C platform
 * glue they call: SGL_*_Android_GL11 and the SGL_*Font* / SGL_*Text* helpers
 * that rasterise text through the CSGLFont Java class (j* functions, ported in
 * src/platform/cs). A "system font" handle is a malloc'ed int holding the
 * point size.
 */
#include "sgl.h"
#include "sgl_extern.h"

#include <GLES/gl.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================== */
/* SGL_Device_Android_GL11                                                  */
/* ======================================================================== */

/* 0x0026cd04 size 112 */
bool SGL_Device_Android_GL11::Initialize(void *nativeWindow, unsigned int flags)
{
    m_pPlatform = SGL_InitializeDevice_Android_GL11(nativeWindow, flags, 0);
    if (m_pPlatform != NULL) {
        SGL_GLBuffer *screen = new SGL_GLBuffer(this);
        m_pScreen = screen;
        screen->m_nWidth = m_pPlatform->nWidth;
        screen->m_nHeight = m_pPlatform->nHeight;
        m_nWidth = m_pPlatform->nWidth;
        m_nHeight = m_pPlatform->nHeight;
        m_nScaleFactor = SGL_GetScaleFactor_Android_GL11(m_pPlatform);
    }
    return m_pPlatform != NULL;
}

/* 0x0026cd88 size 200 */
SGL_Font *SGL_Device_Android_GL11::CreateFont(std::string faceName, int size)
{
    (void)faceName;
    if (size < 1)
        return NULL;
    SGL_Font_Android *font = new SGL_Font_Android;
    font->m_pSystemFont = SGL_CreateSystemFont(size);
    font->m_nSize = size;
    return font;
}

/* 0x0026cef0 size 68 */
SGL_Texture_AsciiTable *SGL_Device_Android_GL11::CreateAsciiTable(SGL_Font *font)
{
    return new SGL_Texture_AsciiTable(this, font);
}

/* 0x0026cf48 size 8 */
int SGL_Device_Android_GL11::GetScaleFactor()
{
    return m_nScaleFactor;
}

/* 0x0026cf50 size 8 */
SGL_Surface *SGL_Device_Android_GL11::GetScreenSurface()
{
    return m_pScreen;
}

/* 0x0026cf58 size 64
 * The platform record is dropped, not freed (SGL_TerminateDevice_Android_GL11
 * is never called). */
void SGL_Device_Android_GL11::Release()
{
    if (m_pPlatform != NULL)
        m_pPlatform = NULL;
    if (m_pScreen != NULL) {
        m_pScreen->Release();
        m_pScreen = NULL;
    }
}

/* 0x0026cf98 size 28 */
int SGL_Device_Android_GL11::Flush()
{
    SGL_Flush_Android_GL11(m_pPlatform);
    return 1;
}

/* ======================================================================== */
/* SGL_Font                                                                 */
/* ======================================================================== */

/* 0x0026d0d8 size 84 */
SGL_Font::SGL_Font()
{
    m_FaceName.assign("");
    m_nSize = 0;
    m_nRefCount = 1;
}

/* 0x0026d148 size 36 */
SGL_Font::~SGL_Font()
{
}

/* 0x0026d170 size 20
 * A count that already reached 0 stays 0. */
void SGL_Font::Retain()
{
    if (m_nRefCount != 0)
        m_nRefCount++;
}

/* 0x0026d184 size 36 */
void SGL_Font::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount != 0)
        return;
    delete this;
}

/* ======================================================================== */
/* SGL_Font_Android                                                         */
/* ======================================================================== */

/* 0x0026ce8c size 80 */
SGL_Font_Android *SGL_Font_Android::Create(std::string faceName, int size)
{
    (void)faceName;
    if (size < 1)
        return NULL;
    SGL_Font_Android *font = new SGL_Font_Android;
    font->m_pSystemFont = SGL_CreateSystemFont(size);
    font->m_nSize = size;
    return font;
}

/* 0x0026d1a8 size 104 */
SGL_Font_Android::SGL_Font_Android()
    : SGL_Font(), m_pSystemFont(NULL)
{
}

/* 0x0026d22c size 100 */
SGL_Font_Android::~SGL_Font_Android()
{
    if (m_pSystemFont != NULL) {
        SGL_DestroyFont(m_pSystemFont);
        m_pSystemFont = NULL;
    }
}

/* 0x0026d2b8 size 20 */
void SGL_Font_Android::Retain()
{
    if (m_nRefCount != 0)
        m_nRefCount++;
}

/* 0x0026d2cc size 36 */
void SGL_Font_Android::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount != 0)
        return;
    delete this;
}

/* 0x0026d2f0 size 4 */
const char *SGL_Font_Android::GetFontFamilyNames()
{
    return SGL_GetFontFamilyNames();
}

/* 0x0026d2f4 size 4 */
const char *SGL_Font_Android::GetFontFacesForFamilyName(const char *family)
{
    return SGL_GetFontFaceNamesForFamilyName(family);
}

/* 0x0026d2f8 size 604
 * Rasterises one line of text into a new GL_ALPHA texture (one pixel wider
 * than the measured text). */
int SGL_Font_Android::RenderToTexture(SGL_Texture *texture, const void *text, int len,
                                      SGL_FontEncoding encoding)
{
    SGL_ImageBuffer image(texture->m_pDevice);
    int width;
    int height;

    SGL_GetTextSize(m_pSystemFont, (const char *)text, encoding, &width, &height);
    width++;
    unsigned int glWidth = SGL_Util::GetGLSize((unsigned int)width);
    unsigned int glHeight = SGL_Util::GetGLSize((unsigned int)height);
    image.Create(SGL::s_pPixelFormat_Alpha, (int)glWidth, (int)glHeight, (int)glWidth);
    SGL_RenderFontToAlphaImage((unsigned char *)image.m_pBuffer, glWidth, glHeight,
                               (const char *)text, len, encoding, m_pSystemFont);

    texture->Destroy();
    texture->Create(GL_ALPHA, GL_UNSIGNED_BYTE, (unsigned int)width, (unsigned int)height, 0,
                    NULL);
    texture->Update(0, 0, glWidth, glHeight, image.m_pBuffer);
    return 1;
}

/* 0x0026d58c size 668
 * Word-wrapped variant. fixedWidth != 0 makes the texture exactly `width`
 * wide instead of the measured width; it also selects the alignment passed to
 * CSGLFont.drawTextInRect. */
int SGL_Font_Android::RenderToTextureInRect(SGL_Texture *texture, const void *text, int len,
                                            int width, SGL_FontEncoding encoding, int fixedWidth,
                                            SGL_LineBreakMode mode)
{
    SGL_ImageBuffer image(texture->m_pDevice);
    int textWidth;
    int textHeight;

    SGL_GetTextSizeInRect(m_pSystemFont, (const char *)text, encoding, width, &textWidth,
                          &textHeight, mode);
    if (fixedWidth != 0)
        textWidth = width;
    unsigned int glWidth = SGL_Util::GetGLSize((unsigned int)textWidth);
    unsigned int glHeight = SGL_Util::GetGLSize((unsigned int)textHeight);
    image.Create(SGL::s_pPixelFormat_Alpha, (int)glWidth, (int)glHeight, (int)glWidth);
    SGL_RenderFontToAlphaImageInRect((unsigned char *)image.m_pBuffer, (int)glWidth,
                                     (int)glHeight, (const char *)text, len, textWidth,
                                     textHeight, encoding, m_pSystemFont, fixedWidth, mode);

    texture->Destroy();
    texture->Create(GL_ALPHA, GL_UNSIGNED_BYTE, (unsigned int)textWidth,
                    (unsigned int)textHeight, 0, NULL);
    texture->Update(0, 0, glWidth, glHeight, image.m_pBuffer);
    return 1;
}

/* 0x0026d864 size 68 */
SGL_Texture_Text *SGL_Font_Android::CreateTextTexture(SGL_Device *device)
{
    return new SGL_Texture_Text(device, this);
}

/* 0x0026d8bc size 84 */
int SGL_Font_Android::GetStringWidth(const void *text, SGL_FontEncoding encoding)
{
    int width;
    int height;

    SGL_GetTextSize(m_pSystemFont, (const char *)text, encoding, &width, &height);
    return width;
}

/* 0x0026d910 size 84 */
int SGL_Font_Android::GetStringHeight(const void *text, SGL_FontEncoding encoding)
{
    int width;
    int height;

    SGL_GetTextSize(m_pSystemFont, (const char *)text, encoding, &width, &height);
    return height;
}

/* 0x0026d964 size 100 */
int SGL_Font_Android::GetStringWidthInRect(const void *text, int width,
                                           SGL_FontEncoding encoding, SGL_LineBreakMode mode)
{
    int textWidth;
    int textHeight;

    SGL_GetTextSizeInRect(m_pSystemFont, (const char *)text, encoding, width, &textWidth,
                          &textHeight, mode);
    return textWidth;
}

/* 0x0026d9c8 size 100
 * QUIRK: returns the width, like GetStringWidthInRect (ldr w0, [sp, #4] reads
 * the outWidth slot). */
int SGL_Font_Android::GetStringHeightInRect(const void *text, int width,
                                            SGL_FontEncoding encoding, SGL_LineBreakMode mode)
{
    int textWidth;
    int textHeight;

    SGL_GetTextSizeInRect(m_pSystemFont, (const char *)text, encoding, width, &textWidth,
                          &textHeight, mode);
    return textWidth;
}

/* ======================================================================== */
/* Platform glue (C)                                                        */
/* ======================================================================== */

/* 0x0026da2c size 60 */
unsigned int SGL_GetGLSize(unsigned int size)
{
    if (size < 2)
        return 1;
    unsigned int glSize = 1;
    unsigned int bits = size;
    unsigned int last;
    do {
        glSize *= 2;
        if (glSize == size)
            return glSize;
        last = bits;
        bits >>= 1;
    } while (last > 1);
    return glSize;
}

/* 0x0026da68 size 8 */
void SGL_GetTextSizeInRect_WithSGLFont(SGL_Font_Android *font, const char *text, int encoding,
                                       int width, int *outWidth, int *outHeight, int mode)
{
    SGL_GetTextSizeInRect(font->m_pSystemFont, text, encoding, width, outWidth, outHeight, mode);
}

/* 0x0026dc7c size 72
 * nativeWindow and flags are ignored; the screen size comes from Java. */
SGL_AndroidGL11 *SGL_InitializeDevice_Android_GL11(void *nativeWindow, unsigned int flags,
                                                   int reserved)
{
    (void)nativeWindow;
    (void)flags;
    (void)reserved;
    SGL_AndroidGL11 *platform = (SGL_AndroidGL11 *)malloc(sizeof(SGL_AndroidGL11));
    platform->nScaleFactor = 1;
    platform->nWidth = (int)jWD_GetDisplayWidth();
    platform->nHeight = (int)jWD_GetDisplayHeight();
    platform->nType = 1;
    return platform;
}

/* 0x0026dcc4 size 4 */
void SGL_Flush_Android_GL11(SGL_AndroidGL11 *platform)
{
    (void)platform;
    jRequestRender();
}

/* 0x0026dcc8 size 8 */
int SGL_GetScaleFactor_Android_GL11(SGL_AndroidGL11 *platform)
{
    return platform->nScaleFactor;
}

/* 0x0026dcd0 size 4 */
void SGL_TerminateDevice_Android_GL11(SGL_AndroidGL11 *platform)
{
    free(platform);
}

/* 0x0026dcd4 size 40 */
int *SGL_CreateSystemFont(int size)
{
    int *font = (int *)malloc(sizeof(int));
    *font = size;
    return font;
}

/* 0x0026dcfc size 12 */
const char *SGL_GetFontFamilyNames(void)
{
    return "SERIF";
}

/* 0x0026dd08 size 12 */
const char *SGL_GetFontFaceNamesForFamilyName(const char *family)
{
    (void)family;
    return "SGL_GetFontFaceNamesForFamilyName()";
}

/* 0x0026dd14 size 40 */
int *SGL_CreateFontWithFaceName(const char *faceName, int size)
{
    (void)faceName;
    int *font = (int *)malloc(sizeof(int));
    *font = size;
    return font;
}

/* 0x0026dd3c size 12 */
const char *SGL_GetFontFaceName(int *font)
{
    (void)font;
    return "SGL_GetFontFaceName()";
}

/* 0x0026dd48 size 4 */
void SGL_DestroyFont(int *font)
{
    free(font);
}

/* 0x0026dd4c size 516
 * Draws one line with CSGLFont.drawText and copies the alpha channel of the
 * ARGB result (row stride = the returned width) into `dst` (stride `width`).
 * The row count is 1.3 x the point size; `height`, `len` and `encoding` are
 * ignored. */
void SGL_RenderFontToAlphaImage(unsigned char *dst, unsigned int width, unsigned int height,
                                const char *text, int len, int encoding, int *font)
{
    (void)height;
    (void)len;
    (void)encoding;
    int size = *font;
    unsigned int srcWidth = (unsigned int)jDrawText(text, (int)strlen(text), size, 0) & 0xffff;
    SGL_GetGLSize(srcWidth);  /* result unused */
    const uint32_t *src = jGetPixelBufferPointer();
    unsigned int rows = (unsigned int)((float)size * 1.3f);

    for (unsigned int y = 0; (int)rows > 0 && y < rows; y++) {
        for (unsigned int x = 0; x < width; x++)
            dst[y * width + x] = (unsigned char)(src[y * srcWidth + x] >> 24);
    }
}

/* 0x0026df50 size 588
 * Draws one glyph run at (x, y) of a 512-pixel-wide alpha atlas (the ASCII
 * table). The source rows are `width` pixels apart. */
void SGL_RenderFontToAlphaImageInRectEx(unsigned char *dst, int width, int height, int x, int y,
                                        const char *text, int len, int rectWidth, int encoding,
                                        int *font, int align, int wrap)
{
    (void)len;
    (void)rectWidth;
    (void)encoding;
    (void)align;
    (void)wrap;
    jDrawText(text, (int)strlen(text), *font, 0);
    const uint32_t *src = jGetPixelBufferPointer();

    for (unsigned int row = 0; (unsigned int)y + row < (unsigned int)(y + height); row++) {
        for (unsigned int col = 0; (unsigned int)x + col < (unsigned int)(x + width); col++)
            dst[(y + row) * 0x200 + x + col] = (unsigned char)(src[row * width + col] >> 24);
    }
}

/* 0x0026e19c size 568
 * Word-wrapped text (CSGLFont.drawTextInRect) copied into `dst` (stride
 * `width`). fixedWidth 1 -> Java alignment 2, 2 -> 1, else 0. */
void SGL_RenderFontToAlphaImageInRect(unsigned char *dst, int width, int height, const char *text,
                                      int len, int textWidth, int textHeight, int encoding,
                                      int *font, int align, int mode)
{
    (void)height;
    (void)len;
    (void)encoding;
    int javaAlign = 2;
    if (align != 1)
        javaAlign = align == 2;
    jDrawTextInRect(text, (int)strlen(text), *font, 0, javaAlign, textWidth, mode == 0);
    const uint32_t *src = jGetPixelBufferPointer();

    for (int row = 0; row < textHeight; row++) {
        for (int col = 0; col < textWidth; col++)
            dst[row * width + col] = (unsigned char)(src[row * textWidth + col] >> 24);
    }
}

/* 0x0026e3d4 size 100 */
void SGL_GetTextSize(int *font, const char *text, int encoding, int *outWidth, int *outHeight)
{
    (void)encoding;
    /* PORT: 0x400 in the original; texts are measured in twice the size here */
    jGetStringWidthHeightInRect(text, (int)strlen(text), *font, 0, 0x800, outWidth, outHeight, 0);
}

/* 0x0026e438 size 136 */
void SGL_GetAsciiTextSize(int *font, const char *text, unsigned int encoding, int *outWidth,
                          int *outHeight)
{
    int width;
    int height;

    if (encoding < 2) {
        int size = *font;
        width = (int)jGetStringWidth(text, (int)strlen(text), size, 0);
        height = (int)((float)size * 1.3f);
    } else {
        width = 0;
        height = 0;
    }
    *outWidth = width;
    *outHeight = height;
}

/* 0x0026e4c0 size 116 */
void SGL_GetTextSizeInRect(int *font, const char *text, int encoding, int width, int *outWidth,
                           int *outHeight, int mode)
{
    (void)encoding;
    jGetStringWidthHeightInRect(text, (int)strlen(text), *font, 0, width, outWidth, outHeight,
                                mode == 0);
}
