/* uiworldmap.c - UIWorldMap_* and the scene WORLDMAP: the picture of the world, which
 * can be moved from area to area.
 *
 * A leftover of the version for older phones, as in the original: everything is drawn
 * with GRP into the software frame buffer, which the OpenGL version never shows, and
 * at places of the 960 pixel wide user interface, partly outside that buffer. The
 * screen still opens (KEYSET_NEXT_MAP twice, on a keyboard) and takes the keys; one
 * sees the play screen standing still until it is closed. */
#include <stddef.h>
#include <stdio.h>

#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/menustateutil.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/ui/control.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/worldmap/uiworldmap.h"
#include "game/worldmap/worldmap_extern.h"

#define VIEW_W 220 /* the window on the picture */
#define VIEW_H 198
#define SCROLL_MIN_X (-79) /* how far the picture can be moved */
#define SCROLL_MIN_Y (-187)

#define TEXTDATA_NO_WORLDMAP 0x5d
#define PACK_UI              8
#define ANIMATION_HERE       0x351 /* "you are here" */
#define FRAME_WINDOW         0x28a
#define COLOR_BLACK          1     /* COLOR_nValue */

/* Children of the play screen (names invented) */
#define UIPLAY_ID_SMALLMAP 5
#define UIPLAY_ID_MAPOFF   6

WORLDMAPNODE *g_psWorldmapBuilder;
SIMPLEMOVE    g_sMoveType;

static ControlObject *s_pMain;                              /* 0x2ea858 */
static ControlObject *s_apDirection[WORLDMAP_LINK_COUNT];   /* 0x2ea860 */
static ControlObject *s_pMiniMap;                           /* 0x2ea880 */
static SPR           *s_pSprite;                            /* 0x2ea888 */

static ControlObject *s_pSceneBase;                         /* 0x305fc0 */
static ControlObject *s_pSceneClose;                        /* 0x305fc8 */
static ControlObject *s_pSceneMain;                         /* 0x305fd0 */

/* ---- UIWorldMap ------------------------------------------------------------------ */

/* Moves the picture until the area g_psWorldmapBuilder is in the middle of the
 * window, as far as the picture goes (inlined, name invented) */
static void UIWorldMap_MoveToArea(int nStartX, int nStartY, int nStepMax)
{
    int64_t nX = VIEW_W / 2;
    int64_t nY = VIEW_H / 2;

    if (s_pSprite != NULL) {
        const SPR *pSpr = &s_pSprite[g_psWorldmapBuilder->nSprite];

        nX += pSpr->nOriginX - (pSpr->nWidth >> 1);
        nY += pSpr->nOriginY - (pSpr->nHeight >> 1);
    }
    nX = nX > 0 ? 0 : nX < SCROLL_MIN_X ? SCROLL_MIN_X : nX;
    nY = nY > 0 ? 0 : nY < SCROLL_MIN_Y ? SCROLL_MIN_Y : nY;
    MENUSTATEUTIL_SetSimpleMoveType(&g_sMoveType, nStartX, nStartY, (int)nX, (int)nY, nStepMax, 0);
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
    UIWorldMap_MoveToArea((int)g_sMoveType.nX, (int)g_sMoveType.nY, 6);
    return CONTROL_HANDLED;
}

/* 0x17d9e4 size 96: closes the world map and opens the small map */
static int64_t UIWorldMap_ButtonMiniMapExe(ControlObject *pControl)
{
    (void)pControl;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    if (UIPlay_GetInstance() != NULL) { /* PORT: check */
        ControlObject_SetActive(ControlObject_FindByID(UIPlay_GetInstance(), UIPLAY_ID_SMALLMAP), 1);
        ControlObject_SetActive(ControlObject_FindByID(UIPlay_GetInstance(), UIPLAY_ID_MAPOFF), 0);
    }
    UIPlay_i8MapMode = 1;
    return CONTROL_HANDLED;
}

