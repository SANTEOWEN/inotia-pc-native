/* CSOGL.c - OpenGL ES backend of the CS_grp* table (0x233e34..0x237ca4) and
 * the __util* helpers it uses. See csogl.h: the shipped game never selects
 * this backend (renderer type 0), so the drawing and image-upload routines
 * are left INOTIA_TODO; the bookkeeping around them is ported.
 *
 * Frame buffers and images are handles from the allocator triple given to
 * CSOGL_grpInitialize (default CS_knlCalloc, CS_knlFree, CS_GETDPTR). Like the
 * original, frame-buffer handles are used directly as pointers.
 */
#include "csogl.h"
#include "csfb.h"
#include "image_decode.h"
#include "pact.h"
#include "sgl_extern.h"
#include "../todo.h"

#include <string.h>

typedef void *(*CSOGL_ALLOC_FN)(size_t size);
typedef void  (*CSOGL_FREE_FN)(void *handle);
typedef void *(*CSOGL_GETPTR_FN)(void *handle);

intptr_t __mainFrameBuffer;          /* 0x330c20 */
intptr_t g_renderArea[4];            /* 0x330bc0 */
intptr_t TEXT_MAX_WIDTH_CANVAS;      /* 0x330c30 */
intptr_t gScaleShiftFactor;          /* 0x330c48 */

static CSOGL_ALLOC_FN  s_pfnAlloc;   /* 0x330c60 */
static CSOGL_FREE_FN   s_pfnFree;    /* 0x330c68 */
static CSOGL_GETPTR_FN s_pfnGetPtr;  /* 0x330c70 */

/* font size codes 1..3 -> pixel height (0xc4c30 as 8-byte, 0xc4c48 as 4-byte) */
static const int s_fontHeights[3] = { 18, 12, 24 };

static void sub_free(intptr_t handle)
{
    if (s_pfnFree != NULL)
        s_pfnFree((void *)handle);
    else
        CS_knlFree((void *)handle);
}

static void *sub_getptr(intptr_t handle)
{
    return s_pfnGetPtr != NULL ? s_pfnGetPtr((void *)handle) : CS_GETDPTR((void *)handle);
}

/* 0x233e34 size 784 */
void CSOGL_grpInitialize(intptr_t *fb_size, intptr_t *screen_size, intptr_t a, intptr_t b,
                         intptr_t c, intptr_t d)
{
    const intptr_t *alloc = (const intptr_t *)a;

    (void)screen_size; (void)b; (void)c; (void)d;
    s_pfnGetPtr = (CSOGL_GETPTR_FN)CS_GETDPTR;
    TEXT_MAX_WIDTH_CANVAS = fb_size[0];
    s_pfnFree = (CSOGL_FREE_FN)CS_knlFree;
    s_pfnAlloc = (CSOGL_ALLOC_FN)CS_knlCalloc;
    if (alloc != NULL) {
        if (alloc[0] != 0) s_pfnAlloc = (CSOGL_ALLOC_FN)alloc[0];
        if (alloc[1] != 0) s_pfnFree = (CSOGL_FREE_FN)alloc[1];
        if (alloc[2] != 0) s_pfnGetPtr = (CSOGL_GETPTR_FN)alloc[2];
    }
    /* the rest centres the viewport (__DEVICE_X/Y as CSFB_grpInitialize),
     * runs pactInitialize, the projection, and creates __mainFrameBuffer */
    INOTIA_TODO("CSOGL_grpInitialize");
}

/* 0x2341e8 size 316 */
void CSOGL_grpSetDeviceParam(intptr_t key, intptr_t *value)
{
    (void)key; (void)value;
    INOTIA_TODO("CSOGL_grpSetDeviceParam");
}

