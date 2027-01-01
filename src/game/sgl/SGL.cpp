/* SGL.cpp - the C API of the SGL engine (0x133df4..0x139530 in libgame.so).
 *
 * Every 2D draw of the game ends here: textures are drawn as one 4-vertex
 * GL_FIXED quad from the static arrays below (bound by SGL_InitState), text
 * goes through SGL_Texture_Text images that are cached by string, and the
 * whole frame is rendered into an RGB565 frame-buffer image that
 * SGL_FrameBufferToScreen letterboxes to the 960x640 UI aspect.
 *
 * Coordinates: the "world" is the game's logical resolution (CS
 * OriginalDisplay_Info), the "screen" is the 960x640-fitted UI space, the
 * "device" is the physical window size.
 *
 * Names of the file-static data are not exported; they are descriptive names
 * chosen here (the addresses are given for each).
 */
#include "sgl.h"
#include "sgl_extern.h"
#include "image_decode.h"

#include <GLES/gl.h>
#include <algorithm>
#include <chrono>
#include <list>
#include <map>
#include <math.h>
#include <set>
#include <stdlib.h>
#include <string.h>
#include <string>

/* ======================================================================== */
/* Data                                                                     */
/* ======================================================================== */

SGL             *g_pSGL;                 /* 0x2d9510 */
SGL_Device      *g_pSGLDevice;           /* 0x2d9518 */
SGL_ImageBuffer *g_pSGLFrameBuffer;      /* 0x2d9520 */
SGL_Image       *g_pSGLFrameBufferImage; /* 0x2d9528 */
void            *g_pSGLScreen;           /* 0x2d9540 */
SGL_Font        *g_pSGLFont;             /* 0x2d9548 */
SGL_Texture_Text *g_pSGLFontText;        /* 0x2d9550 */
int              g_pSGLLang;             /* 0x2d9558 */
SGL_Context      g_FlushContext;         /* 0x2d9410 */
SGL_Context      g_DefaultContext;       /* 0x2d9464 */
SGL_Context      g_FontContext;          /* 0x2d94b8 */
int              UTF8_STRING_CACHED;     /* LRU size of the string-image cache */

/* Textures created through SGL_CreateTexture*, kept so SGL_grpResume can
 * re-create them after a GL context loss. 128 entries of 0x98 bytes. */
struct SGL_CachedTexture {
    SGL_Texture *pTexture;  /* +0x00 */
    char         szName[128];/* +0x08: resource name or "SGL_CreateTextureFromMem" */
    void        *pPixels;   /* +0x88: RGBA pixels of a FromMem texture */
    void        *pUnused;   /* +0x90 */
};
SGL_CachedTexture s_cachedTexture[128];   /* 0x2d9560 */
static int s_nCachedTextureCount;         /* 0x2de43c */

static int s_nWorldAllocWidth;   /* 0x2d9530: frame-buffer image size */
static int s_nWorldAllocHeight;  /* 0x2d9534 */
static int s_nWorldUsedWidth;    /* 0x2d9538: part of it the game draws to */
static int s_nWorldUsedHeight;   /* 0x2d953c */

/* PORT: texts are drawn in twice the size and shown at half of it, which is sharper
 * on a screen with more than 640 lines; 1 in the original */
#define TEXT_SCALE 2

/* PORT: the world fills the whole screen, whatever its shape; the original kept
 * it at 480x320 with black bars. Two UI units are one world pixel, as before. */
#define WORLD_MAX_WIDTH  864
#define WORLD_MAX_HEIGHT 480

static int s_nDeviceWidth;       /* 0x2de1a8 */
static int s_nDeviceHeight;      /* 0x2de1ac */
static int s_nScreenWidth;       /* 0x2de1b0: device size fitted to 960x640 */
static int s_nScreenHeight;      /* 0x2de1b4 */

/* The quad arrays bound once by SGL_InitState (GL_FIXED). Vertex order is a
 * triangle strip (x0,y0) (x0,y1) (x1,y0) (x1,y1); the string-image draws use
 * a fan (x0,y0) (x0,y1) (x1,y1) (x1,y0). */
static GLfixed s_aTexCoord[32];     /* 0x2de1b8: texture unit 0 */
static GLfixed s_aVertex[32];       /* 0x2de238 */
static GLfixed s_aColor[64];        /* 0x2de2b8: bound, never written */
static GLuint  s_nWhiteTexture;     /* 0x2de3b8: 1x1 white, texture unit 1 */
static GLfixed s_aMaskTexCoord[8];  /* 0x2de3bc: texture unit 1 */

static bool s_bZoom;               /* PORT: SGL_SetZoom */
static GLfixed s_fxOpacity = 0x10000; /* PORT: SGL_SetOpacity */
static intptr_t s_nClipX = -1;      /* 0x2de440: SGL_grpSetClip, < 0 = no clip */
static intptr_t s_nClipY = -1;      /* 0x2de448 */
static intptr_t s_nClipWidth;       /* 0x2de450 */
static intptr_t s_nClipHeight;      /* 0x2de458 */
static unsigned int s_bLetterboxWhite; /* 0x2de460 */
static intptr_t s_nOrientation;     /* 0x2de468: SGL_ORIENTATION_* */
static int s_nLayoutWidth;          /* 0x2de470: last size given to the relayout hook */
static int s_nLayoutHeight;         /* 0x2de474 */
static bool s_bRelayoutPending;     /* 0x2de478: portrait size seen, wait 200 ms */
static int s_nPendingWidth;         /* 0x2de47c */
static int s_nPendingHeight;        /* 0x2de480 */
static int64_t s_nPendingTimeMs;    /* 0x2de488 */
static int s_aSafeInset[4];         /* 0x2de490: left, top, right, bottom (device pixels) */

static int s_aLoggedSafeInset[4] = { -1, -1, -1, -1 };   /* 0x2d5cbc */

/* Linebreak mode per language (0xb28e0): CJK languages break anywhere. */
static const int s_aLineBreakMode[7] = { 0, 1, 1, 1, 1, 0, 0 };

/* ---- string-image caches ---------------------------------------------- */

/* SGL_grpCreateStringImageInRect: an LRU of rendered strings (0x40 bytes). */
struct CachedString {
    std::string    text;      /* +0x00 */
    int            nWidth;    /* +0x18 */
    int            nAlign;    /* +0x1c */
    int            nFontSize; /* +0x20 */
    SGL_Texture_Text *pTexture; /* +0x28 */
    SGL_Font      *pFont;     /* +0x30 */
    int            nLength;   /* +0x38 */
};

/* 0x001396ac size 720 */
struct CachedStringLess {
    bool operator()(CachedString *const &a, CachedString *const &b) const
    {
        if (a->nLength != b->nLength)
            return a->nLength < b->nLength;
        if (a->nFontSize != b->nFontSize)
            return a->nFontSize < b->nFontSize;
        if (std::string(a->pFont->m_FaceName) < std::string(b->pFont->m_FaceName))
            return true;
        if (std::string(b->pFont->m_FaceName) < std::string(a->pFont->m_FaceName))
            return false;
        if (a->text < b->text)
            return true;
        if (b->text < a->text)
            return false;
        if (a->nWidth != b->nWidth)
            return a->nWidth < b->nWidth;
        return a->nAlign < b->nAlign;
    }
};

static std::set<CachedString *, CachedStringLess> s_cachedStrings;  /* 0x2de178 */
static std::list<CachedString *> s_cachedStringOrder;                /* 0x2de190: oldest first */

/* SGL_grpCreateStringImageInRectWithCache: what is needed to render a text
 * texture again after a context loss (0x828 bytes), ordered by texture.
 * Struct name invented. */
struct SGL_StringImageRecord {
    uintptr_t         nWidth;      /* +0x000 */
    char              szText[0x800]; /* +0x008 */
    size_t            nLength;     /* +0x808 */
    SGL_Font         *pFont;       /* +0x810 */
    SGL_Texture_Text *pTexture;    /* +0x818 */
    int               nAlign;      /* +0x820 */
};

struct SGL_StringImageRecordLess {
    typedef void is_transparent;
    bool operator()(const SGL_StringImageRecord *a, const SGL_StringImageRecord *b) const
    {
        return a->pTexture < b->pTexture;
    }
    bool operator()(const SGL_StringImageRecord *a, const SGL_Texture_Text *b) const
    {
        return a->pTexture < b;
    }
    bool operator()(const SGL_Texture_Text *a, const SGL_StringImageRecord *b) const
    {
        return a < b->pTexture;
    }
};

static std::set<SGL_StringImageRecord *, SGL_StringImageRecordLess> s_stringImages; /* 0x2de160 */

/* ======================================================================== */
/* Local helpers                                                            */
/* ======================================================================== */

/* Orientations 1 and 4 are rotated by 90 degrees. */
static bool SGL_IsRotated()
{
    return s_nOrientation == SGL_ORIENTATION_1 || s_nOrientation == SGL_ORIENTATION_4;
}

/* The device size fitted to the 960x640 UI aspect (SGL_grpInitialize and
 * SGL_ReapplyScreenSize). */
static void SGL_FitScreenSize(int width, int height)
{
    float w = (float)width;
    float h = (float)height;
    float scale;

    if (w / h <= 1.5f)
        scale = 960.0f / w;
    else
        scale = 640.0f / h;
    s_nScreenWidth = (int)(scale * w);
    s_nScreenHeight = (int)(scale * h);
}

