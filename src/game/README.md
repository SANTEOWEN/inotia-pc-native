# src/game

Decompiled game logic goes here (C, one file per original module/translation
unit where it can be identified). Every `*.c` / `*.cpp` file in this directory
tree is picked up by CMake automatically.

Rules for code in here:

- Include `<GLES/gl.h>` and `<android/log.h>` as the original did; the compat
  headers in `src/compat_include/` route them to the desktop-GL shim and the
  platform logger.
- Talk to the host only through `src/platform/wrapper_kernel.h` and
  `src/platform/vfs.h`. No SDL or OS calls from game code.
- Keep the original function addresses in a comment above each function
  (`/* 0x001234AB */`) so the code can be re-checked against the binary.
- No game assets, string tables or binary blobs in the repository.
