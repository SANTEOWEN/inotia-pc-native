/* GRP.c - software 2D renderer drawing into the CS screen frame buffer.
 *
 * Port notes:
 * - The 4-byte-per-pixel paths of the arm64 build stored 8-byte `long`s per
 *   pixel (a 32-bit-era `unsigned long *`); they are written with uint32_t
 *   here. They never run on this platform: the SGL frame buffer is RGB565.
 * - A filter blend of one pixel appears inlined in every drawing loop; it is
 *   the body of GRP_CopyPixel_Filter2 and is written as GRP_BlendPixel.
 */
#include "grp.h"
#include "grpx.h"
#include "sgl_extern.h"

#include <string.h>

int       GRP_nRedMask;                      /* 0x2dfbf4 */
int       GRP_nGreenMask;                    /* 0x2dfbf8 */
int       GRP_nBlueMask;                     /* 0x2dfbfc */
int       GRP_nBPP;                          /* 0x2dfc00: bytes per pixel */
int       GRP_nDisplayBX;                    /* 0x2dfc04 */
int       GRP_nClipBX;                       /* 0x2dfc08 */
int       GRP_nDisplayBY;                    /* 0x2dfc0c */
int       GRP_nClipBY;                       /* 0x2dfc10 */
int       GRP_nDisplayEX;                    /* 0x2dfc14 */
int       GRP_nClipEX;                       /* 0x2dfc18 */
int       GRP_nDisplayEY;                    /* 0x2dfc1c */
int       GRP_nClipEY;                       /* 0x2dfc20 */
int       GRP_nDisplayW;                     /* 0x2dfc24 */
int       GRP_nDisplayH;                     /* 0x2dfc28 */
intptr_t  GRP_MainFrameBuffer;               /* 0x2dfc30 */
int       GRP_nBPL;                          /* 0x2dfc38: bytes per line */
int       GRP_nScreenWidth;                  /* 0x2dfc3c */
int       GRP_nScreenHeight;                 /* 0x2dfc40 */
intptr_t  GRP_BackFrameBuffer;               /* 0x2dfc48 */
void     *GRP_pScreenBufferForRotation;      /* 0x2dfc50 */
unsigned char GRP_MainContext[96];           /* 0x2dfc58: CS_grpInitContext block */
GRP_GETPIXELFROMRGB_FUNC GRP_procGetPixelFromRGB;   /* 0x2dfcb8 */
GRP_GETRGBFROMPIXEL_FUNC GRP_procGetRGBFromPixel;   /* 0x2dfcc0 */
GRP_CONVERTPALETTE_FUNC  GRP_procConvertPalette;    /* 0x2dfcc8 */
uint64_t  GRP_nColor;                        /* 0x2dfcd0: current pixel value */
unsigned char GRP_nColorToneCount;           /* 0x2dfcd8 */
unsigned char GRP_pColorToneList[GRP_COLORTONE_MAX];  /* 0x2dfcd9 */
int       GRP_pColorToneParam[GRP_COLORTONE_MAX];     /* 0x2dfce0 */
unsigned char GRP_nColorToneAddFailCount;    /* 0x2dfcf0 */
int       GRP_nAntennaHeight;                /* 0x2dfcf4: unused here */
unsigned char GRP_pExtraPalette[1024];       /* 0x2dfcf8: unused here */
short     GRP_nGamma;                        /* 0x2e00f8: unused here */
unsigned char GRP_nRedRate;                  /* 0x2e00fa: unused here */
unsigned char GRP_nGreenRate;                /* 0x2e00fb */
unsigned char GRP_nBlueRate;                 /* 0x2e00fc */
short     GRP_pAlpha[GRP_FILTER_MAX];        /* 0x2e00fe: GRP_AddAlpha, 0..256 */
unsigned char GRP_nAlphaIndex;               /* 0x2e0106: filter being built */
unsigned char GRP_nFilterCount;              /* 0x2e0107 */
unsigned char GRP_nFilterFailureCount;       /* 0x2e0108 */
unsigned char GRP_bFilterChanged;            /* 0x2e0109 */
unsigned char *GRP_pDefinedFilter[GRP_FILTER_TYPES];  /* 0x2e0110 */
GRP_FILTER_FUNC GRP_fpFilter[GRP_FILTER_TYPES];       /* 0x2e01b0 */
unsigned char GRP_pFilterType[GRP_FILTER_MAX];        /* 0x2e0250 */
unsigned char GRP_pFilter[32][32];           /* 0x2e0254: [dst >> 3][src >> 3] */

#define GRP_FRAME_PIXELS(fb) ((unsigned char *)CS_GRP_GET_FRAME_BUFFER_POINTER(fb))

/* The filter blend of one destination pixel with a source colour. */
static unsigned int GRP_BlendPixel(unsigned int dst, int r, int g, int b)
{
    int dr, dg, db;

    GRP_procGetRGBFromPixel(dst, &dr, &dg, &db);
    return GRP_procGetPixelFromRGB(GRP_pFilter[dr >> 3][r >> 3], GRP_pFilter[dg >> 3][g >> 3],
                                   GRP_pFilter[db >> 3][b >> 3]);
}

/* 0x001452f4 size 60 */
unsigned int GRP_GetPixelFromRGB_565(int r, int g, int b)
{
    return (GRP_nGreenMask & (g << 3)) | (GRP_nRedMask & (r << 8)) |
           (GRP_nBlueMask & ((unsigned int)b >> 3));
}

/* 0x00145330 size 36 */
void GRP_GetRGBFromPixel_565(unsigned int pixel, int *r, int *g, int *b)
{
    *r = (pixel >> 8) & 0xf8;
    *g = (pixel >> 3) & 0xfc;
    *b = (pixel & 0x1f) << 3;
}

/* 0x00145354 size 12 */
void GRP_ConvertPalette_565(void *dst, const void *src, int count)
{
    memcpy(dst, src, (size_t)(count << 1));
}

/* 0x00145360 size 32 */
unsigned int GRP_GetPixelFromRGB_Default(int r, int g, int b)
{
    return (unsigned int)CS_grpGetPixelFromRGB(r, g, b);
}

/* 0x00145380 size 8 */
void GRP_GetRGBFromPixel_Default(unsigned int pixel, int *r, int *g, int *b)
{
    uintptr_t cr, cg, cb;

    CS_grpGetRGBFromPixel(pixel, &cr, &cg, &cb);
    *r = (int)cr;
    *g = (int)cg;
    *b = (int)cb;
}

/* 0x00145388 size 208: 565 palette entries -> the frame buffer's format */
void GRP_ConvertPalette_Default(void *dst, const void *src, int count)
{
    const unsigned char *in = (const unsigned char *)src;
    unsigned char *out = (unsigned char *)dst;
    unsigned int pixel = 0;

    for (; count > 0; count--) {
        memcpy(&pixel, in, (size_t)GRP_nBPP);
        pixel = (unsigned int)CS_grpGetPixelFromRGB((pixel >> 8) & 0xf8, (pixel >> 3) & 0xfc,
                                                    (pixel & 0x1f) << 3);
        memcpy(out, &pixel, (size_t)GRP_nBPP);
        in += 2;
        out += GRP_nBPP;
    }
}

