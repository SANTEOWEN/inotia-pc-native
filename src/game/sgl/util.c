/* util.c - __util* helpers of the GL backends (0x234xxx). */
#include "rendercore.h"

/* 0x00234b18 size 60: the next power of two >= size (1 for 0 and 1) */
uintptr_t __utilGetGLSize(uintptr_t size)
{
    uintptr_t gl = 1;
    uintptr_t rest = size;
    int more;

    if (size < 2)
        return 1;
    do {
        gl *= 2;
        if (gl == size)
            return gl;
        more = rest > 1;
        rest >>= 1;
    } while (more);
    return gl;
}
