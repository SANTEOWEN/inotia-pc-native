/* fairyicon.c - see fairyicon.h. */
#include "game/menu/fairyicon.h"

#include <stdint.h>
#include <string.h>

#include "game/char/fairy.h"
#include "game/char/fairyart.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "platform/platform.h"

#define ZOOM         4   /* pixels of the texture for one of the picture, so that they stay sharp */
#define PICTURE_SIZE (FAIRYART_SIZE * ZOOM)
#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */
#define COLUMNS      (TEXTURE_SIZE / PICTURE_SIZE)
#define FRAME_RATE   8   /* pictures in a second */

/* The textures take their pixels from here again after a pause */
static uint8_t s_aPixel[FAIRY_COUNT][TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_apTexture[FAIRY_COUNT];

static void fairyicon_Paint(int nFairy)
{
    for (int nFrame = 0; nFrame < FAIRYART_FRAMES; nFrame++) {
        const FAIRYPICTURE *pPicture = FAIRYART_Get(nFairy, nFrame);
        const int nLeft = nFrame % COLUMNS * PICTURE_SIZE, nTop = nFrame / COLUMNS * PICTURE_SIZE;

        for (int y = 0; y < PICTURE_SIZE; y++) {
            for (int x = 0; x < PICTURE_SIZE; x++) {
                memcpy(s_aPixel[nFairy][nTop + y][nLeft + x], (*pPicture)[y / ZOOM][x / ZOOM], 4);
            }
        }
    }
}

void FAIRYICON_Draw(int nFairy, int nMidX, int nMidY, int nSize, int nAlpha)
{
    const int nFrame = (int)(plat_time() * FRAME_RATE) % FAIRYART_FRAMES;
    const intptr_t nOld = GRPX_Scale;

    if (nFairy < 0 || nFairy >= FAIRY_COUNT) {
        return;
    }
    if (s_apTexture[nFairy] == NULL) {
        fairyicon_Paint(nFairy);
        s_apTexture[nFairy] = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel[nFairy]);
    }
    GRPX_Scale = (nSize * 100 + PICTURE_SIZE / 2) / PICTURE_SIZE;
    GRPX_DrawPartEx(s_apTexture[nFairy], nMidX - nSize / 2, nMidY - nSize / 2, nFrame % COLUMNS * PICTURE_SIZE,
                    nFrame / COLUMNS * PICTURE_SIZE, PICTURE_SIZE, PICTURE_SIZE, 0, 0, GRPX_ALIGN_LEFT, 1, nAlpha);
    GRPX_Scale = nOld;
}
