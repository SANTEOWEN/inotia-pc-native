/* SGL_Core.cpp - SGL engine classes (0x26afa0..0x26cd04 in libgame.so).
 *
 * SGL, SGL_Device (base), SGL_Context*, SGL_Surface, SGL_Drawable,
 * SGL_PixelFormat, SGL_ImageBuffer, SGL_GLBuffer, SGL_Image, SGL_Texture,
 * SGL_Texture_Text, SGL_Texture_AsciiTable, SGL_Util, SGL_Resource.
 */
#include "sgl.h"
#include "sgl_extern.h"
#include "image_decode.h"

#include <GLES/gl.h>
#include <stdlib.h>
#include <string.h>

SGL_PixelFormat *SGL::s_pPixelFormat_R5G6B5   = new SGL_PixelFormat;
SGL_PixelFormat *SGL::s_pPixelFormat_R8G8B8A8 = new SGL_PixelFormat;
SGL_PixelFormat *SGL::s_pPixelFormat_Alpha    = new SGL_PixelFormat;

/* ======================================================================== */
/* SGL                                                                      */
/* ======================================================================== */

/* 0x0026afa0 size 96 */
SGL::SGL()
{
    SGL_PixelFormat *rgb565 = s_pPixelFormat_R5G6B5;
    SGL_PixelFormat *alpha = s_pPixelFormat_Alpha;

    rgb565->BitsPerPixel = 16;
    rgb565->BytesPerPixel = 2;
    rgb565->Rloss = 3;
    rgb565->Gloss = 2;
    rgb565->Bloss = 3;
    rgb565->Aloss = 8;
    rgb565->Rshift = 11;
    rgb565->Gshift = 5;
    rgb565->Bshift = 0;
    rgb565->Ashift = 0;
    rgb565->Rmask = 0xf800;
    rgb565->Gmask = 0x07e0;
    rgb565->Bmask = 0x001f;
    rgb565->Amask = 0;

    alpha->BitsPerPixel = 8;
    alpha->BytesPerPixel = 1;
    alpha->Rloss = 8;
    alpha->Gloss = 8;
    alpha->Bloss = 8;
    alpha->Aloss = 0;
    alpha->Rshift = 0;
    alpha->Gshift = 0;
    alpha->Bshift = 0;
    alpha->Ashift = 0;
    alpha->Rmask = 0;
    alpha->Gmask = 0;
    alpha->Bmask = 0;
    alpha->Amask = 0xff;
    /* s_pPixelFormat_R8G8B8A8 is never filled in (original behaviour). */
}

/* 0x0026b000 size 180 */
SGL_Device *SGL::CreateDevice(SGL_Devices type, void *nativeWindow, unsigned int flags)
{
    if (type == SGL_DEVICE_ANDROID_GL11) {
        SGL_Device *device = new SGL_Device_Android_GL11;
        if (device->Initialize(nativeWindow, flags))
            return device;
        device->Release();  /* original leaks the object here */
    }
    return NULL;
}

/* 0x0026b0c8 size 16 */
SGL_PixelFormat *SGL::GetPixelFormat_R5G6B5()
{
    return s_pPixelFormat_R5G6B5;
}

/* 0x0026b0d8 size 16 */
SGL_PixelFormat *SGL::GetPixelFormat_R8G8B8A8()
{
    return s_pPixelFormat_R8G8B8A8;
}

/* 0x0026b0e8 size 16 */
SGL_PixelFormat *SGL::GetPixelFormat_Alpha()
{
    return s_pPixelFormat_Alpha;
}

/* ======================================================================== */
/* SGL_Device                                                               */
/* ======================================================================== */

/* 0x0026b0f8 size 4 */
void SGL_Device::Release()
{
}

/* 0x0026b0fc size 160 */
SGL_Image *SGL_Device::CreateImage(SGL_PixelFormat *format, int width, int height)
{
    SGL_Image *image = NULL;

    if (width > 0 && height > 0) {
        image = new SGL_Image(this);
        if (!image->Create(format, width, height)) {
            image->Release();
            image = NULL;
        }
    }
    return image;
}

