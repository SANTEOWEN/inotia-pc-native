/* sgl.h - SGL, Com2uS' small C++ 2D engine on top of OpenGL ES 1.1.
 *
 * Class layouts are recovered from the arm64 binary: object sizes from the
 * operator new calls, member offsets from the accessors, virtual slots from
 * the vtables (_ZTV*), inheritance from the typeinfo records (_ZTI*), and
 * method signatures from the mangled export names. Offsets are noted on each
 * member so the layout can be re-checked against the disassembly.
 *
 * The C API at the bottom (SGL_* functions, SGL.cpp) is what the game calls.
 * Functions that were exported with C++ mangling keep C++ linkage.
 *
 * Port note: the Android device class SGL_Device_Android_GL11 keeps its name;
 * its GL calls go through <GLES/gl.h> to the GLES1 shim and its platform glue
 * (SGL_*_Android_GL11) calls the j* helpers of the CS layer.
 * SGL_Device_iOS_GL11 is dead code on this platform and is not ported.
 */
#ifndef INOTIA_SGL_H
#define INOTIA_SGL_H

#include <GLES/gl.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <string>

class SGL_Device;
class SGL_Surface;
class SGL_Drawable;
class SGL_ImageBuffer;
class SGL_Image;
class SGL_Texture;
class SGL_Texture_Text;
class SGL_Texture_AsciiTable;
class SGL_Font;
class SGL_Resource;
struct SGL_Context;

/* Mangled-name enums. Values are the ones passed by the callers. */
enum SGL_Devices {
    SGL_DEVICE_ANDROID_GL11 = 1   /* the only value SGL::CreateDevice accepts here */
};
enum SGL_FontEncoding {
    SGL_FONT_ENCODING_UTF8 = 0    /* every caller passes 0 */
};
enum SGL_LineBreakMode {
    SGL_LINEBREAK_CHAR = 0,       /* Korean, Simplified/Traditional Chinese (g_pSGLLang 0, 5, 6) */
    SGL_LINEBREAK_WORD = 1        /* all other languages */
};

/* ------------------------------------------------------------------------ */
/* SGL_PixelFormat (0x28 bytes). Field order matches SDL_PixelFormat, with a */
/* vtable pointer in place of SDL's palette pointer.                        */
/* ------------------------------------------------------------------------ */
class SGL_PixelFormat {
public:
    virtual unsigned int GetPixelFromRGBA(unsigned char r, unsigned char g, unsigned char b,
                                          unsigned char a);
    virtual void GetRGBAFromPixel(unsigned int pixel, unsigned char *r, unsigned char *g,
                                  unsigned char *b, unsigned char *a);

    signed char   BitsPerPixel;   /* +0x08 */
    signed char   BytesPerPixel;  /* +0x09 */
    unsigned char Rloss;          /* +0x0a */
    unsigned char Gloss;          /* +0x0b */
    unsigned char Bloss;          /* +0x0c */
    unsigned char Aloss;          /* +0x0d */
    unsigned char Rshift;         /* +0x0e */
    unsigned char Gshift;         /* +0x0f */
    unsigned char Bshift;         /* +0x10 */
    unsigned char Ashift;         /* +0x11 */
    unsigned int  Rmask;          /* +0x14 */
    unsigned int  Gmask;          /* +0x18 */
    unsigned int  Bmask;          /* +0x1c */
    unsigned int  Amask;          /* +0x20 */
};

/* ------------------------------------------------------------------------ */
/* SGL (1 byte, no data): factory and pixel-format registry.                 */
/* ------------------------------------------------------------------------ */
class SGL {
public:
    SGL();
    SGL_Device *CreateDevice(SGL_Devices type, void *nativeWindow, unsigned int flags);
    static SGL_PixelFormat *GetPixelFormat_R5G6B5();
    static SGL_PixelFormat *GetPixelFormat_R8G8B8A8();
    static SGL_PixelFormat *GetPixelFormat_Alpha();

    static SGL_PixelFormat *s_pPixelFormat_R5G6B5;
    static SGL_PixelFormat *s_pPixelFormat_R8G8B8A8;
    static SGL_PixelFormat *s_pPixelFormat_Alpha;
};

