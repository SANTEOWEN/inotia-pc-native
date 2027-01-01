/* uiplay.c - UIPlay_*: the controls over the map while playing (buttons, pad,
 * portraits) and the small map. Drawn by uiplayporting.c. */
#include <stddef.h>
#include <string.h>

#include "game/char/bossparry.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/core/autosave.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/draw/imgsys.h"
#include "game/event/trial.h"
#include "game/hud/controllayout.h"
#include "game/hud/hud.h"
#include "game/hud/instantmsg.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"

#define POPUP_CHARACTER_INFO 3
#define POPUP_WORLDMAP       0x13

#define MINIMAP_TEXTURE_W   200
#define MINIMAP_TEXTURE_H   190
#define MINIMAP_ROW_BYTES   (MINIMAP_TEXTURE_W * 4)
#define MINIMAP_MEMORY_SIZE 0x128e00 /* 1520 rows; the texture uses 190 */

int8_t UIPlay_i8MapMode = UIPLAY_MAP_SMALL;
int    UIPlay_nMiniMapRate;
static int           UIPlay_nSetMiniMapID = -1; /* the map in the texture */
static unsigned char UIPlay_bPressedDirection;
static unsigned char UIPlay_bPressedAction;
static uint8_t      *s_pMiniMapMemory;  /* 0x2e8578 */
static SGL_Texture  *s_pMiniMapTexture; /* 0x2e8580 */

/* 0x16d088 size 4 */
ControlObject *UIPlay_GetInstance(void)
{
    return InputLayer_GetUI();
}

/* 0x16da04 size 4 */
int64_t UIPlay_SkillEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                              void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* PORT: is a button of the UI layer there that can be moved */
static int IsOnButton(const TOUCHPOINT *pPoint)
{
    for (ControlObject *p = ControlObject_GetHead(InputLayer_GetUI()); p != NULL;
         p = ControlObject_GetNext(p)) {
        const int64_t nID = ControlObject_GetID(p);

        if ((nID == UIPLAY_ID_SAVE || nID == UIPLAY_ID_MENU ||
             (nID >= UIPLAY_ID_SWAP && nID < UIPLAY_ID_SKILL + UIPLAY_SKILL_COUNT) ||
             (nID >= UIPLAY_ID_EXTRA && nID < UIPLAY_ID_EXTRA + CONTROLLAYOUT_EXTRA_COUNT)) &&
            ControlObject_GetActive(p) == CONTROL_ACTIVE_ON &&
            ControlObject_IncludePoint(p, pPoint))
            return 1;
    }
    return 0;
}

