/* gameplay.c - GAMEPLAY_*: the ways to other maps, and GAMESTATE_PressKeyPlay:
 * what the keys do while the game is played. */
#include "game/state/gameplay.h"

#include <stddef.h>

#include "game/char/act.h"
#include "game/char/bossparry.h"
#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/event/trial.h"
#include "game/hud/hud.h"
#include "game/sgl/grp.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"

#define MAPID_BACK 5 /* this map leads back to where one came from */

/* ---- to another map ------------------------------------------------------------------- */

/* 0x0013c744 size 36 : OK in the message that the game cannot be saved there */
void GAMEPLAY_AlaramSaveNotice(intptr_t nMapID)
{
    PARTY_MoveBack();
    MAPSYSTEM_SetSaveNoticeOn((int)nMapID);
}

/* 0x0013c618 size 300 */
int GAMEPLAY_GoMapLink(const MAPLINK *pLink)
{
    if (pLink == NULL) {
        return 0;
    }
    if (MAP_nID == MAPID_BACK) {
        MAPCHANGE_Set(MAPPREVLINK_Info.nMapID, MAPPREVLINK_Info.nX, MAPPREVLINK_Info.nY,
                      MAPPREVLINK_Info.nDirection);
    } else {
        int nMapID = MAPLINK_GetMapID(pLink);

        if (MAP_IsNoSave(nMapID) && !MAPSYSTEM_IsSaveNotice(nMapID)) {
            UIPopupMsg_CreateOKFromTextData(0x1b, 0, GAMEPLAY_AlaramSaveNotice, nMapID);
            return 1;
        }
        MAPCHANGE_Set(nMapID, pLink->nTargetX, pLink->nTargetY, MAPLINK_GetTargetDirection(pLink));
    }
    if (CHAR_FindReviveStateInParty(PLAYER_pActivePlayer)) { /* not while somebody is getting up */
        INSTANTMSGSYSTEM_Add(0, MEMORYTEXT_GetText(SYMBOLBASE_GET(0x86)->nText), 0, 0, 0, 30, 0, NULL);
        return 0;
    }
    GAMESTATE_SetState(GAMESTATE_MAPCHANGE);
    return 1;
}

/* 0x0013c768 size 96 */
int GAMEPLAY_GoMapLinkByChar(CHAR *pChar, int nCX, int nCY, int bDirection)
{
    if (!(MAP_nBaseInfo[nCY][nCX] & MAP_INFO_LINK)) {
        return 0;
    }
    return GAMEPLAY_GoMapLink(bDirection ? MAP_FindMapLink(nCX, nCY, pChar->nDirection)
                                         : MAP_FindMapLinkNoDir(nCX, nCY));
}

/* ---- keys -------------------------------------------------------------------------------- */

/* The OK key in front of an NPC; 0 when there is nobody who has something to
 * say (name invented) */
static int gameplay_TalkToNPC(CHAR *pChar)
{
    CHAR *pNPC = PLAYER_pNearNPC;
    unsigned nFunction;

    if (TRIAL_IsHunting()) { /* PORT: too late to talk */
        return 0;
    }
    if (pNPC == NULL || pNPC->nState != CHAR_STATE_NORMAL || CHAR_GetDistance(pChar, pNPC) >= 7 ||
        CHAR_GetDirectionForCharacter(pChar, pNPC) != pChar->nDirection) {
        return 0;
    }
    if (EVTSYSTEM_DoCheckAllEvent(2) != -1) {
        CHAR_StartActionID(pChar, ACT_STAND);
        return 1;
    }
    nFunction = (unsigned)NPCSYSTEM_CheckFunctionDisplay(pNPC->nID);
    if (nFunction >= 2) {
        return 0;
    }
    CHAR_StartActionID(pChar, ACT_STAND);
    if (!UINpc_InitNPC()) {
        return 1;
    }
    UIPlayPorting_bDrawFlag = 0;
    if (nFunction != 0) {
        UINpc_ExeCurrentNpcTask();
        return 1;
    }
    if (tutorialstate == 14) {
        tutorialstate = Tutorialgetstate();
        t_dealersaveinfo = 1;
    }
    /* PORT: the first one */
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, TRIAL_HasHub(pNPC->nID) ? POPUP_SC_TALENTS : POPUP_SC_NPC);
    return 1;
}

