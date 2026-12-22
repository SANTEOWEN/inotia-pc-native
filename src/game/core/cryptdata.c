/* cryptdata.c - EncryptData/DecryptData dispatch. The V1/V2 bodies
 * (rijndael-based, heavily vectorised in the Ghidra output) are not
 * decompiled yet; they fail with -1 so callers treat the data as invalid. */
#include "game/core/cryptdata.h"

#include <stddef.h>

#include "game/todo.h"

/* 0x00230910 size 36 */
int EncryptData(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                unsigned nKeySize, unsigned nFlags)
{
    if (pOut == NULL || nOutSize == 0 || pIn == NULL || nInSize == 0 || pKey == NULL || nKeySize == 0)
        return CRYPTDATA_E_INVALID_ARGUMENT;
    return EncryptDataV2(pOut, nOutSize, pIn, nInSize, pKey, nKeySize, nFlags);
}

/* 0x00231c74 size 96 */
int DecryptData(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                unsigned nKeySize, unsigned *pnOutSize)
{
    if (pOut == NULL || nOutSize == 0 || pIn == NULL || nInSize == 0 || pKey == NULL || nKeySize == 0)
        return CRYPTDATA_E_INVALID_ARGUMENT;
    if (pIn[0] != 'C' || pIn[1] != 'S' || pIn[2] != 'D')
        return DecryptDataV1(pOut, nOutSize, pIn, nInSize, pKey, nKeySize);
    if (pIn[3] == '2')
        return DecryptDataV2(pOut, nOutSize, pIn, nInSize, pKey, nKeySize, pnOutSize);
    return CRYPTDATA_E_BAD_VERSION;
}

/* 0x0022f7cc size 788 */
int EncryptDataV1(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize)
{
    (void)pOut; (void)nOutSize; (void)pIn; (void)nInSize; (void)pKey; (void)nKeySize;
    INOTIA_TODO("EncryptDataV1");
    return -1;
}

/* 0x0022ff0c size 2564 */
int EncryptDataV2(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize, unsigned nFlags)
{
    (void)pOut; (void)nOutSize; (void)pIn; (void)nInSize; (void)pKey; (void)nKeySize; (void)nFlags;
    INOTIA_TODO("EncryptDataV2");
    return -1;
}

/* 0x00231478 size 852 */
int DecryptDataV1(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize)
{
    (void)pOut; (void)nOutSize; (void)pIn; (void)nInSize; (void)pKey; (void)nKeySize;
    INOTIA_TODO("DecryptDataV1");
    return -1;
}

/* 0x002317cc size 1192 */
int DecryptDataV2(uint8_t *pOut, unsigned nOutSize, const uint8_t *pIn, unsigned nInSize, const uint8_t *pKey,
                  unsigned nKeySize, unsigned *pnOutSize)
{
    (void)pOut; (void)nOutSize; (void)pIn; (void)nInSize; (void)pKey; (void)nKeySize; (void)pnOutSize;
    INOTIA_TODO("DecryptDataV2");
    return -1;
}

/* 0x00230934 size 2396 */
int DecryptHeaderV2(unsigned *pnA, unsigned *pnB, unsigned *pnC, uint8_t *pD, uint8_t *pE, uint8_t *pF,
                    unsigned nG, uint8_t *pH, unsigned nI)
{
    (void)pnA; (void)pnB; (void)pnC; (void)pD; (void)pE; (void)pF; (void)nG; (void)pH; (void)nI;
    INOTIA_TODO("DecryptHeaderV2");
    return -1;
}

/* 0x0022f4c8 size 332: random 32-byte session key (takes the padding count). */
int CreateEncryptionKey(uint8_t aKey[32], unsigned nPadding)
{
    (void)aKey; (void)nPadding;
    INOTIA_TODO("CreateEncryptionKey");
    return -1;
}

/* 0x00231dc0 size 8 */
int EncryptFile(void)
{
    return CRYPTDATA_E_UNSUPPORTED;
}

/* 0x00231dc8 size 8 */
int DecryptFile(void)
{
    return CRYPTDATA_E_UNSUPPORTED;
}
