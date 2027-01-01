/* pill.c - see pill.h. */
#include "game/menu/pill.h"

#include <math.h>

#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/grpx.h"

/* RGB */
#define COLOR_GOLD 0xe2cb9e
#define COLOR_TEXT 0xffffff
#define COLOR_OFF  0x5c564e

/* A bar with round ends, in steps as large as the pixels of the signs */
static void pill_Fill(int x, int y, int w, int h, unsigned nRGB)
{
    const float fRadius = (float)h / 2.0f;
    int nTop = 0, nLast = -1;

    for (int i = 0; i <= h; i += 2) { /* rows of the same width at once */
        const float fY = (float)i + 1.0f - fRadius;
        const int nIn = i >= h ? -2 : (int)lroundf((fRadius - sqrtf(fRadius * fRadius - fY * fY)) / 2.0f) * 2;

        if (nIn != nLast) {
            if (nLast >= 0) {
                GRPX_FillRectRGBAlpha(x + nLast, y + nTop, w - 2 * nLast, i - nTop, nRGB >> 16, nRGB >> 8 & 255, nRGB & 255, 100);
            }
            nTop = i;
            nLast = nIn;
        }
    }
}

void PILL_Draw(ControlObject *pControl, const char *szText, int bEnabled, int bMain)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)rect.nX + 6, y = (int)rect.nY, w = (int)rect.nW - 12; /* clear of the corners of a frame */
    const int bPressed = bEnabled && MENU_IsPressed(pControl);

    pill_Fill(x, y, w, PILL_H, !bEnabled ? 0x3a342c : bMain ? COLOR_GOLD : 0x7d6a46);
    pill_Fill(x + 2, y + 2, w - 4, PILL_H - 4, bPressed ? 0x8a6a3c : bMain && bEnabled ? 0x54401f : 0x15110f);
    SELECTMODE_DrawText(szText, x + w / 2, GAMEMENU_GetTextTop(y + PILL_H / 2, 1), GRPX_ALIGN_CENTER, 1,
                        !bEnabled ? COLOR_OFF : bPressed || bMain ? COLOR_TEXT : COLOR_GOLD);
}
