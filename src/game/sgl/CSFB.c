/* CSFB.c - "CS frame buffer": the software backend of the CS_grp* table
 * (renderer types 0 and 1, 0x2580f0..0x262010).
 *
 * InitializeApp installs these functions in the __CS_grp table and calls
 * CS_grpInitialize; startClet then replaces the frame-buffer slots with the
 * SGL_* ones (SGL_grpInitialize). What stays in use from here is the context
 * block (CS_grpInitContext/SetContext/GetContext) and the drawing entry points
 * the error screen (ERR_*) calls.
 *
 * A frame buffer or image is a handle passed through the allocator triple
 * (alloc, free, get-pointer) given to CSFB_grpInitialize; by default
 * CS_knlCalloc, CS_knlFree and CS_GETDPTR.
 *
 * The pixel work goes through a table of format-specific routines
 * (0x2585c8..0x25f30c, unnamed in the binary) chosen by CSFB_grpInitialize.
 * Only the two colour conversions of the 16-bit set are ported; the drawing
 * routines are INOTIA_TODO.
 */
#include "csfb.h"
#include "image_decode.h"
#include "rendercore.h"
#include "sgl_extern.h"
#include "../todo.h"

#include <string.h>

typedef void *(*CSFB_ALLOC_FUNC)(size_t size);
typedef void (*CSFB_FREE_FUNC)(void *handle);
typedef void *(*CSFB_GETPTR_FUNC)(void *handle);

intptr_t __DEVICE_X;          /* 0x330be0: viewport offset in the device surface */
intptr_t __DEVICE_Y;          /* 0x330be8 */
intptr_t __VIEWPORT_WIDTH;    /* 0x330bf0 */
intptr_t __VIEWPORT_HEIGHT;   /* 0x330bf8 */
intptr_t __ORIGIN_WIDTH;      /* 0x330c00: the game's frame buffer size */
intptr_t __ORIGIN_HEIGHT;     /* 0x330c08 */
intptr_t __DEVICE_HEIGHT;     /* 0x330c10 */
intptr_t __viewType;          /* 0x330c18: bit 0 = rotated */

static intptr_t         s_bExternalBuffer;   /* 0x3382e0: caller owns the screen pixels */
static CSFB_ALLOC_FUNC  s_pfnAlloc;          /* 0x3382e8 */
static CSFB_FREE_FUNC   s_pfnFree;           /* 0x3382f0 */
static CSFB_GETPTR_FUNC s_pfnGetPtr;         /* 0x3382f8 */
static intptr_t         s_nBitsPerPixel;     /* 0x338300 */
static intptr_t         s_hScreen;           /* 0x338308 */
static intptr_t         s_nScreenWidth;      /* 0x338310 */
static intptr_t         s_nScreenHeight;     /* 0x338318 */
static void            *s_pLineBuffer;       /* 0x338320: one screen line */
static void            *s_pScratch;          /* 0x338328: 1 KB */
static void            *s_pSpanStart;        /* 0x338330: polygon spans, 2 bytes per row */
static void            *s_pSpanEnd;          /* 0x338338 */
static void            *s_pColumnBuffer;     /* 0x338340: 2 bytes per column */

#define CSFB_FB(handle) ((CSFB_FRAMEBUFFER *)s_pfnGetPtr((void *)(handle)))
#define CSFB_IMG(handle) ((CSFB_IMAGE *)s_pfnGetPtr((void *)(handle)))

/* 0x0025bf04: 16-bit format, pixel -> 8-bit components */
static void sub_25bf04(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b)
{
    *r = (pixel >> 8) & 0xf8;
    *g = (pixel >> 3) & 0xfc;
    *b = (pixel & 0x1f) << 3;
}

/* 0x0025bf2c: 16-bit format, 8-bit components -> RGB565 */
static uintptr_t sub_25bf2c(intptr_t r, intptr_t g, intptr_t b)
{
    return (uintptr_t)(((r << 8) & 0xf800) | (((g >> 2) & 0x3f) << 5) | (b >> 3));
}

/* Centres `inner` in `outer`: half the difference, 0 when it does not fit. */
static intptr_t CSFB_CenterOffset(intptr_t outer, intptr_t inner)
{
    intptr_t d = outer - inner;
    if (d == 0 || outer < inner)
        return 0;
    return d / 2;
}

