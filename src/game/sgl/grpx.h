/* grpx.h - GRPX, the game's thin 2D layer over the SGL C API (0x12c79c..0x12d3c8).
 *
 * Coordinates are logical screen pixels. Colours come in two forms: a GRP 565
 * pixel (GRPX_GetColorFromGRP) or 8-bit RGB; alpha is a percentage 0..100.
 * GRPX_Font[] are five HelveticaNeue sizes created by GRPX_CreateFont; the
 * `font` arguments below index that array.
 */
#ifndef INOTIA_GRPX_H
#define INOTIA_GRPX_H

#include <stdint.h>
#include "sgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GRPX_FONT_COUNT 5

/* Source rectangle and draw origin of one sprite part, as GRPX_DrawPart and
 * GRPX_DrawPartFlip read it (six ints). Name invented. */
typedef struct GRPX_PART {
    int nSrcX;      /* +0x00 */
    int nSrcY;      /* +0x04 */
    int nWidth;     /* +0x08 */
    int nHeight;    /* +0x0c */
    int nOriginX;   /* +0x10 */
    int nOriginY;   /* +0x14 */
} GRPX_PART;

/* Horizontal anchor of the GRPX_DrawPart* x coordinate */
enum {
    GRPX_ALIGN_LEFT   = 0,
    GRPX_ALIGN_RIGHT  = 1,
    GRPX_ALIGN_CENTER = 2
};

extern unsigned char      GRPX_Use_Flag;
extern intptr_t           GRPX_Rotate;
extern intptr_t           GRPX_Scale;
extern SGL_Font          *GRPX_Font[GRPX_FONT_COUNT];
extern SGL_Texture_Text  *GRPX_FontTexture[GRPX_FONT_COUNT];
extern intptr_t           GRPX_FontHeight[GRPX_FONT_COUNT];

/* PORT: all that is drawn is nPercent as large, pictures, texts and distances; (nX, nY) stays
 * where it is. Returns what was set before; GRPX_ZOOM_NONE ends it. */
typedef struct GRPX_ZOOM {
    int nX, nY;
    int nPercent;
} GRPX_ZOOM;
extern const GRPX_ZOOM GRPX_ZOOM_NONE;
GRPX_ZOOM GRPX_SetZoom(GRPX_ZOOM zoom);
/* PORT: all that is drawn is so opaque, in percent. Returns what was set before; 100 ends it. */
int GRPX_SetOpacity(int nPercent);

void GRPX_Init(void);
void GRPX_Destroy(void);
void GRPX_Start(void);
void GRPX_SetFlag(unsigned char flag);
void GRPX_End(void);
unsigned char GRPX_GetFlag(void);
SGL_Texture *GRPX_LoadImage(const char *name);
void GRPX_UnLoadImage(SGL_Texture *texture);
void GRPX_Draw(SGL_Texture *texture, int x, int y, int mode);
void GRPX_SetClip(int x, int y, int w, int h);
void GRPX_ReSetClip(void);
void GRPX_DrawPart(SGL_Texture *texture, int x, int y, const GRPX_PART *part, int align, int mode,
                   int alpha);
void GRPX_DrawPartEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh, int ox,
                     int oy, int align, int mode, int alpha);
void GRPX_DrawPartFlip(SGL_Texture *texture, int x, int y, const GRPX_PART *part, int align,
                       int mode, int alpha, int flip);
void GRPX_DrawPartFlipEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                         int ox, int oy, int align, int mode, int alpha, int flip);
void GRPX_DrawPartExWithMask(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                             SGL_Texture *mask, int mx, int my, int ox, int oy, int mode,
                             int alpha, int scale, int rotate);
void GRPX_Flush(void);
void GRPX_FlushAll(void);
void GRPX_CreateFont(void);
void GRPX_DestroyFont(void);
void GRPX_DrawSubString(const char *text, int len, int x, int y);
void GRPX_DrawString(const char *text, int x, int y, int align);
void GRPX_DrawSubStringWithFont(const char *text, int len, int x, int y, int align, int font);
void GRPX_DrawSubStringWithFontAppend(SGL_Texture_Text *image, const char *text, int len, int x,
                                      int y);
void GRPX_DrawSubStringWithFont2(const char *text, int len, int x, int y, int align, int font);
void GRPX_DrawStringWithFont(const char *text, int x, int y, int align, int font);
void GRPX_DrawStringInRect(const char *text, int x, int y, int width);
void GRPX_DrawStringInRectWithFont(const char *text, int x, int y, int width, int align,
                                   int drawAlign, int font);
SGL_Texture_Text *GRPX_CreateStringImage(const char *text, int width, int align, int font);
int  GRPX_GetStringImageWidth(SGL_Texture *image);
int  GRPX_GetStringImageHeight(SGL_Texture *image);
void GRPX_DrawStringImage(SGL_Texture *image, int x, int y, int align);
void GRPX_DrawStringImageEx(SGL_Texture *image, int x, int y, int sx, int sy, int w, int h,
                            int align);
void GRPX_DestroyStringImage(SGL_Texture_Text *image);
void GRPX_FillRect(int x, int y, int w, int h, int color);
void GRPX_DrawHLine(int x1, int y, int x2, int color);
void GRPX_DrawVLine(int x, int y1, int y2, int color);
void GRPX_DrawLine(int x1, int y1, int x2, int y2, int color);
void GRPX_DrawRect(int x, int y, int w, int h, int color);
void GRPX_FillRectAlpha(int x, int y, int w, int h, unsigned int grpColor, unsigned int alpha);
unsigned int GRPX_GetColorFromGRPWithAlpha(unsigned int grpColor, int alpha);
void GRPX_FillRectRGBAlpha(int x, int y, int w, int h, unsigned int r, unsigned int g,
                           unsigned int b, unsigned int alpha);
intptr_t GRPX_GetFontHeight(int font);
intptr_t GRPX_GetFontSize(unsigned int font);
intptr_t GRPX_GetScreenWidth(void);
intptr_t GRPX_GetScreenHeight(void);
void GRPX_Clear(unsigned int colorLow, unsigned int colorHigh, intptr_t unused, int alpha);
unsigned int GRPX_GetColorFromGRP(unsigned int grpColor);
void GRPX_SetFontColorFromRGB(int r, int g, int b);
void GRPX_SetFontAlpha(int alpha);
void GRPX_SetFontColor(unsigned int rgb);
int  GRPX_GetTextWidthWithFont(const char *text, int len, int font);
int  GRPX_GetTextWidthInRectWithFont(const char *text, int len, int width, int font);
int  GRPX_GetTextHeightWithFont(const char *text, int len, int font);

#ifdef __cplusplus
}
#endif
#endif