static int64_t SGL_GetMonotonicMs()
{
    /* clock_gettime(CLOCK_MONOTONIC) in milliseconds */
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

/* Unsigned 16.16 texture coordinate a / b, 0 when b is 0. */
static GLfixed SGL_TexCoord(unsigned int a, unsigned int b)
{
    return b != 0 ? (GLfixed)(a / b) : 0;
}

/* Strip texture coordinates of the source rectangle (u0,v0)-(u1,v1). */
static void SGL_SetStripTexCoords(GLfixed *tc, GLfixed u0, GLfixed v0, GLfixed u1, GLfixed v1)
{
    tc[0] = u0;
    tc[1] = v0;
    tc[2] = u0;
    tc[3] = v1;
    tc[4] = u1;
    tc[5] = v0;
    tc[6] = u1;
    tc[7] = v1;
}

/* Texture coordinates of a source rectangle. When the screen is not drawn
 * 1:1 (screen size != device size) they are inset by half a texel so linear
 * filtering does not bleed in neighbouring sprites. */
static void SGL_SetPartTexCoords(SGL_Texture *texture, int sx, int sy, int sw, int sh)
{
    GLfixed u0, v0, u1, v1;

    if (!s_bZoom && SGL_GetScreenWidth() == SGL_GetDeviceWidth()
        && SGL_GetScreenHeight() == SGL_GetDeviceHeight()) {
        unsigned int glWidth = (unsigned int)texture->m_nGLWidth;
        unsigned int glHeight = (unsigned int)texture->m_nGLHeight;
        u0 = SGL_TexCoord((unsigned int)(sx << 16), glWidth);
        v0 = SGL_TexCoord((unsigned int)(sy << 16), glHeight);
        u1 = SGL_TexCoord((unsigned int)((sx + sw) * 0x10000), glWidth);
        v1 = SGL_TexCoord((unsigned int)((sy + sh) * 0x10000), glHeight);
    } else {
        unsigned int glWidth2 = (unsigned int)(texture->m_nGLWidth << 1);
        unsigned int glHeight2 = (unsigned int)(texture->m_nGLHeight << 1);
        u0 = SGL_TexCoord((unsigned int)(sx << 17) | 0x10000u, glWidth2);
        u1 = SGL_TexCoord((unsigned int)((sx + sw) * 0x20000) - 0x10000u, glWidth2);
        v0 = SGL_TexCoord((unsigned int)(sy << 17) | 0x10000u, glHeight2);
        v1 = SGL_TexCoord((unsigned int)((sy + sh) * 0x20000) - 0x10000u, glHeight2);
    }
    SGL_SetStripTexCoords(s_aTexCoord, u0, v0, u1, v1);
}

/* Strip quad of the source rectangle rotated by `degrees` about (x, y); the
 * corner offsets are (ox, oy) .. (ox + w, oy + h). Scale is not applied. */
static void SGL_SetRotatedQuad(int x, int y, int ox, int oy, int w, int h, int degrees)
{
    double s = sin((double)degrees * 3.141592653589793 / 180.0);
    double c = cos((double)degrees * 3.141592653589793 / 180.0);
    int fxCos = (int)(c * 65536.0);
    int fxSin = (int)(s * 65536.0);
    int baseX = x * 0x10000;
    int baseY = y * 0x10000;

    s_aVertex[0] = baseX + fxCos * ox - fxSin * oy;
    s_aVertex[1] = baseY + fxSin * ox + fxCos * oy;
    s_aVertex[2] = baseX + fxCos * ox - fxSin * (h + oy);
    s_aVertex[3] = baseY + fxSin * ox + fxCos * (h + oy);
    s_aVertex[4] = baseX + fxCos * (w + ox) - fxSin * oy;
    s_aVertex[5] = baseY + fxSin * (w + ox) + fxCos * oy;
    s_aVertex[6] = baseX + fxCos * (w + ox) - fxSin * (h + oy);
    s_aVertex[7] = baseY + fxSin * (w + ox) + fxCos * (h + oy);
}

/* PORT: how much of an alpha value is left with SGL_SetOpacity */
static GLfixed SGL_FadeAlpha(GLfixed alpha)
{
    return (GLfixed)((int64_t)alpha * s_fxOpacity >> 16);
}

/* The tail shared by every SGL_DrawTexture*: colour and blend by texture
 * format and draw mode (SGL_DRAW_*), then the quad as a strip. GL_ALPHA
 * textures are tinted with g_DefaultContext's colour. */
static void SGL_DrawQuad(SGL_Texture *texture, int mode, GLfixed alpha)
{
    GLenum src;
    GLenum dst = GL_ONE;
    /* PORT: these blend functions leave out the alpha value, so the colour itself is made darker */
    const bool bNoAlpha = mode == SGL_DRAW_ADD || (mode == SGL_DRAW_ALPHA && texture->m_eFormat == GL_RGB);
    const GLfixed light = bNoAlpha ? s_fxOpacity : 0x10000;

    alpha = SGL_FadeAlpha(alpha);
    switch (texture->m_eFormat) {
    case GL_ALPHA:
        if (bNoAlpha)
            glColor4x(SGL_FadeAlpha(g_DefaultContext.m_fxRed), SGL_FadeAlpha(g_DefaultContext.m_fxGreen),
                      SGL_FadeAlpha(g_DefaultContext.m_fxBlue), alpha);
        else
            glColor4x(g_DefaultContext.m_fxRed, g_DefaultContext.m_fxGreen, g_DefaultContext.m_fxBlue,
                      alpha);
        if (mode == SGL_DRAW_NORMAL) {
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            return;
        }
        if (mode == SGL_DRAW_ALPHA)
            src = GL_SRC_ALPHA;
        else if (mode == SGL_DRAW_ADD)
            src = GL_ONE_MINUS_DST_COLOR;
        else
            return;
        break;
    case GL_RGB:
        glColor4x(light, light, light, alpha);
        if (mode == SGL_DRAW_NORMAL) {
            if (s_fxOpacity == 0x10000) /* PORT: always */
                glDisable(GL_BLEND);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glEnable(GL_BLEND);
            return;
        }
        if (mode == SGL_DRAW_ALPHA)
            src = GL_ONE;
        else if (mode == SGL_DRAW_ADD)
            src = GL_ONE_MINUS_DST_COLOR;
        else
            return;
        break;
    case GL_RGBA:
        glColor4x(light, light, light, alpha);
        if (mode == SGL_DRAW_NORMAL) {
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            return;
        }
        if (mode == SGL_DRAW_ALPHA) {
            src = GL_SRC_ALPHA;
        } else if (mode == SGL_DRAW_ADD) {
            src = GL_ONE_MINUS_DST_COLOR;
        } else if (mode == SGL_DRAW_MULTIPLY) {
            src = GL_DST_COLOR;
            dst = GL_ZERO;
        } else {
            return;
        }
        break;
    default:
        return;
    }
    glBlendFunc(src, dst);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* Packed 0xAABBGGRR colour of the primitive draws -> glColor4x. */
static void SGL_SetPrimitiveColor(unsigned int color)
{
    glColor4x((GLfixed)((uint64_t)((color & 0xff) << 16) / 0xff),
              (GLfixed)((uint64_t)((color & 0xff00) << 8) / 0xff),
              (GLfixed)((uint64_t)(color & 0xff0000) / 0xff),
              SGL_FadeAlpha((GLfixed)((uint64_t)((color >> 8) & 0xff0000) / 0xff)));
}

/* Clips a sprite draw against the SGL_grpSetClip rectangle (shared by
 * SGL_DrawTexturePartEx and SGL_DrawTexturePartFlip). Returns false when the
 * sprite is outside. QUIRK: when the sprite crosses the left edge `x` becomes
 * the clip x without removing `ox`, and a sprite enclosing the clip keeps its
 * position; the original behaves the same. */
static bool SGL_ClipPart(int *x, int *y, int *sx, int *sy, int *sw, int *sh, int ox, int oy)
{
    if (s_nClipX < 0 || s_nClipY < 0)
        return true;

    int left = ox + *x;
    int clipLeft = (int)s_nClipX;
    int clipRight = (int)s_nClipWidth + clipLeft;
    if (clipRight < left)
        return false;
    int right = left + *sw;
    if (right < clipLeft)
        return false;
    int top = oy + *y;
    int clipTop = (int)s_nClipY;
    int clipBottom = (int)s_nClipHeight + clipTop;
    if (clipBottom < top)
        return false;
    int bottom = top + *sh;
    if (bottom < clipTop)
        return false;

    if (clipBottom < bottom && left < clipLeft && clipRight < right && top < clipTop) {
        *sx += clipLeft;
        *sy += clipTop;
        *sw = (int)s_nClipWidth;
        *sh = (int)s_nClipHeight;
        return true;
    }

    int newX = *x;
    int newWidth;
    int d = clipLeft - left;
    if (d <= 0) {
        newWidth = right <= clipRight ? *sw : clipRight - left;
    } else if (right < clipRight) {
        newX = clipLeft;
        *sx += d;
        newWidth = *sw - d;
    } else if (right == clipRight) {
        newWidth = *sw;
    } else {
        newX = clipLeft;
        *sx += d;
        newWidth = (int)s_nClipWidth - ox;
    }
    *x = newX;
    *sw = newWidth;

    d = clipTop - top;
    if (d > 0) {
        if (bottom < clipBottom) {
            *sy += d;
            *sh -= d;
            *y = clipTop - oy;
        } else if (clipBottom < bottom) {
            *sy += d;
            *sh = (int)s_nClipHeight - oy;
            *y = clipTop;
        }
    } else if (clipBottom < bottom) {
        *sh = clipBottom - top;
    }
    return true;
}

/* ======================================================================== */
/* World size                                                               */
/* ======================================================================== */

/* PORT, name invented: the world size at which it covers the screen with two UI
 * units a pixel */
void SGL_GetWorldFullSize(int *pnWidth, int *pnHeight)
{
    int width = s_nScreenWidth / 2;
    int height = s_nScreenHeight / 2;

    if (width > WORLD_MAX_WIDTH) {
        height = height * WORLD_MAX_WIDTH / width;
        width = WORLD_MAX_WIDTH;
    }
    if (height > WORLD_MAX_HEIGHT) {
        width = width * WORLD_MAX_HEIGHT / height;
        height = WORLD_MAX_HEIGHT;
    }
    *pnWidth = width;
    *pnHeight = height;
}

/* 0x00133df4 size 80
 * PORT: the width may shrink too; the original kept the allocated width. */
int SGL_SetWorldUsedSize(int width, int height)
{
    if (width > 0 && height > 0 && width <= s_nWorldAllocWidth && height <= s_nWorldAllocHeight) {
        s_nWorldUsedWidth = width;
        s_nWorldUsedHeight = height;
        return 1;
    }
    return 0;
}

/* 0x00133e44 size 12 */
int SGL_GetWorldUsedWidth(void)
{
    return s_nWorldUsedWidth;
}

/* 0x00133e50 size 12 */
int SGL_GetWorldUsedHeight(void)
{
    return s_nWorldUsedHeight;
}

/* 0x00133e5c size 12 */
int SGL_GetWorldAllocWidth(void)
{
    return s_nWorldAllocWidth;
}

/* 0x00133e68 size 12 */
int SGL_GetWorldAllocHeight(void)
{
    return s_nWorldAllocHeight;
}

/* ======================================================================== */
/* GL state and contexts                                                    */
/* ======================================================================== */

/* 0x00134090 size 788
 * The fixed GL state of the 2D renderer: texture unit 0 draws the sprite,
 * unit 1 holds a 1x1 white texture (or a mask, SGL_DrawTexturePartWithMask)
 * and modulates. Also sizes the string cache by the Java heap limit. */
void SGL_InitState()
{
    GLuint white = 0xffffffff;

    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_FALSE);
    glStencilMask(0);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glDisable(GL_COLOR_LOGIC_OP);
    glDisable(GL_CLIP_PLANE0);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_DITHER);
    glDisable(GL_LIGHTING);
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT_MODEL_TWO_SIDE);
    glDisable(GL_LINE_SMOOTH);
    glDisable(GL_MULTISAMPLE);
    glDisable(GL_NORMALIZE);
    glDisable(GL_POINT_SMOOTH);
    glDisable(GL_POINT_SPRITE_OES);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_RESCALE_NORMAL);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    glDisable(GL_SAMPLE_COVERAGE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glEnable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel(GL_SMOOTH);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glTexCoordPointer(2, GL_FIXED, 0, s_aTexCoord);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glColorPointer(4, GL_FIXED, 0, s_aColor);

    glActiveTexture(GL_TEXTURE1);
    glClientActiveTexture(GL_TEXTURE1);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glGenTextures(1, &s_nWhiteTexture);
    glBindTexture(GL_TEXTURE_2D, s_nWhiteTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    glBindTexture(GL_TEXTURE_2D, s_nWhiteTexture);
    glEnable(GL_TEXTURE_2D);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glTexCoordPointer(2, GL_FIXED, 0, s_aMaskTexCoord);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glColorPointer(4, GL_FIXED, 0, s_aColor);
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    int64_t maxMemory = (int64_t)jMemory_getMaxMemory();
    int cached = maxMemory < 0x2000000 ? 0x34 : 0x40;
    UTF8_STRING_CACHED = 0x48;
    if (maxMemory < 0x4000000)
        UTF8_STRING_CACHED = cached;
}

/* 0x001343a4 size 16 */
void SGL_SetLanguage(int lang)
{
    g_pSGLLang = lang;
}

/* 0x001343b4 size 16 */
SGL_Device *SGL_GetDevice(void)
{
    return g_pSGLDevice;
}

/* 0x001343c4 size 88
 * A context for the 90-degree rotated (portrait device) layout. */
SGL_Context *SGL_CreateContext()
{
    SGL_Context *context = new SGL_Context;
    static_cast<SGL_Context_GLfixed *>(context)->Rotate(90 << 16);
    static_cast<SGL_Context_GLfixed *>(context)->Translate(g_pSGLDevice->m_nWidth << 16, 0);
    return context;
}

/* 0x00134430 size 20
 * alpha is a transparency in percent (0 = opaque). */
void SGL_SetContextAlpha(void *context, int alpha)
{
    ((SGL_Context *)context)->SetAlpha((100 - alpha) * 0x28f);
}

/* 0x00134444 size 140 (SGL_InitContext inlined) */
void SGL_SetContextScale(void *context, int scale)
{
    SGL_Context_GLfixed *ctx = static_cast<SGL_Context_GLfixed *>((SGL_Context *)context);
    int fxScale = (scale << 16) / 100;

    SGL_InitContext(context);
    ctx->Scale(fxScale, fxScale);
    ctx->Rotate(90 << 16);
    ctx->Translate(g_pSGLDevice->m_nWidth << 16, 0);
}

/* 0x001344d0 size 40
 * Resets the context's matrix to identity (blend and colour are kept). */
void SGL_InitContext(void *context)
{
    GLfixed *m = ((SGL_Context *)context)->m_aMatrix;

    for (int i = 0; i < 16; i++)
        m[i] = (i % 5 == 0) ? 0x10000 : 0;
}

/* 0x001344f8 size 12 */
void SGL_DeleteContext(void *context)
{
    if (context == NULL)
        return;
    delete (SGL_Context *)context;
}

/* ======================================================================== */
/* Textures                                                                 */
/* ======================================================================== */

/* 0x00134504 size 104 */
void SGL_RedrawCreateTextureFromMem(int width, int height, void *pixels, void *texture)
{
    SGL_Texture *tex = (SGL_Texture *)texture;

    tex->Create(GL_RGBA, GL_UNSIGNED_BYTE, (unsigned int)width, (unsigned int)height, 0, NULL);
    tex->Update(0, 0, (unsigned int)width, (unsigned int)height, pixels);
}

/* 0x0013456c size 200
 * `pixels` (RGBA8888) is kept by reference for SGL_grpResume. */
SGL_Texture *SGL_CreateTextureFromMem(unsigned int width, unsigned int height, void *pixels)
{
    SGL_Texture *texture = new SGL_Texture(g_pSGLDevice);
    texture->Create(GL_RGBA, GL_UNSIGNED_BYTE, width, height, 0, NULL);
    texture->Update(0, 0, width, height, pixels);

    SGL_CachedTexture *entry = &s_cachedTexture[s_nCachedTextureCount];
    strcpy(entry->szName, "SGL_CreateTextureFromMem");
    entry->pTexture = texture;
    entry->pPixels = pixels;
    s_nCachedTextureCount++;
    return texture;
}

/* PORT: shows what has changed in the pixels of a texture from SGL_CreateTextureFromMem; rows y to y + height - 1 */
void SGL_UpdateTextureRows(SGL_Texture *texture, int y, int height)
{
    for (int i = 0; i < s_nCachedTextureCount; i++) {
        if (s_cachedTexture[i].pTexture == texture && s_cachedTexture[i].pPixels != NULL) {
            texture->Update(0, (unsigned int)y, (unsigned int)texture->m_nWidth, (unsigned int)height,
                            (unsigned char *)s_cachedTexture[i].pPixels + (size_t)y * (size_t)texture->m_nWidth * 4);
        }
    }
}

/* 0x00134648 size 156 */
SGL_Texture *SGL_CreateTexture(const char *name)
{
    SGL_Resource *resource = SGL_Resource::FromBundle((char *)name);
    SGL_Texture *texture = SGL_Texture::FromResource(g_pSGLDevice, resource);

    SGL_CachedTexture *entry = &s_cachedTexture[s_nCachedTextureCount];
    entry->pTexture = texture;
    entry->pPixels = NULL;
    strncpy(entry->szName, name, sizeof(entry->szName) - 1);  /* __strcpy_chk(.., 0x80) */
    entry->szName[sizeof(entry->szName) - 1] = '\0';
    s_nCachedTextureCount++;
    if (resource != NULL)
        delete resource;
    return texture;
}

int SGL_CopyPicture(const char *name, int x, int y, int w, int h, unsigned char *out, int nStride)
{
    SGL_Resource *resource = SGL_Resource::FromBundle((char *)name);
    DECODE_BITMAP bitmap = {};
    int bDone = 0;

    if (resource != NULL && resource->m_pData != NULL)
        DecodePNG(&bitmap, resource->m_pData, resource->m_nSize);
    if (bitmap.hPixels != NULL && bitmap.biBitCount == 32 && x + w <= bitmap.biWidth && y + h <= bitmap.biHeight) {
        const unsigned char *pixels = (const unsigned char *)CS_GETDPTR(bitmap.hPixels);

        for (int i = 0; i < h; i++)
            memcpy(out + i * nStride, pixels + ((y + i) * bitmap.biWidth + x) * 4, (size_t)w * 4);
        bDone = 1;
    }
    if (bitmap.hPalette != NULL)
        CS_knlFree(bitmap.hPalette);
    if (bitmap.hPixels != NULL)
        CS_knlFree(bitmap.hPixels);
    delete resource;
    return bDone;
}

/* 0x001346e4 size 204
 * Releases the texture and moves the last cache entry into its slot. */
void SGL_DeleteTexture(SGL_Texture *texture)
{
    for (int i = 0; i < s_nCachedTextureCount; i++) {
        SGL_CachedTexture *entry = &s_cachedTexture[i];
        if (entry->pTexture != texture)
            continue;
        texture->Release();
        SGL_CachedTexture *last = &s_cachedTexture[s_nCachedTextureCount - 1];
        entry->pTexture = last->pTexture;
        entry->pPixels = last->pPixels;
        strcpy(entry->szName, last->szName);
        s_nCachedTextureCount--;
        memset(last->szName, 0, sizeof(last->szName));
        last->pTexture = NULL;
        last->pPixels = NULL;
        return;
    }
}

/* 0x001347b0 size 476
 * The whole texture at (x, y), unscaled. Uses the arrays bound by
 * SGL_InitState as they are (no glVertexPointer). */
void SGL_DrawTexture(SGL_Texture *texture, int x, int y, int mode)
{
    s_aVertex[0] = x << 16;
    s_aVertex[1] = y << 16;
    s_aVertex[2] = s_aVertex[0];
    s_aVertex[3] = (texture->m_nHeight + y) * 0x10000;
    s_aVertex[4] = (texture->m_nWidth + x) * 0x10000;
    s_aVertex[5] = s_aVertex[1];
    s_aVertex[6] = s_aVertex[4];
    s_aVertex[7] = s_aVertex[3];
    SGL_SetStripTexCoords(s_aTexCoord, 0, 0, texture->m_fxMaxU, texture->m_fxMaxV);
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    SGL_DrawQuad(texture, mode, 0x10000);
}

/* 0x0013498c size 1512
 * Draws the source rectangle (sx, sy, sw, sh) with its top-left corner at
 * (x + ox, y + oy), scaled by `scale` percent, or rotated by `rotate` degrees
 * about (x, y) (then unscaled). alpha is a transparency in percent. */
void SGL_DrawTexturePartEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                           int ox, int oy, int mode, int alpha, int scale, int rotate)
{
    if (!SGL_ClipPart(&x, &y, &sx, &sy, &sw, &sh, ox, oy))
        return;

    int fxAlpha = (100 - alpha) * 0x10000;
    if (rotate == 0) {
        s_aVertex[0] = x * 0x10000 + ((ox * 0x10000 - 0x8000) / 100) * scale + 0x8000;
        s_aVertex[4] = s_aVertex[0] + ((sw << 16) / 100) * scale;
        s_aVertex[1] = ((oy * 0x10000 - 0x8000) / 100) * scale + y * 0x10000 + 0x8000;
        s_aVertex[3] = s_aVertex[1] + ((sh << 16) / 100) * scale;
        s_aVertex[7] = s_aVertex[3];
        s_aVertex[6] = s_aVertex[4];
        s_aVertex[2] = s_aVertex[0];
        s_aVertex[5] = s_aVertex[1];
    } else {
        SGL_SetRotatedQuad(x, y, ox, oy, sw, sh, rotate);
    }
    SGL_SetPartTexCoords(texture, sx, sy, sw, sh);
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glTexCoordPointer(2, GL_FIXED, 0, s_aTexCoord);
    SGL_DrawQuad(texture, mode, fxAlpha / 100);
}