/* 0x002580f0 size 1240
 * originSize: the game's frame buffer {w, h}; screenSize: the device surface
 * {w, h}; allocators: optional {alloc, free, get-pointer}; pixels: an
 * external screen buffer (owned by the caller) or 0; bpp32: 0 for RGB565,
 * 1..5 for one of the 32-bit layouts; viewType: bit 0 = rotated by 90. */
void CSFB_grpInitialize(intptr_t *originSize, intptr_t *screenSize, intptr_t allocators,
                        intptr_t pixels, intptr_t bpp32, intptr_t viewType)
{
    const intptr_t *alloc = (const intptr_t *)allocators;
    CSFB_FRAMEBUFFER *screen;
    intptr_t deviceWidth;

    s_pfnGetPtr = (CSFB_GETPTR_FUNC)CS_GETDPTR;
    s_pfnFree = (CSFB_FREE_FUNC)CS_knlFree;
    s_pfnAlloc = (CSFB_ALLOC_FUNC)CS_knlCalloc;
    s_bExternalBuffer = pixels != 0;
    if (alloc != NULL) {
        if (alloc[0] != 0)
            s_pfnAlloc = (CSFB_ALLOC_FUNC)alloc[0];
        if (alloc[1] != 0)
            s_pfnFree = (CSFB_FREE_FUNC)alloc[1];
        if (alloc[2] != 0)
            s_pfnGetPtr = (CSFB_GETPTR_FUNC)alloc[2];
    }
    s_nBitsPerPixel = bpp32 != 0 ? 32 : 16;

    deviceWidth = GetScreenWidth();
    __DEVICE_HEIGHT = GetScreenHeight();
    __VIEWPORT_HEIGHT = screenSize[1];
    if ((viewType & 1) == 0) {
        __DEVICE_X = CSFB_CenterOffset(screenSize[0], deviceWidth);
        __DEVICE_Y = CSFB_CenterOffset(screenSize[1], __DEVICE_HEIGHT);
    } else {
        __DEVICE_X = CSFB_CenterOffset(screenSize[1], deviceWidth);
        __DEVICE_Y = CSFB_CenterOffset(screenSize[0], __DEVICE_HEIGHT);
    }
    __VIEWPORT_WIDTH = screenSize[0];
    __ORIGIN_WIDTH = originSize[0];
    __ORIGIN_HEIGHT = originSize[1];

    s_hScreen = (intptr_t)s_pfnAlloc(sizeof(CSFB_FRAMEBUFFER));
    screen = CSFB_FB(s_hScreen);
    screen->nWidth = originSize[0];
    screen->nHeight = originSize[1];
    screen->nBytesPerLine = originSize[0] * s_nBitsPerPixel >> 3;
    screen->nBitsPerPixel = s_nBitsPerPixel;
    if (!s_bExternalBuffer)
        pixels = (intptr_t)s_pfnAlloc((size_t)(originSize[0] * s_nBitsPerPixel * originSize[1] >> 3));
    screen->hPixels = (void *)pixels;

    s_nScreenWidth = CS_GRP_GET_FRAME_BUFFER_WIDTH(s_hScreen);
    s_nScreenHeight = CS_GRP_GET_FRAME_BUFFER_HEIGHT(s_hScreen);
    s_nBitsPerPixel = CS_GRP_GET_FRAME_BUFFER_BPP(s_hScreen);
    s_pLineBuffer = s_pfnAlloc((size_t)(s_nScreenWidth * s_nBitsPerPixel >> 3));
    s_pScratch = s_pfnAlloc(0x400);
    s_pSpanStart = s_pfnAlloc((size_t)(s_nScreenHeight << 1));
    s_pSpanEnd = s_pfnAlloc((size_t)(s_nScreenHeight << 1));
    s_pColumnBuffer = s_pfnAlloc((size_t)(s_nScreenWidth << 1));

    /* INOTIA_TODO: the drawing routine table (0x338348..0x3383b8) for the
     * 16-bit set (0x2585c8...) and the 32-bit sets (0x25bf44..., per-layout
     * colour conversions at 0x2c1850/0x2c1878/0x2c18a0). */
    __viewType = viewType;
}

/* 0x0025fbe4 size 160 */
void CSFB_grpUninitialize(void)
{
    s_pfnFree(s_pLineBuffer);
    s_pfnFree(s_pScratch);
    s_pfnFree(s_pSpanStart);
    s_pfnFree(s_pSpanEnd);
    s_pfnFree(s_pColumnBuffer);
    if (s_bExternalBuffer == 0)
        s_pfnFree(CSFB_FB(s_hScreen)->hPixels);
    s_pfnFree((void *)s_hScreen);
}

