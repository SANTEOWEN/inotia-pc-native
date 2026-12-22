# Inotia 4 asset formats

This document covers the Android release (`com.com2us.inotia4.normal.freefull.google.global.android.common`).
The findings come from the data files and from disassembling `lib/arm64-v8a/libgame.so`. Function names below are the
exported symbols in that library. They are the best reference for the port.

All multi-byte integers are **little-endian** unless a field says otherwise. `u24` means a 3-byte little-endian
integer.

The extractor in `tools/assetx` implements everything marked *implemented* here. For usage, see
`tools/assetx/README.md`.

---

## 1. Where the assets live

All game data is in the APK under `assets/common/game_res/`, which holds 734 files. In the XAPK they are inside the
nested `com.com2us.inotia4....common.apk`. All XAPK members are *stored*, and the APK stores the game_res files
uncompressed. Each file has a fake `.jpg` suffix appended, which keeps the APK packer from compressing it:

| on disk (APK)                      | real name          | content                                  |
|-----------------------------------|--------------------|------------------------------------------|
| `*.png.jpg` (105)                 | `*.png`            | plain PNG, 8-bit RGBA (UI atlases, portraits, banners) |
| `SOUND/BGM/*.jpg`, `SOUND/SE/*.jpg` (183) | `*` (no ext) | plain Ogg Vorbis (`OggS`). assetx adds `.ogg` |
| `font.fnt.jpg`                    | `font.fnt`         | raw 1-bit bitmap font (§8)               |
| `*.dat.jpg` (445)                 | `*.dat`            | resource wrapper (§2) around one of the formats below |

The `.dat` files are:

| name                      | count | payload format |
|---------------------------|------:|----------------|
| `game.dat`                | 1     | EXCELDATA table directory (§4) |
| `eventdata.dat`           | 1     | single EXCELDATA table: event script (§5) |
| `memorytext*.dat`         | 8     | string table (§6): `memorytext` (ko), `_en`, `_de`, `_fr`, `_jp`, `_zhhans`, `_zhhant`, `_e` (internal file names) |
| `m<N>.dat`                | 416   | map (§7) (m0 to m415) |
| `i_*.dat`                 | 19    | SNA sprite/animation pack (§3) |

## 2. Resource wrapper and LZMA blob (*implemented*)

### 2.1 Wrapper

`RES_MoveToFilePack`, `EXCELDATA_LoadFullFile` and `MAP_Load` all handle the wrapper the same way:

```
+0  u8   kind   1 = LZMA blob follows, anything else = payload stored as-is
+1  ...  body   kind==1: LZMA blob (§2.2), otherwise: raw payload (file size - 1 bytes)
```

441 files use `01` (LZMA). `i_portrait.dat` uses `00` (stored).