/* 0x0026b1e8 size 200 */
SGL_ImageBuffer *SGL_Device::CreateImageBuffer(SGL_PixelFormat *format, int width, int height)
{
    SGL_ImageBuffer *buffer = NULL;

    if (width > 0 && height > 0) {
        buffer = new SGL_ImageBuffer(this);
        if (!buffer->Create(format, width, height, 0)) {
            buffer->Release();
            buffer = NULL;
        }
    }
    return buffer;
}

/* 0x0026b358 size 52 */
SGL_Texture *SGL_Device::CreateTexture()
{
    return new SGL_Texture(this);
}

/* 0x0026b3a0 size 8 */
SGL_Font *SGL_Device::CreateFont(std::string faceName, int size)
{
    (void)faceName;
    (void)size;
    return NULL;
}

/* 0x0026b3a8 size 8 */
SGL_Texture_AsciiTable *SGL_Device::CreateAsciiTable(SGL_Font *font)
{
    (void)font;
    return NULL;
}

/* ======================================================================== */
/* SGL_Context                                                              */
/* ======================================================================== */

/* 0x0026b3b0 size 56 */
SGL_Context::SGL_Context()
{
    m_eBlend = SGL_BLEND_ALPHA;
    memset(m_aMatrix, 0, sizeof(m_aMatrix));
    m_aMatrix[0] = 0x10000;
    m_aMatrix[5] = 0x10000;
    m_aMatrix[10] = 0x10000;
    m_aMatrix[15] = 0x10000;
    m_fxRed = 0x10000;
    m_fxGreen = 0x10000;
    m_fxBlue = 0x10000;
    m_fxAlpha = 0x10000;
}

/* 0x0026b3e8 size 4 */
void SGL_Context::AppendContext(SGL_Context *other)
{
    (void)other;
}

/* 0x0026b3ec size 8 */
void SGL_Context::SetBlend(SGL_Blend blend)
{
    m_eBlend = blend;
}

/* 0x0026b3f4 size 8 */
void SGL_Context::SetAlpha(int alpha)
{
    m_fxAlpha = alpha;
}

/* 0x0026b3fc size 12 */
void SGL_Context::SetColor(int r, int g, int b)
{
    m_fxRed = r;
    m_fxGreen = g;
    m_fxBlue = b;
}

/* The three matrix builders all left-multiply m_aMatrix by one transform
 * using GL's modelview stack as the calculator. */

/* 0x0026b408 size 96 */
void SGL_Context_GLfixed::Translate(int x, int y)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatex(x, y, 0);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b468 size 88 */
void SGL_Context_GLfixed::Rotate(int degrees)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatex(degrees, 0, 0, 0x10000);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b4c0 size 96 */
void SGL_Context_GLfixed::Scale(int sx, int sy)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glScalex(sx, sy, 0x10000);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b520 size 96 */
void SGL_Context_FB::Translate(int x, int y)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatex(x << 16, y << 16, 0);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b580 size 88 */
void SGL_Context_FB::Rotate(int degrees)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatex(degrees << 16, 0, 0, 0x10000);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b5d8 size 136 */
void SGL_Context_FB::Scale(int sx, int sy)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glScalex((sx << 16) / 100, (sy << 16) / 100, 0x10000);
    glMultMatrixx(m_aMatrix);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* 0x0026b660 size 204
 * Builds (not multiplies) the matrix of one SNA frame layer: rotate and scale
 * (tenths) about the pixel centre at (x, y). */
void SGL_Context_SNA::SNALayer(int rotate, int scaleX, int scaleY, int unused3, int unused4,
                               int x, int y)
{
    (void)unused3;
    (void)unused4;
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatex((x << 16) | 0x8000, (y << 16) | 0x8000, 0);
    glRotatex(rotate << 16, 0, 0, 0x10000);
    glScalex((scaleX << 16) / 10, (scaleY << 16) / 10, 0x10000);
    glTranslatex(-0x8000, -0x8000, 0);
    glGetFixedv(GL_MODELVIEW_MATRIX, m_aMatrix);
    glPopMatrix();
}

