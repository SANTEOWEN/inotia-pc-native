/* money.h - MONEY_*: amounts of money as gold, silver and copper. INVEN_nMoney
 * counts copper; 100 copper are a silver, 100 silver a gold. */
#ifndef INOTIA_GAME_SHOP_MONEY_H
#define INOTIA_GAME_SHOP_MONEY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MONEY_SILVER 100
#define MONEY_GOLD   10000

int64_t MONEY_GetGold(int64_t nMoney);
int64_t MONEY_GetSilver(int64_t nMoney); /* 0..99 */
int64_t MONEY_GetCooper(int64_t nMoney); /* 0..99; misspelt in the original */
int64_t MONEY_GetAmount(int64_t nGold, int64_t nSilver, int64_t nCopper);

/* The software renderer's version. bWide: wide gaps for the coins; bSkipZero:
 * leaves out coins there are none of; nAlign: 0 left, 1 right, 2 centred;
 * nFont: 0, 1 = IMGFONT, 2 = the text font; nColor as GRP_nColor */
int  MONEY_GetDisplaySize(int64_t nMoney, int bWide, int bSkipZero, int nFont);
void MONEY_Draw(int64_t nMoney, int x, int y, int bWide, int bSkipZero, int nAlign, int nFont, int nColor);

/* GRPX: skips zero coins, always left aligned in font 0; only nColor of the last
 * five parameters is used. An amount of 0 draws nothing. */
void MONEY_DrawPorting(int64_t nMoney, int x, int y, int bWide, int bSkipZero, int nAlign, int nFont,
                       int nColor);
/* Numbers for a sprite with the coins on it, nLayout 2: in a row, 3: gold above
 * the others; others draw nothing. Up to 99999999. */
void MONEY_DrawNumber(int64_t nMoney, int x, int y, int nLayout);
/* GRPX: a row of three coins with their numbers, 0x143 wide; up to 99999999 */
void MONEY_DrawWithUnit(int64_t nMoney, int x, int y);

#ifdef __cplusplus
}
#endif
#endif
