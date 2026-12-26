/* UIPortrait_*: which portrait belongs to a character or class, and drawing it.
 * Portraits are locs of one image (mode 3) or images of their own (mode 0); the
 * faces of the party members are in UI_portrait_status_*.png. */
#include <stddef.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/herolook.h"
#include "game/data/tables.h"
#include "game/menu/menu.h"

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

/* PORT: the PORTRAITBASE row of somebody, -1 for those with the portrait of a class, *pnClass. The
 * hero may have one of these too. */
static int UIPortrait_FindRow(const struct CHAR *pChar, int *pnClass)
{
    const int nClass = HEROLOOK_GetPortraitClass(pChar);

    *pnClass = nClass >= 0 ? nClass : (uint8_t)pChar->nClass;
    return nClass >= 0 ? -1 : CHARSYSTEM_FindPortrait(pChar->nType, pChar->nID);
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

/* ---- the large portraits of a dialogue ------------------------------------------ */

static int64_t s_anEventImage[2] = { -1, -1 }; /* 0x2d72a0 the images loaded last */
static int64_t s_nEventImage0 = -1;            /* 0x2d72b0 the same for image 0 */
static int64_t s_nEventImageNext;              /* 0x2e0820 which one is replaced next */

/* Part of UIPortrait_DrawPort1 (name invented) */
static void UIPortrait_LoadEvent(int nImage)
{
    if (s_anEventImage[0] == nImage)
        return;
    if (nImage == IMGSYS_PORTRAIT_001) {
        IMGSYS_UnitLoad(IMGSYS_PORTRAIT_001);
        s_nEventImage0 = 0;
        return;
    }
    /* the second one is not looked at (sic) */
    if (s_anEventImage[s_nEventImageNext] >= 0)
        IMGSYS_UnitUnload((unsigned)s_anEventImage[s_nEventImageNext]);
    IMGSYS_UnitLoad((unsigned)nImage);
    s_anEventImage[s_nEventImageNext] = nImage;
    s_nEventImageNext = ~s_nEventImageNext & 1;
}

/* 0x14eb6c size 440: (x, y) is the lower edge. A PORTRAITBASE row; also called
 * with a PORTRAITCLASSBASE row by UIPortrait_DrawPortClass, which reads the wrong
 * table (sic, nobody asks for that mode). */
void UIPortrait_DrawPort1(int x, int y, int64_t nRow, int nAlign)
{
    static const int8_t aHat[7] = { 0, -1, -1, 1, 2, -1, 3 }; /* 0xb3110, bit mask 0x59 */
    const int nImage = PORTRAITBASE_GET(nRow)->nImageSmall;
    int nLoc = -1; /* a second part above the portrait */
    const GRPX_PART *pLoc;

    UIPortrait_LoadEvent(nImage);
    if (nImage >= IMGSYS_PORTRAIT_004 && nImage < IMGSYS_PORTRAIT_004 + 7)
        nLoc = aHat[nImage - IMGSYS_PORTRAIT_004];
    if (nLoc >= 0)
        IMGSYS_UnitLoad(IMGSYS_PORTRAIT_014);
    pLoc = IMGSYS_GetLoc(nImage, 0);
    if (pLoc == NULL)
        return;
    MENU_DrawLoc(nImage, 0, x, y - pLoc->nHeight, nAlign, 1);
    if (nLoc >= 0)
        MENU_DrawLoc(IMGSYS_PORTRAIT_014, nLoc, x,
                     y - pLoc->nHeight - IMGSYS_GetLoc(IMGSYS_PORTRAIT_014, nLoc)->nHeight, nAlign, 1);
}

/* The middle of the face in portrait_001.png to portrait_013.png */
static const int16_t s_aFace[13][2] = {
    { 192, 190 }, { 318, 190 }, { 318, 130 }, { 370, 110 }, { 325, 205 }, { 300, 195 }, { 316, 95 },
    { 347, 165 }, { 280, 175 }, { 318, 130 }, { 300, 165 }, { 190, 340 }, { 265, 265 }
};
#define FACE_COUNT ((int)(sizeof s_aFace / sizeof s_aFace[0]))

/* PORT: a class has no large portrait; that of the save slots is enlarged a little */
static void UIPortrait_DrawClassFace(int nClass, int x, int y, int w, int h)
{
    const GRPX_PART *pLoc = IMGSYS_GetLoc(IMGSYS_UI_TITLESLOT_01, UIPortrait_GetPortClass(nClass, PORTRAIT_SLOT));
    const intptr_t nScale = GRPX_Scale;
    int nSrcW;

    if (pLoc == NULL) {
        IMGSYS_UnitLoad(IMGSYS_UI_TITLESLOT_01);
        pLoc = IMGSYS_GetLoc(IMGSYS_UI_TITLESLOT_01, UIPortrait_GetPortClass(nClass, PORTRAIT_SLOT));
        if (pLoc == NULL)
            return;
    }
    nSrcW = w * pLoc->nHeight / h;
    GRPX_Scale = (h * 100 + pLoc->nHeight - 1) / pLoc->nHeight;
    GRPX_DrawPartEx(IMGSYS_GetGroup(IMGSYS_UI_TITLESLOT_01), x, y, pLoc->nSrcX + (pLoc->nWidth - nSrcW) / 2, pLoc->nSrcY,
                    nSrcW, pLoc->nHeight, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    GRPX_Scale = nScale;
}

int UIPortrait_HasFace(const struct CHAR *pChar)
{
    const int nImage = UIPortrait_GetPortChar(pChar, PORTRAIT_SMALL);

    if (HEROLOOK_GetPortraitClass(pChar) >= 0)
        return 1;
    return nImage >= 0 && nImage < FACE_COUNT;
}

void UIPortrait_DrawFace(const struct CHAR *pChar, int x, int y, int w, int h)
{
    const int nImage = UIPortrait_GetPortChar(pChar, PORTRAIT_SMALL);
    int nSrcX, nSrcY;

    if (HEROLOOK_GetPortraitClass(pChar) >= 0) {
        UIPortrait_DrawClassFace(HEROLOOK_GetPortraitClass(pChar), x, y, w, h);
        return;
    }
    if (nImage < 0 || nImage >= FACE_COUNT)
        return;
    UIPortrait_LoadEvent(nImage);
    nSrcX = s_aFace[nImage][0] - w / 2;
    nSrcY = s_aFace[nImage][1] - h / 2;
    GRPX_DrawPartEx(IMGSYS_GetGroup(nImage), x, y, nSrcX < 0 ? 0 : nSrcX, nSrcY < 0 ? 0 : nSrcY, w, h, 0, 0,
                    GRPX_ALIGN_LEFT, 1, 0);
}

/* 0x14f2b8 size 116 */
void UIPortrait_UnloadEvent(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (s_anEventImage[i] >= 0)
            IMGSYS_UnitUnload((unsigned)s_anEventImage[i]);
        s_anEventImage[i] = -1;
    }
    if (s_nEventImage0 >= 0)
        IMGSYS_UnitUnload((unsigned)s_nEventImage0);
    s_nEventImage0 = -1;
    s_nEventImageNext = 0;
    IMGSYS_UnitUnload(IMGSYS_PORTRAIT_014);
}

/* ---- the faces of the party ------------------------------------------------------ */

/* The image and the loc of the face of somebody with a PORTRAITBASE row, by
 * nImageMedium - 13 (0xb312c, 0xb30e0; names invented) */
#define FACE_MEDIUM_FIRST 13
static const uint8_t s_aCharFaceImage[7] = {
    IMGSYS_UI_PORTRAIT_STATUS_005, IMGSYS_UI_PORTRAIT_STATUS_005, IMGSYS_UI_PORTRAIT_STATUS_006,
    IMGSYS_UI_PORTRAIT_STATUS_001, IMGSYS_UI_PORTRAIT_STATUS_001, IMGSYS_UI_PORTRAIT_STATUS_001,
    IMGSYS_UI_PORTRAIT_STATUS_006
};
static const uint8_t s_aCharFaceLoc[7] = { 0, 7, 0, 0, 0, 0, 7 };
/* The same by class - 1, for everybody else (0xb3148, 0xb30fc) */
static const uint8_t s_aClassFaceImage[5] = {
    IMGSYS_UI_PORTRAIT_STATUS_002, IMGSYS_UI_PORTRAIT_STATUS_003, IMGSYS_UI_PORTRAIT_STATUS_003,
    IMGSYS_UI_PORTRAIT_STATUS_004, IMGSYS_UI_PORTRAIT_STATUS_004
};
static const uint8_t s_aClassFaceLoc[5] = { 7, 0, 7, 0, 7 };

/* 0x14f220 size 152 */
void UIPortrait_DrawPort2(int x, int y, int64_t nRow, int nAlign)
{
    const int nLoc = PORTRAITBASE_GET(nRow)->nImageMedium;

    if (IMGSYS_GetLoc(IMGSYS_UI_004, nLoc) != NULL)
        MENU_DrawLoc(IMGSYS_UI_004, nLoc, x, y, nAlign, 1);
}

/* 0x14ea48 size 292 */
void UIPortrait_DrawPort3(const struct CHAR *pChar, int x, int y, int nAlign)
{
    int nPortraitClass;
    const int nRow = UIPortrait_FindRow(pChar, &nPortraitClass);
    int nImage, nLoc = 0;

    if (nRow < 0) {
        const unsigned nClass = (unsigned)nPortraitClass - 1;

        nImage = IMGSYS_UI_PORTRAIT_STATUS_002;
        if (nClass < 5) {
            nImage = s_aClassFaceImage[nClass];
            nLoc = s_aClassFaceLoc[nClass];
        }
    } else {
        const uint8_t nFace = (uint8_t)(PORTRAITBASE_GET(nRow)->nImageMedium - FACE_MEDIUM_FIRST);

        nImage = IMGSYS_UI_PORTRAIT_STATUS_001;
        if (nFace < 7) {
            nImage = s_aCharFaceImage[nFace];
            nLoc = s_aCharFaceLoc[nFace];
        }
    }
    MENU_DrawLoc(nImage, nLoc, x, y, nAlign, 1);
}

/* 0x14ed24 size 192: a row of PORTRAITBASE (bChar) or PORTRAITCLASSBASE */
void UIPortrait_DrawPort4(int x, int y, int64_t nRow, int nAlign, int bChar)
{
    UIPortrait_DrawSlotPortrait(bChar ? PORTRAITBASE_GET(nRow)->nImageLarge
                                      : PORTRAITCLASSBASE_GET(nRow)->nImageMode3, x, y, nAlign);
}

/* 0x14ef10 size 412: a dead character has a grey face. nAlpha as in GRPX_DrawPart. */
void UIPortrait_DrawPortPartyButton(const struct CHAR *pChar, int x, int y, int nAlpha)
{
    static const uint8_t aCharDeadLoc[7] = { 9, 11, 9, 5, 5, 5, 11 };
    static const uint8_t aClassDeadLoc[5] = { 11, 9, 11, 9, 11 };
    int nPortraitClass;
    const int nRow = UIPortrait_FindRow(pChar, &nPortraitClass);
    const int bDead = pChar->nState == CHAR_STATE_DEAD;
    int nImage = IMGSYS_UI_004, nLoc;

    if (nRow < 0) {
        const uint8_t nClass = (uint8_t)(nPortraitClass - 1);

        if (!bDead) {
            nLoc = PORTRAITCLASSBASE_GET(nPortraitClass)->nImageMode1;
        } else {
            nImage = nClass < 5 ? s_aClassFaceImage[nClass] : IMGSYS_UI_PORTRAIT_STATUS_002;
            nLoc = nClass < 5 ? aClassDeadLoc[nClass] : 9;
        }
    } else {
        const uint8_t nMedium = PORTRAITBASE_GET(nRow)->nImageMedium;
        const uint8_t nFace = (uint8_t)(nMedium - FACE_MEDIUM_FIRST);

        if (bDead) {
            nImage = nFace < 7 ? s_aCharFaceImage[nFace] : IMGSYS_UI_PORTRAIT_STATUS_001;
            nLoc = nFace < 7 ? aCharDeadLoc[nFace] : 5;
        } else if (nMedium == 19) {
            nImage = IMGSYS_UI_005;
            nLoc = 21;
        } else {
            nLoc = nMedium;
        }
    }
    GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc), GRPX_ALIGN_LEFT, 1, nAlpha);
}

