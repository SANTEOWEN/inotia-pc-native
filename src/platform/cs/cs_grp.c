/* cs_grp.c - CS_grp* trampolines through the __CS_grp* table (see cs_grp.h). */
#include "cs.h"
#include "platform/log.h"

/* A call before InitializeApp() filled the table: log once, do nothing. */
static void grp_unset(const char *name)
{
    static const char *last;
    if (last != name) { last = name; plat_log_warn("cs_grp", "%s called with no backend", name); }
}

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

/* 0x0022d648 size 16 */
void * CS_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_POINTER) return __CS_GRP_GET_FRAME_BUFFER_POINTER(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_POINTER");
    return 0;
}

/* 0x0022d658 size 16 */
intptr_t CS_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_WIDTH) return __CS_GRP_GET_FRAME_BUFFER_WIDTH(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_WIDTH");
    return 0;
}

/* 0x0022d668 size 16 */
intptr_t CS_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_HEIGHT) return __CS_GRP_GET_FRAME_BUFFER_HEIGHT(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_HEIGHT");
    return 0;
}

/* 0x0022d678 size 16 */
intptr_t CS_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_BPL) return __CS_GRP_GET_FRAME_BUFFER_BPL(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_BPL");
    return 0;
}

/* 0x0022d688 size 16 */
intptr_t CS_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_BPP) return __CS_GRP_GET_FRAME_BUFFER_BPP(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_BPP");
    return 0;
}

/* 0x0022d698 size 16 */
intptr_t CS_GRP_GET_FRAME_BUFFER_ID(intptr_t fb)
{
    if (__CS_GRP_GET_FRAME_BUFFER_ID) return __CS_GRP_GET_FRAME_BUFFER_ID(fb);
    grp_unset("CS_GRP_GET_FRAME_BUFFER_ID");
    return 0;
}

/* 0x0022d6a8 size 16 */
intptr_t CS_grpGetScreenFrameBuffer(intptr_t which)
{
    if (__CS_grpGetScreenFrameBuffer) return __CS_grpGetScreenFrameBuffer(which);
    grp_unset("CS_grpGetScreenFrameBuffer");
    return 0;
}

/* 0x0022d6b8 size 16 */
intptr_t CS_grpCreateOffScreenFrameBuffer(intptr_t w, intptr_t h)
{
    if (__CS_grpCreateOffScreenFrameBuffer) return __CS_grpCreateOffScreenFrameBuffer(w, h);
    grp_unset("CS_grpCreateOffScreenFrameBuffer");
    return 0;
}

/* 0x0022d6c8 size 16 */
void CS_grpDestroyOffScreenFrameBuffer(intptr_t fb)
{
    if (__CS_grpDestroyOffScreenFrameBuffer) __CS_grpDestroyOffScreenFrameBuffer(fb);
    else grp_unset("CS_grpDestroyOffScreenFrameBuffer");
}

/* 0x0022d6d8 size 16 */
void CS_grpInitContext(void *ctx)
{
    if (__CS_grpInitContext) __CS_grpInitContext(ctx);
    else grp_unset("CS_grpInitContext");
}

/* 0x0022d6e8 size 16 */
void CS_grpSetContext(void *ctx, intptr_t key, void *value)
{
    if (__CS_grpSetContext) __CS_grpSetContext(ctx, key, value);
    else grp_unset("CS_grpSetContext");
}

/* 0x0022d6f8 size 16 */
void CS_grpGetContext(void *ctx, intptr_t key, void *value)
{
    if (__CS_grpGetContext) __CS_grpGetContext(ctx, key, value);
    else grp_unset("CS_grpGetContext");
}

/* 0x0022d708 size 16 */
uintptr_t CS_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b)
{
    if (__CS_grpGetPixelFromRGB) return __CS_grpGetPixelFromRGB(r, g, b);
    grp_unset("CS_grpGetPixelFromRGB");
    return 0;
}

