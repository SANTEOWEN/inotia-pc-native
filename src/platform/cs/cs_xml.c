/* cs_xml.c - jGetStringFromXml[Ex]: localized strings from the APK's
 * res/xml/<file>.xml (WrapperUserDefined.GetStringFromXml[Ex]).
 *
 * The files are plist-like:
 *     <key>GET_USER_DID_FAIL</key>
 *     <array><string>Korean</string><string>English</string>...</array>
 * The Ex variant returns the index-th <string> of the array that follows the
 * key (falling back to index 0); the plain variant the last <string> after
 * the key. Both return a static 0x808-byte buffer that is "" when nothing
 * was found, as the native helper did.
 *
 * Lookup: <data>/res/xml/<file>.xml, then <data>/xml/<file>.xml. The file may
 * be the compiled binary AXML straight from the APK or a decoded text XML;
 * both are parsed here into the same start/end/text event list, so the asset
 * pipeline only has to copy res/xml/ out of the APK. */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cs_xml"

typedef enum { XEV_START, XEV_END, XEV_TEXT } xml_ev_type;
typedef struct { xml_ev_type type; char *s; } xml_ev;
typedef struct { xml_ev *ev; int n, cap; } xml_doc;

static void doc_add(xml_doc *d, xml_ev_type t, const char *s, size_t len)
{
    if (d->n == d->cap) {
        int cap = d->cap ? d->cap * 2 : 64;
        xml_ev *ev = (xml_ev *)realloc(d->ev, (size_t)cap * sizeof *ev);
        if (!ev) return;
        d->ev = ev;
        d->cap = cap;
    }
    char *copy = (char *)malloc(len + 1);
    if (!copy) return;
    memcpy(copy, s, len);
    copy[len] = 0;
    d->ev[d->n].type = t;
    d->ev[d->n].s = copy;
    d->n++;
}

static void doc_free(xml_doc *d)
{
    for (int i = 0; i < d->n; i++) free(d->ev[i].s);
    free(d->ev);
    memset(d, 0, sizeof *d);
}

/* ---- binary AXML ------------------------------------------------------------ */

static uint16_t rd16(const unsigned char *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const unsigned char *p) { return (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24); }

typedef struct { const unsigned char *base; size_t size; uint32_t count, flags, strings; const unsigned char *offsets; } axml_pool;

/* Appends the UTF-8 form of string `idx` to out (cap bytes). */
static void axml_string(const axml_pool *sp, uint32_t idx, char *out, size_t cap)
{
    out[0] = 0;
    if (idx >= sp->count) return;
    size_t off = sp->strings + rd32(sp->offsets + 4 * idx);
    const unsigned char *p = sp->base + off;
    const unsigned char *end = sp->base + sp->size;
    size_t o = 0;
    if (p >= end) return;
    if (sp->flags & 0x100) { /* UTF-8: char count, byte count, bytes */
        if (*p & 0x80) p += 2; else p += 1;
        size_t n = *p;
        if (*p & 0x80) { n = ((size_t)(p[0] & 0x7f) << 8) | p[1]; p += 2; } else p += 1;
        if (p + n > end) return;
        if (n >= cap) n = cap - 1;
        memcpy(out, p, n);
        out[n] = 0;
        return;
    }
    size_t n = rd16(p);
    p += 2;
    if (n & 0x8000) { n = ((n & 0x7fff) << 16) | rd16(p); p += 2; }
    for (size_t i = 0; i < n && p + 2 <= end; i++, p += 2) {
        uint32_t c = rd16(p);
        if (c >= 0xd800 && c < 0xdc00 && i + 1 < n) { /* surrogate pair */
            uint32_t lo = rd16(p + 2);
            c = 0x10000 + ((c - 0xd800) << 10) + (lo - 0xdc00);
            p += 2;
            i++;
        }
        unsigned char b[4];
        int nb;
        if (c < 0x80) { b[0] = (unsigned char)c; nb = 1; }
        else if (c < 0x800) { b[0] = (unsigned char)(0xc0 | c >> 6); b[1] = (unsigned char)(0x80 | (c & 0x3f)); nb = 2; }
        else if (c < 0x10000) { b[0] = (unsigned char)(0xe0 | c >> 12); b[1] = (unsigned char)(0x80 | ((c >> 6) & 0x3f)); b[2] = (unsigned char)(0x80 | (c & 0x3f)); nb = 3; }
        else { b[0] = (unsigned char)(0xf0 | c >> 18); b[1] = (unsigned char)(0x80 | ((c >> 12) & 0x3f)); b[2] = (unsigned char)(0x80 | ((c >> 6) & 0x3f)); b[3] = (unsigned char)(0x80 | (c & 0x3f)); nb = 4; }
        if (o + (size_t)nb >= cap) break;
        memcpy(out + o, b, (size_t)nb);
        o += (size_t)nb;
    }
    out[o] = 0;
}

