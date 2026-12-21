/* tables.c -- memorytext, EXCELDATA tables (game.dat, eventdata.dat), maps. */
#include "formats.h"

#include <stdlib.h>
#include <string.h>

static void text_escape(Text *t, const uint8_t *s, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        uint8_t c = s[i];
        if (c == '\\') text_printf(t, "\\\\");
        else if (c == '\n') text_printf(t, "\\n");
        else if (c == '\r') text_printf(t, "\\r");
        else if (c == '\t') text_printf(t, "\\t");
        else if (c < 0x20 || c == 0x7F) text_printf(t, "\\x%02x", c);
        else text_printf(t, "%c", c);
    }
}

int memorytext_dump(const uint8_t *data, size_t size, const char *outpath)
{
    uint32_t n, i;
    Text t = { 0 };
    int rc;
    if (size < 4) return -1;
    n = rd32(data);
    if (4 + (size_t)n * 3 > size) return -1;
    text_printf(&t, "# memorytext: %u strings (index<TAB>text; \\n \\t \\xNN escaped)\n", n);
    for (i = 0; i < n; i++) {
        uint32_t off = rd24(data + 4 + 3 * i);
        uint32_t end = (i + 1 < n) ? rd24(data + 4 + 3 * (i + 1)) : (uint32_t)size;
        if (off > end || end > size) { text_free(&t); return -1; }
        while (end > off && data[end - 1] == 0) end--; /* strip NUL terminator */
        text_printf(&t, "%u\t", i);
        text_escape(&t, data + off, end - off);
        text_printf(&t, "\n");
    }
    rc = write_file(outpath, t.s ? t.s : "", t.len);
    text_free(&t);
    return rc;
}

int gamedata_split(const uint8_t *data, size_t size, const char *outdir)
{
    unsigned n, i;
    size_t base;
    Text man = { 0 };
    int rc = 0;
    if (size < 2) return -1;
    n = rd16(data);
    base = 2 + (size_t)(n + 1) * 3;
    if (base > size) return -1;
    text_printf(&man, "# game.dat: %u EXCELDATA tables\n# index offset records record_size\n", n);
    for (i = 0; i < n; i++) {
        size_t off = base + rd24(data + 2 + 3 * i);
        size_t end = base + rd24(data + 2 + 3 * (i + 1));
        uint32_t cnt;
        unsigned rs;
        char *path;
        if (off + 6 > end || end > size) { rc = -1; continue; }
        cnt = rd32(data + off);
        rs = rd16(data + off + 4);
        if (6 + (size_t)cnt * rs != end - off) {
            text_printf(&man, "%3u %7lu <bad table header>\n", i, (unsigned long)(off - base));
            rc = -1;
            continue;
        }
        text_printf(&man, "%3u %7lu %6u %3u\n", i, (unsigned long)(off - base), cnt, rs);
        path = str_printf("%s/table_%03u.bin", outdir, i);
        if (!path || write_file(path, data + off + 6, (size_t)cnt * rs) != 0) rc = -1;
        free(path);
    }
    {
        char *mp = str_printf("%s/manifest.txt", outdir);
        if (!mp || write_file(mp, man.s ? man.s : "", man.len) != 0) rc = -1;
        free(mp);
    }
    text_free(&man);
    return rc;
}

int eventdata_dump(const uint8_t *data, size_t size, const char *outpath)
{
    uint32_t cnt, i;
    unsigned rs;
    Text t = { 0 };
    int rc;
    if (size < 6) return -1;
    cnt = rd32(data);
    rs = rd16(data + 4);
    if (rs != 10 || 6 + (size_t)cnt * rs != size) return -1;
    text_printf(&t, "# eventdata: %u records of %u bytes\n# index op arg u16 u32 text_id\n", cnt, rs);
    for (i = 0; i < cnt; i++) {
        const uint8_t *r = data + 6 + (size_t)i * rs;
        text_printf(&t, "%u\t%u\t%u\t%u\t%u\t%u\n", i, r[0], r[1], rd16(r + 2), rd32(r + 4), rd16(r + 8));
    }
    rc = write_file(outpath, t.s ? t.s : "", t.len);
    text_free(&t);
    return rc;
}

int map_dump(const uint8_t *data, size_t size, const char *outpath)
{
    Text t = { 0 };
    size_t p = 4;
    unsigned w, h, x, y, groups, g, links, i;
    int rc;
    if (size < 4) return -1;
    w = data[2];
    h = data[3];
    if (p + (size_t)w * h * 2 + 11 > size) return -1;
    text_printf(&t, "# map: header %02x %02x, %ux%u cells (16x16 px)\n", data[0], data[1], w, h);
    text_printf(&t, "[base] attr:tile (attr = high nibble of byte0, tile = (byte0&7)<<8 | byte1)\n");
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const uint8_t *c = data + p + ((size_t)y * w + x) * 2;
            text_printf(&t, "%s%x:%u", x ? " " : "", c[0] >> 4, ((c[0] & 7u) << 8) | c[1]);
        }
        text_printf(&t, "\n");
    }
    p += (size_t)w * h * 2;
    text_printf(&t, "[features] count=%u layer_sizes=%u,%u,%u,%u\n", rd16(data + p), rd16(data + p + 2),
                rd16(data + p + 4), rd16(data + p + 6), rd16(data + p + 8));
    p += 10;
    groups = data[p++];
    text_printf(&t, "[objects] groups=%u\n", groups);
    for (g = 0; g < groups; g++) {
        unsigned gh, n, k;
        if (p + 3 > size) goto bad;
        gh = data[p];
        n = rd16(data + p + 1);
        p += 3;
        text_printf(&t, "group %u: hdr=0x%02x layer=%u sub=%u items=%u\n", g, gh, gh >> 4, (gh >> 2) & 3, n);
        for (k = 0; k < n; k++) {
            const uint8_t *e = data + p;
            if (p + 4 > size) goto bad;
            text_printf(&t, "  x=%u y=%u kind=%u flag=%u id=%u\n", e[0], e[1], e[2] >> 4, (e[2] >> 3) & 1,
                        ((e[2] & 7u) << 8) | e[3]);
            p += 4;
        }
    }
    if (p >= size) goto bad;
    links = data[p++];
    text_printf(&t, "[links] count=%u\n", links);
    for (i = 0; i < links; i++) {
        const uint8_t *e = data + p;
        if (p + 6 > size) goto bad;
        text_printf(&t, "  %u %u %u %u target=%u\n", e[0], e[1], e[2], e[3], (e[4] << 8) | e[5]);
        p += 6;
    }
    if (p != size) text_printf(&t, "# WARNING: %lu trailing bytes\n", (unsigned long)(size - p));
    rc = write_file(outpath, t.s, t.len);
    text_free(&t);
    return rc;
bad:
    text_free(&t);
    return -1;
}