namespace SGL_Util {
    unsigned int GetGLSize(unsigned int size);
}

/* ------------------------------------------------------------------------ */
/* SGL_Device (abstract). SGL_Device_GL11 is 0x28 bytes.                     */
/* ------------------------------------------------------------------------ */
class SGL_Device {
public:
    virtual bool         Initialize(void *nativeWindow, unsigned int flags) = 0;  /* +0x00 */
    virtual SGL_Surface *GetScreenSurface() = 0;                                   /* +0x08 */
    virtual void         Release();                                                /* +0x10 */
    virtual SGL_Font    *CreateFont(std::string faceName, int size);              /* +0x18 */
    virtual SGL_Texture_AsciiTable *CreateAsciiTable(SGL_Font *font);              /* +0x20 */

    SGL_Image       *CreateImage(SGL_PixelFormat *format, int width, int height);
    SGL_ImageBuffer *CreateImageBuffer(SGL_PixelFormat *format, int width, int height);
    SGL_Texture     *CreateTexture();

    int m_nWidth;        /* +0x08: physical screen size */
    int m_nHeight;       /* +0x0c */
    int m_nUnknown10;    /* +0x10: never read */
    int m_nScaleFactor;  /* +0x14: font/texture scale, forced to 1 by SGL_grpInitialize */
};

/* The malloc'ed platform record of SGL_InitializeDevice_Android_GL11 (0x20
 * bytes). Name invented; only these fields are read. */
struct SGL_AndroidGL11 {
    unsigned char nType;          /* +0x00: always 1 */
    int           nWidth;         /* +0x04 */
    int           nHeight;        /* +0x08 */
    int           aUnknown0c[3];
    int           nScaleFactor;   /* +0x18 */
    int           nUnknown1c;
};

class SGL_Device_Android_GL11 : public SGL_Device {
public:
    bool         Initialize(void *nativeWindow, unsigned int flags) override;
    SGL_Surface *GetScreenSurface() override;
    void         Release() override;
    SGL_Font    *CreateFont(std::string faceName, int size) override;
    SGL_Texture_AsciiTable *CreateAsciiTable(SGL_Font *font) override;
    virtual int  Flush();                                                          /* +0x28 */
    int          GetScaleFactor();

    SGL_AndroidGL11 *m_pPlatform;  /* +0x18 */
    SGL_Surface     *m_pScreen;    /* +0x20: SGL_GLBuffer */
};

/* ------------------------------------------------------------------------ */
/* SGL_Context (0x54 bytes, no vtable): blend mode, a 16.16 model matrix and */
/* a colour. The _GLfixed/_FB/_SNA "subclasses" add no data and only differ  */
/* in how they build the matrix.                                             */
/* ------------------------------------------------------------------------ */
struct SGL_Context {
    enum SGL_Blend { SGL_BLEND_NONE = 0, SGL_BLEND_ALPHA = 1 };

    SGL_Context();
    void AppendContext(SGL_Context *other);
    void SetBlend(SGL_Blend blend);
    void SetAlpha(int alpha);
    void SetColor(int r, int g, int b);

    int     m_eBlend;      /* +0x00 */
    GLfixed m_aMatrix[16]; /* +0x04 */
    GLfixed m_fxRed;       /* +0x44 */
    GLfixed m_fxGreen;     /* +0x48 */
    GLfixed m_fxBlue;      /* +0x4c */
    GLfixed m_fxAlpha;     /* +0x50 */
};

struct SGL_Context_GLfixed : SGL_Context {
    void Translate(int x, int y);   /* 16.16 */
    void Rotate(int degrees);       /* 16.16 */
    void Scale(int sx, int sy);     /* 16.16 */
};

struct SGL_Context_FB : SGL_Context {
    void Translate(int x, int y);   /* pixels */
    void Rotate(int degrees);       /* whole degrees */
    void Scale(int sx, int sy);     /* percent */
};

