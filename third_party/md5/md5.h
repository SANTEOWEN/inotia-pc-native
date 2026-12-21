/* md5.h - the small MD5 routine libgame.so embedded (`md5` @ 0x0022a6ec).
 *
 * Third-party code, re-implemented for the port with the same interface:
 * it hashes nLength bytes and returns a pointer to a static 4-word digest
 * (A, B, C, D as little-endian words, i.e. the 16 standard digest bytes when
 * read as memory). Not thread safe, like the original. Lengths must stay
 * below 2^29 bytes: the original stores only a 32-bit bit count. */
#ifndef INOTIA_MD5_H
#define INOTIA_MD5_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t *md5(const void *pData, int nLength);

#ifdef __cplusplus
}
#endif
#endif
