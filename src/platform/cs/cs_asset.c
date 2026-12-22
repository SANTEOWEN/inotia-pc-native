/* cs_asset.c - CResource replacement: read-only game data lookup for the
 * platform layer (sounds, xml) and the asset file-descriptor helpers.
 *
 * Android resolved "<lang>_r<CC>/game_res/<name>.jpg", "<lang>/game_res/..."
 * and "common/game_res/..." inside the APK (or the same tree on the sdcard).
 * The PC data dir is the extracted tree; tools/assetx writes game_res
 * flattened into the data dir root and gives Ogg files an ".ogg" suffix, so
 * those layouts are tried too. A file in the user dir (<save>/<package>/name,
 * the downloaded-resource override) wins over the data dir. */
#include "cs_internal.h"
#include "platform/vfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *read_host_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *d = n >= 0 ? (unsigned char *)malloc((size_t)n + 1) : NULL;
    if (d && fread(d, 1, (size_t)n, f) != (size_t)n) { free(d); d = NULL; }
    fclose(f);
    if (!d) return NULL;
    d[n] = 0;
    if (size) *size = (size_t)n;
    return d;
}

void *cs_asset_read_packaged(const char *name, size_t *size)
{
    char path[CS_PATH_MAX];
    char lang[16], country[16];
    void *d;

    jGetLanguage(lang, sizeof lang);
    jGetCountry(country, sizeof country);
    char p1[64], p2[64];
    snprintf(p1, sizeof p1, "%s_r%s/game_res/", lang, country);
    snprintf(p2, sizeof p2, "%s/game_res/", lang);
    const char *const order[] = { p1, p2, "", "common/game_res/" };
    static const char *const suffixes[] = { "", ".ogg", ".jpg" };

    for (size_t i = 0; i < sizeof order / sizeof order[0]; i++)
        for (size_t k = 0; k < sizeof suffixes / sizeof suffixes[0]; k++) {
            snprintf(path, sizeof path, "%s%s%s", order[i], name, suffixes[k]);
            if ((d = vfs_read_all(path, size)) != NULL) return d;
        }
    return NULL;
}

/* As above, but a file in the user dir (HubSave downloads, patched resources)
 * wins. Not for CS_knlGetResource: the game unpacks resources into user-dir
 * files of the same name, so the copy being written would hide its source. */
void *cs_asset_read_all(const char *name, size_t *size)
{
    char path[CS_PATH_MAX];
    void *d;

    if (CS_fsResolvePath(name, path, sizeof path) == 0 && (d = read_host_file(path, size)) != NULL)
        return d;
    return cs_asset_read_packaged(name, size);
}

/* 0x00270a58 size 584
 * CResource.getFileDescriptorFromAsset: fills [offset, length] of the asset
 * inside the APK and returns a dup'd descriptor of the APK (0 if not found).
 * With close_after set it only reports the location and returns 0. On PC an
 * asset is a plain file: offset 0, its own length; File::GetFullPathName
 * opens data-dir files by path, so a descriptor is never needed. */
int jGetFileDescriptorFromAsset(const char *name, int32_t out_offset_length[2], int close_after)
{
    char path[CS_PATH_MAX];
    (void)close_after;
    out_offset_length[0] = 0;
    out_offset_length[1] = 0;
    snprintf(path, sizeof path, "%s", name);
    VfsFile *f = vfs_open(path);
    if (!f) return 0;
    out_offset_length[1] = (int32_t)vfs_size(f);
    vfs_close(f);
    return 0;
}

/* 0x00270d7c size 28 */
intptr_t jGetFileDescriptor(const char *name, int32_t out_offset_length[2])
{
    return jGetFileDescriptorFromAsset(name, out_offset_length, 0);
}

/* 0x00270ca0 size 140 */
void jCloseFileDescriptor(const char *name) { (void)name; }
/* 0x00270d2c size 80 */
void jCloseFileDescriptorAll(void) {}
