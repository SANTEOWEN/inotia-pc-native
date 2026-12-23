/* crash.c - crash report for Android, where a player has no debugger: the signal,
 * the address and the call stack go to a text file. The functions of libmain.so
 * are exported, so dladdr knows their names. Then the previous handler runs, and
 * Android makes its own tombstone as usual. */
#include "crash.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>
#include <unwind.h>

#define MAX_DEPTH 40

static const int kSignals[] = { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGTRAP };
#define SIGNAL_COUNT (sizeof kSignals / sizeof kSignals[0])

static char s_szPath[512];
static struct sigaction s_old[SIGNAL_COUNT];
static volatile sig_atomic_t s_bWritten;

typedef struct {
    int fd;
    int depth;
} trace;

static void put_text(int fd, const char *text, int n)
{
    if (n > 0 && write(fd, text, (size_t)n) < 0) return;
}

static void put_address(int fd, const char *label, uintptr_t pc)
{
    char line[320];
    Dl_info info;
    int n;

    if (dladdr((const void *)pc, &info) && info.dli_fname) {
        const char *file = strrchr(info.dli_fname, '/');
        file = file ? file + 1 : info.dli_fname;
        n = snprintf(line, sizeof line, "%s %s+%zx %s+%zx\n", label, file,
                     (size_t)(pc - (uintptr_t)info.dli_fbase), info.dli_sname ? info.dli_sname : "?",
                     info.dli_sname ? (size_t)(pc - (uintptr_t)info.dli_saddr) : (size_t)0);
    } else {
        n = snprintf(line, sizeof line, "%s %zx\n", label, (size_t)pc);
    }
    put_text(fd, line, n < (int)sizeof line ? n : (int)sizeof line - 1);
}

static _Unwind_Reason_Code on_frame(struct _Unwind_Context *ctx, void *arg)
{
    trace *t = (trace *)arg;
    char label[16];

    snprintf(label, sizeof label, "#%d", t->depth);
    put_address(t->fd, label, _Unwind_GetIP(ctx));
    return ++t->depth < MAX_DEPTH ? _URC_NO_REASON : _URC_END_OF_STACK;
}

static void on_signal(int sig, siginfo_t *si, void *context)
{
    const ucontext_t *uc = (const ucontext_t *)context;

    if (!s_bWritten) {
        int fd;

        s_bWritten = 1;
        fd = open(s_szPath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd >= 0) {
            trace t = { fd, 0 };
            char line[96];
            int n = snprintf(line, sizeof line, "signal %d code %d address %zx\n", sig, si->si_code,
                             (size_t)si->si_addr);

            put_text(fd, line, n);
#if defined(__aarch64__)
            put_address(fd, "at", (uintptr_t)uc->uc_mcontext.pc);
            put_address(fd, "from", (uintptr_t)uc->uc_mcontext.regs[30]);
#elif defined(__x86_64__)
            put_address(fd, "at", (uintptr_t)uc->uc_mcontext.gregs[REG_RIP]);
#endif
            _Unwind_Backtrace(on_frame, &t);
            close(fd);
        }
    }
    for (size_t i = 0; i < SIGNAL_COUNT; i++)
        if (kSignals[i] == sig) sigaction(sig, &s_old[i], NULL);
    /* A fault happens again on return; a signal that was sent has to be sent again. */
    if (si->si_code <= 0) raise(sig);
}

void plat_crash_install(const char *path)
{
    struct sigaction sa;

    if (snprintf(s_szPath, sizeof s_szPath, "%s", path) >= (int)sizeof s_szPath) return;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (size_t i = 0; i < SIGNAL_COUNT; i++) sigaction(kSignals[i], &sa, &s_old[i]);
}
