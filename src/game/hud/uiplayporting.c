/* uiplayporting.c - UIPlayPorting_*: draws the on-screen display. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/bossparry.h"
#include "game/char/char_extern.h"
#include "game/char/mastermode.h"
#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/draw/draw_extern.h"
#include "game/event/trial.h"
#include "game/hud/controllayout.h"
#include "game/hud/bossparrydraw.h"
#include "game/hud/fightinfo.h"
#include "game/hud/hud.h"
#include "game/hud/hud_extern.h"
#include "game/hud/instantmsg.h"
#include "game/hud/lifebar.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uiporting.h"

unsigned char UIPlayPorting_bDrawFlag; /* a frame was drawn; cleared by every screen above it */

#define CENTER GRPX_ALIGN_CENTER

#define GAUGES_WIDER 12 /* PORT: DrawGauges */

#define SYMBOL_HARD_MONSTER 0x38 /* SYMBOLBASE: put before the name */

/* locs of IMGSYS_UI_015 */
#define LOC_MENU         0
#define LOC_SAVE         1
#define LOC_SWAP         3
#define LOC_GLOW         4
#define LOC_COUNTBACK    0xa
#define LOC_GLOW_SKILL   0x11
#define LOC_PAD          0x13
#define LOC_SKILLPOINT   0x1a
#define LOC_STATUSPOINT  0x1b

/* Name invented: the lesson asks for this button: it flashes */
static int IsLessonFlash(int bLesson)
{
    return tutorialdraw && bLesson && TutorialDescription() && g_nGlobalFrame % 10 < 4;
}

/* Name invented: the name of a key on a small plate; for PCs only */
void UIPlayPorting_DrawKeyName(const char *szKey, int x, int y)
{
    if (!APP_IsGooglePlayGamesPC())
        return;
    MENU_DrawLoc(IMGSYS_UI_015, LOC_COUNTBACK, x, y, CENTER, 1);
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    GRPX_DrawStringWithFont(szKey, x, y - (int)(GRPX_GetFontHeight(0) / 2), CENTER, 0);
}

/* ---- PORT: controls with a size chosen by the player ------------------------------ */

/* CONTROLLAYOUT_* of a control of the UI or of the virtual key layer, or -1 */
static int GetLayoutControl(int64_t nID)
{
    if (nID >= UIPLAY_ID_SKILL && nID < UIPLAY_ID_SKILL + UIPLAY_SKILL_COUNT)
        return CONTROLLAYOUT_SKILL + (int)(nID - UIPLAY_ID_SKILL);
    if (nID >= UIPLAY_ID_EXTRA && nID < UIPLAY_ID_EXTRA + CONTROLLAYOUT_EXTRA_COUNT)
        return CONTROLLAYOUT_EXTRA + (int)(nID - UIPLAY_ID_EXTRA);
    switch (nID) {
    case UIPLAY_ID_SAVE:
        return CONTROLLAYOUT_SAVE;
    case UIPLAY_ID_MENU:
        return CONTROLLAYOUT_MENU;
    case UIPLAY_ID_SWAP:
        return CONTROLLAYOUT_SWAP;
    case UIPLAY_ID_PARRY:
        return CONTROLLAYOUT_PARRY;
    case UIPLAY_ID_MINIMAP:
        return CONTROLLAYOUT_MAP;
    case UIPLAY_ID_OK:
        return CONTROLLAYOUT_OK;
    case UIPLAY_ID_DIRECTION:
    case UIPLAY_ID_RIGHT:
    case UIPLAY_ID_DOWN:
    case UIPLAY_ID_LEFT:
    case UIPLAY_ID_UP:
        return CONTROLLAYOUT_PAD;
    default:
        return -1;
    }
}

/* From here on all is drawn nPercent as large around the middle of *pRect, which becomes what it
 * would be at 100 percent: the code that draws a control knows no other size */
