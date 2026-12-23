/* uiworldmap.c - UIWorldMap_* and the scene WORLDMAP: the picture of the world with
 * the area the player is in; a mark can be moved from area to area.
 *
 * PORT: the look of the screen. It is a leftover of the version for older phones: the
 * original draws it with GRP into the software frame buffer, which it never shows after
 * that (no GRPX_Start), at places of the 960 pixel wide user interface, partly outside
 * that buffer, and through a window of 220 x 198 pixels that moves over the picture.
 * One saw the play screen standing still. Here the picture is a texture, shown whole, and
 * everything is drawn with GRPX. What the keys and arrows do is as in the original. */
#include <stddef.h>
#include <stdio.h>

#include "game/core/map.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/app.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/control.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/state/state_extern.h"
#include "game/worldmap/uiworldmap.h"
#include "game/worldmap/worldmap_extern.h"
#include "game/worldmap/worldmap_picture.h"

#define TEXTDATA_NO_WORLDMAP 0x5d

/* PORT: places, in pixels of the 640 high user interface */
#define MAP_MARGIN_Y 33  /* above and below the picture */
#define MAP_FRAME    5
#define PAD_SIZE     252 /* the pad of the play screen: UIPLAY_ID_DIRECTION */
#define PANEL_MARGIN 16
#define PANEL_Y      108 /* below the back button */
#define PANEL_FONT   1
#define HERE_FONT    0
#define PANEL_INSET  18

/* Locs of IMGSYS_UI_015 and _002, as on the play screen */
#define LOC_PAD  0x13
#define LOC_HERE 7 /* the player on the small map */
#define HERE_SCALE 200

WORLDMAPNODE *g_psWorldmapBuilder;

static ControlObject *s_pMain;                              /* 0x2ea858 */
static ControlObject *s_apDirection[WORLDMAP_LINK_COUNT];   /* 0x2ea860 */
static ControlObject *s_pMap;                               /* PORT: the picture */
static SPR           *s_pSprite;                            /* 0x2ea888 */
static int            s_nMapScale;                          /* PORT: percent */

static ControlObject *s_pSceneBase;                         /* 0x305fc0 */
static ControlObject *s_pSceneClose;                        /* 0x305fc8 */
static ControlObject *s_pSceneMain;                         /* 0x305fd0 */

/* ---- UIWorldMap ------------------------------------------------------------------ */

/* PORT: chooses the area under a point of the screen. Of areas that lie over each other
 * the one with the nearer middle counts, of its maps the first in the table. */
static void UIWorldMap_ChooseAt(int64_t nScreenX, int64_t nScreenY)
{
    const UIRECT  rect = ControlObject_GetAbsoluteRect(s_pMap);
    WORLDMAPNODE *pBest = NULL;
    int           nBest = 0;
    int           x, y;

    if (s_nMapScale <= 0) {
        return;
    }
    x = (int)(nScreenX - rect.nX) * 100 / s_nMapScale;
    y = (int)(nScreenY - rect.nY) * 100 / s_nMapScale;
    for (int i = 0; i < WORLDMAPBUILDER_GetCount(); i++) {
        WORLDMAPNODE *pNode = WORLDMAPBUILDER_Find((uint64_t)i);
        int           nX, nY, nDistance;

        if (!WORLDMAPPICTURE_HasPixel(pNode->nSprite, x, y) ||
            !WORLDMAPPICTURE_GetCenter(pNode->nSprite, &nX, &nY)) {
            continue;
        }
        nDistance = (nX - x) * (nX - x) + (nY - y) * (nY - y);
        if (pBest == NULL || nDistance < nBest) {
            pBest = pNode;
            nBest = nDistance;
        }
    }
    if (pBest != NULL) {
        WORLDMAPNODE *pHere = WORLDMAPBUILDER_FindByMapID(MAP_nID);

        /* the player's own area: the map the player is on */
        g_psWorldmapBuilder = pHere != NULL && pHere->nSprite == pBest->nSprite ? pHere : pBest;
    }
}

