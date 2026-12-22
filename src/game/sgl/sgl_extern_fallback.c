/* sgl_extern_fallback.c - link-time stand-ins for what sgl_extern.h declares.
 *
 * Not decompiled code. The renderer is built before the modules that own these
 * symbols are merged; this file lets the executable link meanwhile.
 *
 *  - CS kernel / grp table / j* helpers (src/platform/cs, lane A): compiled only
 *    while src/platform/cs/cs.h does not exist. Those live in a static library,
 *    where a weak definition here would hide the real archive member, so they
 *    are switched off by header presence instead.
 *  - OriginalDisplay_Info and the Ino3_* hooks (game code, unassigned): compiled
 *    out by CMake as soon as src/ defines the real ones.
 */
#include "game/sgl/sgl_extern.h"
#include "game/todo.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/vfs.h"

#ifndef SGL_HAVE_CS_LAYER
void *CS_knlCalloc(size_t n) { return calloc(1, n); }
void *CS_knlCalloc_Internal(size_t n) { return calloc(1, n); }
void *CS_knlAlloc(size_t n) { return malloc(n); }
void CS_knlFree(void *p) { free(p); }
void *CS_GETDPTR(void *handle) { return handle; }
intptr_t CS_knlPrintk(const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vfprintf(stderr, fmt, ap);
    va_end(ap);
    return n;
}
/* Resources are files of the data directory (platform/vfs), kept in memory
 * from CS_knlGetResourceID until CS_knlGetResource. */
#define SGL_FALLBACK_RESOURCES 64
static void  *s_apResourceData[SGL_FALLBACK_RESOURCES];
static size_t s_anResourceSize[SGL_FALLBACK_RESOURCES];

intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out)
{
    intptr_t id;

    if (size_out)
        *size_out = 0;
    for (id = 0; id < SGL_FALLBACK_RESOURCES && s_apResourceData[id] != NULL; id++)
        ;
    if (id == SGL_FALLBACK_RESOURCES)
        return -1;
    s_apResourceData[id] = vfs_read_all(name, &s_anResourceSize[id]);
    if (s_apResourceData[id] == NULL)
        return -1;
    if (size_out)
        *size_out = s_anResourceSize[id];
    return id;
}
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size)
{
    size_t n;

    if (id < 0 || id >= SGL_FALLBACK_RESOURCES || s_apResourceData[id] == NULL)
        return -1;
    n = s_anResourceSize[id] < (size_t)buf_size ? s_anResourceSize[id] : (size_t)buf_size;
    memcpy(buf, s_apResourceData[id], n);
    free(s_apResourceData[id]);
    s_apResourceData[id] = NULL;
    return (intptr_t)n;
}
intptr_t CS_mdaVibrator(intptr_t on, intptr_t ms)
{
    (void)on; (void)ms;
    return 0;
}