/* 0x234324 size 184 */
void CSOGL_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h)
{
    int rect[4] = { (int)x, (int)y, (int)x + (int)w, (int)y + (int)h };
    int screen[4];

    __utilGetRectOrigin2Screen(rect, screen);
    g_renderArea[0] = x;
    g_renderArea[1] = y;
    g_renderArea[2] = w;
    g_renderArea[3] = h;
    pactViewport(screen[0], __DEVICE_HEIGHT - screen[3], screen[2] - screen[0],
                 screen[3] - screen[1]);
}

/* 0x2343dc size 40 */
void CSOGL_grpUninitialize(void)
{
    sub_free(__mainFrameBuffer);
    pactFinalize();
}

/* 0x234678 size 24 */
void CSOGL_grpGetDeviceRenderArea(intptr_t *area)
{
    if (area != NULL)
        memcpy(area, g_renderArea, sizeof(g_renderArea));
}

/* 0x234690 size 16 */
intptr_t CSOGL_grpGetScreenFrameBuffer(intptr_t which)
{
    (void)which;
    return __mainFrameBuffer;
}

/* 0x2346a0 size 724 */
intptr_t CSOGL_grpCreateOffScreenFrameBuffer(intptr_t w, intptr_t h)
{
    (void)w; (void)h;
    INOTIA_TODO("CSOGL_grpCreateOffScreenFrameBuffer");
    return 0;
}

/* 0x234b54 size 60 */
void CSOGL_grpDestroyOffScreenFrameBuffer(intptr_t fb)
{
    CSOGL_FRAMEBUFFER *f = (CSOGL_FRAMEBUFFER *)fb;
    GLuint name;

    if (fb == 0)
        return;
    name = (GLuint)f->nTextureID;
    pactDeleteTextures(1, &name);
    sub_free(fb);
}

/* 0x234b90 size 96 - same layout as CSFB_CONTEXT, other defaults */
void CSOGL_grpInitContext(void *context)
{
    CSFB_CONTEXT *ctx = (CSFB_CONTEXT *)context;

    memset(ctx, 0, 0x60);
    ctx->nClipLeft = -1;
    ctx->nClipTop = -1;
    ctx->nClipRight = 0x7fffffff;
    ctx->nClipBottom = 0x7fffffff;
    ctx->nParam1 = 0xffffff;
    ctx->nParam2 = -1;
    ctx->nColor = -1;
    ctx->nAlpha = 0xff;
    ctx->nParam6Pad = -1;
    ctx->nParam7 = 2;
    ctx->nParam14 = 100;
    ctx->nPad5c = 100;
    pactDisable(GL_SCISSOR_TEST);
    pactBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* 0x234bf0 size 16 */
uintptr_t CSOGL_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b)
{
    return ((uintptr_t)r << 16) | ((uintptr_t)g << 8) | (uintptr_t)b;
}

/* 0x234c00 size 380 */
void CSOGL_grpSetContext(void *context, intptr_t key, void *value)
{
    (void)context; (void)key; (void)value;
    INOTIA_TODO("CSOGL_grpSetContext");
}

/* 0x234d7c size 208 */
void CSOGL_grpGetContext(void *context, intptr_t key, void *value)
{
    const CSFB_CONTEXT *ctx = (const CSFB_CONTEXT *)context;
    intptr_t *out = (intptr_t *)value;

    switch (key) {
    case 0:    memcpy(value, &ctx->nClipLeft, 32); break;
    case 1:    *out = ctx->nParam1; break;
    case 2:    *out = ctx->nParam2; break;
    case 3:    *out = ctx->nColor; break;
    case 4:    *out = ctx->nAlpha; break;
    case 6:    *out = ctx->nParam6; break;
    case 7:    *out = ctx->nParam7; break;
    case 8:    *out = ctx->nParam8; break;
    case 10:   out[0] = ctx->nTranslateX; out[1] = ctx->nTranslateY; break;
    case 0x10: *out = ctx->nScaleX; break;
    case 0x11: out[0] = ctx->nScaleY; out[1] = ctx->nParam12; break;
    case 0x12: *out = ctx->nParam13; break;
    case 0x13: out[0] = ctx->nParam14; out[1] = ctx->nPad5c; break;
    default:   break;
    }
}

