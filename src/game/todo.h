/* Placeholder for functions not yet decompiled. Logs the first call, returns 0. */
#ifndef INOTIA_TODO_H
#define INOTIA_TODO_H
#include <stdio.h>
#define INOTIA_TODO(name) do { static int s_warned; if (!s_warned) { s_warned = 1; \
    fprintf(stderr, "[TODO] %s not decompiled yet\n", name); } } while (0)
#endif