/* 0x0022d718 size 16 */
uintptr_t CS_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a)
{
    if (__CS_grpGetPixelFromRGBA) return __CS_grpGetPixelFromRGBA(r, g, b, a);
    grp_unset("CS_grpGetPixelFromRGBA");
    return 0;
}

/* 0x0022d728 size 16 */
void CS_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b)
{
    if (__CS_grpGetRGBFromPixel) __CS_grpGetRGBFromPixel(pixel, r, g, b);
    else grp_unset("CS_grpGetRGBFromPixel");
}

/* 0x0022d738 size 16 */
void CS_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx)
{
    if (__CS_grpPutPixel) __CS_grpPutPixel(fb, x, y, ctx);
    else grp_unset("CS_grpPutPixel");
}

/* 0x0022d748 size 16 */
void CS_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx)
{
    if (__CS_grpDrawLine) __CS_grpDrawLine(fb, x1, y1, x2, y2, ctx);
    else grp_unset("CS_grpDrawLine");
}

/* 0x0022d758 size 16 */
void CS_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawRect) __CS_grpDrawRect(fb, x, y, w, h, ctx);
    else grp_unset("CS_grpDrawRect");
}

/* 0x0022d768 size 16 */
void CS_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpFillRect) __CS_grpFillRect(fb, x, y, w, h, ctx);
    else grp_unset("CS_grpFillRect");
}

/* 0x0022d778 size 16 */
void CS_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    if (__CS_grpDrawPolygon) __CS_grpDrawPolygon(fb, xs, ys, n, ctx);
    else grp_unset("CS_grpDrawPolygon");
}

/* 0x0022d788 size 16 */
void CS_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx)
{
    if (__CS_grpFillPolygon) __CS_grpFillPolygon(fb, xs, ys, n, ctx);
    else grp_unset("CS_grpFillPolygon");
}

/* 0x0022d798 size 24 */
void CS_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t src, intptr_t sx, intptr_t sy, void *ctx)
{
    if (__CS_grpCopyFrameBuffer) __CS_grpCopyFrameBuffer(dst, dx, dy, w, h, src, sx, sy, ctx);
    else grp_unset("CS_grpCopyFrameBuffer");
}

/* 0x0022d7b0 size 16 */
void CS_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx, intptr_t sy, void *ctx)
{
    if (__CS_grpCopyArea) __CS_grpCopyArea(fb, dx, dy, w, h, sx, sy, ctx);
    else grp_unset("CS_grpCopyArea");
}

/* 0x0022d7c0 size 16 */
void CS_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h)
{
    if (__CS_grpFlushLcd) __CS_grpFlushLcd(which, fb, x, y, w, h);
    else grp_unset("CS_grpFlushLcd");
}

/* 0x0022d7d0 size 16 */
intptr_t CS_grpGetDisplayInfo(intptr_t which, void *info)
{
    if (__CS_grpGetDisplayInfo) return __CS_grpGetDisplayInfo(which, info);
    grp_unset("CS_grpGetDisplayInfo");
    return 0;
}

/* 0x0022d7e0 size 16 */
uintptr_t CS_grpGetFont(intptr_t face, uintptr_t size, intptr_t style)
{
    if (__CS_grpGetFont) return __CS_grpGetFont(face, size, style);
    grp_unset("CS_grpGetFont");
    return 0;
}

/* 0x0022d7f0 size 16 */
uintptr_t CS_grpGetFontHeight(uintptr_t font)
{
    if (__CS_grpGetFontHeight) return __CS_grpGetFontHeight(font);
    grp_unset("CS_grpGetFontHeight");
    return 0;
}

/* 0x0022d800 size 16 */
intptr_t CS_grpGetStringWidth(uintptr_t font, const char *s, size_t len)
{
    if (__CS_grpGetStringWidth) return __CS_grpGetStringWidth(font, s, len);
    grp_unset("CS_grpGetStringWidth");
    return 0;
}