static void ZoomRect(UIRECT *pRect, int nPercent)
{
    GRPX_ZOOM zoom;

    if (nPercent == 100)
        return;
    zoom.nX = (int)(pRect->nX + (pRect->nW >> 1));
    zoom.nY = (int)(pRect->nY + (pRect->nH >> 1));
    zoom.nPercent = nPercent;
    pRect->nW = pRect->nW * 100 / nPercent;
    pRect->nH = pRect->nH * 100 / nPercent;
    pRect->nX = zoom.nX - (pRect->nW >> 1);
    pRect->nY = zoom.nY - (pRect->nH >> 1);
    GRPX_SetZoom(zoom);
}

/* The size and the opacity of a control, until EndControl. Result 0: it is hidden */
static int BeginControl(UIRECT *pRect, int64_t nID)
{
    const int nControl = GetLayoutControl(nID);

    if (nControl < 0)
        return 1;
    if (CONTROLLAYOUT_Get(nControl).bHidden)
        return 0;
    ZoomRect(pRect, CONTROLLAYOUT_Get(nControl).nPercent);
    GRPX_SetOpacity(CONTROLLAYOUT_Get(nControl).nOpacity);
    return 1;
}

static void EndControl(void)
{
    GRPX_SetZoom(GRPX_ZOOM_NONE);
    GRPX_SetOpacity(100);
}

/* Name invented: name, level and life of what the active player attacks */
static void DrawTarget(const UIRECT *pRect, int x)
{
    CHAR    *pTarget = PLAYER_pActivePlayer->pTarget;
    int      y = (int)pRect->nY;
    char     szText[128]; /* PORT: the original has 128 bytes and no limit */
    uint32_t nColor;

    if (pTarget == NULL || pTarget->nTeam == PLAYER_pActivePlayer->nTeam)
        return;
    nColor = UIPlay_GetMonNameColor(PLAYER_pMainPlayer, pTarget);
    MENU_DrawLoc(IMGSYS_UI_014, 0, x, (int)(pRect->nY + (pRect->nH >> 1)), CENTER, 1);
    /* PORT: with numbers; the original has UIPorting_DrawMonHP, 225 wide, at the same place */
    LIFEBAR_DrawEnemy(pTarget->nLife, CHAR_GetAttr(pTarget, CHAR_ATTR_MAX_HP), x, y + 0x1d);
    if (pTarget->nTownFlags & CHAR_TOWNFLAG_HARD)
        snprintf(szText, sizeof szText, "%s %s (Lv.%d)",
                 MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_HARD_MONSTER)->nText),
                 CHAR_GetName(pTarget), pTarget->nLevel);
    else
        snprintf(szText, sizeof szText, "%s (Lv.%d)", CHAR_GetName(pTarget), pTarget->nLevel);
    GRPX_SetFontColor(nColor);
    GRPX_DrawStringWithFont(szText, x, y + 10, CENTER, 1);
    if (MONDATABASE_GET(pTarget->nID)->nFlags != 0) /* a boss */
        MENU_DrawLoc(IMGSYS_UI_014, 6, x, y + 0x50, CENTER, 1);
    if (BOSSPITY_IsCounted(pTarget)) { /* PORT: how near its guaranteed drop is */
        snprintf(szText, sizeof szText, "Guaranteed %sdrop %d/%d",
                 ITEMSYSTEM_HasFixedEquip(pTarget->nID) ? "epic " : "", BOSSPITY_GetCount(pTarget->nID), BOSSPITY_KILLS);
        FIGHTINFO_DrawNote(szText, x, y + 0x5f);
    }
}

static const char *const s_aShortcutKey[UIPLAY_SKILL_COUNT] = {"1", "2", "3", "7", "8", "9"};

