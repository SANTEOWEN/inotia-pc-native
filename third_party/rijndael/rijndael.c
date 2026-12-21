/* rijndael.c - see rijndael.h. FIPS-197 AES, byte oriented. The decryption
 * key schedule is the plain encryption schedule (the straightforward inverse
 * cipher walks it backwards), so rijndaelSetupDecrypt == SetupEncrypt. */
#include "rijndael.h"

static uint8_t s_aSbox[256];
static uint8_t s_aInvSbox[256];
static int s_bTablesReady;

static uint8_t xtime(uint8_t x) { return (uint8_t)((x << 1) ^ ((x & 0x80) ? 0x1b : 0)); }

static uint8_t gmul(uint8_t a, uint8_t b)
{
    uint8_t r = 0;
    while (b) {
        if (b & 1)
            r ^= a;
        a = xtime(a);
        b >>= 1;
    }
    return r;
}

static void rijndael_init_tables(void)
{
    uint8_t p = 1, q = 1;

    if (s_bTablesReady)
        return;
    /* walk the multiplicative group with generator 3, its inverse with 0xf6 */
    do {
        uint8_t x;
        p = (uint8_t)(p ^ (p << 1) ^ ((p & 0x80) ? 0x1b : 0));
        q ^= (uint8_t)(q << 1);
        q ^= (uint8_t)(q << 2);
        q ^= (uint8_t)(q << 4);
        if (q & 0x80)
            q ^= 0x09;
        x = (uint8_t)(q ^ (uint8_t)((q << 1) | (q >> 7)) ^ (uint8_t)((q << 2) | (q >> 6))
                      ^ (uint8_t)((q << 3) | (q >> 5)) ^ (uint8_t)((q << 4) | (q >> 4)));
        s_aSbox[p] = (uint8_t)(x ^ 0x63);
    } while (p != 1);
    s_aSbox[0] = 0x63;
    for (int i = 0; i < 256; i++)
        s_aInvSbox[s_aSbox[i]] = (uint8_t)i;
    s_bTablesReady = 1;
}

static uint32_t sub_word(uint32_t w)
{
    return (uint32_t)s_aSbox[w >> 24] << 24 | (uint32_t)s_aSbox[(w >> 16) & 0xff] << 16
           | (uint32_t)s_aSbox[(w >> 8) & 0xff] << 8 | s_aSbox[w & 0xff];
}

int rijndaelSetupEncrypt(uint32_t *rk, const unsigned char *key, int keybits)
{
    int nk, nr, i;
    uint8_t rcon = 1;

    rijndael_init_tables();
    if (keybits != 128 && keybits != 192 && keybits != 256)
        return 0;
    nk = keybits / 32;
    nr = nk + 6;
    for (i = 0; i < nk; i++)
        rk[i] = (uint32_t)key[4 * i] << 24 | (uint32_t)key[4 * i + 1] << 16
                | (uint32_t)key[4 * i + 2] << 8 | key[4 * i + 3];
    for (i = nk; i < 4 * (nr + 1); i++) {
        uint32_t t = rk[i - 1];
        if (i % nk == 0) {
            t = sub_word(t << 8 | t >> 24) ^ (uint32_t)rcon << 24;
            rcon = xtime(rcon);
        } else if (nk > 6 && i % nk == 4) {
            t = sub_word(t);
        }
        rk[i] = rk[i - nk] ^ t;
    }
    return nr;
}

int rijndaelSetupDecrypt(uint32_t *rk, const unsigned char *key, int keybits)
{
    return rijndaelSetupEncrypt(rk, key, keybits);
}

static void add_round_key(uint8_t s[16], const uint32_t *rk)
{
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            s[4 * c + r] ^= (uint8_t)(rk[c] >> (24 - 8 * r));
}

void rijndaelEncrypt(const uint32_t *rk, int nrounds, const unsigned char plaintext[16],
                     unsigned char ciphertext[16])
{
    uint8_t s[16], t[16];
    int i, round;

    rijndael_init_tables();
    for (i = 0; i < 16; i++)
        s[i] = plaintext[i];
    add_round_key(s, rk);
    for (round = 1; round <= nrounds; round++) {
        for (i = 0; i < 16; i++) /* SubBytes + ShiftRows */
            t[i] = s_aSbox[s[(i + 4 * (i % 4)) % 16]];
        if (round != nrounds) {
            for (int c = 0; c < 4; c++) { /* MixColumns */
                uint8_t *col = &t[4 * c];
                uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                col[0] = (uint8_t)(xtime(a0) ^ xtime(a1) ^ a1 ^ a2 ^ a3);
                col[1] = (uint8_t)(a0 ^ xtime(a1) ^ xtime(a2) ^ a2 ^ a3);
                col[2] = (uint8_t)(a0 ^ a1 ^ xtime(a2) ^ xtime(a3) ^ a3);
                col[3] = (uint8_t)(xtime(a0) ^ a0 ^ a1 ^ a2 ^ xtime(a3));
            }
        }
        for (i = 0; i < 16; i++)
            s[i] = t[i];
        add_round_key(s, rk + 4 * round);
    }
    for (i = 0; i < 16; i++)
        ciphertext[i] = s[i];
}

void rijndaelDecrypt(const uint32_t *rk, int nrounds, const unsigned char ciphertext[16],
                     unsigned char plaintext[16])
{
    uint8_t s[16], t[16];
    int i, round;

    rijndael_init_tables();
    for (i = 0; i < 16; i++)
        s[i] = ciphertext[i];
    add_round_key(s, rk + 4 * nrounds);
    for (round = nrounds - 1; round >= 0; round--) {
        for (i = 0; i < 16; i++) /* InvShiftRows + InvSubBytes */
            t[(i + 4 * (i % 4)) % 16] = s_aInvSbox[s[i]];
        for (i = 0; i < 16; i++)
            s[i] = t[i];
        add_round_key(s, rk + 4 * round);
        if (round != 0) {
            for (int c = 0; c < 4; c++) { /* InvMixColumns */
                uint8_t *col = &s[4 * c];
                uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                col[0] = (uint8_t)(gmul(a0, 14) ^ gmul(a1, 11) ^ gmul(a2, 13) ^ gmul(a3, 9));
                col[1] = (uint8_t)(gmul(a0, 9) ^ gmul(a1, 14) ^ gmul(a2, 11) ^ gmul(a3, 13));
                col[2] = (uint8_t)(gmul(a0, 13) ^ gmul(a1, 9) ^ gmul(a2, 14) ^ gmul(a3, 11));
                col[3] = (uint8_t)(gmul(a0, 11) ^ gmul(a1, 13) ^ gmul(a2, 9) ^ gmul(a3, 14));
            }
        }
    }
    for (i = 0; i < 16; i++)
        plaintext[i] = s[i];
}