struct SGL_Context_SNA : SGL_Context {
    void SNALayer(int rotate, int scaleX, int scaleY, int unused3, int unused4, int x, int y);
};

/* ------------------------------------------------------------------------ */
/* Surfaces: SGL_Surface <- SGL_ImageBuffer, SGL_GLBuffer                    */
/* ------------------------------------------------------------------------ */
class SGL_Surface {
public:
    explicit SGL_Surface(SGL_Device *device);
    virtual ~SGL_Surface();                                                       /* +0x00/+0x08 */
    virtual void Release();                                                       /* +0x10 */
    virtual int  Clear() = 0;                                                     /* +0x18 */
    virtual int  Draw(SGL_Drawable *drawable, int x, int y, SGL_Context *ctx) = 0; /* +0x20 */

    int         m_nRefCount;  /* +0x08 */
    int         m_nWidth;     /* +0x0c */
    int         m_nHeight;    /* +0x10 */
    SGL_Device *m_pDevice;    /* +0x18 */
};

class SGL_ImageBuffer : public SGL_Surface {  /* 0x58 bytes */
public:
    explicit SGL_ImageBuffer(SGL_Device *device);
    ~SGL_ImageBuffer() override;
    void Release() override;
    int  Clear() override;
    int  Draw(SGL_Drawable *drawable, int x, int y, SGL_Context *ctx) override;
    virtual void Destroy();                    /* +0x28 */
    virtual void *GetBuffer();                 /* +0x30 */
    virtual int  GetWidth();                   /* +0x38 */
    virtual int  GetHeight();                  /* +0x40 */
    virtual int  GetBPL();                     /* +0x48 */
    virtual SGL_PixelFormat *GetPixelFormat(); /* +0x50 */

    bool Create(SGL_PixelFormat *format, int width, int height, int bytesPerLine);

    SGL_PixelFormat m_Format;        /* +0x20: copied from the format passed in */
    void           *m_pBuffer;       /* +0x48 */
    int             m_nBytesPerPixel;/* +0x50 */
    int             m_nBytesPerLine; /* +0x54 */
};

class SGL_GLBuffer : public SGL_Surface {     /* 0x28 bytes: the screen */
public:
    explicit SGL_GLBuffer(SGL_Device *device);
    ~SGL_GLBuffer() override;
    void Release() override;
    int  Clear() override;
    int  Draw(SGL_Drawable *drawable, int x, int y, SGL_Context *ctx) override;
    int  Draw(SGL_Drawable *drawable, int x, int y, int sx, int sy, int sw, int sh, SGL_Context *ctx);
};

/* ------------------------------------------------------------------------ */
/* Drawables: SGL_Drawable <- SGL_Image, SGL_Texture <- SGL_Texture_Text     */
/*            <- SGL_Texture_AsciiTable                                      */
/* ------------------------------------------------------------------------ */
class SGL_Drawable {
public:
    explicit SGL_Drawable(SGL_Device *device);
    virtual ~SGL_Drawable();   /* +0x00/+0x08 */
    virtual void Release();    /* +0x10 */

    int         m_nRefCount;  /* +0x08 */
    int         m_nWidth;     /* +0x0c */
    int         m_nHeight;    /* +0x10 */
    SGL_Device *m_pDevice;    /* +0x18 */
};

class SGL_Image : public SGL_Drawable {       /* 0x30 bytes */
public:
    explicit SGL_Image(SGL_Device *device);
    ~SGL_Image() override;
    void Release() override;

    bool Create(SGL_PixelFormat *format, int width, int height);
    bool CreateFromImageBuffer(SGL_ImageBuffer *buffer);
    bool EnableTextureMapping();
    bool DisableTextureMapping();
    bool UpdateTextureMapping();
    bool UpdateTextureMapping(unsigned int x, unsigned int y, unsigned int w, unsigned int h);
    static SGL_Image *FromResource(SGL_Resource *resource);
    static SGL_Image *FromImageBuffer(SGL_ImageBuffer *buffer);

    SGL_ImageBuffer *m_pImageBuffer;  /* +0x20 */
    SGL_Texture     *m_pTexture;      /* +0x28 */
};