/* ======================================================================== */
/* SGL_Surface / SGL_Drawable                                               */
/* ======================================================================== */

/* 0x0026b72c size 32 */
SGL_Surface::SGL_Surface(SGL_Device *device)
    : m_nRefCount(1), m_nWidth(0), m_nHeight(0), m_pDevice(device)
{
}

/* 0x0026dabc size 4 */
SGL_Surface::~SGL_Surface()
{
}

/* 0x0026b74c size 36 */
void SGL_Surface::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* 0x0026b770 size 32 */
SGL_Drawable::SGL_Drawable(SGL_Device *device)
    : m_nRefCount(1), m_nWidth(0), m_nHeight(0), m_pDevice(device)
{
}

/* 0x0026da74 size 4 */
SGL_Drawable::~SGL_Drawable()
{
}

/* 0x0026b790 size 36 */
void SGL_Drawable::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* ======================================================================== */
/* SGL_PixelFormat                                                          */
/* ======================================================================== */

/* 0x0026b7b4 size 88 */
unsigned int SGL_PixelFormat::GetPixelFromRGBA(unsigned char r, unsigned char g, unsigned char b,
                                               unsigned char a)
{
    return ((unsigned int)(r >> Rloss) << Rshift) | ((unsigned int)(g >> Gloss) << Gshift)
         | ((unsigned int)(b >> Bloss) << Bshift) | ((unsigned int)(a >> Aloss) << Ashift);
}

/* 0x0026b80c size 120 */
void SGL_PixelFormat::GetRGBAFromPixel(unsigned int pixel, unsigned char *r, unsigned char *g,
                                       unsigned char *b, unsigned char *a)
{
    *r = (unsigned char)(((pixel & Rmask) >> Rshift) << Rloss);
    *g = (unsigned char)(((pixel & Gmask) >> Gshift) << Gloss);
    *b = (unsigned char)(((pixel & Bmask) >> Bshift) << Bloss);
    *a = (unsigned char)(((pixel & Amask) >> Ashift) << Aloss);
}

/* ======================================================================== */
/* SGL_ImageBuffer                                                          */
/* ======================================================================== */

/* 0x0026b884 size 48 */
SGL_ImageBuffer::SGL_ImageBuffer(SGL_Device *device)
    : SGL_Surface(device), m_Format(), m_pBuffer(NULL), m_nBytesPerPixel(0), m_nBytesPerLine(0)
{
}

/* 0x0026b2c4 size 148
 * Rows are 4-byte aligned unless bytesPerLine is given. */
bool SGL_ImageBuffer::Create(SGL_PixelFormat *format, int width, int height, int bytesPerLine)
{
    if (format == NULL)
        return false;
    if (width <= 0 || height <= 0)
        return false;

    m_nWidth = width;
    m_nHeight = height;
    m_Format = *format;
    int bpl = (m_Format.BytesPerPixel * width + 3) & ~3;
    if (bytesPerLine != 0)
        bpl = bytesPerLine;
    m_nBytesPerPixel = m_Format.BytesPerPixel;
    m_nBytesPerLine = bpl;
    m_pBuffer = malloc((size_t)(bpl * height));
    memset(m_pBuffer, 0, (size_t)(bpl * height));
    return true;
}

/* 0x0026cb84 size 60 */
SGL_ImageBuffer::~SGL_ImageBuffer()
{
    if (m_pBuffer != NULL) {
        /* RULE-EXCEPTION: R36, the original frees the malloc'ed pixels with
         * operator delete; free() is the defined equivalent. */
        free(m_pBuffer);
        m_pBuffer = NULL;
    }
}

