/* money.c - MONEY_*: amounts of money as gold, silver and copper (money.h). */
#include <string.h>

#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/draw/imgsys.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/shop/money.h"
#include "game/shop/shop_extern.h"
#include "game/sys/color.h"
#include "game/ui/ui_extern.h"

#define MONEY_SHOWN_MAX 99999999
#define MONEY_FONT_TEXT 2 /* nFont of MONEY_Draw */

#define SPRITE_COIN       0xfc /* SNA pack 8: gold, silver, copper */
#define SPRITE_COIN_LARGE 0xd2

static int MONEY_GetCoin(int64_t nMoney, int nCoin) /* name invented; 0 gold, 1 silver, 2 copper */
{
    return (int)(nCoin == 0   ? MONEY_GetGold(nMoney)
                 : nCoin == 1 ? MONEY_GetSilver(nMoney)
                              : MONEY_GetCooper(nMoney));
}

/* Copper is shown when there is nothing else (inlined, name invented) */
static int MONEY_IsCoinShown(int64_t nMoney, int nCoin, int bSkipZero)
{
    return !bSkipZero || MONEY_GetCoin(nMoney, nCoin) > 0 || (nCoin == 2 && nMoney < MONEY_SILVER);
}

/* 0x001cf428 size 28 */
int64_t MONEY_GetGold(int64_t nMoney)
{
    return (int64_t)((uint64_t)nMoney / MONEY_GOLD);
}

/* 0x001cf444 size 64 */
int64_t MONEY_GetSilver(int64_t nMoney)
{
    return (int64_t)((uint64_t)nMoney / MONEY_SILVER % 100);
}

/* 0x001cf484 size 40 */
int64_t MONEY_GetCooper(int64_t nMoney)
{
    return (int64_t)((uint64_t)nMoney % MONEY_SILVER);
}

/* 0x001cf4ac size 24 */
int64_t MONEY_GetAmount(int64_t nGold, int64_t nSilver, int64_t nCopper)
{
    return nGold * MONEY_GOLD + nSilver * MONEY_SILVER + nCopper;
}

static int MONEY_GetCoinWidth(int bWide, int nFont) /* name invented */
{
    return nFont == MONEY_FONT_TEXT ? (bWide ? 11 : 8) : bWide ? 9 : 7;
}

/* 0x001cf4c4 size 744. Kept from the original: with bSkipZero 0 the gaps come to
 * 9 or 12, without it to 3 or 4 between two coins. */
int MONEY_GetDisplaySize(int64_t nMoney, int bWide, int bSkipZero, int nFont)
{
    const int bText = nFont == MONEY_FONT_TEXT;
    int nWidth = 0, nCoin;

    for (nCoin = 0; nCoin < 3; nCoin++) {
        char szText[16];

        if (!MONEY_IsCoinShown(nMoney, nCoin, bSkipZero))
            continue;
        UTIL_ItoaAsCurrency(MONEY_GetCoin(nMoney, nCoin), szText);
        if (nWidth > 0 || !bSkipZero)
            nWidth += bText ? 3 : 4;
        nWidth += MONEY_GetCoinWidth(bWide, nFont) +
                  (bText ? FONT_GetStringWidth(szText) : IMGFONT_GetStringLength(szText, nFont != 0));
    }
    return nWidth;
}

