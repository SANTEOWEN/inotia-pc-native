/* trialicon.c - see trialart.h. */
#include <stddef.h>
#include <string.h>

#include "game/core/spr.h"
#include "game/event/trialart.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"

#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define CELL_SIZE    64
#define CELL_PITCH   67
#define CELL_MARGIN  2
#define COLUMNS      3
_Static_assert(CELL_MARGIN + COLUMNS * CELL_PITCH <= TEXTURE_SIZE && TRIALICON_COUNT <= COLUMNS * COLUMNS, "sheet");

/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[2][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[2];

static void trialicon_Paint(int nIcon, int bGrey)
{
    const int nLeft = CELL_MARGIN + nIcon % COLUMNS * CELL_PITCH, nTop = CELL_MARGIN + nIcon / COLUMNS * CELL_PITCH;

    for (int y = 0; y < CELL_SIZE; y++) {
        for (int x = 0; x < CELL_SIZE; x++) {
            const int nColor = TRIALART_aIcon[nIcon][y * TRIALART_SIZE / CELL_SIZE][x * TRIALART_SIZE / CELL_SIZE];
            const uint8_t *pColor = TRIALART_aColor[nColor];
            uint8_t *pTo = s_aPixel[bGrey][nTop + y][nLeft + x];
            const int nGrey = (pColor[0] * 3 + pColor[1] * 5 + pColor[2] * 2) / 16;

            for (int i = 0; i < 3; i++) {
                pTo[i] = (uint8_t)(bGrey ? nGrey + 12 : pColor[i]);
            }
            pTo[3] = nColor != 0 ? 255 : 0;
        }
    }
}

void TRIALICON_Draw(int nIcon, int x, int y, int nAlign, int nAlpha, int bGrey)
{
    static int s_bTried;

    if (!s_bTried) {
        s_bTried = 1;
        for (int i = 0; i < 2 * TRIALICON_COUNT; i++) {
            trialicon_Paint(i / 2, i % 2);
        }
        for (int i = 0; i < 2; i++) {
            s_apTexture[i] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[i]);
        }
    }
    if (s_apTexture[bGrey != 0] != NULL && nIcon >= 0 && nIcon < TRIALICON_COUNT) {
        GRPX_DrawPartEx(s_apTexture[bGrey != 0], x, y, CELL_MARGIN + nIcon % COLUMNS * CELL_PITCH,
                        CELL_MARGIN + nIcon / COLUMNS * CELL_PITCH, CELL_SIZE, CELL_SIZE, 0, 0, nAlign, 1, nAlpha);
    }
}

SPR *TRIALICON_GetDropSprite(int nDrop)
{
    static uint16_t s_aPalette[TRIALART_COLORS];
    static uint8_t s_aDrop[TRIALART_DROPS][TRIALART_DROP * TRIALART_DROP];
    static SPR s_aSpr[TRIALART_DROPS];

    if (GRP_nBPP != 2 || nDrop < 0 || nDrop >= TRIALART_DROPS) {
        return NULL;
    }
    if (s_aSpr[0].pPixels == NULL) {
        for (int i = 1; i < TRIALART_COLORS; i++) {
            s_aPalette[i] =
                (uint16_t)GRP_procGetPixelFromRGB(TRIALART_aColor[i][0], TRIALART_aColor[i][1], TRIALART_aColor[i][2]);
        }
        memcpy(s_aDrop, TRIALART_aDrop, sizeof s_aDrop);
        for (int i = 0; i < TRIALART_DROPS; i++) {
            s_aSpr[i] = (SPR){TRIALART_DROP, TRIALART_DROP, TRIALART_DROP / 2 - 1, TRIALART_DROP / 2 - 1,
                              SPR_FLAG_PALETTED | SPR_FLAG_TRANSPARENT, 0, 0, 0, s_aPalette, s_aPalette, s_aDrop[i]};
        }
    }
    return &s_aSpr[nDrop];
}