class SGL_Texture : public SGL_Drawable {     /* 0x70 bytes */
public:
    /* m_nState */
    enum { SGL_TEXTURE_READY = 0, SGL_TEXTURE_EMPTY = 4 };

    explicit SGL_Texture(SGL_Device *device);
    ~SGL_Texture() override;
    void Release() override;

    bool Create(GLenum format, GLenum type, unsigned int width, unsigned int height,
                unsigned char external, void *pixels);
    bool Destroy();
    bool Update(unsigned int x, unsigned int y, unsigned int w, unsigned int h, void *pixels);
    bool UpdateFromImageBuffer(SGL_ImageBuffer *buffer);
    bool UpdateFromImageBuffer(SGL_ImageBuffer *buffer, unsigned int x, unsigned int y,
                               unsigned int w, unsigned int h);
    static SGL_Texture *FromImageBuffer(SGL_ImageBuffer *buffer);
    static SGL_Texture *FromResource(SGL_Device *device, SGL_Resource *resource);
    static SGL_Texture *FromTexture(SGL_Texture *texture, SGL_Resource *resource);

    GLfixed m_fxMaxU;          /* +0x20: width / GL width, 16.16 */
    int     m_aUnknown24[3];   /* +0x24: zeroed, never read */
    GLfixed m_fxMaxV;          /* +0x30: height / GL height, 16.16 */
    int     m_aUnknown34[3];   /* +0x34: zeroed, never read */
    int     m_nGLWidth;        /* +0x40: power-of-two texture size */
    int     m_nGLHeight;       /* +0x44 */
    int     m_aUnknown48[2];   /* +0x48: zeroed by Create, never read */
    GLuint  m_aName[4];        /* +0x50: only [0] is generated; Destroy frees all four */
    GLenum  m_eFormat;         /* +0x60 */
    GLenum  m_eType;           /* +0x64 */
    unsigned char m_bUnknown68;/* +0x68: zeroed, never read */
    int     m_nState;          /* +0x6c */
};

class SGL_Texture_Text : public SGL_Texture { /* 0x90 bytes */
public:
    SGL_Texture_Text(SGL_Device *device, SGL_Font *font);
    ~SGL_Texture_Text() override;

    void SetText(const char *text, SGL_FontEncoding encoding);
    void SetTextInRect(const char *text, int width, int height, SGL_FontEncoding encoding,
                       int fixedWidth, SGL_LineBreakMode mode);
    void AppendText(const char *text, int x, int y, SGL_FontEncoding encoding);
    void AppendTextInRect(const char *text, int x, int y, int w, int h, int fixedWidth,
                          SGL_FontEncoding encoding);
    const char *GetTextBuffer();
    SGL_Font   *GetFont();

    SGL_Font   *m_pFont;   /* +0x70 */
    std::string m_Text;    /* +0x78 */
};

class SGL_Texture_AsciiTable : public SGL_Texture_Text { /* 0x1490 bytes */
public:
    SGL_Texture_AsciiTable(SGL_Device *device, SGL_Font *font);
    ~SGL_Texture_AsciiTable() override;

    GLfixed m_aTexCoord[128][8];  /* +0x90: per glyph, a triangle-fan quad */
    int     m_aWidth[128];        /* +0x1090 */
    int     m_aHeight[128];       /* +0x1290 */
};

