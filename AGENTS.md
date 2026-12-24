# AGENTS.md: Inotia 4 native PC port

Read this first. It overrides the skills in `.claude/skills/`.

## Project profile

- **Goal:** a functional, readable decompilation of `libgame.so` (Inotia 4 v1.4.2, arm64, Android NDK clang)
  that compiles natively for Windows and Linux. **Not byte-matching**: the original toolchain is an NDK clang for
  arm64 and the target is x86-64, so the `matcher`/`permute` loop does not apply. "Done" for a function means:
  behaviour equivalent to the original, compiles warning-free under `-Wall -Wextra` on 64-bit, and passes the
  `decomp-code-rules` reader test (rules R1-R6, R7 evidence naming, R17 no fake code, no offset casts once a struct
  is known).
- **Evidence:** exported symbol names are the original names. Keep them exactly (C functions like
  `ACTSYSTEM_Create`, C++ classes like `SGL_Texture`). Globals keep their exported names (`globals.tsv`).
  Never invent a confident name for an unnamed `FUN_*` without evidence; use `sub_<addr>` until there is some.
- **Style:** the original's own: C, `MODULE_Function` naming, Hungarian-ish globals (`ACTPOOL_pPool`,
  `nRecordCount`). C++ only where the original was C++ (`SGL_*`, `File`, `ResourceManager`, ...).
- **64-bit:** the original is already 64-bit (arm64, LP64), so pointer sizes match x86-64 LP64 (Linux). On Windows
  (LLP64) `long` is 32-bit: use `intptr_t`/`int64_t`, never `long`, for anything that held 64 bits.
- **Function header:** `/* 0x<addr> size <n> */` above every function, from `functions.tsv`.
- **Unfinished functions:** keep compiling. Body = `INOTIA_TODO("name");` (logs once, returns 0/NULL) declared in
  `src/game/todo.h`. Never leave Ghidra `undefined8`/`CONCAT44` junk in committed code.
- **Shared types:** each module owns `src/game/<module>/<module>.h`. Cross-module struct changes go through the
  lead. Global declarations live with their owning module.
- **Third-party code** (libpng, zlib, jansson, cJSON, LZMA SDK, libc++, AES/MD5 reference) is linked/vendored,
  not decompiled.
- **Platform boundary:** game code never calls SDL or the OS. The `CS_*`/`j*` layer (see
  `docs/platform-layer.md`) is reimplemented in `src/platform/cs/` on top of `src/platform/`.
- **No game assets, decoded data or raw Ghidra output in the repo.**

## Evidence sources (local, not in the repo)

- Ghidra pseudo-C: `/tmp/work/decomp_raw/src/<prefix>.c`; index `functions.tsv`, `functions_classified.tsv`,
  `globals.tsv`, `strings.tsv`, `SUMMARY.md`.
- Ghidra project (headless): `/tmp/work/ghidra_proj`, Ghidra at `/tmp/work/tools/ghidra_12.2_PUBLIC`,
  `JAVA_HOME=/usr/lib/jvm/java-25-openjdk-amd64`.
- Disassembly: `/tmp/work/dis.txt`. Java side (jadx): `/tmp/work/jadx/sources`.
- Decoded assets for testing: `/tmp/work/assets_out` (from `tools/assetx`).
- Docs: `docs/formats.md`, `docs/platform-layer.md`, `docs/jni-calls.tsv`,
  `docs/updates.md` (the update button of the Android app).

## Commands

- Build: `cmake -S . -B build -G Ninja && cmake --build build`
- Test: `ctest --test-dir build`
- Run headless: `xvfb-run -a ./build/inotia4 --data /tmp/work/assets_out --frames 120 --screenshot out.png`

## Merging lanes

- All of `src/game` builds into the static library `inotia_game`; tests link that, not hand-picked sources.
- A symbol nobody has decompiled yet gets a stand-in in a `*_fallback.c` file inside `#ifndef INOTIA_HAVE_<name>`.
  CMake compiles it out once a real definition exists, or when an earlier fallback file already has it
  (`cmake/inotia_fallback.cmake`; new `*_fallback.c` files are picked up by name). No weak symbols: they do not
  link on Windows.
- A definition must start in column 0 with its name on the first line, or the scanner misses it.
- Include the owning module's header instead of redeclaring a prototype. Two lanes guessed different types for
  the same function six times in the first round.
- `CHAR_IsNormalDying` means "dies the usual way", not "is dying". Check what a function does before using it by its name.
- A heap address can be negative as an `intptr_t`: 64-bit ARM Android 11+ keeps a tag in its top byte. Test error codes with
  `RES_IsError`, never with `< 0`.
- Tests that touch `CS_*` call `test_platform_init()` (`tests/test_platform.h`) first.
- Windows check: `cmake -S . -B <dir> -G Ninja -DCMAKE_TOOLCHAIN_FILE=/tmp/work/mingw.cmake -DINOTIA_FETCH_SDL2=ON`.
