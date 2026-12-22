/* image_decode.c - still-image decoders (0x23f1a0..0x243b7c in libgame.so).
 *
 * DecodePNG was a wrapper around the statically linked libpng 1.2.24
 * (png_read_png with no transforms, data fed through ReadStream). Third-party
 * code is not decompiled: the port decodes with stb_image and then converts
 * the result exactly the way the original converted libpng's row pointers.
 */
#include "image_decode.h"
#include "sgl_extern.h"
#include "../todo.h"

#include <string.h>

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#include "stb/stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
/* stb_image declares stbi_load_gif_from_memory static even with STBI_NO_GIF;
 * GCC reports it at the end of the unit, after the pop above. */
#pragma GCC diagnostic ignored "-Wunused-function"
#endif

static uint32_t ReadLE32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t ReadLE16(const unsigned char *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

/* 0x0023f1a0 size 632
 * Identifies an image by its magic bytes. Like the original it reads up to
 * 18 bytes without checking `size`. */
int GetImageType(const unsigned char *data, int size)
{
    if (ReadLE16(data) == 0x4d42)                                  /* "BM" */
        return IMAGE_TYPE_BMP;
    if (ReadLE32(data) == 0x474e5089)                              /* "\x89PNG" */
        return IMAGE_TYPE_PNG;
    if (memcmp(data + size - 18, "TRUEVISION-XFILE", 16) == 0 && data[size - 2] == '.')
        return IMAGE_TYPE_TGA;
    if (memcmp(data, "GIF", 3) == 0
        && (memcmp(data + 3, "87a", 3) == 0 || memcmp(data + 3, "89a", 3) == 0))
        return IMAGE_TYPE_GIF;
    if (data[0] == 0xff && data[1] == 0xd8
        && (memcmp(data + 6, "JFIF", 4) == 0 || memcmp(data + 6, "Exif", 4) == 0))
        return IMAGE_TYPE_JPEG;
    if (memcmp(data, "FORM", 4) == 0
        && (memcmp(data + 8, "PBM ", 4) == 0 || memcmp(data + 8, "ILBM", 4) == 0))
        return IMAGE_TYPE_IFF;
    if (data[0] == 0x0a) {
        if (data[1] == 5 && data[2] == 1)
            return IMAGE_TYPE_PCX;
    } else if (data[0] == 'I') {
        if (data[1] == 'I' && data[2] == '*' && data[3] == 0)
            return IMAGE_TYPE_TIFF;
    } else if (data[0] == 'M') {
        if (data[1] == 'M' && data[2] == 0 && data[3] == '*')
            return IMAGE_TYPE_TIFF;
    } else if (data[0] == 'P') {
        if ((unsigned)(data[1] - '1') < 6)
            return IMAGE_TYPE_PNM;
    }
    if (memcmp(data, "gimp xcf ", 9) == 0)
        return IMAGE_TYPE_XCF;
    if (memcmp(data, "/* XPM */", 9) == 0)
        return IMAGE_TYPE_XPM;
    return IMAGE_TYPE_UNKNOWN;
}

/* Big-endian reads for the PNG header (port helper). */
static uint32_t ReadBE32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* 0x002435ac size 1488
 * Fills `out` with the pixels of a PNG: 8-bit grey (1 byte per pixel), RGB
 * (24-bit, 3 bytes), RGBA (32-bit, 4 bytes) or indexed (1 index byte per
 * pixel + a BGRA palette). Other layouts leave `out` zeroed. Returns 1 when
 * the PNG was parsed. */
int DecodePNG(DECODE_BITMAP *out, const void *data, int size)
{
    const unsigned char *png = (const unsigned char *)data;
    int width;
    int height;
    int channels;

    if (out == NULL || data == NULL || size < 1)
        return 0;
    memset(out, 0, sizeof(*out));
    if (size < 33 || ReadLE32(png) != 0x474e5089)
        return 1;

    /* IHDR: the original reads bit depth / colour type from libpng's structs. */
    int bitDepth = png[24];
    int colorType = png[25];
    width = (int)ReadBE32(png + 16);
    height = (int)ReadBE32(png + 20);
    out->biWidth = width;
    out->biHeight = height;

    if (colorType == 3) {
        /* Indexed: biBitCount comes from the palette size (2 -> 1, 4 -> 2,
         * 16 -> 4, 256 -> 8), the pixels are expanded to one index per byte. */
        INOTIA_TODO("DecodePNG (indexed colour)");
        return 1;
    }

    static const int channelsForType[7] = { 1, 0, 3, 0, 2, 0, 4 };
    int pixelDepth = (colorType <= 6 ? channelsForType[colorType] : 0) * bitDepth;
    out->biBitCount = (uint16_t)pixelDepth;

    if (colorType == 0) {
        stbi_uc *pixels = stbi_load_from_memory(png, size, &width, &height, &channels, 1);
        if (pixels != NULL) {
            out->hPixels = CS_knlCalloc_Internal((size_t)(width * height));
            memcpy(CS_GETDPTR(out->hPixels), pixels, (size_t)(width * height));
            stbi_image_free(pixels);
        }
    } else if (colorType == 2) {
        if (pixelDepth != 24) {
            memset(out, 0, sizeof(*out));
            return 1;
        }
        stbi_uc *pixels = stbi_load_from_memory(png, size, &width, &height, &channels, 3);
        if (pixels != NULL) {
            out->hPixels = CS_knlCalloc_Internal((size_t)(width * height * 3));
            memcpy(CS_GETDPTR(out->hPixels), pixels, (size_t)(width * height * 3));
            stbi_image_free(pixels);
        }
    } else if (colorType == 6) {
        if (pixelDepth != 32) {
            memset(out, 0, sizeof(*out));
            return 1;
        }
        stbi_uc *pixels = stbi_load_from_memory(png, size, &width, &height, &channels, 4);
        if (pixels != NULL) {
            out->hPixels = CS_knlCalloc_Internal((size_t)(width * height * 4));
            memcpy(CS_GETDPTR(out->hPixels), pixels, (size_t)(width * height * 4));
            stbi_image_free(pixels);
        }
    }
    /* colour type 4 (grey + alpha): no case in the original, nothing decoded */
    return 1;
}

/* 0x00241ab8 size 2716 */
int DecodeBMP(DECODE_BITMAP *out, const void *data, int size)
{
    (void)out;
    (void)data;
    (void)size;
    INOTIA_TODO("DecodeBMP");
    return 0;
}

/* 0x0023fb58 size 4184 */
int DecodeTGA(DECODE_BITMAP *out, const void *data, int size)
{
    (void)out;
    (void)data;
    (void)size;
    INOTIA_TODO("DecodeTGA");
    return 0;
}

/* 0x0023f530 size 96 */
int DecodeImage4GL(IMAGE4GL *out, const unsigned char *data, int size, int arg3, int arg4)
{
    return SetImage4GL(out, data, size, arg3, arg4, GetImageType(data, size));
}

/* 0x0023f590 size 9204 */
int SetImage4GL(IMAGE4GL *out, const unsigned char *data, int size, int arg3, int arg4, int type)
{
    (void)out;
    (void)data;
    (void)size;
    (void)arg3;
    (void)arg4;
    (void)type;
    INOTIA_TODO("SetImage4GL");
    return 0;
}
