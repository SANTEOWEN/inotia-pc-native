/* lzma.h - LZMA_*: decoders for the game's LZMA blob (docs/formats.md 2.2).
 *
 * Blob layout: u8 0, u8[5] LZMA properties, u32 unpacked size, u32 ignored,
 * then the raw LZMA stream at +14. The original linked the old LZMA SDK
 * decoder (LzmaDecodeProperties/LzmaDecode); the port links the vendored
 * LZMA SDK LzmaDec (third_party/lzma), which decodes the same streams. */
#ifndef INOTIA_GAME_CORE_LZMA_H
#define INOTIA_GAME_CORE_LZMA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LZMA_BLOB_HEADER_SIZE 14

/* LZMA_Compression_* results */
enum {
    LZMA_COMPRESSION_OK          = 0,
    LZMA_COMPRESSION_UNSUPPORTED = -1,
    LZMA_COMPRESSION_BAD_HEADER  = -2,
    LZMA_COMPRESSION_NO_MEMORY   = -3,
    LZMA_COMPRESSION_BAD_DATA    = -4
};

int LZMA_GetDecodeSize(const uint8_t *pBlob);
int LZMA_Decode(const uint8_t *pBlob, int nBlobSize, uint8_t **ppOut, int *pnOutSize);
int LZMA_DecodeEx(const uint8_t *pBlob, int nBlobSize, uint8_t *pOut, int nOutSize);
int LZMA_DecodeToHeap(const uint8_t *pBlob, int nBlobSize, uint8_t **ppOut, int *pnOutSize);
int LZMA_Compression_Encode(void);
int LZMA_Compression_Decode(const uint8_t *pBlob, int nBlobSize, uint8_t **ppOut,
                            uint32_t *pnOutSize);
int LZMA_Compression_EncodeHeap(void);
int LZMA_Compression_DecodeHeap(const uint8_t *pHeap, int nOffset, int nBlobSize, uint8_t **ppOut,
                                uint32_t *pnOutSize);

#ifdef __cplusplus
}
#endif
#endif
