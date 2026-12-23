/* evtdraw.c - what an event draws over the scene: colours, dialogs with
 * portraits, texts and the skip button. Also SURFACE, the fade over everything,
 * and the tip boxes. */
#include "game/event/event.h"

#include <stddef.h>

#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/sys/color.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

#define IMAGE_EVENT  0x14
#define IMAGE_DIALOG 0xf

enum { /* locs of IMAGE_EVENT (names invented) */
    LOC_BORDER  = 0, /* the upper and lower edge of a dialog, 240 wide */
    LOC_SKIP_ON = 6,
    LOC_SKIP    = 10
};
#define LOC_NEXT 0x24 /* of IMAGE_DIALOG: the page is all there */

#define DIALOG_COLOR  0xff000000u
#define DIALOG_ALPHA  0x46
#define DIALOG_HEIGHT 0xc6
#define BORDER_WIDTH  0xf0

/* Frames of the sprite pack 8 for the old dialog */
#define OLD_FRAME_CORNER 0xd5
#define OLD_FRAME_LINE   0xd6
#define OLD_FRAME_SKIP   0x8f

#define ALPHA_MAX 100

int SURFACE_nType;
int SURFACE_nParam1;
int SURFACE_nParam2;
int SURFACE_nParam3;

EVENTTIPBOX *EVENTTIPBOX_pPool;
int8_t       EVENTTIPBOX_nUsedInfo;

/* ---- dialogs ----------------------------------------------------------------------- */

/* 0x001ae798 size 108: beside the portrait, which is on the left for the hero */
void EVTSYSTEMPorting_DrawDialogName(CHAR *pChar, int y, int bRight)
{
    const char *szName;

    if (pChar == NULL)
        return;
    szName = CHAR_GetName(pChar);
    GRPX_SetFontColorFromRGB(0x10a, 0xcb, 0x9e); /* more than 255 (sic) */
    GRPX_DrawStringWithFont(szName, bRight ? 0x178 : 0x19, y, GRPX_ALIGN_LEFT, 2);
}

/* The text and, when it is all there, the arrow (inlined, name invented) */
static void evtdraw_DrawText(int x, int y, int nArrowX, int nArrowY)
{
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, x, y);
    if (EVTSYSTEM_TextCtrl.bDone)
        GRPX_DrawPartFlip(IMGSYS_GetGroup(IMAGE_DIALOG), nArrowX, nArrowY, IMGSYS_GetLoc(IMAGE_DIALOG, LOC_NEXT),
                          GRPX_ALIGN_LEFT, 1, 0, 0);
}

static void evtdraw_DrawBox(int nBoxY)
{
    GRPX_FillRectAlpha(0, nBoxY + 1, SGL_GetScreenWidth(), DIALOG_HEIGHT, DIALOG_COLOR, DIALOG_ALPHA);
}

/* 0x001aea18 size 280 */
void EVTSYSTEMPorting_DrawPortraitDialog_Left(CHAR *pChar, int y, int nUnused, int nUnused2, int nBoxY)
{
    const unsigned nPortrait = (unsigned)UIPortrait_GetPortChar(pChar, PORTRAIT_SMALL);
    int nWidth = 0;

    (void)nUnused;
    (void)nUnused2;
    evtdraw_DrawBox(nBoxY);
    if (nPortrait < 0xff) {
        UIPortrait_DrawPortChar(pChar, 0, y, PORTRAIT_SMALL, GRPX_ALIGN_LEFT); /* loads the image */
        nWidth = UIPortrait_GetWidth((int)nPortrait, PORTRAIT_SMALL);
    }
    evtdraw_DrawText(nWidth - 0x87, y - 0x82, SGL_GetScreenWidth() - 6, y - 0x48);
}

