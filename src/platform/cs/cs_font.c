/* cs_font.c - CFont/CSGLFont replacement: the text rasteriser behind
 * jGetStringWidth / jDrawText[Ex] / jGetStringWidthHeightInRect /
 * jDrawTextInRect, on stb_truetype.
 *
 * Android drew text with android.graphics (Typeface.SERIF, anti-aliased,
 * white) into a 2048x2048 ARGB bitmap (CSGLFont, the useSGL configuration)
 * and copied the used part into the int[] that native pinned
 * (nativeFontInitialize). The game reads the alpha channel. The copy is packed
 * with stride = string width (drawText) or rect width (drawTextInRect).
 * The same buffer contract is kept here; colour is white, alpha = coverage.
 *
 * Fonts (see docs/platform-cs.md "Fonts"): the primary font is
 *   1. cs_config.font_path (--font), else
 *   2. $INOTIA_FONT, else
 *   3. what the player chose (cs_font_choose): Silver, <data>/fonts/Silver.ttf or
 *      <data>/../fonts/Silver.ttf (third_party/silver), or the font of the original,
 *      which is the serif font of the phone, on a PC <data>/fonts/NotoSerif-Regular.ttf or
 *      <data>/../fonts/NotoSerif-Regular.ttf (third_party/noto-serif), else
 *   4. the first existing file of <data>/fonts/{font.ttf,font.otf,font.ttc},
 *      then a list of common CJK-capable system fonts (Noto CJK, Droid
 *      Fallback, Microsoft YaHei/Malgun/MS Gothic, ...).
 * Every other existing candidate is kept as a fallback for code points the
 * primary font lacks (Latin + Hangul + Kana + Han coverage). Style bits:
 * 1 bold (synthetic, one extra pixel to the right), 2 italic (synthetic
 * shear), 4 underline. Line breaking follows CSGLFont.findWordBreak/isLatin. */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stb_truetype.h"

#define TAG "cs_font"
/* PORT: CSGLFont(2048, 2048) in the original; texts are drawn in twice the size here,
 * and a line of a wide phone is then more than 2048 pixels long */
#define FONT_W 4096
#define FONT_H 4096
#define MAX_FONTS 8

typedef struct {
    unsigned char *data;
    stbtt_fontinfo info;
    char path[256];
    float pixel;  /* a pixel font: its pixel in font units, else 0 */
    int kind;     /* CS_FONT_* */
} cs_face;

static cs_face g_faces[MAX_FONTS];
static int g_nfaces;
static int g_forced;              /* faces that --font and $INOTIA_FONT gave: they stay first */
static int g_choice = CS_FONT_SILVER;
static uint32_t *g_pixels;        /* the pinned int[] (ARGB) */
static unsigned char *g_canvas;   /* the Bitmap, alpha only */
static int g_textW = FONT_W, g_textH = FONT_H, g_scale = 1;

/* ---- font loading ----------------------------------------------------------- */

static unsigned char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *d = n > 0 ? (unsigned char *)malloc((size_t)n) : NULL;
    if (d && fread(d, 1, (size_t)n, f) != (size_t)n) { free(d); d = NULL; }
    fclose(f);
    return d;
}

/* Font units of one pixel of a pixel font, else 0: 'H' and 'x' then consist of whole
 * squares. Only Silver is known, by its measures (19 pixels to the em, 9 of them the
 * height of 'H'). */
static float find_pixel(const stbtt_fontinfo *info)
{
    int x0, y0, x1, y1, xx1, xy1;
    float em = 1.0f / stbtt_ScaleForMappingEmToPixels(info, 1.0f);

    if (!stbtt_GetCodepointBox(info, 'H', &x0, &y0, &x1, &y1) ||
        !stbtt_GetCodepointBox(info, 'x', &x0, &y0, &xx1, &xy1)) return 0;
    float px = em / 19;
    return fabsf(y1 - 9 * px) < 0.5f && fabsf(xy1 - 6 * px) < 0.5f && fabsf(x1 - 5 * px) < 0.5f ? px : 0;
}

