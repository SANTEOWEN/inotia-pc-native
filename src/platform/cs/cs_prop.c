/* cs_prop.c - the "AppProperty" key/value store (CUtility get/set/remove
 * AppProperty, SharedPreferences on Android) as a plain text file in the save
 * dir, plus the deferred-callback queue and the per-install device id.
 *
 * File format (<save dir>/AppProperty.txt): one "key<TAB>value" per line,
 * with '\\', '\t' and '\n' escaped as "\\\\", "\\t" and "\\n". */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <SDL.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cs_prop"
#define PROP_FILE "AppProperty.txt"

typedef struct { char *key, *value; } prop;
static prop *g_props;
static int g_nprops, g_capprops;

static char *dupstr(const char *s)
{
    size_t n = strlen(s);
    char *d = (char *)malloc(n + 1);
    if (d) memcpy(d, s, n + 1);
    return d;
}

static int find(const char *key)
{
    for (int i = 0; i < g_nprops; i++)
        if (strcmp(g_props[i].key, key) == 0) return i;
    return -1;
}

static void put_escaped(SDL_RWops *rw, const char *s)
{
    for (; *s; s++) {
        const char *e = NULL;
        if (*s == '\\') e = "\\\\";
        else if (*s == '\t') e = "\\t";
        else if (*s == '\n') e = "\\n";
        if (e) SDL_RWwrite(rw, e, 1, 2);
        else SDL_RWwrite(rw, s, 1, 1);
    }
}

static void save(void)
{
    char path[CS_PATH_MAX], tmp[CS_PATH_MAX + 4];
    if (vfs_save_path(PROP_FILE, path, sizeof path) != 0) return;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    SDL_RWops *rw = SDL_RWFromFile(tmp, "wb");
    if (!rw) { plat_log_warn(TAG, "cannot write %s", tmp); return; }
    for (int i = 0; i < g_nprops; i++) {
        put_escaped(rw, g_props[i].key);
        SDL_RWwrite(rw, "\t", 1, 1);
        put_escaped(rw, g_props[i].value);
        SDL_RWwrite(rw, "\n", 1, 1);
    }
    SDL_RWclose(rw);
    remove(path);
    if (rename(tmp, path) != 0) plat_log_warn(TAG, "cannot replace %s", path);
}

static void unescape(char *s)
{
    char *o = s;
    for (; *s; s++) {
        if (*s == '\\' && s[1]) {
            s++;
            *o++ = *s == 't' ? '\t' : *s == 'n' ? '\n' : *s;
        } else {
            *o++ = *s;
        }
    }
    *o = 0;
}

static void set_nosave(const char *key, const char *value)
{
    int i = find(key);
    if (i >= 0) {
        free(g_props[i].value);
        g_props[i].value = dupstr(value);
        return;
    }
    if (g_nprops == g_capprops) {
        int cap = g_capprops ? g_capprops * 2 : 16;
        prop *np = (prop *)realloc(g_props, (size_t)cap * sizeof *np);
        if (!np) return;
        g_props = np;
        g_capprops = cap;
    }
    g_props[g_nprops].key = dupstr(key);
    g_props[g_nprops].value = dupstr(value);
    g_nprops++;
}

void cs_prop_load(void)
{
    size_t size;
    char *data = (char *)vfs_save_read_all(PROP_FILE, &size);
    if (!data) return;
    char *line = data;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        char *tab = strchr(line, '\t');
        if (tab) {
            *tab = 0;
            unescape(line);
            unescape(tab + 1);
            set_nosave(line, tab + 1);
        }
        line = nl ? nl + 1 : NULL;
    }
    free(data);
}

const char *cs_prop_get(const char *key)
{
    int i = find(key);
    return i >= 0 ? g_props[i].value : NULL;
}

void cs_prop_set(const char *key, const char *value)
{
    set_nosave(key, value ? value : "");
    save();
}

void cs_prop_remove(const char *key)
{
    int i = find(key);
    if (i < 0) return;
    free(g_props[i].key);
    free(g_props[i].value);
    g_props[i] = g_props[--g_nprops];
    save();
}

/* CUtility.getAppProperty: a fresh CS_knlCalloc'd copy, or NULL if unset. */
char *jGetAppProperty(const char *key)
{
    const char *v = cs_prop_get(key);
    if (!v) return NULL;
    size_t n = strlen(v);
    char *out = (char *)CS_knlCalloc(n + 1);
    if (out) memcpy(out, v, n);
    return out;
}

void jSetAppProperty(const char *key, const char *value) { cs_prop_set(key, value); }
void jRemoveAppProperty(const char *key) { cs_prop_remove(key); }

/* ---- device id -------------------------------------------------------------- */
const char *cs_device_id(void)
{
    static const char key[] = "PC_DeviceId";
    const char *v = cs_prop_get(key);
    if (!v || !*v) {
        unsigned char seed[32], d[16];
        char hex[33];
        uint64_t t = SDL_GetPerformanceCounter();
        uint64_t r = (uint64_t)(uintptr_t)&seed ^ ((uint64_t)SDL_GetTicks() << 32);
        memcpy(seed, &t, 8);
        memcpy(seed + 8, &r, 8);
        snprintf((char *)seed + 16, 16, "%s", SDL_GetPlatform());
        cs_md5(seed, sizeof seed, d);
        cs_hex(d, 16, hex);
        cs_prop_set(key, hex);
        v = cs_prop_get(key);
    }
    return v;
}

/* ---- deferred callbacks -------------------------------------------------- */
typedef struct deferred { cs_deferred_fn fn; void *arg; struct deferred *next; } deferred;
static deferred *g_dq_head, *g_dq_tail;

void cs_defer(cs_deferred_fn fn, void *arg)
{
    deferred *d = (deferred *)malloc(sizeof *d);
    if (!d) { fn(arg); return; }
    d->fn = fn; d->arg = arg; d->next = NULL;
    if (g_dq_tail) g_dq_tail->next = d; else g_dq_head = d;
    g_dq_tail = d;
}

/* Runs what was queued before this call; callbacks queued by callbacks run
 * on the next tick (one hop per frame, like the Java SDK's async replies). */
void cs_run_deferred(void)
{
    deferred *list = g_dq_head;
    g_dq_head = g_dq_tail = NULL;
    while (list) {
        deferred *n = list->next;
        list->fn(list->arg);
        free(list);
        list = n;
    }
}