/* 0x001aed50 size 284 */
void EVTSYSTEMPorting_DrawPortraitDialog_Right(CHAR *pChar, int y, int nUnused, int nUnused2, int nBoxY)
{
    unsigned nPortrait;

    (void)nUnused;
    (void)nUnused2;
    evtdraw_DrawBox(nBoxY);
    nPortrait = (unsigned)UIPortrait_GetPortChar(pChar, PORTRAIT_SMALL);
    if (nPortrait < 0xff) {
        int nWidth = UIPortrait_GetWidth((int)nPortrait, PORTRAIT_SMALL);

        if (nWidth > 0x1c8)
            nWidth = 0x1c9;
        UIPortrait_DrawPortChar(pChar, SGL_GetScreenWidth() - nWidth, y, PORTRAIT_SMALL, GRPX_ALIGN_LEFT);
    }
    evtdraw_DrawText(0x19, y - 0x82, CalcResolutionWidth() * 2 + 0x24d, y - 0x48);
}

/* 0x001aee6c size 168: without a portrait */
void EVTSYSTEMPorting_DrawPortraitDialog_Middle(int y)
{
    evtdraw_DrawText(0x19, y - 0x78, SGL_GetScreenWidth() - 6, y - 0x48);
}

/* 0x001aefd8 size 208 */
void EVTSYSTEMPorting_DrawTellCenter(void)
{
    const int x = (SGL_GetScreenWidth() - EVTSYSTEM_TextCtrl.nWidth) >> 1;
    const int y = SGL_GetScreenHeight() / 3;
    const int nAlpha = EVTSYSTEM_nSaveParam[0];

    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    if (nAlpha <= 0)
        return;
    if (nAlpha < ALPHA_MAX)
        GRPX_SetFontAlpha(nAlpha);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, x, y);
    if (nAlpha < ALPHA_MAX)
        GRPX_SetFontAlpha(ALPHA_MAX);
}

/* 0x001af264 size 772 */
void EVTSYSTEMPorting_DrawDialog(void)
{
    CHAR *pTeller = EVTSYSTEM_pTeller;
    const int nBottom = SGL_GetScreenHeight();
    const int nPortrait = pTeller == NULL ? -1 : CHARSYSTEM_FindPortrait(pTeller->nType, pTeller->nID);
    const int bHero = pTeller == PLAYER_pMainPlayer;
    SGL_Texture *pImage = IMGSYS_GetGroup(IMAGE_EVENT);
    const GRPX_PART *pBorder = IMGSYS_GetLoc(IMAGE_EVENT, LOC_BORDER);
    const int nBorders = (GetResolutionWidth() + BORDER_WIDTH - 1) / BORDER_WIDTH;
    const int y = nBottom - 0x17;

    if (nPortrait == -1)
        evtdraw_DrawBox(nBottom - 0xdf);
    for (int i = 0; i < nBorders; i++) {
        GRPX_DrawPart(pImage, i * BORDER_WIDTH, nBottom - 0xe6, pBorder, GRPX_ALIGN_LEFT, 1, 0);
        GRPX_DrawPart(pImage, i * BORDER_WIDTH, nBottom - 0x1c, pBorder, GRPX_ALIGN_LEFT, 1, 0);
    }
    if (nPortrait == -1)
        EVTSYSTEMPorting_DrawPortraitDialog_Middle(y);
    else if (bHero)
        EVTSYSTEMPorting_DrawPortraitDialog_Left(pTeller, y, 0, 0, nBottom - 0xdf);
    else
        EVTSYSTEMPorting_DrawPortraitDialog_Right(pTeller, y, 0, 0, nBottom - 0xdf);
    /* the hero without a portrait has the name at the left */
    EVTSYSTEMPorting_DrawDialogName(pTeller, nBottom - 0xce, nPortrait != -1 && bHero);
}