/* 0x001cf7ac size 1320 */
void MONEY_Draw(int64_t nMoney, int x, int y, int bWide, int bSkipZero, int nAlign, int nFont, int nColor)
{
    const int bText = nFont == MONEY_FONT_TEXT;
    int nCoin;

    if (nAlign == 1)
        x -= MONEY_GetDisplaySize(nMoney, bWide, bSkipZero, nFont);
    else if (nAlign == 2)
        x -= MONEY_GetDisplaySize(nMoney, bWide, bSkipZero, nFont) >> 1;
    if (bText)
        GRP_nColor = (uint64_t)(int64_t)nColor;
    for (nCoin = 0; nCoin < 3; nCoin++) {
        char szText[16];

        if (!MONEY_IsCoinShown(nMoney, nCoin, bSkipZero))
            continue;
        UTIL_ItoaAsCurrency(MONEY_GetCoin(nMoney, nCoin), szText);
        if (bText) {
            GRP_DrawString(szText, x, y, 0);
            x += FONT_GetStringWidth(szText) + 1;
            SPR_Draw(SNASYS_GetSprite(8, SPRITE_COIN_LARGE + nCoin), x, y + 2);
            x += MONEY_GetCoinWidth(bWide, nFont) + 3;
        } else {
            x += IMGFONT_DrawString(szText, nFont != 0, x, y + 1, 0, nColor) + 2;
            SPR_Draw(SNASYS_GetSprite(8, SPRITE_COIN + nCoin), x, y);
            x += MONEY_GetCoinWidth(bWide, nFont) + 2;
        }
    }
}

/* 0x001cfcd4 size 616 */
void MONEY_DrawPorting(int64_t nMoney, int x, int y, int bWide, int bSkipZero, int nAlign, int nFont,
                       int nColor)
{
    int nCoin;

    (void)bWide;
    (void)bSkipZero;
    (void)nAlign;
    (void)nFont;
    GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)nColor));
    for (nCoin = 0; nCoin < 3; nCoin++) {
        char szText[16];

        if (MONEY_GetCoin(nMoney, nCoin) <= 0)
            continue;
        UTIL_ItoaAsCurrency(MONEY_GetCoin(nMoney, nCoin), szText);
        GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_LEFT, 0);
        x += GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 0);
        MENU_DrawLoc(0xe, nCoin, x + 2, y - 2, GRPX_ALIGN_LEFT, 1);
        x += 0x24;
    }
}

/* 0x001cff3c size 372 */
void MONEY_DrawNumber(int64_t nMoney, int x, int y, int nLayout)
{
    char szText[16];
    int nX;

    if ((uint64_t)nMoney > MONEY_SHOWN_MAX - 1)
        nMoney = MONEY_SHOWN_MAX;
    GRP_nColor = (uint64_t)(int64_t)COLOR_nValue[UICOLOR_TEXT];
    if (nLayout != 2 && nLayout != 3)
        return;
    y += 2;
    UTIL_Itoa(MONEY_GetCoin(nMoney, 0), szText);
    GRP_DrawString(szText, x + 0x28, y, 1);
    UTIL_Itoa(MONEY_GetCoin(nMoney, 1), szText);
    if (nLayout == 3) {
        y += 0x11;
        GRP_DrawString(szText, x + 0x1b, y, 1);
        nX = x + 0x3b;
    } else {
        GRP_DrawString(szText, x + 0x49, y, 1);
        nX = x + 0x69;
    }
    UTIL_Itoa(MONEY_GetCoin(nMoney, 2), szText);
    GRP_DrawString(szText, nX, y, 1);
}

/* 0x001d00b0 size 452 */
void MONEY_DrawWithUnit(int64_t nMoney, int x, int y)
{
    static const uint8_t aLoc[3] = { 0x2f, 0x33, 0x3e };
    static const uint8_t aX[3] = { 0, 0x67, 0xce };
    int nCoin;

    for (nCoin = 0; nCoin < 3; nCoin++)
        MENU_DrawLoc(0xf, aLoc[nCoin], x + aX[nCoin], y, GRPX_ALIGN_LEFT, 1);
    if ((uint64_t)nMoney > MONEY_SHOWN_MAX - 1)
        nMoney = MONEY_SHOWN_MAX;
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    for (nCoin = 0; nCoin < 3; nCoin++) {
        char szText[16];

        UTIL_Itoa(MONEY_GetCoin(nMoney, nCoin), szText);
        GRPX_DrawStringWithFont(szText, x + aX[nCoin] + 0x2c, y + 6, GRPX_ALIGN_LEFT, 1);
    }
}