/* 0x0026b8b4 size 100 */
void SGL_ImageBuffer::Release()
{
    if (m_nRefCount == 1) {
        Destroy();
        m_pBuffer = NULL;
    }
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* 0x0026b918 size 44 */
void SGL_ImageBuffer::Destroy()
{
    if (m_pBuffer != NULL) {
        free(m_pBuffer);  /* operator delete in the original, see the destructor */
        m_pBuffer = NULL;
    }
}

/* 0x0026b944 size 8 */
int SGL_ImageBuffer::Clear()
{
    return 0;
}

/* 0x0026b94c size 8 */
int SGL_ImageBuffer::Draw(SGL_Drawable *drawable, int x, int y, SGL_Context *ctx)
{
    (void)drawable;
    (void)x;
    (void)y;
    (void)ctx;
    return 0;
}

/* 0x0026b954 size 8 */
void *SGL_ImageBuffer::GetBuffer()
{
    return m_pBuffer;
}

/* 0x0026b95c size 8 */
int SGL_ImageBuffer::GetWidth()
{
    return m_nWidth;
}

/* 0x0026b964 size 8 */
int SGL_ImageBuffer::GetHeight()
{
    return m_nHeight;
}

/* 0x0026b96c size 8 */
int SGL_ImageBuffer::GetBPL()
{
    return m_nBytesPerLine;
}

/* 0x0026b974 size 8 */
SGL_PixelFormat *SGL_ImageBuffer::GetPixelFormat()
{
    return &m_Format;
}

/* ======================================================================== */
/* SGL_GLBuffer                                                             */
/* ======================================================================== */

/* 0x0026b97c size 32 */
SGL_GLBuffer::SGL_GLBuffer(SGL_Device *device)
    : SGL_Surface(device)
{
}

/* 0x0026dac0 size 4 */
SGL_GLBuffer::~SGL_GLBuffer()
{
}

/* 0x0026b99c size 36 */
void SGL_GLBuffer::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* 0x0026b9c0 size 48 */
int SGL_GLBuffer::Clear()
{
    glClearColorx(10000, 10000, 10000, 0x10000);
    glClear(GL_COLOR_BUFFER_BIT);
    return 1;
}

/* 0x0026b9f0 size 8 */
int SGL_GLBuffer::Draw(SGL_Drawable *drawable, int x, int y, SGL_Context *ctx)
{
    (void)drawable;
    (void)x;
    (void)y;
    (void)ctx;
    return 0;
}

/* 0x0026b9f8 size 8 */
int SGL_GLBuffer::Draw(SGL_Drawable *drawable, int x, int y, int sx, int sy, int sw, int sh,
                       SGL_Context *ctx)
{
    (void)drawable;
    (void)x;
    (void)y;
    (void)sx;
    (void)sy;
    (void)sw;
    (void)sh;
    (void)ctx;
    return 0;
}

/* ======================================================================== */
/* SGL_Image                                                                */
/* ======================================================================== */

/* 0x0026ba00 size 36 */
SGL_Image::SGL_Image(SGL_Device *device)
    : SGL_Drawable(device), m_pImageBuffer(NULL), m_pTexture(NULL)
{
}

/* 0x0026ba24 size 92 */
SGL_Image::~SGL_Image()
{
    if (m_pImageBuffer != NULL)
        delete m_pImageBuffer;
    if (m_pTexture != NULL)
        delete m_pTexture;
}

/* 0x0026bac4 size 36 */
void SGL_Image::Release()
{
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* 0x0026b1b0 size 56 */
bool SGL_Image::Create(SGL_PixelFormat *format, int width, int height)
{
    m_pImageBuffer = m_pDevice->CreateImageBuffer(format, width, height);
    if (m_pImageBuffer != NULL) {
        m_nWidth = m_pImageBuffer->m_nWidth;
        m_nHeight = m_pImageBuffer->m_nHeight;
    }
    return m_pImageBuffer != NULL;
}

/* 0x0026baa4 size 32 */
bool SGL_Image::CreateFromImageBuffer(SGL_ImageBuffer *buffer)
{
    if (buffer == NULL)
        return false;
    m_pImageBuffer = buffer;
    m_nWidth = buffer->m_nWidth;
    m_nHeight = buffer->m_nHeight;
    return true;
}

/* 0x0026bae8 size 8 */
SGL_Image *SGL_Image::FromResource(SGL_Resource *resource)
{
    (void)resource;
    return NULL;
}

/* 0x0026baf0 size 64 */
SGL_Image *SGL_Image::FromImageBuffer(SGL_ImageBuffer *buffer)
{
    SGL_Image *image = new SGL_Image(buffer->m_pDevice);
    image->m_pImageBuffer = buffer;
    image->m_nWidth = buffer->m_nWidth;
    image->m_nHeight = buffer->m_nHeight;
    return image;
}

/* 0x0026bb44 size 68 */
bool SGL_Image::EnableTextureMapping()
{
    if (m_pTexture != NULL)
        return false;
    m_pTexture = SGL_Texture::FromImageBuffer(m_pImageBuffer);
    return m_pTexture != NULL;
}

/* 0x0026bc60 size 16
 * Ghidra shows the partial-update overload reading this->m_pTexture and doing
 * nothing else. */
bool SGL_Image::UpdateTextureMapping(unsigned int x, unsigned int y, unsigned int w,
                                     unsigned int h)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    return m_pTexture != NULL;
}

/* 0x0026bc78 size 160 */
bool SGL_Image::UpdateTextureMapping()
{
    if (m_pTexture == NULL)
        return false;
    return m_pTexture->UpdateFromImageBuffer(m_pImageBuffer);
}

/* 0x0026bdb4 size 56 */
bool SGL_Image::DisableTextureMapping()
{
    if (m_pTexture != NULL) {
        m_pTexture->Release();
        m_pTexture = NULL;
    }
    return true;
}

/* ======================================================================== */
/* SGL_Texture                                                              */
/* ======================================================================== */

/* 0x0026bdec size 56 */
SGL_Texture::SGL_Texture(SGL_Device *device)
    : SGL_Drawable(device)
{
    m_fxMaxU = 0;
    memset(m_aUnknown24, 0, sizeof(m_aUnknown24));
    m_fxMaxV = 0;
    memset(m_aUnknown34, 0, sizeof(m_aUnknown34));
    m_nGLWidth = 0;
    m_nGLHeight = 0;
    m_aUnknown48[0] = 0;
    m_aUnknown48[1] = 0;
    memset(m_aName, 0, sizeof(m_aName));
    m_eFormat = 0;
    m_eType = 0;
    m_bUnknown68 = 0;
    m_nState = SGL_TEXTURE_EMPTY;
}

/* 0x0026be24 size 72 */
SGL_Texture::~SGL_Texture()
{
    /* Release() deletes the object when the count reaches zero; from the
     * destructor that must not happen again, so only the GL side is undone
     * here. The original loops on the virtual Release(). */
    if (m_nRefCount != 0) {
        m_nRefCount = 0;
        Destroy();
    }
}

/* 0x0026c028 size 60 (SGL_Util::GetGLSize; inlined into Create)
 * Smallest power of two >= size. */
unsigned int SGL_Util::GetGLSize(unsigned int size)
{
    if (size < 2)
        return 1;
    unsigned int gl = 1;
    unsigned int rest = size;
    for (;;) {
        gl *= 2;
        if (gl == size)
            break;
        bool more = rest > 1;
        rest >>= 1;
        if (!more)
            break;
    }
    return gl;
}

/* 0x0026be94 size 404
 * external != 0 creates no GL texture (the pixels live elsewhere). */
bool SGL_Texture::Create(GLenum format, GLenum type, unsigned int width, unsigned int height,
                         unsigned char external, void *pixels)
{
    unsigned int glWidth;
    unsigned int glHeight;
    GLsizei count;

    if (external == 0) {
        glWidth = SGL_Util::GetGLSize(width);
        glHeight = SGL_Util::GetGLSize(height);
        count = 1;
        m_nGLWidth = (int)glWidth;
        m_nGLHeight = (int)glHeight;
        m_aUnknown48[0] = 0;
        m_aUnknown48[1] = 0;
        m_nState = SGL_TEXTURE_READY;
        m_fxMaxU = glWidth != 0 ? (GLfixed)((width << 16) / glWidth) : 0;
        m_fxMaxV = glHeight != 0 ? (GLfixed)((height << 16) / glHeight) : 0;
    } else {
        glWidth = 0;
        glHeight = 0;
        count = 0;
    }
    m_eFormat = format;
    m_eType = type;
    m_nWidth = (int)width;
    m_nHeight = (int)height;
    glGenTextures(count, &m_aName[0]);
    if (external == 0) {
        glBindTexture(GL_TEXTURE_2D, m_aName[0]);
        glTexImage2D(GL_TEXTURE_2D, 0, (GLint)m_eFormat, (GLsizei)glWidth, (GLsizei)glHeight, 0,
                     m_eFormat, m_eType, NULL);
        if (pixels != NULL)
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)width, (GLsizei)height, m_eFormat,
                            m_eType, pixels);
        glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    return true;
}