/* Name invented: a shortcut button; nSlot 0..5, PORT: and 6..11 of the ones that were added */
static void DrawShortcutButton(const ControlObject *pButton, const UIRECT *pRect, int nSlot, int x,
                               int y)
{
    PLAYERSHORTCUT *pShortcut = &PLAYER_ShortcutBar[(PLAYER_nShortcutIndex + nSlot) % CHAR_SHORTCUT_COUNT];

    if (!t_hpsaveinfo && nSlot == 0) {
        if (Tutorialpotioncheck()) {
            tutorialhpotioncheck = 1;
        } else {
            tutorialhpotioncheck = 0;
            tutorialpotion = 0;
        }
    }
    SHORTCUTPorting_Draw(PLAYER_pActivePlayer, pShortcut, x, y, (int)pRect->nW, (int)pRect->nH);
    SHORTCUT_DrawCoolTime(PLAYER_pShortcutPlayer, pShortcut, x, y);
    if (ControlObject_GetValue(pButton) == 1)
        MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW_SKILL, x, y, CENTER, 2);
    if (pShortcut->nType == CHAR_SHORTCUT_ITEM && pShortcut->u.nCount != 0) {
        MENU_DrawLoc(IMGSYS_UI_015, LOC_COUNTBACK, x + 0x20, y + 0x17, CENTER, 1);
        GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
        UIPorting_DrawNumber(pShortcut->u.nCount, x + 0x21, y + 0xb, CENTER, 0);
    }
    UIPlayPorting_DrawKeyName(nSlot < UIPLAY_SKILL_COUNT ? s_aShortcutKey[nSlot]
                                                         : CONTROLLAYOUT_GetExtraKeyName(nSlot - UIPLAY_SKILL_COUNT),
                              x, (int)pRect->nY + 8);
}

/* PORT: life, mana and experience of a party member in the colors of LIFEBAR_Draw. They cover
 * the original's (UIPorting_DrawHP, _DrawMP and _DrawExp) together with their place in the
 * frame. The active one has only its experience here, the rest is in the large bars.
 * x, y: where the original's begin */
static void DrawGauges(CHAR *pChar, int x, int y, int bSmall)
{
    const int nWide = bSmall ? 10 : GAUGES_WIDER;
    const int nLength = (bSmall ? 34 : 45) + nWide;
    const int nHeight = bSmall ? 5 : 7;
    const int nStep = nHeight + 2;
    const int nExperience = CHAR_GetExperience(pChar), nNext = CHAR_GetNextExperience(pChar);

    x -= nWide;
    UI_FillSmoothRect(x - 4, y - 4, nLength + 8, 3 * nStep + 6, 6, nLength + 8, 0xc3c8de, 0x565b7e, 100);
    UI_FillSmoothRect(x - 3, y - 3, nLength + 6, 3 * nStep + 4, 5, nLength + 6, 0x0c0a14, 0x0c0a14, 100);
    if (!bSmall) {
        char szText[16];

        snprintf(szText, sizeof szText, "XP %d%%", nNext > 0 ? (int)((int64_t)nExperience * 100 / nNext) : 0);
        LIFEBAR_DrawSmall(LIFEBAR_EXPERIENCE, nExperience, nNext, x, y, nLength, 3 * nStep - 2);
        FIGHTINFO_DrawNumbers(szText, x + nLength / 2, y + (3 * nStep - 2) / 2);
        return;
    }
    LIFEBAR_DrawSmall(LIFEBAR_LIFE, pChar->nLife, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP), x, y, nLength, nHeight);
    LIFEBAR_DrawSmall(LIFEBAR_MANA, pChar->nMana, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP), x, y + nStep, nLength, nHeight);
    LIFEBAR_DrawSmall(LIFEBAR_EXPERIENCE, nExperience, nNext, x, y + 2 * nStep, nLength, nHeight);
}