/* 0x0022d810 size 16 */
intptr_t CS_grpGetImageFrameBuffer(void *image)
{
    if (__CS_grpGetImageFrameBuffer) return __CS_grpGetImageFrameBuffer(image);
    grp_unset("CS_grpGetImageFrameBuffer");
    return 0;
}

/* 0x0022d820 size 16 */
intptr_t CS_grpCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len)
{
    if (__CS_grpCreateImage) return __CS_grpCreateImage(image_out, data, off, len);
    grp_unset("CS_grpCreateImage");
    return 0;
}

/* 0x0022d830 size 16 */
intptr_t CS_grpCreateImageEx(intptr_t *image_out, const void *data, intptr_t off, intptr_t len, intptr_t flags)
{
    if (__CS_grpCreateImageEx) return __CS_grpCreateImageEx(image_out, data, off, len, flags);
    grp_unset("CS_grpCreateImageEx");
    return 0;
}

/* 0x0022d840 size 16 */
intptr_t CS_grpCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a, intptr_t b)
{
    if (__CS_grpCreateImageWithFilename) return __CS_grpCreateImageWithFilename(image_out, name, a, b);
    grp_unset("CS_grpCreateImageWithFilename");
    return 0;
}

/* 0x0022d850 size 24 */
void CS_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawImage) __CS_grpDrawImage(fb, x, y, image, sx, sy, w, h, ctx);
    else grp_unset("CS_grpDrawImage");
}

/* 0x0022d868 size 16 */
void CS_grpDestroyImage(intptr_t image)
{
    if (__CS_grpDestroyImage) __CS_grpDestroyImage(image);
    else grp_unset("CS_grpDestroyImage");
}

/* 0x0022d878 size 16 */
void CS_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    if (__CS_grpDrawString) __CS_grpDrawString(fb, x, y, s, len, ctx);
    else grp_unset("CS_grpDrawString");
}

/* 0x0022d890 size 16 */
void CS_grpInitialize(intptr_t *fb_size, intptr_t *screen_size, intptr_t a, intptr_t b, intptr_t c, intptr_t d)
{
    if (__CS_grpInitialize) __CS_grpInitialize(fb_size, screen_size, a, b, c, d);
    else grp_unset("CS_grpInitialize");
}

/* 0x0022d8a0 size 16 */
void CS_grpUninitialize(void)
{
    if (__CS_grpUninitialize) __CS_grpUninitialize();
    else grp_unset("CS_grpUninitialize");
}

/* 0x0022d8b0 size 16 */
void CS_grpSetDeviceParam(intptr_t key, intptr_t *value)
{
    if (__CS_grpSetDeviceParam) __CS_grpSetDeviceParam(key, value);
    else grp_unset("CS_grpSetDeviceParam");
}

/* 0x0022d8c0 size 16 */
void CS_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h)
{
    if (__CS_grpSetDeviceRenderArea) __CS_grpSetDeviceRenderArea(x, y, w, h);
    else grp_unset("CS_grpSetDeviceRenderArea");
}

/* 0x0022d8d0 size 16 */
void CS_grpGetDeviceRenderArea(intptr_t *area)
{
    if (__CS_grpGetDeviceRenderArea) __CS_grpGetDeviceRenderArea(area);
    else grp_unset("CS_grpGetDeviceRenderArea");
}

/* 0x0022d8e0 size 16 */
intptr_t CS_grpGetImageProperty(intptr_t image, intptr_t prop)
{
    if (__CS_grpGetImageProperty) return __CS_grpGetImageProperty(image, prop);
    grp_unset("CS_grpGetImageProperty");
    return 0;
}

/* 0x0022d8f0 size 16 */
void CS_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    if (__CS_grpFillRound) __CS_grpFillRound(fb, x, y, r, ctx);
    else grp_unset("CS_grpFillRound");
}

/* 0x0022d900 size 16 */
void CS_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    if (__CS_grpFillEllipse) __CS_grpFillEllipse(fb, x, y, rx, ry, ctx);
    else grp_unset("CS_grpFillEllipse");
}

