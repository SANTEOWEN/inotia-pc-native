/* screenshot.c - minimal PNG/PPM writer. */
#include "screenshot.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t crc_table[256];
static void crc_init(void)
{
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_table[n] = c;
    }
}
static uint32_t crc_update(uint32_t c, const unsigned char *b, size_t n)
{
    for (size_t i = 0; i < n; i++) c = crc_table[(c ^ b[i]) & 0xFF] ^ (c >> 8);
    return c;
}

static void put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);  p[3] = (unsigned char)v;
}

static int write_chunk(FILE *f, const char *type, const unsigned char *data, uint32_t len)
{
    unsigned char hdr[8];
    put32(hdr, len);
    memcpy(hdr + 4, type, 4);
    uint32_t c = crc_update(0xFFFFFFFFu, (const unsigned char *)type, 4);
    if (len) c = crc_update(c, data, len);
    c ^= 0xFFFFFFFFu;
    unsigned char crc[4];
    put32(crc, c);
    return fwrite(hdr, 1, 8, f) == 8 && (len == 0 || fwrite(data, 1, len, f) == len) &&
           fwrite(crc, 1, 4, f) == 4 ? 0 : -1;
}

static int write_png(FILE *f, const unsigned char *rgba, int w, int h, int bottom_up)
{
    static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    crc_init();
    if (fwrite(sig, 1, 8, f) != 8) return -1;

    unsigned char ihdr[13];
    put32(ihdr, (uint32_t)w);
    put32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8; ihdr[9] = 6; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0; /* 8-bit RGBA */
    if (write_chunk(f, "IHDR", ihdr, 13)) return -1;

    /* raw scanlines (filter byte 0) */
    const size_t row = (size_t)w * 4 + 1;
    const size_t raw_len = row * (size_t)h;
    unsigned char *raw = (unsigned char *)malloc(raw_len);
    if (!raw) return -1;
    for (int y = 0; y < h; y++) {
        int sy = bottom_up ? h - 1 - y : y;
        raw[(size_t)y * row] = 0;
        memcpy(raw + (size_t)y * row + 1, rgba + (size_t)sy * (size_t)w * 4, (size_t)w * 4);
    }
    /* zlib stream of stored blocks */
    const size_t nblocks = (raw_len + 65534) / 65535;
    const size_t z_len = 2 + raw_len + nblocks * 5 + 4;
    unsigned char *z = (unsigned char *)malloc(z_len);
    if (!z) { free(raw); return -1; }
    size_t o = 0, i = 0;
    z[o++] = 0x78; z[o++] = 0x01;
    uint32_t a = 1, b = 0;
    while (i < raw_len) {
        size_t n = raw_len - i > 65535 ? 65535 : raw_len - i;
        z[o++] = (unsigned char)(i + n == raw_len ? 1 : 0);
        z[o++] = (unsigned char)(n & 0xFF); z[o++] = (unsigned char)(n >> 8);
        z[o++] = (unsigned char)(~n & 0xFF); z[o++] = (unsigned char)((~n >> 8) & 0xFF);
        memcpy(z + o, raw + i, n);
        for (size_t k = 0; k < n; k++) { a = (a + raw[i + k]) % 65521u; b = (b + a) % 65521u; }
        o += n; i += n;
    }
    put32(z + o, (b << 16) | a);
    o += 4;
    int rc = write_chunk(f, "IDAT", z, (uint32_t)o);
    free(z);
    free(raw);
    if (rc) return -1;
    return write_chunk(f, "IEND", NULL, 0);
}

static int write_ppm(FILE *f, const unsigned char *rgba, int w, int h, int bottom_up)
{
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int y = 0; y < h; y++) {
        int sy = bottom_up ? h - 1 - y : y;
        const unsigned char *r = rgba + (size_t)sy * (size_t)w * 4;
        for (int x = 0; x < w; x++)
            if (fwrite(r + x * 4, 1, 3, f) != 3) return -1;
    }
    return 0;
}

int screenshot_write(const char *path, const unsigned char *rgba, int w, int h, int bottom_up)
{
    size_t n = strlen(path);
    int ppm = n > 4 && (strcmp(path + n - 4, ".ppm") == 0 || strcmp(path + n - 4, ".PPM") == 0);
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    int rc = ppm ? write_ppm(f, rgba, w, h, bottom_up) : write_png(f, rgba, w, h, bottom_up);
    if (fclose(f) != 0) rc = -1;
    return rc;
}
