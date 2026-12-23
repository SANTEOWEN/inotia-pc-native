/* imgfont.h - IMGFONT_*: the small digits and capitals of the software renderer
 * (i_imgfont.dat). */
#ifndef INOTIA_GAME_HUD_IMGFONT_H
#define INOTIA_GAME_HUD_IMGFONT_H

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IMGFONT_SPRITE_COUNT 0x54

extern SPR *IMGFONT_pSprite;
extern int  IMGFONT_nSpriteSize;

/* nFont: 0 or 1, two sets of the same characters. nColor: a screen pixel value;
 * COLOR_nValue[1] keeps the colours of the sprites. nAlign: as GRP_DrawString.
 * The Draw functions return the width. */
void IMGFONT_Create(void); /* PORT: the original returns whether it worked, nobody asks */
void IMGFONT_Destroy(void);
int  IMGFONT_GetIndex(int nChar, int nFont); /* -1 no such character */
SPR *IMGFONT_GetSprite(int nChar, int nFont);
int  IMGFONT_GetStringLength(const char *szText, int nFont);
int  IMGFONT_DrawString(const char *szText, int nFont, int x, int y, int nAlign, int nColor);
int  IMGFONT_DrawNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor);
void IMGFONT_DrawBorderNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor,
                              int nBorderColor);
void IMGFONT_DrawBorderString(const char *szText, int x, int y, int nAlign, int nColor,
                              int nBorderColor);
void IMGFONT_DrawChar(int nChar, int nFont, int x, int y, int nColor);
SPR *IMGFONT_GetCombatNumberBY(void); /* the last three: NULL */
SPR *IMGFONT_GetCombatNumberSY(void);
SPR *IMGFONT_GetCombatNumberSR(void);

#ifdef __cplusplus
}
#endif
#endif