/* Name invented: a party member; the active one is larger */
static void DrawPortrait(const ControlObject *pButton, int nIndex, int x, int y)
{
    static const int8_t s_aGlowAlpha[6] = {30, 55, 70, 80, 70, 55};
    int   nActive;
    int   bSmall;
    int   nLife;
    int   nBarX, nBarY;
    CHAR *pChar;

    if (PARTY_FindMember(PLAYER_pActivePlayer, &nActive) == NULL)
        return;
    pChar = PARTY_GetMember(nIndex);
    if (pChar == NULL)
        return;
    bSmall = nActive != nIndex;
    if (!bSmall)
        x -= 13;
    MENU_DrawLoc(IMGSYS_UI_015, bSmall ? 0xc : 0x15, x, y, CENTER, 1);
    UIPortrait_DrawPortPlayUI(pChar, x, y, bSmall ? 5 : 4);
    MENU_DrawLoc(IMGSYS_UI_015, bSmall ? 0x12 : 0x16, x, y, CENTER, 1);

    nLife = pChar->nLife;
    nBarX = x - (bSmall ? 0x1b : 0x26);
    nBarY = y + (bSmall ? 0x13 : 0x1a);
    DrawGauges(pChar, nBarX, nBarY, bSmall);
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
    UIPorting_DrawNumber(pChar->nLevel, x + (bSmall ? 0x15 : 0x1a), y + (bSmall ? 0xe : 0x12),
                         CENTER, bSmall ? 4 : 0);

    /* a quarter of the life or less: it glows red */
    if (nLife > 0 && CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) / nLife > 3) {
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_014), x, y,
                      IMGSYS_GetLoc(IMGSYS_UI_014, bSmall ? 5 : 4), CENTER, 2,
                      s_aGlowAlpha[(uint64_t)(g_nGlobalFrame >> 1) % 6]);
        if (!tutorialpotion && tutorialhpotioncheck && !t_hpsaveinfo &&
            PLAYER_pMainPlayer->nLevel < 10) {
            if (tutorialstate != 6) {
                Tutorialaddstate(tutorialstate);
                tutorialstate = 6;
            }
            tutorialpotion = 1;
            tutorialdraw = 1;
        }
    }
    if (MENU_IsPressed(pButton))
        MENU_DrawLoc(IMGSYS_UI_015, bSmall ? 0x14 : 0x17, x, y - (bSmall ? 0xc : 0x10), CENTER, 2);
}

/* Name invented: one control of the UI layer */
static void DrawUIControl(const ControlObject *pControl)
{
    UIRECT  rect = ControlObject_GetRelativeRect(pControl);
    int     x = (int)(rect.nX + (rect.nW >> 1));
    int     y = (int)(rect.nY + (rect.nH >> 1));
    int64_t nID = ControlObject_GetID(pControl);

    if (!BeginControl(&rect, nID)) /* PORT */
        return;
    switch (nID) {
    case UIPLAY_ID_SAVE:
        MENU_DrawLoc(IMGSYS_UI_015, LOC_SAVE, x, y, CENTER, 1);
        if (MENU_IsPressed(pControl)) {
            if (tutorialstate == 1)
                tutorialdraw = 0;
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW, x, y, CENTER, 2);
        } else if (IsLessonFlash(tutorialstate == 1)) {
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW, x, y, CENTER, 2);
        }
        break;
    case UIPLAY_ID_MENU:
        MENU_DrawLoc(IMGSYS_UI_015, LOC_MENU, x, y, CENTER, 1);
        if (MENU_IsPressed(pControl) || IsLessonFlash(tutorialstate == 10 || tutorialstate == 7))
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW, x, y, CENTER, 2);
        break;
    case UIPLAY_ID_TARGET:
        DrawTarget(&rect, x);
        break;
    case UIPLAY_ID_MINIMAP:
        UIPlay_DrawMinimap();
        /* PORT: the key of the world map */
        UIPlayPorting_DrawKeyName(UIPLAY_KEY_WORLDMAP_NAME, x, (int)(rect.nY + rect.nH));
        break;
    case UIPLAY_ID_PARRY: /* PORT */
        if (BOSSPARRY_IsFight()) {
            BOSSPARRYPORTING_DrawButton(x, y, ControlObject_GetValue(pControl) == 1, 0);
            UIPlayPorting_DrawKeyName("F", x, (int)rect.nY + 8);
        }
        break;
    case UIPLAY_ID_SWAP:
        MENU_DrawLoc(IMGSYS_UI_015, LOC_SWAP, x, y, CENTER, 1);
        if (ControlObject_GetValue(pControl) == 1)
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW, x, y, CENTER, 2);
        break;
    default:
        if (nID >= UIPLAY_ID_SKILL && nID < UIPLAY_ID_SKILL + UIPLAY_SKILL_COUNT)
            DrawShortcutButton(pControl, &rect, (int)nID - UIPLAY_ID_SKILL, x, y);
        else if (nID >= UIPLAY_ID_EXTRA && nID < UIPLAY_ID_EXTRA + CONTROLLAYOUT_EXTRA_COUNT) /* PORT */
            DrawShortcutButton(pControl, &rect, (int)nID - UIPLAY_ID_EXTRA + UIPLAY_SKILL_COUNT, x, y);
        else if (nID >= UIPLAY_ID_PORTRAIT && nID < UIPLAY_ID_PORTRAIT + PARTY_MAX)
            DrawPortrait(pControl, (int)nID - UIPLAY_ID_PORTRAIT, x, y);
        break;
    }
    EndControl(); /* PORT */
}

