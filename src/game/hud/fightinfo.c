/* fightinfo.c - FIGHTINFO_*: see fightinfo.h. Everything is drawn in the pixels of
 * the screen, not in those of the map, so that the numbers are sharp. */
#include "game/hud/fightinfo.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/draw/map_draw.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/ui/ui.h"

#define TARGET_WIDTH  104 /* wider if the numbers need it */
#define TARGET_HEIGHT 24
#define OTHER_WIDTH   64
#define OTHER_HEIGHT  8
#define HEAD_SPACE    15 /* pixels of the map between the face and the bar */

#define GAIN_COUNT  8
#define GAIN_FRAMES 26
#define GAIN_FADE   8
#define GAIN_POP    4 /* frames in large letters */
#define GAIN_START  34 /* above the life bar */
#define GAIN_RISE   76

typedef struct EXPGAIN {
    int nExperience; /* 0: free */
    int nFrame;
    int nX, nY;      /* on the map */
} EXPGAIN;

static EXPGAIN s_aGain[GAIN_COUNT];

/* ---- text ----------------------------------------------------------------------- */

static void FIGHTINFO_DrawOutlined(const char *szText, int x, int y, int nFont, int r, int g, int b)
{
    static const int8_t aOffset[8][2] = { { -1, 0 }, { 1, 0 },  { 0, -1 }, { 0, 1 },
                                          { -1, 1 }, { 1, -1 }, { 1, 1 },  { 1, 2 } };

    GRPX_SetFontColorFromRGB(0, 0, 0);
    for (int i = 0; i < 8; i++)
        GRPX_DrawStringWithFont(szText, x + aOffset[i][0], y + aOffset[i][1], GRPX_ALIGN_CENTER, nFont);
    GRPX_SetFontColorFromRGB(r, g, b);
    GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_CENTER, nFont);
}

/* ---- life bars --------------------------------------------------------------------- */

/* x, y: the upper left corner */
static void FIGHTINFO_DrawBar(int64_t nLife, int64_t nMax, int x, int y, int w, int h)
{
    const int nInner = w - 4;
    int nFill;

    if (nMax <= 0)
        return;
    nLife = nLife < 0 ? 0 : nLife > nMax ? nMax : nLife;
    nFill = (int)(nInner * nLife / nMax);
    if (nFill < 1 && nLife > 0)
        nFill = 1;
    GRPX_FillRectRGBAlpha(x, y, w, h, 0, 0, 0, 100);
    if (h >= TARGET_HEIGHT) { /* a thin frame in the colour of the other panels */
        GRPX_FillRectRGBAlpha(x - 1, y - 1, w + 2, h + 2, 0x7d, 0x6a, 0x46, 100);
        GRPX_FillRectRGBAlpha(x, y, w, h, 0, 0, 0, 100);
    }
    GRPX_FillRectRGBAlpha(x + 2, y + 2, nInner, h - 4, 0x45, 0x14, 0x12, 100);
    if (nFill <= 0)
        return;
    GRPX_FillRectRGBAlpha(x + 2, y + 2, nFill, h - 4, 0xb4, 0x1f, 0x18, 100);
    GRPX_FillRectRGBAlpha(x + 2, y + 2, nFill, (h - 4) / 2, 0xdc, 0x40, 0x30, 100); /* light from above */
}

void FIGHTINFO_DrawLifeBar(int64_t nLife, int64_t nMax, int nCenterX, int y, int nMinWidth)
{
    char szText[48];
    int nWidth;

    snprintf(szText, sizeof szText, "%" PRId64 "/%" PRId64, nLife < 0 ? 0 : nLife, nMax);
    nWidth = GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 0) + 16;
    nWidth = nWidth < nMinWidth ? nMinWidth : nWidth;
    FIGHTINFO_DrawBar(nLife, nMax, nCenterX - nWidth / 2, y, nWidth, TARGET_HEIGHT);
    FIGHTINFO_DrawOutlined(szText, nCenterX, y + (TARGET_HEIGHT - (int)GRPX_GetFontHeight(0)) / 2, 0, 0xff, 0xff,
                           0xff);
}

