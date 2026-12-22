/* cryptdata.h - EncryptData/DecryptData (AES-256 container used by
 * CS_knlEncryptDataEx/CS_knlDecryptDataEx for server data). V2 buffers start
 * with "CSD2"; anything without the "CSD" magic is V1. C++ functions in the
 * original; C linkage here (lane A's CS layer is C).
 * Source: /tmp/work/decomp_raw/src/{Encrypt,Decrypt}Data*.c, DecryptHeaderV2.c. */
#ifndef INOTIA_GAME_CORE_CRYPTDATA_H
#define INOTIA_GAME_CORE_CRYPTDATA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRYPTDATA_E_INVALID_ARGUMENT (-3)
#define CRYPTDATA_E_UNSUPPORTED      (-2) /* EncryptFile/DecryptFile */
#define CRYPTDATA_E_BAD_VERSION      (-4)
#define CRYPTDATA_E_PADDING          (-8)

int EncryptData(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                unsigned nKeySize, unsigned nFlags);
int DecryptData(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                unsigned nKeySize, unsigned *pnOutSize);
int EncryptDataV1(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize);
int EncryptDataV2(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize, unsigned nFlags);
int DecryptDataV1(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize);
int DecryptDataV2(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize, unsigned *pnOutSize);
int DecryptHeaderV2(unsigned *pnA, unsigned *pnB, unsigned *pnC, uint8_t *pD, uint8_t *pE, uint8_t *pF,
                    unsigned nG, uint8_t *pH, unsigned nI);
int CreateEncryptionKey(uint8_t aKey[32], unsigned nPadding);
int EncryptFile(void);
int DecryptFile(void);

#ifdef __cplusplus
}
#endif
#endif
