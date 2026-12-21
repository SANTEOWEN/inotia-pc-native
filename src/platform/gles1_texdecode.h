/* gles1_texdecode.h - software decoders for GLES1-era compressed textures. */
#ifndef INOTIA_GLES1_TEXDECODE_H
#define INOTIA_GLES1_TEXDECODE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Decode mip level `level` of an OES_compressed_paletted_texture blob
 * (format GL_PALETTE{4,8}_*_OES, base size w x h) to RGBA8.
 * `out` must hold max(w>>level,1) * max(h>>level,1) * 4 bytes.
 * Returns 0 on success, -1 on bad format / truncated data. */
int texdecode_paletted(unsigned format, const void *data, int data_size,
                       int w, int h, int level, unsigned char *out);

/* Decode an ETC1 image (w x h, blocks of 4x4, 8 bytes each) to tightly
 * packed RGB8 (w*h*3 bytes). */
void texdecode_etc1(const void *data, int w, int h, unsigned char *out_rgb);

#ifdef __cplusplus
}
#endif
#endif