/* 0x0025fc84 size 24 */
void CSFB_WIPI_Version(char *out)
{
    memcpy(out, "CS_0.0.2", 9);
}

/* 0x0025fc9c size 4 */
void CSFB_grpSetDeviceParam(intptr_t key, intptr_t *value)
{
    (void)key;
    (void)value;
}

/* 0x0025fca0 size 4 */
void CSFB_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}

/* 0x0025fca4 size 4 */
void CSFB_grpGetDeviceRenderArea(intptr_t *area)
{
    (void)area;
}

/* 0x0025fca8 size 72 */
void CSFB_grpInitContext(void *context)
{
    CSFB_CONTEXT *ctx = (CSFB_CONTEXT *)context;

    ctx->nReserved0 = 0;
    ctx->nClipLeft = -1;   /* no clip */
    ctx->nClipTop = -1;
    ctx->nClipRight = 0x7fffffff;
    ctx->nClipBottom = 0x7fffffff;
    ctx->nParam1 = 0;
    ctx->nParam2 = -1;
    ctx->nColor = 0xf81f;   /* magenta */
    ctx->nAlpha = 0xff;
    ctx->nTranslateX = 0;
    ctx->nTranslateY = 0;
    ctx->pFont = NULL;
    ctx->nParam6 = -1;
    ctx->nParam6Pad = -1;
    ctx->nParam7 = 1;
    ctx->nParam8 = 0;
    ctx->nScaleX = 0x1000;  /* 1.0 in 20.12 */
    ctx->nScaleY = 0x1000;
    ctx->nParam12 = 0;
    ctx->nParam13 = 0;
    ctx->nParam14 = 2;
}

/* 0x0025fcf0 size 176: key 0 copies the clip block, keys 10 and 11 take two
 * intptr_t, the others one value passed in the pointer itself */
void CSFB_grpSetContext(void *context, intptr_t key, void *value)
{
    CSFB_CONTEXT *ctx = (CSFB_CONTEXT *)context;
    int v = (int)(intptr_t)value;
    const intptr_t *pair = (const intptr_t *)value;

    switch (key) {
    case 0:
        memcpy(&ctx->nClipLeft, value, 32);
        break;
    case 1:
        ctx->nParam1 = v;
        break;
    case 2:
        ctx->nParam2 = v;
        break;
    case 3:
        ctx->nColor = v;
        break;
    case 4:
        ctx->nAlpha = v;
        ctx->nParam6 = v;
        break;
    case 5:
        ctx->pFont = value;
        break;
    case 6:
        ctx->nParam6 = v;
        break;
    case 7:
        ctx->nParam7 = v;
        break;
    case 8:
        ctx->nParam8 = v;
        break;
    case 10:
        ctx->nTranslateX = (int)pair[0];
        ctx->nTranslateY = (int)pair[1];
        break;
    case 11:
        ctx->nScaleX = (int)pair[0];
        ctx->nScaleY = (int)pair[1];
        break;
    case 12:
        ctx->nParam12 = v;
        break;
    case 13:
        ctx->nParam13 = v;
        break;
    case 14:
        ctx->nParam14 = v;
        break;
    default:
        break;
    }
}

/* 0x0025fda0 size 168 */
void CSFB_grpGetContext(void *context, intptr_t key, void *value)
{
    const CSFB_CONTEXT *ctx = (const CSFB_CONTEXT *)context;
    intptr_t *out = (intptr_t *)value;

    switch (key) {
    case 0:
        memcpy(value, &ctx->nClipLeft, 32);
        return;
    case 1:
        *out = ctx->nParam1;
        return;
    case 2:
        *out = ctx->nParam2;
        return;
    case 3:
        *out = ctx->nColor;
        return;
    case 4:
        *out = ctx->nAlpha;
        return;
    case 6:
        *out = ctx->nParam6;
        return;
    case 7:
        *out = ctx->nParam7;
        return;
    case 8:
        *out = ctx->nParam8;
        return;
    case 10:
        out[0] = ctx->nTranslateX;
        out[1] = ctx->nTranslateY;
        return;
    case 11:
        out[0] = ctx->nScaleX;
        out[1] = ctx->nScaleY;
        return;
    case 12:
        *out = ctx->nParam12;
        return;
    case 13:
        *out = ctx->nParam13;
        return;
    case 14:
        *out = ctx->nParam14;
        return;
    default:
        return;
    }
}