static int add_face(const char *path, int kind)
{
    if (g_nfaces >= MAX_FONTS) return -1;
    for (int i = 0; i < g_nfaces; i++)
        if (!strcmp(g_faces[i].path, path)) return 0;
    unsigned char *d = read_file(path);
    if (!d) return -1;
    cs_face *f = &g_faces[g_nfaces];
    int off = stbtt_GetFontOffsetForIndex(d, 0);
    if (off < 0 || !stbtt_InitFont(&f->info, d, off)) {
        free(d);
        plat_log_warn(TAG, "not a usable font: %s", path);
        return -1;
    }
    f->data = d;
    f->pixel = find_pixel(&f->info);
    f->kind = kind;
    snprintf(f->path, sizeof f->path, "%s", path);
    g_nfaces++;
    plat_log_info(TAG, "%s font: %s", g_nfaces == 1 ? "primary" : "fallback", path);
    return 0;
}

static const char *const kSystemFonts[] = {
#ifdef _WIN32
    "C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\malgun.ttf", "C:\\Windows\\Fonts\\msgothic.ttc",
    "C:\\Windows\\Fonts\\simsun.ttc", "C:\\Windows\\Fonts\\times.ttf", "C:\\Windows\\Fonts\\arial.ttf",
#elif defined(__APPLE__)
    "/System/Library/Fonts/PingFang.ttc", "/System/Library/Fonts/AppleSDGothicNeo.ttc",
    "/System/Library/Fonts/Hiragino Sans GB.ttc", "/Library/Fonts/Arial Unicode.ttf",
    "/System/Library/Fonts/Times.ttc",
#elif defined(__ANDROID__)
    "/system/fonts/Roboto-Regular.ttf", "/system/fonts/NotoSansCJK-Regular.ttc",
    "/system/fonts/DroidSansFallback.ttf", "/system/fonts/DroidSans.ttf",
#else
    "/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/noto-cjk/NotoSerifCJK-Regular.ttc",
    "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
    "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
    "/usr/share/fonts/truetype/nanum/NanumGothic.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf",
#endif
};

/* What Typeface.SERIF is, for the font of the original */
static const char *const kSerifFonts[] = {
#ifdef __ANDROID__
    "/system/fonts/NotoSerif-Regular.ttf", "/system/fonts/DroidSerif-Regular.ttf",
#else
    "/usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf",
#endif
};

static int has_kind(int kind)
{
    for (int i = g_forced; i < g_nfaces; i++)
        if (g_faces[i].kind == kind) return 1;
    return 0;
}

/* The chosen kind first, then the system's, which have the most characters */
static int face_rank(const cs_face *f)
{
    return f->kind == g_choice ? 0 : f->kind == CS_FONT_SYSTEM ? 1 : 2 + f->kind;
}

static void order_faces(void)
{
    for (int i = g_forced + 1; i < g_nfaces; i++) {
        const cs_face f = g_faces[i];
        int to = i;
        for (; to > g_forced && face_rank(&g_faces[to - 1]) > face_rank(&f); to--) g_faces[to] = g_faces[to - 1];
        g_faces[to] = f;
    }
}

void cs_font_choose(int kind)
{
    g_choice = kind;
    /* the faces of one kind keep the order in which they were found */
    order_faces();
}

