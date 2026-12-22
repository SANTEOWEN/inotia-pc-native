/* base64.c - Base64 codecs. Source: /tmp/work/decomp_raw/src/Base64{encode,decode,Encode__2,Decode__2}.c. */
#include "game/core/base64.h"

#include <stdlib.h>
#include <string.h>

static const char s_szAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Value of a Base64 character, or B64_INVALID (64 in the Apache table, 65 = 'A'
 * in the game's table; both mean "not in the alphabet"). */
#define B64_INVALID 64

static unsigned b64_Value(unsigned char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 26;
    if (c >= '0' && c <= '9')
        return c - '0' + 52;
    if (c == '+')
        return 62;
    if (c == '/')
        return 63;
    return B64_INVALID;
}

/* 0x0022a480 size 40 */
int Base64encode_len(int nLength)
{
    return ((nLength + 2) / 3 * 4) | 1;
}

/* 0x0022a4a8 size 280: returns the output length including the NUL. */
int Base64encode(char *szOut, const char *pData, int nLength)
{
    const unsigned char *p = (const unsigned char *)pData;
    char *o = szOut;
    int i;

    for (i = 0; i < nLength - 2; i += 3) {
        *o++ = s_szAlphabet[p[i] >> 2];
        *o++ = s_szAlphabet[(p[i] & 3) << 4 | p[i + 1] >> 4];
        *o++ = s_szAlphabet[(p[i + 1] & 0xf) << 2 | p[i + 2] >> 6];
        *o++ = s_szAlphabet[p[i + 2] & 0x3f];
    }
    if (i < nLength) {
        *o++ = s_szAlphabet[p[i] >> 2];
        if (i == nLength - 1) {
            *o++ = s_szAlphabet[(p[i] & 3) << 4];
            *o++ = '=';
        } else {
            *o++ = s_szAlphabet[(p[i] & 3) << 4 | p[i + 1] >> 4];
            *o++ = s_szAlphabet[(p[i + 1] & 0xf) << 2];
        }
        *o++ = '=';
    }
    *o++ = '\0';
    return (int)(o - szOut);
}

static int b64_CountValid(const char *szCoded)
{
    int n = 0;

    while (b64_Value((unsigned char)szCoded[n]) != B64_INVALID)
        n++;
    return n;
}

/* 0x0022a2f4 size 64 */
int Base64decode_len(const char *szCoded)
{
    return (b64_CountValid(szCoded) + 3) / 4 * 3 + 1;
}

/* 0x0022a334 size 332: decodes the leading run of alphabet characters;
 * returns the number of bytes (a NUL is written after them). */
int Base64decode(char *pOut, const char *szCoded)
{
    const unsigned char *p = (const unsigned char *)szCoded;
    unsigned char *o = (unsigned char *)pOut;
    int nValid = b64_CountValid(szCoded);
    int nDecoded = (nValid + 3) / 4 * 3;
    int nLeft = nValid;

    while (nLeft > 4) {
        *o++ = (unsigned char)(b64_Value(p[0]) << 2 | b64_Value(p[1]) >> 4);
        *o++ = (unsigned char)(b64_Value(p[1]) << 4 | b64_Value(p[2]) >> 2);
        *o++ = (unsigned char)(b64_Value(p[2]) << 6 | b64_Value(p[3]));
        p += 4;
        nLeft -= 4;
    }
    if (nLeft > 1)
        *o++ = (unsigned char)(b64_Value(p[0]) << 2 | b64_Value(p[1]) >> 4);
    if (nLeft > 2)
        *o++ = (unsigned char)(b64_Value(p[1]) << 4 | b64_Value(p[2]) >> 2);
    if (nLeft > 3)
        *o++ = (unsigned char)(b64_Value(p[2]) << 6 | b64_Value(p[3]));
    *o = '\0';
    return nDecoded - ((4 - nLeft) & 3);
}

#define B64_LINE_INPUT 48 /* input bytes per line: 64 output characters */

/* 0x0022ef5c size 496 */
int Base64Encode(const uint8_t *pData, size_t nSize, int bLineBreak, char **ppOut, size_t *pnOut)
{
    size_t nLine = bLineBreak ? B64_LINE_INPUT : nSize;
    size_t nGroups, nCapacity, nEnd, i = 0, o = 0;
    char *szOut;

    if (pData == NULL || ppOut == NULL || pnOut == NULL)
        return -1;
    nGroups = (nSize + 2) / 3;
    nCapacity = (nGroups * 4 + (bLineBreak ? nGroups >> 3 : 0)) | 1;
    *pnOut = nCapacity;
    szOut = (char *)malloc(nCapacity);
    if (szOut == NULL) {
        *pnOut = 0;
        return -1;
    }
    for (nEnd = nLine;; nEnd += nLine) {
        size_t nLimit = nEnd < nSize ? nEnd : nSize;

        for (; i + 2 < nLimit; i += 3) {
            szOut[o++] = s_szAlphabet[pData[i] >> 2];
            szOut[o++] = s_szAlphabet[(pData[i] & 3) << 4 | pData[i + 1] >> 4];
            szOut[o++] = s_szAlphabet[(pData[i + 1] & 0xf) << 2 | pData[i + 2] >> 6];
            szOut[o++] = s_szAlphabet[pData[i + 2] & 0x3f];
        }
        if (nSize <= nEnd)
            break;
        szOut[o++] = '\r';
        szOut[o++] = '\n';
        nEnd = nLimit;
    }
    if (i + 1 < nSize) {
        szOut[o++] = s_szAlphabet[pData[i] >> 2];
        szOut[o++] = s_szAlphabet[(pData[i] & 3) << 4 | pData[i + 1] >> 4];
        szOut[o++] = s_szAlphabet[(pData[i + 1] & 0xf) << 2];
        szOut[o++] = '=';
    } else if (i < nSize) {
        szOut[o++] = s_szAlphabet[pData[i] >> 2];
        szOut[o++] = s_szAlphabet[(pData[i] & 3) << 4];
        szOut[o++] = '=';
        szOut[o++] = '=';
    }
    szOut[o] = '\0';
    *ppOut = szOut;
    *pnOut = o;
    return 0;
}

/* 0x0022f14c size 336
 * Groups of four alphabet characters (others skipped) become three bytes;
 * the length grows by (characters in the group - 1), so a trailing group
 * with no characters (e.g. a final "\r\n") lowers it by one, as in the
 * original. */
int Base64Decode(const char *szCoded, size_t nLength, uint8_t **ppOut, size_t *pnOut)
{
    uint8_t *pOut;
    size_t nOut = 0;
    size_t i = 0;

    if (szCoded == NULL || ppOut == NULL || pnOut == NULL)
        return -1;
    if ((int)nLength == -1)
        nLength = strlen(szCoded);
    *pnOut = nLength * 3 + 12;
    pOut = (uint8_t *)malloc(*pnOut);
    *ppOut = pOut;
    if (pOut == NULL) {
        *pnOut = 0;
        return -1;
    }
    while (i < nLength) {
        unsigned aValue[4] = { 0, 0, 0, 0 };
        size_t n = 0;

        for (; i < nLength && n < 4; i++) {
            unsigned v = b64_Value((unsigned char)szCoded[i]);
            if (v != B64_INVALID)
                aValue[n++] = v;
        }
        if (n == 0 && nOut == 0)
            break; /* the original would wrap the size_t length here */
        pOut[nOut] = (uint8_t)(aValue[0] << 2 | aValue[1] >> 4);
        pOut[nOut + 1] = (uint8_t)(aValue[1] << 4 | aValue[2] >> 2);
        pOut[nOut + 2] = (uint8_t)(aValue[2] << 6 | aValue[3]);
        nOut = nOut + n - 1;
    }
    *pnOut = nOut;
    return 0;
}