/* 0x234e4c size 28 */
void CSOGL_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b)
{
    *b = pixel & 0xff;
    *g = (pixel >> 8) & 0xff;
    *r = (pixel >> 16) & 0xff;
}

/* 0x234e68 size 20 */
uintptr_t CSOGL_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a)
{
    return ((uintptr_t)r << 24) | ((uintptr_t)g << 16) | ((uintptr_t)b << 8) | (uintptr_t)a;
}

/* 0x234e7c size 8 */
intptr_t CSOGL_grpGetImageFrameBuffer(void *image)
{
    return *(intptr_t *)image;
}

/* 0x234e84 size 4 - (sic) returns the frame buffer id */
void *CSOGL_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb)
{
    return (void *)CS_GRP_GET_FRAME_BUFFER_ID(fb);
}

/* 0x234e88 size 8 */
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb)
{
    return ((CSOGL_FRAMEBUFFER *)fb)->nWidth;
}

/* 0x234e90 size 8 */
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb)
{
    return ((CSOGL_FRAMEBUFFER *)fb)->nHeight;
}

/* 0x234e98 size 8 */
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb)
{
    return ((CSOGL_FRAMEBUFFER *)fb)->nBytesPerLine;
}

/* 0x234ea0 size 8 */
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb)
{
    return ((CSOGL_FRAMEBUFFER *)fb)->nBitsPerPixel;
}

/* 0x234ea8 size 8 */
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_ID(intptr_t fb)
{
    return ((CSOGL_FRAMEBUFFER *)fb)->nTextureID;
}

/* 0x234eb0 size 680 */
void CSOGL_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)ctx;
    INOTIA_TODO("CSOGL_grpFillRect");
}

/* 0x235224 size 184 */
void CSOGL_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    intptr_t right;

    if (w < 2 || h < 2)
        return;
    right = x + w;
    CSOGL_grpDrawLine(fb, x + 1, y, right - 1, y, ctx);
    CSOGL_grpDrawLine(fb, x + 1, y + h, right - 1, y + h, ctx);
    CSOGL_grpDrawLine(fb, x, y, x, y + h, ctx);
    CSOGL_grpDrawLine(fb, right, y, right, y + h, ctx);
}

/* 0x2352dc size 660 */
void CSOGL_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2,
                       void *ctx)
{
    (void)fb; (void)x1; (void)y1; (void)x2; (void)y2; (void)ctx;
    INOTIA_TODO("CSOGL_grpDrawLine");
}

/* 0x235570 size 628 */
void CSOGL_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)ctx;
    INOTIA_TODO("CSOGL_grpPutPixel");
}

/* 0x2357e4 size 172 - closing edge first, then the others back to front */
void CSOGL_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    if (n < 3)
        return;
    CSOGL_grpDrawLine(fb, xs[n - 1], ys[n - 1], xs[0], ys[0], ctx);
    for (intptr_t i = n - 1; i > 0; i--)
        CSOGL_grpDrawLine(fb, xs[i - 1], ys[i - 1], xs[i], ys[i], ctx);
}

/* 0x235890 size 760 */
void CSOGL_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    (void)fb; (void)xs; (void)ys; (void)n; (void)ctx;
    INOTIA_TODO("CSOGL_grpFillPolygon");
}

/* 0x235b88 size 8 */
intptr_t CSOGL_grpCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len)
{
    return __utilCreateImage(image_out, data, off, len, 0);
}

/* 0x235e08 size 4 */
intptr_t CSOGL_grpCreateImageEx(intptr_t *image_out, const void *data, intptr_t off,
                                intptr_t len, intptr_t flags)
{
    return __utilCreateImage(image_out, data, off, len, flags);
}

/* 0x235e0c size 4 - the original passes its fifth register (BaseDirectoryType)
 * through unset; 0 here */
