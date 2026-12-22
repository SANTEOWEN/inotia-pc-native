/* csfb.h - CSFB, the software frame-buffer backend of the CS_grp* table. */
#ifndef INOTIA_CSFB_H
#define INOTIA_CSFB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A frame buffer (0x28 bytes, CSFB_grpCreateOffScreenFrameBuffer). */
typedef struct CSFB_FRAMEBUFFER {
    intptr_t nWidth;          /* +0x00 */
    intptr_t nHeight;         /* +0x08 */
    intptr_t nBytesPerLine;   /* +0x10 */
    intptr_t nBitsPerPixel;   /* +0x18 */
    void    *hPixels;         /* +0x20: allocator handle, also the frame buffer id */
} CSFB_FRAMEBUFFER;

/* An image (0x48 bytes): a frame buffer and properties 1..3
 * (CSFB_grpGetImageProperty), which nothing in this backend sets. */
typedef struct CSFB_IMAGE {
    intptr_t hFrameBuffer;    /* +0x00 */
    intptr_t aProperty[8];    /* +0x08 */
} CSFB_IMAGE;

/* The CS graphics context (GRP_MainContext, 0x60 bytes) as CSFB_grpInitContext
 * sets it up. nParamN is the value of CSFB_grpSetContext key N where its
 * meaning is not known. */
typedef struct CSFB_CONTEXT {
    int   nReserved0;    /* +0x00 */
    int   nClipLeft;     /* +0x04: key 0 copies +0x04..+0x23; -1 = no clip */
    int   nClipTop;      /* +0x08 */
    int   nClipRight;    /* +0x0c: exclusive */
    int   nClipBottom;   /* +0x10 */
    int   nParam1;       /* +0x14 */
    int   nParam2;       /* +0x18 */
    int   nColor;        /* +0x1c: key 3 */
    int   nAlpha;        /* +0x20: key 4, also stored as key 6 */
    int   nTranslateX;   /* +0x24: key 10 */
    int   nTranslateY;   /* +0x28 */
    int   nPad2c;
    void *pFont;         /* +0x30: key 5 */
    int   nParam6;       /* +0x38 */
    int   nParam6Pad;    /* +0x3c */
    int   nParam7;       /* +0x40 */
    int   nParam8;       /* +0x44 */
    int   nScaleX;       /* +0x48: key 11, 20.12 fixed point */
    int   nScaleY;       /* +0x4c */
    int   nParam12;      /* +0x50: non-zero selects the alternate blit routine */
    int   nParam13;      /* +0x54: non-zero selects the transformed blit */
    int   nParam14;      /* +0x58 */
    int   nPad5c;
} CSFB_CONTEXT;

extern intptr_t __DEVICE_X, __DEVICE_Y, __DEVICE_HEIGHT;
extern intptr_t __VIEWPORT_WIDTH, __VIEWPORT_HEIGHT;
extern intptr_t __ORIGIN_WIDTH, __ORIGIN_HEIGHT;
extern intptr_t __viewType;

void CSFB_grpInitialize(intptr_t *originSize, intptr_t *screenSize, intptr_t allocators,
                        intptr_t pixels, intptr_t bpp32, intptr_t viewType);
void CSFB_grpUninitialize(void);
void CSFB_WIPI_Version(char *out);
void CSFB_grpSetDeviceParam(intptr_t key, intptr_t *value);
void CSFB_grpSetDeviceRenderArea(intptr_t x, intptr_t y, intptr_t w, intptr_t h);
void CSFB_grpGetDeviceRenderArea(intptr_t *area);
void CSFB_grpInitContext(void *context);
void CSFB_grpSetContext(void *context, intptr_t key, void *value);
void CSFB_grpGetContext(void *context, intptr_t key, void *value);
uintptr_t CSFB_grpGetFont(intptr_t face, uintptr_t size, intptr_t style);
uintptr_t CSFB_grpGetFontHeight(uintptr_t font);
intptr_t CSFB_grpGetScreenFrameBuffer(intptr_t which);
intptr_t CSFB_grpCreateOffScreenFrameBuffer(intptr_t width, intptr_t height);
void CSFB_grpDestroyOffScreenFrameBuffer(intptr_t fb);
void CSFB_grpCopyFrameBuffer(intptr_t dst, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h,
                             intptr_t src, intptr_t sx, intptr_t sy, void *ctx);
