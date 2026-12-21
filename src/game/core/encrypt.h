/* encrypt.h - ENCRYPT_*: the save-file cipher.
 *
 * ENCRYPT_Process2 XORs the buffer with a 256-byte key table plus a
 * user key string and keeps a 3-byte trailer right after the data:
 *   [n+0] sum of the encrypted bytes, [n+1] start index into the key table,
 *   [n+2] sum of the plain bytes.
 * The buffer therefore needs nSize + ENCRYPT_TRAILER_SIZE bytes. */
#ifndef INOTIA_GAME_CORE_ENCRYPT_H
#define INOTIA_GAME_CORE_ENCRYPT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ENCRYPT_TRAILER_SIZE 3

uint8_t ENCRYPT_GetKey(int nIndex);
/* bDecrypt == 0 encrypts (and writes the trailer); otherwise decrypts and
 * returns whether both checksums match. szKey NULL means "123". */
int ENCRYPT_Process2(uint8_t *pData, int nSize, int bDecrypt, const char *szKey);

#ifdef __cplusplus
}
#endif
#endif