/* 0x00133ee0 size 104: the inlined fit above as a stand-alone function; no
 * caller. (C++ linkage in the original.) */
void resolutioninit()
{
    SGL_FitScreenSize(s_nDeviceWidth, s_nDeviceHeight);
}

/* 0x00133f48 size 12: the screen without looking at its orientation */
int GetResolutionWidth(void)
{
    return s_nScreenWidth;
}

/* 0x00133f54 size 12 */
int GetResolutionHeight(void)
{
    return s_nScreenHeight;
}

/* 0x00133f60 size 28: the left margin of the centred 960x640 area */
int CalcResolutionWidth(void)
{
    return (s_nScreenWidth - 960) / 2;
}

/* 0x00133f7c size 28: its top margin */
int CalcResolutionHeight(void)
{
    return (s_nScreenHeight - 640) / 2;
}

/* 0x00133f98 size 28: background scale, 1.0 for a 640 high screen */
float GetScalevalue(void)
{
    return (float)s_nScreenHeight / 640.0f;
}

/* 0x00133fb4 size 88: x correction of the scaled title background halves */
int GetScalePlusW(void)
{
    int width = (int)((float)s_nScreenHeight / 640.0f * 600.0f);

    if (width == 600)
        return 0;
    return s_nScreenWidth == 960 ? width - 603 : width - 602;
}

/* 0x0013400c size 132: its y correction */
int GetScalePlusH(void)
{
    float scale = (float)s_nScreenHeight / 640.0f;

    if (s_nScreenWidth != 960)
        return (int)((scale * 640.0f - 640.0f) * 0.5f);
    if (scale != 1.0f)
        return (int)((scale * 640.0f - 640.0f) * 0.5f - 2.0f);
    return 0;
}

/* 0x00134f74 size 44 */
int SGL_GetScreenWidth(void)
{
    return SGL_IsRotated() ? s_nScreenHeight : s_nScreenWidth;
}

/* 0x00134fa0 size 48 */
int SGL_GetDeviceWidth(void)
{
    return SGL_IsRotated() ? g_pSGLDevice->m_nHeight : g_pSGLDevice->m_nWidth;
}

/* 0x00134fd0 size 44 */
int SGL_GetScreenHeight(void)
{
    return SGL_IsRotated() ? s_nScreenWidth : s_nScreenHeight;
}

/* 0x00134ffc size 48 */
int SGL_GetDeviceHeight(void)
{
    return SGL_IsRotated() ? g_pSGLDevice->m_nWidth : g_pSGLDevice->m_nHeight;
}

/* 0x0013502c size 1488
 * SGL_DrawTexturePartEx with separate x/y scales (negative = mirrored). Does
 * not re-bind the vertex arrays. */
void SGL_DrawTexturePartFlip(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                             int ox, int oy, int mode, int alpha, int scaleX, int scaleY,
                             int rotate)
{
    if (!SGL_ClipPart(&x, &y, &sx, &sy, &sw, &sh, ox, oy))
        return;

    int fxAlpha = (100 - alpha) * 0x10000;
    if (rotate == 0) {
        s_aVertex[0] = x * 0x10000 + ((ox * 0x10000 - 0x8000) / 100) * scaleX + 0x8000;
        s_aVertex[4] = s_aVertex[0] + ((sw << 16) / 100) * scaleX;
        s_aVertex[1] = ((oy * 0x10000 - 0x8000) / 100) * scaleY + y * 0x10000 + 0x8000;
        s_aVertex[3] = s_aVertex[1] + ((sh << 16) / 100) * scaleY;
        s_aVertex[6] = s_aVertex[4];
        s_aVertex[7] = s_aVertex[3];
        s_aVertex[2] = s_aVertex[0];
        s_aVertex[5] = s_aVertex[1];
    } else {
        SGL_SetRotatedQuad(x, y, ox, oy, sw, sh, rotate);
    }
    SGL_SetPartTexCoords(texture, sx, sy, sw, sh);
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    SGL_DrawQuad(texture, mode, fxAlpha / 100);
}

/* 0x001355fc size 1372
 * Draws `texture` through `mask` (on texture unit 1, modulated) at
 * (mx, my) of the mask. Its own clip code. QUIRK: a sprite crossing the
 * left/top clip edge is shifted by (clip - x + ox) instead of
 * (clip - x - ox), like the original. */
