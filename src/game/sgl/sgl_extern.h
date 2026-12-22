/* sgl_extern.h - functions and globals the renderer uses but does not own.
 *
 * Lane B (renderer: SGL, GRP, GRPX, CSFB, CSOGL, pact, RenderCore,
 * textureStore) declares here what other modules implement, so its sources
 * compile on their own. Owners:
 *
 *   CS_knl*, CS_grp* table, CS_mda*, j* helpers -> src/platform/cs (cs.h, cs_grp.h, jni.h)
 *   MEM_*, CORE_*, MATH_*                      -> src/game/core
 *   FONT_*, InputLayer_*, Ino3_*, OriginalDisplay_Info -> game code (unassigned)
 *
 * When the CS layer is present its headers are used directly; the copy below
 * is only for building the renderer without it, and has the same types
 * (src/platform/cs/cs_grp.h is the contract). sgl_extern_fallback.c holds the
 * matching stand-in definitions.
 */
#ifndef INOTIA_SGL_EXTERN_H
#define INOTIA_SGL_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#if defined(__has_include)
#if __has_include("platform/cs/cs.h")
#define SGL_HAVE_CS_LAYER 1
#endif
#endif

#ifdef SGL_HAVE_CS_LAYER
#include "platform/cs/cs.h"
#include "platform/cs/jni.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SGL_HAVE_CS_LAYER
/* ---- CS kernel (memory, log, resources): src/platform/cs/cs.h -------- */
/* Handles are plain pointers in this build: CS_GETDPTR is the identity. */
void    *CS_knlCalloc(size_t n);
void    *CS_knlCalloc_Internal(size_t n);
void    *CS_knlAlloc(size_t n);
void     CS_knlFree(void *p);
void    *CS_GETDPTR(void *handle);
intptr_t CS_knlPrintk(const char *fmt, ...);
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out);
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size);
intptr_t CS_mdaVibrator(intptr_t on, intptr_t ms);

/* ---- CS graphics dispatch: copy of src/platform/cs/cs_grp.h ------------ */
/* X(return type, name, (parameters), (arguments)) */
#define SGL_CS_GRP_FUNCTIONS(X) \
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


#define SGL_CS_GRP_DECLARE(ret, name, params, args) \
    typedef ret (*CS_##name##_fn) params; \
    extern CS_##name##_fn __CS_##name; \
    ret CS_##name params;
SGL_CS_GRP_FUNCTIONS(SGL_CS_GRP_DECLARE)
#undef SGL_CS_GRP_DECLARE

/* ---- Java helpers: src/platform/cs/jni.h ------------------------------- */
int      jWD_GetInterpolateType(void);
intptr_t jWD_GetDisplayWidth(void);
intptr_t jWD_GetDisplayHeight(void);
void     jRequestRender(void);
intptr_t jMemory_getMaxMemory(void);
/* CSGLFont: text is drawn into an ARGB buffer (jGetPixelBufferPointer); the
 * width of that buffer comes back in the low 16 bits of jDrawText's result. */
uint32_t *jGetPixelBufferPointer(void);
intptr_t jGetStringWidth(const char *text, int len, int size, int style);
intptr_t jDrawText(const char *text, int len, int size, int style);
intptr_t jGetStringWidthHeightInRect(const char *text, int len, int size, int style, int rect_w,
                                     int *out_w, int *out_h, int wrap_mode);
intptr_t jDrawTextInRect(const char *text, int len, int size, int style, int align, int rect_w,
                         int wrap_mode);
#endif /* !SGL_HAVE_CS_LAYER */

/* The record CS_grpGetDisplayInfo fills (int words). Name invented. */
typedef struct CS_grpDisplayInfo {
    int nBitsPerPixel;   /* +0x00 */
    int nColorBits;      /* +0x04: SGL stores 16 */
    int nWidth;          /* +0x08 */
    int nHeight;         /* +0x0c */
    int nBytesPerLine;   /* +0x10 */
    int nReserved;       /* +0x14 */
    int nRedMask;        /* +0x18 */
    int nBlueMask;       /* +0x1c */
    int nGreenMask;      /* +0x20 */
} CS_grpDisplayInfo;

/* Display description filled by OriginalDisplay_ConfigInfo (0x14b18c):
 * shorts at +2 (width) and +4 (height) are the game's logical resolution. */
typedef struct CS_DisplayInfo {
    short nUnknown0;
    short nWidth;
    short nHeight;
    short aUnknown6[5];
} CS_DisplayInfo;
extern CS_DisplayInfo OriginalDisplay_Info;

/* ---- game core: src/game/core ----------------------------------------- */
void *MEM_Malloc(size_t nSize);
void  MEM_Free(void *p);
void  CORE_sleep(int ms);
int   MATH_Min(int a, int b);
int   MATH_Max(int a, int b);
int   MATH_Abs(int a);
int   RES_LoadToPool(const char *szName, uint8_t **ppData, int *pnSize);

/* ---- game code ---------------------------------------------------------- */
void Ino3_ReapplyWorldSize(void);
void Ino3_RelayoutForScreenChange(int oldWidth, int oldHeight, int newWidth, int newHeight,
                                  int immediate);
void InputLayer_ApplySafeInsets(void);
/* InitializeApp's screen size (g_screenWidth / g_screenHeight getters) */
int  GetScreenWidth(void);
int  GetScreenHeight(void);

#ifdef __cplusplus
}
#endif
#endif
