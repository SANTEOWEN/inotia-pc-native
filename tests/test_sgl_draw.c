/* test_sgl_draw.c - renderer smoke test: the SGL device on the GLES1 shim,
 * GRP software drawing into the SGL frame buffer (rectangles, an alpha
 * filter, lines, bitmap-font text), a PNG texture loaded through
 * SGL_CreateTexture, and GRPX alpha fills on top.
 *
 *   test_sgl_draw --data DIR --frames 3 --screenshot out.png
 *
 * Exits 77 (skipped) when DIR has no UI_003.png. */
#include "game/core/mem.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sgl/sgl_extern.h"
#include "platform/platform.h"
#include "platform/vfs.h"
#include "test_platform.h"

#include <stdio.h>
#include <stdlib.h>

static SGL_Texture *s_pTexture;

static int Scene_Init(void *user)
{
    size_t size;
    int w, h;
    (void)user;

    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    if (!GRP_Initialize()) {
        fprintf(stderr, "GRP_Initialize failed\n");
        return -1;
    }
    FONT_pFontData = (unsigned char *)vfs_read_all("font.fnt", &size);
    s_pTexture = SGL_CreateTexture("UI_003.png");
    if (s_pTexture == NULL) {
        fprintf(stderr, "SGL_CreateTexture(UI_003.png) failed\n");
        return -1;
    }
    return 0;
}

static void Scene_Update(void *user, double dt)
{
    int y;
    (void)user;
    (void)dt;

    /* software frame buffer */
    GRP_Clear(24, 32, 64);
    GRP_nColor = GRP_procGetPixelFromRGB(220, 40, 40);
    GRP_FillRect(20, 20, 160, 100);
    GRP_AddAlpha(50);
    GRP_nColor = GRP_procGetPixelFromRGB(40, 220, 40);
    GRP_FillRect(100, 60, 160, 100);
    GRP_RemoveFilter();
    GRP_nColor = GRP_procGetPixelFromRGB(255, 255, 0);
    for (y = 0; y < 5; y++)
        GRP_DrawLine(300, 20 + y * 10, 460, 120 - y * 20);
    GRP_DrawRect(290, 10, 180, 120);
    GRP_nColor = GRP_procGetPixelFromRGB(255, 255, 255);
    if (FONT_pFontData != NULL)
        GRP_DrawString("\xc0\xcc\xb3\xeb\xc6\xbc\xbe\xc6 4 Hello", 20, 140, GRP_ALIGN_LEFT);
    SGL_FrameBufferToScreen();

    /* SGL sprites (alpha is a transparency percentage) and fills in screen space */
    GRPX_DrawPartEx(s_pTexture, 560, 100, 0, 0, 256, 256, 0, 0, GRPX_ALIGN_LEFT, SGL_DRAW_NORMAL, 0);
    SGL_DrawTexture(s_pTexture, 830, 300, SGL_DRAW_NORMAL);
    GRPX_FillRectRGBAlpha(40, 420, 400, 120, 0, 128, 255, 50);
    SGL_Flush();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = { 0 };
    char path[1024];

    plat_config_defaults(&cfg);
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(path, sizeof(path), "%s/UI_003.png", cfg.data_dir);
    {
        FILE *f = fopen(path, "rb");
        if (f == NULL) {
            printf("skipped: %s not found\n", path);
            return 77;
        }
        fclose(f);
    }
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_sgl_draw";
    app.init = Scene_Init;
    app.update = Scene_Update;
    return plat_run(&app, &cfg);
}