/* 0x16ddf4 size 4 */
int64_t UIPlay_VirtualEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2)
{
    /* PORT: a button that was put into a corner of the pad's square can still be pressed */
    if (nInput == CONTROL_INPUT_PRESS && ControlObject_GetID(pControl) == UIPLAY_ID_DIRECTION &&
        IsOnButton(pParam))
        return CONTROL_NOT_HANDLED;
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* ---- creation --------------------------------------------------------------------- */

/* Name invented: a button that acts when it is released */
static ControlObject *CreateButton(ControlObject *pParent, CONTROL_EXECUTEPROC fpExecute, int nID)
{
    ControlObject *pButton = ControlButton_Create(pParent, fpExecute);

    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetID(pButton, (unsigned)nID);
    return pButton;
}

/* Name invented: a button that acts like a key and can also be reached by
 * sliding over from the pad */
static ControlObject *CreateKeyButton(ControlObject *pParent, CONTROL_EVENTPROC fpEvent,
                                      CONTROL_CONTROLPROC fpControl, int nID)
{
    ControlObject *pButton = ControlObject_AddControlObject(pParent, 0, 0, 3, fpEvent);

    ControlObject_SetControlProc(pButton, fpControl);
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetID(pButton, (unsigned)nID);
    TouchHandle_UnuseControlEventMovePointer(pButton);
    return pButton;
}

/* Name invented: only a place, never touched */
static void CreateMarker(ControlObject *pParent, int nID)
{
    ControlObject *pMarker = ControlObject_AddControlObject(pParent, 0, 0, 0, NULL);

    ControlObject_SetActive(pMarker, 0);
    ControlObject_SetID(pMarker, (unsigned)nID);
}

/* PORT: a control of a layer goes to its place, if it is there */
static void PlaceControl(ControlObject *pLayer, int nID, int nControl)
{
    ControlObject     *pControl = ControlObject_FindByID(pLayer, nID);
    const CONTROLPLACE place = CONTROLLAYOUT_Get(nControl);
    const UIRECT       rect = CONTROLLAYOUT_GetRect(nControl, place, 0);

    if (pControl == NULL)
        return;
    ControlObject_SetRect(pControl, rect.nX, rect.nY, rect.nW, rect.nH);
    ControlObject_SetAnchor(pControl, CONTROLLAYOUT_GetAnchor(place));
    ControlObject_SetInsetShift(pControl, 0, 0); /* made anew with the next frame */
}

/* PORT: the places that belong to the pad; they follow it and grow with it */
static void PlacePadMarkers(ControlObject *pKeys)
{
    static const struct {
        uint8_t nID, nX, nY, nW, nH; /* in the pad's square of 252 */
    } s_aMarker[] = {{UIPLAY_ID_RIGHT, 0xa7, 0x51, 0x46, 0x5a},
                     {UIPLAY_ID_DOWN, 0x51, 0xa7, 0x5a, 0x46},
                     {UIPLAY_ID_LEFT, 0xf, 0x51, 0x46, 0x5a},
                     {UIPLAY_ID_UP, 0x51, 0xf, 0x5a, 0x46}};
    const CONTROLPLACE place = CONTROLLAYOUT_Get(CONTROLLAYOUT_PAD);
    const UIRECT       pad = CONTROLLAYOUT_GetRect(CONTROLLAYOUT_PAD, place, 0);
    const int64_t      nMore = 0x80 * place.nPercent / 100; /* the finger may go beyond the pad */
    const int          bMoved = !CONTROLLAYOUT_IsDefault(CONTROLLAYOUT_PAD);
    ControlObject     *pMarker = ControlObject_FindByID(pKeys, UIPLAY_ID_PADAREA);

    if (pMarker == NULL)
        return;
    /* in its corner there is nothing to the left of it and below */
    ControlObject_SetRect(pMarker, pad.nX - (bMoved ? nMore : 0), pad.nY - nMore,
                          pad.nW + (bMoved ? 2 : 1) * nMore, pad.nH + (bMoved ? 2 : 1) * nMore);
    ControlObject_SetAnchor(pMarker, CONTROLLAYOUT_GetAnchor(place));
    ControlObject_SetInsetShift(pMarker, 0, 0);
    for (size_t i = 0; i < sizeof s_aMarker / sizeof s_aMarker[0]; i++) {
        pMarker = ControlObject_FindByID(pKeys, s_aMarker[i].nID);
        ControlObject_SetRect(pMarker, pad.nX + s_aMarker[i].nX * place.nPercent / 100,
                              pad.nY + s_aMarker[i].nY * place.nPercent / 100,
                              s_aMarker[i].nW * place.nPercent / 100,
                              s_aMarker[i].nH * place.nPercent / 100);
        ControlObject_SetAnchor(pMarker, CONTROLLAYOUT_GetAnchor(place));
        ControlObject_SetInsetShift(pMarker, 0, 0);
    }
}

/* PORT: the rectangles of UIPlay_Create are in controllayout.c, where the player's own
 * can take their place */
void UIPlay_ApplyLayout(void)
{
    ControlObject *pUI = InputLayer_GetUI();
    ControlObject *pKeys = InputLayer_GetVirtualKey();

    if (pUI != NULL && ControlObject_GetCount(pUI) != 0) {
        PlaceControl(pUI, UIPLAY_ID_SAVE, CONTROLLAYOUT_SAVE);
        PlaceControl(pUI, UIPLAY_ID_MENU, CONTROLLAYOUT_MENU);
        PlaceControl(pUI, UIPLAY_ID_SWAP, CONTROLLAYOUT_SWAP);
        for (int i = 0; i < UIPLAY_SKILL_COUNT; i++)
            PlaceControl(pUI, UIPLAY_ID_SKILL + i, CONTROLLAYOUT_SKILL + i);
        for (int i = 0; i < CONTROLLAYOUT_EXTRA_COUNT; i++) {
            PlaceControl(pUI, UIPLAY_ID_EXTRA + i, CONTROLLAYOUT_EXTRA + i);
            ControlObject_SetActive(ControlObject_FindByID(pUI, UIPLAY_ID_EXTRA + i),
                                    !CONTROLLAYOUT_Get(CONTROLLAYOUT_EXTRA + i).bHidden);
        }
        PlaceControl(pUI, UIPLAY_ID_PARRY, CONTROLLAYOUT_PARRY);
        PlaceControl(pUI, UIPLAY_ID_MINIMAP, CONTROLLAYOUT_MAP);
        PlaceControl(pUI, UIPLAY_ID_MAPNAME, CONTROLLAYOUT_MAP);
        ControlObject_SetActive(ControlObject_FindByID(pUI, UIPLAY_ID_MAPNAME),
                                !CONTROLLAYOUT_Get(CONTROLLAYOUT_MAP).bHidden);
    }
    if (pKeys != NULL && ControlObject_GetCount(pKeys) != 0) {
        PlaceControl(pKeys, UIPLAY_ID_OK, CONTROLLAYOUT_OK);
        PlaceControl(pKeys, UIPLAY_ID_DIRECTION, CONTROLLAYOUT_PAD);
        PlacePadMarkers(pKeys);
    }
}

/* 0x16d090 size 2008. With bVirtualKey the pad and the OK button exist and are
 * on; without it touches on the map, items and characters count instead. */
void UIPlay_Create(int bVirtualKey)
{
    ControlObject *pUI = InputLayer_GetUI();
    ControlObject *pControl;
    int64_t        nW = SGL_GetScreenWidth();

    if (ControlObject_GetCount(pUI) == 0) {
        if (!AUTOSAVE_IsOn()) /* PORT: always */
            CreateButton(pUI, UIPlay_CallSave, UIPLAY_ID_SAVE);
        /* PORT: offline, the button of the shop (UIPLAY_ID_SHOP) was here and the
         * one of the menu below it, at 0x135 */
        CreateButton(pUI, UIPlay_CallMenu, UIPLAY_ID_MENU);
        /* PORT: UIPlay_CallMapName in the original. The name of the map is on the
         * world map too. */
        CreateButton(pUI, UIPlay_CallWorldMap, UIPLAY_ID_MAPNAME);
        for (int i = 0; i < PARTY_MAX; i++) {
            pControl = CreateButton(pUI, UIPlay_SelectPlayer, UIPLAY_ID_PORTRAIT + i);
            ControlObject_SetRect(pControl, nW - 0x5d, 10 + 100 * i, 0x4e, 0x51);
        }
        pControl = ControlButton_Create(pUI, NULL);
        ControlObject_SetActive(pControl, 0);
        ControlObject_SetRect(pControl, (nW - 0x1ca) / 2, 0, 0x1ca, 0x7b);
        ControlObject_SetID(pControl, UIPLAY_ID_TARGET);
        pControl = ControlButton_Create(pUI, NULL);
        ControlObject_SetActive(pControl, 0);
        ControlObject_SetID(pControl, UIPLAY_ID_MINIMAP);

        for (int i = 0; i < UIPLAY_SKILL_COUNT; i++) {
            pControl = CreateKeyButton(pUI, UIPlay_SkillEventProc, UIPlay_ButtonSKill,
                                       UIPLAY_ID_SKILL + i);
            ControlObject_SetControlEventCallType(pControl, CONTROL_CALL_ON_PRESS);
        }
        pControl = CreateKeyButton(pUI, UIPlay_SkillEventProc, UIPlay_ButtonSwap, UIPLAY_ID_SWAP);
        ControlObject_SetControlEventCallType(pControl, CONTROL_CALL_ON_PRESS);
        for (int i = 0; i < CONTROLLAYOUT_EXTRA_COUNT; i++) { /* PORT */
            pControl = CreateKeyButton(pUI, UIPlay_SkillEventProc, UIPlay_ButtonExtra,
                                       UIPLAY_ID_EXTRA + i);
            ControlObject_SetControlEventCallType(pControl, CONTROL_CALL_ON_PRESS);
        }

        pControl = CreateKeyButton(pUI, UIPlay_SkillEventProc, UIPlay_ButtonParry, UIPLAY_ID_PARRY); /* PORT */
        ControlObject_SetControlEventCallType(pControl, CONTROL_CALL_ON_PRESS);

        if (bVirtualKey) {
            ControlObject *pKeys = InputLayer_GetVirtualKey();

            if (ControlObject_GetCount(pKeys) == 0) {
                CreateKeyButton(pKeys, UIPlay_VirtualEventProc, UIPlay_ButtonOK, UIPLAY_ID_OK);
                pControl = CreateKeyButton(pKeys, UIPlay_VirtualEventProc, UIPlay_ButtonDirection,
                                           UIPLAY_ID_DIRECTION);
                TouchHandle_UnuseControlEventOn(pControl);
                CreateMarker(pKeys, UIPLAY_ID_PADAREA);
                CreateMarker(pKeys, UIPLAY_ID_RIGHT);
                CreateMarker(pKeys, UIPLAY_ID_DOWN);
                CreateMarker(pKeys, UIPLAY_ID_LEFT);
                CreateMarker(pKeys, UIPLAY_ID_UP);
            }
        }
        UIPlay_ApplyLayout(); /* PORT */
        ControlObject_SetActive(InputLayer_GetVirtualKey(), bVirtualKey);
        ControlObject_SetActive(InputLayer_GetMap(), !bVirtualKey);
        ControlObject_SetActive(InputLayer_GetCharacter(), !bVirtualKey);
        ControlObject_SetActive(InputLayer_GetItem(), !bVirtualKey);
        /* only with new controls (0x16d804); a second call changes nothing */
        UIPlay_bPressedDirection = 0;
        UIPlay_bPressedAction = 0;
        UIPlay_nSetMiniMapID = -1;
    }
}

/* 0x16d86c size 4 */
void UIPlay_Destroy(void)
{
}

/* 0x16d870 size 4 */
void UIPlay_Init(void)
{
}

/* 0x16e1e8 size 36: the software-rendered part */
void UIPlay_Draw(void)
{
    if (MAPITEMSYSTEM_IsDropOn())
        MAPITEMSYSTEM_DrawDrop();
}

/* ---- buttons ----------------------------------------------------------------------- */

/* Name invented: lets go of the direction key */
static void ReleaseDirection(void)
{
    KEY_bPressed = 0;
    KEY_bReleased = 1;
    GAMESTATE_PressKey();
    UIPlay_bPressedDirection = 0;
}

/* Name invented: the pad under the finger. The finger is where the drag began
 * plus how far it went. */
static void SteerByPoint(ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    const TOUCHPOINT *pOffset = TouchHandle_GetControlOffset();
    int64_t x = pPoint->nX + pOffset->nX;
    int64_t y = pPoint->nY + pOffset->nY;
    UIRECT  area = ControlObject_GetAbsoluteRect(
        ControlObject_FindByID(InputLayer_GetVirtualKey(), UIPLAY_ID_PADAREA));
    UIRECT  pad;
    int64_t dx, dy;
    int     bFlat;
    int     nKey;

    if (x < area.nX || x > area.nX + area.nW || y < area.nY || y > area.nY + area.nH) {
        ReleaseDirection();
        return;
    }
    KEY_bPressed = 1;
    KEY_ResetReleased();
    pad = ControlObject_GetAbsoluteRect(pControl);
    dx = x - (pad.nX + (pad.nW >> 1));
    dy = pad.nY + (pad.nH >> 1) - y; /* upwards */
    bFlat = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy);
    if (bFlat)
        nKey = dx < 0 ? KEYSET_LEFT : KEYSET_RIGHT;
    else
        nKey = dy < 0 ? KEYSET_DOWN : KEYSET_UP;
    KEY_SetCode(KEYSET_nData[nKey][0]);
}

