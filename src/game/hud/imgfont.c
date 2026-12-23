/* imgfont.c - IMGFONT_*: text made of small sprites. */
#include "game/hud/imgfont.h"

#include <stddef.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/draw/spr_draw.h"
#include "game/sgl/grp.h"

#define IMGFONT_COLOR_KEEP COLOR_nValue[1]  /* names invented */
#define IMGFONT_COLOR_KEY  COLOR_nValue[13]

SPR *IMGFONT_pSprite;     /* 0x302e70 */
int  IMGFONT_nSpriteSize;

/* 0x1f0674 size 88 */
void IMGFONT_Create(void)
{
    if (UTIL_LoadSpriteListFromResource("i_imgfont.dat", &IMGFONT_pSprite, 0, IMGFONT_SPRITE_COUNT))
        IMGFONT_nSpriteSize = IMGFONT_SPRITE_COUNT;
}

/* 0x1f06cc size 52 */
void IMGFONT_Destroy(void)
{
    SNASYS_UnloadSpriteList(&IMGFONT_pSprite, IMGFONT_nSpriteSize);
    IMGFONT_nSpriteSize = 0;
}

/* 0x1f0700 size 172 */
int IMGFONT_GetIndex(int nChar, int nFont)
{
    const int nFirst = nFont == 0 ? 0 : 36; /* of the font */

    switch (nChar) { /* 0xb3d7c; these are in both fonts */
    case '#': return 75;
    case '%': return 73;
    case '*': return 76;
    case '+': return 77;
    case ',': return 78;
    case '-': return 83;
    case '.': return 79;
    case ':': return 74;
    case '<': return 81;
    case '>': return 82;
    case '?': return 80;
    default: break;
    }
    if (nChar >= '0' && nChar <= '9')
        return nFirst + nChar - '0';
    if (nChar >= 'A' && nChar <= 'Z')
        return nFirst + 10 + nChar - 'A';
    if (nChar >= 'a' && nChar <= 'z')
        return nFirst + 10 + nChar - 'a';
    return -1;
}

/* 0x1f07ac size 72 */
SPR *IMGFONT_GetSprite(int nChar, int nFont)
{
    const int nIndex = IMGFONT_GetIndex(nChar, nFont);

    return nIndex < 0 || nIndex >= IMGFONT_nSpriteSize || IMGFONT_pSprite == NULL ? NULL
                                                                                 : &IMGFONT_pSprite[nIndex];
}

/* Width of a character without the pixel after it (inlined, name invented) */
static int IMGFONT_GetCharWidth(int nChar, int nFont)
{
    const SPR *pSpr = IMGFONT_GetSprite(nChar, nFont);

    return pSpr == NULL ? 1 : pSpr->nWidth;
}

/* 0x1f07f4 size 168: -1 for an empty text */
int IMGFONT_GetStringLength(const char *szText, int nFont)
{
    int nWidth = -1;

    if (szText == NULL)
        return 0;
    for (; *szText != '\0'; szText++)
        nWidth += IMGFONT_GetCharWidth((uint8_t)*szText, nFont) + 1;
    return nWidth;
}

/* A sprite in one colour (inlined, name invented): its palette is replaced by
 * nColor, with the transparent colour before it if it had one there. */
static void IMGFONT_DrawSprite(SPR *pSpr, int x, int y, int nColor)
{
    uint8_t aPalette[8] = { 0 };
    int nFirst = 0;

    if (nColor == IMGFONT_COLOR_KEEP) {
        SPR_Draw(pSpr, x, y);
        return;
    }
    if (pSpr->nFlags & SPR_FLAG_TRANSPARENT) {
        memcpy(&nFirst, pSpr->pPalette, (size_t)GRP_nBPP);
        /* PORT: the original leaves the first entry unset; it is transparent */
        memcpy(aPalette, &nFirst, (size_t)GRP_nBPP);
    }
    if ((pSpr->nFlags & SPR_FLAG_TRANSPARENT) && nFirst == IMGFONT_COLOR_KEY)
        memcpy(aPalette + GRP_nBPP, &nColor, (size_t)GRP_nBPP);
    else
        memcpy(aPalette, &nColor, (size_t)GRP_nBPP);
    SPR_SetPalette(pSpr, aPalette);
    SPR_Draw(pSpr, x, y);
    SPR_ResetPalette(pSpr);
}

/* 0x1f089c size 728 */
int IMGFONT_DrawString(const char *szText, int nFont, int x, int y, int nAlign, int nColor)
{
    const int nWidth = IMGFONT_GetStringLength(szText, nFont);

    if (szText == NULL) /* PORT: the original reads from it */
        return 0;
    if (nAlign == 2)
        x -= nWidth >> 1;
    else if (nAlign == 1)
        x -= nWidth;
    for (; *szText != '\0'; szText++) {
        SPR *pSpr = IMGFONT_GetSprite((uint8_t)*szText, nFont);

        if (pSpr != NULL)
            IMGFONT_DrawSprite(pSpr, x, y, nColor);
        x += (pSpr == NULL ? 1 : pSpr->nWidth) + 1;
    }
    return nWidth;
}

/* 0x1f0b74 size 136 */
int IMGFONT_DrawNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor)
{
    char szNumber[16];

    UTIL_Itoa(nNumber, szNumber);
    return IMGFONT_DrawString(szNumber, nFont, x, y, nAlign, nColor);
}

/* The text eight times around its place, then in its own colour (inlined twice,
 * name invented) */
static void IMGFONT_DrawBorder(const char *szText, int nFont, int x, int y, int nAlign, int nColor,
                               int nBorderColor)
{
    static const int8_t aOffset[8][2] = { { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 },
                                          { -1, 0 },  { 0, -1 }, { 1, 0 },  { 0, 1 } };
    int i;

    for (i = 0; i < 8; i++)
        IMGFONT_DrawString(szText, nFont, x + aOffset[i][0], y + aOffset[i][1], nAlign, nBorderColor);
    IMGFONT_DrawString(szText, nFont, x, y, nAlign, nColor);
}

/* 0x1f0bfc size 388 */
void IMGFONT_DrawBorderNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor, int nBorderColor)
{
    char szNumber[16];

    UTIL_Itoa(nNumber, szNumber);
    IMGFONT_DrawBorder(szNumber, nFont, x, y, nAlign, nColor, nBorderColor);
}

/* 0x1f0d80 size 380 */
void IMGFONT_DrawChar(int nChar, int nFont, int x, int y, int nColor)
{
    SPR *pSpr = IMGFONT_GetSprite(nChar, nFont);

    if (pSpr != NULL) /* PORT: not checked in the original */
        IMGFONT_DrawSprite(pSpr, x, y, nColor);
}

/* 0x1f0efc, 0x1f0f04, 0x1f0f0c size 8 each */
SPR *IMGFONT_GetCombatNumberBY(void)
{
    return NULL;
}
SPR *IMGFONT_GetCombatNumberSY(void)
{
    return NULL;
}
SPR *IMGFONT_GetCombatNumberSR(void)
{
    return NULL;
}

/* 0x1f0f14 size 320 */
void IMGFONT_DrawBorderString(const char *szText, int x, int y, int nAlign, int nColor, int nBorderColor)
{
    IMGFONT_DrawBorder(szText, 1, x, y, nAlign, nColor, nBorderColor);
}
