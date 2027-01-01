/* shortcut_draw.c - SHORTCUT_Draw*, SHORTCUTPorting_* and CONVERTSKILL_*: the
 * shortcut buttons with skills and items. */
#include <stddef.h>

#include "game/char/char_extern.h"
#include "game/core/snasys.h"
#include "game/draw/spr_draw.h"
#include "game/event/trial.h"
#include "game/hud/hud.h"
#include "game/hud/hud_extern.h"
#include "game/hud/imgfont.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/state/clet.h"
#include "game/sgl/grp.h"
#include "game/sys/checktime.h"
#include "game/sys/color.h"

#define SNA_ITEM  1
#define SNA_SKILL 2
#define SNA_UI    8
#define SPRITE_EMPTY 0x93

#define ITEMFLAG_POTION    0x20 /* ITEMDATABASE nFlags: shares the cool time of potions */
#define ITEMCLASS_BUFFITEM 0x01 /* nClassMask: that of the items with a buff */
#define COOLTIME_POTION    165
#define COOLTIME_BUFFITEM  15

#define ITEM_TUTORIAL_POTION   5
#define TUTORIAL_USE_SKILL     5
#define TUTORIAL_USE_POTION    6

/* The sheets IMGSYS_UI_ICONSKILL75_00x. Icons 90..179 are on none: they are
 * looked up at their own number in the first. */
static const struct {
    int16_t nLast;
    int16_t nImage;
    int16_t nFirst; /* icon of loc 0 */
} s_aIconRange[] = {
    {14, IMGSYS_UI_ICONSKILL75_001, 0},      {29, IMGSYS_UI_ICONSKILL75_001, -4},
    {44, IMGSYS_UI_ICONSKILL75_002, 0x1c},   {59, IMGSYS_UI_ICONSKILL75_002, 0x18},
    {74, IMGSYS_UI_ICONSKILL75_003, 0x38},   {87, IMGSYS_UI_ICONSKILL75_003, 0x34},
    {89, IMGSYS_UI_ICONSKILL75_004, 0x58},   {179, IMGSYS_UI_ICONSKILL75_001, 0},
    {183, IMGSYS_UI_ICONSKILL75_001, 0xa5},  {185, IMGSYS_UI_ICONSKILL75_001, 0x96},
    {187, IMGSYS_UI_ICONSKILL75_002, 0xba},  {191, IMGSYS_UI_ICONSKILL75_002, 0xab},
    {195, IMGSYS_UI_ICONSKILL75_003, 0xc0},  {199, IMGSYS_UI_ICONSKILL75_003, 0xb1},
    {203, IMGSYS_UI_ICONSKILL75_004, 0xc6},
};

/* Name invented: the range of an icon, or -1 */
static int FindIconRange(int nIcon)
{
    /* the original compares unsigned: a negative icon is above all ranges */
    for (size_t i = 0; i < sizeof s_aIconRange / sizeof s_aIconRange[0]; i++)
        if ((unsigned)nIcon <= (unsigned)s_aIconRange[i].nLast)
            return (int)i;
    return -1;
}

/* 0x12fad4 size 204 */
int CONVERTSKILL_GetIconIndex(int nIcon)
{
    int i = FindIconRange(nIcon);

    return i < 0 ? -1 : nIcon - s_aIconRange[i].nFirst;
}

/* 0x12fba0 size 128 */
int CONVERTSKILL_GetIconGroup(int nIcon)
{
    int i = FindIconRange(nIcon);

    return i < 0 ? -1 : s_aIconRange[i].nImage;
}

/* 0x1d6d54 size 292: with the sprites of the phone version */
void SHORTCUT_Draw(const CHAR *pChar, const PLAYERSHORTCUT *pShortcut, int x, int y, int w, int h)
{
    (void)pChar;
    if (pShortcut != NULL && pShortcut->nType == CHAR_SHORTCUT_ITEM) {
        GRP_AddAlpha(25);
        SPR_Draw(SNASYS_GetSprite(SNA_UI, SPRITE_EMPTY), x + 5, y + 5);
        GRP_RemoveFilter();
        SPR_Draw(SNASYS_GetSprite(SNA_ITEM, pShortcut->nIcon), x + (w >> 1), y + (h >> 1));
        IMGFONT_DrawNumber((int)pShortcut->u.nCount, 0, x + 10, y + 19, 0, COLOR_nValue[0]);
    } else if (pShortcut != NULL && pShortcut->nType == CHAR_SHORTCUT_ACT) {
        SPR_Draw(SNASYS_GetSprite(SNA_SKILL, pShortcut->nIcon), x + 5, y + 5);
    } else if (pShortcut == NULL || pShortcut->nType == CHAR_SHORTCUT_NONE) {
        GRP_AddAlpha(50);
        SPR_Draw(SNASYS_GetSprite(SNA_UI, SPRITE_EMPTY), x + 5, y + 5);
        GRP_RemoveFilter();
    }
}

