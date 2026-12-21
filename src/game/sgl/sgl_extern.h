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

/* ---- CS kernel (memory, log, resources) ------------------------------- */
/* Handles are plain pointers in this build: CS_knlCalloc is calloc(1, n) and
 * CS_GETDPTR is the identity (both 0x269xxx). */
void *CS_knlCalloc(size_t size);
void *CS_knlCalloc_Internal(size_t size);
void *CS_knlAlloc(size_t size);
void  CS_knlFree(void *ptr);
void *CS_GETDPTR(void *handle);
int   CS_knlPrintk(const char *fmt, ...);
/* ResourceManager front end: returns the resource id, stores its size. */
intptr_t CS_knlGetResourceID(const char *name, size_t *size);
int      CS_knlGetResource(intptr_t id, unsigned char *dst, size_t size);

/* ---- CS graphics dispatch table (filled by InitializeApp / SGL_grpInitialize)
 * The framebuffer handle is opaque to CS; with SGL it is an SGL_ImageBuffer*. */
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

extern void    *(*__CS_GRP_GET_FRAME_BUFFER_POINTER)(void *fb);
extern intptr_t (*__CS_GRP_GET_FRAME_BUFFER_WIDTH)(void *fb);
extern intptr_t (*__CS_GRP_GET_FRAME_BUFFER_HEIGHT)(void *fb);
extern intptr_t (*__CS_GRP_GET_FRAME_BUFFER_BPL)(void *fb);
extern intptr_t (*__CS_GRP_GET_FRAME_BUFFER_BPP)(void *fb);
extern void    *(*__CS_GRP_GET_FRAME_BUFFER_ID)(void *fb);
extern void    *(*__CS_grpGetScreenFrameBuffer)(intptr_t index);
extern void    *(*__CS_grpCreateOffScreenFrameBuffer)(int width, int height);
extern void     (*__CS_grpDestroyOffScreenFrameBuffer)(void *fb);
extern void     (*__CS_grpFlushLcd)(intptr_t a, void *fb, intptr_t x, intptr_t y, intptr_t w, intptr_t h);
extern int      (*__CS_grpGetDisplayInfo)(intptr_t index, CS_grpDisplayInfo *info);
extern unsigned int (*__CS_grpGetPixelFromRGB)(unsigned char r, unsigned char g, unsigned char b);

/* Display description set up by the CS layer: shorts at +2 (width) and +4
 * (height) are the game's logical resolution. */
typedef struct CS_DisplayInfo {
    short nUnknown0;
    short nWidth;
    short nHeight;
    short aUnknown6[5];
} CS_DisplayInfo;
extern CS_DisplayInfo OriginalDisplay_Info;

/* ---- Java helpers (CWrapperData / CFont / CGameManager) --------------- */
int  jWD_GetDisplayWidth(void);
int  jWD_GetDisplayHeight(void);
void jRequestRender(void);
int64_t jMemory_getMaxMemory(void);
/* CSGLFont: text is drawn into a Java int[] ARGB buffer; the width of that
 * buffer comes back in the low 16 bits of the return value. */
int  jDrawText(const char *text, int len, int size, int style);
int  jDrawTextInRect(const char *text, int len, int size, int style, int align, int width, int wrap);
unsigned int *jGetPixelBufferPointer(void);
int  jGetStringWidth(const char *text, int len, int size, int style);
int  jGetStringWidthHeightInRect(const char *text, int len, int size, int style, int width,
                                 int *outWidth, int *outHeight, int wrap);

/* ---- game UI relayout hooks (called on screen-size change) ------------ */
void Ino3_ReapplyWorldSize(void);
void Ino3_RelayoutForScreenChange(int oldWidth, int oldHeight, int newWidth, int newHeight, int immediate);

#ifdef __cplusplus
}
#endif
#endif