/* PORT: a touch of the picture */
static int64_t UIWorldMap_MapControlProc(ControlObject *pControl, int64_t nEvent,
                                         const TOUCHPOINT *pPoint, void *pParam)
{
    (void)pControl;
    (void)pParam;
    if (nEvent == CONTROL_EVENT_PRESS && pPoint != NULL) {
        UIWorldMap_ChooseAt(pPoint->nX, pPoint->nY);
    }
    return CONTROL_HANDLED;
}

/* PORT: the picture in the middle of the screen, the arrows to the right of it, placed
 * as in the pad of the play screen */
static void UIWorldMap_Layout(void)
{
    static const int16_t anPlace[WORLDMAP_LINK_COUNT][4] = { /* as in UIPlay_Create */
        { 15, 81, 70, 90 }, { 167, 81, 70, 90 }, { 81, 15, 90, 70 }, { 81, 167, 90, 70 }
    };
    const int nScreenW = (int)SGL_GetScreenWidth();
    const int nScreenH = (int)SGL_GetScreenHeight();
    const int nPicW = WORLDMAPPICTURE_GetWidth();
    const int nPicH = WORLDMAPPICTURE_GetHeight();
    int       nW, nH, nRight, nPadX;

    s_nMapScale = nPicH != 0 ? (nScreenH - 2 * MAP_MARGIN_Y) * 100 / nPicH : 0;
    nW = nPicW * s_nMapScale / 100;
    nH = nPicH * s_nMapScale / 100;
    ControlObject_SetRect(s_pMap, (nScreenW - nW) / 2, (nScreenH - nH) / 2, nW, nH);
    nRight = (nScreenW + nW) / 2 + MAP_FRAME;
    nPadX = nRight + (nScreenW - nRight - PAD_SIZE) / 2;
    for (int i = 0; i < WORLDMAP_LINK_COUNT; i++) {
        ControlObject_SetRect(s_apDirection[i], nPadX + anPlace[i][0],
                              nScreenH - PAD_SIZE + anPlace[i][1], anPlace[i][2], anPlace[i][3]);
    }
}

/* 0x17d8a0 size 324: one of the four arrows */
static int64_t UIWorldMap_ButtonDirExe(ControlObject *pControl)
{
    const int64_t nLink = UI_GetChildIndex(pControl, s_pMain);
    WORLDMAPNODE *pNode;

    /* PORT: the original reads the links of NULL when the map is on no area */
    if (nLink < 0 || nLink >= WORLDMAP_LINK_COUNT || g_psWorldmapBuilder == NULL) {
        return CONTROL_HANDLED;
    }
    pNode = WORLDMAPBUILDER_Get(g_psWorldmapBuilder, (unsigned)nLink);
    if (pNode != NULL) {
        g_psWorldmapBuilder = pNode;
    }
    return CONTROL_HANDLED;
}

/* 0x17d9e4 size 96: closes the world map and opens the small map. PORT: the latter is
 * always there and stays as it is; the original's button for this is left out, the keys
 * remain. */
static void UIWorldMap_ButtonMiniMapExe(void)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlay_i8MapMode = UIPLAY_MAP_SMALL;
}

/* 0x17d710 size 400 */
void UIWorldMap_CreateMainControl(ControlObject *pParent)
{
    s_pMain = pParent;
    for (int i = 0; i < WORLDMAP_LINK_COUNT; i++) {
        s_apDirection[i] = ControlButton_Create(pParent, UIWorldMap_ButtonDirExe);
        ControlObject_SetControlEventCallType(s_apDirection[i], CONTROL_CALL_ON_RELEASE);
    }
    s_pMap = ControlButton_Create(pParent, NULL);
    ControlObject_SetControlProc(s_pMap, UIWorldMap_MapControlProc);
    UIWorldMap_Layout();
}

