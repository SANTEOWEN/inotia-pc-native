/* item_draw.c - ITEM_Draw*: item icons. The sprites of SNA pack 1 are what the
 * phone version drew; ITEM_DrawPorting and ITEM_DrawByIDPorting use the larger
 * GRPX sheets of the touch interface. */
#include <stddef.h>

#include "game/char/fairy.h"
#include "game/char/teleport.h"
#include "game/draw/draw_extern.h"
#include "game/draw/spr_draw.h"
#include "game/char/weaponfx.h"
#include "game/char/element.h"
#include "game/event/trial.h"
#include "game/item/weaponicon.h"
#include "game/event/trialart.h"
#include "game/event/tutorial.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/item/item_extern.h"
#include "game/menu/fairyicon.h"
#include "game/sgl/grp.h"
#include "game/shop/dealsystem.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uiporting.h"

#define SNA_ITEM 1

#define SHEET_FIRST   0x17 /* IMGSYS images 0x17..0x1f */
#define SHEET_COLUMNS 7
#define SHEET_PITCH   67
#define ICON_SIZE     64

#define ICON_ADDSLOT          0x3f /* the icon the tutorial points at in its step 12 */
#define TUTORIAL_POINT_AT_ITEM 12

/* 0x1b74d8 size 208 */
void ITEMDATA_Draw(const ITEMDATABASE_Record *pData, int x, int y)
{
    SPR    *pSprite;
    SNAPAL *pPalette = NULL;
    int     bPalette;

    if (pData == NULL)
        return;
    pSprite = SNASYS_GetSprite(SNA_ITEM, pData->nIcon);
    if (pSprite == NULL)
        return;
    if (pData->nIconPalette >= 0)
        pPalette = SNASYS_GetPalette(SNA_ITEM, pData->nIconPalette);
    bPalette = pPalette != NULL &&
               pPalette->nColors == (pSprite->nColors != 0 ? pSprite->nColors : 256);
    if (bPalette)
        SPR_SetPalette(pSprite, pPalette->pColors);
    if (pSprite->pPalette != NULL)
        SPR_Draw(pSprite, x, y);
    if (bPalette)
        SPR_ResetPalette(pSprite);
}

SPR *ITEM_GetOwnDropSprite(const ITEM *pItem)
{
    const int nIcon = ARMORTRAIT_GetItemIcon(ITEM_GetID(pItem));

    return nIcon >= 0 ? TRIALICON_GetDropSprite(nIcon) : TRIAL_GetDropSprite(ITEM_GetID(pItem));
}

/* 0x1b8900 size 180 */
void ITEM_DrawDropped(const ITEM *pItem, int x, int y)
{
    if (pItem != NULL && ITEM_GetOwnDropSprite(pItem) != NULL) /* PORT: a model of its own */
        SPR_Draw(ITEM_GetOwnDropSprite(pItem), x, y);
    else if (pItem != NULL)
        SPR_Draw(SNASYS_GetSprite(SNA_ITEM, ITEM_GetData(pItem)->nDropSprite), x, y);
}

/* 0x1b89b4 size 8 */
void ITEM_Draw(const ITEM *pItem, int x, int y)
{
    ITEM_DrawEx(pItem, x, y, 1);
}

/* 0x1b89bc size 528 */
void ITEM_DrawEx(const ITEM *pItem, int x, int y, int bCount)
{
    int nWidth;

    if (pItem == NULL)
        return;
    ITEMDATA_Draw(ITEM_GetData(pItem), x, y);
    if (!bCount || !ITEMDATABASE_IsStack(ITEM_GetID(pItem)) || ITEM_GetCount(pItem) < 2)
        return;
    /* the number on a dark ground */
    GRP_AddAlpha(50);
    GRP_nColor = GRP_procGetPixelFromRGB(0, 0, 0);
    nWidth = IMGFONT_DrawNumber(ITEM_GetCount(pItem), 0, x - 12, y + 8, 0,
                                (int)GRP_procGetPixelFromRGB(0xda, 0xda, 0xda));
    GRP_FillRect(x - 13, y + 7, nWidth + 2, 7);
    GRP_RemoveFilter();
    IMGFONT_DrawNumber(ITEM_GetCount(pItem), 0, x - 12, y + 8, 0, COLOR_nValue[0]);
}

