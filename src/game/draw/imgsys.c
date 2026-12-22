/* imgsys.c - IMGSYS_*: loading of the PNG atlases, see imgsys.h. */
#include "game/draw/imgsys.h"

#include <stddef.h>

#include "game/data/tables.h"
#include "game/draw/draw_extern.h"

#define IMGSYS_PROGRESS_MAX   60   /* full bar of GAMELOADER_FlushProgress */
#define IMGSYS_SYMBOL_LOADING 0x80 /* SYMBOLBASE row: the text next to the bar */

SGL_Texture *gImgUI[IMGSYS_IMAGE_COUNT]; /* 0x2d8df0 */

/* 0x2d4410 */
const char gImgUIFileName[IMGSYS_IMAGE_COUNT][IMGSYS_FILENAME_SIZE] = {
    "portrait_001.png",
    "portrait_002.png",
    "portrait_003.png",
    "portrait_004.png",
    "portrait_005.png",
    "portrait_006.png",
    "portrait_007.png",
    "portrait_008.png",
    "portrait_009.png",
    "portrait_010.png",
    "portrait_011.png",
    "portrait_012.png",
    "portrait_013.png",
    "portrait_014.png",
    "ui_002.png",
    "UI_003.png",
    "UI_004.png",
    "UI_005.png",
    "UI_006.png",
    "UI_007.png",
    "UI_008.png",
    "UI_014.png",
    "UI_015.png",
    "item_001.png",
    "item_002.png",
    "item_003.png",
    "item_004.png",
    "item_005.png",
    "item_006.png",
    "item_007.png",
    "item_008.png",
    "item_009.png",
    "UI_iconskill75_001.png",
    "UI_iconskill75_002.png",
    "UI_iconskill75_003.png",
    "UI_iconskill75_004.png",
    "UI_BUT_ENG_001.png",
    "UI_BUT_ENG_002.png",
    "UI_BUT_ENG_003.png",
    "UI_BUT_ENG_004.png",
    "UI_BUT_ENG_005.png",
    "UI_BUT_KOR_001.png",
    "UI_BUT_KOR_002.png",
    "UI_BUT_KOR_003.png",
    "UI_BUT_KOR_004.png",
    "UI_BUT_KOR_005.png",
    "UI_BUT_JP_001.png",
    "UI_BUT_JP_002.png",
    "UI_BUT_JP_003.png",
    "UI_BUT_JP_004.png",
    "UI_BUT_JP_005.png",
    "UI_BUT_cn_s_001.png",
    "UI_BUT_cn_s_002.png",
    "UI_BUT_cn_s_003.png",
    "UI_BUT_cn_s_004.png",
    "UI_BUT_cn_s_005.png",
    "UI_BUT_cn_t_001.png",
    "UI_BUT_cn_t_002.png",
    "UI_BUT_cn_t_003.png",
    "UI_BUT_cn_t_004.png",
    "UI_BUT_cn_t_005.png",
    "UI_BUT_FRA_001.png",
    "UI_BUT_FRA_002.png",
    "UI_BUT_FRA_003.png",
    "UI_BUT_FRA_004.png",
    "UI_BUT_FRA_005.png",
    "UI_BUT_GER_001.png",
    "UI_BUT_GER_002.png",
    "UI_BUT_GER_003.png",
    "UI_BUT_GER_004.png",
    "UI_BUT_GER_005.png",
    "UI_portrait_status_001.png",
    "UI_portrait_status_002.png",
    "UI_portrait_status_003.png",
    "UI_portrait_status_004.png",
    "UI_portrait_status_005.png",
    "UI_portrait_status_006.png",
    "UI_shopicon_001.png",
    "UI_shopicon_002.png",
    "UI_TITLEMAIN_01.png",
    "UI_TITLEMAIN_02.png",
    "UI_TITLEMAIN_BUT_ENG_001.png",
    "UI_TITLEMAIN_BUT_KOR_001.png",
    "UI_TITLEMAIN_BUT_JP_001.png",
    "UI_TITLEMAIN_BUT_cn_s_001.png",
    "UI_TITLEMAIN_BUT_cn_t_001.png",
    "UI_TITLEMAIN_BUT_FRA_001.png",
    "UI_TITLEMAIN_BUT_GER_001.png",
    "UI_TITLESLOT_01.png",
    "UI_TITLE_SETTINGS_01.png",
    "UI_013.png",
    "UI_cashitem88icon.png",
    "UI_010.png",
    "UI_011.png",
    "UI_012.png",
    "ETC_ban_001.png",
    "UI_BUT_RightCancel.png",
    "UI_BUT_Probability.png",
};

typedef struct IMGSYS_LOCTABLE {
    const GRPX_PART *pLoc;
    int              nCount;
} IMGSYS_LOCTABLE;

#define IMGSYS_LOC(table) { table, (int)(sizeof(table) / sizeof(table[0])) }

#include "game/draw/imgsys_tables.inc"