void SGL_DrawTexturePartWithMask(SGL_Texture *texture, int x, int y, int sx, int sy, int sw,
                                 int sh, SGL_Texture *mask, int mx, int my, int ox, int oy,
                                 int mode, int alpha, int scale, int rotate)
{
    if (s_nClipX >= 0 && s_nClipY >= 0) {
        int left = ox + x;
        int clipLeft = (int)s_nClipX;
        int clipRight = (int)s_nClipWidth + clipLeft;
        if (clipRight < left)
            return;
        int top = oy + y;
        int clipTop = (int)s_nClipY;
        int clipBottom = (int)s_nClipHeight + clipTop;
        if (clipBottom < top)
            return;
        int right = left + sw;
        if (right < clipLeft)
            return;
        int bottom = top + sh;
        if (bottom < clipTop)
            return;

        if (x < clipLeft && y < clipTop && clipRight < right && clipBottom < bottom) {
            sx += clipLeft;
            sy += clipTop;
            mx += clipLeft;
            my += clipTop;
            sw = (int)s_nClipWidth;
            sh = (int)s_nClipHeight;
        } else {
            if (clipLeft < right && left < clipLeft) {
                int d = (clipLeft - x) + ox;
                x = clipLeft + ox;
                sx += d;
                sw -= d;
                mx += d;
            } else if (clipRight < right) {
                sw = (ox - x) + clipRight;
            }
            if (clipTop < bottom && top < clipTop) {
                int d = (clipTop - y) + oy;
                y = clipTop + oy;
                sy += d;
                sh -= d;
                my += d;
            } else if (clipBottom < bottom) {
                sh = (oy - y) + clipBottom;
            }
        }
    }

    int fxAlpha = (100 - alpha) * 0x10000;
    if (rotate == 0) {
        s_aVertex[0] = ((ox * 0x10000 - 0x8000) * scale) / 100 + x * 0x10000 + 0x8000;
        s_aVertex[4] = s_aVertex[0] + ((sw << 16) / 100) * scale;
        s_aVertex[1] = ((oy * 0x10000 - 0x8000) * scale) / 100 + y * 0x10000 + 0x8000;
        s_aVertex[3] = s_aVertex[1] + ((sh << 16) / 100) * scale;
        s_aVertex[6] = s_aVertex[4];
        s_aVertex[7] = s_aVertex[3];
        s_aVertex[2] = s_aVertex[0];
        s_aVertex[5] = s_aVertex[1];
    } else {
        SGL_SetRotatedQuad(x, y, ox, oy, sw, sh, rotate);
    }

    unsigned int glWidth = (unsigned int)texture->m_nGLWidth;
    unsigned int glHeight = (unsigned int)texture->m_nGLHeight;
    unsigned int maskWidth = (unsigned int)mask->m_nGLWidth;
    unsigned int maskHeight = (unsigned int)mask->m_nGLHeight;
    SGL_SetStripTexCoords(s_aTexCoord,
                          SGL_TexCoord((unsigned int)(sx << 16), glWidth),
                          SGL_TexCoord((unsigned int)(sy << 16), glHeight),
                          SGL_TexCoord((unsigned int)((sx + sw) * 0x10000), glWidth),
                          SGL_TexCoord((unsigned int)((sy + sh) * 0x10000), glHeight));
    SGL_SetStripTexCoords(s_aMaskTexCoord,
                          SGL_TexCoord((unsigned int)(mx << 16), maskWidth),
                          SGL_TexCoord((unsigned int)(my << 16), maskHeight),
                          SGL_TexCoord((unsigned int)((sw + mx) * 0x10000), maskWidth),
                          SGL_TexCoord((unsigned int)((sh + my) * 0x10000), maskHeight));

    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mask->m_aName[0]);
    SGL_DrawQuad(texture, mode, fxAlpha / 100);
    glBindTexture(GL_TEXTURE_2D, s_nWhiteTexture);
    glActiveTexture(GL_TEXTURE0);
}

/* 0x00135b58 size 664
 * QUIRK: the drawn size is the whole texture's size x scale%, not sw x sh. */
void SGL_DrawTexturePart(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                         int mode, int alpha, int scale)
{
    unsigned int glWidth = (unsigned int)texture->m_nGLWidth;
    unsigned int glHeight = (unsigned int)texture->m_nGLHeight;

    s_aVertex[0] = x * 0x10000;
    s_aVertex[1] = y * 0x10000;
    /* 32-bit products that wrap like the original's `mul w` (they overflow
     * for scale 100 and sizes above 327). */
    s_aVertex[4] = (int)((uint32_t)(scale * 0x10000) * (uint32_t)texture->m_nWidth) / 100
                   + s_aVertex[0];
    s_aVertex[3] = (int)((uint32_t)(scale * 0x10000) * (uint32_t)texture->m_nHeight) / 100
                   + s_aVertex[1];
    s_aVertex[2] = s_aVertex[0];
    s_aVertex[5] = s_aVertex[1];
    s_aVertex[6] = s_aVertex[4];
    s_aVertex[7] = s_aVertex[3];
    SGL_SetStripTexCoords(s_aTexCoord,
                          SGL_TexCoord((unsigned int)(sx << 16), glWidth),
                          SGL_TexCoord((unsigned int)(sy << 16), glHeight),
                          SGL_TexCoord((unsigned int)((sw + sx) * 0x10000), glWidth),
                          SGL_TexCoord((unsigned int)((sh + sy) * 0x10000), glHeight));
    int fxAlpha = (100 - alpha) * 0x10000;
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glTexCoordPointer(2, GL_FIXED, 0, s_aTexCoord);
    SGL_DrawQuad(texture, mode, fxAlpha / 100);
}

/* ======================================================================== */
/* Screen and UI coordinates                                                */
/* ======================================================================== */

/* 0x00135df0 size 32 */
void SGL_SetLetterboxBarWhite(int white)
{
    if (s_bLetterboxWhite != (unsigned int)(white != 0))
        s_bLetterboxWhite = white != 0;
}

/* 0x00135e10 size 56
 * World x -> x in the 960-wide UI centred on the screen. */
int SGL_WorldToUiPosX(int x)
{
    if (s_nWorldUsedWidth <= 0)
        return x;
    int ui = (int)(((int64_t)x * s_nScreenWidth) / (int64_t)(unsigned int)s_nWorldUsedWidth);
    return ui;
}

/* 0x00135e48 size 56 */
int SGL_WorldToUiPosY(int y)
{
    if (s_nWorldUsedHeight <= 0)
        return y;
    int ui = (int)(((int64_t)y * s_nScreenHeight) / (int64_t)(unsigned int)s_nWorldUsedHeight);
    return ui;
}

/* 0x00135e80 size 68 */
int SGL_UiToWorldPosX(int x)
{
    return (int)(((int64_t)s_nWorldUsedWidth * x) / s_nScreenWidth);
}

/* 0x00135ec4 size 44 */
int SGL_UiToWorldSizeX(int w)
{
    return (int)(((int64_t)s_nWorldUsedWidth * w) / s_nScreenWidth);
}

/* 0x00135ef0 size 64 */
int SGL_UiToWorldPosY(int y)
{
    return (int)(((int64_t)s_nWorldUsedHeight * y) / s_nScreenHeight);
}

/* 0x00135f30 size 40 */
int SGL_UiToWorldSizeY(int h)
{
    return (int)(((int64_t)s_nWorldUsedHeight * h) / s_nScreenHeight);
}

/* 0x00135f58 size 888
 * Presents the frame: uploads the RGB565 frame buffer (its used part) into
 * the frame-buffer image's texture and draws it over the screen. PORT: the
 * original drew it into the largest 3:2 viewport, with bars beside it. */
void SGL_FrameBufferToScreen(void)
{
    SGL_LoadProjectionView_FrameBuffer();
    if (g_pSGLDevice != NULL)
        glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);

    SGL_Texture *texture = g_pSGLFrameBufferImage->m_pTexture;
    int width = s_nWorldUsedWidth;
    if (width < 1)
        width = texture->m_nWidth;
    int textureWidth = texture->m_nWidth;
    int textureHeight = texture->m_nHeight;
    int height = s_nWorldUsedHeight;
    if (height < 1)
        height = textureHeight;
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    /* PORT: whole lines, the used width may be smaller than they are */
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, textureWidth, height, texture->m_eFormat, texture->m_eType,
                    g_pSGLFrameBuffer->m_pBuffer);

    if (textureWidth < 2)
        textureWidth = 1;
    if (textureHeight < 2)
        textureHeight = 1;
    GLfixed u1 = (GLfixed)(((int64_t)texture->m_fxMaxU * (width * 2 - 1))
                           / (int64_t)(unsigned int)(textureWidth << 1));
    GLfixed v1 = (GLfixed)(((int64_t)texture->m_fxMaxV * (height * 2 - 1))
                           / (int64_t)(unsigned int)(textureHeight << 1));
    s_aVertex[0] = 0;
    s_aVertex[1] = 0;
    s_aVertex[2] = 0;
    s_aVertex[3] = height << 16;
    s_aVertex[4] = width << 16;
    s_aVertex[5] = 0;
    s_aVertex[6] = s_aVertex[4];
    s_aVertex[7] = s_aVertex[3];
    SGL_SetStripTexCoords(s_aTexCoord, 0, 0, u1, v1);
    glDisable(GL_BLEND);
    glColor4x(0x10000, 0x10000, 0x10000, 0x10000);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glEnable(GL_BLEND);
    if (g_pSGLDevice != NULL)
        glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
    SGL_LoadProjectionView_Screen();
}

/* 0x001362d0 size 468
 * Orthographic projection over the frame buffer (orientation 0: the used
 * world size, y down). The near/far values are raw 16.16 (+-100/65536). */
void SGL_LoadProjectionView_FrameBuffer(void)
{
    int bufferWidth = g_pSGLFrameBuffer->m_nWidth;
    int bufferHeight = g_pSGLFrameBuffer->m_nHeight;

    switch (s_nOrientation) {
    case SGL_ORIENTATION_0:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, s_nWorldUsedWidth << 16, 0, s_nWorldUsedHeight << 16, -100, 100);
        glTranslatex(0, s_nWorldUsedHeight << 16, 0);
        glScalex(0x10000, -0x10000, 0x10000);
        break;
    case SGL_ORIENTATION_1:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, bufferHeight << 16, 0, bufferWidth << 16, -100, 100);
        glTranslatex(bufferHeight << 16, bufferWidth << 16, 0);
        glScalex(0x10000, -0x10000, 0x10000);
        glRotatex(90 << 16, 0, 0, 0x10000);
        break;
    case SGL_ORIENTATION_2:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, bufferWidth << 16, 0, bufferHeight << 16, -100, 100);
        glTranslatex(bufferWidth << 16, 0, 0);
        glScalex(-0x10000, 0x10000, 0x10000);
        break;
    case SGL_ORIENTATION_4:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, bufferHeight << 16, 0, bufferWidth << 16, -100, 100);
        glRotatex(90 << 16, 0, 0, 0x10000);
        glScalex(0x10000, -0x10000, 0x10000);
        break;
    default:
        return;
    }
    glMatrixMode(GL_MODELVIEW);
}

/* PORT, not in the original: everything drawn from here on is `percent` as large, seen from
 * (x, y), which stays where it is. 100 ends it. */
void SGL_SetZoom(int x, int y, int percent)
{
    const GLfixed factor = (GLfixed)((percent << 16) / 100);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    s_bZoom = percent != 100;
    if (s_bZoom) {
        glTranslatex(x * 0x10000, y * 0x10000, 0);
        glScalex(factor, factor, 0x10000);
        glTranslatex(-x * 0x10000, -y * 0x10000, 0);
    }
}

/* PORT, not in the original: everything drawn from here on lets what is behind it shine through.
 * 100 ends it. SGL_DRAW_MULTIPLY does not know it. */
void SGL_SetOpacity(int percent)
{
    s_fxOpacity = (GLfixed)((percent << 16) / 100);
}

/* 0x001364a4 size 464
 * The same over the 960x640-fitted screen. */
void SGL_LoadProjectionView_Screen(void)
{
    switch (s_nOrientation) {
    case SGL_ORIENTATION_0:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, s_nScreenWidth << 16, 0, s_nScreenHeight << 16, -100, 100);
        glTranslatex(0, s_nScreenHeight << 16, 0);
        glScalex(0x10000, -0x10000, 0x10000);
        break;
    case SGL_ORIENTATION_1:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, s_nScreenWidth << 16, 0, s_nScreenHeight << 16, -100, 100);
        glTranslatex(s_nScreenWidth << 16, s_nScreenHeight << 16, 0);
        glScalex(0x10000, -0x10000, 0x10000);
        glRotatex(90 << 16, 0, 0, 0x10000);
        break;
    case SGL_ORIENTATION_2:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, s_nScreenWidth << 16, 0, s_nScreenHeight << 16, -100, 100);
        glTranslatex(s_nScreenWidth << 16, 0, 0);
        glScalex(-0x10000, 0x10000, 0x10000);
        break;
    case SGL_ORIENTATION_4:
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrthox(0, s_nScreenWidth << 16, 0, s_nScreenHeight << 16, -100, 100);
        glRotatex(90 << 16, 0, 0, 0x10000);
        glScalex(0x10000, -0x10000, 0x10000);
        break;
    default:
        return;
    }
    glMatrixMode(GL_MODELVIEW);
}