/* The sheet and the cell of an icon; 0 when it is on none. */
static int GetIconCell(int nIcon, int *pnSheet, int *pnCell)
{
    /* Sheets hold 49 icons each, but the one from 0x127 (image 0x1c) also has
     * 0x13 in its last cell, so two numbers are missing there. */
    static const int s_anFirst[] = { 0x32, 0x63, 0x94, 0xc5, 0xf6, 0x127, 0x15a, 0x18b, 0x1bc };
    int i;

    if (nIcon == 0x13) {
        *pnSheet = 0x1c;
        *pnCell = 0x30;
        return 1;
    }
    for (i = 0; i < (int)(sizeof(s_anFirst) / sizeof(s_anFirst[0])); i++) {
        int nCell = nIcon - s_anFirst[i];

        if (s_anFirst[i] == 0x127 && nCell >= 0 && nCell < 0x33) {
            if (nIcon == 0x144 || nIcon == 0x145)
                return 0; /* PORT: the original draws from left of the sheet */
            *pnSheet = SHEET_FIRST + i;
            *pnCell = nIcon < 0x144 ? nCell : nCell - 2;
            return 1;
        }
        if (nCell >= 0 && nCell < 49) {
            *pnSheet = SHEET_FIRST + i;
            *pnCell = nCell;
            return 1;
        }
    }
    return 0;
}

static void DrawIcon(int nSheet, int nCell, int x, int y, int nAlign, int nAlpha)
{
    GRPX_DrawPartEx(IMGSYS_GetGroup(nSheet), x, y, nCell % SHEET_COLUMNS * SHEET_PITCH + 2,
                    nCell / SHEET_COLUMNS * SHEET_PITCH + 2, ICON_SIZE, ICON_SIZE, 0, 0, nAlign, 1,
                    nAlpha);
}

/* PORT: the portal scroll and the materials of the trial and of armour have sheets of their own */
static void DrawItemIcon(int nItemID, int nSheet, int nCell, int x, int y, int nAlign, int nAlpha)
{
    const int nArmor = ARMORTRAIT_GetItemIcon(nItemID);
    const int nTrial = nArmor >= 0 ? nArmor : TRIAL_GetItemIcon(nItemID);
    SGL_Texture *pSheet = TELEPORT_IsScroll(nItemID) ? TELEPORT_GetIconSheet() : NULL;

    if (nTrial >= 0)
        TRIALICON_Draw(nTrial, x, y, nAlign, nAlpha);
    else if (pSheet != NULL)
        GRPX_DrawPartEx(pSheet, x, y, 2, 2, ICON_SIZE, ICON_SIZE, 0, 0, nAlign, 1, nAlpha);
    else
        DrawIcon(nSheet, nCell, x, y, nAlign, nAlpha);
}

/* 0x1b8bcc size 732 */
void ITEM_DrawPorting(const ITEM *pItem, int x, int y, int nAlpha, int bCount)
{
    int nIcon = ITEM_GetIconImage(pItem);
    int nSheet, nCell;

    if (nIcon == ICON_ADDSLOT && tutorialstate == TUTORIAL_POINT_AT_ITEM) {
        tutorial_tempX = x;
        tutorial_tempY = y;
        t_inappitemcheck = 1;
    }
    if (DEALSYSTEM_IsFairy(pItem)) { /* PORT */
        FAIRYICON_Draw(FAIRY_GOLD, x + 37, y + 37, 92, nAlpha);
        return;
    }
    if (!GetIconCell(nIcon, &nSheet, &nCell))
        return;
    if (pItem == NULL || !WEAPONICON_Draw(ITEM_GetData(pItem), ELEMENT_FromItem(pItem) + 1, x + 5, y + 5, nAlpha)) /* PORT */
        DrawItemIcon(pItem != NULL ? ITEM_GetID(pItem) : -1, nSheet, nCell, x + 5, y + 5, GRPX_ALIGN_LEFT, nAlpha);
    if (pItem != NULL && bCount && ITEMDATABASE_IsStack(ITEM_GetID(pItem)) &&
        ITEM_GetCount(pItem) > 1) {
        GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
        UIPorting_DrawNumber(ITEM_GetCount(pItem), x + 67, y + 47, 1, 0);
    }
}

/* 0x1b8ea8 size 532 */
void ITEM_DrawByIDPorting(int nItemID, int x, int y, int nAlpha, int bCount, int nCount)
{
    int nSheet, nCell;

    if (!GetIconCell(ITEMDATABASE_GET(nItemID)->nIcon, &nSheet, &nCell))
        return;
    DrawItemIcon(nItemID, nSheet, nCell, x, y - 30, GRPX_ALIGN_CENTER, nAlpha);
    if (bCount && nCount > 0) {
        GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
        UIPorting_DrawNumber(nCount, x + 33, y + 11, 2, 0);
    }
}