/* 0x14f0ac size 372: nLook 5 = the small one of the members who are not steered */
void UIPortrait_DrawPortPlayUI(const struct CHAR *pChar, int x, int y, int64_t nLook)
{
    /* 0xadba0: first or second face of the image; alive or dead, large or small */
    static const int8_t aLoc[2][4] = { { 1, 2, 8, 3 }, { 4, 5, 10, 6 } };
    int nPortraitClass;
    const int nRow = UIPortrait_FindRow(pChar, &nPortraitClass);
    const int bSmall = nLook == 5, bDead = pChar->nState == CHAR_STATE_DEAD;
    int nImage, nFace = 0, nLoc;

    if (nRow < 0) {
        const unsigned nClass = (unsigned)nPortraitClass - 1;

        nImage = nClass < 5 ? s_aClassFaceImage[nClass] : IMGSYS_UI_PORTRAIT_STATUS_002;
        nFace = nClass < 5 && s_aClassFaceLoc[nClass] != 0; /* 0xb3160 */
        nLoc = aLoc[nFace][bSmall + bDead * 2];
    } else {
        const int nMedium = PORTRAITBASE_GET(nRow)->nImageMedium;

        if (nMedium == 0) {
            nImage = IMGSYS_UI_PORTRAIT_STATUS_001;
            nLoc = (bDead ? CHAR_STATE_DEAD : 1) + bSmall;
        } else {
            nImage = nMedium == 15 || nMedium == 19 ? IMGSYS_UI_PORTRAIT_STATUS_006
                                                    : IMGSYS_UI_PORTRAIT_STATUS_005;
            nFace = nMedium == 14 || nMedium == 19;
            nLoc = aLoc[nFace][bSmall + bDead * 2];
        }
    }
    MENU_DrawLoc(nImage, nLoc, x, y, GRPX_ALIGN_CENTER, 1);
}

/* ---- by character or class ------------------------------------------------------------ */

/* 0x14e940 size 264 */
int UIPortrait_DrawPortChar(const struct CHAR *pChar, int x, int y, int nMode, int nAlign)
{
    int nRow;

    if (nMode == PORTRAIT_3) {
        UIPortrait_DrawPort3(pChar, x, y, nAlign);
        return -1;
    }
    nRow = UIPortrait_GetNpcPortraitIndex(pChar);
    if (nRow < 0)
        return -1;
    if (nMode == PORTRAIT_SLOT)
        UIPortrait_DrawSlotPortrait(PORTRAITBASE_GET(nRow)->nImageLarge, x, y, nAlign);
    else if (nMode == PORTRAIT_SMALL)
        UIPortrait_DrawPort1(x, y, nRow, nAlign);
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
        UIPortrait_DrawPort1(x, y, nRow, nAlign);
    return nRow;
}