/* 0x0022d910 size 16 */
void CS_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx)
{
    if (__CS_grpFillRoundRect) __CS_grpFillRoundRect(fb, x, y, w, h, aw, ah, ctx);
    else grp_unset("CS_grpFillRoundRect");
}

/* 0x0022d920 size 16 */
void CS_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx)
{
    if (__CS_grpDrawRound) __CS_grpDrawRound(fb, x, y, r, ctx);
    else grp_unset("CS_grpDrawRound");
}

/* 0x0022d930 size 16 */
void CS_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx)
{
    if (__CS_grpDrawEllipse) __CS_grpDrawEllipse(fb, x, y, rx, ry, ctx);
    else grp_unset("CS_grpDrawEllipse");
}

/* 0x0022d940 size 16 */
void CS_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx)
{
    if (__CS_grpDrawRoundRect) __CS_grpDrawRoundRect(fb, x, y, w, h, aw, ah, ctx);
    else grp_unset("CS_grpDrawRoundRect");
}

/* 0x0022d950 size 16 */
void CS_grpBegin(void)
{
    if (__CS_grpBegin) __CS_grpBegin();
    else grp_unset("CS_grpBegin");
}

/* 0x0022d960 size 16 */
void CS_grpEnd(void)
{
    if (__CS_grpEnd) __CS_grpEnd();
    else grp_unset("CS_grpEnd");
}

/* 0x0022d970 size 16 */
intptr_t CS_grpCreateMask(intptr_t *mask_out, const void *data, intptr_t off, intptr_t len)
{
    if (__CS_grpCreateMask) return __CS_grpCreateMask(mask_out, data, off, len);
    grp_unset("CS_grpCreateMask");
    return 0;
}

/* 0x0022d980 size 16 */
intptr_t CS_grpCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt)
{
    if (__CS_grpCreateImageFromMemory) return __CS_grpCreateImageFromMemory(image_out, pixels, w, h, fmt);
    grp_unset("CS_grpCreateImageFromMemory");
    return 0;
}

/* 0x0022d990 size 16 */
intptr_t CS_grpCreateMaskFromMemory(intptr_t *mask_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt)
{
    if (__CS_grpCreateMaskFromMemory) return __CS_grpCreateMaskFromMemory(mask_out, pixels, w, h, fmt);
    grp_unset("CS_grpCreateMaskFromMemory");
    return 0;
}

/* 0x0022d9a0 size 40 */
void CS_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx)
{
    if (__CS_grpDrawImageWithMask) __CS_grpDrawImageWithMask(fb, x, y, image, mask, sx, sy, w, h, ctx);
    else grp_unset("CS_grpDrawImageWithMask");
}

/* 0x0022d9c8 size 16 */
void CS_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx)
{
    if (__CS_grpDrawStringByUTF8) __CS_grpDrawStringByUTF8(fb, x, y, s, len, ctx);
    else grp_unset("CS_grpDrawStringByUTF8");
}

/* 0x0022d9d8 size 16 */
intptr_t CS_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len)
{
    if (__CS_grpGetStringWidthByUTF8) return __CS_grpGetStringWidthByUTF8(font, s, len);
    grp_unset("CS_grpGetStringWidthByUTF8");
    return 0;
}

/* 0x0022d9e8 size 16 */
void CS_grpSetClipping(void *ctx)
{
    if (__CS_grpSetClipping) __CS_grpSetClipping(ctx);
    else grp_unset("CS_grpSetClipping");
}

/* 0x0022d9f8 size 16 */
intptr_t CS_grpCreateTextureDataFromSelfDecoder(const void *data, intptr_t len, void *out)
{
    if (__CS_grpCreateTextureDataFromSelfDecoder) return __CS_grpCreateTextureDataFromSelfDecoder(data, len, out);
    grp_unset("CS_grpCreateTextureDataFromSelfDecoder");
    return 0;
}

/* 0x0022d888 size 8 */
intptr_t CS_grpPostEvent(void)
{
    return 0;
}
