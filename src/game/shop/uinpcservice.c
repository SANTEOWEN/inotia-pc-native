/* uinpcservice.c - UINpcRest_*, UINpcRevive_* and their scenes: see uinpcservice.h.
 * The costs and what the services do are PARTY's (char/player.h). */
#include "game/shop/uinpcservice.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/state.h"
#include "game/state/state_extern.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"
#include "game/ui/uiporting.h"

#define COLOR_FADE    1  /* COLOR_nValue row, black */
#define REST_FRAMES   18
#define REST_APPLY    15 /* the frame in which it works */
#define REVIVE_FRAMES 10
#define REVIVE_APPLY  5

enum { /* TEXTDATABASE rows */
    TEXTDATA_NO_MONEY   = 0xa,
    TEXTDATA_REST       = 0x13,
    TEXTDATA_NO_TARGET  = 0x16,
    TEXTDATA_REVIVE     = 0x1e
};
#define SYMBOL_RESTED 0x67 /* SYMBOLBASE row */
#define DISPLAY_MONEY 2    /* UIPopupMsg: with an amount of money */

static uint8_t  UINpc_RESTSTATE_nFrame;
static uint8_t  REVIVE_nFrame;
uint8_t         UINpcRevive_bSave;

static void FillScreen(int nAlpha)
{
    GRP_AddAlpha(nAlpha);
    GRP_nColor = (uint64_t)COLOR_nValue[COLOR_FADE];
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
}

/* ---- resting ------------------------------------------------------------------ */

/* 0x16bbc8 size 16 */
void UINpcRest_Init(void)
{
    UINpc_RESTSTATE_nFrame = 0;
}

/* 0x16bbd8 size 116: each frame darkens what the one before it left on the
 * screen, so it gets black at once and stays so until the game is drawn again */
void UINpcRest_DrawRest(void)
{
    static const uint8_t aAlpha[REST_FRAMES] = { /* 0xb3560, int there */
        0, 0, 25, 25, 50, 50, 75, 75, 100, 100, 75, 75, 50, 50, 25, 25, 0, 0
    };

    if (UINpc_RESTSTATE_nFrame < REST_FRAMES)
        FillScreen(aAlpha[UINpc_RESTSTATE_nFrame]);
}

/* 0x16bc4c size 164 */
uint8_t UINpcRest_ProcessRest(void)
{
    if (UINpc_RESTSTATE_nFrame >= REST_FRAMES)
        return 0;
    if (UINpc_RESTSTATE_nFrame == REST_APPLY) {
        PARTY_ApplyRest();
        INSTANTMSGSYSTEM_Add(0, MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_RESTED)->nText), 0, 0, 0, 0x1e, 0, NULL);
    }
    UINpc_RESTSTATE_nFrame++;
    return 1;
}

/* 0x16bd20 size 32 */
static void UINpcRest_Rest_ConfirmOK(intptr_t nParam)
{
    (void)nParam;
    INVEN_MinusMoney(PARTY_GetRestCost());
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC_REST);
}

/* 0x16bcf0 size 48 */
void UINpcRest_Rest_Confirm(void)
{
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_REST, 0, DISPLAY_MONEY, UINpcRest_Rest_ConfirmOK, NULL,
                                       PARTY_GetRestCost());
}

/* 0x16bd40 size 36 */
void UINpcRest_NoMoney_Confirm(void)
{
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_MONEY, DISPLAY_MONEY, NULL, PARTY_GetRestCost());
}

/* 0x2036cc size 24 */
void Scene_Init_POPUP_SC_NPC_REST(void)
{
    UINpcRest_Init();
}

/* 0x2036e4 size 76 */
void Scene_Process_POPUP_SC_NPC_REST(void)
{
    if (!UINpcRest_ProcessRest()) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
        UIPlayPorting_bDrawFlag = 1;
        return;
    }
    UINpcRest_DrawRest();
    GRPX_Start();
    GRPX_End();
}

/* 0x203730 size 20 */
void Scene_Terminate_POPUP_SC_NPC_REST(void)
{
    MAP_nPaintType = 0;
}

