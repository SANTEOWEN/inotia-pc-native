/* container.c -- resource wrapper / LZMA handling (see docs/formats.md). */
#include "container.h"

#include <stdlib.h>
#include <string.h>

#include "LzmaDec.h"

static void *lz_alloc(ISzAllocPtr p, size_t size) { (void)p; return malloc(size); }
static void lz_free(ISzAllocPtr p, void *addr) { (void)p; free(addr); }
static const ISzAlloc g_lz_alloc = { lz_alloc, lz_free };

/* Upper bound for one decoded resource; the largest real one is < 1 MiB. */
#define MAX_UNPACKED (256u * 1024u * 1024u)

int lzma_blob_decode(const uint8_t *blob, size_t size, Buf *out)
{
    uint32_t usz;
    SizeT dst_len, src_len;
    ELzmaStatus status;
    SRes res;

    out->data = NULL;
    out->size = 0;
    if (size < 14) return -1;
    if (blob[1] >= 9 * 5 * 5) return -1; /* invalid lc/lp/pb byte */
    usz = rd32(blob + 6);
    if (usz > MAX_UNPACKED) return -1;
    out->data = (uint8_t *)malloc(usz ? usz : 1);
    if (!out->data) return -1;
    dst_len = usz;
    src_len = size - 14;
    res = LzmaDecode(out->data, &dst_len, blob + 14, &src_len, blob + 1, LZMA_PROPS_SIZE,
                     LZMA_FINISH_ANY, &status, &g_lz_alloc);
    if (res != SZ_OK || dst_len != usz) {
        LOGV("lzma: res=%d status=%d got=%lu want=%lu\n", (int)res, (int)status,
             (unsigned long)dst_len, (unsigned long)usz);
        buf_free(out);
        return -1;
    }
    out->size = usz;
    return 0;
}

WrapKind wrapper_detect(const uint8_t *data, size_t size)
{
    if (size >= 15 && data[0] == 0x01 && data[1] == 0x00 && data[2] < 9 * 5 * 5) return WRAP_LZMA;
    if (size >= 1 && data[0] == 0x00) return WRAP_STORED;
    return WRAP_NONE;
}

int wrapper_decode(const uint8_t *data, size_t size, Buf *out, WrapKind *kind)
{
    WrapKind k = wrapper_detect(data, size);
    if (kind) *kind = k;
    if (k == WRAP_LZMA) {
        if (lzma_blob_decode(data + 1, size - 1, out) == 0) return 0;
        /* fall through: treat as unwrapped if it does not decode */
        if (kind) *kind = WRAP_NONE;
        k = WRAP_NONE;
    }
    {
        size_t skip = (k == WRAP_STORED) ? 1 : 0;
        out->size = size - skip;
        out->data = (uint8_t *)malloc(out->size ? out->size : 1);
        if (!out->data) return -1;
        memcpy(out->data, data + skip, out->size);
    }
    return 0;
}
