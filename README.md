# inotia-pc-native

A native Windows/Linux port of the Android game **Inotia 4** (Com2uS). The
original is a C/C++ engine drawing with OpenGL ES 1.1 (fixed-function, heavy
use of 16.16 fixed-point `GLfixed` calls) on top of a small Com2uS "wrapper
kernel" platform layer. This project:

1. **decompiles the game logic to C** over time (`src/game/`), and
2. provides a **PC platform layer** (`src/platform/`) that replaces Android:
   SDL2 window/input/timing, a GLES1 → desktop OpenGL 2.1 shim, a file system
   over decoded assets, save storage, and logging.

> **No game assets or binaries are in this repository.** You must supply your
> own legally obtained copy of the game's APK/XAPK. The asset tool
> (`tools/assetx/`) extracts and converts its data into a `data/` folder that
> the executable reads at runtime.

## Status

| Part | State |
|---|---|
| Build (CMake, Linux + Windows MSVC/MinGW, CI) | working |
| SDL2 window, GL 2.1 compat context, fixed-timestep loop | working |
| GLES1 shim (`gles1_compat`) incl. `GL_FIXED` arrays, paletted/ETC1 textures | working, test scene verified |
| Letterboxed offscreen "ES framebuffer" at the game's resolution | working |
| Input: mouse → touch, keyboard/gamepad → Android keycodes | working (single touch) |
| VFS (data dir, case-insensitive on Linux), save dir | working |
| Wrapper-kernel API (`wrapper_kernel.h`) | placeholder — being mapped |
| Fonts, sound, network | stubs |
| Game logic | not yet — `src/main.c` currently runs a shim test scene |

## Building

Requirements: CMake ≥ 3.16, a C11 compiler, SDL2 (optional — CMake downloads
and builds SDL2 automatically if it is not installed).

### Linux

```sh
sudo apt install build-essential cmake libsdl2-dev   # libsdl2-dev optional
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/inotia4
```

### Windows (Visual Studio 2019/2022)

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\inotia4.exe
```

SDL2 is fetched and linked statically, so `inotia4.exe` has no extra DLLs.
To use an installed SDL2 instead, pass `-DSDL2_DIR=C:\path\to\SDL2\cmake`.

### Windows (MinGW-w64 / MSYS2)

```sh
pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2}   # SDL2 optional
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### A version to hand out (APK and PC zip)

Double-click `build.bat`, see `docs/updates.md`.

### Build options

| Option | Default | |
|---|---|---|
| `INOTIA_SANITIZE` | OFF | AddressSanitizer + UBSan (MSVC: ASan only) |
| `INOTIA_WERROR` | OFF | warnings are errors |
| `INOTIA_FETCH_SDL2` | OFF | always build SDL2 from source |
| `INOTIA_STATIC_SDL2` | ON | static SDL2 when built from source |
| `INOTIA_WIN32_CONSOLE` | ON | keep a console window for logs on Windows |

Tests: `ctest --test-dir build`.

## Running

```
inotia4 [--data DIR] [--save DIR] [--window WxH] [--logical WxH] [--fullscreen]
        [--hz N] [--nearest] [--no-vsync] [--frames N] [--screenshot FILE] [-v]
```

* `--data` — decoded asset folder (default `./data`, or `INOTIA_DATA_DIR`).
  It must also hold the `res/xml/*.xml` files of the APK (interface strings).
* Saves go to the per-user folder from `SDL_GetPrefPath`
  (`%APPDATA%\inotia-pc-native\Inotia4\` / `~/.local/share/inotia-pc-native/Inotia4/`).
* `F11` / `Alt+Enter` toggles fullscreen. Left mouse = touch, arrows = d-pad,
  Enter/Space = OK, Esc = Back, Tab = Menu, N = world map.
* Headless check (CI / no GPU):
  `xvfb-run -a ./build/inotia4 --frames 10 --screenshot shot.png`

## Layout

```
src/main.c                 entry point (shim test scene for now)
src/platform/              SDL2 platform layer
  platform.[ch]            window, GL context, fixed-timestep loop, CLI
  gles1_compat.[ch]        GLES 1.1 API on desktop GL 2.1 (+ offscreen FB)
  gles1_texdecode.[ch]     OES paletted + ETC1 software decoders
  input.[ch]               mouse→touch, keys/gamepad→Android keycodes
  vfs.[ch]                 asset + save file access
  log.[ch]                 logger, provides __android_log_print
  wrapper_kernel.[ch]      Com2uS wrapper-kernel replacement (placeholder)
src/compat_include/        <GLES/gl.h>, <android/log.h> drop-ins for game code
src/game/                  decompiled game code (auto-globbed by CMake)
tools/assetx/              APK/XAPK asset extractor/converter
docs/                      format and platform-layer notes, updates of the Android app
```

## How the GLES1 shim works

Game code keeps calling the GLES 1.1 API. `gles1_compat.h` `#define`s every
entry point to a `gles1_*` function (so we never interpose on the system
libGL), and the real driver functions are loaded at runtime with
`SDL_GL_GetProcAddress` — no GLEW, no GL import library.

* fixed-point scalars/matrices are converted with `x / 65536.0f`; enum-valued
  `*x` parameters (`glTexEnvx(GL_TEXTURE_ENV_MODE, GL_MODULATE)`,
  `glTexParameterx`, `glFogx(GL_FOG_MODE)`) are passed through unscaled;
* client arrays are recorded, and `glDrawArrays`/`glDrawElements` convert any
  `GL_FIXED` (or `GL_BYTE` vertex/texcoord) array to a float scratch buffer
  before drawing — desktop GL has no `GL_FIXED`;
* `glCompressedTexImage2D` decodes `GL_PALETTE*_OES` and `GL_ETC1_RGB8_OES`
  in software (PVRTC uploads a magenta placeholder — convert those offline);
* the game renders into an FBO at its logical resolution, which is
  letterboxed into the window, so `glViewport`/`glCopyTexImage2D` coordinates
  stay exactly what the game expects.

## Legal

This repository contains no assets, binaries or other data from the original
game; decompiled code is kept only to the extent needed for interoperability.
It is intended for people who own the game to play it on PC. Inotia is a
trademark of Com2uS; this project is not affiliated with or endorsed by Com2uS.
