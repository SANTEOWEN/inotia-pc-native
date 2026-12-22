/* SCROLLTEXT_*: one line of text that runs through a narrow field. */
#include "game/sgl/grp.h"
#include "game/ui/ui.h"

/* 0x1f2e54 size 24 */
void SCROLLTEXT_Initialize(SCROLLTEXT *pText)
{
    pText->nWaitCount = 0;
    pText->nStep = 0;
    pText->szText[0] = '\0';
    pText->nTextWidth = 0;
    pText->nAlign = GRPX_ALIGN_CENTER;
}

/* 0x1f2e6c size 120: waits, runs out to the left, comes in from the right */
void SCROLLTEXT_Process(SCROLLTEXT *pText)
{
    if (pText->nWaitCount < pText->nWait) {
        pText->nOffset = 0;
        pText->nWaitCount++;
        return;
    }
    if (pText->nOffset < 1) {
        if (-pText->nOffset >= pText->nTextWidth) {
            pText->nOffset = (int16_t)(pText->nWidth + pText->nStep);
            return;
        }
    } else if (pText->nOffset <= pText->nStep) {
        pText->nWaitCount = 0;
        pText->nOffset = 0;
        return;
    }
    pText->nOffset = (int16_t)(pText->nOffset - pText->nStep);
}

/* 0x1f2ee4 size 292 */
void SCROLLTEXT_Draw(SCROLLTEXT *pText)
{
    int x = pText->nX;
    int y = pText->nY;

    GRP_nColor = (uint64_t)pText->nColor;
    if (pText->nTextWidth <= pText->nWidth) {
        if (pText->nAlign == GRPX_ALIGN_RIGHT)
            x += pText->nWidth;
        else if (pText->nAlign == GRPX_ALIGN_CENTER)
            x += pText->nWidth / 2;
        GRP_DrawString(pText->szText, x, y, pText->nAlign);
        return;
    }
    GRP_SetClip(x, y, x + pText->nWidth - 1, y + 12);
    GRP_DrawString(pText->szText, x + pText->nOffset, y, 0);
    GRP_ResetClip();
    SCROLLTEXT_Process(pText);
}