/* 0x0025fe48 size 8 */
uintptr_t CSFB_grpGetFont(intptr_t face, uintptr_t size, intptr_t style)
{
    (void)face;
    (void)size;
    (void)style;
    return 1;
}

/* 0x0025fe50 size 8 */
uintptr_t CSFB_grpGetFontHeight(uintptr_t font)
{
    (void)font;
    return 12;
}

/* 0x0025fe58 size 12 */
intptr_t CSFB_grpGetScreenFrameBuffer(intptr_t which)
{
    (void)which;
    return s_hScreen;
}

/* 0x0025fe64 size 136 */
intptr_t CSFB_grpCreateOffScreenFrameBuffer(intptr_t width, intptr_t height)
{
    intptr_t handle = (intptr_t)s_pfnAlloc(sizeof(CSFB_FRAMEBUFFER));
    CSFB_FRAMEBUFFER *fb = CSFB_FB(handle);

    fb->nWidth = width;
    fb->nHeight = height;
    fb->nBytesPerLine = s_nBitsPerPixel * width >> 3;
    fb->nBitsPerPixel = s_nBitsPerPixel;
    fb->hPixels = s_pfnAlloc((size_t)(s_nBitsPerPixel * width * height >> 3));
    return handle;
}

/* 0x0025feec size 72 */
void CSFB_grpDestroyOffScreenFrameBuffer(intptr_t fb)
{
    if (fb == 0)
        return;
    s_pfnFree(CSFB_FB(fb)->hPixels);
    s_pfnFree((void *)fb);
}

/* 0x0025ff34 size 656: clipped, translated, optionally scaled blit through
 * the routine table */
void CSFB_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h,
                             intptr_t src, intptr_t sx, intptr_t sy, void *ctx)
{
    (void)dst; (void)dx; (void)dy; (void)w; (void)h; (void)src; (void)sx; (void)sy; (void)ctx;
    INOTIA_TODO("CSFB_grpCopyFrameBuffer");
}

/* 0x002601c4 size 12 (the 16-bit set: 0x25bf04) */
void CSFB_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b)
{
    sub_25bf04(pixel, r, g, b);
}

/* 0x002601d0 size 12 (the 16-bit set: 0x25bf2c) */
uintptr_t CSFB_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b)
{
    return sub_25bf2c(r, g, b);
}

/* 0x002601dc size 20 */
uintptr_t CSFB_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a)
{
    return (uintptr_t)(g << 16 | r << 24 | b << 8 | a);
}

/* 0x002601f0 size 32 */
intptr_t CSFB_grpGetImageFrameBuffer(void *image)
{
    return CSFB_IMG(image)->hFrameBuffer;
}

/* 0x00260210 size 48 */
void *CSFB_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb)
{
    return s_pfnGetPtr(CSFB_FB(fb)->hPixels);
}

/* 0x00260240 size 32 */
intptr_t CSFB_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb)
{
    return CSFB_FB(fb)->nWidth;
}

/* 0x00260260 size 32 */
intptr_t CSFB_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb)
{
    return CSFB_FB(fb)->nHeight;
}

/* 0x00260280 size 32 */
intptr_t CSFB_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb)
{
    return CSFB_FB(fb)->nBytesPerLine;
}

/* 0x002602a0 size 32 */
intptr_t CSFB_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb)
{
    return CSFB_FB(fb)->nBitsPerPixel;
}

/* 0x002602c0 size 32: the pixel handle doubles as the id */
intptr_t CSFB_GRP_GET_FRAME_BUFFER_ID(intptr_t fb)
{
    return (intptr_t)CSFB_FB(fb)->hPixels;
}

/* 0x002602e0 size 176 */
intptr_t CSFB_grpGetImageProperty(intptr_t image, intptr_t prop)
{
    const CSFB_IMAGE *img = CSFB_IMG(image);

    switch (prop) {
    case 1:
        return img->aProperty[3];
    case 2:
        return img->aProperty[2];
    case 3:
        return img->aProperty[1];
    case 4:
        return CS_GRP_GET_FRAME_BUFFER_WIDTH(img->hFrameBuffer);
    case 5:
        return CS_GRP_GET_FRAME_BUFFER_HEIGHT(img->hFrameBuffer);
    case 6:
        return CS_GRP_GET_FRAME_BUFFER_BPP(img->hFrameBuffer);
    default:
        return 0;
    }
}

/* Wraps decoded RGB565 pixels in a new image (shared tail of the
 * CSFB_grpCreateImage* functions). */