/* 0x16dfdc size 524 */
int64_t UIPlay_ButtonDirection(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                               void *pParam)
{
    (void)pParam;
    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        UIPlay_bPressedDirection = 1;
        SteerByPoint(pControl, pPoint);
        break;
    case CONTROL_EVENT_MOVING:
        if (UIPlay_bPressedDirection)
            SteerByPoint(pControl, pPoint);
        break;
    case CONTROL_EVENT_RELEASE:
    case CONTROL_EVENT_MOVEEND:
        if (UIPlay_bPressedDirection) {
            KEY_bPressed = 0;
            KEY_bReleased = 1;
            UIPlay_bPressedDirection = 0;
        }
        break;
    case CONTROL_EVENT_DROP:
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVEON:
        return CONTROL_HANDLED_PASS;
    default:
        break;
    }
    return CONTROL_HANDLED;
}

/* Name invented: what the OK, the swap and the shortcut buttons have in common. nCode: of the key */
static int64_t ProcessKeyButton(ControlObject *pControl, int64_t nEvent, const TOUCHDROP *pDrop,
                                int nCode)
{
    switch (nEvent) {
    case CONTROL_EVENT_MOVEON: /* the finger slides over from the pad */
        if (pDrop == NULL || pDrop->pSource != ControlObject_FindByID(InputLayer_GetVirtualKey(),
                                                                      UIPLAY_ID_DIRECTION))
            return CONTROL_HANDLED_PASS;
        /* fall through */
    case CONTROL_EVENT_PRESS:
        if (UIPlay_bPressedDirection)
            ReleaseDirection();
        else if (UIPlay_bPressedAction)
            return CONTROL_HANDLED_PASS;
        KEY_bPressed = 1;
        KEY_ResetReleased();
        KEY_SetCode(nCode);
        ControlObject_SetValue(pControl, 1);
        UIPlay_bPressedAction = 1;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
    case CONTROL_EVENT_MOVEEND:
        ControlObject_SetValue(pControl, 0);
        UIPlay_bPressedAction = 0;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_DROP:
        ControlObject_SetValue(pControl, 0);
        UIPlay_bPressedAction = 0;
        return CONTROL_NOT_HANDLED;
    case CONTROL_EVENT_MOVEOUT:
    case CONTROL_EVENT_UNFOCUS:
        ControlObject_SetValue(pControl, 0);
        return CONTROL_HANDLED;
    default:
        return CONTROL_HANDLED;
    }
}

