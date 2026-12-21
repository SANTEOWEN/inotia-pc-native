/* gles1_texdecode.c - paletted (OES) and ETC1 texture decoders. */
#include "gles1_texdecode.h"

#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* OES_compressed_paletted_texture                                     */
/* ------------------------------------------------------------------ */
/* format index 0..9 = GL_PALETTE4_RGB8_OES (0x8B90) .. GL_PALETTE8_RGB5_A1_OES */
static const struct { int bits; int entry_size; int kind; } k_pal[10] = {
    { 4, 3, 0 }, { 4, 4, 1 }, { 4, 2, 2 }, { 4, 2, 3 }, { 4, 2, 4 },
    { 8, 3, 0 }, { 8, 4, 1 }, { 8, 2, 2 }, { 8, 2, 3 }, { 8, 2, 4 },
};

static void pal_entry(int kind, const uint8_t *e, uint8_t *o)
{
    uint16_t v;
    switch (kind) {
    case 0: o[0] = e[0]; o[1] = e[1]; o[2] = e[2]; o[3] = 255; return;
    case 1: o[0] = e[0]; o[1] = e[1]; o[2] = e[2]; o[3] = e[3]; return;
    default: break;
    }
    v = (uint16_t)(e[0] | (e[1] << 8)); /* little-endian ushort */
    switch (kind) {
    case 2: /* R5 G6 B5 */
        o[0] = (uint8_t)(((v >> 11) & 31) * 255 / 31);
        o[1] = (uint8_t)(((v >> 5) & 63) * 255 / 63);
        o[2] = (uint8_t)((v & 31) * 255 / 31);
        o[3] = 255;
        break;
    case 3: /* RGBA4 */
        o[0] = (uint8_t)(((v >> 12) & 15) * 17);
        o[1] = (uint8_t)(((v >> 8) & 15) * 17);
        o[2] = (uint8_t)(((v >> 4) & 15) * 17);
        o[3] = (uint8_t)((v & 15) * 17);
        break;
    default: /* RGB5 A1 */
        o[0] = (uint8_t)(((v >> 11) & 31) * 255 / 31);
        o[1] = (uint8_t)(((v >> 6) & 31) * 255 / 31);
        o[2] = (uint8_t)(((v >> 1) & 31) * 255 / 31);
        o[3] = (v & 1) ? 255 : 0;
        break;
    }
}

static int level_dim(int d, int l) { d >>= l; return d < 1 ? 1 : d; }

int texdecode_paletted(unsigned format, const void *data, int data_size,
                       int w, int h, int level, unsigned char *out)
{
    if (format < 0x8B90u || format > 0x8B99u || !data || w <= 0 || h <= 0) return -1;
    const int fi = (int)(format - 0x8B90u);
    const int bits = k_pal[fi].bits, esz = k_pal[fi].entry_size, kind = k_pal[fi].kind;
    const int pal_count = 1 << bits;
    const uint8_t *src = (const uint8_t *)data;
    const size_t pal_bytes = (size_t)pal_count * (size_t)esz;

    /* Skip preceding mip levels' index data. */
    size_t off = pal_bytes;
    for (int l = 0; l < level; l++) {
        size_t n = (size_t)level_dim(w, l) * (size_t)level_dim(h, l);
        off += bits == 4 ? (n + 1) / 2 : n;
    }
    const int lw = level_dim(w, level), lh = level_dim(h, level);
    const size_t n = (size_t)lw * (size_t)lh;
    const size_t need = off + (bits == 4 ? (n + 1) / 2 : n);
    if (data_size > 0 && need > (size_t)data_size) return -1;

    for (size_t i = 0; i < n; i++) {
        unsigned idx;
        if (bits == 8) idx = src[off + i];
        else {
            uint8_t b = src[off + i / 2];
            idx = (i & 1) ? (b & 0x0F) : (b >> 4); /* high nibble first */
        }
        pal_entry(kind, src + (size_t)idx * (size_t)esz, out + i * 4);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* ETC1                                                                */
/* ------------------------------------------------------------------ */
static const int k_etc1_mod[8][4] = {
    { 2, 8, -2, -8 },       { 5, 17, -5, -17 },     { 9, 29, -9, -29 },
    { 13, 42, -13, -42 },   { 18, 60, -18, -60 },   { 24, 80, -24, -80 },
    { 33, 106, -33, -106 }, { 47, 183, -47, -183 },
};

static uint8_t clamp255(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

static void etc1_block(const uint8_t *b, uint8_t rgb[16][3])
{
    int base[2][3];
    const int diff = b[3] & 2, flip = b[3] & 1;
    if (diff) {
        for (int c = 0; c < 3; c++) {
            int v1 = b[c] >> 3;
            int d = b[c] & 7;
            if (d & 4) d -= 8;
            int v2 = v1 + d;
            base[0][c] = (v1 << 3) | (v1 >> 2);
            base[1][c] = ((v2 & 31) << 3) | ((v2 & 31) >> 2);
        }
    } else {
        for (int c = 0; c < 3; c++) {
            base[0][c] = (b[c] >> 4) * 17;
            base[1][c] = (b[c] & 15) * 17;
        }
    }
    const int table[2] = { (b[3] >> 5) & 7, (b[3] >> 2) & 7 };
    const uint32_t idx = ((uint32_t)b[4] << 24) | ((uint32_t)b[5] << 16) | ((uint32_t)b[6] << 8) | b[7];
    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            const int i = x * 4 + y;
            const int sub = flip ? (y >= 2) : (x >= 2);
            const int msb = (idx >> (16 + i)) & 1, lsb = (idx >> i) & 1;
            const int m = k_etc1_mod[table[sub]][msb * 2 + lsb];
            for (int c = 0; c < 3; c++) rgb[y * 4 + x][c] = clamp255(base[sub][c] + m);
        }
    }
}

void texdecode_etc1(const void *data, int w, int h, unsigned char *out)
{
    const uint8_t *src = (const uint8_t *)data;
    const int bw = (w + 3) / 4, bh = (h + 3) / 4;
    uint8_t px[16][3];
    for (int by = 0; by < bh; by++) {
        for (int bx = 0; bx < bw; bx++) {
            etc1_block(src + ((size_t)by * (size_t)bw + (size_t)bx) * 8, px);
            for (int y = 0; y < 4; y++) {
                const int oy = by * 4 + y;
                if (oy >= h) break;
                for (int x = 0; x < 4; x++) {
                    const int ox = bx * 4 + x;
                    if (ox >= w) break;
                    memcpy(out + ((size_t)oy * (size_t)w + (size_t)ox) * 3, px[y * 4 + x], 3);
                }
            }
        }
    }
}
