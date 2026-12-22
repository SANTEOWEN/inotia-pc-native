/* cs_gem.c - the local gem ledger (docs/platform-layer.md B4).
 *
 * In the original the gem balance lives on the game server
 * (inotia4.com2us.net): gem-gated actions call C2S_HubBeginWithFlow ->
 * Network_Connect and get the balance back in NW_* packets
 * (C2S_HubSetGemValue). Offline there is no authority, so the PC build keeps
 * the balance in one file in the user dir, "<user dir>/<package>/gem_ledger.txt":
 *
 *     balance <n>
 *     <unix time> <+/-amount> <balance after> <reason>     (append-only journal)
 *
 * This file is the only place that knows about it. It is not wired to the
 * NW_* protocol yet (that needs a local answerer for the game-server packets;
 * until then jGetActiveNetwork reports "no network" and the game's gem
 * buttons show their own popup). */
#include "cs_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAG "cs_gem"
#define LEDGER_NAME "gem_ledger.txt"

static int64_t g_balance;
static int g_loaded;

static void ledger_path(char *out, size_t out_size)
{
    if (CS_fsResolvePath(LEDGER_NAME, out, out_size) != 0) out[0] = 0;
}

static void ledger_load(void)
{
    char path[CS_PATH_MAX];
    char line[256];
    FILE *f;

    if (g_loaded) return;
    g_loaded = 1;
    g_balance = 0;
    ledger_path(path, sizeof path);
    if (!path[0] || (f = fopen(path, "r")) == NULL) return;
    while (fgets(line, sizeof line, f)) {
        long long v, t, amount, after;
        if (sscanf(line, "balance %lld", &v) == 1) g_balance = v;
        else if (sscanf(line, "%lld %lld %lld", &t, &amount, &after) == 3) g_balance = after;
    }
    fclose(f);
}

static int ledger_append(int64_t amount, const char *reason)
{
    char path[CS_PATH_MAX];
    FILE *f;
    int fresh;

    ledger_path(path, sizeof path);
    if (!path[0]) return -1;
    f = fopen(path, "r");
    fresh = f == NULL;
    if (f) fclose(f);
    f = fopen(path, "a");
    if (!f) {
        plat_log_error(TAG, "cannot write %s", path);
        return -1;
    }
    if (fresh) fprintf(f, "balance 0\n");
    fprintf(f, "%lld %+lld %lld %s\n", (long long)time(NULL), (long long)amount, (long long)g_balance,
            reason ? reason : "");
    fclose(f);
    return 0;
}

int64_t cs_gem_balance(void)
{
    ledger_load();
    return g_balance;
}

int cs_gem_add(int64_t amount, const char *reason)
{
    ledger_load();
    if (amount <= 0) return -1;
    g_balance += amount;
    return ledger_append(amount, reason);
}

int cs_gem_spend(int64_t amount, const char *reason)
{
    ledger_load();
    if (amount <= 0 || amount > g_balance) return -1;
    g_balance -= amount;
    return ledger_append(-amount, reason);
}