/* 0x17d710 size 400 */
void UIWorldMap_CreateMainControl(ControlObject *pParent)
{
    static const int16_t anPlace[WORLDMAP_LINK_COUNT][2] = {
        { 0, 95 }, { 185, 95 }, { 95, 5 }, { 95, 180 }
    };

    s_pMain = pParent;
    for (int i = 0; i < WORLDMAP_LINK_COUNT; i++) {
        s_apDirection[i] = ControlButton_Create(pParent, UIWorldMap_ButtonDirExe);
        ControlObject_SetControlEventCallType(s_apDirection[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apDirection[i], anPlace[i][0], anPlace[i][1], 55, 55);
    }
    s_pMiniMap = ControlButton_Create(pParent, UIWorldMap_ButtonMiniMapExe);
    ControlObject_SetControlEventCallType(s_pMiniMap, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pMiniMap, 190, 219, 36, 18);
    ControlButton_SetDrawType(s_pMiniMap, 3);
    ControlButton_SetText(s_pMiniMap, "미니맵"); /* "mini map" */
}

/* 0x17da44 size 268 */
void UIWorldMap_Enter(void)
{
    s_pSprite = NULL;
    if (!UTIL_LoadSpriteListFromResource("i_worldmap.dat", &s_pSprite, 0, WORLDMAP_SPRITE_COUNT)) {
        g_psWorldmapBuilder = NULL; /* PORT: the original keeps the freed node of last time */
        return;
    }
    WORLDMAPBUILDER_Maker();
    g_psWorldmapBuilder = WORLDMAPBUILDER_FindByMapID(MAP_nID);
    if (g_psWorldmapBuilder == NULL) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
        UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_WORLDMAP, 0, NULL, 0);
        return;
    }
    UIWorldMap_MoveToArea(0, 0, 5);
}

/* 0x17dbf4 size 60 */
void UIWorldMap_Exit(void)
{
    if (s_pSprite != NULL) {
        SNASYS_UnloadSpriteList(&s_pSprite, WORLDMAP_SPRITE_COUNT);
        s_pSprite = NULL;
    }
    WORLDMAPBUILDER_Destroy();
    g_psWorldmapBuilder = NULL; /* PORT: points to a freed node in the original */
}

/* 0x17dc30 size 12 */
void UIWorldMap_Process(void)
{
    MENUSTATEUTIL_ProcessSimpleMoveType(&g_sMoveType);
}

