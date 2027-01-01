/* player.c - PLAYER: the hero, the steered character, the shortcut bar. */
#include "game/char/player.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/event/trial.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/securevar.h"
#include "game/state/clet.h"
#include "game/state/gameplay.h"
#include "game/sys/checktime.h"
#include "game/ui/ui.h"

CHAR          *PLAYER_pMainPlayer;
CHAR          *PLAYER_pActivePlayer;
CHAR          *PLAYER_pGazeTarget;
CHAR          *PLAYER_pNearNPC;
CHAR          *PLAYER_pShortcutPlayer;
PLAYERSHORTCUT PLAYER_ShortcutBar[CHAR_SHORTCUT_COUNT];
uint8_t        PLAYER_nShortcutIndex;
uint8_t        PLAYER_nHate;
uint8_t        PLAYER_nHateWaitFrame;
uint8_t        PLAYER_nDamageCount;

/* 0x001d5c3c size 212 */
void PLAYER_Initialize(void)
{
    PLAYER_pMainPlayer = NULL;
    PLAYER_pGazeTarget = NULL;
    PLAYER_pNearNPC = NULL;
    PLAYER_pActivePlayer = NULL;
    PLAYER_InitializeShortcut();
    PLAYER_InitializeHate();
}

/* 0x001d5d10 size 80 */
int PLAYER_SetMainPlayer(CHAR *pChar)
{
    PLAYER_pMainPlayer = pChar;
    if (pChar != NULL) {
        PARTY_Include(pChar);
        pChar->nTeam = CHAR_TEAM_PARTY;
        CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    }
    SV_MainCharacterSet(pChar);
    return 1;
}

/* The active player is close enough to talk to (name invented) */
static int PLAYER_IsNear(const CHAR *pChar)
{
    return MATH_Abs(pChar->nX - PLAYER_pActivePlayer->nX) +
               MATH_Abs(pChar->nY - PLAYER_pActivePlayer->nY) < 25;
}

/* 0x001d5d60 size 272 */
int PLAYER_DoCheckNearNPC(void)
{
    if (PLAYER_pNearNPC != NULL) {
        if (PLAYER_IsNear(PLAYER_pNearNPC)) {
            return 1;
        }
        PLAYER_pNearNPC = NULL;
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState == CHAR_STATE_NORMAL && pChar->nType == CHAR_TYPE_NPC &&
            CHAR_GetPartyIndex(pChar) == -1 && PLAYER_IsNear(pChar)) {
            PLAYER_pNearNPC = pChar;
            return 1;
        }
    }
    return 0;
}

/* 0x001d5e70 size 244 */
int PLAYER_SetActivePlayer(CHAR *pChar)
{
    if (pChar == NULL) {
        return 0;
    }
    if (PLAYER_pActivePlayer != NULL) {
        PLAYER_pActivePlayer->nControl = CHAR_CONTROL_AI;
    }
    PLAYER_pActivePlayer = pChar;
    PLAYER_MakeShortcut(pChar);
    pChar->nControl = CHAR_CONTROL_PLAYER;
    if (pChar->pAction == NULL || !CHAR_IsCurrentActionWalk(pChar)) {
        MAP_SetFocusMove(pChar->nX, pChar->nY, 12);
    } else {
        MAP_bFocusMove = 0;
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        PLAYKEY_bPressed = 0;
        MAP_nPaintType = 0;
        MAP_SetFocus(pChar->nX, pChar->nY);
    }
    if (pChar->pTarget != NULL && pChar->pTarget == SCROLLTEXT_Target.pTarget) {
        SCROLLTEXT_Initialize(&SCROLLTEXT_Target);
        SCROLLTEXT_SetTarget(pChar->pTarget);
    }
    return 1;
}

/* 0x001d5f64 size 248 */
void PLAYER_MakeShortcut(CHAR *pChar)
{
    PLAYER_InitializeShortcut();
    PLAYER_pShortcutPlayer = pChar;
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        int nType = CHAR_GetShortcutType(pChar, i);

        if (nType != CHAR_SHORTCUT_NONE) {
            PLAYER_PutShortcut(pChar, i, nType, CHAR_GetShortcutID(pChar, i));
        }
    }
}

/* 0x001d605c size 128 */
void PLAYER_InitializeShortcut(void)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        SHORTCUT_Initialize(&PLAYER_ShortcutBar[i]);
    }
    PLAYER_nShortcutIndex = 0;
}

/* 0x001d60dc size 16 */
void SHORTCUT_Initialize(PLAYERSHORTCUT *pShortcut)
{
    pShortcut->nType = CHAR_SHORTCUT_NONE;
    pShortcut->nState = 1;
    pShortcut->nPrevState = 0;
    pShortcut->u.nCount = 0;
}