void CSFB_grpGetRGBFromPixel(uintptr_t pixel, uintptr_t *r, uintptr_t *g, uintptr_t *b);
uintptr_t CSFB_grpGetPixelFromRGB(intptr_t r, intptr_t g, intptr_t b);
uintptr_t CSFB_grpGetPixelFromRGBA(intptr_t r, intptr_t g, intptr_t b, intptr_t a);
intptr_t CSFB_grpGetImageFrameBuffer(void *image);
void    *CSFB_GRP_GET_FRAME_BUFFER_POINTER(intptr_t fb);
intptr_t CSFB_GRP_GET_FRAME_BUFFER_WIDTH(intptr_t fb);
intptr_t CSFB_GRP_GET_FRAME_BUFFER_HEIGHT(intptr_t fb);
intptr_t CSFB_GRP_GET_FRAME_BUFFER_BPL(intptr_t fb);
intptr_t CSFB_GRP_GET_FRAME_BUFFER_BPP(intptr_t fb);
intptr_t CSFB_GRP_GET_FRAME_BUFFER_ID(intptr_t fb);
intptr_t CSFB_grpGetImageProperty(intptr_t image, intptr_t prop);
intptr_t CSFB_grpCreateImage(intptr_t *imageOut, const void *data, intptr_t off, intptr_t len);
intptr_t CSFB_grpCreateImageEx(intptr_t *imageOut, const void *data, intptr_t off, intptr_t len,
                               intptr_t flags);
intptr_t CSFB_grpCreateImageWithFilename(intptr_t *imageOut, const char *name, intptr_t off,
                                         intptr_t flags);
void CSFB_grpDestroyImage(intptr_t image);
void CSFB_grpFillRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx);
void CSFB_grpFillPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx);
void CSFB_grpFillRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx);
void CSFB_grpFillEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx);
void CSFB_grpFillRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                           intptr_t aw, intptr_t ah, void *ctx);
void CSFB_grpDrawRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h, void *ctx);
void CSFB_grpDrawLine(intptr_t fb, intptr_t x1, intptr_t y1, intptr_t x2, intptr_t y2, void *ctx);
void CSFB_grpDrawPolygon(intptr_t fb, intptr_t *xs, intptr_t *ys, intptr_t n, void *ctx);
void CSFB_grpDrawRound(intptr_t fb, intptr_t x, intptr_t y, intptr_t r, void *ctx);
void CSFB_grpDrawEllipse(intptr_t fb, intptr_t x, intptr_t y, intptr_t rx, intptr_t ry, void *ctx);
void CSFB_grpDrawRoundRect(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                           intptr_t aw, intptr_t ah, void *ctx);
void CSFB_grpDrawImage(intptr_t fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h,
                       intptr_t image, intptr_t sx, intptr_t sy, void *ctx);
void CSFB_grpPutPixel(intptr_t fb, intptr_t x, intptr_t y, void *ctx);
void CSFB_grpBegin(void);
void CSFB_grpEnd(void);
intptr_t CSFB_grpCreateMask(intptr_t *maskOut, const void *data, intptr_t off, intptr_t len);
intptr_t CSFB_grpCreateImageFromMemory(intptr_t *imageOut, const void *pixels, intptr_t w,
                                       intptr_t h, intptr_t fmt);
intptr_t CSFB_grpCreateMaskFromMemory(intptr_t *maskOut, const void *pixels, intptr_t w,
                                      intptr_t h, intptr_t fmt);
void CSFB_grpDrawImageWithMask(intptr_t fb, intptr_t x, intptr_t y, intptr_t image, intptr_t mask,
                               intptr_t sx, intptr_t sy, intptr_t w, intptr_t h, void *ctx);
void CSFB_grpDrawStringByUTF8(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len,
                              void *ctx);
intptr_t CSFB_grpGetStringWidthByUTF8(uintptr_t font, const char *s, size_t len);
void CSFB_grpDrawString(intptr_t fb, intptr_t x, intptr_t y, const char *s, size_t len, void *ctx);
intptr_t CSFB_grpGetStringWidth(uintptr_t font, const char *s, size_t len);
void CSFB_grpCopyArea(intptr_t fb, intptr_t dx, intptr_t dy, intptr_t w, intptr_t h, intptr_t sx,
                      intptr_t sy, void *ctx);
void CSFB_grpFlushLcd(intptr_t which, intptr_t fb, int x, int y, int w, int h);
intptr_t CSFB_grpGetDisplayInfo(intptr_t which, void *info);

#ifdef __cplusplus
}
#endif
#endif
