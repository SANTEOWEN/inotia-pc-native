/* sgl_extern_fallback.c - link-time stand-ins for what sgl_extern.h declares.
 *
 * Not decompiled code. The renderer is built before the modules that own these
 * symbols are merged; this file lets the executable link meanwhile.
 *
 *  - CS kernel / grp table / j* helpers (src/platform/cs, lane A): compiled only
 *    while src/platform/cs/cs.h does not exist. Those live in a static library,
 *    where a weak definition here would hide the real archive member, so they
 *    are switched off by header presence instead.
 *  - OriginalDisplay_Info and the Ino3_* hooks (game code, unassigned): weak, so
 *    the real definitions in src/game win as soon as they exist.
 */
#include "game/sgl/sgl_extern.h"
#include "game/todo.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(__has_include)
#if __has_include("platform/cs/cs.h")
#define SGL_HAVE_CS_LAYER 1
#endif
#endif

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
intptr_t CS_knlGetResourceID(const char *name, uintptr_t *size_out)
{
    (void)name;
    if (size_out) *size_out = 0;
    return -1;
}
intptr_t CS_knlGetResource(intptr_t id, unsigned char *buf, intptr_t buf_size)
{
    (void)id; (void)buf; (void)buf_size;
    return -1;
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
CS_grpFlushLcd_fn __CS_grpFlushLcd;
CS_grpGetDisplayInfo_fn __CS_grpGetDisplayInfo;
CS_grpGetPixelFromRGB_fn __CS_grpGetPixelFromRGB;

static uint32_t s_textPixels[512 * 64];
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

#if defined(__GNUC__) || defined(__clang__)
#define SGL_WEAK __attribute__((weak))
#else
#define SGL_WEAK
#endif

SGL_WEAK CS_DisplayInfo OriginalDisplay_Info = { 0, 480, 320, { 0, 0, 0, 0, 0 } };
SGL_WEAK void Ino3_ReapplyWorldSize(void) { INOTIA_TODO("Ino3_ReapplyWorldSize"); }
SGL_WEAK void Ino3_RelayoutForScreenChange(int oldWidth, int oldHeight, int newWidth, int newHeight,
                                           int immediate)
{
    (void)oldWidth; (void)oldHeight; (void)newWidth; (void)newHeight; (void)immediate;
    INOTIA_TODO("Ino3_RelayoutForScreenChange");
}
