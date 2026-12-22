/* title_draw.c - title screen drawing: background, clouds, logo, version. */
#include "game/draw/title_draw.h"

#include <stddef.h>

#include "game/draw/imgsys.h"
#include "game/sgl/grpx.h"

/* IMGSYS_UI_TITLEMAIN_01 rectangles */
enum {
    TITLE_LOC_BACKGROUND = 0,
    TITLE_LOC_LOGO       = 1,
    TITLE_LOC_SUB_LEFT   = 2,
    TITLE_LOC_SUB_RIGHT  = 5,
    TITLE_LOC_COPYRIGHT  = 6,
    TITLE_LOC_DOT        = 7,
    TITLE_LOC_DIGIT1     = 8, /* 1 to 9, then 0 */
    TITLE_LOC_DIGIT0     = 17
};

int TITLE_nFrame;

/* A slowly turning cloud whose opacity goes up and down. */
typedef struct TITLE_CLOUD {
    int64_t nAngle;
    int64_t nOpacity;
    uint8_t bBrighter;
} TITLE_CLOUD;

/* What never changes of a cloud. */
typedef struct TITLE_CLOUDINFO {
    int16_t x, y;
    int16_t nLoc;        /* in IMGSYS_UI_TITLEMAIN_02 */
    int16_t nFirstAngle;
    int16_t nFirstOpacity;
    int16_t nStep;       /* opacity change per frame */
    int16_t nMinOpacity;
} TITLE_CLOUDINFO;
#define TITLE_CLOUD_COUNT 6

static const TITLE_CLOUDINFO TITLE_cloudInfo[TITLE_CLOUD_COUNT] = {
    { 237, 133, 1,   0, 60, 2, 60 },
    { 730,  97, 1,  90, 50, 1, 50 },
    { 197, 470, 1,  90, 60, 2, 60 },
    { 750, 473, 1, 180, 30, 1, 30 },
    { 162, 285, 2,   0, 50, 1, 50 },
    { 785, 285, 2, 180, 40, 2, 40 }
};
static TITLE_CLOUD TITLE_cloud[TITLE_CLOUD_COUNT]; /* 0x3061f8..0x30625d */

static void TITLE_DrawPart(int nImage, int nLoc, int x, int y, int nAlign)
{
    const GRPX_PART *pLoc = IMGSYS_GetLoc(nImage, nLoc);

    if (pLoc != NULL) /* PORT: the original crashed when the atlas was missing */
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, pLoc, nAlign, SGL_DRAW_NORMAL, 0);
}

/* 0x0020c828 size 72 */
void DrawBackground_Title(void)
{
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_BACKGROUND, 0, 0, GRPX_ALIGN_LEFT);
}

/* 0x0020c870 size 108 */
void DrawVerNumber_Title(intptr_t nNumber, int x, int y)
{
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01,
                   nNumber != 0 ? TITLE_LOC_DIGIT1 + (int)nNumber - 1 : TITLE_LOC_DIGIT0, x, y,
                   GRPX_ALIGN_LEFT);
}

/* 0x0020c8dc size 1112 */
void DrawClouds_Title(void)
{
    int i;

    if (TITLE_nFrame == 0) {
        for (i = 0; i < TITLE_CLOUD_COUNT; i++) {
            TITLE_cloud[i].nAngle = TITLE_cloudInfo[i].nFirstAngle;
            TITLE_cloud[i].nOpacity = TITLE_cloudInfo[i].nFirstOpacity;
            TITLE_cloud[i].bBrighter = 1;
        }
    }
    for (i = 0; i < TITLE_CLOUD_COUNT; i++) {
        const TITLE_CLOUDINFO *pInfo = &TITLE_cloudInfo[i];
        const GRPX_PART *pLoc = IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_02, pInfo->nLoc);
        TITLE_CLOUD *pCloud = &TITLE_cloud[i];

        pCloud->nAngle = (pCloud->nAngle + 1) % 360;
        pCloud->nOpacity += pCloud->bBrighter ? pInfo->nStep : -pInfo->nStep;
        if (pCloud->nOpacity < pInfo->nMinOpacity || pCloud->nOpacity > 100)
            pCloud->bBrighter = pCloud->nOpacity <= 100;
        GRPX_Rotate = (intptr_t)pCloud->nAngle;
        if (pLoc != NULL)
            GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_TITLEMAIN_02), pInfo->x, pInfo->y, pLoc,
                          GRPX_ALIGN_LEFT, SGL_DRAW_ALPHA, 100 - (int)pCloud->nOpacity);
    }
    GRPX_Rotate = 0;
}

/* 0x0020cd34 size 612
 * The logo in the middle, the copyright line and "1.4.2" at the bottom. */
void DrawTitle_Title(void)
{
    static const struct {
        uint8_t nLoc;
        uint8_t nX;
    } aVersion[] = {
        { TITLE_LOC_DIGIT1,     223 }, /* 1 */
        { TITLE_LOC_DOT,        233 },
        { TITLE_LOC_DIGIT1 + 3, 237 }, /* 4 */
        { TITLE_LOC_DOT,        247 },
        { TITLE_LOC_DIGIT1 + 1, 251 }  /* 2 */
    };
    int nMiddleX = SGL_GetScreenWidth() / 2;
    int nMiddleY = SGL_GetScreenHeight() / 2;
    const GRPX_PART *pLogo = IMGSYS_GetLoc(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_LOGO);
    int x, y;
    unsigned i;

    if (pLogo == NULL) /* PORT: see TITLE_DrawPart */
        return;
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_LOGO, nMiddleX - 1, nMiddleY - 100,
                   GRPX_ALIGN_CENTER);
    x = nMiddleX - 14;
    y = nMiddleY + pLogo->nHeight / 2 - 99;
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_SUB_LEFT, x, y, GRPX_ALIGN_RIGHT);
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_SUB_RIGHT, x, y, GRPX_ALIGN_LEFT);

    x = (SGL_GetScreenWidth() - 261) / 2;
    y = SGL_GetScreenHeight() - 25;
    TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, TITLE_LOC_COPYRIGHT, x, y, GRPX_ALIGN_LEFT);
    for (i = 0; i < sizeof(aVersion) / sizeof(aVersion[0]); i++)
        TITLE_DrawPart(IMGSYS_UI_TITLEMAIN_01, aVersion[i].nLoc, x + aVersion[i].nX, y,
                       GRPX_ALIGN_LEFT);
}