static void FIGHTINFO_DrawLife(CHAR *pChar, int bTarget)
{
    const int nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    int nFaceX = 0, nFaceY = 0;
    int x, y;

    if (nMax <= 0)
        return;
    CHAR_GetFaceOffset(pChar, &nFaceX, &nFaceY);
    x = MAP_SCREEN_X(pChar->nX);
    y = MAP_SCREEN_Y(pChar->nY) - nFaceY - HEAD_SPACE;
    Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
    if (x < -OTHER_WIDTH || x > SGL_GetScreenWidth() + OTHER_WIDTH || y < 0 ||
        y > SGL_GetScreenHeight() + TARGET_HEIGHT)
        return;
    if (bTarget)
        FIGHTINFO_DrawLifeBar(pChar->nLife, nMax, x, y - TARGET_HEIGHT, TARGET_WIDTH);
    else
        FIGHTINFO_DrawBar(pChar->nLife, nMax, x - OTHER_WIDTH / 2, y - OTHER_HEIGHT, OTHER_WIDTH, OTHER_HEIGHT);
}

/* The target has the large bar, other enemies that are hurt a small one */
static void FIGHTINFO_DrawLives(void)
{
    const CHAR *pPlayer = PLAYER_pActivePlayer;

    if (pPlayer == NULL)
        return;
    for (int nPass = 0; nPass < 2; nPass++) { /* the target last, over the others */
        for (CHAR *pChar = CHARSYSTEM_pPool; pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE; pChar++) {
            if (pChar->nState != CHAR_STATE_NORMAL || pChar->nLife <= 0 || pChar->nTeam == pPlayer->nTeam ||
                (pChar == pPlayer->pTarget) != nPass)
                continue;
            if (nPass || (pChar->nType == CHAR_TYPE_MONSTER && pChar->nLife < CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP)))
                FIGHTINFO_DrawLife(pChar, nPass);
        }
    }
}

/* ---- experience ----------------------------------------------------------------------- */

void FIGHTINFO_Reset(void)
{
    memset(s_aGain, 0, sizeof s_aGain);
}

void FIGHTINFO_AddExperience(CHAR *pDead, int nExperience)
{
    EXPGAIN *pGain = &s_aGain[0];
    int nFaceX = 0, nFaceY = 0;

    if (nExperience <= 0)
        return;
    for (int i = 0; i < GAIN_COUNT; i++) { /* a free one, or the oldest */
        if (s_aGain[i].nExperience == 0) {
            pGain = &s_aGain[i];
            break;
        }
        if (s_aGain[i].nFrame > pGain->nFrame)
            pGain = &s_aGain[i];
    }
    CHAR_GetFaceOffset(pDead, &nFaceX, &nFaceY);
    pGain->nExperience = nExperience;
    pGain->nFrame = 0;
    pGain->nX = pDead->nX;
    pGain->nY = pDead->nY - nFaceY;
}

void FIGHTINFO_Process(void)
{
    for (int i = 0; i < GAIN_COUNT; i++) {
        if (s_aGain[i].nExperience != 0 && ++s_aGain[i].nFrame >= GAIN_FRAMES)
            s_aGain[i].nExperience = 0;
    }
}

/* It pops up large, rises fast, slows down and fades away */
static void FIGHTINFO_DrawGain(const EXPGAIN *pGain)
{
    const int nLeft = GAIN_FRAMES - pGain->nFrame;
    const int nRise = GAIN_RISE - GAIN_RISE * nLeft * nLeft / (GAIN_FRAMES * GAIN_FRAMES);
    const int nFont = pGain->nFrame < GAIN_POP ? 2 : 3;
    char szText[32];
    int x = MAP_SCREEN_X(pGain->nX);
    int y = MAP_SCREEN_Y(pGain->nY);

    Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
    snprintf(szText, sizeof szText, "+%d XP", pGain->nExperience);
    if (nLeft < GAIN_FADE)
        GRPX_SetFontAlpha(nLeft * 100 / GAIN_FADE);
    FIGHTINFO_DrawOutlined(szText, x, y - GAIN_START - nRise - (int)GRPX_GetFontHeight(nFont) / 2, nFont, 0x74, 0xe6,
                           0xff);
    GRPX_SetFontAlpha(100);
}

void FIGHTINFO_Draw(void)
{
    FIGHTINFO_DrawLives();
    for (int i = 0; i < GAIN_COUNT; i++) {
        if (s_aGain[i].nExperience != 0)
            FIGHTINFO_DrawGain(&s_aGain[i]);
    }
}
