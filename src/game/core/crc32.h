/* crc32.h - class CRC32 (SecureVariable's checksum): MSB-first CRC-32 with
 * polynomial 0x04C11DB7, no reflection, no final xor; the caller passes the
 * running value. Source: /tmp/work/decomp_raw/src/CRC32__2.c. (zlib's crc32()
 * is third-party and not this class.) */
#ifndef INOTIA_GAME_CORE_CRC32_H
#define INOTIA_GAME_CORE_CRC32_H

#ifdef __cplusplus
#include <stdint.h>

class CRC32 {
public:
    CRC32();
    virtual ~CRC32();
    void     gen_table();
    /* 0xffffffff when pData is NULL or nSize < 0 */
    uint32_t update(uint32_t nCRC, const char *pData, int nSize);

private:
    uint32_t m_aTable[256];
};
#endif
#endif
