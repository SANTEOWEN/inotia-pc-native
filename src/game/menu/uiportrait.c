/* UIPortrait_*: which portrait belongs to a character or class, and drawing it.
 * Portraits are locs of one image (mode 3) or images of their own (mode 0). */
#include <stddef.h>

#include "game/char/char.h"
#include "game/data/tables.h"
#include "game/menu/menu.h"
#include "game/todo.h"

/* 0x14e608 size 192: the last row that fits, as in the original; here
 * CHARSYSTEM_FindPortrait (used by the original's draw function) is the same */
int UIPortrait_GetNpcPortraitIndex(const struct CHAR *pChar)
{
    int i, nFound = -1;

    if (pChar == NULL)
        return -1;
    for (i = 0; i < PORTRAITBASE_nRecordCount; i++)
        if (PORTRAITBASE_GET(i)->nCharType == pChar->nType && PORTRAITBASE_GET(i)->nCharID == pChar->nID)
            nFound = i;
    return nFound;
}

/* 0x14e6c8 size 280 */
int UIPortrait_GetPortChar(const struct CHAR *pChar, int nMode)
{
    const int nRow = UIPortrait_GetNpcPortraitIndex(pChar);

    if (nRow < 0)
        return -1;
    switch (nMode) {
    case PORTRAIT_SMALL:
        return PORTRAITBASE_GET(nRow)->nImageSmall;
    case PORTRAIT_MEDIUM:
        return PORTRAITBASE_GET(nRow)->nImageMedium;
    case PORTRAIT_SLOT:
        return PORTRAITBASE_GET(nRow)->nImageLarge;
    default:
        return -1;
    }
}

/* The PORTRAITCLASSBASE row of a class (part of the functions below, name invented) */
static int UIPortrait_FindClass(int nClass)
{
    int i, nFound = -1;

    for (i = 0; i < PORTRAITCLASSBASE_nRecordCount; i++)
        if (PORTRAITCLASSBASE_GET(i)->nClass == nClass)
            nFound = i;
    return nFound;
}

/* 0x14e7e0 size 204 */
int UIPortrait_GetPortClass(int nClass, int nMode)
{
    const int nRow = UIPortrait_FindClass(nClass);

    if (nRow < 0)
        return -1;
    if (nMode == PORTRAIT_MEDIUM)
        return PORTRAITCLASSBASE_GET(nRow)->nImageMode1;
    if (nMode == PORTRAIT_SLOT)
        return PORTRAITCLASSBASE_GET(nRow)->nImageMode3;
    return -1;
}

/* The loc of a portrait, or NULL (part of the functions below, name invented) */
static const GRPX_PART *UIPortrait_GetLoc(int nPortrait, int nMode)
{
    if (nPortrait < 0)
        return NULL;
    if (nMode == PORTRAIT_SLOT)
        return IMGSYS_GetLoc(IMGSYS_UI_TITLESLOT_01, nPortrait);
    return nMode == PORTRAIT_SMALL ? IMGSYS_GetLoc(nPortrait, 0) : NULL;
}

/* 0x14e8ac size 84 */
int UIPortrait_GetWidth(int nPortrait, int nMode)
{
    const GRPX_PART *pLoc = UIPortrait_GetLoc(nPortrait, nMode);

    return pLoc == NULL ? -1 : pLoc->nWidth;
}

/* 0x14e900 size 64 */
int UIPortrait_GetHeight(int nPortrait, int nMode)
{
    /* PORT: the original reads loc nPortrait of image 0 in mode 0; the result is
     * not used anywhere in that mode */
    const GRPX_PART *pLoc = UIPortrait_GetLoc(nPortrait, nMode);

    return pLoc == NULL ? -1 : pLoc->nHeight;
}

/* Mode 3 of the draw functions (name invented) */
static void UIPortrait_DrawSlotPortrait(int nLoc, int x, int y, int nAlign)
{
    if (IMGSYS_GetLoc(IMGSYS_UI_TITLESLOT_01, nLoc) != NULL)
        MENU_DrawLoc(IMGSYS_UI_TITLESLOT_01, nLoc, x, y, nAlign, 1);
}

/* 0x14e940 size 264 */
int UIPortrait_DrawPortChar(const struct CHAR *pChar, int x, int y, int nMode, int nAlign)
{
    int nRow;

    if (nMode == PORTRAIT_3) {
        INOTIA_TODO("UIPortrait_DrawPort3");
        return -1;
    }
    nRow = UIPortrait_GetNpcPortraitIndex(pChar);
    if (nRow < 0)
        return -1;
    if (nMode == PORTRAIT_SLOT)
        UIPortrait_DrawSlotPortrait(PORTRAITBASE_GET(nRow)->nImageLarge, x, y, nAlign);
    else if (nMode == PORTRAIT_SMALL)
        INOTIA_TODO("UIPortrait_DrawPort1");
    return nRow;
}

/* 0x14ede4 size 300 */
int UIPortrait_DrawPortClass(int nClass, int x, int y, int nMode, int nAlign)
{
    const int nRow = UIPortrait_FindClass(nClass);

    if (nRow < 0)
        return -1;
    if (nMode == PORTRAIT_SLOT)
        UIPortrait_DrawSlotPortrait(PORTRAITCLASSBASE_GET(nRow)->nImageMode3, x, y, nAlign);
    else if (nMode == PORTRAIT_SMALL)
        INOTIA_TODO("UIPortrait_DrawPort1");
    return nRow;
}