intptr_t CSOGL_grpCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a,
                                          intptr_t b)
{
    return __utilCreateImageWithFilename(image_out, name, a, b, 0);
}

/* 0x2361b8 size 8 */
intptr_t CSOGL_grpCreateMask(intptr_t *mask_out, const void *data, intptr_t off, intptr_t len)
{
    return __utilCreateImage(mask_out, data, off, len, 1);
}

/* 0x2361c0 size 28 */
intptr_t CSOGL_grpCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w,
                                        intptr_t h, intptr_t fmt)
{
    __utilCreateImageFromMemory(image_out, pixels, w, h, fmt, 0);
    return 1;
}

/* 0x236334 size 28 */
intptr_t CSOGL_grpCreateMaskFromMemory(intptr_t *mask_out, const void *pixels, intptr_t w,
                                       intptr_t h, intptr_t fmt)
{
    __utilCreateImageFromMemory(mask_out, pixels, w, h, fmt, 1);
    return 1;
}

/* 0x236350 size 128 */
void CSOGL_grpDestroyImage(intptr_t image)
{
    intptr_t *img;

    if (image == 0)
        return;
    img = (intptr_t *)sub_getptr(image);
    if (img[0] != 0) {
        CSOGL_FRAMEBUFFER *fb = (CSOGL_FRAMEBUFFER *)sub_getptr(img[0]);
        GLuint name = (GLuint)fb->nTextureID;

        pactDeleteTextures(1, &name);
        sub_free(img[0]);
        memset(img, 0, 9 * sizeof(intptr_t));
    }
    sub_free(image);
}

/* 0x2363d0 size 1352 */
void CSOGL_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h,
                              intptr_t src, intptr_t sx, intptr_t sy, void *ctx)
{
    (void)dst; (void)dx; (void)dy; (void)w; (void)h; (void)src; (void)sx; (void)sy; (void)ctx;
    INOTIA_TODO("CSOGL_grpCopyFrameBuffer");
}

/* 0x236918 size 1140 */
void CSOGL_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t sx,
                        intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)image; (void)sx; (void)sy; (void)w; (void)h; (void)ctx;
    INOTIA_TODO("CSOGL_grpDrawImage");
}

/* 0x236d8c size 4 */
void CSOGL_grpBegin(void)
{
    pact2DBegin();
}

/* 0x236d90 size 4 */
void CSOGL_grpEnd(void)
{
    pact2DEnd();
}

/* 0x236d94 size 1472 */
void CSOGL_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image,
                                intptr_t mask, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h,
                                void *ctx)
{
    (void)fb; (void)x; (void)y; (void)image; (void)mask; (void)sx; (void)sy; (void)w; (void)h;
    (void)ctx;
    INOTIA_TODO("CSOGL_grpDrawImageWithMask");
}

/* 0x237354 size 56 - font = style << 16 | size code */
uintptr_t CSOGL_grpGetFont(intptr_t face, uintptr_t size, intptr_t style)
{
    uintptr_t s = (uintptr_t)style << 16;

    (void)face;
    if (size == 16)
        return s | 3;
    if (size == 8)
        return s | 2;
    if (size == 0)
        return s | 1;
    if (size & 0xff00)
        return s | size;
    return 0;
}

static int sub_font_pixel_height(uintptr_t font)
{
    unsigned code = ((unsigned)font - 1) & 0xffff;

    if (code < 3)
        return s_fontHeights[code];
    return (font & 0xff00) ? (int)(font & 0xff) : 18;
}

/* 0x23738c size 56 */
uintptr_t CSOGL_grpGetFontHeight(uintptr_t font)
{
    return (uintptr_t)sub_font_pixel_height(font);
}

/* 0x2373c4 size 4 */
void CSOGL_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len,
                         void *ctx)
{
    __utilDrawString(fb, x, y, s, len, ctx);
}