int cs_font_init(const char *font_path)
{
    char path[CS_PATH_MAX];
    static const struct { const char *name; int kind; } kDataFonts[] = {
        { "fonts/Silver.ttf", CS_FONT_SILVER }, { "../fonts/Silver.ttf", CS_FONT_SILVER },
        { "fonts/NotoSerif-Regular.ttf", CS_FONT_ORIGINAL }, { "../fonts/NotoSerif-Regular.ttf", CS_FONT_ORIGINAL },
        { "fonts/font.ttf", CS_FONT_SYSTEM }, { "fonts/font.otf", CS_FONT_SYSTEM }, { "fonts/font.ttc", CS_FONT_SYSTEM },
    };

    if (!g_pixels) {
        g_pixels = (uint32_t *)calloc((size_t)g_textW * g_textH, sizeof *g_pixels);
        g_canvas = (unsigned char *)calloc((size_t)g_textW * g_textH, 1);
        if (!g_pixels || !g_canvas) return -1;
    }
    if (g_nfaces) return 0;
    if (font_path && *font_path) add_face(font_path, CS_FONT_SYSTEM);
    const char *env = getenv("INOTIA_FONT");
    if (env && *env) add_face(env, CS_FONT_SYSTEM);
    g_forced = g_nfaces;
    for (size_t i = 0; i < sizeof kDataFonts / sizeof kDataFonts[0]; i++) {
        snprintf(path, sizeof path, "%s/%s", vfs_data_dir() ? vfs_data_dir() : ".", kDataFonts[i].name);
        if (!has_kind(kDataFonts[i].kind) || kDataFonts[i].kind == CS_FONT_SYSTEM) add_face(path, kDataFonts[i].kind);
    }
    for (size_t i = 0; i < sizeof kSerifFonts / sizeof kSerifFonts[0] && !has_kind(CS_FONT_ORIGINAL); i++)
        add_face(kSerifFonts[i], CS_FONT_ORIGINAL);
    for (size_t i = 0; i < sizeof kSystemFonts / sizeof kSystemFonts[0]; i++)
        add_face(kSystemFonts[i], CS_FONT_SYSTEM);
    if (!g_nfaces) {
        plat_log_error(TAG, "no font found: pass --font FILE or set INOTIA_FONT (a CJK-capable TTF/OTF/TTC)");
        return -1;
    }
    order_faces();
    return 0;
}

void cs_font_shutdown(void)
{
    for (int i = 0; i < g_nfaces; i++) free(g_faces[i].data);
    memset(g_faces, 0, sizeof g_faces);
    g_nfaces = 0;
    free(g_pixels);
    free(g_canvas);
    g_pixels = NULL;
    g_canvas = NULL;
}

static int ensure_init(void)
{
    if (!g_pixels || !g_nfaces) return cs_font_init(cs_get_config() ? cs_get_config()->font_path : NULL);
    return 0;
}

int cs_font_has(int kind)
{
    return ensure_init() == 0 && has_kind(kind);
}

/* ---- text model -------------------------------------------------------------- */

/* Decodes UTF-8 (the CWrapperData text encoding) into code points; invalid
 * bytes become U+FFFD as Java's String(byte[], "UTF-8") does. */
static int utf8_decode(const char *s, int len, uint32_t *out, int cap)
{
    int n = 0;
    const unsigned char *p = (const unsigned char *)s, *e = p + len;
    while (p < e && n < cap) {
        uint32_t c = *p++;
        int extra = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
        if (c >= 0x80 && c < 0xc0) { out[n++] = 0xfffd; continue; }
        if (extra) c &= (0x3f >> extra);
        for (int k = 0; k < extra; k++) {
            if (p >= e || (*p & 0xc0) != 0x80) { c = 0xfffd; break; }
            c = (c << 6) | (*p++ & 0x3f);
        }
        out[n++] = c;
    }
    return n;
}

typedef struct {
    uint32_t cp[4096];
    int      n;
    int      size;     /* text size in px (Paint.setTextSize) */
    int      style;
    float    scale[MAX_FONTS];
    int      top, ascent, descent; /* FontMetricsInt of the primary face */
} cs_text;

static int face_for(uint32_t c)
{
    for (int i = 0; i < g_nfaces; i++)
        if (stbtt_FindGlyphIndex(&g_faces[i].info, (int)c)) return i;
    return 0;
}

int cs_font_has_glyph(uint32_t c)
{
    return ensure_init() == 0 && stbtt_FindGlyphIndex(&g_faces[face_for(c)].info, (int)c) != 0;
}

static void text_init(cs_text *t, const char *s, int len, int size, int style)
{
    t->n = utf8_decode(s, len, t->cp, (int)(sizeof t->cp / sizeof t->cp[0]));
    t->size = size;
    t->style = style;
    for (int i = 0; i < g_nfaces; i++) {
        t->scale[i] = stbtt_ScaleForMappingEmToPixels(&g_faces[i].info, (float)size);
        if (g_faces[i].pixel > 0) { /* whole pixels, letters about as high as Roboto's */
            int n = (int)floorf(size * 0.715f / 9 + 0.5f);
            t->scale[i] = (n < 1 ? 1 : n) / g_faces[i].pixel;
        }
    }
    int asc, desc, gap, x0, y0, x1, y1;
    stbtt_GetFontVMetrics(&g_faces[0].info, &asc, &desc, &gap);
    stbtt_GetFontBoundingBox(&g_faces[0].info, &x0, &y0, &x1, &y1);
    t->ascent = -(int)ceilf(asc * t->scale[0]);
    t->descent = (int)ceilf(-desc * t->scale[0]);
    t->top = -(int)ceilf(y1 * t->scale[0]);
    if (t->top > t->ascent) t->top = t->ascent;
    if (g_faces[0].pixel > 0) { /* its lines are made for higher scripts: 3 pixels below, not 9 */
        t->descent = (int)(3 * g_faces[0].pixel * t->scale[0] + 0.5f);
        t->top = -(int)(size * 1.03f); /* the letters' middle where Roboto has it */
    }
}