static int parse_axml(const unsigned char *d, size_t size, xml_doc *doc)
{
    axml_pool sp;
    static char buf[0x2000];
    size_t pos = 8;

    memset(&sp, 0, sizeof sp);
    while (pos + 8 <= size) {
        uint16_t type = rd16(d + pos);
        uint32_t csize = rd32(d + pos + 4);
        if (csize < 8 || pos + csize > size) break;
        const unsigned char *c = d + pos;
        if (type == 0x0001) { /* string pool */
            sp.base = c;
            sp.size = csize;
            sp.count = rd32(c + 8);
            sp.flags = rd32(c + 16);
            sp.strings = rd32(c + 20);
            sp.offsets = c + rd16(c + 2);
        } else if (type == 0x0102 && sp.base) { /* start element: ns, name at +16/+20 */
            axml_string(&sp, rd32(c + 20), buf, sizeof buf);
            doc_add(doc, XEV_START, buf, strlen(buf));
        } else if (type == 0x0103 && sp.base) {
            axml_string(&sp, rd32(c + 20), buf, sizeof buf);
            doc_add(doc, XEV_END, buf, strlen(buf));
        } else if (type == 0x0104 && sp.base) { /* CDATA: data string index at +16 */
            axml_string(&sp, rd32(c + 16), buf, sizeof buf);
            doc_add(doc, XEV_TEXT, buf, strlen(buf));
        }
        pos += csize;
    }
    return sp.base ? 0 : -1;
}

/* ---- text XML (decoded with apktool & co.) --------------------------------- */

static void unescape_into(xml_doc *doc, const char *s, size_t n)
{
    char *t = (char *)malloc(n + 1);
    size_t o = 0;
    if (!t) return;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '&') {
            static const struct { const char *e; char c; } ents[] = {
                { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&quot;", '"' }, { "&apos;", '\'' } };
            size_t k;
            for (k = 0; k < sizeof ents / sizeof ents[0]; k++) {
                size_t el = strlen(ents[k].e);
                if (i + el <= n && !strncmp(s + i, ents[k].e, el)) { t[o++] = ents[k].c; i += el - 1; break; }
            }
            if (k < sizeof ents / sizeof ents[0]) continue;
        }
        t[o++] = s[i];
    }
    doc_add(doc, XEV_TEXT, t, o);
    free(t);
}

static void parse_text_xml(const char *s, xml_doc *doc)
{
    while (*s) {
        if (*s != '<') {
            const char *e = strchr(s, '<');
            size_t n = e ? (size_t)(e - s) : strlen(s);
            size_t k;
            for (k = 0; k < n && (s[k] == ' ' || s[k] == '\n' || s[k] == '\r' || s[k] == '\t'); k++) {}
            if (k < n) unescape_into(doc, s, n);
            s += n;
            continue;
        }
        if (!strncmp(s, "<!--", 4)) { const char *e = strstr(s, "-->"); s = e ? e + 3 : s + strlen(s); continue; }
        if (s[1] == '?' || s[1] == '!') { const char *e = strchr(s, '>'); s = e ? e + 1 : s + strlen(s); continue; }
        int end = s[1] == '/';
        const char *name = s + 1 + end;
        size_t nl = strcspn(name, " \t\r\n/>");
        const char *close = strchr(name, '>');
        if (!close) break;
        doc_add(doc, end ? XEV_END : XEV_START, name, nl);
        if (!end && close[-1] == '/') doc_add(doc, XEV_END, name, nl);
        s = close + 1;
    }
}