/* 0x16ddf8 size 484 */
int64_t UIPlay_ButtonOK(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                        void *pParam)
{
    (void)pPoint;
    return ProcessKeyButton(pControl, nEvent, pParam, KEYSET_nData[KEYSET_OK][0]);
}

/* 0x16dbf8 size 508 */
int64_t UIPlay_ButtonSwap(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                          void *pParam)
{
    (void)pPoint;
    if (tutorialpotion)
        return -1; /* the potion to be used must stay in sight */
    return ProcessKeyButton(pControl, nEvent, pParam, KEYSET_nData[KEYSET_SCROLL_SHORTCUT][0]);
}

/* 0x16da08 size 496 */
int64_t UIPlay_ButtonSKill(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                           void *pParam)
{
    const int nSlot = (int)ControlObject_GetID(pControl) - UIPLAY_ID_SKILL;

    (void)pPoint;
    return ProcessKeyButton(pControl, nEvent, pParam, KEYSET_nData[KEYSET_SHORTCUT + nSlot][0]);
}

/* PORT: it is only there while a boss fights */
int64_t UIPlay_ButtonParry(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                           void *pParam)
{
    (void)pPoint;
    if (!BOSSPARRY_IsFight() && ControlObject_GetValue(pControl) == 0)
        return CONTROL_NOT_HANDLED;
    return ProcessKeyButton(pControl, nEvent, pParam, KEY_PARRY);
}