/* 0x00145458 size 196: clip to the rectangle spanned by two corners */
void GRP_SetClip(int x1, int y1, int x2, int y2)
{
    int minX = x2 <= x1 ? x2 : x1;
    int maxX = x1 <= x2 ? x2 : x1;
    int minY = y2 <= y1 ? y2 : y1;
    int maxY = y1 <= y2 ? y2 : y1;

    GRP_nClipBX = MATH_Max(GRP_nDisplayBX, minX);
    GRP_nClipBY = MATH_Max(GRP_nDisplayBY, minY);
    GRP_nClipEX = MATH_Min(GRP_nDisplayEX, maxX);
    GRP_nClipEY = MATH_Min(GRP_nDisplayEY, maxY);
}

/* 0x0014551c size 100 */
void GRP_ResetClip(void)
{
    GRP_nClipBX = GRP_nDisplayBX;
    GRP_nClipBY = GRP_nDisplayBY;
    GRP_nClipEX = GRP_nDisplayEX;
    GRP_nClipEY = GRP_nDisplayEY;
}

/* 0x00145580 size 92 */
void GRP_SetDisplayArea(int x, int y, int w, int h)
{
    GRP_nDisplayBX = x;
    GRP_nDisplayBY = y;
    GRP_nDisplayW = w;
    GRP_nDisplayH = h;
    GRP_nDisplayEX = x + w - 1;
    GRP_nDisplayEY = y + h - 1;
}

/* 0x001455dc size 776
 * The back buffer and the rotation buffer are square (width x width) so a
 * frame can be turned by 90 degrees in place (GRP_CopyFrameBuffer90). PORT: the
 * back buffer has the lines of the main one, of which the game uses a part; the
 * rotation buffer, which nothing uses, stays at the original's size. */
int GRP_Initialize(void)
{
    CS_grpDisplayInfo info;
    int bits, nLine;

    CS_grpGetDisplayInfo(0, &info);
    GRP_MainFrameBuffer = CS_grpGetScreenFrameBuffer(0);
    if (GRP_MainFrameBuffer == 0)
        return 0;

    bits = MATH_Min((int)CS_GRP_GET_FRAME_BUFFER_BPP(GRP_MainFrameBuffer), info.nBitsPerPixel);
    GRP_nBPP = bits / 8;
    GRP_nBPL = MATH_Min((int)CS_GRP_GET_FRAME_BUFFER_BPL(GRP_MainFrameBuffer),
                        info.nBytesPerLine);
    nLine = GRP_nBPL / GRP_nBPP;
    GRP_nScreenWidth = (int)CS_GRP_GET_FRAME_BUFFER_WIDTH(GRP_MainFrameBuffer);
    GRP_nScreenHeight = (int)CS_GRP_GET_FRAME_BUFFER_HEIGHT(GRP_MainFrameBuffer);
    GRP_BackFrameBuffer = CS_grpCreateOffScreenFrameBuffer(nLine, nLine);
    if (GRP_BackFrameBuffer != 0) {
        GRP_pScreenBufferForRotation = MEM_Malloc((size_t)(GRP_nBPP * 480 * 480));
        if (GRP_pScreenBufferForRotation != NULL) {
            CS_grpInitContext(GRP_MainContext);
            GRP_nRedMask = (int)CS_grpGetPixelFromRGB(0xff, 0, 0);
            GRP_nGreenMask = (int)CS_grpGetPixelFromRGB(0, 0xff, 0);
            GRP_nBlueMask = (int)CS_grpGetPixelFromRGB(0, 0, 0xff);
            if (GRP_nRedMask == 0xf800 && GRP_nGreenMask == 0x7e0 && GRP_nBlueMask == 0x1f) {
                GRP_procGetRGBFromPixel = GRP_GetRGBFromPixel_565;
                GRP_procGetPixelFromRGB = GRP_GetPixelFromRGB_565;
                GRP_procConvertPalette = GRP_ConvertPalette_565;
            } else {
                GRP_procGetRGBFromPixel = GRP_GetRGBFromPixel_Default;
                GRP_procGetPixelFromRGB = GRP_GetPixelFromRGB_Default;
                GRP_procConvertPalette = GRP_ConvertPalette_Default;
            }
            GRP_nDisplayBX = 0;
            GRP_nDisplayBY = 0;
            GRP_nDisplayW = GRP_nScreenWidth;
            GRP_nDisplayEX = GRP_nScreenWidth - 1;
            GRP_nDisplayH = GRP_nScreenHeight;
            GRP_nDisplayEY = GRP_nScreenHeight - 1;
            GRP_nClipBX = 0;
            GRP_nClipBY = 0;
            GRP_nClipEX = GRP_nDisplayEX;
            GRP_nClipEY = GRP_nDisplayEY;
            GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
            GRP_CreateFilter();
            GRP_nColorToneCount = 0;
            GRP_nColorToneAddFailCount = 0;
            return 1;
        }
        CS_mdaVibrator(50, 100);
        CORE_sleep(1000);
    }
    CS_mdaVibrator(50, 100);
    return 0;
}

/* 0x001458e4 size 16 */
void *GRP_GetScreenBufferPtr(void)
{
    return CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer);
}

/* 0x001458f4 size 216: the screen frame buffer changed size */
int GRP_ReapplyScreenSize(void)
{
    if (GRP_MainFrameBuffer == 0)
        return 0;
    GRP_nScreenWidth = (int)CS_GRP_GET_FRAME_BUFFER_WIDTH(GRP_MainFrameBuffer);
    GRP_nDisplayH = (int)CS_GRP_GET_FRAME_BUFFER_HEIGHT(GRP_MainFrameBuffer);
    GRP_nDisplayBX = 0;
    GRP_nDisplayBY = 0;
    GRP_nDisplayW = GRP_nScreenWidth;
    GRP_nDisplayEX = GRP_nScreenWidth - 1;
    GRP_nDisplayEY = GRP_nDisplayH - 1;
    GRP_nClipBX = 0;
    GRP_nClipBY = 0;
    GRP_nClipEX = GRP_nDisplayEX;
    GRP_nClipEY = GRP_nDisplayEY;
    GRP_nScreenHeight = GRP_nDisplayH;
    return 1;
}

/* 0x001459cc size 16 */
void *GRP_GetFrameBufferPtr(void)
{
    return CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer);
}

/* 0x001459dc size 16 */
void *GRP_GetFrameBackBufferPtr(void)
{
    return CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_BackFrameBuffer);
}

/* 0x001459ec size 24 */
void GRP_Destroy(void)
{
    if (GRP_pScreenBufferForRotation == NULL)
        return;
    MEM_Free(GRP_pScreenBufferForRotation);
}

/* 0x00145a04 size 76: pixel mask and the shift of the first pixel in a
 * byte for a palette image of `bits` bits per pixel */
void GRP_GetMaskAndShift(unsigned int bits, int *mask, int *shift)
{
    if ((int)bits <= 2) {
        *mask = 0x1;
        *shift = 7;
    } else if (bits <= 4) {
        *mask = 0x3;
        *shift = 6;
    } else if (bits <= 16) {
        *mask = 0xf;
        *shift = 4;
    } else {
        *mask = 0xff;
        *shift = 0;
    }
}

