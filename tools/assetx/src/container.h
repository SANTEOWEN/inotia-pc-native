/* container.h -- the 1-byte "resource wrapper" and Com2uS LZMA blobs. */
#ifndef ASSETX_CONTAINER_H
#define ASSETX_CONTAINER_H

#include "util.h"

typedef enum {
    WRAP_NONE = 0,   /* no wrapper byte: file is the payload */
    WRAP_STORED = 1, /* byte 0 == 0x00: payload follows uncompressed */
    WRAP_LZMA = 2    /* byte 0 == 0x01: Com2uS LZMA blob follows */
} WrapKind;

/*
 * Com2uS LZMA blob (what LZMA_Decode() in libgame.so consumes):
 *   +0  u8      unused (always 0)
 *   +1  u8[5]   LZMA properties (lc/lp/pb byte + u32 dictionary size)
 *   +6  u32     uncompressed size
 *   +10 u32     garbage (upper half of a classic .lzma 64-bit size; ignore)
 *   +14 ...     raw LZMA1 stream
 * Returns 0 on success; *out is malloc'd.
 */
int lzma_blob_decode(const uint8_t *blob, size_t size, Buf *out);

/* Heuristically detects the resource wrapper. */
WrapKind wrapper_detect(const uint8_t *data, size_t size);

/* Strips the wrapper (decompressing if needed). Always returns a fresh copy. */
int wrapper_decode(const uint8_t *data, size_t size, Buf *out, WrapKind *kind);

#endif