/* PORT */
int64_t UIPlay_ButtonExtra(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                           void *pParam)
{
    const int nExtra = (int)ControlObject_GetID(pControl) - UIPLAY_ID_EXTRA;

    (void)pPoint;
    return ProcessKeyButton(pControl, nEvent, pParam, CONTROLLAYOUT_GetExtraKey(nExtra));
}

/* 0x16d8a4 size 116 */
int64_t UIPlay_CallMenu(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UIPlayPorting_bDrawFlag = 0;
    UIGameMenu_SetGamePlayShortcutIndex(PLAYER_nShortcutIndex);
    PARTY_SetDefaultMenuIndex();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_CHARACTER_INFO);
    if (tutorialstate == 7)
        tutorialstate = 8;
    else if (tutorialstate == 10)
        tutorialstate = 11;
    return CONTROL_HANDLED;
}

/* 0x16d874 size 36 */
int64_t UIPlay_CallSave(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    SAVE_ProcessSave(NULL);
    return CONTROL_HANDLED;
}

/* 0x16d918 size 112 */
int64_t UIPlay_CallMapName(ControlObject *pControl)
{
    (void)pControl;
    INSTANTMSGSYSTEM_Add(INSTANTMSG_MAPNAME,
                         TRIAL_IsOn() ? TRIAL_GetName() /* PORT */
                                      : MEMORYTEXT_GetText(MAPINFOBASE_GET(MAP_nID)->nNameText), 0, 0, 5,
                         INSTANTMSG_MAPNAME_FRAMES, 0, NULL);
    return CONTROL_HANDLED;
}