/* 0x0026c064 size 152 */
bool SGL_Texture::Destroy()
{
    for (int i = 0; i < 4; i++) {
        if (m_aName[i] != 0) {
            glDeleteTextures(1, &m_aName[i]);
            m_aName[i] = 0;
        }
    }
    m_nState = SGL_TEXTURE_EMPTY;
    return true;
}

/* 0x0026c0fc size 140 */
bool SGL_Texture::Update(unsigned int x, unsigned int y, unsigned int w, unsigned int h,
                         void *pixels)
{
    if (m_nState != SGL_TEXTURE_READY)
        return false;
    glBindTexture(GL_TEXTURE_2D, m_aName[0]);
    glTexSubImage2D(GL_TEXTURE_2D, 0, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, m_eFormat,
                    m_eType, pixels);
    return true;
}

/* 0x0026bd18 size 156 */
bool SGL_Texture::UpdateFromImageBuffer(SGL_ImageBuffer *buffer)
{
    if (buffer->m_nWidth != m_nWidth || buffer->m_nHeight != m_nHeight)
        return false;
    return Update(0, 0, (unsigned int)buffer->m_nWidth, (unsigned int)buffer->m_nHeight,
                  buffer->m_pBuffer);
}

/* 0x0026bc70 size 8 */
bool SGL_Texture::UpdateFromImageBuffer(SGL_ImageBuffer *buffer, unsigned int x, unsigned int y,
                                        unsigned int w, unsigned int h)
{
    (void)buffer;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    return true;
}

