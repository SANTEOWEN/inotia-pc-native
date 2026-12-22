/* cs_internal.h - state shared between the files of the CS platform layer.
 * Not for game code. */
#ifndef INOTIA_CS_INTERNAL_H
#define INOTIA_CS_INTERNAL_H

#include "cs.h"
#include "jni.h"
#include "platform/log.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Android package name: part of every save path and of several hashes, so it
 * stays the original even on PC. */
#define CS_PACKAGE_NAME "com.com2us.inotia4.normal.freefull.google.global.android.common"
#define CS_PATH_MAX 1024

/* The CWrapperData block (0x338e98 in the original, filled by
 * getWrapperData + CWrapperData.nativeInitialize + nativeSetScreenSize). */
typedef struct {
    char     asset_folder[16];   /* +0x00 "game_res" */
    char     asset_suffix[8];    /* +0x10 ".jpg" */
    int32_t  renderer_type;      /* +0x18 0 */
    int32_t  color_format;       /* +0x1c 0 */
    uint8_t  full_stretch;       /* +0x20 1 */
    int32_t  viewport_align;     /* +0x24 0 */
    int16_t  defined_w;          /* +0x28 480 */
    int16_t  defined_h;          /* +0x2a 320 */
    int32_t  event_type;         /* +0x2c 0 = handleCletEvent_Wrapper */
    int32_t  interpolate_type;   /* +0x30 1 */
    char     text_encoding[16];  /* +0x34 "UTF-8" */
    char    *market_arm_id;      /* +0x58 "" */
    uint8_t  terminate_if_cracked; /* +0x60 0 */
    uint8_t  keep_screen_on;     /* +0x61 1 */
    int8_t   brightness;         /* +0x62 -1 */
    int32_t  volume_style;       /* +0x64 0 */
    int32_t  memory_hack_check;  /* +0x68 7 */
    uint8_t  self_texture_cache; /* +0x6c 0 */
    uint8_t  use_sgl;            /* +0x6d 1 */
    int16_t  original_w, original_h; /* +0x6e nativeSetScreenSize */
    int16_t  display_w, display_h;
    int16_t  device_w, device_h;
    int16_t  revision;           /* +0x7a 3401 */
    uint32_t app_version;        /* +0x80 0x01040002 = 1.4.2 */
} CWrapperData;

extern CWrapperData g_wrapperData;

/* PC configuration handed over by main.c before the lifecycle starts. */
typedef struct {
    int  display_w, display_h;   /* GL drawing size the game sees */
    int  device_w, device_h;     /* window size */
    const char *font_path;       /* NULL = search (see cs_font.c) */
    const char *language;        /* NULL = from SDL locale, "en" fallback */
    const char *country;
    int  enable_gem_ledger;      /* 1 = keep the local gem ledger (cs_gem.c) */
    int  no_dialogs;             /* 1 = never block on a message box (headless runs) */
} cs_config;

void cs_config_defaults(cs_config *c);
/* CWrapperData.nativeSetScreenSize */
void cs_set_screen_size(int orig_w, int orig_h, int disp_w, int disp_h, int dev_w, int dev_h);
/* Must run after vfs_init(); creates the user dir, loads app properties. */
/* cs_asset.c: packaged data only (CS_knlGetResource) */
void *cs_asset_read_packaged(const char *name, size_t *size);
int  cs_platform_init(const cs_config *c);
void cs_platform_shutdown(void);
const cs_config *cs_get_config(void);

/* "<save dir>/" - what jGetUserDir() returns (original: /data/user/0/). */
const char *cs_user_dir(void);
/* Asset lookup for sound/xml: resolves a game_res relative name. */
void *cs_asset_read_all(const char *name, size_t *size);

/* Deferred callbacks (fake Hive answers are delivered on the next tick so the
 * caller finishes its own bookkeeping first, as with the async Java SDK). */
typedef void (*cs_deferred_fn)(void *arg);
void cs_defer(cs_deferred_fn fn, void *arg);
void cs_run_deferred(void);

/* App property store (KV file in the save dir). */
const char *cs_prop_get(const char *key);
void cs_prop_set(const char *key, const char *value);
void cs_prop_remove(const char *key);
void cs_prop_load(void);

/* Stable per-install fake device id (hex string, kept in app properties). */
const char *cs_device_id(void);

/* Hashes (lower-case hex output). */
void cs_md5(const void *data, size_t len, unsigned char out[16]);
void cs_sha256(const void *data, size_t len, unsigned char out[32]);
void cs_hex(const unsigned char *in, size_t n, char *out);

/* CUtility.nativeWebviewCB: the web view opened by CS_hlpWebView closed. */
void cs_webview_closed(intptr_t result);

/* Local gem ledger (docs/platform-layer.md B4), one file in the user dir. */
int64_t cs_gem_balance(void);
int     cs_gem_add(int64_t amount, const char *reason);
int     cs_gem_spend(int64_t amount, const char *reason);   /* -1 if short */

/* main-loop hooks */
int  cs_exit_requested(void);
int  cs_render_requested(int clear);

#ifdef __cplusplus
}
#endif
#endif