/* 0x16d988 size 124: the portraits. The active one calls the others. */
int64_t UIPlay_SelectPlayer(ControlObject *pControl)
{
    int64_t nIndex = ControlObject_GetID(pControl) - UIPLAY_ID_PORTRAIT;
    CHAR   *pChar;

    if (nIndex < 0 || nIndex >= PARTY_MAX)
        return CONTROL_HANDLED;
    pChar = PARTY_pChar[nIndex];
    if (pChar == NULL || pChar == PLAYER_pActivePlayer || !CHAR_CanBeActive(pChar))
        PARTY_Follow();
    else
        PLAYER_SetActivePlayer(pChar);
    return CONTROL_HANDLED;
}

/* 0x170af0 size 72 */
void UIPlay_NextMap(void)
{
    UIPlay_i8MapMode = (int8_t)((UIPlay_i8MapMode + 1) % 3);
    if (UIPlay_i8MapMode == UIPLAY_MAP_WORLD)
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_WORLDMAP);
}

/* PORT: the world map by the small map or the key UIPLAY_KEY_WORLDMAP */
int64_t UIPlay_CallWorldMap(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    UIPlay_i8MapMode = UIPLAY_MAP_WORLD;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_WORLDMAP);
    return CONTROL_HANDLED;
}

/* 0x170024 size 132 */
int64_t UIPlay_CallOpenWorldmap(ControlObject *pControl)
{
    ControlObject_SetActive(ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_MAPNAME), 1);
    UIPlay_NextMap();
    ControlObject_SetActive(pControl, 0);
    return CONTROL_HANDLED;
}

/* 0x16fd88 size 220 */
uint32_t UIPlay_GetMonNameColor(const CHAR *pPlayer, const CHAR *pMon)
{
    static const struct { /* 0xb35f0 */
        int     nDiff; /* at least so many levels above the player */
        uint8_t r, g, b;
    } s_aColor[] = {{8, 156, 0, 255},   {5, 255, 0, 0},   {2, 252, 255, 0},    {-1, 255, 255, 255},
                    {-4, 0, 255, 0},    {-7, 0, 180, 255}, {-100, 128, 128, 128}};
    int nDiff;

    if (pPlayer == NULL || pMon == NULL)
        return 0xff000000;
    if (pMon->nID < 3)
        return 0xffffffff;
    nDiff = pMon->nLevel - pPlayer->nLevel;
    for (size_t i = 0; i < sizeof s_aColor / sizeof s_aColor[0]; i++)
        if (nDiff >= s_aColor[i].nDiff)
            return 0xff000000 | (uint32_t)s_aColor[i].b << 16 | (uint32_t)s_aColor[i].g << 8 |
                   s_aColor[i].r;
    return 0xff808080;
}