/* ---- lookup ------------------------------------------------------------------- */

static int load_doc(const char *file, xml_doc *doc)
{
    static const char *const fmts[] = { "res/xml/%s.xml", "xml/%s.xml", "common/res/xml/%s.xml" };
    char path[256];
    for (size_t i = 0; i < sizeof fmts / sizeof fmts[0]; i++) {
        size_t size = 0;
        snprintf(path, sizeof path, fmts[i], file);
        unsigned char *d = (unsigned char *)vfs_read_all(path, &size);
        if (!d) continue;
        int r;
        if (size >= 8 && rd16(d) == 0x0003) r = parse_axml(d, size, doc);
        else { parse_text_xml((const char *)d, doc); r = 0; }
        free(d);
        if (r == 0) return 0;
    }
    plat_log_warn(TAG, "res/xml/%s.xml not found (copy res/xml/ from the APK into the data dir)", file);
    return -1;
}

/* Cache of the last document: the game asks for many keys of "config". */
static char g_docName[64];
static xml_doc g_doc;
static int g_docOk;

static const xml_doc *get_doc(const char *file)
{
    if (strcmp(g_docName, file) != 0) {
        doc_free(&g_doc);
        snprintf(g_docName, sizeof g_docName, "%s", file);
        g_docOk = load_doc(file, &g_doc) == 0;
    }
    return g_docOk ? &g_doc : NULL;
}

/* XmlResourceParser.nextText(): the text of the element just started. */
static const char *next_text(const xml_doc *d, int i)
{
    if (i + 1 < d->n && d->ev[i + 1].type == XEV_TEXT) return d->ev[i + 1].s;
    return "";
}

static char g_result[0x808];

static void set_result(const char *s)
{
    memset(g_result, 0, sizeof g_result);
    if (s) snprintf(g_result, sizeof g_result, "%s", s);
}

/* index < 0: GetStringFromXml (last <string> after the key). */
static const char *find_string(const xml_doc *d, const char *key, int index)
{
    int in_key = 0, n = 0;
    const char *found = NULL;
    for (int i = 0; i < d->n; i++) {
        const xml_ev *e = &d->ev[i];
        if (e->type == XEV_END && index >= 0 && in_key && !strcmp(e->s, "array")) in_key = 0;
        if (e->type != XEV_START) continue;
        if (!strcmp(e->s, "key") && !strcmp(next_text(d, i), key)) in_key = 1;
        else if (in_key && !strcmp(e->s, "array")) n = 0;
        else if (in_key && !strcmp(e->s, "string")) {
            if (index < 0) found = next_text(d, i);
            else if (n == index) return next_text(d, i);
            else n++;
        }
    }
    return found;
}

/* 0x0012a6b4 size 328 */
const char *jGetStringFromXml(const char *file, const char *key)
{
    const xml_doc *d = get_doc(file);
    set_result(d ? find_string(d, key, -1) : NULL);
    return g_result;
}

/* 0x0012a7fc size 480 */
const char *jGetStringFromXmlEx(const char *file, const char *key, int index)
{
    const xml_doc *d = get_doc(file);
    const char *s = NULL;
    if (d) {
        s = find_string(d, key, index);
        if (!s && index > 0) s = find_string(d, key, 0);
    }
    if (!s) plat_log_debug(TAG, "jGetStringFromXmlEx: null for %s/%s[%d]", file, key, index);
    set_result(s);
    return g_result;
}