/* 0x17dc3c size 944 */
void UIWorldMap_Draw(void)
{
    static const uint8_t anAlpha[7] = { 25, 50, 75, 75, 75, 50, 25 }; /* 0xb37c0 */
    const UIRECT  rect = ControlObject_GetAbsoluteRect(s_pMain);
    const int     nLeft = (int)(rect.nX + ((rect.nW - VIEW_W) / 2));
    const int     nTop = (int)(rect.nY + ((rect.nH - VIEW_H) / 2));
    const int     nMoveX = (int)g_sMoveType.nX;
    const int     nMoveY = (int)g_sMoveType.nY;
    const int64_t nBlack = COLOR_nValue[COLOR_BLACK];
    const WORLDMAPNODE *pHere;
    char          szName[64]; /* PORT: 38 bytes in the original */

    snprintf(szName, sizeof szName, "<%s>",
             MEMORYTEXT_GetText(MAPINFOBASE_GET(MAP_nID)->nNameText));
    UI_DrawStringHAlign(szName, rect.nX + rect.nW - 18, rect.nY + 7, nBlack, 1);
    if (g_psWorldmapBuilder != NULL) {
        UI_DrawString(g_psWorldmapBuilder->szName, rect.nX + 18, rect.nY + 7, nBlack);
    }

    GRP_SetClip(nLeft, nTop, nLeft + VIEW_W - 1, nTop + VIEW_H - 1);
    for (int i = 0; s_pSprite != NULL && i < WORLDMAP_SPRITE_COUNT; i++) {
        SPR_Draw(&s_pSprite[i], nLeft - 3 + nMoveX, nTop - 1 + nMoveY);
    }
    if (g_psWorldmapBuilder != NULL && s_pSprite != NULL) { /* the chosen area shines */
        GRP_AddFilter(GRP_FILTER_COLORDODGE);
        GRP_AddAlpha(anAlpha[((uint64_t)g_nGlobalFrame >> 1) % 7]);
        SPR_Draw(&s_pSprite[g_psWorldmapBuilder->nSprite], nLeft - 1 + nMoveX, nTop - 1 + nMoveY);
        GRP_RemoveFilter();
        GRP_RemoveFilter();
    }
    pHere = WORLDMAPBUILDER_FindByMapID(MAP_nID);
    if (pHere != NULL) {
        const int nFrames = SNASYS_GetFrameSize(PACK_UI, ANIMATION_HERE);
        const int nKey = nFrames != 0 ? (int)(g_nGlobalFrame % nFrames) : (int)g_nGlobalFrame;
        int       x = -1;
        int       y = -1;

        if (s_pSprite != NULL) {
            const SPR *pSpr = &s_pSprite[pHere->nSprite];

            x += nLeft - pSpr->nOriginX + (pSpr->nWidth >> 1);
            y += nTop - pSpr->nOriginY + (pSpr->nHeight >> 1);
        }
        SNASYS_DrawAnimationAsPaletteID(PACK_UI, ANIMATION_HERE, nKey, nMoveX + x, nMoveY + y, 0,
                                        -1);
    }
    GRP_ResetClip();

    SNASYS_DrawFrame(PACK_UI, FRAME_WINDOW, (int)(rect.nX + rect.nW / 2),
                     (int)(rect.nY + rect.nH / 2), 0, 100);
    GRP_nColor = GRP_procGetPixelFromRGB(83, 59, 42);
    GRP_DrawRect(nLeft, nTop, VIEW_W, VIEW_H);
    if (TouchInfo_IsSupport()) {
        ControlButton_Draw(s_pMiniMap);
    } else {
        UI_DrawString("F2:미니맵", rect.nX + rect.nW - 60, rect.nY + rect.nH - 18, nBlack);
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
        UIWorldMap_PressControl(s_pMiniMap);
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
    UIPlay_i8MapMode = 0;
    return CONTROL_HANDLED;
}

/* 0x209d38 size 112 */
void Scene_Init_POPUP_SC_WORLDMAP(void)
{
    UI_SetRefreshLCDFlag(1);
    s_pSceneBase = UIGameMenu_CreateBaseControl(InputLayer_GetMenu());
    s_pSceneClose = ControlButton_Create(s_pSceneBase, WorldMap_ButtonCloseExe);
    UIGameMenu_InitBackButton(s_pSceneClose);
    s_pSceneMain = UIGameMenu_CreateMainControl(s_pSceneBase);
    ControlObject_SetAnchor(s_pSceneMain,
                            CONTROL_ANCHOR(CONTROL_ANCHOR_FIXED, CONTROL_ANCHOR_FIXED));
    UIWorldMap_CreateMainControl(s_pSceneMain);
    UIWorldMap_Enter();
}

/* 0x209f28 size 220 */
static void Scene_Draw_POPUP_SC_WORLDMAP(void)
{
    if (UI_GetRefreshLCDFlag()) {
        UIRECT rect;

        STATE_fpResume(); /* the play screen below */
        GRP_AddAlpha(75);
        rect = ControlObject_GetAbsoluteRect(s_pSceneMain);
        GRP_nColor = 0;
        GRP_FillRect((int)rect.nX, (int)rect.nY, (int)rect.nW, (int)rect.nH);
        GRP_RemoveFilter();
        GRP_SaveLCD();
        UI_SetRefreshLCDFlag(0);
    } else {
        GRP_RestoreLCD();
    }
    if (TouchInfo_IsSupport()) {
        ControlButton_Draw(s_pSceneClose);
    }
    UIWorldMap_Draw();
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
    if (!UIWorldMap_KeyEventProc(nCode) && nCode == KEY_BACK) {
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
    }
    return 0;
}