static float advance(const cs_text *t, int i)
{
    if (t->cp[i] < ' ' && t->cp[i] != '\t') return 0.0f;
    int f = face_for(t->cp[i]), adv, lsb;
    stbtt_GetCodepointHMetrics(&g_faces[f].info, (int)t->cp[i], &adv, &lsb);
    return adv * t->scale[f]; /* fake bold keeps the advance, as on Android */
}

/* Paint.measureText(text, from, to) */
static float measure(const cs_text *t, int from, int to)
{
    float w = 0;
    if (to > t->n) to = t->n;
    for (int i = from; i < to; i++) w += advance(t, i);
    return w;
}

/* Java Math.round(measureText(...) + 1.0f) */
static int measure_round(const cs_text *t, int from, int to)
{
    return (int)floorf(measure(t, from, to) + 1.0f + 0.5f);
}

/* Draws code points [from, to) with Paint.Align `align` (0 left, 1 center,
 * 2 right) at x, baseline y, into the alpha canvas. */
static void draw_run(const cs_text *t, int from, int to, float x, int y, int align)
{
    if (to > t->n) to = t->n;
    float w = measure(t, from, to);
    if (align == 1) x -= w / 2;
    else if (align == 2) x -= w;
    if (g_faces[0].pixel > 0) x = floorf(x); /* stays sharp */
    float x0 = x;
    for (int i = from; i < to; i++) {
        uint32_t c = t->cp[i];
        int f = face_for(c);
        float sc = t->scale[f];
        int ix0, iy0, ix1, iy1;
        float shift = x - floorf(x);
        stbtt_GetCodepointBitmapBoxSubpixel(&g_faces[f].info, (int)c, sc, sc, shift, 0, &ix0, &iy0, &ix1, &iy1);
        int gw = ix1 - ix0, gh = iy1 - iy0;
        if (gw > 0 && gh > 0 && gw <= 512 && gh <= 512 && c >= ' ') /* Silver has signs for control codes */ {
            static unsigned char glyph[512 * 512];
            stbtt_MakeCodepointBitmapSubpixel(&g_faces[f].info, glyph, gw, gh, gw, sc, sc, shift, 0, (int)c);
            int bx = (int)floorf(x) + ix0, by = y + iy0;
            for (int gy = 0; gy < gh; gy++) {
                int cy = by + gy;
                if (cy < 0 || cy >= g_textH) continue;
                /* italic: shear rows above the baseline to the right */
                int sk = (t->style & 2) ? (int)((y - cy) * 0.25f) : 0;
                for (int gx = 0; gx < gw; gx++) {
                    unsigned char a = glyph[gy * gw + gx];
                    if (!a) continue;
                    for (int b = 0; b <= ((t->style & 1) ? 1 : 0); b++) {
                        int cx = bx + gx + sk + b;
                        if (cx < 0 || cx >= g_textW) continue;
                        unsigned char *d = &g_canvas[cy * g_textW + cx];
                        if (*d < a) *d = a;
                    }
                }
            }
        }
        x += advance(t, i);
    }
    if (t->style & 4) { /* underline: Paint.setUnderlineText */
        int uy = y + (t->descent > 2 ? t->descent / 2 : 1);
        int ux1 = (int)ceilf(x);
        int th = t->size >= 24 ? 2 : 1;
        for (int yy = uy; yy < uy + th && yy < g_textH; yy++)
            for (int xx = (int)x0; xx < ux1 && xx < g_textW; xx++)
                if (xx >= 0 && yy >= 0) g_canvas[yy * g_textW + xx] = 255;
    }
}