/* 0x00136674 size 32 */
void SGL_Flush(void)
{
    if (g_pSGLDevice == NULL)
        return;
    static_cast<SGL_Device_Android_GL11 *>(g_pSGLDevice)->Flush();
}

/* 0x00136694 size 44
 * The logical (CS) width, swapped for rotated orientations. */
intptr_t SGL_GetPointerWidth(void)
{
    return SGL_IsRotated() ? OriginalDisplay_Info.nHeight : OriginalDisplay_Info.nWidth;
}

/* 0x001366c0 size 12 */
intptr_t SGL_GetScreenOrientation(void)
{
    return s_nOrientation;
}

/* 0x001366cc size 44 */
intptr_t SGL_GetPointerHeight(void)
{
    return SGL_IsRotated() ? OriginalDisplay_Info.nWidth : OriginalDisplay_Info.nHeight;
}

/* 0x001366f8 size 120
 * Device (touch) coordinates -> screen coordinates. */
void SGL_ChangeOrientationPosition(int *x, int *y)
{
    int deviceWidth = SGL_GetDeviceWidth();
    int deviceHeight = SGL_GetDeviceHeight();
    int newX = 0;
    int newY = 0;

    if (deviceWidth != 0)
        newX = (SGL_GetScreenWidth() * *x) / deviceWidth;
    int oldY = *y;
    *x = newX;
    if (deviceHeight != 0)
        newY = (SGL_GetScreenHeight() * oldY) / deviceHeight;
    *y = newY;
}

/* 0x00136770 size 28 */
void SGL_ChangeOrientation(intptr_t orientation)
{
    if (s_nOrientation == orientation)
        return;
    s_nOrientation = orientation;
    SGL_LoadProjectionView_Screen();
}

/* ======================================================================== */
/* CS graphics backend (frame buffers)                                      */
/* ======================================================================== */

/* 0x0013678c size 952
 * Creates the device, the RGB565 frame-buffer image (PORT: large enough for the
 * world on a screen of any shape), the system font, and installs the frame-buffer functions in the CS dispatch table. */
void SGL_grpInitialize(void *a0, void *a1, void *nativeWindow)
{
    (void)a0;
    (void)a1;
    __CS_GRP_GET_FRAME_BUFFER_POINTER = SGL_GRP_GET_FRAME_BUFFER_POINTER;
    __CS_GRP_GET_FRAME_BUFFER_WIDTH = SGL_GRP_GET_FRAME_BUFFER_WIDTH;
    __CS_GRP_GET_FRAME_BUFFER_HEIGHT = SGL_GRP_GET_FRAME_BUFFER_HEIGHT;
    __CS_GRP_GET_FRAME_BUFFER_BPL = SGL_GRP_GET_FRAME_BUFFER_BPL;
    __CS_GRP_GET_FRAME_BUFFER_BPP = SGL_GRP_GET_FRAME_BUFFER_BPP;
    __CS_GRP_GET_FRAME_BUFFER_ID = SGL_GRP_GET_FRAME_BUFFER_ID;
    __CS_grpGetScreenFrameBuffer = SGL_grpGetScreenFrameBuffer;
    __CS_grpCreateOffScreenFrameBuffer = SGL_grpCreateOffScreenFrameBuffer;
    __CS_grpDestroyOffScreenFrameBuffer = SGL_grpDestroyOffScreenFrameBuffer;
    __CS_grpFlushLcd = SGL_grpFlushLcd;
    __CS_grpGetDisplayInfo = SGL_grpGetDisplayInfo;
    __CS_grpGetPixelFromRGB = SGL_grpGetPixelFromRGB;

    g_pSGL = new SGL;
    g_pSGLDevice = g_pSGL->CreateDevice(SGL_DEVICE_ANDROID_GL11, nativeWindow, 0x8d62);
    g_pSGLScreen = g_pSGLDevice->GetScreenSurface();
    SGL_Device *device = g_pSGLDevice;

    SGL_FitScreenSize(g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
    s_nWorldAllocWidth = WORLD_MAX_WIDTH;
    s_nWorldAllocHeight = WORLD_MAX_HEIGHT;
    SGL_GetWorldFullSize(&s_nWorldUsedWidth, &s_nWorldUsedHeight);
    g_pSGLFrameBufferImage = device->CreateImage(SGL::GetPixelFormat_R5G6B5(), s_nWorldAllocWidth,
                                                 s_nWorldAllocHeight);
    g_pSGLFrameBuffer = g_pSGLFrameBufferImage->m_pImageBuffer;
    g_pSGLFrameBufferImage->EnableTextureMapping();
    s_nOrientation = SGL_ORIENTATION_0;
    glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
    SGL_InitState();

    g_pSGLDevice->m_nScaleFactor = TEXT_SCALE;
    g_pSGLFont = g_pSGLDevice->CreateFont(std::string(""), 12 * TEXT_SCALE);
    g_pSGLFontText = g_pSGLFont->CreateTextTexture(g_pSGLDevice);

    s_nDeviceWidth = g_pSGLDevice->m_nWidth;
    s_nDeviceHeight = g_pSGLDevice->m_nHeight;
    SGL_FitScreenSize(s_nDeviceWidth, s_nDeviceHeight);
    s_nLayoutWidth = SGL_GetScreenWidth();
    s_nLayoutHeight = SGL_GetScreenHeight();
}

/* 0x00136b7c size 20 */
void *SGL_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb)
{
    SGL_ImageBuffer *buffer = (SGL_ImageBuffer *)fb;

    if (buffer == NULL)
        return NULL;
    return buffer->GetBuffer();
}

/* 0x00136b90 size 92 */
intptr_t SGL_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb)
{
    SGL_ImageBuffer *buffer = (SGL_ImageBuffer *)fb;

    if (buffer == NULL)
        return 0;
    if (buffer == g_pSGLFrameBuffer && s_nWorldUsedWidth > 0)
        return s_nWorldUsedWidth;
    return buffer->GetWidth();
}

/* 0x00136bec size 92 */
intptr_t SGL_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb)
{
    SGL_ImageBuffer *buffer = (SGL_ImageBuffer *)fb;

    if (buffer == NULL)
        return 0;
    if (buffer == g_pSGLFrameBuffer && s_nWorldUsedHeight > 0)
        return s_nWorldUsedHeight;
    return buffer->GetHeight();
}

/* 0x00136c48 size 36 */
intptr_t SGL_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb)
{
    SGL_ImageBuffer *buffer = (SGL_ImageBuffer *)fb;

    if (buffer == NULL)
        return 0;
    return buffer->GetBPL();
}

/* 0x00136c6c size 32 */
intptr_t SGL_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb)
{
    return ((SGL_ImageBuffer *)fb)->GetPixelFormat()->BitsPerPixel;
}

/* 0x00136c8c size 12 */
intptr_t SGL_GRP_GET_FRAME_BUFFER_ID(intptr_t fb)
{
    return (intptr_t)((SGL_ImageBuffer *)fb)->GetBuffer();
}

/* 0x00136c98 size 24 */
intptr_t SGL_grpGetScreenFrameBuffer(intptr_t index)
{
    return index == 0 ? (intptr_t)g_pSGLFrameBuffer : 0;
}

/* 0x00136cb0 size 72 */
intptr_t SGL_grpCreateOffScreenFrameBuffer(intptr_t width, intptr_t height)
{
    return (intptr_t)g_pSGLDevice->CreateImageBuffer(SGL::GetPixelFormat_R5G6B5(), (int)width,
                                                      (int)height);
}

/* 0x00136cf8 size 12 */
void SGL_grpDestroyOffScreenFrameBuffer(intptr_t fb)
{
    ((SGL_ImageBuffer *)fb)->Release();
}

/* 0x00136d04 size 120
 * Ignores its arguments: always presents the whole frame buffer. */
void SGL_grpFlushLcd(intptr_t index, intptr_t fb, int x, int y, int w, int h)
{
    (void)index;
    (void)fb;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    SGL_Device *device = g_pSGLDevice;

    if (device == NULL)
        return;
    glDisable(GL_SCISSOR_TEST);
    GLfixed bar = s_bLetterboxWhite != 0 ? 0x10000 : 0;
    glClearColorx(bar, bar, bar, 0x10000);
    glClear(GL_COLOR_BUFFER_BIT);
    SGL_FrameBufferToScreen();
    static_cast<SGL_Device_Android_GL11 *>(device)->Flush();
}

/* 0x00136d7c size 212
 * Describes the screen frame buffer (whatever the index). */
intptr_t SGL_grpGetDisplayInfo(intptr_t index, void *info)
{
    (void)index;
    CS_grpDisplayInfo *out = (CS_grpDisplayInfo *)info;

    out->nRedMask = (int)g_pSGLFrameBuffer->GetPixelFormat()->Rmask;
    out->nGreenMask = (int)g_pSGLFrameBuffer->GetPixelFormat()->Gmask;
    out->nBlueMask = (int)g_pSGLFrameBuffer->GetPixelFormat()->Bmask;
    out->nBytesPerLine = g_pSGLFrameBuffer->GetBPL();
    out->nReserved = 0;
    out->nBitsPerPixel = g_pSGLFrameBuffer->m_Format.BitsPerPixel;
    out->nColorBits = 16;
    out->nWidth = g_pSGLFrameBuffer->GetWidth();
    out->nHeight = g_pSGLFrameBuffer->GetHeight();
    return 0;
}

/* 0x00136e50 size 56 */
uintptr_t SGL_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b)
{
    return g_pSGLFrameBuffer->m_Format.GetPixelFromRGBA((unsigned char)r, (unsigned char)g,
                                                        (unsigned char)b, 0);
}

/* 0x00136e88 size 28 */
void SGL_SetViewport(void)
{
    glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
}

/* 0x00136ea4 size 504
 * The window was resized. A portrait size is only remembered (rotation in
 * progress, see SGL_PollPendingRelayout); a landscape size re-lays out the
 * UI at once. */
void SGL_ReapplyScreenSize(int width, int height)
{
    if (width <= 0 || height <= 0 || g_pSGLDevice == NULL)
        return;

    g_pSGLDevice->m_nWidth = width;
    g_pSGLDevice->m_nHeight = height;
    SGL_FitScreenSize(width, height);
    s_nDeviceWidth = width;
    s_nDeviceHeight = height;
    glViewport(0, 0, width, height);
    SGL_LoadProjectionView_Screen();

    if ((unsigned int)width < (unsigned int)height) {
        if (!s_bRelayoutPending || s_nPendingWidth != width || s_nPendingHeight != height)
            s_nPendingTimeMs = SGL_GetMonotonicMs();
        s_bRelayoutPending = true;
        s_nPendingWidth = width;
        s_nPendingHeight = height;
    } else {
        int newWidth = SGL_GetScreenWidth();
        int newHeight = SGL_GetScreenHeight();
        int oldWidth = s_nLayoutWidth < 1 ? newWidth : s_nLayoutWidth;
        s_bRelayoutPending = false;
        int oldHeight = s_nLayoutHeight < 1 ? newHeight : s_nLayoutHeight;
        Ino3_ReapplyWorldSize();
        Ino3_RelayoutForScreenChange(oldWidth, oldHeight, newWidth, newHeight, 1);
        s_nLayoutWidth = newWidth;
        s_nLayoutHeight = newHeight;
    }
}

/* 0x0013709c size 104 (negative insets count as 0) */
void SGL_SetSafeInsets(int left, int top, int right, int bottom)
{
    left = left < 0 ? 0 : left;
    top = top < 0 ? 0 : top;
    right = right < 0 ? 0 : right;
    bottom = bottom < 0 ? 0 : bottom;
    if (left == s_aSafeInset[0] && top == s_aSafeInset[1] && right == s_aSafeInset[2]
        && bottom == s_aSafeInset[3])
        return;
    s_aSafeInset[0] = left;
    s_aSafeInset[1] = top;
    s_aSafeInset[2] = right;
    s_aSafeInset[3] = bottom;
}