/* 0x001d6758 size 400 */
int SHORTCUT_GetState(CHAR *pChar, PLAYERSHORTCUT *pShortcut)
{
    int nState;

    if (pShortcut == NULL || pShortcut->nType == CHAR_SHORTCUT_NONE) {
        return SHORTCUT_EMPTY;
    }
    if (pShortcut->nState != SHORTCUT_UNKNOWN) {
        return pShortcut->nState;
    }
    if (pShortcut->nType == CHAR_SHORTCUT_ITEM) {
        const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(pShortcut->nID);
        int64_t nReadyTick;

        if (pShortcut->u.nCount == 0) {
            pShortcut->nState = SHORTCUT_UNUSABLE;
            return SHORTCUT_UNUSABLE;
        }
        if (pData->nFlags & 0x20 && TRIAL_IsOn()) { /* PORT: no potion there */
            pShortcut->nState = SHORTCUT_UNUSABLE;
            return SHORTCUT_UNUSABLE;
        }
        if (pData->nFlags & 0x20) {
            nReadyTick = CHECKTIME_nPotionTick;
        } else if (pData->nClassMask & 1) { /* consumables: a buff item */
            nReadyTick = CHECKTIME_nBuffItemTick;
        } else {
            pShortcut->nState = SHORTCUT_READY;
            return SHORTCUT_READY;
        }
        nState = nReadyTick < g_nGlobalCoolTimeCount ? SHORTCUT_READY : SHORTCUT_COOLTIME;
    } else if (pShortcut->nType == CHAR_SHORTCUT_ACT) {
        switch (CHAR_GetActionState(pChar, pShortcut->u.pAct, 1)) {
        case 0:  nState = SHORTCUT_READY; break;
        case 1:  nState = SHORTCUT_NO_WEAPON; break;
        case 2:  nState = SHORTCUT_COOLTIME; break;
        case 5:  nState = SHORTCUT_NO_MANA; break;
        case 6:  nState = SHORTCUT_NO_TARGET; break;
        default: nState = SHORTCUT_UNUSABLE; break;
        }
    } else {
        return SHORTCUT_UNKNOWN;
    }
    pShortcut->nState = (uint8_t)nState;
    if (nState == SHORTCUT_READY && pShortcut->nPrevState != SHORTCUT_READY) {
        pShortcut->nReadyFrame = 3;
    }
    return nState;
}

/* 0x001d68e8 size 20 */
void SHORTCUT_ResetState(PLAYERSHORTCUT *pShortcut)
{
    pShortcut->nPrevState = pShortcut->nState;
    pShortcut->nState = 1;
}

/* 0x001d60ec size 288 */
int PLAYER_PutShortcut(CHAR *pChar, int nIndex, int nType, int nID)
{
    PLAYERSHORTCUT *pShortcut;

    if (nIndex < 0 || nIndex >= CHAR_SHORTCUT_COUNT) {
        return 0;
    }
    pShortcut = &PLAYER_ShortcutBar[nIndex];
    pShortcut->nType = (uint8_t)nType;
    pShortcut->nID = (uint16_t)nID;
    if (nType == CHAR_SHORTCUT_ITEM) {
        pShortcut->nIcon = (uint16_t)ITEMDATABASE_GET(nID)->nIcon;
        pShortcut->u.nCount = INVEN_GetItemCount(nID);
    } else if (nType == CHAR_SHORTCUT_ACT) {
        pShortcut->nIcon = ACTDATABASE_GET(nID)->nIcon;
        pShortcut->u.pAct = CHAR_FindAction(pChar, nID);
    } else {
        pShortcut->nIcon = 0;
    }
    CHAR_SetShortcutType(pChar, nIndex, nType);
    CHAR_SetShortcutID(pChar, nIndex, nID);
    return 1;
}

/* 0x001d620c size 112 */
void PLAYER_UpdateShortcut(int nItemID)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (PLAYER_ShortcutBar[i].nType == CHAR_SHORTCUT_ITEM && PLAYER_ShortcutBar[i].nID == nItemID) {
            PLAYER_ShortcutBar[i].u.nCount = INVEN_GetItemCount(nItemID);
        }
    }
}

/* 0x001d627c size 44 */
void PLAYER_ScrollShortcut(void)
{
    PLAYER_nShortcutIndex = (uint8_t)((PLAYER_nShortcutIndex + 6) % CHAR_SHORTCUT_COUNT);
}

/* 0x001d62a8 size 384 */
int PLAYER_FindShortcut(int nType, int nID)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (PLAYER_ShortcutBar[i].nType == nType && PLAYER_ShortcutBar[i].nID == nID) {
            return i;
        }
    }
    return -1;
}

