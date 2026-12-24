/* grp.h - GRP, the game's software 2D renderer (0x1452f4..0x1492dc), and
 * FONT, the 12-pixel Korean/ASCII bitmap font it draws text with.
 *
 * GRP draws straight into the pixels of the CS screen frame buffer
 * (CS_GRP_GET_FRAME_BUFFER_POINTER(GRP_MainFrameBuffer)). On Android that is
 * the 16-bit RGB565 SGL_ImageBuffer installed by SGL_grpInitialize, so
 * GRP_nBPP is 2; the 4-byte and "Ex" paths are kept for other formats.
 *
 * Coordinates are relative to the display area (GRP_SetDisplayArea) and are
 * clipped against GRP_nClip*, which is always inside the display area.
 *
 * Filters: up to four filter types can be stacked (GRP_AddFilter /
 * GRP_AddAlpha). GRP_MakeFilter folds them into GRP_pFilter, a 32x32 table
 * indexed by [destination >> 3][source >> 3] per colour component; drawing
 * with a filter active blends every written pixel through that table.
 * Colour tones (GRP_AddColorTone ...) are a separate list of up to four
 * whole-pixel effects applied by GRP_ApplyColorTone.
 */
#ifndef INOTIA_GRP_H
#define INOTIA_GRP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GRP_FILTER_MAX       4
#define GRP_COLORTONE_MAX    4
#define GRP_FILTER_TYPES     20

/* GRP_fpFilter[] / GRP_AddFilter types */
enum {
    GRP_FILTER_DARKEN = 0,
    GRP_FILTER_MULTIPLY,
    GRP_FILTER_COLORBURN,
    GRP_FILTER_LINEARBURN,
    GRP_FILTER_LIGHTEN,
    GRP_FILTER_SCREEN,
    GRP_FILTER_COLORDODGE,
    GRP_FILTER_LINEARDODGE,
    GRP_FILTER_DIFFERENCE,
    GRP_FILTER_EXCLUSION,
    GRP_FILTER_DODGEBURN,
    GRP_FILTER_OVERLAY,
    GRP_FILTER_HARDLIGHT,
    GRP_FILTER_ADD,
    GRP_FILTER_ALPHA,      /* 14: alpha from GRP_pAlpha[] */
    GRP_FILTER_ALPHA0,
    GRP_FILTER_ALPHA25,
    GRP_FILTER_ALPHA50,
    GRP_FILTER_ALPHA75,
    GRP_FILTER_ALPHA100
};

/* GRP_pColorToneList[] entries */
enum {
    GRP_COLORTONE_GRAY = 0,
    GRP_COLORTONE_GRAYEX,      /* param: brightness, 256 = 1.0 */
    GRP_COLORTONE_SEPIA,
    GRP_COLORTONE_COLORRATE,   /* param: 0x00RRGGBB screened over the pixel */
    GRP_COLORTONE_GAMMA        /* param: -256..256 */
};

/* GRP_DrawSubString alignment */
enum {
    GRP_ALIGN_LEFT   = 0,
    GRP_ALIGN_RIGHT  = 1,
    GRP_ALIGN_CENTER = 2
};

typedef unsigned int (*GRP_GETPIXELFROMRGB_FUNC)(int r, int g, int b);
typedef void (*GRP_GETRGBFROMPIXEL_FUNC)(unsigned int pixel, int *r, int *g, int *b);
typedef void (*GRP_CONVERTPALETTE_FUNC)(void *dst, const void *src, int count);
typedef void (*GRP_COPYPIXEL_FUNC)(void *dst, const void *src);
/* One component of a filter: dst and src are 0..255 */
typedef int (*GRP_FILTER_FUNC)(int dst, int src);
/* One colour tone applied to a whole pixel */
typedef unsigned int (*GRP_COLORTONE_FUNC)(unsigned int pixel, int param);