/* Name invented: the round light over the whole pad */
static void DrawPadGlow(int x, int y)
{
    GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_002), x, y, IMGSYS_GetLoc(IMGSYS_UI_002, 0x15), CENTER,
                  2, 30);
}

/* The four arrows of the pad, from UIPLAY_ID_RIGHT on */
static const struct {
    int8_t      nCode;    /* KEY_* */
    uint8_t     nLoc;     /* 0xb3660 */
    uint8_t     nPressed; /* 0xb366c */
    const char *szKey;
} s_aArrow[4] = {{KEY_RIGHT, 7, 0xe, "D"},
                 {KEY_DOWN, 9, 0x10, "S"},
                 {KEY_LEFT, 6, 0xd, "A"},
                 {KEY_UP, 8, 0xf, "W"}};

/* Name invented: one control of the virtual key layer */
static void DrawVirtualKey(const ControlObject *pControl)
{
    UIRECT rect = ControlObject_GetRelativeRect(pControl);
    int    x = (int)(rect.nX + (rect.nW >> 1));
    int    y = (int)(rect.nY + (rect.nH >> 1));
    int    nID = (int)ControlObject_GetID(pControl);
    int    nArrow = nID - UIPLAY_ID_RIGHT;

    if (!BeginControl(&rect, nID)) /* PORT */
        return;
    if (nID == UIPLAY_ID_DIRECTION) {
        MENU_DrawLoc(IMGSYS_UI_015, LOC_PAD, x, y, CENTER, 1);
        if (IsLessonFlash(tutorialstate == 0))
            DrawPadGlow(x, y);
        if (KEY_bPressed) {
            if (tutorialstate == 0)
                tutorialstate = 1;
            DrawPadGlow(x, y);
        }
    } else if (nID == UIPLAY_ID_OK) {
        MENU_DrawLoc(IMGSYS_UI_014, 2, x, y, CENTER, 1);
        if (IsLessonFlash(tutorialstate == 4))
            MENU_DrawLoc(IMGSYS_UI_014, 3, x, y, CENTER, 2);
        if (tutorialdraw && t_dealercheck && tutorialstate == 0xe)
            TutorialDescription();
        if (IsLessonFlash(t_barricadecheck && tutorialstate == 0xd))
            MENU_DrawLoc(IMGSYS_UI_014, 3, x, y, CENTER, 2);
        if (ControlObject_GetValue(pControl) == 1)
            MENU_DrawLoc(IMGSYS_UI_014, 3, x, y, CENTER, 2);
        UIPlayPorting_DrawKeyName("5", x, (int)rect.nY + 0xc);
    } else if (nArrow >= 0 && nArrow < 4) {
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), x, y,
                      IMGSYS_GetLoc(IMGSYS_UI_015, s_aArrow[nArrow].nLoc), CENTER, 1, 25);
        UIPlayPorting_DrawKeyName(s_aArrow[nArrow].szKey, x, y);
        if (KEY_bPressed && KEY_nCode == s_aArrow[nArrow].nCode)
            MENU_DrawLoc(IMGSYS_UI_015, s_aArrow[nArrow].nPressed, x, y, CENTER, 2);
    }
    EndControl(); /* PORT */
}

