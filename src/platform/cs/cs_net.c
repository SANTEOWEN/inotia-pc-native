/* cs_net.c - CS_net* (sockets, HTTP) and the jnetHttp* helpers, offline.
 *
 * The PC port has no Com2uS servers (docs/platform-layer.md §10):
 *   - raw TCP to the game server (gem ledger, purchases, account transfer)
 *     always fails: CS_netSocket returns an error and CS_netConnect /
 *     CS_netGetHostAddr report failure through their callbacks, so the game
 *     shows its own "network error" popup;
 *   - HTTP to cli_gateway.php is answered locally: "version_check" and
 *     "health_check" get {"result":101,"version":"<app version>"} (B3, the
 *     current version, so no force-update/maintenance popup), every other
 *     api_name (cloud save savedata_*) fails like an unreachable host (B6).
 * In the original every completion went through the NM_* event list
 * (NM_Add/NM_http_push) and was delivered from ThreadProc in nativeProcess.
 * Here completions are queued with cs_defer and delivered by
 * CS_hubPumpCallbacks at the same point of the tick, with the same
 * (handle, result, param) arguments. */
#include "cs_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cs_net"
#define MAX_HTTP 16

/* ---- network state ------------------------------------------------------- */

/* 0x0026ac80 size 28 */
intptr_t CS_netGetActiveWiFi(void) { return jGetActiveNetwork() == 3; }
/* 0x0026ac9c size 24 */
intptr_t CS_netGetActiveNetwork(void) { return jGetActiveNetwork(); }
/* 0x0026acb4 size 8 */
intptr_t CS_netGetIPAddress(void) { return 0; }

/* 0x0026acbc size 156: the MAC address without ':' separators. */
intptr_t CS_netGetMACAddress(char *out, intptr_t out_size)
{
    char mac[24];
    memset(out, 0, (size_t)out_size);
    int r = jGetNonModifiedMacAddress(mac, (int)sizeof mac);
    if (r < 0) return r;
    for (const char *p = mac; *p && out_size > 1; p++)
        if (*p != ':') { *out++ = *p; out_size--; }
    return 0;
}

/* 0x0026ad58 size 24 */
intptr_t CS_netGetMACAddressEx(char *out, intptr_t out_size) { return jGetMacAddress(out, (int)out_size); }

/* ---- deferred socket results ------------------------------------------------- */

typedef struct { CS_NetCB cb; intptr_t fd; intptr_t result; void *param; } net_reply;

static void deliver(void *arg)
{
    net_reply *r = (net_reply *)arg;
    if (r->cb) r->cb(r->fd, r->result, r->param);
    free(r);
}

static void reply_later(CS_NetCB cb, intptr_t fd, intptr_t result, void *param)
{
    net_reply *r = (net_reply *)malloc(sizeof *r);
    if (!r) return;
    r->cb = cb;
    r->fd = fd;
    r->result = result;
    r->param = param;
    cs_defer(deliver, r);
}

/* 0x0026a1e4 size 64: bearer "attach". Offline: fails. */
intptr_t CS_netConnect(CS_NetCB cb, void *param)
{
    reply_later(cb, -1, CS_E_ERROR, param);
    return 0;
}

/* 0x0026a224 size 4 */
void CS_netClose(void) {}

/* 0x0026a228 size 232: no sockets offline. */
intptr_t CS_netSocket(intptr_t domain, intptr_t type)
{
    (void)domain; (void)type;
    plat_log_debug(TAG, "CS_netSocket: offline");
    return CS_E_ERROR;
}

/* 0x0026a310 size 176 */
intptr_t CS_netSocketConnect(int fd, uint32_t addr, uint32_t port, CS_NetCB cb, void *param)
{
    (void)addr; (void)port; (void)cb; (void)param;
    (void)fd;
    return CS_E_BADFD;
}

/* 0x0026a3c0 size 520 */
intptr_t CS_netSocketConnectByAddr(int fd, const char *host, uint32_t port, CS_NetCB cb, void *param)
{
    (void)host;
    return CS_netSocketConnect(fd, 0, port, cb, param);
}

/* 0x0026a5f4 size 4 */
intptr_t CS_netSocketConnectEx(int fd, const char *host, uint32_t port, CS_NetCB cb, void *param)
{
    return CS_netSocketConnectByAddr(fd, host, port, cb, param);
}

