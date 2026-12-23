/* touchgameobject.c - TouchGameObject_*: touching the map, items and characters
 * to walk there or to attack. Only controls made by the Add functions get here,
 * and nothing in the game calls those: the pad on the screen replaced them. */
#include <stddef.h>

#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/draw/map_draw.h"
#include "game/hud/hud.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/ui/container.h"
#include "game/ui/touch.h"

#define ACT_ID_STAND 0 /* ACTDATABASE rows (names invented) */
#define ACT_ID_WALK  2

/* No walking while in one of these CHAR.nState (bits; name invented) */
#define STATES_CANNOT_WALK 0x11c

static int64_t s_nLastFrame; /* 0x2e0828: a touch counts once per frame */

/* Name invented: a point of the screen on the map */
static int GetMapX(int64_t x)
{
    return (int)x + MAP_nDisplayBTX * 16 - MAP_nDisplayBX;
}
static int GetMapY(int64_t y)
{
    return (int)y + MAP_nDisplayBTY * 16 - MAP_nDisplayBY;
}

/* 0x14f32c size 44 */
void TouchGameObject_ArrivedLocation(CHAR *pChar)
{
    (void)pChar;
    CHAR_SetActionID(PLAYER_pActivePlayer, ACT_ID_STAND, NULL);
}

/* 0x14f4bc size 156 */
void TouchGameObject_SetActionWalk(CHAR *pChar, CHAR *pTarget)
{
    if (!CHAR_IsCurrentActionWalk(pChar)) {
        if (pTarget == NULL)
            CHAR_SetActionID(pChar, ACT_ID_WALK, NULL);
        else
            CHAR_BeginAction(pChar, CHAR_FindAction(pChar, ACT_ID_WALK), pTarget);
    } else {
        ACT *pAct = CHAR_FindAction(pChar, ACT_ID_WALK);

        if (pAct != NULL) {
            CHAR_SetNextAction(pChar, pAct, pTarget);
            pChar->bActionPending = 1;
        }
    }
    KEY_ResetReleased();
    KEY_bPressed = 0;
}

/* Name invented: ControlObject_IncludePoint as a CONTROL_COMPARE */
static int ComparePoint(const ControlObject *pControl, const void *pKey)
{
    return ControlObject_IncludePoint(pControl, pKey);
}

/* 0x14f358 size 356: nInput 0x1a is only known from here */
int64_t TouchGameObject_EventMap(ControlObject *pControl, int64_t nInput, const void *pParam,
                                 void *pParam2)
{
    const TOUCHPOINT *pPoint = pParam;
    CHAR             *pChar = PLAYER_pActivePlayer;
    int               nActID;

    (void)pControl;
    (void)pParam2;
    if (nInput != CONTROL_INPUT_PRESS && nInput != CONTROL_INPUT_MOVE && nInput != 0x1a &&
        nInput != CONTROL_INPUT_MOVEON)
        return 0;
    if (ControlObject_FindByPoint(InputLayer_GetUI(), pPoint->nX, pPoint->nY,
                                  ComparePoint) != NULL)
        return 1;
    if (g_nGlobalFrame <= s_nLastFrame)
        return 0;
    s_nLastFrame = g_nGlobalFrame;
    if (CHAR_IsInStateGroup(pChar, STATES_CANNOT_WALK) ||
        !CHAR_SearchPathAsLocationAndNotify(pChar, GetMapX(pPoint->nX), GetMapY(pPoint->nY), 1,
                                            TouchGameObject_ArrivedLocation))
        return 1;
    nActID = pChar->pAction != NULL ? pChar->pAction->nID : ACT_ID_STAND; /* PORT: check added */
    pChar->nFlags &= (uint8_t)~CHAR_FLAG_COMBAT;
    HATESYSTEM_RemoveWho(pChar);
    if (nInput == CONTROL_INPUT_PRESS ||
        (nInput == CONTROL_INPUT_MOVE && nActID != ACT_ID_WALK && nActID != ACT_ID_WALK + 1))
        TouchGameObject_SetActionWalk(PLAYER_pActivePlayer, NULL);
    return 1;
}

/* 0x14f558 size 148. No callers */
int TouchGameObject_AddMap(void)
{
    ControlObject *pControl;

    if (InputLayer_GetRoot() == NULL)
        return 0;
    pControl =
        ControlObject_AddControlObject(InputLayer_GetMap(), 0, 0, 3, TouchGameObject_EventMap);
    if (pControl == NULL)
        return 0;
    ControlObject_SetRect(pControl, 0, 0, GRP_nDisplayW, GRP_nDisplayH);
    return 1;
}

