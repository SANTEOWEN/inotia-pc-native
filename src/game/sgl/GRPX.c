/* GRPX.c - the game's 2D drawing front end over the SGL C API.
 *
 * Every GRPX_* call draws to the SGL frame buffer (fb argument 0). Several
 * SGL entry points are called with one more argument than they read
 * (GRPX_DrawSubString, GRPX_DrawString); the extra values are dropped here.
 */
#include "grpx.h"
#include "grp.h"
#include "sgl_extern.h"

#include <string.h>

unsigned char     GRPX_Use_Flag;                        /* 0x2d8cd8 */
intptr_t          GRPX_Rotate;                          /* 0x2d8ce0 */
intptr_t          GRPX_Scale = 100;                     /* 0x2d4408: percent */
SGL_Font         *GRPX_Font[GRPX_FONT_COUNT];           /* 0x2d8ce8 */
SGL_Texture_Text *GRPX_FontTexture[GRPX_FONT_COUNT];    /* 0x2d8d10 */
intptr_t          GRPX_FontHeight[GRPX_FONT_COUNT];     /* 0x2d8d38 */

const GRPX_ZOOM   GRPX_ZOOM_NONE = { 0, 0, 100 };          /* PORT */
static GRPX_ZOOM  s_Zoom = { 0, 0, 100 };
static int        s_nOpacity = 100;

/* 0xade38: point sizes of GRPX_Font[0..3] */
static const intptr_t s_aFontSize[4] = { 20, 24, 38, 28 };

/* GRP 565 pixel -> SGL 0xAABBGGRR colour */
#define GRPX_RGB_FROM_565(p) \
    ((((p) >> 8) & 0xf8) | ((((p) >> 5) & 0x3f) << 10) | (((p) & 0x1f) << 19))
/* percentage -> 8-bit alpha in the top byte */
#define GRPX_ALPHA_FROM_PERCENT(a) ((unsigned int)((a) * 0xff / 100) << 24)

/* 0x0012c79c size 36 */
void GRPX_Init(void)
{
    SGL_grpSetClip(-1, -1, -1, -1);
    GRPX_CreateFont();
}

/* 0x0012c7c0 size 4 */
void GRPX_Destroy(void)
{
    GRPX_DestroyFont();
}

/* 0x0012c7c4 size 36 */
void GRPX_Start(void)
{
    InputLayer_ApplySafeInsets();
    GRPX_Use_Flag = 1;
    GRP_Flush();
}

/* 0x0012c7e8 size 16 */
void GRPX_SetFlag(unsigned char flag)
{
    GRPX_Use_Flag = flag;
}

/* 0x0012c7f8 size 32 */
void GRPX_End(void)
{
    SGL_Flush();
    GRPX_Use_Flag = 0;
}

/* 0x0012c818 size 16 */
unsigned char GRPX_GetFlag(void)
{
    return GRPX_Use_Flag;
}

/* 0x0012c828 size 4 */
SGL_Texture *GRPX_LoadImage(const char *name)
{
    return SGL_CreateTexture(name);
}

/* PORT: not in the original. At 100 percent nothing is touched. */
GRPX_ZOOM GRPX_SetZoom(GRPX_ZOOM zoom)
{
    const GRPX_ZOOM old = s_Zoom;

    s_Zoom = zoom;
    if (old.nPercent != 100 || zoom.nPercent != 100)
        SGL_SetZoom(zoom.nX, zoom.nY, zoom.nPercent);
    return old;
}

/* PORT: not in the original */
int GRPX_SetOpacity(int nPercent)
{
    const int nOld = s_nOpacity;

    s_nOpacity = nPercent;
    SGL_SetOpacity(nPercent);
    return nOld;
}

/* 0x0012c82c size 12 */
void GRPX_UnLoadImage(SGL_Texture *texture)
{
    if (texture == NULL)
        return;
    SGL_DeleteTexture(texture);
}

/* 0x0012c838 size 4 */
void GRPX_Draw(SGL_Texture *texture, int x, int y, int mode)
{
    SGL_DrawTexture(texture, x, y, mode);
}

/* 0x0012c83c size 4 */
void GRPX_SetClip(int x, int y, int w, int h)
{
    SGL_grpSetClip(x, y, w, h);
}

/* 0x0012c840 size 20 */
void GRPX_ReSetClip(void)
{
    SGL_grpSetClip(-1, -1, -1, -1);
}

