/* Unit tests for the software texture decoders used by the GLES1 shim. */
#include "platform/gles1_texdecode.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static void test_palette4_rgba8(void)
{
    /* 16-entry RGBA8 palette, 2x2 image, indices 0 1 / 2 15 (high nibble first) */
    unsigned char blob[16 * 4 + 2];
    memset(blob, 0, sizeof blob);
    for (int i = 0; i < 16; i++) { blob[i*4] = (unsigned char)(i * 10); blob[i*4+3] = 200; }
    blob[64] = 0x01; blob[65] = 0x2F;
    unsigned char out[16];
    CHECK(texdecode_paletted(0x8B91, blob, (int)sizeof blob, 2, 2, 0, out) == 0);
    CHECK(out[0] == 0 && out[4] == 10 && out[8] == 20 && out[12] == 150 && out[15] == 200);
    CHECK(texdecode_paletted(0x8B91, blob, 65, 2, 2, 0, out) == -1); /* truncated */
}

static void test_palette8_565_mips(void)
{
    /* 256-entry R5G6B5 palette, 2x2 base + 1x1 mip */
    static unsigned char blob[512 + 4 + 1];
    memset(blob, 0, sizeof blob);
    blob[2 * 7] = 0x00; blob[2 * 7 + 1] = 0xF8;  /* entry 7 = pure red (0xF800 LE) */
    blob[512 + 4] = 7;                           /* mip 1 pixel uses entry 7 */
    unsigned char out[4];
    CHECK(texdecode_paletted(0x8B97, blob, (int)sizeof blob, 2, 2, 1, out) == 0);
    CHECK(out[0] == 255 && out[1] == 0 && out[2] == 0 && out[3] == 255);
}

static void test_etc1(void)
{
    /* individual mode, base colors (0x8,0x8,0x8)/(0x4,...), tables 0, all
     * pixel indices 0 => +2 modifier. Left sub-block 136+2, right 68+2. */
    const unsigned char blk[8] = { 0x84, 0x84, 0x84, 0x00, 0, 0, 0, 0 };
    unsigned char rgb[4 * 4 * 3];
    texdecode_etc1(blk, 4, 4, rgb);
    CHECK(rgb[0] == 138 && rgb[1] == 138 && rgb[2] == 138);           /* (0,0) */
    CHECK(rgb[(0 * 4 + 3) * 3] == 70);                                /* (3,0) */
    /* differential mode, all MSBs set on pixel 0 => index 2 => -2 */
    const unsigned char blk2[8] = { 0x80, 0x80, 0x80, 0x02, 0x00, 0x01, 0x00, 0x00 };
    texdecode_etc1(blk2, 4, 4, rgb);
    CHECK(rgb[0] == 132 - 2); /* 5-bit 16 expands to 132 */
}

int main(void)
{
    test_palette4_rgba8();
    test_palette8_565_mips();
    test_etc1();
    if (fails) { fprintf(stderr, "%d failure(s)\n", fails); return 1; }
    printf("texdecode: all tests passed\n");
    return 0;
}