/* ---- the small map ------------------------------------------------------------------- */

/* 0x1700a8 size 60 */
void UIPlay_CreateMiniMapMemory(void)
{
    s_pMiniMapMemory = MEM_Malloc(MINIMAP_MEMORY_SIZE);
    if (s_pMiniMapMemory != NULL)
        memset(s_pMiniMapMemory, 0, MINIMAP_MEMORY_SIZE);
}

/* 0x1700e4 size 44 */
void UIPlay_DestroyMiniMapMemory(void)
{
    if (s_pMiniMapMemory != NULL) {
        MEM_Free(s_pMiniMapMemory);
        s_pMiniMapMemory = NULL;
    }
}

/* 0x17047c size 400: in texture pixels. Nothing calls it in the original, which
 * has the same loop inside UIPlay_MakeMinimap.
 * PORT: does not leave the texture. */
void UIPlay_FillRectMinimap(int64_t x, int64_t y, int64_t w, int64_t h, int r, int g, int b, int a)
{
    for (int64_t i = 0; i < h; i++) {
        for (int64_t j = 0; j < w; j++) {
            uint8_t *p;

            if (x + j >= MINIMAP_TEXTURE_W || y + i >= MINIMAP_TEXTURE_H)
                continue;
            p = s_pMiniMapMemory + (y + i) * MINIMAP_ROW_BYTES + (x + j) * 4;
            p[0] = (uint8_t)r;
            p[1] = (uint8_t)g;
            p[2] = (uint8_t)b;
            p[3] = (uint8_t)a;
        }
    }
}

/* 0x170110 size 876: called when a map was loaded. Walls are dark, the rest is
 * grey; both let the game shine through. */
void UIPlay_MakeMinimap(void)
{
    ControlObject *pUI = InputLayer_GetUI();
    int            nRate;

    if (UIPlay_nSetMiniMapID >= 0 && UIPlay_nSetMiniMapID == MAP_nID)
        return;
    if (s_pMiniMapMemory == NULL || pUI == NULL) /* PORT: not checked in the original */
        return;
    if (MAP_nW < 40 && MAP_nH < 30)
        nRate = 5;
    else if (MAP_nW < 50 && MAP_nH < 38)
        nRate = 4;
    else if (MAP_nW < 67 && MAP_nH < 50)
        nRate = 3;
    else
        nRate = 2;
    UIPlay_nMiniMapRate = nRate;
    for (int nCY = 0; nCY < MAP_nH; nCY++) {
        for (int nCX = 0; nCX < MAP_nW; nCX++) {
            if (MAP_IsBlocking(nCX, nCY))
                UIPlay_FillRectMinimap(nCX * nRate, nCY * nRate, nRate, nRate, 0, 0, 0, 0xb4);
            else
                UIPlay_FillRectMinimap(nCX * nRate, nCY * nRate, nRate, nRate, 0x80, 0x80, 0x80,
                                       0x82);
        }
    }
    if (s_pMiniMapTexture != NULL)
        SGL_DeleteTexture(s_pMiniMapTexture);
    s_pMiniMapTexture =
        SGL_CreateTextureFromMem(MINIMAP_TEXTURE_W, MINIMAP_TEXTURE_H, s_pMiniMapMemory);
    /* PORT: at (7, 7) in the original */
    CONTROLLAYOUT_SetMapSize(nRate * MAP_nW, nRate * MAP_nH);
    PlaceControl(pUI, UIPLAY_ID_MINIMAP, CONTROLLAYOUT_MAP);
    PlaceControl(pUI, UIPLAY_ID_MAPNAME, CONTROLLAYOUT_MAP);
    UIPlay_nSetMiniMapID = MAP_nID;
}

/* Name invented: the mark of a character on the small map, a loc of
 * IMGSYS_UI_002, or -1 */