/* 0x001af7b0 size 492 */
void EVTSYSTEMPorting_Draw(void)
{
    const int nWidth = SGL_GetScreenWidth(), nHeight = SGL_GetScreenHeight();

    if (EVTSYSTEM_nDisplayColor != -1)
        GRPX_FillRect(0, 0, nWidth, nHeight,
                      (int)GRPX_GetColorFromGRPWithAlpha((unsigned)EVTSYSTEM_nDisplayColor, EVTSYSTEM_nDisplayAlpha));
    if (EVTSYSTEM_nFillTrans != ALPHA_MAX)
        GRPX_FillRect(0, 0, nWidth, nHeight,
                      (int)GRPX_GetColorFromGRPWithAlpha((unsigned)EVTSYSTEM_nFillColor,
                                                         ALPHA_MAX - EVTSYSTEM_nFillTrans));
    if (EVTSYSTEM_pText != NULL) {
        if (EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL)
            EVTSYSTEMPorting_DrawDialog();
        else if (EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL_ENDING || EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL_CENTER)
            EVTSYSTEMPorting_DrawTellCenter();
    }
    if (!(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_NOSKIP)) {
        MENU_DrawLoc(IMAGE_EVENT, LOC_SKIP, nWidth - 0x92, 0x18, GRPX_ALIGN_LEFT, 1);
        if (MENU_IsPressed(EVENT_GetSkipControl()))
            MENU_DrawLoc(IMAGE_EVENT, LOC_SKIP_ON, nWidth - 0x92, 0x18, GRPX_ALIGN_LEFT, 2);
    }
}

/* ---- the same on the old frame buffer --------------------------------------------------- */

static void evtdraw_SetGrey(void)
{
    GRP_nColor = GRP_procGetPixelFromRGB(0x40, 0x40, 0x40);
}

static void evtdraw_SetLineColor(void)
{
    GRP_nColor = GRP_procGetPixelFromRGB(0x6c, 0x6b, 0x54);
}

/* 0x001ae5b0 size 488 */
void EVTSYSTEM_DrawDialogName(CHAR *pChar, int y, int bRight, int bFace)
{
    const char *szName;
    int nWidth, x;

    if (pChar == NULL)
        return;
    szName = CHAR_GetName(pChar);
    nWidth = FONT_GetStringWidth(szName) + (bFace ? 0x3e : 0x1e);
    x = bRight ? GRP_nDisplayW - nWidth : 0;
    evtdraw_SetGrey();
    GRP_AddFilter(1);
    GRP_FillRect(x, y - 0x12, nWidth, 0x12);
    GRP_RemoveFilter();
    evtdraw_SetLineColor();
    if (bRight) {
        GRP_DrawHLine(x + 1, y - 0x11, GRP_nDisplayW - 1);
        GRP_DrawVLine(x + 1, y - 0x11, y - 1);
    } else {
        GRP_DrawHLine(0, y - 0x11, nWidth - 2);
        GRP_DrawVLine(nWidth - 2, y - 0x11, y - 1);
    }
    if (bFace) {
        GRP_SetClip(x, y - 0x30, x + 0x2b, y - 1);
        CHAR_DrawFace(pChar, x + 0x1a, y - 0xd, NPCINFOBASE_GET(pChar->nID)->nClass == 0);
        GRP_ResetClip();
        x += 0x2f;
    } else {
        x += 0xf;
    }
    GRP_nColor = (uint32_t)COLOR_nValue[0];
    GRP_DrawString(szName, x, y - 0xd, 0);
}