/* 0x0026a5f8 size 296 */
intptr_t CS_netSocketWrite(int fd, const void *buf, intptr_t n) { (void)fd; (void)buf; (void)n; return CS_E_BADFD; }
/* 0x0026a720 size 356 */
intptr_t CS_netSocketRead(int fd, void *buf, intptr_t n) { (void)fd; (void)buf; (void)n; return CS_E_BADFD; }
/* 0x0026a884 size 336 */
intptr_t CS_netSocketClose(int fd) { (void)fd; return CS_E_BADFD; }

/* 0x0026a9d4 size 220: DNS lookup; offline the answer is "no address". */
intptr_t CS_netGetHostAddr(intptr_t unused, const char *host, CS_NetCB cb, void *param)
{
    (void)unused;
    if (!host || !cb) return CS_E_INVALID;
    reply_later(cb, 0, -1, param);
    return 0;
}

/* 0x0026aab0 size 196 */
intptr_t CS_netSetReadCB(intptr_t fd, CS_NetCB cb, void *param) { (void)fd; (void)cb; (void)param; return CS_E_BADFD; }
/* 0x0026ab74 size 196 */
intptr_t CS_netSetWriteCB(intptr_t fd, CS_NetCB cb, void *param) { (void)fd; (void)cb; (void)param; return CS_E_BADFD; }

/* ---- byte order / address helpers --------------------------------------------- */

static uint32_t bswap32(uint32_t v) { return (v >> 24) | ((v >> 8) & 0xff00) | ((v << 8) & 0xff0000) | (v << 24); }

/* 0x0026a5c8 size 32: inet_addr (network order) */
intptr_t CS_utilInetAddrInt(const char *s)
{
    unsigned a, b, c, d;
    if (!s || sscanf(s, "%u.%u.%u.%u", &a, &b, &c, &d) != 4 || a > 255 || b > 255 || c > 255 || d > 255)
        return (intptr_t)(uint32_t)0xffffffffu;
    return (intptr_t)(uint32_t)(a | b << 8 | c << 16 | d << 24);
}

/* 0x0026ac38 size 44: inet_ntoa */
intptr_t CS_utilInetAddrStr(uint32_t addr, char *out, intptr_t out_size)
{
    (void)out_size;
    sprintf(out, "%u.%u.%u.%u", addr & 0xff, (addr >> 8) & 0xff, (addr >> 16) & 0xff, addr >> 24);
    return 0;
}

/* 0x0026a5e8 size 12 */
uint32_t CS_utilHtons(uint32_t v) { return (uint16_t)((v & 0xffff) >> 8 | (v & 0xff) << 8); }
/* 0x0026ac64 size 8 */
uint32_t CS_utilHtonl(uint32_t v) { return bswap32(v); }
/* 0x0026ac6c size 8 */
uint32_t CS_utilNtohl(uint32_t v) { return bswap32(v); }
/* 0x0026ac74 size 12 */
uint32_t CS_utilNtohs(uint32_t v) { return (uint16_t)((v & 0xffff) >> 8 | (v & 0xff) << 8); }

/* ---- billing sockets: compiled out in the Android build --------------------------- */
/* 0x0026ad70 size 8 */
intptr_t CS_netBillConnect(void) { return CS_E_ERROR; }
/* 0x0026ad78 size 8 */
intptr_t CS_netBillSocket(void) { return CS_E_ERROR; }
/* 0x0026ad80 size 8 */
intptr_t CS_netBillSocketConnect(void) { return CS_E_ERROR; }
/* 0x0026ad88 size 8 */
intptr_t CS_netBillSocketWrite(void) { return CS_E_ERROR; }
/* 0x0026ad90 size 8 */
intptr_t CS_netBillSocketRead(void) { return CS_E_ERROR; }
/* 0x0026ad98 size 8 */
intptr_t CS_netBillSocketClose(void) { return CS_E_ERROR; }
/* 0x0026ada0 size 4 */
void CS_netBillClose(void) {}
/* 0x0026ada4 size 8 */
intptr_t CS_netBillSetWriteCB(void) { return CS_E_ERROR; }
/* 0x0026adac size 8 */
intptr_t CS_netBillSetReadCB(void) { return CS_E_ERROR; }