/* 0x0012c854 size 136 */
void GRPX_DrawPart(SGL_Texture *texture, int x, int y, const GRPX_PART *part, int align, int mode,
                   int alpha)
{
    if (align == GRPX_ALIGN_RIGHT) {
        x -= part->nWidth;
    } else if (align == GRPX_ALIGN_CENTER) {
        x -= part->nWidth >> 1;
        y -= part->nHeight >> 1;
    }
    SGL_DrawTexturePartEx(texture, x, y, part->nSrcX, part->nSrcY, part->nWidth, part->nHeight,
                          part->nOriginX, part->nOriginY, mode, alpha, (int)GRPX_Scale,
                          (int)GRPX_Rotate);
}

/* 0x0012c8dc size 116
 * Unlike GRPX_DrawPart, centring moves only x. */
void GRPX_DrawPartEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh, int ox,
                     int oy, int align, int mode, int alpha)
{
    if (align == GRPX_ALIGN_RIGHT)
        x -= sw;
    else if (align == GRPX_ALIGN_CENTER)
        x -= sw >> 1;
    SGL_DrawTexturePartEx(texture, x, y, sx, sy, sw, sh, ox, oy, mode, alpha, (int)GRPX_Scale,
                          (int)GRPX_Rotate);
}

/* 0x0012c950 size 140
 * flip != 0 draws as is (scale 100, -100); flip == 0 mirrors (-100, 100).
 * Centring moves only x. */
void GRPX_DrawPartFlip(SGL_Texture *texture, int x, int y, const GRPX_PART *part, int align,
                       int mode, int alpha, int flip)
{
    if (align == GRPX_ALIGN_RIGHT)
        x -= part->nWidth;
    else if (align == GRPX_ALIGN_CENTER)
        x -= part->nWidth >> 1;
    SGL_DrawTexturePartFlip(texture, x, y, part->nSrcX, part->nSrcY, part->nWidth, part->nHeight,
                            part->nOriginX, part->nOriginY, mode, alpha, flip ? 100 : -100,
                            flip ? -100 : 100, (int)GRPX_Rotate);
}

/* 0x0012c9dc size 132 */
void GRPX_DrawPartFlipEx(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                         int ox, int oy, int align, int mode, int alpha, int flip)
{
    if (align == GRPX_ALIGN_RIGHT)
        x -= sw;
    else if (align == GRPX_ALIGN_CENTER)
        x -= sw >> 1;
    SGL_DrawTexturePartFlip(texture, x, y, sx, sy, sw, sh, ox, oy, mode, alpha, flip ? 100 : -100,
                            flip ? -100 : 100, (int)GRPX_Rotate);
}

/* 0x0012ca60 size 68 */
void GRPX_DrawPartExWithMask(SGL_Texture *texture, int x, int y, int sx, int sy, int sw, int sh,
                             SGL_Texture *mask, int mx, int my, int ox, int oy, int mode,
                             int alpha, int scale, int rotate)
{
    SGL_DrawTexturePartWithMask(texture, x, y, sx, sy, sw, sh, mask, mx, my, ox, oy, mode, alpha,
                                scale, rotate);
}

/* 0x0012caa4 size 4 */
void GRPX_Flush(void)
{
    SGL_FrameBufferToScreen();
}

/* 0x0012caa8 size 28 */
void GRPX_FlushAll(void)
{
    SGL_grpFlushLcd(0, 0, 0, 0, 0, 0);
}

/* 0x0012cac4 size 244 */
void GRPX_CreateFont(void)
{
    int i;

    GRPX_Font[0] = SGL_grpCreateFont("HelveticaNeue", 20);
    GRPX_Font[1] = SGL_grpCreateFont("HelveticaNeue", 24);
    GRPX_Font[2] = SGL_grpCreateFont("HelveticaNeue", 38);
    GRPX_Font[3] = SGL_grpCreateFont("HelveticaNeue", 28);
    GRPX_Font[4] = SGL_grpCreateFont("HelveticaNeue", 14);
    for (i = 0; i < GRPX_FONT_COUNT; i++)
        GRPX_FontTexture[i] = SGL_grpCreateFontTexture(GRPX_Font[i]);
    GRPX_FontHeight[0] = 22;
    GRPX_FontHeight[1] = 26;
    GRPX_FontHeight[2] = 40;
    GRPX_FontHeight[3] = 30;
    GRPX_FontHeight[4] = 16;
}

/* 0x0012cbb8 size 200 */
void GRPX_DestroyFont(void)
{
    int i;

    for (i = 0; i < GRPX_FONT_COUNT; i++) {
        if (GRPX_FontTexture[i] != NULL) {
            SGL_grpDestroyFontTexture(GRPX_FontTexture[i]);
            GRPX_FontTexture[i] = NULL;
        }
        if (GRPX_Font[i] != NULL) {
            SGL_grpDestroyFont(GRPX_Font[i]);
            GRPX_Font[i] = NULL;
        }
    }
}