/* 0x0013c9f0 size 1420 */
void GAMESTATE_PressKeyPlay(int nCode)
{
    static const struct {
        uint8_t nKey, nDirection;
    } aWalk[] = { /* the first one that fits */
        { KEYSET_LEFT, DIR_LEFT }, { KEYSET_RIGHT, DIR_RIGHT }, { KEYSET_UP, DIR_UP }, { KEYSET_DOWN, DIR_DOWN }
    };
    CHAR *pChar = PLAYER_pActivePlayer;

    if (pChar == NULL || pChar->nLife < 1) { /* PORT: first check */
        return;
    }
    if (nCode == KEY_PARRY) { /* PORT: once for each press */
        KEY_bPressed = 0;
        if (BOSSPARRY_IsFight()) {
            BOSSPARRY_Press();
        }
        return;
    }
    if (KEYSET_HasCodeImpl(nCode, KEYSET_SCROLL_SHORTCUT)) {
        PLAYER_ScrollShortcut();
        return;
    }
    if (KEYSET_HasCodeImpl(nCode, KEYSET_NEXT_MAP)) {
        UIPlay_NextMap();
        return;
    }
    if (KEYSET_HasCodeImpl(nCode, KEYSET_NEXT_MEMBER)) {
        PARTY_SetNextActivePlayer();
        return;
    }
    if (KEYSET_HasCodeImpl(nCode, KEYSET_PREV_MEMBER)) { /* goes on, with the member before it (sic) */
        PARTY_SetPrevActivePlayer();
    }
    /* PORT: offline, KEYSET_SHOP opened the shop here */
    if (KEYSET_HasCodeImpl(nCode, KEYSET_MAP_NAME)) {
        INSTANTMSGSYSTEM_Add(3, MEMORYTEXT_GetText(MAPINFOBASE_GET(MAP_nID)->nNameText), 0, 0, 5, 21, 0, NULL);
        return;
    }

    if (CHAR_ProcessShortcut(pChar, nCode)) {
        KEY_bPressed = 0;
        return;
    }
    if (tutorialpotion) {
        return;
    }
    if (CHAR_IsInStateGroup(pChar, 0x11c) || CHAR_IsSkillOn(pChar)) {
        KEY_bPressed = 0;
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (KEYSET_HasCodeImpl(nCode, aWalk[i].nKey)) {
            PLAYER_WalkByKey(aWalk[i].nDirection);
            return;
        }
    }
    if (!KEYSET_HasCodeImpl(nCode, KEYSET_OK)) {
        PLAYKEY_bPressed = 1; /* for the AI step of the character (CHAR_ProcessAI) */
        PLAYKEY_nCode = nCode;
        return;
    }
    if (gameplay_TalkToNPC(pChar)) {
        return;
    }
    if (CHAR_IsCurrentActionStand(pChar) && CHAR_StartActionEx(pChar, CHAR_GetDefaultAttack(pChar), 1) &&
        tutorialstate == 4) {
        tutorialstate = 5;
    }
}

/* ---- the marks on the ground ------------------------------------------------------------ */

#define FOCUS_PACK          8
#define FOCUS_SPRITE_PLAYER 0xf4
#define FOCUS_SPRITE_TARGET 0xf5
#define FOCUS_SPRITE_GAZE   0xf6

/* 0x0013cf7c size 540 : below the active player, below his target (it swells while
 * CHAR_nTargetFrame runs down) and below what a touch has chosen */
void GAMEPLAY_DrawFocus(void)
{
    const CHAR *pPlayer = PLAYER_pActivePlayer;

    GRP_AddFilter(GRP_FILTER_SCREEN);
    if (pPlayer != NULL && pPlayer->nState == CHAR_STATE_NORMAL && !TELEPORT_IsHidden(pPlayer)) { /* PORT: the last */
        const CHAR *pTarget = pPlayer->pTarget;

        SPR_Draw(SNASYS_GetSprite(FOCUS_PACK, FOCUS_SPRITE_PLAYER), MAP_SCREEN_X(pPlayer->nX),
                 MAP_SCREEN_Y(pPlayer->nY));
        if (pTarget != NULL && pTarget->nState == CHAR_STATE_NORMAL) {
            const SPR *pSprite = SNASYS_GetSprite(FOCUS_PACK, FOCUS_SPRITE_TARGET);
            const int x = MAP_SCREEN_X(pTarget->nX);
            const int y = MAP_SCREEN_Y(pTarget->nY);

            if (CHAR_nTargetFrame > 0) {
                SPR_DrawEx(pSprite, x, y, 0, 0, CHAR_nTargetFrame % 6 * 10 + 80);
                CHAR_nTargetFrame--;
            } else {
                SPR_Draw(pSprite, x, y);
            }
        }
    }
    if (PLAYER_pGazeTarget != NULL && PLAYER_pGazeTarget->nState == CHAR_STATE_NORMAL) {
        SPR_Draw(SNASYS_GetSprite(FOCUS_PACK, FOCUS_SPRITE_GAZE), MAP_SCREEN_X(PLAYER_pGazeTarget->nX),
                 MAP_SCREEN_Y(PLAYER_pGazeTarget->nY));
    }
    GRP_RemoveFilter();
}