/* ---- HTTP (CHttpManager / CWrapperHttp) -------------------------------------------- */

typedef void (*CS_HttpDoneCB)(intptr_t h, intptr_t result, void *param);
typedef void (*CS_HttpProgressCB)(intptr_t h, const void *data, intptr_t len, intptr_t total, void *param);

typedef struct {
    int   used;
    char *url;
    char  method[16];
    char *body;
    int   code;
    char *response;
    CS_HttpDoneCB done;
    CS_HttpProgressCB progress;
    void *param;
    intptr_t property;
} cs_http;

static cs_http g_http[MAX_HTTP];

static cs_http *http_get(intptr_t h)
{
    if (h < 1 || h >= MAX_HTTP || !g_http[h].used) return NULL;
    return &g_http[h];
}

static char *dup_or_null(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s);
    char *d = (char *)malloc(n + 1);
    if (d) memcpy(d, s, n + 1);
    return d;
}

/* 0x00271228 size 160 */
intptr_t jnetHttpOpenEx(const char *url)
{
    for (int h = 1; h < MAX_HTTP; h++) {
        if (g_http[h].used) continue;
        memset(&g_http[h], 0, sizeof g_http[h]);
        g_http[h].used = 1;
        g_http[h].url = dup_or_null(url);
        snprintf(g_http[h].method, sizeof g_http[h].method, "GET");
        return h;
    }
    return CS_E_ERROR;
}

/* 0x0027132c size 100 */
intptr_t jnetHttpIsContains(intptr_t h) { return http_get(h) ? 0 : CS_E_ERROR; }

/* 0x00271390 size 228: method + request body (the POST data). */
intptr_t jnetHttpSetRequestMethodEx(intptr_t h, const char *method, intptr_t len_or_body)
{
    cs_http *c = http_get(h);
    if (!c) return CS_E_ERROR;
    snprintf(c->method, sizeof c->method, "%s", method ? method : "GET");
    free(c->body);
    c->body = dup_or_null((const char *)len_or_body);
    return 0;
}

/* 0x00271474 size 276 */
intptr_t jnetHttpGetRequestMethodEx(intptr_t h, char *out, uintptr_t out_size)
{
    cs_http *c = http_get(h);
    if (!c || !out_size) return CS_E_ERROR;
    snprintf(out, out_size, "%s", c->method);
    return 0;
}

/* 0x00271588 size 228 */
intptr_t jnetHttpSetRequestPropertyEx(intptr_t h, const char *key, const char *value)
{
    (void)key; (void)value;
    return http_get(h) ? 0 : CS_E_ERROR;
}

/* 0x0027166c size 324 */
intptr_t jnetHttpGetRequestPropertyEx(intptr_t h, const char *key, char *out, uintptr_t out_size)
{
    (void)key;
    if (out && out_size) out[0] = 0;
    return http_get(h) ? 0 : CS_E_ERROR;
}

/* The local cli_gateway.php: answers version_check/health_check. */
static void http_answer(cs_http *c)
{
    char version[32];
    uint32_t v = jWD_GetAppVersion();
    c->code = -1;
    free(c->response);
    c->response = NULL;
    if (!c->url || !strstr(c->url, "cli_gateway.php") || !c->body) return;
    if (strstr(c->body, "\"version_check\"") || strstr(c->body, "\"health_check\"")) {
        snprintf(version, sizeof version, "%u.%u.%u", (v >> 24) & 0xff, (v >> 16) & 0xff, v & 0xffff);
        size_t n = strlen(version) + 40;
        c->response = (char *)malloc(n);
        if (!c->response) return;
        snprintf(c->response, n, "{\"result\":101,\"version\":\"%s\"}", version);
        c->code = 200;
    }
}

typedef struct { intptr_t h; } http_done_arg;

static void http_deliver(void *arg)
{
    intptr_t h = ((http_done_arg *)arg)->h;
    free(arg);
    cs_http *c = http_get(h);
    if (!c) return;
    if (c->code == 200 && c->progress && c->response)
        c->progress(h, c->response, (intptr_t)strlen(c->response), (intptr_t)strlen(c->response), c->param);
    if (c->done) c->done(h, c->code == 200 ? 0 : CS_E_ERROR, c->param);
}

