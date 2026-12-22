/* sgl_extern.h - functions and globals the renderer uses but does not own.
 *
 * Lane B (renderer) declares here what other modules implement, so the SGL
 * sources compile on their own. When the owning module's header lands, the
 * matching block below must be replaced by an #include of that header.
 *
 *   CS_knl*, CS_GETDPTR, __CS_grp* pointers, OriginalDisplay_Info  -> src/platform/cs (lane A)
 *   j* font/display/memory helpers                                 -> src/platform/cs (lane A)
 *   Ino3_* relayout hooks                                          -> game UI code (unassigned)
 *
 * Signatures come from the arm64 code (argument registers and their widths)
 * and, for the j* helpers, from the Java method descriptors in
 * docs/jni-calls.tsv. Java `int` is `int` here.
 */
#ifndef INOTIA_SGL_EXTERN_H
#define INOTIA_SGL_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- CS kernel (memory, log, resources): src/platform/cs/cs.h -------- */
/* Handles are plain pointers in this build: CS_knlCalloc is calloc(1, n) and
 * CS_GETDPTR is the identity (both 0x269xxx).
 * OPEN: lane A declares CS_GETDPTR(void); the arm64 code passes the handle in
 * x0 and uses the result, so it is declared with its argument here. */
void    *CS_knlCalloc(size_t n);
void    *CS_knlCalloc_Internal(size_t n);
void    *CS_knlAlloc(size_t n);
void     CS_knlFree(void *p);
void    *CS_GETDPTR(void *handle);
intptr_t CS_knlPrintk(const char *fmt, ...);
/* ResourceManager front end: returns the resource id, stores its size. */
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out);
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size);

/* ---- CS graphics dispatch table: src/platform/cs/cs_grp.h -------------- */
/* Same typedefs as lane A's CS_GRP_FUNCTIONS table (subset SGL fills). */
typedef void    *(*CS_GRP_GET_FRAME_BUFFER_POINTER_fn)(intptr_t fb);
typedef intptr_t (*CS_GRP_GET_FRAME_BUFFER_WIDTH_fn)(intptr_t fb);
typedef intptr_t (*CS_GRP_GET_FRAME_BUFFER_HEIGHT_fn)(intptr_t fb);
typedef intptr_t (*CS_GRP_GET_FRAME_BUFFER_BPL_fn)(intptr_t fb);
typedef intptr_t (*CS_GRP_GET_FRAME_BUFFER_BPP_fn)(intptr_t fb);
typedef intptr_t (*CS_GRP_GET_FRAME_BUFFER_ID_fn)(intptr_t fb);
typedef intptr_t (*CS_grpGetScreenFrameBuffer_fn)(intptr_t which);
typedef intptr_t (*CS_grpCreateOffScreenFrameBuffer_fn)(intptr_t w, intptr_t h);
typedef void     (*CS_grpDestroyOffScreenFrameBuffer_fn)(intptr_t fb);
typedef void     (*CS_grpFlushLcd_fn)(intptr_t which, intptr_t fb, int x, int y, int w, int h);
typedef intptr_t (*CS_grpGetDisplayInfo_fn)(intptr_t which, void *info);
typedef uintptr_t (*CS_grpGetPixelFromRGB_fn)(intptr_t r, intptr_t g, intptr_t b);
extern CS_GRP_GET_FRAME_BUFFER_POINTER_fn __CS_GRP_GET_FRAME_BUFFER_POINTER;
extern CS_GRP_GET_FRAME_BUFFER_WIDTH_fn __CS_GRP_GET_FRAME_BUFFER_WIDTH;
extern CS_GRP_GET_FRAME_BUFFER_HEIGHT_fn __CS_GRP_GET_FRAME_BUFFER_HEIGHT;
extern CS_GRP_GET_FRAME_BUFFER_BPL_fn __CS_GRP_GET_FRAME_BUFFER_BPL;
extern CS_GRP_GET_FRAME_BUFFER_BPP_fn __CS_GRP_GET_FRAME_BUFFER_BPP;
extern CS_GRP_GET_FRAME_BUFFER_ID_fn __CS_GRP_GET_FRAME_BUFFER_ID;
extern CS_grpGetScreenFrameBuffer_fn __CS_grpGetScreenFrameBuffer;
extern CS_grpCreateOffScreenFrameBuffer_fn __CS_grpCreateOffScreenFrameBuffer;
extern CS_grpDestroyOffScreenFrameBuffer_fn __CS_grpDestroyOffScreenFrameBuffer;
extern CS_grpFlushLcd_fn __CS_grpFlushLcd;
extern CS_grpGetDisplayInfo_fn __CS_grpGetDisplayInfo;
extern CS_grpGetPixelFromRGB_fn __CS_grpGetPixelFromRGB;

/* The record SGL_grpGetDisplayInfo fills (int words). Name invented. */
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

/* Display description set up by the CS layer: shorts at +2 (width) and +4
 * (height) are the game's logical resolution. OPEN: not yet defined by lane A. */
typedef struct CS_DisplayInfo {
    short nUnknown0;
    short nWidth;
    short nHeight;
    short aUnknown6[5];
} CS_DisplayInfo;
extern CS_DisplayInfo OriginalDisplay_Info;

/* ---- Java helpers: src/platform/cs/jni.h ------------------------------- */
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

/* ---- game UI relayout hooks (called on screen-size change) ------------ */
void Ino3_ReapplyWorldSize(void);
void Ino3_RelayoutForScreenChange(int oldWidth, int oldHeight, int newWidth, int newHeight,
                                  int immediate);

#ifdef __cplusplus
}
#endif
#endif