/* 0x00145a50 size 388 */
void GRP_DrawPixel(int x, int y)
{
    GRP_COPYPIXEL_FUNC copyPixel;
    unsigned char color[4];
    unsigned char *pixels;
    int sx = GRP_nDisplayBX + x;
    int sy = GRP_nDisplayBY + y;

    if (sx < GRP_nClipBX || sy < GRP_nClipBY || sx > GRP_nClipEX || sy > GRP_nClipEY)
        return;
    if (GRP_nFilterCount != 0)
        GRP_MakeFilter();
    copyPixel = GRP_GetCopyPixelFunction();
    memcpy(color, &GRP_nColor, (size_t)GRP_nBPP);
    pixels = GRP_FRAME_PIXELS(GRP_MainFrameBuffer);
    copyPixel(pixels + (intptr_t)GRP_nBPP * sx + (intptr_t)GRP_nBPL * sy, color);
}

/* Is (x, y) inside the clip rectangle? */
#define GRP_IN_CLIP(x, y) \
    (GRP_nClipBX <= (x) && (x) <= GRP_nClipEX && GRP_nClipBY <= (y) && (y) <= GRP_nClipEY)

/* 0x00145bd4 size 1352
 * A line with an end outside the clip rectangle is cut to the bounding box
 * of the line inside the clip: its two ends are the first two of the
 * intersections with the box's left, right, top and bottom edges that lie
 * inside the clip. Then a Bresenham walk. */
void GRP_DrawLine(int x1, int y1, int x2, int y2)
{
    GRP_COPYPIXEL_FUNC copyPixel;
    unsigned char color[4];
    unsigned char *p;
    int ax, ay, bx, by;
    int startX, startY, endX, endY;
    int stepX, stepY, lenX, lenY;
    int majorX, majorY, minorX, minorY, major, minor;
    int err, n;

    if (x2 == x1) {
        GRP_DrawVLine(x2, y1, y2);
        return;
    }
    if (y1 == y2) {
        GRP_DrawHLine(x1, y1, x2);
        return;
    }

    ax = GRP_nDisplayBX + x1;
    ay = GRP_nDisplayBY + y1;
    bx = GRP_nDisplayBX + x2;
    by = GRP_nDisplayBY + y2;
    if (GRP_IN_CLIP(ax, ay) && GRP_IN_CLIP(bx, by)) {
        startX = ax;
        startY = ay;
        endX = bx;
        endY = by;
    } else {
        int minX = x1 <= x2 ? ax : bx;
        int maxX = x1 <= x2 ? bx : ax;
        int minY = y1 <= y2 ? ay : by;
        int maxY = y1 <= y2 ? by : ay;
        /* The original clamps the left edge with GRP_nDisplayBY (sic). */
        int cbx = MATH_Max(GRP_nClipBX, MATH_Max(GRP_nDisplayBY, minX));
        int cby = MATH_Max(GRP_nClipBY, MATH_Max(GRP_nDisplayBY, minY));
        int cex = MATH_Min(GRP_nClipEX, MATH_Min(GRP_nDisplayEX, maxX));
        int cey = MATH_Min(GRP_nClipEY, MATH_Min(GRP_nDisplayEY, maxY));
        int dx = bx - ax;
        int dy = by - ay;
        int ptX[2], ptY[2];
        int found = 0;
        int t;

        t = dx != 0 ? (ay * dx + (cbx - ax) * dy) / dx : 0;
        if (GRP_IN_CLIP(cbx, t)) {
            ptX[found] = cbx;
            ptY[found] = t;
            found++;
        }
        t = dx != 0 ? (ay * dx + (cex - ax) * dy) / dx : 0;
        if (GRP_IN_CLIP(cex, t)) {
            ptX[found] = cex;
            ptY[found] = t;
            found++;
        }
        if (found < 2) {
            t = dy != 0 ? (dy * ax + (cby - ay) * dx) / dy : 0;
            if (GRP_IN_CLIP(t, cby)) {
                ptX[found] = t;
                ptY[found] = cby;
                found++;
            }
        }
        if (found < 2) {
            if (found == 0)
                return;
            t = dy != 0 ? (dy * ax + (cey - ay) * dx) / dy : 0;
            if (!GRP_IN_CLIP(t, cey))
                return;
            ptX[found] = t;
            ptY[found] = cey;
        }
        startX = ptX[0];
        startY = ptY[0];
        endX = ptX[1];
        endY = ptY[1];
    }

    stepY = (startY - endY != 0 && endY <= startY) ? -1 : 1;
    stepX = (startX - endX != 0 && endX <= startX) ? -1 : 1;
    lenX = MATH_Abs(startX - endX);
    lenY = MATH_Abs(startY - endY);
    if (lenX < lenY) {
        /* y is the major axis */
        major = lenY;
        minor = lenX;
        majorX = 0;
        majorY = stepY;
        minorX = stepX;
        minorY = 0;
    } else {
        major = lenX;
        minor = lenY;
        majorX = stepX;
        majorY = 0;
        minorX = 0;
        minorY = stepY;
    }

    if (GRP_nFilterCount != 0)
        GRP_MakeFilter();
    copyPixel = GRP_GetCopyPixelFunction();
    memcpy(color, &GRP_nColor, (size_t)GRP_nBPP);
    p = GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + GRP_nBPP * startX + GRP_nBPL * startY;
    if (major < 0)
        return;
    err = major >> 1;
    for (n = major + 1; n != 0; n--) {
        copyPixel(p, color);
        err += minor;
        if (major <= err) {
            p += (intptr_t)GRP_nBPP * minorX + (intptr_t)GRP_nBPL * minorY;
            err -= major;
        }
        p += (intptr_t)GRP_nBPP * majorX + (intptr_t)GRP_nBPL * majorY;
    }
}