static int GetMinimapMark(CHAR *pChar)
{
    uint8_t nFlags;

    if (pChar->nState != CHAR_STATE_NORMAL || pChar->nType == CHAR_TYPE_PLAYER)
        return -1;
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        nFlags = MONDATABASE_GET(pChar->nID)->nFlags;
        return nFlags >= 1 && nFlags <= 3 ? 10 : -1; /* bosses only */
    }
    switch (CHAR_GetInfoState(pChar)) {
    case 2:
        return 0xc;
    case 5:
        return 0xb;
    case 3:
        return 0xd;
    default:
        return NPCINFOBASE_GET(pChar->nID)->nMinimapIcon >= 0 ? 8 : -1;
    }
}

/* PORT: a part of UIPlay_DrawMinimap in the original */
void UIPlay_DrawMinimapFrame(int x, int y, int w, int h)
{
    SGL_Texture *pFrame = IMGSYS_GetGroup(IMGSYS_UI_002);

    GRPX_DrawPartEx(pFrame, x, y - 3, 0x68, 2, w, 3, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pFrame, x, y + h + 1, 0x68, 2, w, 3, 0, 0, 0, 1, 0, 1);
    GRPX_DrawPartEx(pFrame, x - 3, y, 2, 0x22, 3, h, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pFrame, x + w + 2, y, 2, 0x22, 3, h, 0, 0, 0, 1, 0, 0);
    MENU_DrawLoc(IMGSYS_UI_002, 5, x - 3, y - 3, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMGSYS_UI_002, 6, x + w + 3, y - 3, GRPX_ALIGN_RIGHT, 1);
    MENU_DrawLoc(IMGSYS_UI_002, 0xe, x - 3, y + h - 5, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMGSYS_UI_002, 0xf, x + w + 3, y + h - 5, GRPX_ALIGN_RIGHT, 1);
}

/* 0x17060c size 1252. PORT: drawn at its usual size around the middle of its place; what makes it
 * larger is GRPX_SetZoom */
void UIPlay_DrawMinimap(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(
        ControlObject_FindByID(InputLayer_GetUI(), UIPLAY_ID_MINIMAP));
    const int nRate = UIPlay_nMiniMapRate;
    const int w = nRate * MAP_nW, h = nRate * MAP_nH;
    const int x = (int)(rect.nX + (rect.nW >> 1)) - (w >> 1), y = (int)(rect.nY + (rect.nH >> 1)) - (h >> 1);

    if (s_pMiniMapTexture == NULL) /* PORT: check added */
        return;
    GRPX_DrawPartEx(s_pMiniMapTexture, x, y, 0, 0, w, h, 0, 0, 0, 1, 0);
    UIPlay_DrawMinimapFrame(x, y, w, h);
    for (int i = 0; i < MAP_GetMapLinkAreaCount(); i++) {
        const MAPLINKAREA *pArea = MAP_GetMapLinkArea(i);

        MENU_DrawLoc(IMGSYS_UI_002, 9, x + (pArea->nX + (pArea->nW >> 1)) * nRate,
                     y - 4 + (pArea->nY + (pArea->nH >> 1)) * nRate, GRPX_ALIGN_CENTER, 1);
    }
    MENU_DrawLoc(IMGSYS_UI_002, 7, x + nRate * (PLAYER_pActivePlayer->nX >> 4),
                 y - 4 + nRate * (PLAYER_pActivePlayer->nY >> 4), GRPX_ALIGN_CENTER, 1);
    if (CHARSYSTEM_pPool == NULL)
        return;
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];
        int   nLoc = GetMinimapMark(pChar);

        if (nLoc >= 0)
            MENU_DrawLoc(IMGSYS_UI_002, nLoc, x + nRate * (pChar->nX >> 4),
                         y - 3 + nRate * (pChar->nY >> 4), GRPX_ALIGN_CENTER, 1);
        else if (pChar->nState == CHAR_STATE_NORMAL && TRIAL_IsMarked(pChar)) { /* PORT */
            GRPX_FillRect(x + nRate * (pChar->nX >> 4) - 3, y + nRate * (pChar->nY >> 4) - 3, 6, 6, (int)0xff000020);
            GRPX_FillRect(x + nRate * (pChar->nX >> 4) - 2, y + nRate * (pChar->nY >> 4) - 2, 4, 4, (int)0xff283aff);
        }
    }
}
