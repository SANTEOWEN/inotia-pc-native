/* formats.h -- splitters for the decoded payload formats. */
#ifndef ASSETX_FORMATS_H
#define ASSETX_FORMATS_H

#include "util.h"

/* i_*.dat "SNA" sprite/animation packs. outdir is the directory to fill. */
int pack_split(const uint8_t *data, size_t size, const char *outdir, const char *name);

/* memorytext*.dat -> UTF-8 text, one "index<TAB>string" per line. */
int memorytext_dump(const uint8_t *data, size_t size, const char *outpath);

/* game.dat: u16 table count + table directory of EXCELDATA tables. */
int gamedata_split(const uint8_t *data, size_t size, const char *outdir);

/* eventdata.dat: a single EXCELDATA table of 10-byte event commands. */
int eventdata_dump(const uint8_t *data, size_t size, const char *outpath);

/* m<N>.dat map files -> text summary. */
int map_dump(const uint8_t *data, size_t size, const char *outpath);

#endif