extern int       GRP_nRedMask;
extern int       GRP_nGreenMask;
extern int       GRP_nBlueMask;
extern int       GRP_nBPP;
extern int       GRP_nBPL;
extern int       GRP_nDisplayBX, GRP_nDisplayBY, GRP_nDisplayEX, GRP_nDisplayEY;
extern int       GRP_nDisplayW, GRP_nDisplayH;
extern int       GRP_nClipBX, GRP_nClipBY, GRP_nClipEX, GRP_nClipEY;
extern int       GRP_nScreenWidth, GRP_nScreenHeight;
extern intptr_t  GRP_MainFrameBuffer;
extern intptr_t  GRP_BackFrameBuffer;
extern void     *GRP_pScreenBufferForRotation;
extern unsigned char GRP_MainContext[96];
extern GRP_GETPIXELFROMRGB_FUNC GRP_procGetPixelFromRGB;
extern GRP_GETRGBFROMPIXEL_FUNC GRP_procGetRGBFromPixel;
extern GRP_CONVERTPALETTE_FUNC  GRP_procConvertPalette;
extern uint64_t  GRP_nColor;
extern unsigned char GRP_nColorToneCount;
extern unsigned char GRP_pColorToneList[GRP_COLORTONE_MAX];
extern int       GRP_pColorToneParam[GRP_COLORTONE_MAX];
extern unsigned char GRP_nColorToneAddFailCount;
extern int       GRP_nAntennaHeight;
extern unsigned char GRP_pExtraPalette[1024];
extern short     GRP_nGamma;
extern unsigned char GRP_nRedRate, GRP_nGreenRate, GRP_nBlueRate;
extern short     GRP_pAlpha[GRP_FILTER_MAX];
extern unsigned char GRP_nAlphaIndex;
extern unsigned char GRP_nFilterCount;
extern unsigned char GRP_nFilterFailureCount;
extern unsigned char GRP_bFilterChanged;
extern unsigned char *GRP_pDefinedFilter[GRP_FILTER_TYPES];
extern GRP_FILTER_FUNC GRP_fpFilter[GRP_FILTER_TYPES];
extern unsigned char GRP_pFilterType[GRP_FILTER_MAX];
extern unsigned char GRP_pFilter[32][32];

unsigned int GRP_GetPixelFromRGB_565(int r, int g, int b);
void GRP_GetRGBFromPixel_565(unsigned int pixel, int *r, int *g, int *b);
void GRP_ConvertPalette_565(void *dst, const void *src, int count);
unsigned int GRP_GetPixelFromRGB_Default(int r, int g, int b);
void GRP_GetRGBFromPixel_Default(unsigned int pixel, int *r, int *g, int *b);
void GRP_ConvertPalette_Default(void *dst, const void *src, int count);
void GRP_SetClip(int x1, int y1, int x2, int y2);
void GRP_ResetClip(void);
void GRP_SetDisplayArea(int x, int y, int w, int h);
int  GRP_Initialize(void);
void *GRP_GetScreenBufferPtr(void);
int  GRP_ReapplyScreenSize(void);
int  GRP_SetScreenSize(int nWidth, int nHeight);        /* PORT */
void GRP_SetScreenSizeFull(void);                       /* PORT */
void *GRP_GetFrameBufferPtr(void);
void *GRP_GetFrameBackBufferPtr(void);
void GRP_Destroy(void);
void GRP_GetMaskAndShift(unsigned int bits, int *mask, int *shift);
void GRP_DrawPixel(int x, int y);
void GRP_DrawLine(int x1, int y1, int x2, int y2);
void GRP_DrawVLine(int x, int y1, int y2);
void GRP_DrawHLine(int x1, int y, int x2);
void GRP_DrawRect(int x, int y, int w, int h);
void GRP_FillRect(int x, int y, int w, int h);
void GRP_Clear(int r, int g, int b);
void GRP_CopyFrameBuffer90(void);
void GRP_Flush(void);
void GRP_DrawSubString(const char *text, intptr_t start, intptr_t len, int x, int y, int align);
void GRP_PutHanChar(int x, int y, unsigned int code);
void GRP_PutAsciiChar(int x, int y, char c);
void GRP_DrawString(const char *text, int x, int y, int align);
void GRP_SaveLCD(void);
void GRP_RestoreLCD(void);
void GRP_ScrollLCD(int dx, int dy);
GRP_COPYPIXEL_FUNC GRP_GetCopyPixelFunction(void);
void GRP_CopyPixel_Filter2(void *dst, const void *src);
void GRP_CopyPixel_Filter4(void *dst, const void *src);
void GRP_CopyPixel_FilterEx(void *dst, const void *src);
void GRP_CopyPixel_Normal2(void *dst, const void *src);
void GRP_CopyPixel_Normal4(void *dst, const void *src);
void GRP_CopyPixel_NormalEx(void *dst, const void *src);
void GRP_SetGamma(int percent);
int  GRP_AddColorTone(unsigned char type, int param);
void GRP_SetColorRate(unsigned int r, unsigned int g, unsigned int b);
void GRP_RemoveColorTone(void);
void GRP_InitializeColorTone(void);
void GRP_ApplyOneColorTone(void *dst, const void *src, int count, GRP_COLORTONE_FUNC tone,
                           int param);
