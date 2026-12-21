/* cs_grp.h - CS_grp* graphics dispatch.
 *
 * In libgame.so every CS_grp* function is a 16-byte trampoline that jumps
 * through a global function pointer named __CS_grp* (e.g. CS_grpDrawLine ->
 * __CS_grpDrawLine). InitializeApp() fills the table with the CSFB_grp*
 * (software frame buffer, renderer types 0/1) or CSOGL_grp* (OpenGL, renderer
 * types 2/4/5/6) backend. The game runs with renderer type 0 (getWrapperData),
 * i.e. the CSFB_* set.
 *
 * This header is the contract between the dispatcher (here) and whoever ports
 * CSFB_* / CSOGL_* and InitializeApp: the backend functions must have exactly
 * these types. Argument lists come from the CSFB_ / CSOGL_ definitions and the
 * call sites in GRP.c, ERR.c and InitializeApp.c ("long" -> intptr_t).
 * A frame buffer is an opaque handle (intptr_t); a context is a pointer to the
 * game's context block (GRP_MainContext). */
#ifndef INOTIA_CS_GRP_H
#define INOTIA_CS_GRP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* X(return type, name, (parameters), (arguments)) */
#define CS_GRP_FUNCTIONS(X) \
    X(void *,   GRP_GET_FRAME_BUFFER_POINTER, (intptr_t fb), (fb)) \
    X(intptr_t, GRP_GET_FRAME_BUFFER_WIDTH, (intptr_t fb), (fb)) \
    X(intptr_t, GRP_GET_FRAME_BUFFER_HEIGHT, (intptr_t fb), (fb)) \
    X(intptr_t, GRP_GET_FRAME_BUFFER_BPL, (intptr_t fb), (fb)) \
    X(intptr_t, GRP_GET_FRAME_BUFFER_BPP, (intptr_t fb), (fb)) \
    X(intptr_t, GRP_GET_FRAME_BUFFER_ID, (intptr_t fb), (fb)) \
    X(intptr_t, grpGetScreenFrameBuffer, (intptr_t which), (which)) \
    X(intptr_t, grpCreateOffScreenFrameBuffer, (intptr_t w, intptr_t h), (w, h)) \
    X(void,     grpDestroyOffScreenFrameBuffer, (intptr_t fb), (fb)) \
    X(void,     grpInitContext, (void *ctx), (ctx)) \
    X(void,     grpSetContext, (void *ctx, intptr_t key, void *value), (ctx, key, value)) \
    X(void,     grpGetContext, (void *ctx, intptr_t key, void *value), (ctx, key, value)) \
    X(uintptr_t, grpGetPixelFromRGB, (intptr_t r, intptr_t g, intptr_t b), (r, g, b)) \
    X(uintptr_t, grpGetPixelFromRGBA, (intptr_t r, intptr_t g, intptr_t b, intptr_t a), (r, g, b, a)) \
    X(void,     grpGetRGBFromPixel, (uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b), (pixel, r, g, b)) \
    X(void,     grpPutPixel, (intptr_t fb, intptr_t x, intptr_t y, void *ctx), (fb, x, y, ctx)) \
    X(void,     grpDrawLine, (intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx), (fb, x1, y1, x2, y2, ctx)) \
    X(void,     grpDrawRect, (intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx), (fb, x, y, w, h, ctx)) \
    X(void,     grpFillRect, (intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx), (fb, x, y, w, h, ctx)) \
    X(void,     grpDrawPolygon, (intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx), (fb, xs, ys, n, ctx)) \
    X(void,     grpFillPolygon, (intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx), (fb, xs, ys, n, ctx)) \
    X(void,     grpCopyFrameBuffer, (intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t src, intptr_t sx, intptr_t sy, void *ctx), (dst, dx, dy, w, h, src, sx, sy, ctx)) \
    X(void,     grpCopyArea, (intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx, intptr_t sy, void *ctx), (fb, dx, dy, w, h, sx, sy, ctx)) \
    X(void,     grpFlushLcd, (intptr_t which, intptr_t fb, int x, int y, int w, int h), (which, fb, x, y, w, h)) \
    X(intptr_t, grpGetDisplayInfo, (intptr_t which, void *info), (which, info)) \
    X(uintptr_t, grpGetFont, (intptr_t face, uintptr_t size, intptr_t style), (face, size, style)) \
    X(uintptr_t, grpGetFontHeight, (uintptr_t font), (font)) \
    X(intptr_t, grpGetStringWidth, (uintptr_t font, const char *s, size_t len), (font, s, len)) \
    X(intptr_t, grpGetImageFrameBuffer, (void *image), (image)) \
    X(intptr_t, grpCreateImage, (intptr_t *image_out, const void *data, intptr_t off, intptr_t len), (image_out, data, off, len)) \
    X(intptr_t, grpCreateImageEx, (intptr_t *image_out, const void *data, intptr_t off, intptr_t len, intptr_t flags), (image_out, data, off, len, flags)) \
    X(intptr_t, grpCreateImageWithFilename, (intptr_t *image_out, const char *name, intptr_t a, intptr_t b), (image_out, name, a, b)) \
    X(void,     grpDrawImage, (intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx), (fb, x, y, image, sx, sy, w, h, ctx)) \
    X(void,     grpDestroyImage, (intptr_t image), (image)) \
    X(void,     grpDrawString, (intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx), (fb, x, y, s, len, ctx)) \
    X(void,     grpInitialize, (intptr_t *fb_size, intptr_t *screen_size, intptr_t a, intptr_t b, intptr_t c, intptr_t d), (fb_size, screen_size, a, b, c, d)) \
    X(void,     grpUninitialize, (void), ()) \
    X(void,     grpSetDeviceParam, (intptr_t key, intptr_t *value), (key, value)) \
    X(void,     grpSetDeviceRenderArea, (intptr_t x, intptr_t y, intptr_t w, intptr_t h), (x, y, w, h)) \
    X(void,     grpGetDeviceRenderArea, (intptr_t *area), (area)) \
    X(intptr_t, grpGetImageProperty, (intptr_t image, intptr_t prop), (image, prop)) \
    X(void,     grpFillRound, (intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx), (fb, x, y, r, ctx)) \
    X(void,     grpFillEllipse, (intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx), (fb, x, y, rx, ry, ctx)) \
    X(void,     grpFillRoundRect, (intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx), (fb, x, y, w, h, aw, ah, ctx)) \
    X(void,     grpDrawRound, (intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx), (fb, x, y, r, ctx)) \
    X(void,     grpDrawEllipse, (intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx), (fb, x, y, rx, ry, ctx)) \
    X(void,     grpDrawRoundRect, (intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx), (fb, x, y, w, h, aw, ah, ctx)) \
    X(void,     grpBegin, (void), ()) \
    X(void,     grpEnd, (void), ()) \
    X(intptr_t, grpCreateMask, (intptr_t *mask_out, const void *data, intptr_t off, intptr_t len), (mask_out, data, off, len)) \
    X(intptr_t, grpCreateImageFromMemory, (intptr_t *image_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt), (image_out, pixels, w, h, fmt)) \
    X(intptr_t, grpCreateMaskFromMemory, (intptr_t *mask_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt), (mask_out, pixels, w, h, fmt)) \
    X(void,     grpDrawImageWithMask, (intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx), (fb, x, y, image, mask, sx, sy, w, h, ctx)) \
    X(void,     grpDrawStringByUTF8, (intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx), (fb, x, y, s, len, ctx)) \
    X(intptr_t, grpGetStringWidthByUTF8, (uintptr_t font, const char *s, size_t len), (font, s, len)) \
    X(void,     grpSetClipping, (void *ctx), (ctx)) \
    X(intptr_t, grpCreateTextureDataFromSelfDecoder, (const void *data, intptr_t len, void *out), (data, len, out))

/* The dispatch table: __CS_<name> pointers (filled by InitializeApp) and the
 * CS_<name> trampolines. */
#define CS_GRP_DECLARE(ret, name, params, args) \
    typedef ret (*CS_##name##_fn) params; \
    extern CS_##name##_fn __CS_##name; \
    ret CS_##name params;
CS_GRP_FUNCTIONS(CS_GRP_DECLARE)
#undef CS_GRP_DECLARE

/* Never part of the table: returns 0 in the original. */
intptr_t CS_grpPostEvent(void);

#ifdef __cplusplus
}
#endif
#endif