/* 0x14f5ec size 44. (sic) the control stays; the layer loses its proc. No callers */
void TouchGameObject_DeleteMap(void)
{
    if (InputLayer_GetRoot() == NULL)
        return;
    ControlObject_SetProc(InputLayer_GetMap(), NULL);
    s_nLastFrame = 0;
}

/* ---- items ----------------------------------------------------------------------- */

/* 0x14f618 size 8: walking over it picks it up */
void TouchGameObject_PickItem(CHAR *pChar)
{
    (void)pChar;
}

/* 0x14f620 size 336 */
int64_t TouchGameObject_ProcessItem(ControlObject *pControl, int64_t nEvent,
                                    const TOUCHPOINT *pPoint, void *pParam)
{
    int x, y;

    (void)pControl;
    (void)pParam;
    if (nEvent != CONTROL_EVENT_RELEASE)
        return 0;
    x = GetMapX(pPoint->nX);
    y = GetMapY(pPoint->nY);
    if (CHAR_SearchPathAsLocationAndNotify(PLAYER_pActivePlayer, x, y, 1,
                                           TouchGameObject_PickItem)) {
        TouchGameObject_SetActionWalk(PLAYER_pActivePlayer, NULL);
        MAPITEMSYSTEM_MakeMsg(x, y);
    }
    return 1;
}

