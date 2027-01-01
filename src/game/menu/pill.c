/* pill.c - see pill.h. */
#include "game/menu/pill.h"

#include <stddef.h>

#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/grpx.h"

/* IMGSYS_UI_005: what is around a skill */
#define LOC_BADGE 15
#define LOC_RING  18
#define LOC_GLOW  20
/* Of PILL_IMAGE, and the soft shadow that its picture has around the button */
#define LOC_LONG    24
#define LONG_LEFT   9
#define LONG_TOP    13

/* RGB */
#define COLOR_GOLD 0xe2cb9e
#define COLOR_TEXT 0xffffff
#define COLOR_OFF  0x8a8278

void PILL_DrawRing(int nMidX, int nMidY, int nPercent, int bGlow)
{
    GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_RING, nMidX, nMidY, nPercent, 1, 0);
    if (bGlow) {
        GAMEMENU_DrawPicture(IMGSYS_UI_005, LOC_GLOW, nMidX, nMidY, nPercent, 2, 0);
    }
}

void PILL_DrawBadge(int nNumber, int nMidX, int nMidY)
{
    static const uint8_t s_aDigit[] = {24, 29, 30, 34, 35, 40, 43, 44, 45}; /* 0..8 of IMGSYS_UI_003 */

    MENU_DrawLoc(IMGSYS_UI_005, LOC_BADGE, nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
    if (nNumber <= 8) {
        MENU_DrawLoc(IMGSYS_UI_003, s_aDigit[nNumber], nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
    } else { /* there is none for 9 */
        SELECTMODE_DrawText("9", nMidX + 1, GAMEMENU_GetTextTop(nMidY, 0), GRPX_ALIGN_CENTER, 0, COLOR_GOLD);
    }
}

/* Made as short as it has to be: the left and the right end of the picture */
static void pill_DrawLong(int x, int y, int w, int nMode, int nAlpha)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(PILL_IMAGE, LOC_LONG);
    const int nLeft = w / 2, nRight = w - nLeft;

    if (pPart != NULL) {
        SGL_Texture *pTexture = IMGSYS_GetGroup(PILL_IMAGE);

        GRPX_DrawPartEx(pTexture, x, y - LONG_TOP, pPart->nSrcX + LONG_LEFT, pPart->nSrcY, nLeft, pPart->nHeight, 0, 0, GRPX_ALIGN_LEFT,
                        nMode, nAlpha);
        GRPX_DrawPartEx(pTexture, x + nLeft, y - LONG_TOP, pPart->nSrcX + pPart->nWidth - LONG_LEFT - nRight, pPart->nSrcY, nRight,
                        pPart->nHeight, 0, 0, GRPX_ALIGN_LEFT, nMode, nAlpha);
    }
}

void PILL_Draw(ControlObject *pControl, const char *szText, int bEnabled, int bMain)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX, y = (int)rect.nY, w = (int)rect.nW, bPressed = bEnabled && MENU_IsPressed(pControl);
    const int nFont = w >= 150;

    pill_DrawLong(x, y, w, 1, !bEnabled ? 60 : bMain ? 0 : 35);
    if (bPressed) {
        pill_DrawLong(x, y, w, 2, 40);
    }
    SELECTMODE_DrawText(szText, x + w / 2, GAMEMENU_GetTextTop(y + PILL_H / 2, nFont), GRPX_ALIGN_CENTER, nFont,
                        !bEnabled ? COLOR_OFF : bPressed || bMain ? COLOR_TEXT : COLOR_GOLD);
}