/* 0x0014611c size 944 */
void GRP_DrawVLine(int x, int y1, int y2)
{
    int top, bottom, n;
    int r, g, b;

    x += GRP_nDisplayBX;
    if (x < GRP_nClipBX || x > GRP_nClipEX)
        return;
    if (y1 <= y2) {
        top = GRP_nDisplayBY + y1;
        bottom = GRP_nDisplayBY + y2;
    } else {
        top = GRP_nDisplayBY + y2;
        bottom = GRP_nDisplayBY + y1;
    }
    top = MATH_Max(GRP_nDisplayBY, MATH_Max(top, GRP_nClipBY));
    bottom = MATH_Min(GRP_nDisplayEY, MATH_Min(bottom, GRP_nClipEY));
    if (top > GRP_nClipEY || bottom < GRP_nClipBY)
        return;

    if (GRP_nBPP == 4) {
        uint32_t color = (uint32_t)GRP_nColor;
        int pitch = GRP_nBPL >> 2;
        uint32_t *p = (uint32_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + pitch * top + x;

        if (GRP_nFilterCount == 0) {
            for (n = bottom - top + 1; n > 0; n--, p += pitch)
                *p = color;
        } else {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (n = bottom - top + 1; n > 0; n--, p += pitch)
                *p = GRP_BlendPixel(*p, r, g, b);
        }
    } else if (GRP_nBPP == 2) {
        uint16_t color = (uint16_t)GRP_nColor;
        int pitch = GRP_nBPL >> 1;
        uint16_t *p = (uint16_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + pitch * top + x;

        if (GRP_nFilterCount == 0) {
            for (n = bottom - top + 1; n > 0; n--, p += pitch)
                *p = color;
        } else {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (n = bottom - top + 1; n > 0; n--, p += pitch)
                *p = (uint16_t)GRP_BlendPixel(*p, r, g, b);
        }
    }
}

/* 0x001464cc size 1068 */
void GRP_DrawHLine(int x1, int y, int x2)
{
    int left, right, n;
    int r, g, b;

    y += GRP_nDisplayBY;
    if (y < GRP_nClipBY || y > GRP_nClipEY)
        return;
    if (x1 <= x2) {
        left = GRP_nDisplayBX + x1;
        right = GRP_nDisplayBX + x2;
    } else {
        left = GRP_nDisplayBX + x2;
        right = GRP_nDisplayBX + x1;
    }
    left = MATH_Max(GRP_nDisplayBX, MATH_Max(left, GRP_nClipBX));
    right = MATH_Min(GRP_nDisplayEX, MATH_Min(right, GRP_nClipEX));
    if (left > GRP_nClipEX || right < GRP_nClipBX)
        return;

    if (GRP_nBPP == 4) {
        uint32_t color = (uint32_t)GRP_nColor;
        uint32_t *p = (uint32_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + (GRP_nBPL >> 2) * y + left;

        if (GRP_nFilterCount == 0) {
            for (n = right - left + 1; n > 0; n--)
                *p++ = color;
        } else {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (n = right - left + 1; n > 0; n--, p++)
                *p = GRP_BlendPixel(*p, r, g, b);
        }
    } else if (GRP_nBPP == 2) {
        uint16_t color = (uint16_t)GRP_nColor;
        uint16_t *p = (uint16_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + (GRP_nBPL >> 1) * y + left;

        if (GRP_nFilterCount == 0) {
            for (n = right - left + 1; n > 0; n--)
                *p++ = color;
        } else {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (n = right - left + 1; n > 0; n--, p++)
                *p = (uint16_t)GRP_BlendPixel(*p, r, g, b);
        }
    }
}

/* 0x001468f8 size 128 */
void GRP_DrawRect(int x, int y, int w, int h)
{
    int x2, y2;

    if (w < 1 || h < 1)
        return;
    x2 = x + w - 1;
    y2 = y + h - 1;
    GRP_DrawHLine(x, y, x2);
    GRP_DrawHLine(x, y2, x2);
    GRP_DrawVLine(x, y, y2);
    GRP_DrawVLine(x2, y, y2);
}

/* 0x00146978 size 1396
 * Without a filter the first row is filled and copied to the others. */
void GRP_FillRect(int x, int y, int w, int h)
{
    int left, top, right, bottom, width, rows, row, i;
    int r, g, b;

    if (w < 1 || h < 1)
        return;
    x += GRP_nDisplayBX;
    y += GRP_nDisplayBY;
    left = MATH_Max(GRP_nDisplayBX, MATH_Max(x, GRP_nClipBX));
    top = MATH_Max(GRP_nDisplayBY, MATH_Max(y, GRP_nClipBY));
    right = MATH_Min(GRP_nDisplayEX, MATH_Min(w + x - 1, GRP_nClipEX));
    bottom = MATH_Min(GRP_nDisplayEY, MATH_Min(h + y - 1, GRP_nClipEY));
    if (right - left < 0 || bottom - top < 0)
        return;
    width = right - left + 1;
    rows = bottom - top;   /* rows after the first */

    if (GRP_nBPP == 4) {
        uint32_t color = (uint32_t)GRP_nColor;
        int pitch = GRP_nBPL >> 2;
        uint32_t *first = (uint32_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + pitch * top + left;

        if (GRP_nFilterCount != 0) {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (row = 0; row <= rows; row++, first += pitch)
                for (i = 0; i < width; i++)
                    first[i] = GRP_BlendPixel(first[i], r, g, b);
            return;
        }
        for (i = 0; i < width; i++)
            first[i] = color;
        for (row = 1; row <= rows; row++)
            memcpy(first + pitch * row, first, (size_t)GRP_nBPP * width);
    } else if (GRP_nBPP == 2) {
        uint16_t color = (uint16_t)GRP_nColor;
        int pitch = GRP_nBPL >> 1;
        uint16_t *first = (uint16_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer) + pitch * top + left;

        if (GRP_nFilterCount != 0) {
            GRP_MakeFilter();
            GRP_procGetRGBFromPixel(color, &r, &g, &b);
            for (row = 0; row <= rows; row++, first += pitch)
                for (i = 0; i < width; i++)
                    first[i] = (uint16_t)GRP_BlendPixel(first[i], r, g, b);
            return;
        }
        for (i = 0; i < width; i++)
            first[i] = color;
        for (row = 1; row <= rows; row++)
            memcpy(first + pitch * row, first, (size_t)GRP_nBPP * width);
    }
}

/* 0x00146eec size 80 */
void GRP_Clear(int r, int g, int b)
{
    GRP_nColor = GRP_procGetPixelFromRGB(r, g, b);
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
}

/* 0x00146f3c size 332: GRP_pScreenBufferForRotation turned by 90 degrees
 * into the screen (source rows become destination columns, bottom first) */
void GRP_CopyFrameBuffer90(void)
{
    int width = GRP_nScreenWidth;
    int height = GRP_nScreenHeight;
    int row, col;

    if (GRP_nBPP == 4) {
        uint32_t *dst = (uint32_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer);
        const uint32_t *rotation = (const uint32_t *)GRP_pScreenBufferForRotation;

        for (row = 0; row < height; row++, dst++) {
            const uint32_t *src = rotation + (intptr_t)(height - 1 - row) * width;
            uint32_t *out = dst;
            for (col = 0; col < width; col++, out += height)
                *out = *src++;
        }
    } else if (GRP_nBPP == 2) {
        uint16_t *dst = (uint16_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer);
        const uint16_t *rotation = (const uint16_t *)GRP_pScreenBufferForRotation;

        if (height <= 0)
            return;
        for (row = 0; row < height; row++, dst++) {
            const uint16_t *src = rotation + (intptr_t)(height - 1 - row) * width;
            uint16_t *out = dst;
            for (col = 0; col < width; col++, out += height)
                *out = *src++;
        }
    }
}

/* 0x00147088 size 36 */
void GRP_Flush(void)
{
    if (GRPX_GetFlag() == 0) {
        GRPX_FlushAll();
        return;
    }
    GRPX_Flush();
}

/* 0x001470ac size 268
 * Bitmap-font text: Korean (EUC-KR, two bytes) 9 pixels wide, space 4,
 * other ASCII 6. */
void GRP_DrawSubString(const char *text, intptr_t start, intptr_t len, int x, int y, int align)
{
    size_t total = strlen(text);
    const char *p, *end;

    if ((size_t)start > total || total - (size_t)start == 0)
        return;
    if (total <= (size_t)(len + start))
        len = (intptr_t)(total - (size_t)start);
    text += start;
    if (align != GRP_ALIGN_LEFT) {
        /* The original passes the already advanced text with `start` again. */
        int width = FONT_GetSubStringWidth(text, start, len);
        if (align == GRP_ALIGN_CENTER)
            x -= width >> 1;
        else if (align == GRP_ALIGN_RIGHT)
            x = x - width + 1;
    }
    if (len <= 0)
        return;
    end = text + len;
    for (p = text; p < end;) {
        char c = *p;
        if (c < 0) {
            GRP_PutHanChar(x, y, ((unsigned char)c << 8) | (unsigned char)p[1]);
            p += 2;
            x += 9;
        } else if (c == ' ') {
            p++;
            x += 4;
        } else {
            GRP_PutAsciiChar(x, y, c);
            p++;
            x += 6;
        }
    }
}

/* Plots the 0 bits of the top `bits` bits of each glyph row. */
static void GRP_PutGlyph(int x, int y, const unsigned char *rows, int count, int bits)
{
    int row, bit;

    for (row = 0; row < count; row++)
        for (bit = 0; bit < bits; bit++)
            if ((rows[row] & (0x80 >> bit)) == 0)
                GRP_DrawPixel(x + bit, y + row);
}

/* 0x001471b8 size 1140
 * Hangul syllables are composed from the initial (cho), medial (jung) and
 * final (jong) jamo glyphs of font.fnt by AND-ing their rows (0 = ink).
 * font.fnt layout: initials at 0x000 (bul * 0xe4), medials at 0x474,
 * medials-with-final at 0x570 / 0x66c, finals at 0x768, jamo (KS 0xa4a1..)
 * at 0x8ac, ASCII at 0xb10; 12 bytes per glyph. */
void GRP_PutHanChar(int x, int y, unsigned int code)
{
    unsigned int ks = code & 0xffff;
    unsigned char *buf = FONT_pFontBuffer;
    int k;

    memset(buf, 0xff, FONT_GLYPH_BYTES);
    if (ks == 0xa1a4) {
        buf[4] = buf[5] = 0xe7;   /* middle dot */
    } else if (ks == 0xa1a6) {
        buf[4] = buf[5] = 0x24;
    } else if (ks == 0xa1a5) {
        buf[4] = buf[5] = 0x93;
    } else if (((code - 0xb0a1) >> 1 & 0x7fff) < 0xc2f) {
        /* KS X 1001 Hangul syllable */
        unsigned int johab = FONT_ConvertKSToJohab(code);
        unsigned char cho = FONT_nChoTable[(johab >> 10) & 0x1f];
        unsigned char jung = FONT_nJungTable[(johab >> 5) & 0x1f];
        unsigned char jong = FONT_nJongTable[johab & 0x1f];
        const unsigned char *data = FONT_pFontData;
        const unsigned char *glyph =
            data + (unsigned char)(cho - 1) * 12 + FONT_nChoBul[(unsigned char)(jung - 1)] * 0xe4;

        memcpy(buf, glyph, FONT_GLYPH_BYTES);
        if (jong == 0) {
            const unsigned char *medial = data + 0x474 + (unsigned char)(jung - 1) * 12;
            for (k = 0; k < FONT_GLYPH_BYTES; k++)
                buf[k] &= medial[k];
        } else {
            int jongIndex = (unsigned char)(jong - 1);
            const unsigned char *medial =
                data + (unsigned char)(jung - 1) * 12 + ((cho == 6 || cho == 17) ? 0x66c : 0x570);
            const unsigned char *final = data + 0x768 + jongIndex * 12;
            /* these medials keep their top row when the final is short */
            k = ((jung == 0x0e || (jung & 0xfe) == 0x12) && FONT_nJongBul[jongIndex] == 0) ? 1 : 0;
            for (; k < FONT_GLYPH_BYTES; k++)
                buf[k] &= medial[k];
            for (k = 0; k < FONT_GLYPH_BYTES; k++)
                buf[k] &= final[k];
        }
    } else {
        unsigned int jamo = (code - 0xa4a1) & 0xffff;
        if (jamo > 0x32)
            return;
        memcpy(buf, FONT_pFontData + 0x8ac + jamo * 12, FONT_GLYPH_BYTES);
    }
    GRP_PutGlyph(x, y, buf, 12, 8);
}

/* 0x0014762c size 312: 5x10 glyph from rows 1..10 */
void GRP_PutAsciiChar(int x, int y, char c)
{
    unsigned char *buf = FONT_pFontBuffer;

    memset(buf, 0xff, FONT_GLYPH_BYTES);
    if ((unsigned char)(c - 0x21) < 0x5e)
        memcpy(buf, FONT_pFontData + 0xb10 + (unsigned char)(c - 0x21) * 12, FONT_GLYPH_BYTES);
    else if (c != ' ')
        return;
    GRP_PutGlyph(x, y, buf + 1, 10, 5);
}

/* 0x00147764 size 76 */
void GRP_DrawString(const char *text, int x, int y, int align)
{
    GRP_DrawSubString(text, 0, (intptr_t)strlen(text), x, y, align);
}

/* PORT, name invented: the game draws nWidth x nHeight pixels from now on; they
 * always cover the whole screen */
int GRP_SetScreenSize(int nWidth, int nHeight)
{
    if (nWidth == GRP_nScreenWidth && nHeight == GRP_nScreenHeight)
        return 0;
    return SGL_SetWorldUsedSize(nWidth, nHeight) && GRP_ReapplyScreenSize();
}

/* PORT, name invented: for menus, which put things of the world between those of
 * the UI and need its usual scale. What is on the screen stays there. */
void GRP_SetScreenSizeFull(void)
{
    const int nOldW = GRP_nScreenWidth;
    const int nOldH = GRP_nScreenHeight;
    uint16_t *pPixels = (uint16_t *)GRP_FRAME_PIXELS(GRP_MainFrameBuffer);
    const int nPitch = GRP_nBPL / 2;
    int nWidth, nHeight;
    int x, y;

    SGL_GetWorldFullSize(&nWidth, &nHeight);
    if (!GRP_SetScreenSize(nWidth, nHeight) || GRP_nBPP != 2 || nOldW > nWidth || nOldH > nHeight)
        return;
    /* enlarged in place, from the end so that nothing is read after it was written */
    for (y = nHeight - 1; y >= 0; y--) {
        const uint16_t *pSrc = pPixels + (intptr_t)(y * nOldH / nHeight) * nPitch;
        uint16_t *pDst = pPixels + (intptr_t)y * nPitch;

        for (x = nWidth - 1; x >= 0; x--)
            pDst[x] = pSrc[x * nOldW / nWidth];
    }
}

/* 0x001477b0 size 96 */
void GRP_SaveLCD(void)
{
    void *src = CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer);
    void *dst = CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_BackFrameBuffer);
    memcpy(dst, src, (size_t)GRP_nScreenHeight * (size_t)GRP_nBPL);
}

/* 0x00147810 size 96 */
void GRP_RestoreLCD(void)
{
    void *src = CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_BackFrameBuffer);
    void *dst = CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer);
    memcpy(dst, src, (size_t)GRP_nScreenHeight * (size_t)GRP_nBPL);
}

/* 0x00147870 size 348: the saved screen (GRP_SaveLCD) drawn moved by dx, dy */
void GRP_ScrollLCD(int dx, int dy)
{
    int dstX = MATH_Max(0, dx);
    int dstY = MATH_Max(0, dy);
    int rowBytes = GRP_nBPP * (GRP_nScreenWidth - MATH_Abs(dx));
    int rows = GRP_nScreenHeight - MATH_Abs(dy);
    const unsigned char *src = GRP_FRAME_PIXELS(GRP_BackFrameBuffer) +
                               (GRP_nBPP * (dstX - dx) + GRP_nBPL * (dstY - dy));
    unsigned char *dst = GRP_FRAME_PIXELS(GRP_MainFrameBuffer) +
                         (GRP_nBPP * dstX + GRP_nBPL * dstY);

    if (rowBytes == GRP_nBPL) {
        memcpy(dst, src, (size_t)(GRP_nBPL * rows));
        return;
    }
    for (; rows > 0; rows--) {
        memcpy(dst, src, (size_t)rowBytes);
        dst += GRP_nBPL;
        src += GRP_nBPL;
    }
}

/* 0x001479cc size 108 */
GRP_COPYPIXEL_FUNC GRP_GetCopyPixelFunction(void)
{
    if (GRP_nFilterCount != 0) {
        if (GRP_nBPP == 2)
            return GRP_CopyPixel_Filter2;
        return GRP_nBPP == 4 ? GRP_CopyPixel_Filter4 : GRP_CopyPixel_FilterEx;
    }
    if (GRP_nBPP == 2)
        return GRP_CopyPixel_Normal2;
    return GRP_nBPP == 4 ? GRP_CopyPixel_Normal4 : GRP_CopyPixel_NormalEx;
}

/* 0x00147a38 size 236 */
void GRP_CopyPixel_Filter2(void *dst, const void *src)
{
    int r, g, b;

    GRP_procGetRGBFromPixel(*(const uint16_t *)src, &r, &g, &b);
    *(uint16_t *)dst = (uint16_t)GRP_BlendPixel(*(uint16_t *)dst, r, g, b);
}

/* 0x00147b24 size 240 */
void GRP_CopyPixel_Filter4(void *dst, const void *src)
{
    int r, g, b;

    GRP_procGetRGBFromPixel(*(const uint32_t *)src, &r, &g, &b);
    *(uint32_t *)dst = GRP_BlendPixel(*(uint32_t *)dst, r, g, b);
}

/* 0x00147c14 size 300 */
void GRP_CopyPixel_FilterEx(void *dst, const void *src)
{
    unsigned int srcPixel = 0, dstPixel = 0;
    int r, g, b;

    memcpy(&srcPixel, src, (size_t)GRP_nBPP);
    memcpy(&dstPixel, dst, (size_t)GRP_nBPP);
    GRP_procGetRGBFromPixel(srcPixel, &r, &g, &b);
    dstPixel = GRP_BlendPixel(dstPixel, r, g, b);
    memcpy(dst, &dstPixel, (size_t)GRP_nBPP);
}

/* 0x00147d40 size 12 */
void GRP_CopyPixel_Normal2(void *dst, const void *src)
{
    *(uint16_t *)dst = *(const uint16_t *)src;
}

/* 0x00147d4c size 12 (the arm64 build copied 8 bytes) */
void GRP_CopyPixel_Normal4(void *dst, const void *src)
{
    *(uint32_t *)dst = *(const uint32_t *)src;
}

/* 0x00147d58 size 16 */
void GRP_CopyPixel_NormalEx(void *dst, const void *src)
{
    memcpy(dst, src, (size_t)GRP_nBPP);
}

/* Appends one colour tone; a full list only counts the failure so that the
 * matching GRP_RemoveColorTone stays balanced. */
static int GRP_PushColorTone(unsigned char type, int param)
{
    if (GRP_nColorToneCount >= GRP_COLORTONE_MAX) {
        GRP_nColorToneAddFailCount++;
        return 0;
    }
    GRP_pColorToneList[GRP_nColorToneCount] = type;
    GRP_pColorToneParam[GRP_nColorToneCount] = param;
    GRP_nColorToneCount++;
    return 1;
}

/* 0x00147d68 size 112 */
void GRP_SetGamma(int percent)
{
    GRP_PushColorTone(GRP_COLORTONE_GAMMA, (percent << 8) / 100);
}

/* 0x00147dd8 size 88 */
int GRP_AddColorTone(unsigned char type, int param)
{
    return GRP_PushColorTone(type, param);
}

/* 0x00147e30 size 96 */
void GRP_SetColorRate(unsigned int r, unsigned int g, unsigned int b)
{
    GRP_PushColorTone(GRP_COLORTONE_COLORRATE,
                      (int)(((r & 0xff) << 16) | ((g & 0xff) << 8) | (b & 0xff)));
}

/* 0x00147e90 size 52 */
void GRP_RemoveColorTone(void)
{
    if (GRP_nColorToneAddFailCount != 0)
        GRP_nColorToneAddFailCount--;
    if (GRP_nColorToneCount != 0)
        GRP_nColorToneCount--;
}

/* 0x00147ec4 size 28 */
void GRP_InitializeColorTone(void)
{
    GRP_nColorToneCount = 0;
    GRP_nColorToneAddFailCount = 0;
}

/* 0x00147ee0 size 256 */
void GRP_ApplyOneColorTone(void *dst, const void *src, int count, GRP_COLORTONE_FUNC tone,
                           int param)
{
    unsigned char *out = (unsigned char *)dst;
    const unsigned char *in = (const unsigned char *)src;
    unsigned int pixel;

    if (GRP_nBPP == 2) {
        for (; count > 0; count--, in += GRP_nBPP, out += GRP_nBPP)
            *(uint16_t *)out = (uint16_t)tone(*(const uint16_t *)in, param);
        return;
    }
    for (; count > 0; count--, in += GRP_nBPP, out += GRP_nBPP) {
        memcpy(&pixel, in, (size_t)GRP_nBPP);
        pixel = tone(pixel, param);
        memcpy(out, &pixel, (size_t)GRP_nBPP);
    }
}

/* 0x00147fe0 size 1780
 * Every tone reads `src` and writes `dst`: they only stack when the two are
 * the same buffer. */
void GRP_ApplyColorTone(void *dst, const void *src, int count)
{
    unsigned int i;

    for (i = 0; i < GRP_nColorToneCount; i++) {
        int param = GRP_pColorToneParam[i];
        switch (GRP_pColorToneList[i]) {
        case GRP_COLORTONE_GRAY:
            GRP_ApplyOneColorTone(dst, src, count, GRP_ApplyGray, param);
            break;
        case GRP_COLORTONE_GRAYEX:
            GRP_ApplyOneColorTone(dst, src, count, GRP_ApplyGrayEx, param);
            break;
        case GRP_COLORTONE_SEPIA:
            GRP_ApplyOneColorTone(dst, src, count, GRP_ApplySepia, param);
            break;
        case GRP_COLORTONE_COLORRATE:
            GRP_ApplyOneColorTone(dst, src, count, GRP_ApplyColorRate, param);
            break;
        case GRP_COLORTONE_GAMMA:
            GRP_ApplyOneColorTone(dst, src, count, GRP_ApplyGamma, param);
            break;
        default:
            break;
        }
    }
}

/* ITU-R 601 luma, 8-bit weights */
#define GRP_LUMA(r, g, b) ((r) * 77 + (g) * 151 + (b) * 28)

/* 0x001486d4 size 152 */
unsigned int GRP_ApplyGray(unsigned int pixel, int unused)
{
    int r, g, b, y;

    (void)unused;
    GRP_procGetRGBFromPixel(pixel, &r, &g, &b);
    y = GRP_LUMA(r, g, b) >> 8;
    return GRP_procGetPixelFromRGB(y, y, y);
}

/* 0x0014876c size 160 */
unsigned int GRP_ApplyGrayEx(unsigned int pixel, int scale)
{
    int r, g, b, y;

    GRP_procGetRGBFromPixel(pixel, &r, &g, &b);
    y = GRP_LUMA(r, g, b) * scale >> 16;
    return GRP_procGetPixelFromRGB(y, y, y);
}

/* 0x0014880c size 200 */
unsigned int GRP_ApplySepia(unsigned int pixel, int unused)
{
    int r, g, b, y;

    (void)unused;
    GRP_procGetRGBFromPixel(pixel, &r, &g, &b);
    y = GRP_LUMA(r, g, b) >> 8;
    b = y * 230 >> 8;
    return GRP_procGetPixelFromRGB(MATH_Min(b, 0xff), y * 220 >> 8, b);
}

/* 0x001488d4 size 180 */
unsigned int GRP_ApplyColorRate(unsigned int pixel, int rgb)
{
    int r, g, b;

    GRP_procGetRGBFromPixel(pixel, &r, &g, &b);
    r = GRP_FilterScreen(r, ((unsigned int)rgb >> 16) & 0xff);
    g = GRP_FilterScreen(g, ((unsigned int)rgb >> 8) & 0xff);
    b = GRP_FilterScreen(b, (unsigned int)rgb & 0xff);
    return GRP_procGetPixelFromRGB(r, g, b);
}

/* 0x00148988 size 336: gamma > 0 brightens towards white, < 0 darkens */
unsigned int GRP_ApplyGamma(unsigned int pixel, int gamma)
{
    int r, g, b;

    GRP_procGetRGBFromPixel(pixel, &r, &g, &b);
    if (gamma < 1) {
        r -= -(gamma * r) >> 8;
        g -= -(gamma * g) >> 8;
        b -= -(gamma * b) >> 8;
        if (r < 0)
            r = 0;
        if (g < 0)
            g = 0;
        if (b < 0)
            b = 0;
    } else {
        r += (0x100 - r) * gamma >> 8;
        g += (0x100 - g) * gamma >> 8;
        b += (0x100 - b) * gamma >> 8;
        if (r > 0xff)
            r = 0xff;
        if (g > 0xff)
            g = 0xff;
        if (b > 0xff)
            b = 0xff;
    }
    return GRP_procGetPixelFromRGB(r, g, b);
}

/* 0x00148ad8 size 8 */
int GRP_SetDisplayMode(void)
{
    return 0;
}

#define GRP_CLAMP_0_255(v) ((v) > 0xfe ? 0xff : ((v) < 0 ? 0 : (v)))

/* 0x00148ae0 size 12 */
int GRP_FilterDarken(int dst, int src)
{
    return src <= dst ? src : dst;
}

/* 0x00148aec size 48: keeps dst when the product overflows (sic) */
int GRP_FilterMultiply(int dst, int src)
{
    if (src * dst < 0xff00)
        return src * dst / 0xff;
    return dst;
}

/* 0x00148b1c size 44 */
int GRP_FilterColorBurn(int dst, int src)
{
    int v;

    if (src == 0)
        return 0xff;
    v = ((src + dst) * 0xff - 0xfe01) / src;
    return v < 0 ? 0 : v;
}

/* 0x00148b48 size 16 */
int GRP_FilterLinearBurn(int dst, int src)
{
    return src + dst > 0xfe ? src + dst - 0xff : 0;
}

/* 0x00148b58 size 12 */
int GRP_FilterLighten(int dst, int src)
{
    return dst <= src ? src : dst;
}

/* 0x00148b64 size 52 */
int GRP_FilterScreen(int dst, int src)
{
    return ((src - 0xff) * (0xff - dst) + 0xfe01) / 0xff;
}

/* 0x00148b98 size 48 */
int GRP_FilterColorDodge(int dst, int src)
{
    int v;

    if (src == 0xff)
        return 0xff;
    v = dst * 0xff / (0xff - src);
    return v > 0xfe ? 0xff : v;
}

/* 0x00148bc8 size 20: saturates only on src (sic) */
int GRP_FilterLinearDodge(int dst, int src)
{
    return src < 0x100 ? src + dst : 0xff;
}

/* 0x00148bdc size 12 */
int GRP_FilterDifference(int dst, int src)
{
    int d = dst - src;
    return d < 0 ? -d : d;
}

/* 0x00148be8 size 52 */
int GRP_FilterExclusion(int dst, int src)
{
    int v = (0xfe - (dst * 4 - 0x1fe) * (src * 2 - 0xff)) >> 1;
    return GRP_CLAMP_0_255(v);
}

/* 0x00148c1c size 44 */
int GRP_FilterDodgeBurn(int dst, int src)
{
    return (0xff - src) * dst / 0xff;
}

/* 0x00148c48 size 92 */
int GRP_FilterOverlay(int dst, int src)
{
    int v = dst * 2 * src;

    if (dst > 0x80)
        v = (src - 0xff) * (0x1fe - dst * 2) + 0xfe01;
    if (v <= -0xff)
        return 0;
    return v < 0xff00 ? v / 0xff : 0xff;
}

/* 0x00148ca4 size 56 */
int GRP_FilterHardLight(int dst, int src)
{
    int v = src * dst;

    if (src > 0x80)
        v = (src - 0x100) * (0x100 - dst) + 0x8000;
    v >>= 7;
    return GRP_CLAMP_0_255(v);
}

/* 0x00148cdc size 20 */
int GRP_FilterAdd(int dst, int src)
{
    int v = src + dst;
    return v > 0xfe ? 0xff : v;
}

/* 0x00148cf0 size 48 */
int GRP_FilterAlpha(int dst, int src)
{
    int alpha = (unsigned short)GRP_pAlpha[GRP_nAlphaIndex];
    return (alpha * src + (0xff - alpha) * dst) >> 8;
}

/* 0x00148d20 size 4 */
int GRP_FilterAlpha0(int dst, int src)
{
    (void)src;
    return dst;
}

/* 0x00148d24 size 20 */
int GRP_FilterAlpha25(int dst, int src)
{
    return (dst * 0xc0 + src * 0x40) >> 8;
}

/* 0x00148d38 size 12 */
int GRP_FilterAlpha50(int dst, int src)
{
    return (src + dst) * 0x80 >> 8;
}

/* 0x00148d44 size 20 */
int GRP_FilterAlpha75(int dst, int src)
{
    return (src * 0xc0 + dst * 0x40) >> 8;
}

/* 0x00148d58 size 8 */
int GRP_FilterAlpha100(int dst, int src)
{
    (void)dst;
    return src;
}

/* 0x00148d60 size 56 */
void GRP_InitializeFilter(void)
{
    GRP_nFilterCount = 0;
    GRP_nFilterFailureCount = 0;
    GRP_bFilterChanged = 1;
    GRP_nAlphaIndex = 0;
}

/* 0x00148d98 size 296 */
void GRP_CreateFilter(void)
{
    GRP_nFilterCount = 0;
    GRP_nFilterFailureCount = 0;
    GRP_bFilterChanged = 1;
    GRP_nAlphaIndex = 0;
    memset(GRP_pDefinedFilter, 0, sizeof(GRP_pDefinedFilter));
    GRP_fpFilter[GRP_FILTER_DARKEN] = GRP_FilterDarken;
    GRP_fpFilter[GRP_FILTER_MULTIPLY] = GRP_FilterMultiply;
    GRP_fpFilter[GRP_FILTER_COLORBURN] = GRP_FilterColorBurn;
    GRP_fpFilter[GRP_FILTER_LINEARBURN] = GRP_FilterLinearBurn;
    GRP_fpFilter[GRP_FILTER_LIGHTEN] = GRP_FilterLighten;
    GRP_fpFilter[GRP_FILTER_SCREEN] = GRP_FilterScreen;
    GRP_fpFilter[GRP_FILTER_COLORDODGE] = GRP_FilterColorDodge;
    GRP_fpFilter[GRP_FILTER_LINEARDODGE] = GRP_FilterLinearDodge;
    GRP_fpFilter[GRP_FILTER_DIFFERENCE] = GRP_FilterDifference;
    GRP_fpFilter[GRP_FILTER_EXCLUSION] = GRP_FilterExclusion;
    GRP_fpFilter[GRP_FILTER_DODGEBURN] = GRP_FilterDodgeBurn;
    GRP_fpFilter[GRP_FILTER_OVERLAY] = GRP_FilterOverlay;
    GRP_fpFilter[GRP_FILTER_HARDLIGHT] = GRP_FilterHardLight;
    GRP_fpFilter[GRP_FILTER_ADD] = GRP_FilterAdd;
    GRP_fpFilter[GRP_FILTER_ALPHA] = GRP_FilterAlpha;
    GRP_fpFilter[GRP_FILTER_ALPHA0] = GRP_FilterAlpha0;
    GRP_fpFilter[GRP_FILTER_ALPHA25] = GRP_FilterAlpha25;
    GRP_fpFilter[GRP_FILTER_ALPHA50] = GRP_FilterAlpha50;
    GRP_fpFilter[GRP_FILTER_ALPHA75] = GRP_FilterAlpha75;
    GRP_fpFilter[GRP_FILTER_ALPHA100] = GRP_FilterAlpha100;
}

/* 0x00148ec0 size 92 */
int GRP_AddFilter(unsigned char type)
{
    if (GRP_nFilterCount < GRP_FILTER_MAX) {
        GRP_pFilterType[GRP_nFilterCount++] = type;
        GRP_bFilterChanged = 1;
        return 1;
    }
    GRP_nFilterFailureCount++;
    return 0;
}

/* 0x00148f1c size 72 */
void GRP_RemoveFilter(void)
{
    if (GRP_nFilterFailureCount != 0) {
        GRP_nFilterFailureCount--;
        return;
    }
    if (GRP_nFilterCount != 0) {
        GRP_nFilterCount--;
        GRP_bFilterChanged = 1;
    }
}

/* 0x00148f64 size 116 */
void GRP_RemoveFilterEx(int count)
{
    for (; count > 0; count--)
        GRP_RemoveFilter();
}

/* 0x00148fd8 size 400
 * Folds the filter stack into GRP_pFilter: the first filter from its
 * precomputed table or by evaluation, every further one applied to the
 * result. GRP_bFilterChanged is never cleared, so this runs on every call. */
void GRP_MakeFilter(void)
{
    unsigned int k;
    int d, s;

    if (GRP_bFilterChanged == 0 || GRP_nFilterCount == 0)
        return;

    if (GRP_pDefinedFilter[GRP_pFilterType[0]] != NULL) {
        memcpy(GRP_pFilter, GRP_pDefinedFilter[GRP_pFilterType[0]], sizeof(GRP_pFilter));
    } else {
        GRP_FILTER_FUNC filter = GRP_fpFilter[GRP_pFilterType[0]];
        GRP_nAlphaIndex = 0;
        for (d = 0; d < 32; d++)
            for (s = 0; s < 32; s++)
                GRP_pFilter[d][s] = (unsigned char)filter(d << 3, s << 3);
    }
    GRP_nAlphaIndex = 1;

    for (k = 1; k < GRP_nFilterCount; k++) {
        GRP_FILTER_FUNC filter = GRP_fpFilter[GRP_pFilterType[k]];
        if (filter != NULL) {
            for (d = 0; d < 32; d++)
                for (s = 0; s < 32; s++)
                    GRP_pFilter[d][s] = (unsigned char)filter(d << 3, GRP_pFilter[d][s]);
        }
        GRP_nAlphaIndex = (unsigned char)(k + 1);
    }
}

/* 0x00149168 size 176: precomputes the table of one filter type */
int GRP_MakeDefinedFilter(int type)
{
    unsigned char *table;
    int d, s;

    GRP_nAlphaIndex = 0;
    table = (unsigned char *)MEM_Malloc(32 * 32);
    if (table == NULL)
        return 0;
    for (d = 0; d < 32; d++)
        for (s = 0; s < 32; s++)
            table[d * 32 + s] = (unsigned char)GRP_fpFilter[type](d << 3, s << 3);
    GRP_pDefinedFilter[type] = table;
    return 1;
}

/* 0x00149218 size 200: alpha filter for an opacity in percent */
void GRP_AddAlpha(int percent)
{
    unsigned char type;

    switch (percent) {
    case 0:     /* (sic) the 25 % table, not GRP_FILTER_ALPHA0 */
    case 25:
        type = GRP_FILTER_ALPHA25;
        break;
    case 50:
        type = GRP_FILTER_ALPHA50;
        break;
    case 75:
        type = GRP_FILTER_ALPHA75;
        break;
    case 100:
        type = GRP_FILTER_ALPHA100;
        break;
    default:
        type = GRP_FILTER_ALPHA;
        break;
    }
    if (GRP_nFilterCount < GRP_FILTER_MAX) {
        GRP_pAlpha[GRP_nFilterCount] = (short)((percent << 8) / 100);
        GRP_pFilterType[GRP_nFilterCount++] = type;
        GRP_bFilterChanged = 1;
        return;
    }
    GRP_nFilterFailureCount++;
}
