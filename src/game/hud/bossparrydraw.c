/* bossparrydraw.c - PORT: the warning above a boss, what a parry has brought, and the button for it
 * (see bossparry.h). In the pixels of the screen, as FIGHTINFO. */
#include "game/hud/bossparrydraw.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/bossparry.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/draw/imgsys.h"
#include "game/draw/map_draw.h"
#include "game/hud/hud.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/ui/ui.h"

#define ICON       46
#define ICON_FULL  75 /* in the picture */
#define RING_MORE  70 /* so much wider is the ring when it begins */
#define MARGIN     8
#define TARGET_H   118 /* the name, life bar and stars of the target, in the middle of the upper edge */
#define TARGET_W   220
#define NAME_W     120 /* of the name of a blow, right of its icon */
#define FPS        15

#define COLOR_PARRY 0xffd23c /* gold: this one can be parried */
#define COLOR_DODGE 0xf0432c /* red: it cannot */

/* The shield of the parry, drawn with Codixel */
#define SHIELD_W     17
#define SHIELD_H     19
#define SHIELD_ZOOM  10  /* pixels of the texture for one of the picture, so that they stay sharp */
#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */

static const char s_aShield[SHIELD_H][SHIELD_W + 1] = {
    ".......kkk.......",
    ".....kkWWWkk.....",
    "..kkkWW244WWkkk..",
    ".kwwW2224444WWWk.",
    "kw2222224444444Wk",
    "kg2222224444554wk",
    "kd2222224444454wk",
    "kd2222224444454wk",
    "kd1222224444443Gk",
    "kd1122224444433Gk",
    "kd1112224444333Gk",
    ".kd11122444333Gk.",
    ".kd11112343333Gk.",
    "..kd111133333Gk..",
    "...kd1113333Gk...",
    "....kd11333Gk....",
    ".....kd133Gk.....",
    "......kdgGk......",
    ".......kkk.......",
};
static const struct {
    char    c;
    uint8_t nR, nG, nB;
} s_aShieldColor[] = {
    {'1', 54, 92, 178},
    {'2', 82, 128, 216},
    {'3', 116, 172, 246},
    {'4', 150, 204, 255},
    {'5', 222, 242, 255},
    {'k', 24, 18, 30},
    {'d', 96, 72, 78},
    {'g', 164, 122, 78},
    {'G', 214, 178, 112},
    {'w', 250, 228, 176},
    {'W', 255, 252, 240},
};
/* The texture takes its pixels from here again after a pause */
static uint8_t s_aShieldPixel[TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_pShield;

static const struct {
    int16_t     nImage, nLoc;
    unsigned    nColor;
    const char *szName;
} s_aBlow[BOSSBLOW_COUNT] = {
    [BOSSBLOW_STUN] = {-1, 0, COLOR_PARRY, "Parry!"}, /* the shield */
    [BOSSBLOW_BURN] = {IMGSYS_UI_ICONSKILL75_004, 0, COLOR_DODGE, "Burn"},
    [BOSSBLOW_POISON] = {IMGSYS_UI_ICONSKILL75_001, 26, COLOR_DODGE, "Poison"},
};

static void DrawDisc(int x, int y, int nSize, unsigned nColor, int nAlpha)
{
    UI_FillSmoothRect(x - nSize / 2, y - nSize / 2, nSize, nSize, nSize / 2, nSize, nColor, nColor, nAlpha);
}

static void DrawIcon(int nImage, int nLoc, int x, int y, int nSize)
{
    const GRPX_ZOOM zoom = {x, y, nSize * 100 / ICON_FULL};

    GRPX_SetZoom(zoom);
    MENU_DrawLoc(nImage, nLoc, x, y, GRPX_ALIGN_CENTER, 1);
    GRPX_SetZoom(GRPX_ZOOM_NONE);
}

/* nPixel: the size of one of its pixels */
static void DrawShield(int x, int y, int nPixel)
{
    const intptr_t nOld = GRPX_Scale;

    if (s_pShield == NULL) {
        for (int i = 0; i < SHIELD_H * SHIELD_ZOOM; i++) {
            for (int j = 0; j < SHIELD_W * SHIELD_ZOOM; j++) {
                for (size_t k = 0; k < sizeof s_aShieldColor / sizeof s_aShieldColor[0]; k++) {
                    if (s_aShieldColor[k].c == s_aShield[i / SHIELD_ZOOM][j / SHIELD_ZOOM]) {
                        memcpy(s_aShieldPixel[i][j], &s_aShieldColor[k].nR, 3);
                        s_aShieldPixel[i][j][3] = 255;
                    }
                }
            }
        }
        s_pShield = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aShieldPixel);
    }
    GRPX_Scale = nPixel * 100 / SHIELD_ZOOM;
    GRPX_DrawPartEx(s_pShield, x - SHIELD_W * nPixel / 2, y - SHIELD_H * nPixel / 2, 0, 0, SHIELD_W * SHIELD_ZOOM,
                    SHIELD_H * SHIELD_ZOOM, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_Scale = nOld;
}

/* y: the upper edge */
static void DrawText(const char *szText, int x, int y, int nAlign, int nFont, unsigned nRGB)
{
    static const int8_t s_aOffset[6][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {1, 1}, {1, 2}};

    GRPX_SetFontColorFromRGB(0, 0, 0);
    for (int i = 0; i < 6; i++)
        GRPX_DrawStringWithFont(szText, x + s_aOffset[i][0], y + s_aOffset[i][1], nAlign, nFont);
    GRPX_SetFontColorFromRGB((int)(nRGB >> 16), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
    GRPX_DrawStringWithFont(szText, x, y, nAlign, nFont);
}

/* A warning at this place is below what is drawn of the target */
static int IsBehindTarget(int x, int y)
{
    const int nLeft = (SGL_GetScreenWidth() - TARGET_W) / 2;

    return PLAYER_pActivePlayer != NULL && PLAYER_pActivePlayer->pTarget != NULL && y < TARGET_H + ICON / 2 &&
           x + ICON / 2 + NAME_W > nLeft && x - ICON / 2 < nLeft + TARGET_W;
}

/* The ring closes on the icon; when they meet, the blow lands */
static void DrawWarning(const BOSSPARRY *p, int x, int y)
{
    const int nRing = ICON + 6 + RING_MORE * p->nWarn / BOSSPARRY_WARN;
    const unsigned nColor = s_aBlow[p->nBlow].nColor;

    DrawDisc(x, y, nRing, nColor, 40);
    DrawDisc(x, y, ICON + 6, nColor, 100);
    if (p->nBlow == BOSSBLOW_STUN) {
        DrawDisc(x, y, ICON, 0x2a1c06, 100);
        DrawShield(x, y, 2);
    } else {
        DrawIcon(s_aBlow[p->nBlow].nImage, s_aBlow[p->nBlow].nLoc, x, y, ICON);
    }
    DrawText(s_aBlow[p->nBlow].szName, x + ICON / 2 + 10, y - (int)GRPX_GetFontHeight(1) / 2, GRPX_ALIGN_LEFT, 1,
             nColor);
}

static void DrawOpen(const BOSSPARRY *p, int x, int y)
{
    const int w = 84, nFill = w * p->nOpen / BOSSPARRY_OPEN;

    if (p->nParried < 9)
        DrawText("Parried!", x, y - 20, GRPX_ALIGN_CENTER, p->nParried < 4 ? 2 : 3, COLOR_PARRY);
    else
        DrawText("Off guard!", x, y - 14, GRPX_ALIGN_CENTER, 1, 0x9fe8ff);
    UI_FillSmoothRect(x - w / 2 - 2, y + 12, w + 4, 10, 5, w + 4, 0x100c08, 0x100c08, 100);
    if (nFill > 2)
        UI_FillSmoothRect(x - w / 2, y + 14, w, 6, 3, nFill, 0xbdf2ff, 0x46a8ff, 100);
}

void BOSSPARRYPORTING_Draw(void)
{
    const CHAR *pHero = PLAYER_pActivePlayer;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pBoss = &CHARSYSTEM_pPool[i];
        const BOSSPARRY *p = BOSSPARRY_Get(pBoss);
        int x, y;

        if (p == NULL)
            continue;
        x = MAP_SCREEN_X(pBoss->nX);
        y = MAP_SCREEN_Y(pBoss->nY) - TRUESIGHT_GetEyeTop(pBoss); /* the eye stays free */
        Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
        y -= ICON / 2 + 8;
        if (IsBehindTarget(x, y)) { /* beside its head, and lower */
            y += ICON;
            if (y < TARGET_H + ICON / 2)
                y = TARGET_H + ICON / 2;
            x += 80;
        } else if (y < ICON / 2 + MARGIN) { /* no room above it: beside its head, away from the middle */
            y = ICON / 2 + MARGIN;
            x += x < SGL_GetScreenWidth() / 2 ? 80 : -170;
        }
        if (p->nOpen > 0)
            DrawOpen(p, x, y);
        else
            DrawWarning(p, x, y);
    }
    if (pHero != NULL && BOSSPARRY_GetMissed() < 12) {
        int x = MAP_SCREEN_X(pHero->nX), y = MAP_SCREEN_Y(pHero->nY);

        Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
        DrawText("Missed parry", x, y + 14 - BOSSPARRY_GetMissed() / 2, GRPX_ALIGN_CENTER, 1, 0xc8c8c8);
    }
}

void BOSSPARRYPORTING_DrawButton(int x, int y, int bLit, int bSample)
{
    const int nCool = bSample ? 0 : BOSSPARRY_GetCoolTime();
    int bNow = 0;
    char szText[16];

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE && !bSample; i++) {
        const BOSSPARRY *p = BOSSPARRY_Get(&CHARSYSTEM_pPool[i]);

        bNow |= p != NULL && p->bWarns && p->nBlow == BOSSBLOW_STUN;
    }
    if (bNow && nCool == 0)
        DrawDisc(x, y, 96, COLOR_PARRY, 60);
    DrawDisc(x, y, 78, bNow && nCool == 0 ? COLOR_PARRY : 0x9c8660, 100);
    DrawDisc(x, y, 72, 0x120e0a, 100);
    if (nCool > 0)
        GRPX_SetOpacity(35);
    DrawShield(x, y, 3);
    if (nCool > 0) {
        GRPX_SetOpacity(100);
        snprintf(szText, sizeof szText, "%d", (nCool + FPS - 1) / FPS);
        DrawText(szText, x, y - (int)GRPX_GetFontHeight(1) / 2, GRPX_ALIGN_CENTER, 1, 0xffffff);
    }
    if (bLit)
        MENU_DrawLoc(IMGSYS_UI_015, 0x11, x, y, GRPX_ALIGN_CENTER, 2);
}