/* Bitmap.getPixels(buf, 0, stride, 0, 0, w, h) + drawColor(CLEAR). */
static void copy_out(int stride, int w, int h)
{
    if (w > g_textW) w = g_textW;
    if (h > g_textH) h = g_textH;
    /* PORT: what is right of the bitmap is empty, not what an earlier text left there */
    if (stride > w && h > 0 && (int64_t)stride * h <= (int64_t)g_textW * g_textH)
        memset(g_pixels, 0, (size_t)stride * (size_t)h * sizeof *g_pixels);
    if (stride > 0 && w > 0 && h > 0 && (int64_t)stride * h <= (int64_t)g_textW * g_textH) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                g_pixels[y * stride + x] = ((uint32_t)g_canvas[y * g_textW + x] << 24) | 0x00ffffffu;
    }
    /* only what was drawn: the letters of the last line may reach a little below h */
    h = h < 0 ? 0 : h;
    memset(g_canvas, 0, (size_t)g_textW * (size_t)(h + 256 < g_textH ? h + 256 : g_textH));
}

/* CSGLFont.isLatin */
static int is_latin(uint32_t c)
{
    if (c == '-') return 0;
    return c <= 591 || (c >= 7680 && c <= 7935) || (c >= 11360 && c <= 11391) || (c >= 42784 && c <= 43007);
}

static int is_space(uint32_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0x3000; }

/* CSGLFont.findWordBreak: don't split a Latin word; swallow one space. */
static int find_word_break(const cs_text *t, int start, int count, int len)
{
    int k = count;
    while (k > 1 && start + k < len && is_latin(t->cp[start + k]) && !is_space(t->cp[start + k])) k--;
    int i = start + k;
    if (i >= len || !is_latin(t->cp[i]) || is_space(t->cp[i])) count = k;
    i = start + count;
    return (i < len && is_space(t->cp[i])) ? count + 1 : count;
}

/* Binary search of CSGLFont: the most characters from `start` whose
 * round(measure + 1) fits in rect_w. */
static int fit_chars(const cs_text *t, int start, int rect_w)
{
    int lo = start, hi = t->n, best = 0, width = 0;
    while (!(lo > hi && width <= rect_w)) {
        if (lo > hi) lo = hi;
        int mid = (lo + hi) >> 1;
        int end = start + mid > t->n ? t->n : start + mid;
        width = measure_round(t, start, end);
        if (width <= rect_w) { lo = mid + 1; best = mid; }
        else hi = mid - 1;
        if (hi < 0) break; /* rect narrower than nothing: draw nothing */
    }
    return best;
}

/* Breaks the next line starting at `start`. Returns the code points drawn on
 * the line (*draw) and the code points consumed (return value). */
static int next_line(const cs_text *t, int start, int rect_w, int wrap, int *draw)
{
    int n = fit_chars(t, start, rect_w);
    if (wrap == 1) n = find_word_break(t, start, n, t->n);
    int lim = start + n > t->n ? t->n - start : n;
    int k = 0;
    while (k < lim && t->cp[start + k] != '\n') k++;
    if (k < n) { *draw = k; return k + 1; }
    *draw = n;
    return n;
}

/* Line height of CSGLFont: (top - ascent + descent) + 2, rounded so that
 * (-top + h) is even. */
static int line_height(const cs_text *t)
{
    int h = (t->top - t->ascent) + t->descent + 2;
    if ((-t->top + h) % 2 != 0) h++;
    return h;
}

/* ---- the native helpers ----------------------------------------------------- */

/* 0x0026f3bc size 12 */
uint32_t *jGetPixelBufferPointer(void) { ensure_init(); return g_pixels; }
/* 0x0026f3c8 size 12 */
intptr_t jGetTextWidth(void) { return g_textW; }
/* 0x0026f3d4 size 12 */
intptr_t jGetTextHeight(void) { return g_textH; }
/* 0x0026f3e0 size 12 */
intptr_t jGetScaleFactor(void) { return g_scale; }

