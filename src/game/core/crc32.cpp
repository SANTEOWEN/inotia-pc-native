/* crc32.cpp - class CRC32. Source: /tmp/work/decomp_raw/src/CRC32__2.c. */
#include "game/core/crc32.h"

#define CRC32_POLYNOMIAL 0x04c11db7u

/* 0x00268f60 size 204: the constructor builds the table (inlined gen_table). */
CRC32::CRC32()
{
    gen_table();
}

/* 0x002690ec size 4 */
CRC32::~CRC32() {}

/* 0x0026902c size 192 */
void CRC32::gen_table()
{
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i << 24;

        for (int nBit = 0; nBit < 8; nBit++)
            c = (c & 0x80000000u) ? (c << 1) ^ CRC32_POLYNOMIAL : c << 1;
        m_aTable[i] = c;
    }
}

/* 0x00269114 size 64 */
uint32_t CRC32::update(uint32_t nCRC, const char *pData, int nSize)
{
    if (pData == nullptr || nSize < 0)
        return 0xffffffffu;
    while (nSize-- > 0)
        nCRC = m_aTable[(uint8_t)*pData++ ^ (nCRC >> 24)] ^ (nCRC << 8);
    return nCRC;
}