/* 0x0026bb88 size 196
 * Only 16-bit (RGB565) buffers can become textures. */
SGL_Texture *SGL_Texture::FromImageBuffer(SGL_ImageBuffer *buffer)
{
    SGL_Texture *texture = new SGL_Texture(buffer->m_pDevice);

    if (buffer->m_Format.BitsPerPixel == 16
        && texture->Create(GL_RGB, GL_UNSIGNED_SHORT_5_6_5, (unsigned int)buffer->m_nWidth,
                           (unsigned int)buffer->m_nHeight, 0, NULL)
        && texture->Update(0, 0, (unsigned int)buffer->m_nWidth, (unsigned int)buffer->m_nHeight,
                           buffer->m_pBuffer))
        return texture;
    texture->Release();
    return NULL;
}

/* Maps a decoded PNG's bit depth to the GL upload format (inlined in both
 * resource loaders). */
static bool SGL_GetTextureFormat(int bitCount, GLenum *format, GLenum *type)
{
    if (bitCount == 16) {
        *format = GL_RGB;
        *type = GL_UNSIGNED_SHORT_5_6_5;
        return true;
    }
    if (bitCount == 32) {
        *format = GL_RGBA;
        *type = GL_UNSIGNED_BYTE;
        return true;
    }
    return false;
}

/* 0x0026c188 size 396
 * Re-creates an existing texture object from a PNG resource (context loss). */
