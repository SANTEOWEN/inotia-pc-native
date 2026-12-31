/* GAME_* and GAMEINFO_*: a clean slate, a new game, a saved game. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/herolook.h"
#include "game/char/mastermode.h"
#include "game/char/firetalent.h"
#include "game/char/teleport.h"
#include "game/event/trial.h"
#include "game/char/player.h"
#include "game/core/autosave.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/draw/effect.h"
#include "game/draw/mapfeature.h"
#include "game/draw/mappalette.h"
#include "game/item/item.h"
#include "game/hud/fightinfo.h"
#include "game/menu/menu.h"
#include "game/shop/dealsystem.h"
#include "game/menu/menu_extern.h"
#include "game/menu/entername.h"
#include "game/menu/selectmode.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/heroname.h"
#include "game/sys/checktime.h"
#include "game/sys/flurry.h"
#include "game/sys/soundsystem.h"
#include "game/ui/ui.h"
#include "platform/cs/cs.h"

#define ITEMDATA_BAG    4 /* names invented */
#define ITEMDATA_POTION 5
#define MAPID_SELECT_CHARACTER 6

int64_t GAMEINFO_nCreateTime;   /* 0x2eb580 */
int64_t GAMEINFO_nConnectCount; /* 0x2eb588 */
uint8_t GAMEINFO_nActiveSlot;   /* 0x2eb590 */
int64_t GAMEINFO_nStartTime;    /* 0x2eb598 */

/* 0x1b2f4c size 44 */
void GAMEINFO_Create(void)
{
    GAMEINFO_nCreateTime = CS_knlCurrentTime();
    GAMEINFO_nConnectCount = 0;
}

/* 0x1b28d0 size 216 */
void GAME_Initialize(void)
{
    GAMEINFO_nStartTime = CS_knlCurrentTime();
    g_nGlobalCoolTimeCount = 0;
    CHECKTIME_Initialize();
    CHARSYSTEM_Initialize();
    ACTTRANSSYSTEM_Initialize();
    ACTPOOL_Initialize();
    ASSYSTEM_Initialize();
    PATHPOOL_Initialize();
    BUFFPOOL_Initialize();
    CHARLOCSYSTEM_Initialize();
    CHARSTATEPOOL_Initialize();
    EFFECTSYSTEM_initialize();
    EVTSYSTEM_Initialize();
    EVTSYSTEM_InitializeVariable();
    GENSYSTEM_Initialize();
    GOBJPOOL_Initialize();
    HATESYSTEM_Initialize();
    HEROLOOK_Initialize();   /* PORT */
    MASTERMODE_Initialize(); /* PORT */
    TELEPORT_Initialize();   /* PORT */
    FIRETALENT_Initialize(); /* PORT */
    TRIAL_Initialize();      /* PORT */
    FAIRY_Initialize();      /* PORT */
    HERONAME_Set(""); /* PORT */
    INVEN_Initialize();
    ITEMSYSTEM_Initialize();
    MAP_Initialize();
    MAPSYSTEM_InitializeSaveNotice();
    MAPTRASHSYSTEM_Initialize();
    MAPPALETTE_Initialize();
    WEATHERSYSTEM_Initialize();
    MAPITEMSYSTEM_Initialize();
    MAP_SetEffect(0);
    MERCENARYSYSTEM_Initialize();
    NAMEHIDESYSTEM_Initialize();
    PARTY_Initialize();
    PLAYER_Initialize();
    QUESTSYSTEM_Initialize();
    SNASYS_UnloadAll();
    SOUNDSYSTEM_StopAll();
    INSTANTMSGSYSTEM_Unload();
    FIGHTINFO_Reset(); /* PORT */
    AUTOSAVE_Cancel(); /* PORT */
    GRP_InitializeFilter();
    GRP_InitializeColorTone();
    DEALSYSTEM_Initialize();
    SAVE_bSaveFlag = 1;
    MERCENARYGROUPSKILL_ui32LearnBits = 0;
}