/* ------------------------------------------------------------------------ */
/* Fonts                                                                     */
/* ------------------------------------------------------------------------ */
class SGL_Font {                              /* 0x28 bytes */
public:
    SGL_Font();
    virtual ~SGL_Font();                                                          /* +0x00/+0x08 */
    virtual void Retain();                                                        /* +0x10 */
    virtual void Release();                                                       /* +0x18 */
    virtual int  RenderToTexture(SGL_Texture *texture, const void *text, int len,
                                 SGL_FontEncoding encoding) = 0;                  /* +0x20 */
    virtual int  RenderToTextureInRect(SGL_Texture *texture, const void *text, int len, int width,
                                       SGL_FontEncoding encoding, int fixedWidth,
                                       SGL_LineBreakMode mode) = 0;               /* +0x28 */
    virtual SGL_Texture_Text *CreateTextTexture(SGL_Device *device) = 0;          /* +0x30 */
    virtual int  GetStringWidth(const void *text, SGL_FontEncoding encoding) = 0; /* +0x38 */
    virtual int  GetStringHeight(const void *text, SGL_FontEncoding encoding) = 0;/* +0x40 */
    virtual int  GetStringWidthInRect(const void *text, int width, SGL_FontEncoding encoding,
                                      SGL_LineBreakMode mode) = 0;                /* +0x48 */
    virtual int  GetStringHeightInRect(const void *text, int width, SGL_FontEncoding encoding,
                                       SGL_LineBreakMode mode) = 0;               /* +0x50 */

    std::string m_FaceName;  /* +0x08 */
    int         m_nSize;     /* +0x20 */
    int         m_nRefCount; /* +0x24 */
};

class SGL_Font_Android : public SGL_Font {    /* 0x30 bytes */
public:
    SGL_Font_Android();
    ~SGL_Font_Android() override;
    void Retain() override;
    void Release() override;
    int  RenderToTexture(SGL_Texture *texture, const void *text, int len,
                         SGL_FontEncoding encoding) override;
    int  RenderToTextureInRect(SGL_Texture *texture, const void *text, int len, int width,
                               SGL_FontEncoding encoding, int fixedWidth,
                               SGL_LineBreakMode mode) override;
    SGL_Texture_Text *CreateTextTexture(SGL_Device *device) override;
    int  GetStringWidth(const void *text, SGL_FontEncoding encoding) override;
    int  GetStringHeight(const void *text, SGL_FontEncoding encoding) override;
    int  GetStringWidthInRect(const void *text, int width, SGL_FontEncoding encoding,
                              SGL_LineBreakMode mode) override;
    int  GetStringHeightInRect(const void *text, int width, SGL_FontEncoding encoding,
                               SGL_LineBreakMode mode) override;

    static SGL_Font_Android *Create(std::string faceName, int size);
    static const char *GetFontFamilyNames();
    static const char *GetFontFacesForFamilyName(const char *family);

    int *m_pSystemFont;  /* +0x28: SGL_CreateSystemFont handle (a malloc'ed point size) */
};

/* ------------------------------------------------------------------------ */
/* SGL_Resource (0x18 bytes): a copy of a CS resource                        */
/* ------------------------------------------------------------------------ */
class SGL_Resource {
public:
    SGL_Resource();
    virtual ~SGL_Resource();
    static SGL_Resource *FromBundle(char *name);
    static SGL_Resource *FromFileSystem(char *path);

    void *m_pData;   /* +0x08: CS_knlAlloc block */
    int   m_nSize;   /* +0x10 */
};

#else /* C callers see the classes as opaque types */
typedef struct SGL_Device SGL_Device;
typedef struct SGL_ImageBuffer SGL_ImageBuffer;
typedef struct SGL_Image SGL_Image;
typedef struct SGL_Texture SGL_Texture;
typedef struct SGL_Texture_Text SGL_Texture_Text;
typedef struct SGL_Font SGL_Font;
#endif /* __cplusplus */

/* ======================================================================== */
/* C API (SGL.cpp)                                                          */
/* ======================================================================== */

/* SGL_DrawTexture* blend modes */
enum {
    SGL_DRAW_NORMAL   = 1,  /* current blend (SRC_ALPHA, ONE_MINUS_SRC_ALPHA); RGB: blending off */
    SGL_DRAW_ALPHA    = 2,  /* additive: SRC_ALPHA, ONE (ALPHA/RGBA) or ONE, ONE (RGB) */
    SGL_DRAW_ADD      = 3,  /* ONE_MINUS_DST_COLOR, ONE */
    SGL_DRAW_MULTIPLY = 4   /* DST_COLOR, ZERO (RGBA only) */
};

