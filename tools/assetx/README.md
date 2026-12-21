# assetx

assetx extracts and decodes Inotia 4 game assets from the Android APK or XAPK, or from an extracted folder. It is
portable C99 with these vendored dependencies:

- `third_party/lzma` (at the repository root, shared with the game): LZMA SDK `LzmaDec` by Igor Pavlov
  (public domain)
- `third_party/miniz`: miniz 3.0.2 (MIT, see `third_party/miniz/LICENSE`), used to read ZIP files and write PNGs

For the file formats, see `docs/formats.md`.

## Build

```sh
cmake -S tools/assetx -B build/assetx
cmake --build build/assetx --config Release
```

You can also use `add_subdirectory(tools/assetx)` from the top-level project.

## Usage

```
assetx [-v] [--split | --raw] <input.apk | input.xapk | directory> <outdir>
```

- assetx writes every file under `assets/common/game_res/` to `<outdir>/` under its original name, with the
  `.jpg` suffix removed. Sound files have no extension, so they get `.ogg`.
- assetx removes the `*.dat` resource wrapper and LZMA compression, so each `.dat` in `<outdir>` holds the plain
  payload.
- `--raw` only strips the `.jpg` suffix: each `.dat` keeps its original wrapper and LZMA blob, the form the
  game's own loaders (`EXCELDATA_LoadFullResource`, `RES_*`, `MAP_Load`) read. `--split` is ignored with `--raw`.
- `--split` also writes `<outdir>/split/`:
  - `i_<pack>/NNNN.png`: every bitmap sprite as RGBA PNG. NNNN is the global entry id.
  - `i_<pack>/bin/NNNN_<cat>.bin`: every decoded pack entry.
  - `i_<pack>/manifest.txt`: parsed headers of sprites, costumes, frames, animations, manis, lists and palettes.
  - `memorytext*.txt`: one `index<TAB>string` per line.
  - `game/table_NNN.bin` and `game/manifest.txt`: the raw EXCELDATA records.
  - `eventdata.txt`: decoded event command records.
  - `maps/m<N>.txt`: base grid, object groups and links of each map.

The exit status is non-zero if any file failed to decode.

Do not commit extracted assets. They belong to Com2uS.