/* 0x0012cc80 size 184
 * y is the top of the text; SGL_grpDrawString takes the baseline (+26). */
void GRPX_DrawSubString(const char *text, int len, int x, int y)
{
    char buf[1024];

    memset(buf, 0, sizeof(buf));
    memcpy(buf, text, (size_t)len);
    SGL_grpDrawString(NULL, x, y + 26, buf, (intptr_t)strlen(buf));
}

/* 0x0012cd38 size 108 */
void GRPX_DrawString(const char *text, int x, int y, int align)
{
    SGL_grpDrawStringInRectWithFontEx(NULL, x, y, 256, text, (intptr_t)strlen(text), GRPX_Font[2],
                                      align);
}

/* 0x0012cda4 size 84 */
void GRPX_DrawSubStringWithFont(const char *text, int len, int x, int y, int align, int font)
{
    SGL_grpDrawStringInRectWithFontEx(NULL, x, y, 256, text, len, GRPX_Font[font], align);
}

/* 0x0012cdf8 size 168 */
void GRPX_DrawSubStringWithFontAppend(SGL_Texture_Text *image, const char *text, int len, int x,
                                      int y)
{
    char buf[1024];

    memset(buf, 0, sizeof(buf));
    memcpy(buf, text, (size_t)len);
    if (image != NULL)
        SGL_grpAppendStringImage(image, buf, x, y);
}

/* 0x0012cea0 size 52 */
void GRPX_DrawSubStringWithFont2(const char *text, int len, int x, int y, int align, int font)
{
    SGL_grpDrawStringWithFont(NULL, x, y, text, len, GRPX_Font[font], align);
}

/* 0x0012ced4 size 128 */
void GRPX_DrawStringWithFont(const char *text, int x, int y, int align, int font)
{
    size_t len;

    if (text == NULL)
        return;
    len = strlen(text);
    if (len == 0)
        return;
    SGL_grpDrawStringWithFont(NULL, x, y, text, (intptr_t)len, GRPX_Font[font], align);
}

/* 0x0012cf54 size 28 */
void GRPX_DrawStringInRect(const char *text, int x, int y, int width)
{
    SGL_grpDrawStringInRect(NULL, x, y, width, text, -1);
}

/* 0x0012cf70 size 76 */
void GRPX_DrawStringInRectWithFont(const char *text, int x, int y, int width, int align,
                                   int drawAlign, int font)
{
    SGL_grpDrawStringInRectWithFont(NULL, x, y, width, text, -1, GRPX_Font[font], align,
                                    drawAlign);
}

/* 0x0012cfbc size 36. PORT: held until GRPX_DestroyStringImage. */
SGL_Texture_Text *GRPX_CreateStringImage(const char *text, int width, int align, int font)
{
    SGL_Texture_Text *image = SGL_grpCreateStringImageInRect(width, text, -1, GRPX_Font[font], align);

    SGL_grpHoldStringImage(image);
    return image;
}

/* 0x0012cfe0 size 4 */
int GRPX_GetStringImageWidth(SGL_Texture *image)
{
    return SGL_grpGetStringImageWidth(image);
}

/* 0x0012cfe4 size 4 */
int GRPX_GetStringImageHeight(SGL_Texture *image)
{
    return SGL_grpGetStringImageHeight(image);
}

/* 0x0012cfe8 size 24 */
void GRPX_DrawStringImage(SGL_Texture *image, int x, int y, int align)
{
    SGL_grpDrawStringImage(NULL, x, y, image, align);
}

/* 0x0012d000 size 68 */
void GRPX_DrawStringImageEx(SGL_Texture *image, int x, int y, int sx, int sy, int w, int h,
                            int align)
{
    SGL_grpDrawStringImageEx(NULL, x, y, sx, sy, w, h, image, align);
}

/* 0x0012d044 size 4 */
void GRPX_DestroyStringImage(SGL_Texture_Text *image)
{
    SGL_grpUnholdStringImage(image);
    SGL_grpDestroyStringImageInRect(image);
}

/* 0x0012d048 size 24 */
void GRPX_FillRect(int x, int y, int w, int h, int color)
{
    SGL_grpFillRect(x, y, w, h, (unsigned int)color);
}

/* 0x0012d060 size 24 */
void GRPX_DrawHLine(int x1, int y, int x2, int color)
{
    SGL_grpDrawLine(x1, y, x2, y, (unsigned int)color);
}