/* 0x14f770 size 264: first follows the item on the screen */
int64_t TouchGameObject_EventItem(ControlObject *pControl, int64_t nInput, const void *pParam,
                                  void *pParam2)
{
    const MAPITEM *pMapItem = ControlObject_GetData(pControl);
    UIRECT         rect = ControlObject_GetAbsoluteRect(pControl);

    ControlObject_SetRect(pControl, MAP_SCREEN_X(pMapItem->nX - 8), MAP_SCREEN_Y(pMapItem->nY - 8),
                          rect.nW, rect.nH);
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x14f878 size 116 */
int TouchGameObject_CompareItem(const ControlObject *pControl, const void *pKey)
{
    const MAPITEM *pMapItem = pKey, *pOwn = ControlObject_GetData(pControl);

    return pOwn == pMapItem && ITEM_GetID(pOwn->pItem) == ITEM_GetID(pMapItem->pItem);
}

/* 0x14f8ec size 212. No callers */
int TouchGameObject_AddItem(MAPITEM *pMapItem)
{
    ControlObject *pControl;

    if (pMapItem->pItem == NULL || InputLayer_GetRoot() == NULL)
        return 0;
    if (ControlObject_Find(InputLayer_GetItem(), pMapItem, TouchGameObject_CompareItem) == NULL) {
        pControl = ControlObject_AddControlObject(InputLayer_GetItem(), 0, 0, 3,
                                                  TouchGameObject_EventItem);
        ControlObject_SetRect(pControl, 0, 0, 0x20, 0x20);
        ControlObject_SetData(pControl, pMapItem);
        ControlObject_SetControlProc(pControl, TouchGameObject_ProcessItem);
    }
    return 1;
}

/* 0x14f9c0 size 120. No callers */
void TouchGameObject_DeleteItem(MAPITEM *pMapItem)
{
    ControlObject *pControl;

    if (pMapItem->pItem == NULL || InputLayer_GetRoot() == NULL)
        return;
    pControl = ControlObject_Find(InputLayer_GetItem(), pMapItem, TouchGameObject_CompareItem);
    if (pControl != NULL)
        ControlObject_Delete(&pControl);
}

/* ---- characters --------------------------------------------------------------------- */

/* Name invented: an enemy was touched; bRelease: the finger was lifted */
static void TouchEnemy(CHAR *pPlayer, CHAR *pEnemy, int64_t nInput, const TOUCHPOINT *pPoint,
                       int bRelease)
{
    CHAR_SetTarget(pPlayer, pEnemy);
    if (!bRelease) {
        if (pPlayer->nFlags & CHAR_FLAG_COMBAT) {
            if (pPlayer->pTarget != NULL) /* PORT: check added */
                CHAR_SetDirection(pPlayer,
                                  UTIL_GetDirection(pPlayer->nX, pPlayer->nY,
                                                    pPlayer->pTarget->nX, pPlayer->pTarget->nY));
        } else {
            TouchGameObject_EventMap(NULL, nInput, pPoint, NULL);
        }
    } else if (!(pPlayer->nFlags & CHAR_FLAG_COMBAT) || pPlayer->pTarget != pEnemy) {
        if (!CHAR_StartActionEx(pPlayer, CHAR_GetDefaultAttack(pPlayer), 0))
            CHAR_SetNextAction(pPlayer, CHAR_GetDefaultAttack(pPlayer), pEnemy);
    }
}

/* 0x14fa38 size 700: 0 when the touch missed the character */
int TouchGameObject_ProcessCharacter(ControlObject *pControl, int64_t nInput,
                                     const TOUCHPOINT *pPoint, int bRelease)
{
    CHAR  *pChar = ControlObject_GetData(pControl);
    CHAR  *pPlayer = PLAYER_pActivePlayer;
    UIRECT rect = ControlObject_GetRelativeRect(pControl);
    UIBOX  finger, box;

    rect.nX += MAP_SCREEN_X(pChar->nX);
    rect.nY += MAP_SCREEN_Y(pChar->nY);
    if (pChar == pPlayer)
        return Rect_IncludePointRelative(&rect, pPoint->nX, pPoint->nY) != 0;
    finger.nX1 = pPoint->nX - 12;
    finger.nY1 = pPoint->nY - 12;
    finger.nX2 = pPoint->nX + 32;
    finger.nY2 = pPoint->nY + 32;
    Rect_RToA(&rect, &box);
    if (!Rect_IsIntersect(&finger, &box))
        return 0;
    if (pChar->nTeam == CHAR_TEAM_NEUTRAL) {
        if (CHAR_SearchPathAsLocationAndNotify(pPlayer, pChar->nX, pChar->nY, 0, NULL))
            TouchGameObject_SetActionWalk(pPlayer, pChar);
    } else if (pChar->nTeam == CHAR_TEAM_ENEMY) {
        TouchEnemy(pPlayer, pChar, nInput, pPoint, bRelease);
    }
    return 1;
}

/* 0x14fcf4 size 84 */
int64_t TouchGameObject_EventCharacter(ControlObject *pControl, int64_t nInput, const void *pParam,
                                       void *pParam2)
{
    (void)pParam2;
    if (nInput < CONTROL_INPUT_PRESS || nInput > 0x1a)
        return 0;
    return TouchGameObject_ProcessCharacter(pControl, nInput, pParam,
                                            nInput == CONTROL_INPUT_RELEASE);
}

/* 0x14fd48 size 40 */
int TouchGameObject_CompareCharacter(const ControlObject *pControl, const void *pKey)
{
    return ControlObject_GetData(pControl) == pKey;
}

/* 0x14fd70 size 332: the area of the character and its face. No callers */
int TouchGameObject_AddCharacter(CHAR *pChar)
{
    ControlObject *pControl;
    UTILBOX        box = {-8, -8, 8, 8};
    UIRECT         rect, face = {0, 0, 0, 0};

    if (InputLayer_GetRoot() == NULL)
        return 0;
    if (pChar->nDisplayType != CHAR_DISPLAY_UNKNOWN) {
        int nFaceX = 0, nFaceY = 0;

        CHAR_GetFaceOffset(pChar, &nFaceX, &nFaceY);
        face.nX = -nFaceX;
        face.nY = -nFaceY;
        CHAR_GetAreaRect(pChar, 0, 0, &box);
    }
    rect.nX = box.nX1;
    rect.nY = box.nY1;
    rect.nW = box.nX2 - box.nX1;
    rect.nH = box.nY2 - box.nY1;
    pControl = ControlObject_Find(InputLayer_GetCharacter(), pChar, TouchGameObject_CompareCharacter);
    if (pControl == NULL)
        pControl = ControlObject_AddControlObject(InputLayer_GetCharacter(), 0, 0, 3,
                                                  TouchGameObject_EventCharacter);
    Rect_MergeRelative(&rect, &face);
    ControlObject_SetData(pControl, pChar);
    ControlObject_SetRect(pControl, rect.nX, rect.nY, rect.nW, rect.nH);
    return 1;
}

/* 0x14febc size 112. No callers */
void TouchGameObject_DeleteCharacter(CHAR *pChar)
{
    ControlObject *pControl;

    if (InputLayer_GetRoot() == NULL)
        return;
    pControl = ControlObject_Find(InputLayer_GetCharacter(), pChar, TouchGameObject_CompareCharacter);
    if (pControl != NULL)
        ControlObject_Delete(&pControl);
}