/* 0x17da44 size 268 */
void UIWorldMap_Enter(void)
{
    s_pSprite = NULL;
    if (!UTIL_LoadSpriteListFromResource("i_worldmap.dat", &s_pSprite, 0, WORLDMAP_SPRITE_COUNT)) {
        g_psWorldmapBuilder = NULL; /* PORT: the original keeps the freed node of last time */
        return;
    }
    WORLDMAPPICTURE_Create(s_pSprite, WORLDMAP_SPRITE_COUNT);
    UIWorldMap_Layout();
    WORLDMAPBUILDER_Maker();
    g_psWorldmapBuilder = WORLDMAPBUILDER_FindByMapID(MAP_nID);
    if (g_psWorldmapBuilder == NULL) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_WORLDMAP, 0, NULL, 0);
    }
}

/* 0x17dbf4 size 60 */
void UIWorldMap_Exit(void)
{
    WORLDMAPPICTURE_Destroy();
    if (s_pSprite != NULL) {
        SNASYS_UnloadSpriteList(&s_pSprite, WORLDMAP_SPRITE_COUNT);
        s_pSprite = NULL;
    }
    WORLDMAPBUILDER_Destroy();
    g_psWorldmapBuilder = NULL; /* PORT: points to a freed node in the original */
}

/* 0x17dc30 size 12: moved the window over the picture. PORT: nothing to do. */
void UIWorldMap_Process(void)
{
}

/* PORT: the name of a map as the rest of the game shows it; the names in the table of
 * the world map are Korean only */
static const char *UIWorldMap_GetName(int nMapID)
{
    return MEMORYTEXT_GetText(MAPINFOBASE_GET(nMapID)->nNameText);
}

/* PORT: the mark of the player, twice as large as on the small map; its tip is at (x, y) */
static void UIWorldMap_DrawHere(int x, int y)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(IMGSYS_UI_002, LOC_HERE);
    const intptr_t   nOldScale = GRPX_Scale;

    GRPX_Scale = HERE_SCALE;
    MENU_DrawLoc(IMGSYS_UI_002, LOC_HERE, x - pPart->nWidth * HERE_SCALE / 200,
                 y - pPart->nHeight * HERE_SCALE / 100, GRPX_ALIGN_LEFT, 1);
    GRPX_Scale = nOldScale;
}

/* PORT: the chosen area and, if it is another one, where the player is */
static void UIWorldMap_DrawNames(int nMapLeft)
{
    const int   nW = nMapLeft - MAP_FRAME - 2 * PANEL_MARGIN;
    const int   nLine = (int)GRPX_GetFontHeight(PANEL_FONT);
    const int   nTextW = nW - 2 * PANEL_INSET;
    const int   x = PANEL_MARGIN + PANEL_INSET;
    const int   bAway = g_psWorldmapBuilder != NULL && g_psWorldmapBuilder->nMapID != MAP_nID;
    char        szHere[128];
    int         y = PANEL_Y + PANEL_INSET + nLine / 2;

    UI_DrawBorderRect(PANEL_MARGIN, PANEL_Y, nW, 2 * PANEL_INSET + nLine * (bAway ? 11 : 6) / 2);
    if (g_psWorldmapBuilder != NULL) {
        UI_DrawStringInWidthWithFont(UIWorldMap_GetName(g_psWorldmapBuilder->nMapID), x, y + nLine / 2,
                                     nTextW, PANEL_FONT, PANEL_FONT, GRPX_ALIGN_CENTER, 0xffffffff);
    }
    if (bAway) {
        y += nLine * 3;
        UIWorldMap_DrawHere(PANEL_MARGIN + nW / 2, y);
        snprintf(szHere, sizeof szHere, "<%s>", UIWorldMap_GetName(MAP_nID)); /* "<%s>" is the original's */
        UI_DrawStringInWidthWithFont(szHere, x, y + nLine * 3 / 4, nTextW, HERE_FONT, HERE_FONT,
                                     GRPX_ALIGN_CENTER, 0xff9ecbe2);
    }
}