static void CSFB_MakeImage(intptr_t *imageOut, const IMAGE4GL *decoded)
{
    CSFB_IMAGE *img;
    CSFB_FRAMEBUFFER *fb;

    *imageOut = (intptr_t)s_pfnAlloc(sizeof(CSFB_IMAGE));
    img = CSFB_IMG(*imageOut);
    img->hFrameBuffer = (intptr_t)s_pfnAlloc(sizeof(CSFB_FRAMEBUFFER));
    fb = CSFB_FB(img->hFrameBuffer);
    fb->nBitsPerPixel = 16;
    fb->hPixels = decoded->hPixels;
    fb->nHeight = decoded->nHeight;
    fb->nWidth = decoded->nWidth;
    fb->nBytesPerLine = decoded->nWidth << 1;
}

/* 0x00260390 size 252: decodes and frees `data` (a handle) */
intptr_t CSFB_grpCreateImage(intptr_t *imageOut, const void *data, intptr_t off, intptr_t len)
{
    IMAGE4GL decoded;

    DecodeImage4GL(&decoded, (const unsigned char *)s_pfnGetPtr((void *)data), (int)(len - off),
                   0, 2);
    s_pfnFree((void *)data);
    CSFB_MakeImage(imageOut, &decoded);
    return 1;
}

/* 0x0026048c size 268: only flags 6 (PNG) is accepted */
intptr_t CSFB_grpCreateImageEx(intptr_t *imageOut, const void *data, intptr_t off, intptr_t len,
                               intptr_t flags)
{
    IMAGE4GL decoded;

    if (flags != 6)
        return -1;
    DecodeImage4GL(&decoded, (const unsigned char *)s_pfnGetPtr((void *)data), (int)(len - off),
                   0, 2);
    s_pfnFree((void *)data);
    CSFB_MakeImage(imageOut, &decoded);
    return 1;
}

/* 0x00260598 size 316 */
intptr_t CSFB_grpCreateImageWithFilename(intptr_t *imageOut, const char *name, intptr_t off,
                                         intptr_t flags)
{
    IMAGE4GL decoded;
    uintptr_t size;
    intptr_t id;
    void *buf;

    if (flags != 6)
        return -1;
    id = CS_knlGetResourceID(name, &size);
    if (id < 0)
        return -1;
    buf = CS_knlAlloc(size);
    CS_knlGetResource(id, (unsigned char *)buf, (intptr_t)size);
    DecodeImage4GL(&decoded, (const unsigned char *)s_pfnGetPtr(buf), (int)size - (int)off, 0, 2);
    s_pfnFree(buf);
    CSFB_MakeImage(imageOut, &decoded);
    return 1;
}

/* 0x002606d4 size 156 */
void CSFB_grpDestroyImage(intptr_t image)
{
    CSFB_IMAGE *img;
    CSFB_FRAMEBUFFER *fb;

    if (image == 0)
        return;
    img = CSFB_IMG(image);
    if (img->hFrameBuffer == 0)
        return;
    fb = CSFB_FB(img->hFrameBuffer);
    s_pfnFree(fb->hPixels);
    memset(fb, 0, sizeof(*fb));
    s_pfnFree((void *)img->hFrameBuffer);
    memset(img, 0, sizeof(*img));
    s_pfnFree((void *)image);
}

/* 0x00260770 size 300 */
void CSFB_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)ctx;
    INOTIA_TODO("CSFB_grpFillRect");
}

/* 0x0026089c size 12 */
void CSFB_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    (void)fb; (void)xs; (void)ys; (void)n; (void)ctx;
    INOTIA_TODO("CSFB_grpFillPolygon");
}

/* 0x002608a8 size 16 */
void CSFB_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)r; (void)ctx;
    INOTIA_TODO("CSFB_grpFillRound");
}

/* 0x002608b8 size 900 */
void CSFB_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)rx; (void)ry; (void)ctx;
    INOTIA_TODO("CSFB_grpFillEllipse");
}

/* 0x00260c3c size 1424 */
void CSFB_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                           intptr_t aw, intptr_t ah, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)aw; (void)ah; (void)ctx;
    INOTIA_TODO("CSFB_grpFillRoundRect");
}

/* 0x002611cc size 260 */
void CSFB_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawRect");
}

/* 0x002612d0 size 32 */
void CSFB_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx)
{
    (void)fb; (void)x1; (void)y1; (void)x2; (void)y2; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawLine");
}

/* 0x002612f0 size 224 */
void CSFB_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    (void)fb; (void)xs; (void)ys; (void)n; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawPolygon");
}