/* 0x2378e8 size 184 - __utilGetStringWidth inlined */
intptr_t CSOGL_grpGetStringWidth(uintptr_t font, const char *s, size_t len)
{
    return __utilGetStringWidth(font, s, len);
}

/* 0x237a58 size 4 */
void CSOGL_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len,
                               void *ctx)
{
    __utilDrawString(fb, x, y, s, len, ctx);
}

/* 0x237a5c size 184 - same body as CSOGL_grpGetStringWidth */
intptr_t CSOGL_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len)
{
    return __utilGetStringWidth(font, s, len);
}

/* 0x237b14 size 16 */
void CSOGL_grpSetClipping(void *ctx)
{
    if (ctx != NULL)
        __utilSetClipping(&((CSFB_CONTEXT *)ctx)->nClipLeft);
}

/* 0x237b24 size 120 - the original takes (out, data handle, size, arg3, arg4)
 * and is __utilCreateTextureDataFromSelfDecoder; cs_grp.h gives this slot
 * three arguments, so the call cannot be forwarded faithfully. */
intptr_t CSOGL_grpCreateTextureDataFromSelfDecoder(const void *data, intptr_t len, void *out)
{
    (void)data; (void)len; (void)out;
    INOTIA_TODO("CSOGL_grpCreateTextureDataFromSelfDecoder");
    return 1;
}

/* 0x237c14 size 4 */
void CSOGL_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h)
{
    (void)which; (void)fb; (void)x; (void)y; (void)w; (void)h;
    jRequestRender();
}

/* 0x237c18 size 4 */
void CSOGL_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h,
                       intptr_t sx, intptr_t sy, void *ctx)
{
    (void)fb; (void)dx; (void)dy; (void)w; (void)h; (void)sx; (void)sy; (void)ctx;
}

/* 0x237c1c size 104 */
intptr_t CSOGL_grpGetDisplayInfo(intptr_t which, void *info)
{
    int *out = (int *)info;
    int bpp = (int)CS_GRP_GET_FRAME_BUFFER_BPP(__mainFrameBuffer);

    (void)which;
    out[0] = bpp;
    out[1] = bpp;
    out[2] = (int)CS_GRP_GET_FRAME_BUFFER_WIDTH(__mainFrameBuffer);
    out[3] = (int)CS_GRP_GET_FRAME_BUFFER_HEIGHT(__mainFrameBuffer);
    out[4] = (int)CS_GRP_GET_FRAME_BUFFER_BPL(__mainFrameBuffer);
    out[5] = 1;
    return 1;
}

/* 0x237c84 size 8 */
intptr_t CSOGL_grpGetImageProperty(intptr_t image, intptr_t prop)
{
    (void)image; (void)prop;
    return 0;
}

/* 0x237c8c..0x237ca0: empty in the original */
/* 0x237c8c size 4 */
void CSOGL_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)r; (void)ctx;
}

/* 0x237c90 size 4 */
void CSOGL_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry,
                          void *ctx)
{
    (void)fb; (void)x; (void)y; (void)rx; (void)ry; (void)ctx;
}

/* 0x237c94 size 4 */
void CSOGL_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                            intptr_t aw, intptr_t ah, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)aw; (void)ah; (void)ctx;
}

/* 0x237c98 size 4 */
void CSOGL_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)r; (void)ctx;
}

/* 0x237c9c size 4 */
void CSOGL_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry,
                          void *ctx)
{
    (void)fb; (void)x; (void)y; (void)rx; (void)ry; (void)ctx;
}

/* 0x237ca0 size 4 */
void CSOGL_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                            intptr_t aw, intptr_t ah, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)aw; (void)ah; (void)ctx;
}

/* ---- __util* helpers ---- */

/* 0x234404 size 628 */
void __utilGetRectOrigin2Screen(const int *rect, int *out)
{
    memcpy(out, rect, 4 * sizeof(int));
    INOTIA_TODO("__utilGetRectOrigin2Screen");
}