/* The images needed all the time, one progress step per row. */
static const int8_t IMGSYS_preImage[][10] = {
    { IMGSYS_ITEM_001, IMGSYS_ITEM_002, IMGSYS_ITEM_003, IMGSYS_ITEM_004,
      IMGSYS_ITEM_005, IMGSYS_ITEM_006, IMGSYS_ITEM_007, IMGSYS_ITEM_008, IMGSYS_ITEM_009, -1 },
    { IMGSYS_UI_ICONSKILL75_001, IMGSYS_UI_ICONSKILL75_002, -1 },
    { IMGSYS_UI_ICONSKILL75_003, IMGSYS_UI_ICONSKILL75_004, -1 },
    { IMGSYS_UI_003, IMGSYS_UI_004, -1 },
    { IMGSYS_UI_005, IMGSYS_UI_006, -1 },
    { IMGSYS_UI_002, IMGSYS_UI_007, IMGSYS_UI_008, -1 },
    { IMGSYS_UI_014, IMGSYS_UI_015, -1 },
    { IMGSYS_UI_013, IMGSYS_UI_CASHITEM88ICON, -1 },
    { IMGSYS_UI_PORTRAIT_STATUS_001, IMGSYS_UI_PORTRAIT_STATUS_002, -1 },
    { IMGSYS_UI_PORTRAIT_STATUS_003, IMGSYS_UI_PORTRAIT_STATUS_004, -1 },
    { IMGSYS_UI_PORTRAIT_STATUS_005, IMGSYS_UI_PORTRAIT_STATUS_006, -1 },
    { IMGSYS_UI_BUT_RIGHTCANCEL, IMGSYS_UI_BUT_PROBABILITY, -1 },
};
#define IMGSYS_PRE_STEPS ((int)(sizeof(IMGSYS_preImage) / sizeof(IMGSYS_preImage[0])))

/* 0x0012ee14 size 96 */
void IMGSYS_Load(void)
{
    unsigned i;

    for (i = 0; i < IMGSYS_IMAGE_COUNT; i++)
        IMGSYS_UnitLoad(i);
}

/* 0x0012ee74 size 72 */
void IMGSYS_UnLoad(void)
{
    unsigned i;

    for (i = 0; i < IMGSYS_IMAGE_COUNT; i++)
        IMGSYS_UnitUnload(i);
}

/* 0x0012eebc size 64 */
void IMGSYS_UnitLoad(unsigned nImage)
{
    if (gImgUI[nImage] == NULL)
        gImgUI[nImage] = GRPX_LoadImage(gImgUIFileName[nImage]);
}

/* 0x0012eefc size 52 */
void IMGSYS_UnitUnload(unsigned nImage)
{
    if (gImgUI[nImage] != NULL) {
        GRPX_UnLoadImage(gImgUI[nImage]);
        gImgUI[nImage] = NULL;
    }
}

/* 0x0012ef30 size 1368 */
void IMGSYS_LoadPreImg(int *pnProgress)
{
    int i, j;

    for (i = 0; i < IMGSYS_PRE_STEPS; i++) {
        if (i > 0)
            ++*pnProgress;
        for (j = 0; IMGSYS_preImage[i][j] >= 0; j++)
            IMGSYS_UnitLoad((unsigned)IMGSYS_preImage[i][j]);
    }
    GAMELOADER_FlushProgress(MEMORYTEXT_GetText(SYMBOLBASE_GET(IMGSYS_SYMBOL_LOADING)->nText),
                             ++*pnProgress, IMGSYS_PROGRESS_MAX);
}

/* 0x0012f488 size 588 */
void IMGSYS_UnloadPreImg(void)
{
    int i, j;

    for (i = 0; i < IMGSYS_PRE_STEPS - 1; i++)
        for (j = 0; IMGSYS_preImage[i][j] >= 0; j++)
            IMGSYS_UnitUnload((unsigned)IMGSYS_preImage[i][j]);
    /* (sic) the last two are loaded, not unloaded */
    IMGSYS_UnitLoad(IMGSYS_UI_BUT_RIGHTCANCEL);
    IMGSYS_UnitLoad(IMGSYS_UI_BUT_PROBABILITY);
}

/* 0x0012f6d4 size 56
 * The title button atlas of the configured language. */
int GetGroupTitleImgType(void)
{
    static const uint8_t aImage[6] = { /* 0xb280c */
        IMGSYS_UI_TITLEMAIN_BUT_KOR_001,  IMGSYS_UI_TITLEMAIN_BUT_CN_S_001,
        IMGSYS_UI_TITLEMAIN_BUT_CN_T_001, IMGSYS_UI_TITLEMAIN_BUT_JP_001,
        IMGSYS_UI_TITLEMAIN_BUT_FRA_001,  IMGSYS_UI_TITLEMAIN_BUT_GER_001
    };
    int nLanguage = GetConfigLanguage();

    if (nLanguage >= 1 && nLanguage <= 6)
        return aImage[nLanguage - 1];
    return IMGSYS_UI_TITLEMAIN_BUT_ENG_001;
}

/* 0x0012f70c size 180 */
void IMGSYS_LoadTitleImg(void)
{
    IMGSYS_UnitLoad(IMGSYS_UI_TITLEMAIN_01);
    IMGSYS_UnitLoad(IMGSYS_UI_TITLEMAIN_02);
    IMGSYS_UnitLoad((unsigned)GetGroupTitleImgType());
}

/* 0x0012f7c0 size 124 */
void IMGSYS_UnLoadTitleImg(void)
{
    IMGSYS_UnitUnload(IMGSYS_UI_TITLEMAIN_01);
    IMGSYS_UnitUnload(IMGSYS_UI_TITLEMAIN_02);
    IMGSYS_UnitUnload((unsigned)GetGroupTitleImgType());
}

/* 0x0012f83c size 16 */
SGL_Texture *IMGSYS_GetGroup(int nImage)
{
    return gImgUI[nImage];
}

/* 0x0012f84c size 648
 * NULL while the image is not loaded and for the item icon atlases, which
 * have no table here. */
const GRPX_PART *IMGSYS_GetLoc(int nImage, int nLoc)
{
    const IMGSYS_LOCTABLE *pTable;

    /* PORT: the original did not check the ranges. */
    if (nImage < 0 || nImage >= IMGSYS_IMAGE_COUNT || gImgUI[nImage] == NULL)
        return NULL;
    pTable = &IMGSYS_locTable[nImage];
    if (nLoc < 0 || nLoc >= pTable->nCount)
        return NULL;
    return &pTable->pLoc[nLoc];
}