/* 0x1d68fc size 348: the part of the cool time that is left, as a pie made of
 * slices of 10 degrees; in the last two frames twelve rays over the button. */
void SHORTCUTPorting_Draw_CoolPie(int x, int y, int nEnd, int nNow, int nDuration)
{
    unsigned nAngle;

    if (nDuration < 1)
        return;
    nAngle = (unsigned)((nEnd - nNow) * 360 / nDuration);
    if (nAngle > 360)
        return;
    for (unsigned i = 0; i < nAngle; i += 10) {
        GRPX_Rotate = 180 - (int)i + (int)((180 + i) / 360) * 360;
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), x, y, IMGSYS_GetLoc(IMGSYS_UI_015, 0x18),
                      GRPX_ALIGN_CENTER, 1, 50);
        GRPX_Rotate = 0;
    }
    if (nEnd - 2 <= nNow) {
        for (int i = 0; i < 360; i += 30) {
            GRPX_Rotate = i;
            GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), x, y,
                          IMGSYS_GetLoc(IMGSYS_UI_015, 0x19), GRPX_ALIGN_CENTER, 1,
                          (nEnd - nNow) * 30);
            GRPX_Rotate = 0;
        }
    }
}

/* 0x1d6a58 size 324 */
void SHORTCUT_DrawCoolTime(CHAR *pChar, PLAYERSHORTCUT *pShortcut, int x, int y)
{
    int nEnd;
    int nDuration;

    if (pShortcut == NULL || pShortcut->nType == CHAR_SHORTCUT_NONE)
        return;
    if (SHORTCUT_GetState(pChar, pShortcut) == SHORTCUT_READY) {
        if (pShortcut->nReadyFrame != 0)
            pShortcut->nReadyFrame--;
        return;
    }
    if (pShortcut->nType == CHAR_SHORTCUT_ITEM) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(pShortcut->nID);

        if (pData->nFlags & ITEMFLAG_POTION) {
            nDuration = COOLTIME_POTION;
            nEnd = (int)CHECKTIME_nPotionTick;
        } else if (pData->nClassMask & ITEMCLASS_BUFFITEM) {
            nDuration = COOLTIME_BUFFITEM;
            nEnd = (int)CHECKTIME_nBuffItemTick;
        } else {
            return;
        }
    } else {
        ACT *pAct = pShortcut->u.pAct;

        if (pAct == NULL)
            return;
        nEnd = (int)pAct->nNextTime;
        nDuration = (int)CHAR_GetActionCoolTime(pChar, pAct);
        if (nDuration < 1)
            return;
    }
    if (nEnd >= (int)g_nGlobalCoolTimeCount)
        SHORTCUTPorting_Draw_CoolPie(x + 10, y + 18, nEnd, (int)g_nGlobalCoolTimeCount, nDuration);
}

/* 0x1d6b9c size 440: w and h are not used */
void SHORTCUTPorting_Draw(const CHAR *pChar, const PLAYERSHORTCUT *pShortcut, int x, int y, int w,
                          int h)
{
    (void)pChar;
    (void)w;
    (void)h;
    MENU_DrawLoc(IMGSYS_UI_015, 5, x, y, GRPX_ALIGN_CENTER, 1);
    MENU_DrawLoc(IMGSYS_UI_015, 0xb, x, y, GRPX_ALIGN_CENTER, 1);
    if (pShortcut == NULL)
        return;
    if (pShortcut->nType == CHAR_SHORTCUT_ITEM) {
        const int bOff = TRIAL_IsOn() && ITEMDATABASE_GET(pShortcut->nID)->nFlags & ITEMFLAG_POTION; /* PORT */

        ITEM_DrawByIDPorting(pShortcut->nID, x, y, pShortcut->u.nCount != 0 && !bOff ? 0 : 50, 0, 0);
        if (pShortcut->nID == ITEM_TUTORIAL_POTION && tutorialdraw && tutorialpotion &&
            tutorialstate == TUTORIAL_USE_POTION)
            TutorialSkillButtonDraw(x, y);
    } else if (pShortcut->nType == CHAR_SHORTCUT_ACT) {
        int nImage = CONVERTSKILL_GetIconGroup(pShortcut->nIcon);
        int nLoc = CONVERTSKILL_GetIconIndex(pShortcut->nIcon);

        if (nImage == -1 || nLoc == -1)
            return;
        GRPX_DrawPart(IMGSYS_GetGroup(nImage), x, y, IMGSYS_GetLoc(nImage, nLoc),
                      GRPX_ALIGN_CENTER, 1, 20);
        if (tutorialdraw && tutorialstate == TUTORIAL_USE_SKILL)
            TutorialSkillButtonDraw(x, y);
    }
}