/* 0x1b29a8 size 228: the class selection stands on a map */
void GAME_ExitSaveSlotSelectCharacter(void)
{
    GAME_Initialize();
    MAP_Load(MAPID_SELECT_CHARACTER, 1);
    MAINMENU_CreateSelectCharList();
}

/* 0x1b2a8c size 32 */
void GAME_ExitSelectCharacter(void)
{
    SOUNDSYSTEM_StopAll();
    MAP_UnloadTile();
    MAPFEATURESYSTEM_Destroy();
    CHARSYSTEM_ClearAll();
    MAINMENU_ReleaseSelectCharList();
}

/* 0x1b2aac size 572 */
void GAME_StartNewGame(int nSlot, int nClass, const char *szName)
{
    CHAR *pHero;
    ITEM *pItem;

    GAME_Initialize();
    MASTERMODE_Set(MAINMENU_bMasterMode); /* PORT */
    HERONAME_Set(MAINMENU_szHeroName);
    HEROLOOK_StartNewGame();              /* PORT */
    GAMEINFO_Create();
    GAMEINFO_nActiveSlot = (uint8_t)nSlot;
    pHero = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, nClass);
    if (pHero == NULL)
        return;
    snprintf(CHARSYSTEM_pHeroName, CHAR_NAME_SIZE, "%s", szName); /* PORT: cut, not aborted */
    PLAYER_SetMainPlayer(pHero);
    PLAYER_SetActivePlayer(pHero);
    CHARSYSTEM_nHeroMercenarySlot = pHero->nMercenarySlot;
    pHero->nControl = 0;
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(ITEMDATA_BAG);
    INVEN_pBagSlot[INVEN_BAG_QUEST] = ITEMSYSTEM_CreateItem(ITEMDATA_BAG);
    pItem = ITEMSYSTEM_CreateItem(ITEMDATA_POTION);
    if (pItem != NULL) { /* PORT: check */
        pItem->nValue = UTIL_SetBitValue((int)pItem->nValue, 31, 25, 5);
        INVEN_SaveItem(pItem);
    }
    CHAR_SetShortcutType(pHero, 5, CHAR_SHORTCUT_ITEM);
    CHAR_SetShortcutID(pHero, 5, ITEMDATA_POTION);
    MERCENARYSYSTEM_OpenAll(); /* PORT: offline, only 1..6 */
    EVTSYSTEM_SetReady(0); /* the opening */
    Flurry_EventMainCharacterLevel();
}

/* 0x1b2ce8 size 272: GAMESTATE_EnterMapChange loads the slot */
void GAME_StartResumeGame(int nSlot)
{
    GAME_Initialize();
    GAMEINFO_nActiveSlot = (uint8_t)nSlot;
    STATE_Set(STATE_GAME);
    MAPCHANGE_Set(-1, -1, -1, 0);
    GAMESTATE_SetState(GAMESTATE_MAPCHANGE);
}

/* 0x1b2df8 size 56 */
void GAME_Exit(void)
{
    SNASYS_UnloadAll();
    DEALSYSTEM_UnloadAll();
    MAP_UnloadTile();
    MAPFEATURESYSTEM_Destroy();
    SOUNDSYSTEM_StopAll();
    INSTANTMSGSYSTEM_Unload();
    FIGHTINFO_Reset(); /* PORT */
    GRP_InitializeFilter();
    GRP_InitializeColorTone();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
}

/* 0x1b2e30 size 100 */
void GAME_ChangeMap(void)
{
    MAP_Initialize();
    SNASYS_UnloadAll();
    DEALSYSTEM_UnloadAll();
    PLAYER_pGazeTarget = NULL;
    PLAYER_pNearNPC = NULL;
    GENSYSTEM_Initialize();
    MAP_UnloadTile();
    MAPFEATURESYSTEM_Destroy();
    MAPITEMSYSTEM_Unload();
    WEATHERSYSTEM_Initialize();
    INSTANTMSGSYSTEM_Unload();
    FIGHTINFO_Reset(); /* PORT */
    AUTOSAVE_Cancel(); /* PORT */
    MAP_nTileCount = 0;
    MAP_bFocusMove = 0;
}