/* 0x234974 size 420 */
void __utilGetPtOrigin2Screen(const int *pt, int *out)
{
    memcpy(out, pt, 2 * sizeof(int));
    INOTIA_TODO("__utilGetPtOrigin2Screen");
}

/* 0x238410 size 216 */
void __utilGetPtScreen2Origin(const int *pt, int *out)
{
    memcpy(out, pt, 2 * sizeof(int));
    INOTIA_TODO("__utilGetPtScreen2Origin");
}

/* 0x235158 size 180 - clip is left, top, right, bottom; left -1 = none */
void __utilSetClipping(const int *clip)
{
    int screen[4];

    if (clip[0] == -1) {
        if (pactIsEnabled(GL_SCISSOR_TEST))
            pactDisable(GL_SCISSOR_TEST);
        return;
    }
    __utilGetRectOrigin2Screen(clip, screen);
    pactEnable(GL_SCISSOR_TEST);
    pactScissor(screen[0], (int)__DEVICE_HEIGHT - screen[3], screen[2] - screen[0],
                screen[3] - screen[1]);
}

/* 0x23520c size 24 */
void __utilResetClipping(const int *clip)
{
    if (clip[0] != -1)
        pactDisable(GL_SCISSOR_TEST);
}

/* 0x235b90 size 632 */
intptr_t __utilCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len,
                           intptr_t isMask)
{
    (void)image_out; (void)data; (void)off; (void)len; (void)isMask;
    INOTIA_TODO("__utilCreateImage");
    return 0;
}

/* 0x235e10 size 936 */
intptr_t __utilCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a,
                                       intptr_t b, intptr_t baseDir)
{
    (void)image_out; (void)name; (void)a; (void)b; (void)baseDir;
    INOTIA_TODO("__utilCreateImageWithFilename");
    return 0;
}

/* 0x2361dc size 344 */
intptr_t __utilCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w,
                                     intptr_t h, intptr_t fmt, int isMask)
{
    (void)image_out; (void)pixels; (void)w; (void)h; (void)fmt; (void)isMask;
    INOTIA_TODO("__utilCreateImageFromMemory");
    return 0;
}

/* 0x2373c8 size 1312 */
void __utilDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)s; (void)len; (void)ctx;
    INOTIA_TODO("__utilDrawString");
}

/* 0x2379a0 size 184 */
intptr_t __utilGetStringWidth(uintptr_t font, const char *s, size_t len)
{
    unsigned code = ((unsigned)font - 1) & 0xff;
    int size;
    intptr_t w;

    if (len == (size_t)-1)
        len = strlen(s);
    if (code < 3)
        size = s_fontHeights[code];
    else
        size = (font & 0xff00) ? (int)(font & 0xff) : 18;
    w = jGetStringWidth(s, (int)len, size << (gScaleShiftFactor & 0x1f),
                        (int)((intptr_t)font >> 16));
    w >>= gScaleShiftFactor & 0x3f;
    if ((int)w > TEXT_MAX_WIDTH_CANVAS)
        w = TEXT_MAX_WIDTH_CANVAS;
    return (int)w;
}

/* 0x237b9c size 120 */
intptr_t __utilCreateTextureDataFromSelfDecoder(void *out, intptr_t data, int size, int arg3,
                                                int arg4)
{
    DecodeImage4GL((IMAGE4GL *)out, (const unsigned char *)sub_getptr(data), size, arg3, arg4);
    sub_free(data);
    return 1;
}

/* 0x23804c size 964 */
intptr_t __utilCreateTextureDataFromMemory(void *out, const void *data, intptr_t size)
{
    (void)out; (void)data; (void)size;
    INOTIA_TODO("__utilCreateTextureDataFromMemory");
    return 0;
}

/* 0x237ca4 size 868 */
void drawTexture(void)
{
    INOTIA_TODO("drawTexture");
}