/* PORT: see hud.h */
void UIPlayPorting_DrawSample(int nControl, const UIRECT *pRect, int nPercent, int nOpacity, int bLit)
{
    static const int8_t s_aArrowPlace[4][2] = {{76, 0}, {0, 76}, {-76, 0}, {0, -76}}; /* as s_aArrow */
    const int x = (int)(pRect->nX + (pRect->nW >> 1));
    const int y = (int)(pRect->nY + (pRect->nH >> 1));
    UIRECT    rect = *pRect;

    ZoomRect(&rect, nPercent);
    GRPX_SetOpacity(nOpacity);
    switch (nControl) {
    case CONTROLLAYOUT_PAD:
        MENU_DrawLoc(IMGSYS_UI_015, LOC_PAD, x, y, CENTER, 1);
        for (int i = 0; i < 4; i++) {
            const int nX = x + s_aArrowPlace[i][0], nY = y + s_aArrowPlace[i][1];

            GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), nX, nY, IMGSYS_GetLoc(IMGSYS_UI_015, s_aArrow[i].nLoc),
                          CENTER, 1, 25);
            UIPlayPorting_DrawKeyName(s_aArrow[i].szKey, nX, nY);
        }
        if (bLit)
            DrawPadGlow(x, y);
        break;
    case CONTROLLAYOUT_OK:
        MENU_DrawLoc(IMGSYS_UI_014, 2, x, y, CENTER, 1);
        if (bLit)
            MENU_DrawLoc(IMGSYS_UI_014, 3, x, y, CENTER, 2);
        UIPlayPorting_DrawKeyName("5", x, (int)rect.nY + 0xc);
        break;
    case CONTROLLAYOUT_SWAP:
    case CONTROLLAYOUT_SAVE:
    case CONTROLLAYOUT_MENU:
        MENU_DrawLoc(IMGSYS_UI_015,
                     nControl == CONTROLLAYOUT_SWAP   ? LOC_SWAP
                     : nControl == CONTROLLAYOUT_SAVE ? LOC_SAVE
                                                      : LOC_MENU,
                     x, y, CENTER, 1);
        if (bLit)
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW, x, y, CENTER, 2);
        break;
    case CONTROLLAYOUT_PARRY:
        BOSSPARRYPORTING_DrawButton(x, y, bLit, 1);
        UIPlayPorting_DrawKeyName("F", x, (int)rect.nY + 8);
        break;
    case CONTROLLAYOUT_MAP:
        GRPX_FillRectRGBAlpha((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH, 0x80, 0x80, 0x80, 51);
        UIPlay_DrawMinimapFrame((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH);
        MENU_DrawLoc(IMGSYS_UI_002, 7, x, y, CENTER, 1);
        UIPlayPorting_DrawKeyName(UIPLAY_KEY_WORLDMAP_NAME, x, (int)(rect.nY + rect.nH));
        break;
    default:
        SHORTCUTPorting_Draw(NULL, NULL, x, y, (int)rect.nW, (int)rect.nH);
        if (bLit)
            MENU_DrawLoc(IMGSYS_UI_015, LOC_GLOW_SKILL, x, y, CENTER, 2);
        UIPlayPorting_DrawKeyName(nControl >= CONTROLLAYOUT_EXTRA
                                      ? CONTROLLAYOUT_GetExtraKeyName(nControl - CONTROLLAYOUT_EXTRA)
                                      : s_aShortcutKey[nControl - CONTROLLAYOUT_SKILL],
                                  x, (int)rect.nY + 8);
        break;
    }
    EndControl();
}

