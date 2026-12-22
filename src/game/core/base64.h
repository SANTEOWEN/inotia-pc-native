/* base64.h - the two Base64 codecs in libgame.so:
 *  - Base64encode_len/Base64encode/Base64decode_len/Base64decode: the
 *    Apache ap_base64 API (third-party; reimplemented with the same behaviour).
 *  - Base64Encode/Base64Decode: the game's own malloc-returning variant,
 *    optionally with "\r\n" every 64 output characters.
 * Used by the server save upload/download. */
#ifndef INOTIA_GAME_CORE_BASE64_H
#define INOTIA_GAME_CORE_BASE64_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int Base64encode_len(int nLength);
int Base64encode(char *szOut, const char *pData, int nLength);
int Base64decode_len(const char *szCoded);
int Base64decode(char *pOut, const char *szCoded);

/* *ppOut is malloc'ed (free with free()); returns 0 or -1. */
int Base64Encode(const uint8_t *pData, size_t nSize, int bLineBreak, char **ppOut, size_t *pnOut);
/* nLength == (size_t)-1 (as int) means strlen; characters outside the
 * alphabet are skipped. */
int Base64Decode(const char *szCoded, size_t nLength, uint8_t **ppOut, size_t *pnOut);

#ifdef __cplusplus
}
#endif
#endif
