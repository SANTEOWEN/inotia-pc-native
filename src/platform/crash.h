/* crash.h - Android: writes a readable report when the game crashes. */
#ifndef PLAT_CRASH_H
#define PLAT_CRASH_H

/* Installs handlers for the fatal signals. `path` is the report file, which is
 * written only by a crash; GameActivity shows it at the next start. */
void plat_crash_install(const char *path);

#endif