/* 0x0012d078 size 28 */
void GRPX_DrawVLine(int x, int y1, int y2, int color)
{
    SGL_grpDrawLine(x, y1, x, y2, (unsigned int)color);
}

/* 0x0012d094 size 24 */
void GRPX_DrawLine(int x1, int y1, int x2, int y2, int color)
{
    SGL_grpDrawLine(x1, y1, x2, y2, (unsigned int)color);
}

/* 0x0012d0ac size 24 */
void GRPX_DrawRect(int x, int y, int w, int h, int color)
{
    SGL_grpDrawRect(x, y, w, h, (unsigned int)color);
}

/* 0x0012d0c4 size 88 */
void GRPX_FillRectAlpha(int x, int y, int w, int h, unsigned int grpColor, unsigned int alpha)
{
    if (alpha > 100)
        return;
    SGL_grpFillRect(x, y, w, h, GRPX_RGB_FROM_565(grpColor) | GRPX_ALPHA_FROM_PERCENT(alpha));
}

/* 0x0012d11c size 60 */
unsigned int GRPX_GetColorFromGRPWithAlpha(unsigned int grpColor, int alpha)
{
    return GRPX_RGB_FROM_565(grpColor) | GRPX_ALPHA_FROM_PERCENT(alpha);
}

/* 0x0012d158 size 76 */
void GRPX_FillRectRGBAlpha(int x, int y, int w, int h, unsigned int r, unsigned int g,
                           unsigned int b, unsigned int alpha)
{
    if (alpha > 100)
        return;
    SGL_grpFillRect(x, y, w, h,
                    (r & 0xff) | ((g & 0xff) << 8) | ((b & 0xff) << 16) |
                        GRPX_ALPHA_FROM_PERCENT(alpha));
}

/* 0x0012d1a4 size 16 */
intptr_t GRPX_GetFontHeight(int font)
{
    return GRPX_FontHeight[font];
}

/* 0x0012d1b4 size 32 */
intptr_t GRPX_GetFontSize(unsigned int font)
{
    if (font < 4)
        return s_aFontSize[font];
    return 0;
}

/* 0x0012d1d4 size 24 */
intptr_t GRPX_GetScreenWidth(void)
{
    return SGL_GetScreenWidth();
}

/* 0x0012d1ec size 24 */
intptr_t GRPX_GetScreenHeight(void)
{
    return SGL_GetScreenHeight();
}

/* 0x0012d204 size 140
 * The 565 colour arrives split in two bytes (low, high). */
void GRPX_Clear(unsigned int colorLow, unsigned int colorHigh, intptr_t unused, int alpha)
{
    unsigned int pixel = ((colorHigh & 0xff) << 8) | (colorLow & 0xff);
    (void)unused;
    SGL_grpFillRect(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(),
                    GRPX_RGB_FROM_565(pixel) | GRPX_ALPHA_FROM_PERCENT(alpha));
}

/* 0x0012d290 size 28 */
unsigned int GRPX_GetColorFromGRP(unsigned int grpColor)
{
    return GRPX_RGB_FROM_565(grpColor) | 0xff000000u;
}

/* 0x0012d2ac size 84: 8-bit components -> 16.16 fixed point */
void GRPX_SetFontColorFromRGB(int r, int g, int b)
{
    SGL_grpFontColor((r << 16) / 0xff, (g << 16) / 0xff, (b << 16) / 0xff);
}

/* 0x0012d300 size 56 */
void GRPX_SetFontAlpha(int alpha)
{
    SGL_grpFontAlpha((int)((((unsigned int)(alpha * 0xff / 100) << 16) & 0xff0000) / 0xff));
}

/* 0x0012d338 size 52: rgb is 0x00BBGGRR */
void GRPX_SetFontColor(unsigned int rgb)
{
    SGL_grpFontColor((int)(((rgb & 0xff) << 16) / 0xff), (int)(((rgb & 0xff00) << 8) / 0xff),
                     (int)((rgb & 0xff0000) / 0xff));
}

/* 0x0012d36c size 28 */
int GRPX_GetTextWidthWithFont(const char *text, int len, int font)
{
    return SGL_grpGetStringWidthWithFont(GRPX_Font[font], text, len);
}

/* 0x0012d388 size 36 */
int GRPX_GetTextWidthInRectWithFont(const char *text, int len, int width, int font)
{
    return SGL_grpGetStringWidthInRectWithFont(GRPX_Font[font], text, len, width << 1);
}

/* 0x0012d3ac size 28 */
int GRPX_GetTextHeightWithFont(const char *text, int len, int font)
{
    return SGL_grpGetStringHeightWithFont(GRPX_Font[font], text, len);
}