/* 0x001ae804 size 532 */
void EVTSYSTEM_DrawPortraitDialog_Left(int y, int nSprite, int nSprite2)
{
    const int bTouch = TouchInfo_IsSupport();
    const int nSpriteX = bTouch ? 0 : -12;
    const int nSpriteY = y + (bTouch ? 0 : 0x1e) + 0x35;
    const SPR *pCorner, *pLine;
    int x;

    evtdraw_SetGrey();
    GRP_AddFilter(1);
    GRP_FillRect(0, y, 0x3e, 0x33);
    pCorner = SNASYS_GetSprite(8, OLD_FRAME_CORNER);
    SPR_Draw(pCorner, 0x3e, y);
    GRP_RemoveFilter();
    SPR_Draw(SNASYS_GetSprite(3, nSprite), nSpriteX, nSpriteY);
    if (nSprite2 != -1)
        SPR_Draw(SNASYS_GetSprite(3, nSprite2), nSpriteX, nSpriteY);
    x = pCorner->nWidth + 0x3e;
    GRP_AddFilter(1);
    SPR_DrawFlip(pCorner, x - 1, y, 1);
    GRP_FillRect(x, y, GRP_nDisplayW - x, 0x33);
    GRP_RemoveFilter();
    pLine = SNASYS_GetSprite(8, OLD_FRAME_LINE);
    SPR_DrawFlip(pLine, pLine->nWidth - 1, y + 1, 1);
    SPR_DrawFlip(pLine, pLine->nWidth - 1, y + 0x31, 1);
    evtdraw_SetLineColor();
    SPR_Draw(pLine, 0x47, y + 1);
    SPR_Draw(pLine, 0x47, y + 0x31);
    GRP_DrawHLine(pLine->nWidth + 0x48, y + 1, GRP_nDisplayW - 1);
    GRP_DrawHLine(pLine->nWidth + 0x48, y + 0x31, GRP_nDisplayW - 1);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, bTouch ? 0x56 : 0x4c, y + 6);
}

/* 0x001aeb30 size 544 */
void EVTSYSTEM_DrawPortraitDialog_Right(int y, int nSprite, int nSprite2)
{
    const int bTouch = TouchInfo_IsSupport();
    const int nSpriteX = GRP_nDisplayW + (bTouch ? -1 : 0xb);
    const int nSpriteY = y + (bTouch ? 0 : 0x1e) + 0x35;
    const SPR *pCorner, *pLine;
    int x = GRP_nDisplayW - 0x3f;

    evtdraw_SetGrey();
    GRP_AddFilter(1);
    GRP_FillRect(x + 1, y, 0x3e, 0x33);
    pCorner = SNASYS_GetSprite(8, OLD_FRAME_CORNER);
    SPR_DrawFlip(pCorner, x, y, 1);
    GRP_RemoveFilter();
    SPR_DrawFlip(SNASYS_GetSprite(3, nSprite), nSpriteX, nSpriteY, 1);
    if (nSprite2 != -1)
        SPR_DrawFlip(SNASYS_GetSprite(3, nSprite2), nSpriteX, nSpriteY, 1);
    x -= pCorner->nWidth;
    GRP_AddFilter(1);
    SPR_Draw(pCorner, x + 1, y);
    GRP_FillRect(0, y, x + 1, 0x33);
    GRP_RemoveFilter();
    pLine = SNASYS_GetSprite(8, OLD_FRAME_LINE);
    x = GRP_nDisplayW - pLine->nWidth;
    SPR_Draw(pLine, x, y + 1);
    SPR_Draw(pLine, x, y + 0x31);
    x = GRP_nDisplayW - 0x47;
    evtdraw_SetLineColor();
    SPR_DrawFlip(pLine, x, y + 1, 1);
    SPR_DrawFlip(pLine, x, y + 0x31, 1);
    GRP_DrawHLine(0, y + 1, x - pLine->nWidth - 1);
    GRP_DrawHLine(0, y + 0x31, x - pLine->nWidth - 1);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, 0xf, y + 6);
}

/* 0x001aef14 size 196 */
void EVTSYSTEM_DrawTellCenter(void)
{
    const int x = (GRP_nDisplayW - EVTSYSTEM_TextCtrl.nWidth) >> 1;
    const int y = GRP_nDisplayH / 3;
    const int nAlpha = EVTSYSTEM_nSaveParam[0];

    if (nAlpha <= 0)
        return;
    if (nAlpha < ALPHA_MAX)
        GRP_AddAlpha(nAlpha);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, x, y);
    if (nAlpha < ALPHA_MAX)
        GRP_RemoveFilter();
}