/* Screen orientation (SGL_ChangeOrientation). 1 and 4 swap width and height. */
enum {
    SGL_ORIENTATION_0 = 0,
    SGL_ORIENTATION_1 = 1,
    SGL_ORIENTATION_2 = 2,
    SGL_ORIENTATION_4 = 4
};

#ifdef __cplusplus
extern "C" {
#endif

/* Engine globals (exported) */
#ifdef __cplusplus
extern SGL         *g_pSGL;
extern SGL_Context  g_FlushContext;
extern SGL_Context  g_DefaultContext;
extern SGL_Context  g_FontContext;
#endif
extern SGL_Device      *g_pSGLDevice;
extern SGL_ImageBuffer *g_pSGLFrameBuffer;
extern SGL_Image       *g_pSGLFrameBufferImage;
extern void            *g_pSGLScreen;
extern SGL_Font        *g_pSGLFont;
extern SGL_Texture_Text *g_pSGLFontText;
extern int              g_pSGLLang;
extern int              UTF8_STRING_CACHED;

int  SGL_SetWorldUsedSize(int width, int height);
void SGL_GetWorldFullSize(int *pnWidth, int *pnHeight); /* PORT */
int  SGL_GetWorldUsedWidth(void);
int  SGL_GetWorldUsedHeight(void);
int  SGL_GetWorldAllocWidth(void);
int  SGL_GetWorldAllocHeight(void);
void SGL_SetLanguage(int lang);
SGL_Device *SGL_GetDevice(void);
void SGL_InitContext(void *context);

SGL_Texture *SGL_CreateTextureFromMem(unsigned int width, unsigned int height, void *pixels);
void SGL_UpdateTextureRows(SGL_Texture *texture, int y, int height); /* PORT */
SGL_Texture *SGL_CreateTexture(const char *name);
/* PORT: a part of a picture of the game as RGBA; nStride: bytes from row to row. 0: there is none */
int SGL_CopyPicture(const char *name, int x, int y, int w, int h, unsigned char *out, int nStride);
void SGL_DeleteTexture(SGL_Texture *texture);
void SGL_SetZoom(int x, int y, int percent); /* PORT */
void SGL_SetOpacity(int percent); /* PORT */
void SGL_DrawTexture(SGL_Texture *texture, int x, int y, int mode);
void SGL_DrawTexturePart(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                         int mode, int alpha, int scale);
void SGL_DrawTexturePartEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                           int ox, int oy, int mode, int alpha, int scale, int rotate);
void SGL_DrawTexturePartFlip(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                             int ox, int oy, int mode, int alpha, int scaleX, int scaleY,
                             int rotate);
void SGL_DrawTexturePartWithMask(SGL_Texture *texture, int x, int y, int sx, int sy, int sw,
                                 int sh, SGL_Texture *mask, int mx, int my, int ox, int oy,
                                 int mode, int alpha, int scale, int rotate);

int  SGL_GetScreenWidth(void);
int  SGL_GetScreenHeight(void);
int  SGL_GetDeviceWidth(void);
int  SGL_GetDeviceHeight(void);
/* Layout helpers for the 960x640 UI area on a wider or taller screen */
int   GetResolutionWidth(void);
int   GetResolutionHeight(void);
int   CalcResolutionWidth(void);
int   CalcResolutionHeight(void);
float GetScalevalue(void);
int   GetScalePlusW(void);
int   GetScalePlusH(void);
void SGL_SetLetterboxBarWhite(int white);
int  SGL_WorldToUiPosX(int x);
int  SGL_WorldToUiPosY(int y);
int  SGL_UiToWorldPosX(int x);
int  SGL_UiToWorldPosY(int y);
int  SGL_UiToWorldSizeX(int w);
int  SGL_UiToWorldSizeY(int h);

void SGL_FrameBufferToScreen(void);
void SGL_LoadProjectionView_FrameBuffer(void);
void SGL_LoadProjectionView_Screen(void);
void SGL_Flush(void);
intptr_t SGL_GetPointerWidth(void);
intptr_t SGL_GetPointerHeight(void);
intptr_t SGL_GetScreenOrientation(void);
void SGL_ChangeOrientationPosition(int *x, int *y);