Three packs (`i_imgfont.dat`, `i_title.dat`, `i_worldmap.dat`) have **no wrapper byte at all**: the file is the
SNA pack itself. They do not appear in the FILEPACK install list (game.dat table 83, see below), and the wrapper is
applied only to files in that list (bit 0 of the record's flag byte). assetx therefore detects the wrapper
heuristically:

- `data[0]==1 && data[1]==0 && data[2]<225` means an LZMA wrapper. This is verified by successful decoding.
- `data[0]==0` means a stored wrapper.
- Anything else has no wrapper.

All 445 files decode correctly with this rule.

FILEPACK install list (game.dat table 83, 17 records × 7 bytes):
`u16 name_text_id` (into `memorytext_e.dat`), `u32 size` (stale or unknown: it matches neither the packed nor the
unpacked size), `u8 flags` (bit0 = has wrapper; bit1 = set on every i_* pack except `i_tile.dat` and
`i_mapfeature.dat`, the two packs the map code loads itself, and clear on `eventdata.dat`; probably "SNASYS-managed
pack"; this is unverified).

### 2.2 LZMA blob (`LZMA_Decode`, `LZMA_GetDecodeSize`)

```
+0   u8      unused (0)
+1   u8[5]   LZMA1 properties: lc/lp/pb byte (always 0x5D), u32 dictionary size (0x01000000)
+6   u32     uncompressed size
+10  u32     garbage: the upper half of a classic .lzma 64-bit size field, often non-zero. IGNORE it
+14  ...     raw LZMA1 stream (no end marker required)
```

This is a classic `.lzma` ("LZMA-alone") header shifted by one byte. Only the low 32 bits of the size are valid. The
game reads `u32 @ +6`. In a wrapped file the blob starts at file offset 1, so the stream starts at file offset 15. The
same blob format appears inside SNA packs for individual entries (§3.2). The game decodes with the stock LZMA SDK
`LzmaDecode`.

## 3. SNA sprite/animation pack: `i_*.dat` (*implemented*)

Loaded by `SNASYS_*`: `SNASYS_LoadPack`, `SNASYS_LoadDataFromMemory`, `SNASYS_CreateGroup`.

### 3.1 Header

```
+0   u32      total entries
+4   u16[7]   entries per category, in this order:
                0 sprite     (SPR_Create / FIG_Create)
                1 costume    (COSTUME_Create)
                2 frame      (SNAFRAME_Create)
                3 animation  (SNAANI_Create)
                4 mani       (MANI_Create)
                5 list       (no loader group; u16 id lists, see 3.9)
                6 palette    (SNAPAL_Create)
              sum(counts) == total
+18  u24[total+1]  offset table, absolute from pack start
                bit 23   = entry is an LZMA blob (§2.2)
                bits 0-22 = offset. Entry i spans [off(i), off(i+1)). The last entry is the end offset
```

Entries are stored by category, so category *c* occupies global indices `sum(counts[0..c-1]) ...`. **Cross references
use global indices.** A frame part names a sprite by its global index, and an animation key names a frame by its
global index. For example, in `i_monster` the first frame is global id 1120 = 1113 sprites + 7 costumes.

Per-pack counts (spr, cos, frm, ani, mani, list, pal):

```
i_effect       374  0  993 197  0 11  27      i_npc           166  2  151  75  0  0   0
i_effect2      586  0 1114 267  0 19  83      i_player       2950 16  988 240  0 57 148
i_efx           29  0    7   6  0  0   0      i_portrait       13  0    0   0  0  0   0
i_imgfont       84  0    0   0  0  1   1      i_sign           13  1   15   8  0  1   2
i_imoticon      32  0   41  11  0  0   0      i_skillicon     204  0    0   0  0  0   0
i_item         346  0    1   1  0  4  10      i_tile         1939  0    0   0  0  8  36
i_map_image      9  0   14   2  0  0   0      i_title           6  0    0   0  0  0   0
i_mapfeature   165  0    0   0  0  9  39      i_ui_gamemenu   443  1  357  55 15  0   0
i_monster     1113  7  782 234  0 28 101      i_worldmap       94  0    0   0  0  0   0
i_monster_boss  88  0   75  19  0  0   0
```

### 3.2 Sprite (`SPR_Create`)

Header, version 2 (10 bytes). This is the version `SPR_Create` reads, and almost every pack uses it:

```
+0  u8   flags
+1  u16  width
+3  u16  height
+5  s16  origin x   (hot-spot; drawn at pos - origin)
+7  s16  origin y
+9  u8   ncolors - 1   (0xFF -> 256)
```

Header, version 1 (8 bytes), with the same fields but `u8 width`, `u8 height`. All sprites in **`i_effect.dat` and
`i_title.dat`** use it:

```
+0 u8 flags, +1 u8 w, +2 u8 h, +3 s16 ox, +5 s16 oy, +7 u8 ncolors-1
```

`SPR_Create` in this binary only parses version 2, so these two packs are leftovers: the title screen is drawn from the
`UI_TITLEMAIN_0*.png` atlases instead. assetx picks the header version whose layout matches the entry length exactly. That check is
unambiguous for all 8,541 sprites.

Flags:

| bit  | meaning |
|------|---------|
| 0x01 | paletted. If clear, RGB565 pixels follow the header directly. No asset uses this |
| 0x02 | external palette: no palette in the entry, one is assigned at draw time (`SPR_AssignPalette`, pack palettes, `MAPPALETTE_*` for tiles) |
| 0x04 | FIG: a solid shape, not a bitmap (§3.3). The rest of the layout differs |
| 0x80 | has a transparent colour. With an embedded palette, it is the first entry equal to the colour key (`SPR_FindTransparentIndex`). Every palette uses **0x2484** (RGB565) as the key in slot 0. With an external palette, index 0 is transparent |

Observed flag values: 0x81 (most), 0x01, 0x83, 0x03, 0x04.

Body, after the header:

```
if !(flags & 2):  u16 palette[ncolors]     RGB565 (r:5 g:6 b:5, r in the top bits)
pixels:           height rows of ceil(width*bpp/8) bytes (rows are byte-aligned)
                  bpp = 1 if ncolors<=2, 2 if <=4, 4 if <=16, else 8
                  packing is MSB-first: the leftmost pixel is in the high bits of each byte
```

### 3.3 FIG entry (sprite with flags & 4, 17 bytes, `FIG_Create`)

```
+0 u8 flags, +1 u8 figure type, +2 u16 w, +4 u16 h, +6 s16 ox, +8 s16 oy, +10 s8 (unused),
+11 u8[3] colour 1 stored as B,G,R, +14 u8[3] colour 2 stored as B,G,R
```

These are solid rectangles and lines in the UI (`i_ui_gamemenu`: 112 entries; `i_effect2`: 1), drawn by `FIG_Draw`:
type 1 is a line from (0,0) to (w,h) in colour 1, type 2 a rectangle filled with colour 2 with a one-pixel frame in
colour 1 (no frame if they are equal). Other types draw nothing.

### 3.4 Palette (`SNAPAL_Create`)

```
+0 u8 ncolors-1,  +1 u16 RGB565[ncolors]
```

### 3.5 Costume (`COSTUME_Create`)

```
u8 nparts; repeat nparts { u8 n; u16 sprite_id[n] }
```

A costume is a set of interchangeable sprite id lists, for example equipment variants per body part. See
`SNASYS_GetSpriteIDFromCostume`.

### 3.6 Frame (`SNAFRAME_Create`): composition of sprites

```
u8 nparts; repeat nparts (11 bytes) {
  u8  flags        bit 0 = costume slot, bit 6 = mirror horizontally, bit 7 = mirror vertically
  u8  rotate       in 10 degree units, clockwise about the sprite's origin
  u8  scale        in 10 % units (10 = 100 %; 0 also means 100 %)
  u8  alpha        opacity in percent
  u16 sprite_id    global index
  s16 x, s16 y     position of the sprite's origin
  u8  filter       blend filter bits, see below
}
```

Parts are drawn in file order (`SNASYS_DrawFrame*`, `FRAMELAYER_Draw*`). A sprite is mirrored first, then scaled, then
rotated. When the whole frame is drawn mirrored, `x` changes sign, bit 6 flips and the angle becomes 360 - angle.

- **Costume slot** (bit 0): `sprite_id` is not a sprite. Its high byte is a costume of the pack (relative to the first
  one), its low byte the index in the sprite list of that costume's current part (`SNASYS_GetSpriteIDFromCostume`).
  `CHAR_*` keeps the part and palette of each slot; `SNASYS_DrawFrameAsSprite` puts one given sprite in every
  slot (damage digits); the other functions skip the slot.
- **Scale**: `SNAFRAME_Create` stores `scale * 10` in a byte, so file values above 25 wrap (26 becomes 4 %).
  `FRAMELAYER_Draw`, used for characters that face their normal way, ignores the scale.
- **Filter** (`SNASYS_ApplyFrameFilter`): bit 1 = multiply, bit 2 = add, bit 3 = screen, bit 4 = hard light, bit 5 =
  colour dodge, bit 6 = overlay. Bits 0 and 7 are ignored.

### 3.7 Animation (`SNAANI_Create`)

```
u8 nkeys; repeat nkeys (8 bytes) { u8 flags; u8 alpha; u16 frame_id (global); s16 x; s16 y }
```

Every key is shown for one game frame; a longer pose repeats its key. `alpha` is the opacity of the whole frame in
percent. `flags` bit 6 mirrors the frame, but only the `CHAR_*` drawing code reads it. Bit 7 also occurs in the data
(40 keys) and no reader is known.

### 3.8 Mani (`MANI_Create`): multi-track layouts, used by the UI pack

```
u8 ntracks; repeat ntracks { u8 nkeys; repeat nkeys (11 bytes) {
  u8 a (0); u16 b (0); u8 alpha (100); u8 d (10); u16 id; s16 x; s16 y } }
```

The original calls the tracks "scenes" and the keys "layers". `SNASYS_DrawMani` draws all layers of one scene in
order: an `id` below the pack's sprite count is a sprite or FIG, anything else a frame drawn at `alpha`. `a`, `b` and
`d` are never read and are 0, 0 and 10 in all 268 layers (`d` is probably a scale like that of frames).

### 3.9 List (category 5)

```
u16 n; u16 id[n]
```

No SNASYS group is created for this category, and its consumer is unknown. In `i_item` the lists hold sprite ids.

## 4. `game.dat`: EXCELDATA table directory (*implemented: split into raw tables*)

Used by `EXCELDATA_LoadGameData` and the `*BASE_pData / *_nRecordCount / *_nRecordSize` globals.

```
+0  u16             ntables (100)
+2  u24[ntables+1]  offsets relative to base = 2 + 3*(ntables+1); the last one is the end
table i at base+off[i]:
    u32 record_count
    u16 record_size
    u8  records[record_count * record_size]   fixed-size, packed little-endian fields
```

Field layouts are specific to each table and are only defined by the code that reads them. `EXCELDATA_Create` loads
table N into `<NAME>BASE_pData/_nRecordCount/_nRecordSize` via `EXCELDATA_CreateGameData(N, ...)` (`_nRecordCount` is
a u16, `_nRecordSize` a u8; `pData` points into the loaded file). The table -> global map and every record layout
are in `docs/tables.md` and `src/game/data/tables.h` (e.g. table 62 = `EFFECTINFOBASE`, table 83 = `INSTALLBASE`, the
FILEPACK install list of §2.1). Record fields are often 16-bit ids into `memorytext*.dat`.

## 5. `eventdata.dat`: event script (*implemented: text dump*)

This is a single EXCELDATA table: `u32 count (28598), u16 record_size (10)`, then the records. It is read with
`EXCELDATA_OpenFile`, `EXCELDATA_SeekFileRecord` and `EXCELDATA_ReadFileRecordDirect` from `EVTSYSTEM_LoadEvent`.
An event record in a game.dat table supplies the first command index (`u16 @+3`) and the command count
(`u16 @+5`).

```
+0 u8 opcode, +1 u8 arg, +2 u16 param1, +4 u32 param2, +8 u16 text_id (MEMORYTEXT_GetText)
```

The opcode semantics live in `EVTSYSTEM_*` and are not yet documented.

## 6. `memorytext*.dat`: string tables (*implemented: .txt dump*)

```
+0  u32       count (35812 for the game languages, 1991 for memorytext_e)
+4  u24[count] absolute string offsets
...           NUL-terminated UTF-8 strings
```

String *i* is referenced by 16-bit text ids everywhere (`MEMORYTEXT_GetText`). Strings contain printf formats
(`%d`) and inline colour or control codes. Those are handled in `TEXTCTRL2_GetColorFromCode`; their encoding is
not decoded yet. `memorytext_e.dat` is an internal, non-localised table that includes file names (ids 1584–1805).

## 7. `m<N>.dat`: maps (*implemented: text dump*)

Parsed by `MAP_Load`, `MAP_LoadBase` and `MAP_LoadLayer`. A cell is 16×16 px. All 416 maps parse to exactly
the end of the file with the layout below.

```
+0  u8  0 (ignored)
+1  u8  0 (ignored)
+2  u8  width  (cells)
+3  u8  height (cells)
base layer: width*height cells, row-major, 2 bytes each:
    byte0 bits 4-7 = attribute nibble (collision/terrain; the game ORs 0x40 for certain tile ids)
    byte0 bits 0-2 : byte1 = 11-bit tile id (into i_tile.dat sprites; the game deduplicates them via UTIL_AddUniqueToArray)
    byte0 bit 3    = unused
feature header: u16 feature_count (MAPFEATURESYSTEM_Create), u16 layer_size[4] (MAPFEATURESYSTEM_AddLayer 0..3)
u8 ngroups; repeat {
    u8  group_hdr     bits 4-7 = target layer (0..3), bits 2-3 = sub-layer/stack slot
    u16 nitems; repeat nitems (4 bytes) {
        u8 x, u8 y (cells)
        u8 a: bits 4-7 = kind, bit 3 = flag (direction for NPCs), bits 0-2 = id high bits
        u8 b: id low byte            id = (a&7)<<8 | b
        kind 0 = tile on layer `group_hdr>>4` (id is the tile)
        kind 1 = NPC / item location (MAP_AddNPCItemLocation, CHARSYSTEM_Produce)
        kind 2 = monster generator (GENSYSTEM_Add)
        kind 4 = map feature (MAPFEATURESYSTEM_Add, sprite from i_mapfeature.dat)
        kind 5 = weather emitter (WEATHERSYSTEM_Add)
    }
}
u8 nlinks (game caps at 40); repeat (6 bytes) {
    u8 a, u8 b, u8 c, u8 d   (link area rectangle and direction; exact roles are unverified)
    u16 target  BIG-endian   (destination map/link id)
}
```

Group header values seen: 0x00–0x08, 0x11, 0x23, 0x35–0x37.

Drawing (`src/game/draw/map_draw.c`), back to front: base tiles (attribute bit 2 mirrors the tile); with shadows on,
shadow tiles 1 (target 1, multiplied) and feature layer 1; stack slot 0; shadow tiles 2 (target 2, multiplied); stack
slots 1-4; feature layer 2; then characters, objects and feature layer 0 sorted by y; top tiles (target 3). Item flag
bit 3 mirrors a tile or a feature. Feature layer 3 is not drawn.

Palettes: the list entries of `i_tile.dat` (8) and `i_mapfeature.dat` (9) are colour groups, `u16 n, u16 sprite[n]`.
The map's `MAPCOLORBASE` row names one palette entry per group. For features, groups 0-8 use columns
0, 2, 4, 1, 3, 5, 6, 7, 8.

## 8. `font.fnt`: legacy bitmap font (no wrapper, copied as-is)

This file is 3960 bytes of 12-byte glyph cells, loaded whole by `FONT_Load`:

- bytes 0–2831: 236 cells of Hangul Johab jamo components (`GRP_PutHanChar`, `FONT_ConvertKSToJohab`)
- bytes 2832–3959: 94 ASCII glyphs `0x21`–`0x7E` (`GRP_PutAsciiChar`)

In a cell, byte 0 is unused (possibly a width). Bytes 1–10 are rows, with bit 7 as the leftmost pixel, and a
**cleared** bit means ink. The Android build normally renders text through the Java font wrapper
(`com.com2us.wrapper.font.CFont`), so this font is a fallback.

## 9. PNG and Ogg

The PNGs are standard 8-bit RGBA, mostly 512×512 and 1024×1024 HD UI atlases and portraits. The sub-image rectangles
are tables in `libgame.so`, one per atlas (`IMGSYS_GetLoc`; in the port `src/game/draw/imgsys_tables.inc`), with the
source rectangle and a draw origin. The nine `item_*` atlases have no table there; their users compute the position. Sounds are Ogg Vorbis, and the
BGM and SE ids map to file names through `SOUNDBGMBASE`/`SOUNDSE*` tables (open).

## 10. Open questions

- Bit 7 of the animation key flags.
- Which palette applies to external-palette sprites: tiles use `MAPPALETTE_*` (per map); character sprites get one per
  costume slot from the `CHAR` record (+0x3e0), whose source in game.dat is still open. assetx previews these sprites with the first pack palette that has
  enough colours, so their colours can be wrong.
- Mapping of the 100 game.dat tables to the `*BASE` globals and their record layouts.
- Event opcodes, text colour codes, map attribute bits and link fields.
- FILEPACK flag bit 1 (see §2.1), and the `u32` size column in table 83.