/* 0x001af0a8 size 444 */
void EVTSYSTEM_DrawDialog(void)
{
    CHAR *pTeller = EVTSYSTEM_pTeller;
    const int y = GRP_nDisplayH - EVTUI_nFrameSizeLimit - 0x36;
    const int nPortrait = pTeller == NULL ? -1 : CHARSYSTEM_FindPortrait(pTeller->nType, pTeller->nID);
    const int bHero = pTeller == PLAYER_pMainPlayer;

    if (nPortrait != -1) {
        const int nSprite = PORTRAITBASE_GET(nPortrait)->nDialogFace;

        if (bHero)
            EVTSYSTEM_DrawPortraitDialog_Left(y, nSprite, -1);
        else
            EVTSYSTEM_DrawPortraitDialog_Right(y, nSprite, -1);
        EVTSYSTEM_DrawDialogName(pTeller, y, bHero, 0);
        return;
    }
    evtdraw_SetGrey();
    GRP_AddFilter(1);
    GRP_FillRect(0, y, GRP_nDisplayW, 0x33);
    GRP_RemoveFilter();
    evtdraw_SetLineColor();
    GRP_DrawHLine(0, y + 1, GRP_nDisplayW - 1);
    GRP_DrawHLine(0, y + 0x31, GRP_nDisplayW - 1);
    TEXTCTRL2_Draw(&EVTSYSTEM_TextCtrl, 0xf, y + 6);
    EVTSYSTEM_DrawDialogName(pTeller, y, 0, 1);
}

/* The whole old screen in GRP_nColor, nAlpha percent (inlined, name invented) */
static void evtdraw_FillOldScreen(int nAlpha)
{
    GRP_AddAlpha(nAlpha);
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
}

/* 0x001af568 size 584 */
void EVTSYSTEM_Draw(void)
{
    if (EVTSYSTEM_nDisplayColor != -1) {
        GRP_nColor = (uint32_t)EVTSYSTEM_nDisplayColor;
        evtdraw_FillOldScreen(EVTSYSTEM_nDisplayAlpha);
    }
    if (EVTSYSTEM_nFillTrans != ALPHA_MAX) {
        GRP_nColor = (uint32_t)EVTSYSTEM_nFillColor;
        evtdraw_FillOldScreen(ALPHA_MAX - EVTSYSTEM_nFillTrans);
    }
    if (EVTSYSTEM_pText != NULL) {
        if (EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL)
            EVTSYSTEM_DrawDialog();
        else if (EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL_ENDING || EVTSYSTEM_nSaveParam[1] == EVTCMD_TELL_CENTER)
            EVTSYSTEM_DrawTellCenter();
    }
    GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
    GRP_FillRect(0, 0, GRP_nDisplayW, EVTUI_nFrameSize);
    GRP_FillRect(0, GRP_nDisplayH - EVTUI_nFrameSize, GRP_nDisplayW, EVTUI_nFrameSize);
    if (!(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_NOSKIP)) {
        GRP_AddFilter(0xc);
        SPR_Draw(SNASYS_GetSprite(8, OLD_FRAME_SKIP), GRP_nDisplayW - 0x1e, GRP_nDisplayH - 0xb);
        GRP_RemoveFilter();
    }
}

/* ---- SURFACE ------------------------------------------------------------------------------- */

/* 0x001f30b4 size 76 */
void SURFACE_Command(int nType, int nColor, int nParam)
{
    SURFACE_nType = nType;
    if (nType != SURFACE_SHOW && nType != SURFACE_HIDE && nType != SURFACE_BLACK)
        return;
    SURFACE_nParam1 = nColor;
    SURFACE_nParam2 = nType == SURFACE_SHOW ? 0 : nType == SURFACE_HIDE ? ALPHA_MAX : nParam;
}