/* 0x002712c8 size 100 */
intptr_t jnetHttpConnectEx(intptr_t h)
{
    cs_http *c = http_get(h);
    if (!c) return CS_E_ERROR;
    http_answer(c);
    plat_log_info(TAG, "HTTP %s %s -> %s", c->method, c->url ? c->url : "?",
                  c->code == 200 ? "local answer" : "offline");
    http_done_arg *a = (http_done_arg *)malloc(sizeof *a);
    if (!a) return CS_E_ERROR;
    a->h = h;
    cs_defer(http_deliver, a);
    return 0;
}

/* 0x002717b0 size 100 */
intptr_t jnetHttpGetResponseCodeEx(intptr_t h)
{
    cs_http *c = http_get(h);
    return c ? c->code : CS_E_ERROR;
}

/* 0x00271814 size 276 */
intptr_t jnetHttpGetResponseMessageEx(intptr_t h, char *out, uintptr_t out_size)
{
    cs_http *c = http_get(h);
    if (!c || !out_size) return CS_E_ERROR;
    snprintf(out, out_size, "%s", c->code == 200 ? "OK" : "");
    return 0;
}

/* 0x00271928 size 316 */
intptr_t jnetHttpGetHeaderFieldEx(intptr_t h, const char *key, char *out, uintptr_t out_size)
{
    (void)key;
    if (out && out_size) out[0] = 0;
    return http_get(h) ? 0 : CS_E_ERROR;
}

/* 0x00271a64 size 100 */
intptr_t jnetHttpGetLengthEx(intptr_t h)
{
    cs_http *c = http_get(h);
    return c && c->response ? (intptr_t)strlen(c->response) : CS_E_ERROR;
}

/* 0x00271ac8 size 276 */
intptr_t jnetHttpGetTypeEx(intptr_t h, char *out, uintptr_t out_size)
{
    cs_http *c = http_get(h);
    if (!c || !out_size) return CS_E_ERROR;
    snprintf(out, out_size, "%s", c->response ? "application/json" : "");
    return 0;
}

/* 0x00271bdc size 276 */
intptr_t jnetHttpGetEncodingEx(intptr_t h, char *out, uintptr_t out_size)
{
    cs_http *c = http_get(h);
    if (!c || !out_size) return CS_E_ERROR;
    snprintf(out, out_size, "%s", c->response ? "UTF-8" : "");
    return 0;
}

/* 0x00271cf0 size 100 */
intptr_t jnetHttpCloseEx(intptr_t h)
{
    cs_http *c = http_get(h);
    if (!c) return CS_E_ERROR;
    free(c->url);
    free(c->body);
    free(c->response);
    memset(c, 0, sizeof *c);
    return 0;
}

/* 0x00271d54 size 276 */
intptr_t jnetHttpGetResponseBody(intptr_t h, void *out, uintptr_t out_size)
{
    cs_http *c = http_get(h);
    if (!c || !c->response || !out) return CS_E_ERROR;
    size_t n = strlen(c->response);
    if (n > out_size) n = out_size;
    memcpy(out, c->response, n);
    return (intptr_t)n;
}

/* 0x00271e68 size 100 */
intptr_t jnetHttpGetResponseBodyLength(intptr_t h)
{
    cs_http *c = http_get(h);
    return c && c->response ? (intptr_t)strlen(c->response) : 0;
}

/* 0x00271ecc size 116: the connect timeout property. */
intptr_t jnetHttpSetProperty(intptr_t h, intptr_t value)
{
    cs_http *c = http_get(h);
    if (!c) return CS_E_ERROR;
    c->property = value;
    return 0;
}

/* 0x00271f40 size 124 */
intptr_t jnetHttpGetProperty(intptr_t h, intptr_t *out)
{
    cs_http *c = http_get(h);
    if (!c || !out) return CS_E_ERROR;
    *out = c->property;
    return 0;
}

/* ---- CS_netHttp* --------------------------------------------------------------------- */

/* 0x0026adb4 size 4 */
intptr_t CS_netHttpOpenEx(const char *url, intptr_t unused, void *cb, void *param)
{
    (void)unused; (void)cb; (void)param;
    return jnetHttpOpenEx(url);
}