/* Name invented: next to the active portrait: points to spend, buffs */
static void DrawActivePlayerInfo(void)
{
    ControlObject *pPortrait;
    UIRECT         rect;
    int            nActive = 0;
    int            nFrame = (int)(g_nGlobalCoolTimeCount % 15);
    int            x, y;
    int            nPointX, nPointY, nBuffY;

    PARTY_FindMember(PLAYER_pActivePlayer, &nActive);
    if (nActive < 0 || nActive >= PARTY_MAX)
        nActive = 0;
    pPortrait = ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_PORTRAIT + nActive);
    if (pPortrait == NULL) /* PORT: check added */
        return;
    rect = ControlObject_GetRelativeRect(pPortrait);
    x = (int)rect.nX;
    y = (int)rect.nY;
    nPointX = x - 0x46;
    nPointY = y + 0x1a;
    nBuffY = y + (int)rect.nH - 0x13;
    if (nActive == 0) { /* PORT: the large bars are at that place */
        LIFEBAR_GetFreePlace(&nPointX, &nPointY);
        nPointY -= 7;
        nBuffY = LIFEBAR_GetBottom() + 6;
    }
    if (CHAR_GetStatusPoint(PLAYER_pActivePlayer) > 0 && nFrame < 11)
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), nPointX, nPointY,
                      IMGSYS_GetLoc(IMGSYS_UI_015, LOC_STATUSPOINT), CENTER, 1, 100 - nFrame * 10);
    if (CHAR_GetSkillPoint(PLAYER_pActivePlayer) > 0 && nFrame < 11)
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_015), nPointX, nPointY + 0xe,
                      IMGSYS_GetLoc(IMGSYS_UI_015, LOC_SKILLPOINT), CENTER, 1, 100 - nFrame * 10);
    UIPlayPorting_DrawBuffInfo(PLAYER_pActivePlayer, x - 0x2a - GAUGES_WIDER, nBuffY); /* PORT */
}

/* 0x16ea00 size 5000 */
void UIPlayPorting_Draw(void)
{
    FIGHTINFO_Draw(); /* PORT */
    BOSSPARRYPORTING_Draw(); /* PORT */
    TRIAL_Draw(); /* PORT */
    if (MAPITEMSYSTEM_nCount > 0)
        MAPITEMSYSTEM_DrawMsg();
    if (MAPITEMSYSTEM_IsPickupMsgOn())
        MAPITEMSYSTEM_DrawPickupMsg();
    if (CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_OK)) { /* PORT: the shade in the corner behind it */
        GRPX_SetOpacity(CONTROLLAYOUT_Get(CONTROLLAYOUT_OK).nOpacity);
        MENU_DrawLoc(IMGSYS_UI_014, 1, SGL_GetScreenWidth() - 0x114, SGL_GetScreenHeight() - 0x10b,
                     GRPX_ALIGN_LEFT, 1);
        EndControl();
    }
    for (ControlObject *p = ControlObject_GetHead(InputLayer_GetUI()); p != NULL;
         p = ControlObject_GetNext(p))
        DrawUIControl(p);
    for (ControlObject *p = ControlObject_GetHead(InputLayer_GetVirtualKey()); p != NULL;
         p = ControlObject_GetNext(p))
        DrawVirtualKey(p);
    DrawActivePlayerInfo();
    if (PLAYER_pActivePlayer != NULL) /* PORT */
        LIFEBAR_Draw(PLAYER_pActivePlayer);
    INSTANTMSGSYSTEM_Draw();
    if (tutorialdraw && tutorialstate == 3)
        TutorialDescription();
}

/* 0x16fe64 size 268: one that ends soon blinks */
void UIPlayPorting_DrawBuffInfo(const CHAR *pChar, int x, int y)
{
    int bBlink = (g_nGlobalCoolTimeCount & 2) != 0;

    for (const BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pBuff = pBuff->pNext) {
        int nIcon = BUFFDATABASE_GET(pBuff->nID)->nIcon;

        if (nIcon < 0)
            continue;
        if (nIcon < 0x55)
            nIcon = 0x54;
        if (pBuff->nDuration - pBuff->nFrame > 30 || !bBlink)
            MENU_DrawLoc(IMGSYS_UI_ICONSKILL75_004, nIcon - 0x54, x, y, GRPX_ALIGN_LEFT, 1);
        x -= 27;
    }
}