/* 0x00137104 size 184
 * Inset of one side (0 left, 1 top, 2 right, 3 bottom) in screen units,
 * rounded up. */
int SGL_GetSafeInsetLogical(int side)
{
    int64_t deviceWidth = 0;
    int64_t deviceHeight = 0;
    int64_t deviceSize;
    int screenSize;
    int inset;

    if (g_pSGLDevice != NULL) {
        deviceWidth = g_pSGLDevice->m_nWidth;
        deviceHeight = g_pSGLDevice->m_nHeight;
    }
    if (side == 0 || side == 2) {
        screenSize = s_nScreenWidth;
        deviceSize = deviceWidth;
        inset = s_aSafeInset[side];
    } else {
        screenSize = s_nScreenHeight;
        deviceSize = deviceHeight;
        inset = s_aSafeInset[side == 1 ? 1 : 3];
    }
    if (inset <= 0 || deviceSize <= 0 || screenSize <= 0)
        return 0;
    return (int)(((uint64_t)deviceSize + (uint64_t)(unsigned int)inset * (unsigned int)screenSize - 1)
                 / (uint64_t)deviceSize);
}

/* 0x001371bc size 72 (the log call itself was compiled out) */
void SGL_LogSafeInsetsApplied(int left, int top, int right, int bottom)
{
    if (s_aLoggedSafeInset[0] != left || s_aLoggedSafeInset[1] != top
        || s_aLoggedSafeInset[2] != right || s_aLoggedSafeInset[3] != bottom) {
        s_aLoggedSafeInset[0] = left;
        s_aLoggedSafeInset[1] = top;
        s_aLoggedSafeInset[2] = right;
        s_aLoggedSafeInset[3] = bottom;
    }
}

/* 0x00137204 size 356
 * Called every frame: a portrait size that stayed for 200 ms is applied. */
void SGL_PollPendingRelayout(void)
{
    if (!s_bRelayoutPending)
        return;
    if (g_pSGLDevice == NULL || g_pSGLDevice->m_nWidth != s_nPendingWidth
        || g_pSGLDevice->m_nHeight != s_nPendingHeight) {
        s_bRelayoutPending = false;
        return;
    }
    if (SGL_GetMonotonicMs() - s_nPendingTimeMs < 200)
        return;

    s_bRelayoutPending = false;
    int newWidth = SGL_GetScreenWidth();
    int newHeight = SGL_GetScreenHeight();
    int oldWidth = s_nLayoutWidth < 1 ? newWidth : s_nLayoutWidth;
    int oldHeight = s_nLayoutHeight < 1 ? newHeight : s_nLayoutHeight;
    Ino3_ReapplyWorldSize();
    Ino3_RelayoutForScreenChange(oldWidth, oldHeight, newWidth, newHeight, 0);
    s_nLayoutWidth = newWidth;
    s_nLayoutHeight = newHeight;
}

/* 0x00137368 size 1156
 * After a GL context loss: rebuilds the GL state (as SGL_InitState, without
 * the cache sizing), the frame-buffer texture, every cached texture and every
 * recorded text texture. QUIRK: FromMem textures are re-created as 256x256
 * whatever their size. */
void SGL_grpResume(void)
{
    GLuint white = 0xffffffff;

    glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_FALSE);
    glStencilMask(0);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glDisable(GL_COLOR_LOGIC_OP);
    glDisable(GL_CLIP_PLANE0);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_DITHER);
    glDisable(GL_LIGHTING);
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT_MODEL_TWO_SIDE);
    glDisable(GL_LINE_SMOOTH);
    glDisable(GL_MULTISAMPLE);
    glDisable(GL_NORMALIZE);
    glDisable(GL_POINT_SMOOTH);
    glDisable(GL_POINT_SPRITE_OES);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_RESCALE_NORMAL);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    glDisable(GL_SAMPLE_COVERAGE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glEnable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel(GL_SMOOTH);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glTexCoordPointer(2, GL_FIXED, 0, s_aTexCoord);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glColorPointer(4, GL_FIXED, 0, s_aColor);

    glActiveTexture(GL_TEXTURE1);
    glClientActiveTexture(GL_TEXTURE1);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glDeleteTextures(1, &s_nWhiteTexture);
    glGenTextures(1, &s_nWhiteTexture);
    glBindTexture(GL_TEXTURE_2D, s_nWhiteTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    glBindTexture(GL_TEXTURE_2D, s_nWhiteTexture);
    glEnable(GL_TEXTURE_2D);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glTexCoordPointer(2, GL_FIXED, 0, s_aMaskTexCoord);
    glVertexPointer(2, GL_FIXED, 0, s_aVertex);
    glColorPointer(4, GL_FIXED, 0, s_aColor);
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    g_pSGLFrameBufferImage->DisableTextureMapping();
    g_pSGLFrameBufferImage->EnableTextureMapping();

    for (int i = 0; i < s_nCachedTextureCount; i++) {
        SGL_CachedTexture *entry = &s_cachedTexture[i];
        if (strcmp(entry->szName, "SGL_CreateTextureFromMem") == 0) {
            entry->pTexture->Destroy();
            SGL_Texture *texture = entry->pTexture;
            texture->Create(GL_RGBA, GL_UNSIGNED_BYTE, 0x100, 0x100, 0, NULL);
            texture->Update(0, 0, 0x100, 0x100, entry->pPixels);
        } else {
            SGL_Resource *resource = SGL_Resource::FromBundle(entry->szName);
            entry->pTexture->Destroy();
            entry->pTexture = SGL_Texture::FromTexture(entry->pTexture, resource);
            if (resource != NULL)
                delete resource;
        }
    }

    for (SGL_StringImageRecord *record : s_stringImages) {
        SGL_grpCreateStringImageInRectWithCacheReCreate((int)record->nWidth, record->szText,
                                                        (intptr_t)record->nLength,
                                                        record->pTexture, record->nAlign);
    }
}

/* 0x001377ec size 376
 * PORT: the width was already scaled when it was recorded; the original scales it
 * again, with a factor of 1. */
void SGL_grpCreateStringImageInRectWithCacheReCreate(int width, const char *text, intptr_t len,
                                                     SGL_Texture_Text *texture, int align)
{
    int scaledWidth = width;

    if (len == -1) {
        SGL_LineBreakMode mode = (g_pSGLLang < 7 && ((1 << (g_pSGLLang & 0x1f)) & 0x61) != 0)
                                     ? SGL_LINEBREAK_CHAR : SGL_LINEBREAK_WORD;
        texture->SetTextInRect(text, scaledWidth, 0, SGL_FONT_ENCODING_UTF8, align, mode);
        return;
    }
    if (len < 1) {
        if (texture != NULL)
            delete texture;
        return;
    }
    char *copy = (char *)malloc((size_t)len + 1);
    memset(copy, 0, (size_t)len + 1);
    strncpy(copy, text, (size_t)len);
    SGL_LineBreakMode mode = (SGL_LineBreakMode)(g_pSGLLang < 7 ? s_aLineBreakMode[g_pSGLLang] : 1);
    texture->SetTextInRect(copy, scaledWidth, 0, SGL_FONT_ENCODING_UTF8, align, mode);
    free(copy);
}

/* 0x00137964 size 52 */
void SGL_Androidresume(void)
{
    s_nOrientation = SGL_ORIENTATION_0;
    glViewport(0, 0, g_pSGLDevice->m_nWidth, g_pSGLDevice->m_nHeight);
    SGL_InitState();
}

/* PORT: text controls keep the image they got from the cache. The original
 * releases it all the same when 72 newer strings have come, and draws with
 * freed memory afterwards. Here an image that is still held waits in
 * s_strayStrings; not more than STRAY_STRINGS_MAX, for controls that are
 * forgotten without being destroyed. */
#define STRAY_STRINGS_MAX 256
static std::map<SGL_Texture_Text *, int> s_heldStrings; /* image, number of holders */
static std::list<SGL_Texture_Text *> s_strayStrings;    /* held, but no longer cached; oldest first */

void SGL_grpHoldStringImage(SGL_Texture_Text *texture)
{
    if (texture != NULL)
        s_heldStrings[texture]++;
}

void SGL_grpUnholdStringImage(SGL_Texture_Text *texture)
{
    std::map<SGL_Texture_Text *, int>::iterator held = s_heldStrings.find(texture);

    if (held == s_heldStrings.end() || --held->second > 0)
        return;
    s_heldStrings.erase(held);
    std::list<SGL_Texture_Text *>::iterator stray =
        std::find(s_strayStrings.begin(), s_strayStrings.end(), texture);
    if (stray != s_strayStrings.end()) {
        s_strayStrings.erase(stray);
        texture->Release();
    }
}

/* Drops the oldest entry of the string-image LRU (inlined twice). */
static void SGL_EvictOldestCachedString()
{
    CachedString *oldest = s_cachedStringOrder.front();
    s_cachedStrings.erase(oldest);
    if (s_heldStrings.count(oldest->pTexture) == 0) {
        oldest->pTexture->Release();
    } else {
        s_strayStrings.push_back(oldest->pTexture);
        if (s_strayStrings.size() > STRAY_STRINGS_MAX) {
            s_heldStrings.erase(s_strayStrings.front());
            s_strayStrings.front()->Release();
            s_strayStrings.pop_front();
        }
    }
    oldest->pFont->Release();
    delete oldest;
    s_cachedStringOrder.pop_front();
}

/* 0x00137998 size 204 */
void SGL_clearStringCache(void)
{
    while (!s_cachedStringOrder.empty())
        SGL_EvictOldestCachedString();
}

/* ======================================================================== */
/* Primitives                                                               */
/* ======================================================================== */

/* 0x00137a64 size 192 */
void SGL_grpDrawLine(int x1, int y1, int x2, int y2, unsigned int color)
{
    glDisable(GL_TEXTURE_2D);
    SGL_SetPrimitiveColor(color);
    s_aVertex[0] = x1 << 16;
    s_aVertex[1] = y1 << 16;
    s_aVertex[2] = x2 << 16;
    s_aVertex[3] = y2 << 16;
    s_aVertex[4] = 0;
    s_aVertex[5] = 0;
    s_aVertex[6] = 0;
    s_aVertex[7] = 0;
    glDrawArrays(GL_LINES, 0, 2);
    glEnable(GL_TEXTURE_2D);
}

/* 0x00137b24 size 204 */
void SGL_grpDrawRect(int x, int y, int w, int h, unsigned int color)
{
    glDisable(GL_TEXTURE_2D);
    SGL_SetPrimitiveColor(color);
    s_aVertex[0] = x << 16;
    s_aVertex[1] = y << 16;
    s_aVertex[2] = (w + x) * 0x10000;
    s_aVertex[5] = (h + y) * 0x10000;
    s_aVertex[3] = s_aVertex[1];
    s_aVertex[4] = s_aVertex[2];
    s_aVertex[6] = s_aVertex[0];
    s_aVertex[7] = s_aVertex[5];
    glDrawArrays(GL_LINE_LOOP, 0, 4);
    glEnable(GL_TEXTURE_2D);
}

/* 0x00137bf0 size 468
 * QUIRK: a rectangle enclosing the clip rectangle is moved by the clip
 * origin instead of being set to it. */
void SGL_grpFillRect(intptr_t x, intptr_t y, intptr_t w, intptr_t h, unsigned int color)
{
    if (s_nClipX >= 0 && s_nClipY >= 0) {
        intptr_t clipLeft = (int)s_nClipX;
        intptr_t clipRight = (int)((int)s_nClipWidth + (int)s_nClipX);
        intptr_t clipTop = (int)s_nClipY;
        intptr_t clipBottom = (int)((int)s_nClipHeight + (int)s_nClipY);
        intptr_t right = w + x;
        intptr_t bottom = h + y;

        if (x >= clipRight || y >= clipBottom || right <= clipLeft || bottom <= clipTop)
            return;
        if (x < clipLeft && y < clipTop && clipRight < right && clipBottom < bottom) {
            w = (int)s_nClipWidth;
            h = (int)s_nClipHeight;
            x = clipLeft + x;
            y = clipTop + y;
        } else {
            if (x < clipLeft) {
                intptr_t d = (int)(clipLeft - x);
                x += d;
                w -= d;
            } else if (clipRight < right) {
                w = (int)(clipRight - x);
            }
            if (y < clipTop) {
                intptr_t d = (int)(clipTop - y);
                y += d;
                h -= d;
            } else if (clipBottom < bottom) {
                h = (int)(clipBottom - y);
            }
        }
    }

    glDisable(GL_TEXTURE_2D);
    SGL_SetPrimitiveColor(color);
    s_aVertex[0] = (int)x << 16;
    s_aVertex[1] = (int)y << 16;
    s_aVertex[2] = ((int)x + (int)w) * 0x10000;
    s_aVertex[5] = ((int)y + (int)h) * 0x10000;
    s_aVertex[3] = s_aVertex[1];
    s_aVertex[4] = s_aVertex[2];
    s_aVertex[6] = s_aVertex[0];
    s_aVertex[7] = s_aVertex[5];
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glEnable(GL_TEXTURE_2D);
}

/* ======================================================================== */
/* String images                                                            */
/* ======================================================================== */

/* 0x00137dc4 size 588
 * A text texture that is remembered (by texture) so SGL_grpResume can render
 * it again. The width is in screen units (x scale factor). */
SGL_Texture_Text *SGL_grpCreateStringImageInRectWithCache(intptr_t width, const char *text,
                                                          intptr_t len, SGL_Font *font, int align)
{
    SGL_Texture_Text *texture = font->CreateTextTexture(g_pSGLDevice);
    uintptr_t scaledWidth = (uintptr_t)(g_pSGLDevice->m_nScaleFactor * width);

    if (len == -1) {
        SGL_LineBreakMode mode = (g_pSGLLang < 7 && ((1 << (g_pSGLLang & 0x1f)) & 0x61) != 0)
                                     ? SGL_LINEBREAK_CHAR : SGL_LINEBREAK_WORD;
        texture->SetTextInRect(text, (int)scaledWidth, 0, SGL_FONT_ENCODING_UTF8, align, mode);
    } else {
        if (len < 1) {
            if (texture != NULL)
                delete texture;
            return NULL;
        }
        char *copy = (char *)malloc((size_t)len + 1);
        memset(copy, 0, (size_t)len + 1);
        strncpy(copy, text, (size_t)len);
        SGL_LineBreakMode mode =
            (SGL_LineBreakMode)(g_pSGLLang < 7 ? s_aLineBreakMode[g_pSGLLang] : 1);
        texture->SetTextInRect(copy, (int)scaledWidth, 0, SGL_FONT_ENCODING_UTF8, align, mode);
        free(copy);
    }

    SGL_StringImageRecord *record = new SGL_StringImageRecord;
    record->nAlign = align;
    record->nLength = (size_t)len;
    record->pFont = font;
    strncpy(record->szText, text, sizeof(record->szText) - 1);  /* __strcpy_chk(.., 0x800) */
    record->szText[sizeof(record->szText) - 1] = '\0';
    record->nWidth = scaledWidth;
    record->pTexture = texture;
    s_stringImages.insert(record);  /* the original leaks `record` when the texture is known */
    return texture;
}

/* 0x00138010 size 1064
 * A text texture from the LRU cache (key: length, font size, font face, text,
 * width, align). The cache owns the texture: callers must not release it.
 * The cache holds UTF8_STRING_CACHED entries. */
SGL_Texture_Text *SGL_grpCreateStringImageInRect(int width, const char *text, intptr_t len,
                                                 SGL_Font *font, int align)
{
    CachedString *key = new CachedString;
    key->text.assign(text);
    key->pFont = font;
    key->nAlign = align;
    key->nFontSize = font->m_nSize;
    key->nWidth = width;
    key->nLength = (int)len;
    key->pTexture = NULL;

    std::set<CachedString *, CachedStringLess>::iterator found = s_cachedStrings.find(key);
    if (found != s_cachedStrings.end()) {
        CachedString *cached = *found;
        for (std::list<CachedString *>::iterator it = s_cachedStringOrder.begin();
             it != s_cachedStringOrder.end(); ++it) {
            /* QUIRK: compares with the probe, which is never in the list, so
             * a hit does not refresh the entry's LRU position. */
            if (*it == key) {
                s_cachedStringOrder.splice(s_cachedStringOrder.end(), s_cachedStringOrder, it);
                break;
            }
        }
        delete key;
        return cached->pTexture;
    }

    SGL_Texture_Text *texture = font->CreateTextTexture(g_pSGLDevice);
    width *= g_pSGLDevice->m_nScaleFactor; /* PORT: not in the original, where it is 1 */
    if (len == -1) {
        SGL_LineBreakMode mode = (g_pSGLLang < 7 && ((1 << (g_pSGLLang & 0x1f)) & 0x61) != 0)
                                     ? SGL_LINEBREAK_CHAR : SGL_LINEBREAK_WORD;
        texture->SetTextInRect(text, width, 0, SGL_FONT_ENCODING_UTF8, align, mode);
    } else {
        if (len < 1) {
            delete key;
            if (texture != NULL)
                delete texture;
            return NULL;
        }
        char *copy = (char *)malloc((size_t)len + 1);
        memset(copy, 0, (size_t)len + 1);
        strncpy(copy, text, (size_t)len);
        SGL_LineBreakMode mode =
            (SGL_LineBreakMode)(g_pSGLLang < 7 ? s_aLineBreakMode[g_pSGLLang] : 1);
        texture->SetTextInRect(copy, width, 0, SGL_FONT_ENCODING_UTF8, align, mode);
        free(copy);
    }

    key->pTexture = texture;
    if ((size_t)UTF8_STRING_CACHED < s_cachedStrings.size())
        SGL_EvictOldestCachedString();
    s_cachedStrings.insert(key);
    s_cachedStringOrder.push_back(key);
    font->Retain();
    return texture;
}

/* 0x00138438 size 8 */
void SGL_grpAppendStringImage(SGL_Texture_Text *texture, const char *text, int x, int y)
{
    texture->AppendText(text, x, y, SGL_FONT_ENCODING_UTF8);
}

/* 0x00138440 size 124 */
int SGL_grpGetStringWidth(intptr_t *font, const char *text, intptr_t len)
{
    char *copy = (char *)malloc((size_t)len + 1);
    memset(copy, 0, (size_t)len + 1);
    strncpy(copy, text, (size_t)len);
    int width = ((SGL_Font *)font)->GetStringWidth(copy, SGL_FONT_ENCODING_UTF8) / g_pSGLDevice->m_nScaleFactor;
    free(copy);
    return width + 1;
}

/* 0x001384bc size 124 */
int SGL_grpGetStringHeight(intptr_t *font, const char *text, intptr_t len)
{
    char *copy = (char *)malloc((size_t)len + 1);
    memset(copy, 0, (size_t)len + 1);
    strncpy(copy, text, (size_t)len);
    int height = ((SGL_Font *)font)->GetStringHeight(copy, SGL_FONT_ENCODING_UTF8) / g_pSGLDevice->m_nScaleFactor;
    free(copy);
    return height;
}

/* 0x00138538 size 28 */
int SGL_grpGetStringImageWidth(SGL_Texture *texture)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    return scale != 0 ? texture->m_nWidth / scale : 0;
}