/* 0x0026f3ec size 216: (int)(measureText + 1) */
intptr_t jGetStringWidth(const char *text, int len, int size, int style)
{
    static cs_text t;
    if (len == 0) return 0;
    if (ensure_init() != 0) return -1;
    text_init(&t, text, len, size, style);
    return (intptr_t)(measure(&t, 0, t.n) + 1.0f);
}

/* 0x0026f560 size 204
 * One line at baseline y = size; copies width x (size * 1.3) pixels with
 * stride = width. Returns the width. */
intptr_t jDrawText(const char *text, int len, int size, int style)
{
    static cs_text t;
    if (ensure_init() != 0) return -1;
    text_init(&t, text, len, size, style);
    int w = (int)(measure(&t, 0, t.n) + 1.0f);
    if (w > g_textW) w = g_textW;
    draw_run(&t, 0, t.n, 0.0f, size, 0);
    copy_out(w, w, (int)(size * 1.3));
    return w;
}

/* 0x0026f62c size 344
 * Chunked variant for strings wider than the bitmap: *start_index is the
 * first code point to draw on entry and the next one on exit (-1 = done). */
intptr_t jDrawTextEx(const char *text, int len, int size, int style, int *start_index)
{
    static cs_text t;
    if (ensure_init() != 0) { *start_index = -1; return 0; }
    text_init(&t, text, len, size, style);
    int from = *start_index;
    if (from >= t.n) { *start_index = -1; return 0; }
    if (from < 0) return 0;
    int lo = from, hi = t.n, end = 0;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        if ((int)(measure(&t, from, mid) + 1.0f) < g_textW) { lo = mid + 1; end = mid; }
        else hi = mid - 1;
    }
    int w = (int)(measure(&t, from, end) + 1.0f);
    draw_run(&t, from, end, 0.0f, size, 0);
    copy_out(w, w, (int)(size * 1.3));
    *start_index = end != t.n ? end : -1;
    return w;
}

/* 0x0026f784 size 344
 * Word-wrapped measure (wrap 0: break anywhere, 1: keep Latin words): widest
 * line (clamped to rect_w in mode 1) and total height. */
intptr_t jGetStringWidthHeightInRect(const char *text, int len, int size, int style, int rect_w,
                                     int *out_w, int *out_h, int wrap_mode)
{
    static cs_text t;
    int maxw = 0, y = 0;
    /* The original leaves these unset for an empty text or without a font, and
     * its callers size a texture with them. */
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (len == 0) return 0;
    if (ensure_init() != 0) return -1;
    text_init(&t, text, len, size, style);
    int lh = line_height(&t);
    if (wrap_mode == 0 || wrap_mode == 1) {
        for (int pos = 0; pos < t.n;) {
            int draw, used = next_line(&t, pos, rect_w, wrap_mode, &draw);
            int w = measure_round(&t, pos, pos + fit_chars(&t, pos, rect_w));
            if (maxw < w) maxw = w;
            if (wrap_mode == 1 && maxw > rect_w) maxw = rect_w;
            y += -t.top + lh;
            if (used <= 0) break;
            pos += used;
        }
    }
    if (out_w) *out_w = maxw;
    if (out_h) *out_h = y;
    return maxw;
}

/* 0x0026f8dc size 244
 * Word-wrapped draw into the buffer with stride rect_w; align 0 left,
 * 1 center, 2 right. */
intptr_t jDrawTextInRect(const char *text, int len, int size, int style, int align, int rect_w,
                         int wrap_mode)
{
    static cs_text t;
    int y = 0, x = align == 1 ? rect_w / 2 : align == 2 ? rect_w : 0;
    if (ensure_init() != 0) return -1;
    text_init(&t, text, len, size, style);
    int lh = line_height(&t);
    if (wrap_mode == 0 || wrap_mode == 1) {
        for (int pos = 0; pos < t.n;) {
            int line_top = y - t.top;
            int draw, used = next_line(&t, pos, rect_w, wrap_mode, &draw);
            if (used == 0) {
                draw_run(&t, 0, 1, (float)x, line_top - t.descent + 1, align);
                y = line_top;
                break;
            }
            draw_run(&t, pos, pos + draw, (float)x, line_top - t.descent + 1, align);
            pos += used;
            y = line_top + lh;
        }
    }
    copy_out(rect_w, rect_w, y);
    return 0;
}
