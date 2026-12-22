/* csogl.h - CSOGL, the OpenGL ES backend of the CS_grp* table
 * (renderer types 2/4/5/6, 0x233e34..0x237ca4). The shipped game runs with
 * renderer type 0 (CSFB), so this backend is not reached at run time; the
 * signatures follow src/platform/cs/cs_grp.h so InitializeApp can install it. */
#ifndef INOTIA_CSOGL_H
#define INOTIA_CSOGL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A CSOGL frame buffer / image texture (0x48 bytes): the first words mirror
 * CSFB_FRAMEBUFFER, +0x20 is the GL texture name. */
typedef struct CSOGL_FRAMEBUFFER {
    intptr_t nWidth;          /* +0x00 */
    intptr_t nHeight;         /* +0x08 */
    intptr_t nBytesPerLine;   /* +0x10 */
    intptr_t nBitsPerPixel;   /* +0x18 */
    intptr_t nTextureID;      /* +0x20: GL texture name, also the frame buffer id */
    intptr_t aExtra[4];       /* +0x28 */
} CSOGL_FRAMEBUFFER;

extern intptr_t __mainFrameBuffer;   /* 0x330c20 */
extern intptr_t g_renderArea[4];     /* 0x330bc0: x, y, w, h */
extern intptr_t TEXT_MAX_WIDTH_CANVAS; /* 0x330c30 */
extern intptr_t gScaleShiftFactor;   /* 0x330c48 */

void * CSOGL_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb);
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb);
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb);
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb);
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb);
intptr_t CSOGL_GRP_GET_FRAME_BUFFER_ID(intptr_t fb);
intptr_t CSOGL_grpGetScreenFrameBuffer(intptr_t which);
intptr_t CSOGL_grpCreateOffScreenFrameBuffer(intptr_t w, intptr_t h);
void CSOGL_grpDestroyOffScreenFrameBuffer(intptr_t fb);
void CSOGL_grpInitContext(void *ctx);
void CSOGL_grpSetContext(void *ctx, intptr_t key, void *value);
void CSOGL_grpGetContext(void *ctx, intptr_t key, void *value);
uintptr_t CSOGL_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b);
uintptr_t CSOGL_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a);
void CSOGL_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b);
void CSOGL_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx);
void CSOGL_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx);
void CSOGL_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx);
void CSOGL_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx);
void CSOGL_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx);
void CSOGL_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx);
void CSOGL_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t src, intptr_t sx, intptr_t sy, void *ctx);
void CSOGL_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx, intptr_t sy, void *ctx);
void CSOGL_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h);
intptr_t CSOGL_grpGetDisplayInfo(intptr_t which, void *info);
uintptr_t CSOGL_grpGetFont(intptr_t face, uintptr_t size, intptr_t style);
uintptr_t CSOGL_grpGetFontHeight(uintptr_t font);
intptr_t CSOGL_grpGetStringWidth(uintptr_t font, const char *s, size_t len);
intptr_t CSOGL_grpGetImageFrameBuffer(void *image);
intptr_t CSOGL_grpCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len);
intptr_t CSOGL_grpCreateImageEx(intptr_t *image_out, const void *data, intptr_t off, intptr_t len, intptr_t flags);
intptr_t CSOGL_grpCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a, intptr_t b);
void CSOGL_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx);
void CSOGL_grpDestroyImage(intptr_t image);
void CSOGL_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx);
void CSOGL_grpInitialize(intptr_t *fb_size, intptr_t *screen_size, intptr_t a, intptr_t b, intptr_t c, intptr_t d);
void CSOGL_grpUninitialize(void);
void CSOGL_grpSetDeviceParam(intptr_t key, intptr_t *value);
void CSOGL_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h);
void CSOGL_grpGetDeviceRenderArea(intptr_t *area);
intptr_t CSOGL_grpGetImageProperty(intptr_t image, intptr_t prop);
void CSOGL_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx);
void CSOGL_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx);
void CSOGL_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx);
void CSOGL_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx);
void CSOGL_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx);
void CSOGL_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, intptr_t aw, intptr_t ah, void *ctx);
void CSOGL_grpBegin(void);
void CSOGL_grpEnd(void);
intptr_t CSOGL_grpCreateMask(intptr_t *mask_out, const void *data, intptr_t off, intptr_t len);
intptr_t CSOGL_grpCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt);
intptr_t CSOGL_grpCreateMaskFromMemory(intptr_t *mask_out, const void *pixels, intptr_t w, intptr_t h, intptr_t fmt);
void CSOGL_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask, intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx);
void CSOGL_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx);
intptr_t CSOGL_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len);
void CSOGL_grpSetClipping(void *ctx);
intptr_t CSOGL_grpCreateTextureDataFromSelfDecoder(const void *data, intptr_t len, void *out);

/* __util* helpers shared by CSOGL (util.c) */
void     __utilGetRectOrigin2Screen(const int *rect, int *out);
void     __utilGetPtOrigin2Screen(const int *pt, int *out);
void     __utilGetPtScreen2Origin(const int *pt, int *out);
void     __utilSetClipping(const int *clip);
void     __utilResetClipping(const int *clip);
intptr_t __utilCreateImage(intptr_t *image_out, const void *data, intptr_t off, intptr_t len,
                           intptr_t isMask);
intptr_t __utilCreateImageWithFilename(intptr_t *image_out, const char *name, intptr_t a,
                                       intptr_t b, intptr_t baseDir);
intptr_t __utilCreateImageFromMemory(intptr_t *image_out, const void *pixels, intptr_t w,
                                     intptr_t h, intptr_t fmt, int isMask);
void     __utilDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len,
                          void *ctx);
intptr_t __utilGetStringWidth(uintptr_t font, const char *s, size_t len);
intptr_t __utilCreateTextureDataFromSelfDecoder(void *out, intptr_t data, int size, int arg3,
                                                int arg4);
intptr_t __utilCreateTextureDataFromMemory(void *out, const void *data, intptr_t size);
void     drawTexture(void);

#ifdef __cplusplus
}
#endif
#endif
