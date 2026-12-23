/* playui.c - PLAYUI_*: places on the screen of the phone version, and
 * SCROLLTEXT_SetTarget, the only one that still reads them. */
#include <stdio.h>

#include "game/char/char_extern.h"
#include "game/hud/hud.h"
#include "game/sgl/grp.h"

int16_t PLAYUI_nPlayerBX;
int16_t PLAYUI_nTargetBX;
int16_t PLAYUI_nTopBY;
int16_t PLAYUI_nShortcutBX;
int16_t PLAYUI_nShortcutBY;

/* 0x1f2dcc size 132 */
void PLAYUI_Create(void)
{
    int bWide = GRP_nDisplayW >= 240;

    PLAYUI_nPlayerBX = bWide ? 5 : 0;
    PLAYUI_nTargetBX = (int16_t)(GRP_nDisplayW - (bWide ? 120 : 114));
    PLAYUI_nTopBY = 5;
    PLAYUI_nShortcutBX = (int16_t)((GRP_nDisplayW - 136) >> 1);
    PLAYUI_nShortcutBY = (int16_t)(GRP_nDisplayH - 21);
}

/* 0x1f2e50 size 4 */
void PLAYUI_Destroy(void)
{
}

/* 0x1f3008 size 172: the name of the target runs through a narrow field.
 * PORT: cut to the size of szText; the original copies without a limit. */
void SCROLLTEXT_SetTarget(CHAR *pTarget)
{
    SCROLLTEXT_Target.nColor = CHAR_GetTargetColor(PLAYER_pActivePlayer, pTarget);
    SCROLLTEXT_Target.nStep = 5;
    SCROLLTEXT_Target.nWait = 10;
    snprintf(SCROLLTEXT_Target.szText, sizeof SCROLLTEXT_Target.szText, "%s",
             CHAR_GetName(pTarget));
    SCROLLTEXT_Target.nTextWidth = (uint16_t)FONT_GetStringWidth(SCROLLTEXT_Target.szText);
    SCROLLTEXT_Target.nWidth = 70;
    SCROLLTEXT_Target.nX = (uint16_t)(PLAYUI_nTargetBX + 30);
    SCROLLTEXT_Target.nY = (uint16_t)(PLAYUI_nTopBY + 4);
    SCROLLTEXT_Target.pTarget = pTarget;
}