/* 0x0026adb8 size 88: NM_http_push(h, done, progress, param) + connect. */
intptr_t CS_netHttpConnectEx(intptr_t h, void *done_cb, void *progress_cb, void *param)
{
    (void)progress_cb;
    return CS_netHttpConnectEx2(h, done_cb, NULL, param, 0);
}

/* 0x0026ae10 size 92 */
intptr_t CS_netHttpConnectEx2(intptr_t h, void *done_cb, void *progress_cb, void *param, intptr_t timeout)
{
    (void)timeout;
    cs_http *c = http_get(h);
    if (!c) return CS_E_ERROR;
    c->done = (CS_HttpDoneCB)done_cb;
    c->progress = (CS_HttpProgressCB)progress_cb;
    c->param = param;
    return jnetHttpConnectEx(h);
}

/* 0x0026ae6c size 4 */
intptr_t CS_netHttpSetRequestMethodEx(intptr_t h, const char *method, const char *body)
{
    return jnetHttpSetRequestMethodEx(h, method, (intptr_t)body);
}

/* 0x0026ae70 size 68 */
intptr_t CS_netHttpGetRequestMethodEx(intptr_t h, char *out, intptr_t out_size)
{
    memset(out, 0, (size_t)out_size);
    return jnetHttpGetRequestMethodEx(h, out, (uintptr_t)out_size);
}

/* 0x0026aeb4 size 4 */
intptr_t CS_netHttpSetRequestPropertyEx(intptr_t h, const char *key, const char *value)
{
    return jnetHttpSetRequestPropertyEx(h, key, value);
}

/* 0x0026aeb8 size 80 */
intptr_t CS_netHttpGetRequestPropertyEx(intptr_t h, const char *key, char *out, intptr_t out_size)
{
    memset(out, 0, (size_t)out_size);
    return jnetHttpGetRequestPropertyEx(h, key, out, (uintptr_t)out_size);
}

/* 0x0026af08 size 4 */
intptr_t CS_netHttpGetResponseCodeEx(intptr_t h) { return jnetHttpGetResponseCodeEx(h); }
/* 0x0026af1c size 4 */
intptr_t CS_netHttpGetResponseMessageEx(intptr_t h, char *out, intptr_t out_size)
{
    return jnetHttpGetResponseMessageEx(h, out, (uintptr_t)out_size);
}
/* 0x0026af20 size 4 */
intptr_t CS_netHttpGetHeaderFieldEx(intptr_t h, const char *key, char *out, intptr_t out_size)
{
    return jnetHttpGetHeaderFieldEx(h, key, out, (uintptr_t)out_size);
}
/* 0x0026af24 size 4 */
intptr_t CS_netHttpGetLengthEx(intptr_t h) { return jnetHttpGetLengthEx(h); }
/* 0x0026af28 size 4 */
intptr_t CS_netHttpGetTypeEx(intptr_t h, char *out, intptr_t out_size)
{
    return jnetHttpGetTypeEx(h, out, (uintptr_t)out_size);
}
/* 0x0026af2c size 4 */
intptr_t CS_netHttpGetEncodingEx(intptr_t h, char *out, intptr_t out_size)
{
    return jnetHttpGetEncodingEx(h, out, (uintptr_t)out_size);
}
/* 0x0026af30 size 4 */
intptr_t CS_netHttpGetResponseBody(intptr_t h, void *out, intptr_t out_size)
{
    return jnetHttpGetResponseBody(h, out, (uintptr_t)out_size);
}
/* 0x0026af34 size 4 */
intptr_t CS_netHttpGetResponseBodyLength(intptr_t h) { return jnetHttpGetResponseBodyLength(h); }

/* 0x0026af38 size 48 */
intptr_t CS_netHttpCloseEx(intptr_t h) { return jnetHttpCloseEx(h); }

/* 0x0026af68 size 20: only property 0 (timeout) exists. */
intptr_t CS_netHttpSetProperty(intptr_t h, intptr_t key, intptr_t value)
{
    if (key != 0) return CS_E_NOTSUP;
    return jnetHttpSetProperty(h, value);
}

/* 0x0026af7c size 36 */
intptr_t CS_netHttpGetProperty(intptr_t h, intptr_t key, intptr_t *out, uintptr_t out_size)
{
    if (key != 0) return CS_E_NOTSUP;
    if (out_size < 8) return CS_E_SHORTBUF;
    return jnetHttpGetProperty(h, out);
}