/* 0x00138554 size 28 */
int SGL_grpGetStringImageHeight(SGL_Texture *texture)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    return scale != 0 ? texture->m_nHeight / scale : 0;
}

/* 0x00138570 size 264
 * Releases a texture of SGL_grpCreateStringImageInRectWithCache. */
void SGL_grpDestroyStringImageInRect(SGL_Texture_Text *texture)
{
    std::set<SGL_StringImageRecord *, SGL_StringImageRecordLess>::iterator found =
        s_stringImages.find(texture);
    if (found == s_stringImages.end())
        return;
    SGL_StringImageRecord *record = *found;
    record->pTexture->Release();
    s_stringImages.erase(found);
    delete record;
}

/* 0x00138678 size 216
 * Draws a whole string image (its full GL height) with the font context's
 * colour; align 0 left, 1 right, 2 centre on x. */
void SGL_grpDrawStringImage(void *fb, int x, int y, SGL_Texture *texture, int align)
{
    (void)fb;
    /* PORT: the image's own size is that on the screen times the scale factor, which is
     * 1 in the original */
    const int scale = g_pSGLDevice->m_nScaleFactor;
    int width = texture->m_nWidth;
    unsigned int glHeight = (unsigned int)texture->m_nGLHeight;
    const int shownWidth = width / scale;

    if (align == 2)
        s_aVertex[0] = x * 0x10000 + shownWidth * -0x8000;
    else if (align == 1)
        s_aVertex[0] = (x - shownWidth) * 0x10000;
    else if (align == 0)
        s_aVertex[0] = x << 16;
    else
        return;

    unsigned int glWidth = (unsigned int)texture->m_nGLWidth;
    s_aVertex[1] = y << 16;
    GLfixed u0 = SGL_TexCoord(0x10000, glWidth);
    GLfixed u1 = SGL_TexCoord((unsigned int)(width * 0x10000), glWidth);
    s_aVertex[4] = s_aVertex[0] + width * (0x10000 / scale);
    s_aVertex[3] = y * 0x10000 + (int)glHeight * (0x10000 / scale);
    GLfixed v0 = SGL_TexCoord(0x10000, glHeight);
    GLfixed v1 = SGL_TexCoord(glHeight << 16, glHeight);
    s_aTexCoord[0] = u0;
    s_aTexCoord[1] = v0;
    s_aTexCoord[2] = u0;
    s_aTexCoord[3] = v1;
    s_aTexCoord[4] = u1;
    s_aTexCoord[5] = v1;
    s_aTexCoord[6] = u1;
    s_aTexCoord[7] = v0;
    s_aVertex[2] = s_aVertex[0];
    s_aVertex[5] = s_aVertex[3];
    s_aVertex[6] = s_aVertex[4];
    s_aVertex[7] = s_aVertex[1];
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    glColor4x(g_FontContext.m_fxRed, g_FontContext.m_fxGreen, g_FontContext.m_fxBlue,
              SGL_FadeAlpha(g_FontContext.m_fxAlpha));
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

/* 0x00138750 size 632
 * Draws the part (sx, sy, w, h) of a string image, clipped against the
 * SGL_grpSetClip rectangle and the image. */
void SGL_grpDrawStringImageEx(void *fb, intptr_t x, intptr_t y, intptr_t sx, intptr_t sy,
                              intptr_t w, intptr_t h, SGL_Texture *texture, int align)
{
    (void)fb;
    int scale = g_pSGLDevice->m_nScaleFactor;

    if (s_nClipX >= 0 && s_nClipY >= 0) {
        int clipLeft = (int)s_nClipX;
        int clipRightI = (int)s_nClipWidth + clipLeft;
        intptr_t clipRight = clipRightI;
        if (clipRight < x)
            return;
        intptr_t right = w + x;
        if (right < clipLeft)
            return;
        int clipTop = (int)s_nClipY;
        int clipBottomI = (int)s_nClipHeight + clipTop;
        intptr_t clipBottom = clipBottomI;
        if (clipBottom < y)
            return;
        intptr_t bottom = h + y;
        if (bottom < clipTop)
            return;

        if (clipBottom < bottom && y < clipTop && x < clipLeft && clipRight < right) {
            w = (int)s_nClipWidth;
            h = (int)s_nClipHeight;
            sx += clipLeft;
            sy += clipTop;
        } else {
            if (x < clipLeft) {
                int d = clipLeft - (int)x;
                if (right < clipRight) {
                    sx += d;
                    w -= d;
                    x = clipLeft;
                } else if (clipRight < right) {
                    sx += d;
                    w = clipRight - clipLeft;
                    x = clipLeft;
                }
            } else if (clipRight < right) {
                w -= (int)right - clipRightI;
            }
            if (y < clipTop) {
                intptr_t d = (int)(clipTop - (int)y);
                sy += d;
                if (clipBottom < bottom)
                    h = clipBottom - clipTop;
                else
                    h -= d;
                y = clipTop;
            } else if (clipBottom < bottom) {
                h -= (int)bottom - clipBottomI;
            }
        }
    }

    intptr_t imageWidth = scale != 0 ? texture->m_nWidth / scale : 0;
    if (sx + w > imageWidth) {
        w = imageWidth - sx;
        if (sx > imageWidth)
            return;
    }
    intptr_t imageHeight = scale != 0 ? texture->m_nHeight / scale : 0;
    if (sy + h > imageHeight) {
        h = imageHeight - sy;
        if (sy > imageHeight)
            return;
    }

    int left = (int)x;
    int width = (int)w;
    if (align == 2)
        s_aVertex[0] = left * 0x10000 + width * -0x8000;
    else if (align == 1)
        s_aVertex[0] = (left - width) * 0x10000;
    else if (align == 0)
        s_aVertex[0] = left << 16;
    else
        return;

    int64_t glWidth = (unsigned int)texture->m_nGLWidth;
    int64_t glHeight = (unsigned int)texture->m_nGLHeight;
    s_aVertex[4] = s_aVertex[0] + width * 0x10000;
    /* PORT: times the scale factor, which is 1 in the original */
    GLfixed u0 = glWidth != 0 ? (GLfixed)(((int64_t)sx * scale << 16) / glWidth) : 0;
    GLfixed u1 = glWidth != 0 ? (GLfixed)(((int64_t)(w + sx) * scale * 0x10000) / glWidth) : 0;
    GLfixed v0 = glHeight != 0 ? (GLfixed)(((int64_t)sy * scale << 16) / glHeight) : 0;
    GLfixed v1 = glHeight != 0 ? (GLfixed)(((int64_t)(h + sy) * scale * 0x10000) / glHeight) : 0;
    s_aVertex[1] = (int)y << 16;
    s_aVertex[3] = ((int)h + (int)y) * 0x10000;
    s_aTexCoord[0] = u0;
    s_aTexCoord[1] = v0;
    s_aTexCoord[2] = u0;
    s_aTexCoord[3] = v1;
    s_aTexCoord[4] = u1;
    s_aTexCoord[5] = v1;
    s_aTexCoord[6] = u1;
    s_aTexCoord[7] = v0;
    s_aVertex[2] = s_aVertex[0];
    s_aVertex[5] = s_aVertex[3];
    s_aVertex[6] = s_aVertex[4];
    s_aVertex[7] = s_aVertex[1];
    glBindTexture(GL_TEXTURE_2D, texture->m_aName[0]);
    glColor4x(g_FontContext.m_fxRed, g_FontContext.m_fxGreen, g_FontContext.m_fxBlue,
              SGL_FadeAlpha(g_FontContext.m_fxAlpha));
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

/* 0x001389c8 size 20 */
void SGL_grpDrawString(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len)
{
    SGL_grpDrawStringWithFont(fb, x, y, text, len, g_pSGLFont, 0);
}

/* 0x001389dc size 20 */
void SGL_grpDrawStringWithSystemFont(void *fb, intptr_t x, intptr_t y, const char *text,
                                     intptr_t len, int align)
{
    SGL_grpDrawStringWithFont(fb, x, y, text, len, g_pSGLFont, align);
}

/* 0x001389f0 size 260 */
void SGL_grpDrawStringWithFont(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len,
                               SGL_Font *font, int align)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    int textWidth = font->GetStringWidth(text, SGL_FONT_ENCODING_UTF8);
    int width = scale != 0 ? textWidth / scale : 0;
    if (textWidth != width * scale)
        width++;

    SGL_Texture_Text *texture = SGL_grpCreateStringImageInRect(width + 10, text, len, font, align);
    if (texture == NULL)
        return;
    scale = g_pSGLDevice->m_nScaleFactor;
    int imageWidth = scale != 0 ? texture->m_nWidth / scale : 0;
    int imageHeight = scale != 0 ? texture->m_nHeight / scale : 0;
    SGL_grpDrawStringImageEx(fb, x, y, 0, 0, imageWidth, imageHeight, texture, align);
    /* a no-op: the image belongs to the LRU cache, not to the resume list */
    SGL_grpDestroyStringImageInRect(texture);
}

/* 0x00138af4 size 208 (rounded up to whole screen units) */
int SGL_grpGetStringWidthWithFont(SGL_Font *font, const char *text, intptr_t len)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    int textWidth;

    if (len == -1) {
        textWidth = font->GetStringWidth(text, SGL_FONT_ENCODING_UTF8);
    } else {
        if (len < 1)
            return -1;
        char *copy = (char *)malloc((size_t)len + 1);
        memset(copy, 0, (size_t)len + 1);
        strncpy(copy, text, (size_t)len);
        textWidth = font->GetStringWidth(copy, SGL_FONT_ENCODING_UTF8);
        free(copy);
    }
    int width = scale != 0 ? textWidth / scale : 0;
    if (textWidth != width * scale)
        width++;
    return width;
}