/* PORT: one of the arrows, with the name of its key */
static void UIWorldMap_DrawArrow(int nLink)
{
    static const struct {
        uint8_t     nLoc, nPressed; /* of IMGSYS_UI_015, as in uiplayporting.c */
        const char *szKey;
    } aArrow[WORLDMAP_LINK_COUNT] = { { 6, 0xd, "A" }, { 7, 0xe, "D" }, { 8, 0xf, "W" }, { 9, 0x10, "S" } };
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_apDirection[nLink]);
    const int    x = (int)(rect.nX + (rect.nW >> 1));
    const int    y = (int)(rect.nY + (rect.nH >> 1));

    MENU_DrawLoc(IMGSYS_UI_015, aArrow[nLink].nLoc, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(s_apDirection[nLink])) {
        MENU_DrawLoc(IMGSYS_UI_015, aArrow[nLink].nPressed, x, y, GRPX_ALIGN_CENTER, 2);
    }
    UIPlayPorting_DrawKeyName(aArrow[nLink].szKey, x, y);
}

/* 0x17dc3c size 944. PORT: see the top of the file; the shining of the chosen area is
 * the original's. */
void UIWorldMap_Draw(void)
{
    static const uint8_t anAlpha[7] = { 25, 50, 75, 75, 75, 50, 25 }; /* 0xb37c0 */
    const UIRECT  rect = ControlObject_GetAbsoluteRect(s_pMap);
    const UIRECT  left = ControlObject_GetAbsoluteRect(s_apDirection[WORLDMAP_LEFT]);
    const UIRECT  right = ControlObject_GetAbsoluteRect(s_apDirection[WORLDMAP_RIGHT]);
    const int     x = (int)rect.nX;
    const int     y = (int)rect.nY;
    const WORLDMAPNODE *pHere = WORLDMAPBUILDER_FindByMapID(MAP_nID);
    int           nX, nY;

    GRPX_FillRectRGBAlpha(x - MAP_FRAME, y - MAP_FRAME, (int)rect.nW + 2 * MAP_FRAME,
                          (int)rect.nH + 2 * MAP_FRAME, 83, 59, 42, 100);
    WORLDMAPPICTURE_Draw(x, y, s_nMapScale);
    if (g_psWorldmapBuilder != NULL) { /* the chosen area shines */
        WORLDMAPPICTURE_DrawGlow(g_psWorldmapBuilder->nSprite, x, y, s_nMapScale,
                                 anAlpha[((uint64_t)g_nGlobalFrame >> 1) % 7]);
    }
    if (pHere != NULL && WORLDMAPPICTURE_GetCenter(pHere->nSprite, &nX, &nY)) {
        const int nHop = (int)(((uint64_t)g_nGlobalFrame >> 1) % 4);

        UIWorldMap_DrawHere(x + nX * s_nMapScale / 100,
                            y + nY * s_nMapScale / 100 - (nHop == 3 ? 1 : nHop) * 3);
    }

    UIWorldMap_DrawNames(x);
    MENU_DrawLoc(IMGSYS_UI_015, LOC_PAD, (int)(left.nX + right.nX + right.nW) / 2,
                 (int)(left.nY + left.nH / 2), GRPX_ALIGN_CENTER, 1);
    for (int i = 0; i < WORLDMAP_LINK_COUNT; i++) {
        UIWorldMap_DrawArrow(i);
    }
}

/* Presses a button by key (inlined, name invented) */
static void UIWorldMap_PressControl(ControlObject *pControl)
{
    ControlObject_GetControlProc(pControl)(pControl, CONTROL_EVENT_PRESS, NULL, NULL);
}

/* 0x17e038 size 352. Result: whether the key was used. */
int UIWorldMap_KeyEventProc(int64_t nCode)
{
    int nLink;

    switch (nCode) {
    case KEY_SOFT2:
        UIWorldMap_ButtonMiniMapExe();
        return 1;
    case KEY_LEFT:
        nLink = WORLDMAP_LEFT;
        break;
    case KEY_RIGHT:
        nLink = WORLDMAP_RIGHT;
        break;
    case KEY_UP:
        nLink = WORLDMAP_UP;
        break;
    case KEY_DOWN:
        nLink = WORLDMAP_DOWN;
        break;
    default:
        return 0;
    }
    UIWorldMap_PressControl(ControlObject_GetChild(s_pMain, (unsigned)nLink));
    return 1;
}