SGL_Texture *SGL_Texture::FromTexture(SGL_Texture *texture, SGL_Resource *resource)
{
    DECODE_BITMAP bitmap;
    GLenum format;
    GLenum type;

    if (resource == NULL || resource->m_pData == NULL || resource->m_nSize == 0) {
        CS_knlPrintk("pResource Error");
        return NULL;
    }
    DecodePNG(&bitmap, resource->m_pData, resource->m_nSize);
    if (!SGL_GetTextureFormat(bitmap.biBitCount, &format, &type)) {
        if (bitmap.hPalette != NULL)
            CS_knlFree(bitmap.hPalette);
        if (bitmap.hPixels != NULL)
            CS_knlFree(bitmap.hPixels);
        CS_knlPrintk("BITMAP IMAGE is not 32 or 16 bit");
        return NULL;
    }
    if (CS_GETDPTR(bitmap.hPixels) == NULL)
        CS_knlPrintk("BITMAP pixel Data Error");
    texture->Create(format, type, (unsigned int)bitmap.biWidth, (unsigned int)bitmap.biHeight, 0,
                    CS_GETDPTR(bitmap.hPixels));
    texture->Update(0, 0, (unsigned int)bitmap.biWidth, (unsigned int)bitmap.biHeight,
                    CS_GETDPTR(bitmap.hPixels));
    if (bitmap.hPalette != NULL)
        CS_knlFree(bitmap.hPalette);
    if (bitmap.hPixels != NULL)
        CS_knlFree(bitmap.hPixels);
    return texture;
}

/* 0x0026c314 size 340 */
SGL_Texture *SGL_Texture::FromResource(SGL_Device *device, SGL_Resource *resource)
{
    DECODE_BITMAP bitmap;
    GLenum format;
    GLenum type;
    SGL_Texture *texture;

    if (resource == NULL || resource->m_pData == NULL || resource->m_nSize == 0)
        return NULL;
    DecodePNG(&bitmap, resource->m_pData, resource->m_nSize);
    if (SGL_GetTextureFormat(bitmap.biBitCount, &format, &type)) {
        texture = new SGL_Texture(device);
        texture->Create(format, type, (unsigned int)bitmap.biWidth, (unsigned int)bitmap.biHeight,
                        0, NULL);
        texture->Update(0, 0, (unsigned int)bitmap.biWidth, (unsigned int)bitmap.biHeight,
                        CS_GETDPTR(bitmap.hPixels));
    } else {
        texture = NULL;
    }
    if (bitmap.hPalette != NULL)
        CS_knlFree(bitmap.hPalette);
    if (bitmap.hPixels != NULL)
        CS_knlFree(bitmap.hPixels);
    return texture;
}

/* 0x0026c48c size 204 */
void SGL_Texture::Release()
{
    if (m_nRefCount == 1)
        Destroy();
    if (m_nRefCount == 0 || --m_nRefCount == 0)
        delete this;
}

/* ======================================================================== */
/* SGL_Texture_Text                                                         */
/* ======================================================================== */

/* 0x0026c558 size 64 */
SGL_Texture_Text::SGL_Texture_Text(SGL_Device *device, SGL_Font *font)
    : SGL_Texture(device), m_pFont(font), m_Text()
{
}

/* 0x0026db34 size 104 */
SGL_Texture_Text::~SGL_Texture_Text()
{
}

/* 0x0026c598 size 80 */
void SGL_Texture_Text::SetText(const char *text, SGL_FontEncoding encoding)
{
    m_Text.assign(text);
    m_pFont->RenderToTexture(this, text, -1, encoding);
}

/* 0x0026c5e8 size 112 */
void SGL_Texture_Text::SetTextInRect(const char *text, int width, int height,
                                     SGL_FontEncoding encoding, int fixedWidth,
                                     SGL_LineBreakMode mode)
{
    (void)height;
    m_Text.assign(text);
    m_pFont->RenderToTextureInRect(this, text, -1, width, encoding, fixedWidth, mode);
}

/* 0x0026c658 size 24 */
const char *SGL_Texture_Text::GetTextBuffer()
{
    return m_Text.c_str();
}

/* 0x0026c670 size 4 */
void SGL_Texture_Text::AppendText(const char *text, int x, int y, SGL_FontEncoding encoding)
{
    (void)text;
    (void)x;
    (void)y;
    (void)encoding;
}

