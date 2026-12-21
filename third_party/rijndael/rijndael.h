/* rijndael.h - AES (Rijndael) block cipher with the API of the public-domain
 * "rijndael.c" reference code (Philip J. Erdelsky) that libgame.so embedded:
 * rijndaelSetupEncrypt/SetupDecrypt/Encrypt/Decrypt.
 *
 * Third-party code, re-implemented for the port (byte-oriented, not the
 * original T-table form). Round keys are uint32_t here; the original stored
 * them in `unsigned long` (64-bit on arm64), which no caller depends on. */
#ifndef INOTIA_RIJNDAEL_H
#define INOTIA_RIJNDAEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEYLENGTH(keybits) ((keybits) / 8)
#define RKLENGTH(keybits)  ((keybits) / 8 + 28)
#define NROUNDS(keybits)   ((keybits) / 32 + 6)

/* Both return the number of rounds (10, 12 or 14), 0 for a bad key size. */
int  rijndaelSetupEncrypt(uint32_t *rk, const unsigned char *key, int keybits);
int  rijndaelSetupDecrypt(uint32_t *rk, const unsigned char *key, int keybits);
void rijndaelEncrypt(const uint32_t *rk, int nrounds, const unsigned char plaintext[16],
                     unsigned char ciphertext[16]);
void rijndaelDecrypt(const uint32_t *rk, int nrounds, const unsigned char ciphertext[16],
                     unsigned char plaintext[16]);

#ifdef __cplusplus
}
#endif
#endif