/* 0x203744 size 8 */
void Scene_Resume_POPUP_SC_NPC_REST(void)
{
}

/* 0x20374c size 8 */
int64_t Scene_Event_POPUP_SC_NPC_REST(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}

/* ---- reviving ------------------------------------------------------------------ */

/* 0x16bd64 size 16 */
void UINpcRevive_EnterRevive(void)
{
    REVIVE_nFrame = 0;
}

/* 0x16bd74 size 376: they get up where the active player stands. PORT: a revival
 * paid with gems (NetworkStore_i32UIInAppItemID 999) also gave a buff */
uint8_t UINpcRevive_ProcessRevive(void)
{
    int i, x, y;

    if (REVIVE_nFrame == REVIVE_FRAMES)
        return 0;
    if (REVIVE_nFrame == REVIVE_APPLY) {
        if (PARTY_IsWipeout()) {
            x = PARTY_nWipeoutX;
            y = PARTY_nWipeoutY;
        } else {
            x = PLAYER_pActivePlayer->nX;
            y = PLAYER_pActivePlayer->nY;
        }
        for (i = 0; i < PARTY_MAX; i++) {
            CHAR *pChar = PARTY_GetMember(i);

            if (pChar != NULL && pChar->nState == CHAR_STATE_DEAD)
                CHARSYSTEM_Revive(pChar, x, y, 100, 0);
        }
        PLAYER_SetActivePlayer(PLAYER_pMainPlayer);
        if (UINpcRevive_bSave) {
            if (SAVE_IsOK())
                SAVE_Save();
            UINpcRevive_bSave = 0;
        }
    }
    REVIVE_nFrame++;
    return 1;
}

/* 0x16beec size 168: dark after five frames, then light again */
void UINpcRevive_DrawRevive(void)
{
    int nAlpha;

    GAMESTATE_DrawPlay();
    if (REVIVE_nFrame < REVIVE_APPLY)
        nAlpha = REVIVE_nFrame * 10 + 50;
    else
        nAlpha = 100 - (REVIVE_nFrame - REVIVE_APPLY) * 100 / 5;
    FillScreen(nAlpha > 0 ? nAlpha : 0);
}

/* 0x16bfc4 size 44 */
static void UINpcRevive_Revive_ConfirmOK(intptr_t nParam)
{
    (void)nParam;
    INVEN_MinusMoney(PARTY_GetReviveCost());
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC_REVIVE);
}

/* 0x16bf94 size 48 */
void UINpcRevive_Revive_Confirm(void)
{
    UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_REVIVE, 0, DISPLAY_MONEY, UINpcRevive_Revive_ConfirmOK, NULL,
                                       PARTY_GetReviveCost());
}

/* 0x16bff0 size 20 */
void UINpcRevive_NoTargetConfirm(void)
{
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_TARGET, 0, NULL, 0);
}

/* 0x16c004 size 36 */
void UINpcRevive_NoMoney_Confirm(void)
{
    UIPopupMsg_CreateOKFromTextData(TEXTDATA_NO_MONEY, DISPLAY_MONEY, NULL, PARTY_GetReviveCost());
}

/* 0x20377c size 24 */
void Scene_Init_POPUP_SC_NPC_REVIVE(void)
{
    UINpcRevive_EnterRevive();
}

/* 0x203794 size 76 */
void Scene_Process_POPUP_SC_NPC_REVIVE(void)
{
    if (!UINpcRevive_ProcessRevive()) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
        UIPlayPorting_bDrawFlag = 1;
        return;
    }
    UINpcRevive_DrawRevive();
    GRPX_Start();
    GRPX_End();
}

/* 0x2037e0 size 20 */
void Scene_Terminate_POPUP_SC_NPC_REVIVE(void)
{
    MAP_nPaintType = 0;
}

/* 0x2037f4 size 8 */
void Scene_Resume_POPUP_SC_NPC_REVIVE(void)
{
}

/* 0x2037fc size 8 */
int64_t Scene_Event_POPUP_SC_NPC_REVIVE(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nType;
    (void)nParam;
    (void)nParam2;
    return 0;
}