/* 0x0026c674 size 4 */
void SGL_Texture_Text::AppendTextInRect(const char *text, int x, int y, int w, int h,
                                        int fixedWidth, SGL_FontEncoding encoding)
{
    (void)text;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)fixedWidth;
    (void)encoding;
}

/* 0x0026c678 size 8 */
SGL_Font *SGL_Texture_Text::GetFont()
{
    return m_pFont;
}

/* ======================================================================== */
/* SGL_Texture_AsciiTable                                                   */
/* ======================================================================== */

/* 0x0026c680 size 1184
 * Renders glyphs 0..127 into one 512x512 alpha texture: 8 rows of 16, one
 * pixel apart horizontally, rows spaced by the tallest glyph + 2. */
SGL_Texture_AsciiTable::SGL_Texture_AsciiTable(SGL_Device *device, SGL_Font *font)
    : SGL_Texture_Text(device, font)
{
    int *systemFont = static_cast<SGL_Font_Android *>(font)->m_pSystemFont;
    char glyph[4];

    for (int c = 0; c < 128; c++) {
        glyph[0] = (char)c;
        glyph[1] = 0;
        SGL_GetTextSize(systemFont, glyph, 0, &m_aWidth[c], &m_aHeight[c]);
    }
    int maxHeight = m_aHeight[0];
    for (int c = 1; c < 128; c++) {
        if (m_aHeight[c] > maxHeight)
            maxHeight = m_aHeight[c];
    }

    Create(GL_ALPHA, GL_UNSIGNED_BYTE, 0x200, 0x200, 0, NULL);
    SGL_ImageBuffer image(device);
    image.Create(SGL::s_pPixelFormat_Alpha, 0x200, 0x200, 0x200);
    memset(image.m_pBuffer, 0, 0x40000);

    int y = 1;
    for (int row = 0; row < 8; row++) {
        int x = 1;
        for (int col = 0; col < 16; col++) {
            int c = row * 16 + col;
            glyph[0] = (char)c;
            glyph[1] = 0;
            SGL_RenderFontToAlphaImageInRectEx((unsigned char *)image.m_pBuffer, m_aWidth[c],
                                               m_aHeight[c], x, y, glyph, -1, m_aWidth[c], 0,
                                               systemFont, 0, 1);
            GLfixed *tc = m_aTexCoord[c];
            tc[0] = x << 7;
            tc[1] = y << 7;
            tc[2] = x << 7;
            tc[3] = (m_aHeight[c] + y) * 0x80;
            tc[4] = (m_aWidth[c] + x) * 0x80;
            tc[5] = (m_aHeight[c] + y) * 0x80;
            tc[6] = (m_aWidth[c] + x) * 0x80;
            tc[7] = y << 7;
            x += m_aWidth[c] + 1;
        }
        y += (maxHeight < 0 ? 0 : maxHeight) + 2;
    }
    UpdateFromImageBuffer(&image);
}

/* 0x0026dba0 size 108 */
SGL_Texture_AsciiTable::~SGL_Texture_AsciiTable()
{
}

/* ======================================================================== */
/* SGL_Resource                                                             */
/* ======================================================================== */

/* 0x0026cbc0 size 20 */
SGL_Resource::SGL_Resource()
    : m_pData(NULL), m_nSize(0)
{
}

/* 0x0026cbd4 size 48 */
SGL_Resource::~SGL_Resource()
{
    if (m_pData != NULL)
        CS_knlFree(m_pData);
}

/* 0x0026cc2c size 172 */
SGL_Resource *SGL_Resource::FromBundle(char *name)
{
    uintptr_t size = 0;
    intptr_t id = CS_knlGetResourceID(name, &size);
    void *data;

    if (size == 0 || (data = CS_knlAlloc(size)) == NULL)
        return NULL;
    SGL_Resource *resource = new SGL_Resource;
    resource->m_pData = CS_GETDPTR(data);
    resource->m_nSize = (int)size;
    CS_knlGetResource(id, (unsigned char *)data, (intptr_t)size);
    return resource;
}

/* 0x0026ccfc size 8 */
SGL_Resource *SGL_Resource::FromFileSystem(char *path)
{
    (void)path;
    return NULL;
}