/* ---- The scene ------------------------------------------------------------------- */

/* 0x209da8 size 44 */
static int64_t WorldMap_ButtonCloseExe(ControlObject *pControl)
{
    (void)pControl;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UIPlay_i8MapMode = UIPLAY_MAP_OFF;
    SOUNDSYSTEM_Play(0); /* PORT: like the other screens */
    return CONTROL_HANDLED;
}

/* 0x209d38 size 112 */
void Scene_Init_POPUP_SC_WORLDMAP(void)
{
    UI_SetRefreshLCDFlag(1);
    UIPlayPorting_bDrawFlag = 0; /* PORT: only the map of the game in the background */
    s_pSceneBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pSceneClose = ControlButton_Create(s_pSceneBase, WorldMap_ButtonCloseExe);
    UIGameMenu_InitBackButton(s_pSceneClose);
    s_pSceneMain = UIGameMenu_CreateMainControl(s_pSceneBase);
    ControlObject_SetAnchor(s_pSceneMain,
                            CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    /* PORT: the whole screen */
    ControlObject_SetRect(s_pSceneMain, -CalcResolutionWidth(), -CalcResolutionHeight(),
                          SGL_GetScreenWidth(), SGL_GetScreenHeight());
    UIWorldMap_CreateMainControl(s_pSceneMain);
    UIWorldMap_Enter();
}

/* 0x209f28 size 220 */
static void Scene_Draw_POPUP_SC_WORLDMAP(void)
{
    GAMEMENU_DrawBackground(); /* PORT: darkens the whole screen, not only the window */
    GRPX_Start();              /* PORT: shows it, and what is drawn next */
    ControlButton_Draw(s_pSceneClose);
    UIWorldMap_Draw();
    if (UIPopupMsg_bOn) {
        UIPopupMsg_Draw();
    }
    GRPX_End();
}

/* 0x209dd4 size 28 */
void Scene_Process_POPUP_SC_WORLDMAP(void)
{
    Scene_Draw_POPUP_SC_WORLDMAP();
    UIWorldMap_Process();
}

/* 0x209df0 size 36 */
void Scene_Terminate_POPUP_SC_WORLDMAP(void)
{
    TouchHandle_DeleteControl(s_pSceneBase);
    UIWorldMap_Exit();
    UIPlayPorting_bDrawFlag = 1; /* PORT */
}

/* 0x20a004 size 28 */
void Scene_Resume_POPUP_SC_WORLDMAP(void)
{
    UI_SetRefreshLCDFlag(1);
}

/* 0x209eb8 size 112. The original first turns '5' into KEY_FIRE
 * (KETSET_ConvertKeyCode), which this screen does not use. */
static void Scene_Event_KeyPress_POPUP_SC_WORLDMAP(int64_t nCode)
{
    UIWorldMap_KeyEventProc(nCode);
}

/* PORT: the keys that close the map. The original does it when they are pressed; letting
 * them go then opens the system menu, or the map again. */
static void Scene_Event_KeyRelease_POPUP_SC_WORLDMAP(int64_t nCode)
{
    if (nCode == KEY_BACK || (nCode == UIPLAY_KEY_WORLDMAP && APP_IsGooglePlayGamesPC())) {
        UIWorldMap_PressControl(s_pSceneClose);
    }
}

/* 0x209e14 size 164 */
int64_t Scene_Event_POPUP_SC_WORLDMAP(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pSceneBase, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS) {
        Scene_Event_KeyPress_POPUP_SC_WORLDMAP(nParam);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        Scene_Event_KeyRelease_POPUP_SC_WORLDMAP(nParam);
    }
    return 0;
}