void GRP_ApplyColorTone(void *dst, const void *src, int count);
unsigned int GRP_ApplyGray(unsigned int pixel, int unused);
unsigned int GRP_ApplyGrayEx(unsigned int pixel, int scale);
unsigned int GRP_ApplySepia(unsigned int pixel, int unused);
unsigned int GRP_ApplyColorRate(unsigned int pixel, int rgb);
unsigned int GRP_ApplyGamma(unsigned int pixel, int gamma);
int  GRP_SetDisplayMode(void);
int  GRP_FilterDarken(int dst, int src);
int  GRP_FilterMultiply(int dst, int src);
int  GRP_FilterColorBurn(int dst, int src);
int  GRP_FilterLinearBurn(int dst, int src);
int  GRP_FilterLighten(int dst, int src);
int  GRP_FilterScreen(int dst, int src);
int  GRP_FilterColorDodge(int dst, int src);
int  GRP_FilterLinearDodge(int dst, int src);
int  GRP_FilterDifference(int dst, int src);
int  GRP_FilterExclusion(int dst, int src);
int  GRP_FilterDodgeBurn(int dst, int src);
int  GRP_FilterOverlay(int dst, int src);
int  GRP_FilterHardLight(int dst, int src);
int  GRP_FilterAdd(int dst, int src);
int  GRP_FilterAlpha(int dst, int src);
int  GRP_FilterAlpha0(int dst, int src);
int  GRP_FilterAlpha25(int dst, int src);
int  GRP_FilterAlpha50(int dst, int src);
int  GRP_FilterAlpha75(int dst, int src);
int  GRP_FilterAlpha100(int dst, int src);
void GRP_InitializeFilter(void);
void GRP_CreateFilter(void);
int  GRP_AddFilter(unsigned char type);
void GRP_RemoveFilter(void);
void GRP_RemoveFilterEx(int count);
void GRP_MakeFilter(void);
int  GRP_MakeDefinedFilter(int type);
void GRP_AddAlpha(int percent);

/* ---- FONT (0x145108..0x1452f4) ---------------------------------------- */
#define FONT_GLYPH_BYTES 12   /* 8x12 glyph, one byte per row, 0 bits are ink */

extern unsigned char *FONT_pFontData;           /* font.fnt, loaded to the pool */
extern unsigned char  FONT_pFontBuffer[FONT_GLYPH_BYTES];
extern const unsigned char FONT_nChoTable[21];
extern const unsigned char FONT_nJungTable[30];
extern const unsigned char FONT_nJongTable[30];
extern const unsigned char FONT_nChoBul[21];
extern const unsigned char FONT_nJongBul[27];
extern const unsigned short FONT_nKSTable[2350];

unsigned short FONT_ConvertKSToJohab(unsigned int code);
int  FONT_Load(void);
int  FONT_GetStringWidth(const char *text);
int  FONT_GetSubStringWidth(const char *text, intptr_t start, intptr_t len);

#ifdef __cplusplus
}
#endif
#endif
