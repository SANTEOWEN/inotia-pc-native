/* image_decode.h - still-image decoders of the CS graphics layer
 * (GetImageType, DecodePNG/BMP/TGA, DecodeImage4GL, SetImage4GL).
 */
#ifndef INOTIA_IMAGE_DECODE_H
#define INOTIA_IMAGE_DECODE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Decoder output (0x48 bytes). The layout is the BMP file + info header the
 * BMP decoder reads field by field; the PNG and TGA decoders fill the same
 * record. Struct name invented (the error strings call it "BITMAP"). */
typedef struct DECODE_BITMAP {
    uint32_t bfSize;          /* +0x00 */
    uint16_t bfReserved1;     /* +0x04 */
    uint16_t bfReserved2;     /* +0x06 */
    uint32_t bfOffBits;       /* +0x08 */
    uint32_t biSize;          /* +0x0c */
    int32_t  biWidth;         /* +0x10 */
    int32_t  biHeight;        /* +0x14 */
    uint16_t biPlanes;        /* +0x18 */
    uint16_t biBitCount;      /* +0x1a: 8 (grey/indexed), 24, 32, or 1/2/4 for small palettes */
    uint32_t biCompression;   /* +0x1c */
    uint32_t biSizeImage;     /* +0x20 */
    int32_t  biXPelsPerMeter; /* +0x24 */
    int32_t  biYPelsPerMeter; /* +0x28 */
    uint32_t biClrUsed;       /* +0x2c */
    uint32_t biClrImportant;  /* +0x30 */
    void    *hPalette;        /* +0x38: CS_knlCalloc block, BGRA entries */
    void    *hPixels;         /* +0x40: CS_knlCalloc block */
} DECODE_BITMAP;

/* GetImageType results */
enum {
    IMAGE_TYPE_UNKNOWN = 0,
    IMAGE_TYPE_BMP = 1,
    IMAGE_TYPE_TGA = 2,      /* "TRUEVISION-XFILE." footer */
    IMAGE_TYPE_GIF = 3,
    IMAGE_TYPE_JPEG = 4,
    IMAGE_TYPE_PCX = 5,
    IMAGE_TYPE_PNG = 6,
    IMAGE_TYPE_PNM = 7,
    IMAGE_TYPE_TIFF = 8,
    IMAGE_TYPE_XPM = 9,
    IMAGE_TYPE_IFF = 10,
    IMAGE_TYPE_XCF = 11      /* "gimp xcf " */
};

/* SetImage4GL output: pixels ready for glTexImage2D (0x18 bytes).
 * Name invented. */
typedef struct IMAGE4GL {
    int   nFormat;   /* +0x00: GL_RGB / GL_RGBA / GL_LUMINANCE[_ALPHA] */
    int   nType;     /* +0x04: GL_UNSIGNED_BYTE / GL_UNSIGNED_SHORT_* */
    int   nWidth;    /* +0x08 */
    int   nHeight;   /* +0x0c */
    void *hPixels;   /* +0x10: CS_knlCalloc block */
} IMAGE4GL;

int GetImageType(const unsigned char *data, int size);
int DecodePNG(DECODE_BITMAP *out, const void *data, int size);
int DecodeBMP(DECODE_BITMAP *out, const void *data, int size);
int DecodeTGA(DECODE_BITMAP *out, const void *data, int size);
int DecodeImage4GL(IMAGE4GL *out, const unsigned char *data, int size, int arg3, int arg4);
int SetImage4GL(IMAGE4GL *out, const unsigned char *data, int size, int arg3, int arg4, int type);

#ifdef __cplusplus
}
#endif
#endif