/* 0x001d6428 size 216 */
int PLAYER_AddShortcut(CHAR *pChar, int nType, int nID)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (PLAYER_ShortcutBar[i].nType == CHAR_SHORTCUT_NONE) {
            return PLAYER_PutShortcut(pChar, i, nType, nID);
        }
    }
    return 0;
}

/* 0x001d6500 size 24 */
void PLAYER_RemoveShortcut(CHAR *pChar, int nIndex)
{
    PLAYER_ShortcutBar[nIndex].nType = CHAR_SHORTCUT_NONE;
    CHAR_SetShortcutType(pChar, nIndex, CHAR_SHORTCUT_NONE);
}

/* 0x001d6518 size 132 */
void PLAYER_RemoveShortcutAll(CHAR *pChar, int nType, int nID)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (PLAYER_ShortcutBar[i].nType == nType && PLAYER_ShortcutBar[i].nID == nID) {
            PLAYER_RemoveShortcut(pChar, i);
        }
    }
}

/* 0x001d659c size 444 */
void PLAYER_RemoveShortcutType(CHAR *pChar, int nType)
{
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (PLAYER_ShortcutBar[i].nType == nType) {
            PLAYER_RemoveShortcut(pChar, i);
        }
    }
}

/* 0x001d6e78 size 40 */
void PLAYER_InitializeHate(void)
{
    PLAYER_nHate = 0;
    PLAYER_nHateWaitFrame = 0;
    PLAYER_nDamageCount = 0;
}

/* 0x001d6ea0 size 48 */
void PLAYER_AddHate(void)
{
    if (PLAYER_nHate < 2) {
        PLAYER_nHate++;
        PLAYER_nHateWaitFrame = 30;
    }
}

/* 0x001d6ed0 size 52 */
void PLAYER_ProcessHate(void)
{
    if (PLAYER_nHate == 0) {
        return;
    }
    if (PLAYER_nHateWaitFrame != 0) {
        PLAYER_nHateWaitFrame--;
    } else {
        PLAYER_nHate--;
    }
}

/* 0x001d6f04 size 24 */
int PLAYER_IsHateOn(void)
{
    return PLAYER_nHate == 2;
}

/* Name invented; the part of GAMESTATE_PressKeyPlay (0x0013c9f0) for a held direction
 * key: one step of the active character in this frame. */
void PLAYER_WalkByKey(int nDirection)
{
    CHAR *pChar = PLAYER_pActivePlayer;
    int nBlock;

    pChar->bActionPending = 0;
    CHAR_PickItemAll(pChar, 12);
    if (pChar->bWaitCoord) { /* still on its way to the next multiple of 8 */
        return;
    }
    if (!CHAR_IsCurrentActionWalk(pChar)) {
        CHAR_StartActionID(pChar, ACT_WALK);
    }
    if (CHAR_IsInStateGroup(pChar, 1 << CHARSTATE_NO_CHASE)) { /* breaks off a stance */
        CHAR_RemoveBuffbyID(pChar, 0x1f);
        CHAR_RemoveBuffbyID(pChar, 0x24);
        CHAR_CreateBuff(pChar, pChar, 0x56, 0);
    }
    if (nDirection != pChar->nDirection && ((pChar->nX & 7) != 0 || (pChar->nY & 7) != 0)) {
        pChar->bWaitCoord = 1;
        return;
    }
    CHAR_SetDirection(pChar, nDirection);
    CHAR_SetTarget(pChar, NULL);
    if (GAMEPLAY_GoMapLinkByChar(pChar, pChar->nX >> 4, pChar->nY >> 4, 1)) {
        return;
    }
    nBlock = CHAR_Move(pChar, nDirection, CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED), 0);
    if (nBlock == 0 && CHAR_HasExtraStep(pChar)) { /* PORT */
        if (GAMEPLAY_GoMapLinkByChar(pChar, pChar->nX >> 4, pChar->nY >> 4, 1)) {
            return;
        }
        CHAR_Move(pChar, nDirection, CHAR_GetAttr(pChar, CHAR_ATTR_MOVE_SPEED), 0);
    }
    if (nBlock != 0) {
        if ((pChar->nX & 7) != 0 || (pChar->nY & 7) != 0) {
            pChar->bWaitCoord = 1;
        } else if (nBlock == 3) {
            return;
        } else if (nBlock == 1) {
            CHAR_MoveAsBlock(pChar); /* slides around the corner */
        }
    }
    if (pChar->pAction->nFrameCount != 0) {
        pChar->nAniFrame = (int8_t)((pChar->nAniFrame + 1) % pChar->pAction->nFrameCount);
    }
}
