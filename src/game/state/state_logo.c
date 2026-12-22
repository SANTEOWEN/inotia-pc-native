/* STATE_GRADE (the Korean age rating, not entered any more) and STATE_LOGO
 * (the company logo, 60 frames with a fade in and out). */
#include "game/state/state.h"

#include <stddef.h>

#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/state_extern.h"

#define GRADE_FRAMES 60
#define LOGO_FRAMES 60
#define LOGO_FADE_FRAMES 15
#define LOGO_WIDTH 380
#define LOGO_HEIGHT 60

static int GRADE_nFrameCount;      /* 0x306028 */
static SGL_Texture *p_LOGOtex;     /* 0x306038 */
static int64_t s_nLogoFrame;       /* 0x306040 */
static unsigned char s_bLogoDone;  /* 0x306048 */

/* 0x20a7e4 size 84 */
void STATE_EnterGrade(void)
{
    int nFrame = 0x2c9;
    int x = GRP_nDisplayW > 400 ? (GRP_nDisplayW - 400) >> 1 : 0;

    if (GRP_nDisplayW <= 240)
        nFrame = 0x2c8;
    else if (GRP_nDisplayW <= 320)
        nFrame = 0x2ca;
    SNASYS_DrawFrame(8, nFrame, x, 0, 0, 100);
    GRP_SaveLCD();
}

/* 0x20a838 size 4: empty */
void STATE_ExitGrade(void)
{
}

/* 0x20a83c size 60 */
void STATE_ProcessGrade(void)
{
    GRP_RestoreLCD();
    if (GRADE_nFrameCount++ >= GRADE_FRAMES)
        STATE_Set(STATE_LOGO);
    GRPX_Start();
    GRPX_End();
}

/* 0x20a878 size 4: empty */
void STATE_PressKeyGrade(int nKey)
{
    (void)nKey;
}

/* 0x20ab0c size 60 */
void STATE_EnterLogo(void)
{
    SGL_SetLetterboxBarWhite(1);
    p_LOGOtex = GRPX_LoadImage("Default.png");
    s_nLogoFrame = -1;
}

/* 0x20ab48 size 8 */
void STATE_ExitLogo(void)
{
    SGL_SetLetterboxBarWhite(0);
}

/* 0x20ab50 size 368 */
void STATE_ProcessLogo(void)
{
    if (s_nLogoFrame > LOGO_FRAMES - 2 && !s_bLogoDone) {
        s_bLogoDone = 1;
        s_nLogoFrame = -1;
        GRPX_UnLoadImage(p_LOGOtex);
        STATE_Set(STATE_INIT);
        return;
    }
    s_nLogoFrame++;
    GRP_Clear(255, 255, 255);
    GRPX_Start();
    if (!s_bLogoDone)
        GRPX_Draw(p_LOGOtex, (SGL_GetScreenWidth() - LOGO_WIDTH) >> 1,
                  (SGL_GetScreenHeight() - LOGO_HEIGHT) >> 1, 1);
    if (s_nLogoFrame < LOGO_FADE_FRAMES)
        GRPX_FillRectAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0xffffffffu,
                           (unsigned)(100 - s_nLogoFrame * 100 / LOGO_FADE_FRAMES));
    /* from 46, one frame later than the 15 frames of the formula */
    if (s_nLogoFrame > LOGO_FRAMES - LOGO_FADE_FRAMES && s_nLogoFrame < LOGO_FRAMES)
        GRPX_FillRectAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0xffffffffu,
                           (unsigned)((s_nLogoFrame - (LOGO_FRAMES - LOGO_FADE_FRAMES)) * 100 /
                                      LOGO_FADE_FRAMES));
    GRPX_End();
}

/* 0x20acc0 size 4: empty */
void STATE_PressKeyLogo(int nKey)
{
    (void)nKey;
}