/* The __CS_grp table and its trampolines: an empty slot does nothing. */
CS_GRP_GET_FRAME_BUFFER_POINTER_fn __CS_GRP_GET_FRAME_BUFFER_POINTER;
CS_GRP_GET_FRAME_BUFFER_WIDTH_fn __CS_GRP_GET_FRAME_BUFFER_WIDTH;
CS_GRP_GET_FRAME_BUFFER_HEIGHT_fn __CS_GRP_GET_FRAME_BUFFER_HEIGHT;
CS_GRP_GET_FRAME_BUFFER_BPL_fn __CS_GRP_GET_FRAME_BUFFER_BPL;
CS_GRP_GET_FRAME_BUFFER_BPP_fn __CS_GRP_GET_FRAME_BUFFER_BPP;
CS_GRP_GET_FRAME_BUFFER_ID_fn __CS_GRP_GET_FRAME_BUFFER_ID;
CS_grpGetScreenFrameBuffer_fn __CS_grpGetScreenFrameBuffer;
CS_grpCreateOffScreenFrameBuffer_fn __CS_grpCreateOffScreenFrameBuffer;
CS_grpDestroyOffScreenFrameBuffer_fn __CS_grpDestroyOffScreenFrameBuffer;
CS_grpInitContext_fn __CS_grpInitContext;
CS_grpSetContext_fn __CS_grpSetContext;
CS_grpGetContext_fn __CS_grpGetContext;
CS_grpGetPixelFromRGB_fn __CS_grpGetPixelFromRGB;
CS_grpGetPixelFromRGBA_fn __CS_grpGetPixelFromRGBA;
CS_grpGetRGBFromPixel_fn __CS_grpGetRGBFromPixel;
CS_grpPutPixel_fn __CS_grpPutPixel;
CS_grpDrawLine_fn __CS_grpDrawLine;
CS_grpDrawRect_fn __CS_grpDrawRect;
CS_grpFillRect_fn __CS_grpFillRect;
CS_grpDrawPolygon_fn __CS_grpDrawPolygon;
CS_grpFillPolygon_fn __CS_grpFillPolygon;
CS_grpCopyFrameBuffer_fn __CS_grpCopyFrameBuffer;
CS_grpCopyArea_fn __CS_grpCopyArea;
CS_grpFlushLcd_fn __CS_grpFlushLcd;
CS_grpGetDisplayInfo_fn __CS_grpGetDisplayInfo;
CS_grpGetFont_fn __CS_grpGetFont;
CS_grpGetFontHeight_fn __CS_grpGetFontHeight;
CS_grpGetStringWidth_fn __CS_grpGetStringWidth;
CS_grpGetImageFrameBuffer_fn __CS_grpGetImageFrameBuffer;
CS_grpCreateImage_fn __CS_grpCreateImage;
CS_grpCreateImageEx_fn __CS_grpCreateImageEx;
CS_grpCreateImageWithFilename_fn __CS_grpCreateImageWithFilename;
CS_grpDrawImage_fn __CS_grpDrawImage;
CS_grpDestroyImage_fn __CS_grpDestroyImage;
CS_grpDrawString_fn __CS_grpDrawString;
CS_grpInitialize_fn __CS_grpInitialize;
CS_grpUninitialize_fn __CS_grpUninitialize;
CS_grpSetDeviceParam_fn __CS_grpSetDeviceParam;
CS_grpSetDeviceRenderArea_fn __CS_grpSetDeviceRenderArea;
CS_grpGetDeviceRenderArea_fn __CS_grpGetDeviceRenderArea;
CS_grpGetImageProperty_fn __CS_grpGetImageProperty;
CS_grpFillRound_fn __CS_grpFillRound;
CS_grpFillEllipse_fn __CS_grpFillEllipse;
CS_grpFillRoundRect_fn __CS_grpFillRoundRect;
CS_grpDrawRound_fn __CS_grpDrawRound;
CS_grpDrawEllipse_fn __CS_grpDrawEllipse;
CS_grpDrawRoundRect_fn __CS_grpDrawRoundRect;
CS_grpBegin_fn __CS_grpBegin;
CS_grpEnd_fn __CS_grpEnd;
CS_grpCreateMask_fn __CS_grpCreateMask;
CS_grpCreateImageFromMemory_fn __CS_grpCreateImageFromMemory;
CS_grpCreateMaskFromMemory_fn __CS_grpCreateMaskFromMemory;
CS_grpDrawImageWithMask_fn __CS_grpDrawImageWithMask;
CS_grpDrawStringByUTF8_fn __CS_grpDrawStringByUTF8;
CS_grpGetStringWidthByUTF8_fn __CS_grpGetStringWidthByUTF8;
CS_grpSetClipping_fn __CS_grpSetClipping;
CS_grpCreateTextureDataFromSelfDecoder_fn __CS_grpCreateTextureDataFromSelfDecoder;
void *CS_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_POINTER == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_POINTER(fb);
}
intptr_t CS_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_WIDTH == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_WIDTH(fb);
}
intptr_t CS_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_HEIGHT == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_HEIGHT(fb);
}
intptr_t CS_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_BPL == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_BPL(fb);
}
intptr_t CS_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_BPP == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_BPP(fb);
}
intptr_t CS_GRP_GET_FRAME_BUFFER_ID(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_ID == NULL)
        return 0;
    return __CS_GRP_GET_FRAME_BUFFER_ID(fb);
}
intptr_t CS_grpGetScreenFrameBuffer(intptr_t which)
{
    if (__CS_grpGetScreenFrameBuffer == NULL)
        return 0;
    return __CS_grpGetScreenFrameBuffer(which);
}
intptr_t CS_grpCreateOffScreenFrameBuffer(intptr_t w, intptr_t h)
{
    if (__CS_grpCreateOffScreenFrameBuffer == NULL)
        return 0;
    return __CS_grpCreateOffScreenFrameBuffer(w, h);
}
void CS_grpDestroyOffScreenFrameBuffer(intptr_t fb)
{
    if (__CS_grpDestroyOffScreenFrameBuffer != NULL)
        __CS_grpDestroyOffScreenFrameBuffer(fb);
}
void CS_grpInitContext(void *ctx)
{
    if (__CS_grpInitContext != NULL)
        __CS_grpInitContext(ctx);
}
void CS_grpSetContext(void *ctx, intptr_t key, void *value)
{
    if (__CS_grpSetContext != NULL)
        __CS_grpSetContext(ctx, key, value);
}
void CS_grpGetContext(void *ctx, intptr_t key, void *value)
{
    if (__CS_grpGetContext != NULL)
        __CS_grpGetContext(ctx, key, value);
}
uintptr_t CS_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b)
{
    if (__CS_grpGetPixelFromRGB == NULL)
        return 0;
    return __CS_grpGetPixelFromRGB(r, g, b);
}
uintptr_t CS_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a)
{
    if (__CS_grpGetPixelFromRGBA == NULL)
        return 0;
    return __CS_grpGetPixelFromRGBA(r, g, b, a);
}
void CS_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b)
{
    if (__CS_grpGetRGBFromPixel != NULL)
        __CS_grpGetRGBFromPixel(pixel, r, g, b);
}
void CS_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx)
{
    if (__CS_grpPutPixel != NULL)
        __CS_grpPutPixel(fb, x, y, ctx);
}
void CS_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx)
{
    if (__CS_grpDrawLine != NULL)
        __CS_grpDrawLine(fb, x1, y1, x2, y2, ctx);
}
void CS_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawRect != NULL)
        __CS_grpDrawRect(fb, x, y, w, h, ctx);
}
void CS_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpFillRect != NULL)
        __CS_grpFillRect(fb, x, y, w, h, ctx);
}
void CS_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    if (__CS_grpDrawPolygon != NULL)
        __CS_grpDrawPolygon(fb, xs, ys, n, ctx);
}
void CS_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    if (__CS_grpFillPolygon != NULL)
        __CS_grpFillPolygon(fb, xs, ys, n, ctx);
}
void CS_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t src, intptr_t sx, intptr_t sy, void *ctx)
{
    if (__CS_grpCopyFrameBuffer != NULL)
        __CS_grpCopyFrameBuffer(dst, dx, dy, w, h, src, sx, sy, ctx);
}
void CS_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx, intptr_t sy, void *ctx)
{
    if (__CS_grpCopyArea != NULL)
        __CS_grpCopyArea(fb, dx, dy, w, h, sx, sy, ctx);
}
void CS_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h)
{
    if (__CS_grpFlushLcd != NULL)
        __CS_grpFlushLcd(which, fb, x, y, w, h);
}
intptr_t CS_grpGetDisplayInfo(intptr_t which, void *info)
{
    if (__CS_grpGetDisplayInfo == NULL)
        return 0;
    return __CS_grpGetDisplayInfo(which, info);
}
uintptr_t CS_grpGetFont(intptr_t face, uintptr_t size, intptr_t style)
{
    if (__CS_grpGetFont == NULL)
        return 0;
    return __CS_grpGetFont(face, size, style);
}
uintptr_t CS_grpGetFontHeight(uintptr_t font)
{
    if (__CS_grpGetFontHeight == NULL)
        return 0;
    return __CS_grpGetFontHeight(font);
}
intptr_t CS_grpGetStringWidth(uintptr_t font, const char *s, size_t len)
{
    if (__CS_grpGetStringWidth == NULL)
        return 0;
    return __CS_grpGetStringWidth(font, s, len);
}
intptr_t CS_grpGetImageFrameBuffer(void *image)
{
    if (__CS_grpGetImageFrameBuffer == NULL)
        return 0;
    return __CS_grpGetImageFrameBuffer(image);
}
intptr_t CS_grpCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len)
{
    if (__CS_grpCreateImage == NULL)
        return 0;
    return __CS_grpCreateImage(image_out, data, off, len);
}
intptr_t CS_grpCreateImageEx(intptr_t *image_out, const void *data, intptr_t off, intptr_t len, intptr_t flags)
{
    if (__CS_grpCreateImageEx == NULL)
        return 0;
    return __CS_grpCreateImageEx(image_out, data, off, len, flags);
}
intptr_t CS_grpCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a, intptr_t b)
{
    if (__CS_grpCreateImageWithFilename == NULL)
        return 0;
    return __CS_grpCreateImageWithFilename(image_out, name, a, b);
}
void CS_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawImage != NULL)
        __CS_grpDrawImage(fb, x, y, image, sx, sy, w, h, ctx);
}
void CS_grpDestroyImage(intptr_t image)
{
    if (__CS_grpDestroyImage != NULL)
        __CS_grpDestroyImage(image);
}
void CS_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    if (__CS_grpDrawString != NULL)
        __CS_grpDrawString(fb, x, y, s, len, ctx);
}
void CS_grpInitialize(intptr_t *fb_size, intptr_t *screen_size, intptr_t a, intptr_t b, intptr_t c, intptr_t d)
{
    if (__CS_grpInitialize != NULL)
        __CS_grpInitialize(fb_size, screen_size, a, b, c, d);
}
void CS_grpUninitialize(void)
{
    if (__CS_grpUninitialize != NULL)
        __CS_grpUninitialize();
}
void CS_grpSetDeviceParam(intptr_t key, intptr_t *value)
{
    if (__CS_grpSetDeviceParam != NULL)
        __CS_grpSetDeviceParam(key, value);
}
void CS_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h)
{
    if (__CS_grpSetDeviceRenderArea != NULL)
        __CS_grpSetDeviceRenderArea(x, y, w, h);
}
void CS_grpGetDeviceRenderArea(intptr_t *area)
{
    if (__CS_grpGetDeviceRenderArea != NULL)
        __CS_grpGetDeviceRenderArea(area);
}
intptr_t CS_grpGetImageProperty(intptr_t image, intptr_t prop)
{
    if (__CS_grpGetImageProperty == NULL)
        return 0;
    return __CS_grpGetImageProperty(image, prop);
}
void CS_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    if (__CS_grpFillRound != NULL)
        __CS_grpFillRound(fb, x, y, r, ctx);
}
void CS_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    if (__CS_grpFillEllipse != NULL)
        __CS_grpFillEllipse(fb, x, y, rx, ry, ctx);
}
void CS_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx)
{
    if (__CS_grpFillRoundRect != NULL)
        __CS_grpFillRoundRect(fb, x, y, w, h, aw, ah, ctx);
}
void CS_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    if (__CS_grpDrawRound != NULL)
        __CS_grpDrawRound(fb, x, y, r, ctx);
}
void CS_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    if (__CS_grpDrawEllipse != NULL)
        __CS_grpDrawEllipse(fb, x, y, rx, ry, ctx);
}
void CS_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx)
{
    if (__CS_grpDrawRoundRect != NULL)
        __CS_grpDrawRoundRect(fb, x, y, w, h, aw, ah, ctx);
}
void CS_grpBegin(void)
{
    if (__CS_grpBegin != NULL)
        __CS_grpBegin();
}
void CS_grpEnd(void)
{
    if (__CS_grpEnd != NULL)
        __CS_grpEnd();
}
intptr_t CS_grpCreateMask(intptr_t *mask_out, const void *data, intptr_t off, intptr_t len)
{
    if (__CS_grpCreateMask == NULL)
        return 0;
    return __CS_grpCreateMask(mask_out, data, off, len);
}
intptr_t CS_grpCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt)
{
    if (__CS_grpCreateImageFromMemory == NULL)
        return 0;
    return __CS_grpCreateImageFromMemory(image_out, pixels, w, h, fmt);
}
intptr_t CS_grpCreateMaskFromMemory(intptr_t *mask_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt)
{
    if (__CS_grpCreateMaskFromMemory == NULL)
        return 0;
    return __CS_grpCreateMaskFromMemory(mask_out, pixels, w, h, fmt);
}
void CS_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawImageWithMask != NULL)
        __CS_grpDrawImageWithMask(fb, x, y, image, mask, sx, sy, w, h, ctx);
}
void CS_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    if (__CS_grpDrawStringByUTF8 != NULL)
        __CS_grpDrawStringByUTF8(fb, x, y, s, len, ctx);
}
intptr_t CS_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len)
{
    if (__CS_grpGetStringWidthByUTF8 == NULL)
        return 0;
    return __CS_grpGetStringWidthByUTF8(font, s, len);
}
void CS_grpSetClipping(void *ctx)
{
    if (__CS_grpSetClipping != NULL)
        __CS_grpSetClipping(ctx);
}
intptr_t CS_grpCreateTextureDataFromSelfDecoder(const void *data, intptr_t len, void *out)
{
    if (__CS_grpCreateTextureDataFromSelfDecoder == NULL)
        return 0;
    return __CS_grpCreateTextureDataFromSelfDecoder(data, len, out);
}
static uint32_t s_textPixels[512 * 64];
int jWD_GetInterpolateType(void) { return 0; }
intptr_t jWD_GetDisplayWidth(void) { return 800; }
intptr_t jWD_GetDisplayHeight(void) { return 480; }
void jRequestRender(void) {}
intptr_t jMemory_getMaxMemory(void) { return 256 * 1024 * 1024; }
uint32_t *jGetPixelBufferPointer(void) { return s_textPixels; }
intptr_t jGetStringWidth(const char *text, int len, int size, int style)
{
    (void)text; (void)style;
    return (intptr_t)len * size / 2;
}
intptr_t jDrawText(const char *text, int len, int size, int style)
{
    (void)text; (void)len; (void)size; (void)style;
    return 0;
}
intptr_t jGetStringWidthHeightInRect(const char *text, int len, int size, int style, int rect_w,
                                     int *out_w, int *out_h, int wrap_mode)
{
    (void)text; (void)len; (void)style; (void)wrap_mode;
    if (out_w) *out_w = rect_w;
    if (out_h) *out_h = size;
    return 0;
}
intptr_t jDrawTextInRect(const char *text, int len, int size, int style, int align, int rect_w,
                         int wrap_mode)
{
    (void)text; (void)len; (void)size; (void)style; (void)align; (void)rect_w; (void)wrap_mode;
    return 0;
}
#endif /* !SGL_HAVE_CS_LAYER */