/* SGL_grpInitialize installs the SGL_GRP_ and SGL_grp functions below in the
 * __CS_grp dispatch table, so their types are the table's (cs_grp.h): a frame
 * buffer handle is an intptr_t holding an SGL_ImageBuffer*. */
void SGL_grpInitialize(void *a0, void *a1, void *nativeWindow);
void    *SGL_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb);
intptr_t SGL_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb);
intptr_t SGL_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb);
intptr_t SGL_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb);
intptr_t SGL_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb);
intptr_t SGL_GRP_GET_FRAME_BUFFER_ID(intptr_t fb);
intptr_t SGL_grpGetScreenFrameBuffer(intptr_t index);
intptr_t SGL_grpCreateOffScreenFrameBuffer(intptr_t width, intptr_t height);
void     SGL_grpDestroyOffScreenFrameBuffer(intptr_t fb);
void     SGL_grpFlushLcd(intptr_t index, intptr_t fb, int x, int y, int w, int h);
intptr_t SGL_grpGetDisplayInfo(intptr_t index, void *info);
uintptr_t SGL_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b);
void SGL_SetViewport(void);
void SGL_ReapplyScreenSize(int width, int height);
void SGL_SetSafeInsets(int left, int top, int right, int bottom);
int  SGL_GetSafeInsetLogical(int side);
void SGL_LogSafeInsetsApplied(int left, int top, int right, int bottom);
void SGL_PollPendingRelayout(void);
void SGL_grpResume(void);
void SGL_grpCreateStringImageInRectWithCacheReCreate(int width, const char *text, intptr_t len,
                                                     SGL_Texture_Text *texture, int align);
void SGL_Androidresume(void);
void SGL_clearStringCache(void);

void SGL_grpDrawLine(int x1, int y1, int x2, int y2, unsigned int color);
void SGL_grpDrawRect(int x, int y, int w, int h, unsigned int color);
void SGL_grpFillRect(intptr_t x, intptr_t y, intptr_t w, intptr_t h, unsigned int color);
SGL_Texture_Text *SGL_grpCreateStringImageInRectWithCache(intptr_t width, const char *text,
                                                          intptr_t len, SGL_Font *font, int align);
SGL_Texture_Text *SGL_grpCreateStringImageInRect(int width, const char *text, intptr_t len,
                                                 SGL_Font *font, int align);
void SGL_grpAppendStringImage(SGL_Texture_Text *texture, const char *text, int x, int y);
int  SGL_grpGetStringImageWidth(SGL_Texture *texture);
int  SGL_grpGetStringImageHeight(SGL_Texture *texture);
void SGL_grpDestroyStringImageInRect(SGL_Texture_Text *texture);
void SGL_grpHoldStringImage(SGL_Texture_Text *texture);   /* PORT: stays when it leaves the cache */
void SGL_grpUnholdStringImage(SGL_Texture_Text *texture); /* PORT */
void SGL_grpDrawStringImage(void *fb, int x, int y, SGL_Texture *texture, int align);
void SGL_grpDrawStringImageEx(void *fb, intptr_t x, intptr_t y, intptr_t sx, intptr_t sy,
                              intptr_t w, intptr_t h, SGL_Texture *texture, int align);
void SGL_grpDrawString(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len);
void SGL_grpDrawStringWithSystemFont(void *fb, intptr_t x, intptr_t y, const char *text,
                                     intptr_t len, int align);
void SGL_grpDrawStringWithFont(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len,
                               SGL_Font *font, int align);
int  SGL_grpGetStringWidthWithFont(SGL_Font *font, const char *text, intptr_t len);
void SGL_grpDrawStringWithFont2(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len,
                                SGL_Font *font, int align);
int  SGL_grpGetStringHeightWithFont(SGL_Font *font, const char *text, intptr_t len);
void SGL_grpDrawStringInRect(void *fb, int x, int y, int width, const char *text, intptr_t len);
void SGL_grpDrawStringInRectWithSystemFont(void *fb, intptr_t x, intptr_t y, int width,
                                           const char *text, intptr_t len, int align,
                                           int drawAlign);