/* 0x002613d0 size 48 */
void CSFB_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)r; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawRound");
}

/* 0x00261400 size 52 */
void CSFB_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)rx; (void)ry; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawEllipse");
}

/* 0x00261434 size 752 */
void CSFB_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                           intptr_t aw, intptr_t ah, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)w; (void)h; (void)aw; (void)ah; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawRoundRect");
}

/* 0x00261724 size 136
 * The arguments are (fb, x, y, w, h, image, sx, sy, ctx); cs_grp.h names the
 * slots (fb, x, y, image, sx, sy, w, h, ctx). */
void CSFB_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                       intptr_t image, intptr_t sx, intptr_t sy, void *ctx)
{
    CSFB_grpCopyFrameBuffer(fb, x, y, w, h, CSFB_IMG(image)->hFrameBuffer, sx, sy, ctx);
}

/* 0x002617ac size 24 */
void CSFB_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)ctx;
    INOTIA_TODO("CSFB_grpPutPixel");
}

/* 0x002617c4 size 4 */
void CSFB_grpBegin(void)
{
}

/* 0x002617c8 size 4 */
void CSFB_grpEnd(void)
{
}

/* 0x002617cc size 8 */
intptr_t CSFB_grpCreateMask(intptr_t *maskOut, const void *data, intptr_t off, intptr_t len)
{
    (void)maskOut; (void)data; (void)off; (void)len;
    return 1;
}

/* 0x002617d4 size 8 */
intptr_t CSFB_grpCreateImageFromMemory(intptr_t *imageOut, const void *pixels, intptr_t w,
                                       intptr_t h, intptr_t fmt)
{
    (void)imageOut; (void)pixels; (void)w; (void)h; (void)fmt;
    return 1;
}

/* 0x002617dc size 8 */
intptr_t CSFB_grpCreateMaskFromMemory(intptr_t *maskOut, const void *pixels, intptr_t w,
                                      intptr_t h, intptr_t fmt)
{
    (void)maskOut; (void)pixels; (void)w; (void)h; (void)fmt;
    return 1;
}

/* 0x002617e4 size 4 */
void CSFB_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask,
                               intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)image; (void)mask; (void)sx; (void)sy; (void)w; (void)h;
    (void)ctx;
}

/* 0x002617e8 size 4 */
void CSFB_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len,
                              void *ctx)
{
    (void)fb; (void)x; (void)y; (void)s; (void)len; (void)ctx;
}

/* 0x002617ec size 8 */
intptr_t CSFB_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len)
{
    (void)font; (void)s; (void)len;
    return 0;
}

/* 0x00261a4c size 996: KS X 1001 text with the built-in 12-pixel font */
void CSFB_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    (void)fb; (void)x; (void)y; (void)s; (void)len; (void)ctx;
    INOTIA_TODO("CSFB_grpDrawString");
}

/* 0x00261e30 size 200 */
intptr_t CSFB_grpGetStringWidth(uintptr_t font, const char *s, size_t len)
{
    (void)font; (void)s; (void)len;
    INOTIA_TODO("CSFB_grpGetStringWidth");
    return 0;
}

/* 0x00261ef8 size 4 */
void CSFB_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx,
                      intptr_t sy, void *ctx)
{
    (void)fb; (void)dx; (void)dy; (void)w; (void)h; (void)sx; (void)sy; (void)ctx;
}

/* 0x00261efc size 80 */
void CSFB_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h)
{
    (void)which;
    RenderCoreFlush(x, y, w, h, CS_GRP_GET_FRAME_BUFFER_POINTER(fb));
    jRequestRender();
}

/* 0x00261f4c size 100 */
intptr_t CSFB_grpGetDisplayInfo(intptr_t which, void *info)
{
    CS_grpDisplayInfo *out = (CS_grpDisplayInfo *)info;

    (void)which;
    out->nBitsPerPixel = (int)CS_GRP_GET_FRAME_BUFFER_BPP(s_hScreen);
    out->nColorBits = out->nBitsPerPixel;
    out->nWidth = (int)CS_GRP_GET_FRAME_BUFFER_WIDTH(s_hScreen);
    out->nHeight = (int)CS_GRP_GET_FRAME_BUFFER_HEIGHT(s_hScreen);
    out->nBytesPerLine = (int)CS_GRP_GET_FRAME_BUFFER_BPL(s_hScreen);
    out->nReserved = 1;
    return 1;
}