/* One step; 0 when there is nothing to draw (inlined, name invented) */
static int surface_Step(void)
{
    if (SURFACE_nType == SURFACE_SHOW) {
        SURFACE_nParam2 += 25;
        if (SURFACE_nParam2 >= ALPHA_MAX) {
            SURFACE_nParam2 = ALPHA_MAX;
            SURFACE_nType = SURFACE_NONE;
        }
    } else if (SURFACE_nType == SURFACE_HIDE) {
        SURFACE_nParam2 -= 25;
        if (SURFACE_nParam2 <= 0) {
            SURFACE_nParam2 = 0;
            SURFACE_nType = SURFACE_NONE;
        }
    } else if (SURFACE_nType != SURFACE_BLACK) {
        return 0;
    }
    return 1;
}

/* 0x001f3100 size 196 */
void SURFACE_Process(void)
{
    if (!surface_Step())
        return;
    GRP_AddAlpha(ALPHA_MAX - SURFACE_nParam2);
    GRP_nColor = (uint32_t)SURFACE_nParam1;
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
}

/* 0x001f31c4 size 180: always black */
void SURFACEPorting_Process(void)
{
    if (surface_Step())
        GRPX_FillRectAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0xff000000u,
                           (unsigned)(ALPHA_MAX - SURFACE_nParam2));
}

/* 0x001f3278 size 28 */
int SURFACE_CheckPressKey(void)
{
    return SURFACE_nType == SURFACE_SHOW || SURFACE_nType == SURFACE_HIDE;
}

/* 0x001f3294 size 28 */
int SURFACE_CheckProcess(void)
{
    return SURFACE_nType == SURFACE_SHOW || SURFACE_nType == SURFACE_HIDE;
}

/* 0x001f32b0 size 8 */
int SURFACE_CheckDraw(void)
{
    return 0;
}

/* ---- EVENTTIPBOX ------------------------------------------------------------------------------ */

/* 0x001f052c size 36 */
void EVENTTIPBOX_Initialize(EVENTTIPBOX *pBox)
{
    TEXTCTRL2_Initialize(&pBox->textCtrl);
    pBox->nTime = 0;
}

/* 0x001f0550 size 56 */
void EVENTTIPBOX_Set(EVENTTIPBOX *pBox, const char *szText, int nWidth, int nHeight, int nSpacing, int bInstant,
                     int nType, int64_t nColor, int nFont, int nTime)
{
    TEXTCTRL2_Set(&pBox->textCtrl, szText, nWidth, nHeight, nSpacing, bInstant, nType, nColor, nFont);
    pBox->nTime = nTime;
}

/* 0x001f0670 size 4 */
void EVENTTIPBOX_SYSTEMFree(void) {}

/* 0x001f0588 size 48 */
int EVENTTIPBOXSYSTEM_Create(void)
{
    EVENTTIPBOX_pPool = MEM_Malloc(EVENTTIPBOXSYSTEM_COUNT * sizeof(EVENTTIPBOX));
    return EVENTTIPBOX_pPool != NULL;
}

/* 0x001f05b8 size 4 */
void EVENTTIPBOXSYSTEM_Initialize(void) {}

/* 0x001f05bc size 4 */
void EVENTTIPBOXSYSTEM_Destroy(void) {}

/* 0x001f05c0 size 176: takes a bit of the other pool, TEXTCTRLSYSTEM2 (sic) */
int EVENTTIPBOXSYSTEM_Allocate(void)
{
    if (EVENTTIPBOX_nUsedInfo == -1)
        return -1;
    for (int i = 0; i < EVENTTIPBOXSYSTEM_COUNT; i++) {
        if (!(TEXTCTRLSYSTEM2_nUsedInfo >> i & 1)) {
            TEXTCTRLSYSTEM2_nUsedInfo |= (uint8_t)(1 << i);
            return i;
        }
    }
    return -1;
}