/* 0x00138bc4 size 196 */
void SGL_grpDrawStringWithFont2(void *fb, intptr_t x, intptr_t y, const char *text, intptr_t len,
                                SGL_Font *font, int align)
{
    SGL_Texture_Text *texture =
        SGL_grpCreateStringImageInRect(0x200, text, (int)strlen(text), font, align);
    if (texture == NULL)
        return;
    int width = SGL_grpGetStringWidthWithFont(font, text, len);
    int height = SGL_grpGetStringHeightWithFont(font, text, len);
    SGL_grpDrawStringImageEx(fb, x, y, 0, 0, width, height, texture, align);
}

/* 0x00138c88 size 188 */
int SGL_grpGetStringHeightWithFont(SGL_Font *font, const char *text, intptr_t len)
{
    int textHeight;

    if (len == -1) {
        textHeight = font->GetStringHeight(text, SGL_FONT_ENCODING_UTF8);
    } else {
        if (len < 1)
            return -1;
        char *copy = (char *)malloc((size_t)len + 1);
        memset(copy, 0, (size_t)len + 1);
        strncpy(copy, text, (size_t)len);
        textHeight = font->GetStringHeight(copy, SGL_FONT_ENCODING_UTF8);
        free(copy);
    }
    int scale = g_pSGLDevice->m_nScaleFactor;
    return scale != 0 ? textHeight / scale : 0;
}

/* 0x00138d44 size 228 (SGL_grpDrawStringImage(fb, x, y, image, 0) inlined) */
void SGL_grpDrawStringInRect(void *fb, int x, int y, int width, const char *text, intptr_t len)
{
    SGL_Texture_Text *texture = SGL_grpCreateStringImageInRect(width, text, len, g_pSGLFont, 0);
    if (texture == NULL)
        return;
    SGL_grpDrawStringImage(fb, x, y, texture, 0);
}

/* 0x00138e28 size 112 */
void SGL_grpDrawStringInRectWithSystemFont(void *fb, intptr_t x, intptr_t y, int width,
                                           const char *text, intptr_t len, int align,
                                           int drawAlign)
{
    SGL_Texture_Text *texture = SGL_grpCreateStringImageInRect(width, text, len, g_pSGLFont, align);
    if (texture == NULL)
        return;
    SGL_grpDrawStringImage(fb, (int)x, (int)y, texture, drawAlign);
}

/* 0x00138e98 size 104 */
void SGL_grpDrawStringInRectWithFont(void *fb, intptr_t x, intptr_t y, int width,
                                     const char *text, intptr_t len, SGL_Font *font, int align,
                                     int drawAlign)
{
    SGL_Texture_Text *texture = SGL_grpCreateStringImageInRect(width, text, len, font, align);
    if (texture == NULL)
        return;
    SGL_grpDrawStringImage(fb, (int)x, (int)y, texture, drawAlign);
}

/* 0x00138f00 size 208 */
void SGL_grpDrawStringInRectWithFontEx(void *fb, intptr_t x, intptr_t y, int width,
                                       const char *text, intptr_t len, SGL_Font *font, int align)
{
    SGL_Texture_Text *texture = SGL_grpCreateStringImageInRect(width, text, len, font, align);
    if (texture == NULL)
        return;
    int textWidth = SGL_grpGetStringWidthWithFont(font, text, (intptr_t)strlen(text));
    int textHeight = SGL_grpGetStringHeightWithFont(font, text, (intptr_t)strlen(text));
    SGL_grpDrawStringImageEx(fb, x, y, 0, 0, textWidth, textHeight, texture, align);
}

/* ======================================================================== */
/* Fonts                                                                    */
/* ======================================================================== */

/* 0x00138fd0 size 308 */
SGL_Font *SGL_grpCreateFont(const char *faceName, int size)
{
    SGL_Device *device = g_pSGLDevice;
    return device->CreateFont(std::string(faceName), g_pSGLDevice->m_nScaleFactor * size);
}

/* 0x00139130 size 64 */
SGL_Texture_Text *SGL_grpCreateFontTexture(SGL_Font *font)
{
    font->Retain();
    return font->CreateTextTexture(g_pSGLDevice);
}

/* 0x00139170 size 12 */
void SGL_grpDestroyFont(SGL_Font *font)
{
    font->Release();
}

/* 0x0013917c size 304
 * Releases a text texture of the resume list and its font reference. */
void SGL_grpDestroyFontTexture(SGL_Texture_Text *texture)
{
    std::set<SGL_StringImageRecord *, SGL_StringImageRecordLess>::iterator found =
        s_stringImages.find(texture);
    if (found == s_stringImages.end())
        return;
    SGL_StringImageRecord *record = *found;
    if (record->pTexture->GetFont() != NULL)
        record->pTexture->GetFont()->Release();
    record->pTexture->Release();
    s_stringImages.erase(found);
    delete record;
}

/* 0x001392ac size 52 */
void SGL_grpSetClip(int x, int y, int w, int h)
{
    s_nClipX = x;
    s_nClipY = y;
    s_nClipWidth = w;
    s_nClipHeight = h;
}

/* 0x001392e0 size 28 */
void SGL_grpFontColor(int r, int g, int b)
{
    g_FontContext.SetColor(r, g, b);
}

/* 0x001392fc size 20 */
void SGL_grpFontAlpha(int alpha)
{
    g_FontContext.SetAlpha(alpha);
}

/* 0x00139310 size 40
 * Width (high 16 bits) and height (low 16 bits) in screen units. */
void SGL_GetStringSize(SGL_Texture *texture, unsigned int *packedSize)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    int width = scale != 0 ? texture->m_nWidth / scale : 0;
    unsigned int height = scale != 0 ? (unsigned int)(texture->m_nHeight / scale) : 0;
    *packedSize = (height & 0xffff) | (unsigned int)(width << 16);
}

/* 0x00139338 size 224 */
int SGL_grpGetStringWidthWithSystemFont(const char *text, intptr_t len)
{
    int scale;
    int width;

    if (len == -1) {
        width = g_pSGLFont->GetStringWidth(text, SGL_FONT_ENCODING_UTF8);
        scale = g_pSGLDevice->m_nScaleFactor;
        return scale != 0 ? width / scale : 0;
    }
    if (len < 1)
        return -1;
    char *copy = (char *)malloc((size_t)len + 1);
    memset(copy, 0, (size_t)len + 1);
    strncpy(copy, text, (size_t)len);
    width = g_pSGLFont->GetStringWidth(copy, SGL_FONT_ENCODING_UTF8);
    scale = g_pSGLDevice->m_nScaleFactor;
    free(copy);
    return scale != 0 ? width / scale : 0;
}

/* 0x00139418 size 280 */
int SGL_grpGetStringWidthInRectWithFont(SGL_Font *font, const char *text, intptr_t len, int width)
{
    int scale = g_pSGLDevice->m_nScaleFactor;
    SGL_LineBreakMode mode = (g_pSGLLang != 0 && g_pSGLLang != 5 && g_pSGLLang != 6)
                                 ? SGL_LINEBREAK_WORD : SGL_LINEBREAK_CHAR;
    int textWidth;

    if (len == -1) {
        textWidth = font->GetStringWidthInRect(text, width, SGL_FONT_ENCODING_UTF8, mode);
    } else {
        if (len < 1)
            return -1;
        char *copy = (char *)malloc((size_t)len + 1);
        memset(copy, 0, (size_t)len + 1);
        strncpy(copy, text, (size_t)len);
        textWidth = font->GetStringWidthInRect(copy, width, SGL_FONT_ENCODING_UTF8, mode);
        free(copy);
    }
    int result = scale != 0 ? textWidth / scale : 0;
    if (textWidth != result * scale)
        result++;
    return result;
}