void SGL_grpDrawStringInRectWithFont(void *fb, intptr_t x, intptr_t y, int width,
                                     const char *text, intptr_t len, SGL_Font *font, int align,
                                     int drawAlign);
void SGL_grpDrawStringInRectWithFontEx(void *fb, intptr_t x, intptr_t y, int width,
                                       const char *text, intptr_t len, SGL_Font *font, int align);
SGL_Font *SGL_grpCreateFont(const char *faceName, int size);
SGL_Texture_Text *SGL_grpCreateFontTexture(SGL_Font *font);
void SGL_grpDestroyFont(SGL_Font *font);
void SGL_grpDestroyFontTexture(SGL_Texture_Text *texture);
void SGL_grpSetClip(int x, int y, int w, int h);
void SGL_grpFontColor(int r, int g, int b);
void SGL_grpFontAlpha(int alpha);
void SGL_GetStringSize(SGL_Texture *texture, unsigned int *packedSize);
int  SGL_grpGetStringWidthInRectWithFont(SGL_Font *font, const char *text, intptr_t len,
                                         int width);

/* Platform glue for the Android GL11 device (SGL_Device_Android_GL11.cpp) */
#ifdef __cplusplus
SGL_AndroidGL11 *SGL_InitializeDevice_Android_GL11(void *nativeWindow, unsigned int flags,
                                                   int reserved);
void SGL_Flush_Android_GL11(SGL_AndroidGL11 *platform);
int  SGL_GetScaleFactor_Android_GL11(SGL_AndroidGL11 *platform);
void SGL_TerminateDevice_Android_GL11(SGL_AndroidGL11 *platform);
#endif
unsigned int SGL_GetGLSize(unsigned int size);
int  *SGL_CreateSystemFont(int size);
const char *SGL_GetFontFamilyNames(void);
const char *SGL_GetFontFaceNamesForFamilyName(const char *family);
int  *SGL_CreateFontWithFaceName(const char *faceName, int size);
const char *SGL_GetFontFaceName(int *font);
void SGL_DestroyFont(int *font);
void SGL_RenderFontToAlphaImage(unsigned char *dst, unsigned int width, unsigned int height,
                                const char *text, int len, int encoding, int *font);
void SGL_RenderFontToAlphaImageInRectEx(unsigned char *dst, int width, int height, int x, int y,
                                        const char *text, int len, int rectWidth, int encoding,
                                        int *font, int align, int wrap);
void SGL_RenderFontToAlphaImageInRect(unsigned char *dst, int width, int height, const char *text,
                                      int len, int textWidth, int textHeight, int encoding,
                                      int *font, int align, int mode);
void SGL_GetTextSize(int *font, const char *text, int encoding, int *outWidth, int *outHeight);
void SGL_GetAsciiTextSize(int *font, const char *text, unsigned int encoding, int *outWidth,
                          int *outHeight);
void SGL_GetTextSizeInRect(int *font, const char *text, int encoding, int width, int *outWidth,
                           int *outHeight, int mode);

#ifdef __cplusplus
} /* extern "C" */

/* Exported with C++ linkage in the original */
void resolutioninit();
void SGL_InitState();
SGL_Context *SGL_CreateContext();
void SGL_SetContextAlpha(void *context, int alpha);
void SGL_SetContextScale(void *context, int scale);
void SGL_DeleteContext(void *context);
void SGL_RedrawCreateTextureFromMem(int width, int height, void *pixels, void *texture);
void SGL_ChangeOrientation(intptr_t orientation);
int  SGL_grpGetStringWidth(intptr_t *font, const char *text, intptr_t len);
int  SGL_grpGetStringHeight(intptr_t *font, const char *text, intptr_t len);
int  SGL_grpGetStringWidthWithSystemFont(const char *text, intptr_t len);
void SGL_GetTextSizeInRect_WithSGLFont(SGL_Font_Android *font, const char *text, int encoding,
                                       int width, int *outWidth, int *outHeight, int mode);
#endif

#endif /* INOTIA_SGL_H */
