/* screenshot.h - dump RGBA8 pixels to PNG (stored/uncompressed deflate, no
 * zlib dependency) or binary PPM, chosen by file extension. */
#ifndef INOTIA_PLAT_SCREENSHOT_H
#define INOTIA_PLAT_SCREENSHOT_H

#ifdef __cplusplus
extern "C" {
#endif

/* rgba: w*h*4 bytes; bottom_up != 0 for glReadPixels row order. Returns 0 on success. */
int screenshot_write(const char *path, const unsigned char *rgba, int w, int h, int bottom_up);

#ifdef __cplusplus
}
#endif
#endif