/* Game symbols no module owns yet. Each drops out once a real definition (or
 * another module's fallback) exists: see cmake/inotia_core.cmake. */
#ifndef INOTIA_HAVE_OriginalDisplay_Info
CS_DisplayInfo OriginalDisplay_Info = { 0, 480, 320, { 0, 0, 0, 0, 0 } };
#endif

#ifndef INOTIA_HAVE_Ino3_ReapplyWorldSize
void Ino3_ReapplyWorldSize(void) { INOTIA_TODO("Ino3_ReapplyWorldSize"); }
#endif

#ifndef INOTIA_HAVE_Ino3_RelayoutForScreenChange
void Ino3_RelayoutForScreenChange(int oldWidth, int oldHeight, int newWidth, int newHeight,
                                           int immediate)
{
    (void)oldWidth; (void)oldHeight; (void)newWidth; (void)newHeight; (void)immediate;
    INOTIA_TODO("Ino3_RelayoutForScreenChange");
}
#endif

#ifndef INOTIA_HAVE_InputLayer_ApplySafeInsets
void InputLayer_ApplySafeInsets(void) { INOTIA_TODO("InputLayer_ApplySafeInsets"); }
#endif

#ifndef INOTIA_HAVE_MATH_Min
int MATH_Min(int a, int b) { return a < b ? a : b; }
#endif

#ifndef INOTIA_HAVE_MATH_Max
int MATH_Max(int a, int b) { return a > b ? a : b; }
#endif

#ifndef INOTIA_HAVE_MATH_Abs
int MATH_Abs(int a) { return a < 0 ? -a : a; }
#endif

#ifndef INOTIA_HAVE_CORE_sleep
void CORE_sleep(int ms) { (void)ms; }
#endif

#ifndef INOTIA_HAVE_GetScreenWidth
int GetScreenWidth(void) { return 800; }
#endif

#ifndef INOTIA_HAVE_GetScreenHeight
int GetScreenHeight(void) { return 480; }
#endif
