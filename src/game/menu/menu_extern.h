/* menu_extern.h - functions and globals the menu and the save files use whose
 * owners have no header yet. menu_fallback.c holds a stand-in for each; CMake
 * drops a stand-in as soon as another source file defines the symbol. Do not
 * include it together with core_extern.h, which still has its own view of CHAR. */
#ifndef INOTIA_GAME_MENU_EXTERN_H
#define INOTIA_GAME_MENU_EXTERN_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ControlObject;

/* ---- the running game ------------------------------------------------------ */
extern uint8_t GAMEINFO_nActiveSlot;
extern int64_t GAMEINFO_nConnectCount;
extern int64_t GAMEINFO_nCreateTime;

/* ---- items ----------------------------------------------------------------- */
ITEM   *ITEMPOOL_Allocate(void);
void    ITEMPOOL_Free(ITEM *pItem);
int     ITEM_AddOptionEx(ITEM *pItem, int nKind, int nID, int nValue);
ITEM   *ITEMSYSTEM_CreateItem(int nItemID);
int64_t INVEN_GetMoney(void);
int     INVEN_SaveItem(ITEM *pItem);

/* ---- mercenaries ------------------------------------------------------------ */
#define MERCENARYSYSTEM_SLOT_COUNT 21

enum { /* MERCENARYSLOT.nFlags (names invented) */
    MERCENARYSLOT_USED   = 1,
    MERCENARYSLOT_FLAG_2 = 2,
    MERCENARYSLOT_FLAG_4 = 4 /* set for slots 1..6 when a game begins */
};

typedef struct MERCENARYSLOT { /* 0x14 bytes */
    uint8_t  nType;       /* +0 with nID: CHAR.nType and nID */
    uint8_t  unk_1;       /* +1 */
    uint16_t nID;         /* +2 */
    int16_t  nMapID;      /* +4 where it is when it is not in the party */
    int16_t  nX;          /* +6 */
    int16_t  nY;          /* +8 */
    uint8_t  nDirection;  /* +0xa */
    uint8_t  nFlags;      /* +0xb MERCENARYSLOT_* */
    int16_t  unk_c;       /* +0xc -1 */
    int16_t  unk_e;       /* +0xe -1 */
    int32_t  nExperience; /* +0x10 earned while away, added on loading */
} MERCENARYSLOT;
_Static_assert(sizeof(MERCENARYSLOT) == 0x14, "MERCENARYSLOT");

extern MERCENARYSLOT *MERCENARYSYSTEM_pSlotList;
extern int8_t         MERCENARYSYSTEM_nSlotCount;
extern uint32_t       MERCENARYGROUPSKILL_ui32LearnBits;
void MERCENARYSYSTEM_Initialize(void);
void MERCENARYSYSTEM_UpdateSkillLevel(CHAR *pChar, int nLevel);
void MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit(void);

/* ---- characters --------------------------------------------------------------- */
void MONSTERAI_Init(CHAR *pChar);

/* ---- quests, events, recipes, map state ----------------------------------------- */
#ifndef INOTIA_GAME_CORE_EXTERN_H
typedef struct QUESTSYSTEM_ENTRY { /* as in core_extern.h */
    uint16_t nQuestID;
    uint8_t  unk_2[10]; /* the first 8 are saved */
} QUESTSYSTEM_ENTRY;
extern QUESTSYSTEM_ENTRY *QUESTSYSTEM_pPool;
extern uint8_t  QUESTSYSTEM_nCount;
extern uint8_t *QUESTSYSTEM_pState; /* 0..3 for each quest */
#endif
int  QUESTSYSTEM_Add(int nQuestID);
void QUESTSYSTEM_Initialize(void);

extern uint8_t *EVTSYSTEM_pEventState; /* a bit per event */
extern uint8_t  EVTSYSTEM_nEventStateSize;
void EVTSYSTEM_SetEventState(int nEvent, int bOn);
void EVTSYSTEM_Initialize(void);
void EVTSYSTEM_InitializeVariable(void);
void EVTSYSTEM_SetReady(int nEvent);

extern uint8_t *MIXSYSTEM_pRecipeBook; /* a bit per recipe that has to be learned */
int  MIXSYSTEM_GetRecipeBookSize(void);
#define MAPTRASHSYSTEM_COUNT 256
extern uint8_t *MAPTRASHSYSTEM_pTrash; /* MAPTRASHSYSTEM_COUNT entries of 8 bytes */
void MAPTRASHSYSTEM_Initialize(void);
extern uint8_t *MAPSYSTEM_pSaveNotice; /* a bit per map */
int  MAPSYSTEM_GetSaveNoticeSize(void);
void MAPSYSTEM_InitializeSaveNotice(void);

extern uint8_t MAP_bFocusMove;
int  MAP_IsNoSave(int nMapID);
int  MAP_IsBlockingByPixel(int nX, int nY);
void MAP_LoadDeadMercenary(void);
void MAP_Initialize(void);
void MAP_SetEffect(int nEffect);
struct MAPLINK;
extern struct MAPLINK *MAPSYSTEM_pLink;
extern uint8_t MAPSYSTEM_nLinkCount;

/* ---- the rest of what GAME_Initialize resets --------------------------------------- */
void ACTTRANSSYSTEM_Initialize(void);
void ACTPOOL_Initialize(void);
void BUFFPOOL_Initialize(void);
void ASSYSTEM_Initialize(void);
void GENSYSTEM_Initialize(void);
void GOBJPOOL_Initialize(void);
void INVEN_Initialize(void);
void ITEMSYSTEM_Initialize(void);
void WEATHERSYSTEM_Initialize(void);
void WEATHERSYSTEM_Draw(void);
void MAPITEMSYSTEM_Initialize(void);
void INSTANTMSGSYSTEM_Unload(void);
void DEALSYSTEM_Initialize(void);

/* ---- the running game (state_game.c) ------------------------------------------------ */
extern int      SURFACE_nType; /* 0: no full-screen surface (store, help) */
extern uint8_t  MAP_nBaseEffect; /* 1: colour tone over the map */
extern int      GAMEPLAY_nFillTrans; /* percent; 100: no veil */
extern int      GAMEPLAY_nFillColor;
extern int64_t  GENSYSTEM_nCheckTime;
extern uint8_t  MAPITEMSYSTEM_bCheck;
extern int      EVTSYSTEM_nID;
extern uint8_t  tutorialpotion;
extern int64_t  tutorialstate;
extern uint8_t  tutorialdraw;
extern uint8_t  UIPlayPorting_bDrawFlag;
int  SURFACE_CheckProcess(void);  /* 1: the game stands still */
int  SURFACE_CheckPressKey(void); /* 1: it took the key */
void SURFACEPorting_Process(void);
void ACTTRANSSYSTEM_RemoveAll(void);
void ACTTRANSSYSTEM_Process(void);
void ACTTRANSSYSTEM_Draw(void);
void DEALSYSTEM_UnloadAll(void);
void EVTSYSTEM_Process(void);
void EVTSYSTEM_PressKey(int nCode);
void EVTSYSTEMPorting_Draw(void);
void GAMESTATE_PressKeyPlay(int nCode);
void GENSYSTEM_Process(void);
void GOBJSYSTEM_Process(void);
int  INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
                          int nParam7, int nParam8);
void INSTANTMSGSYSTEM_Process(void);
void INSTANTMSGSYSTEM_Draw(void);
void MAP_ApplySkillEffect(void);
void MAP_ProcessSkillEffect(void);
void MAP_MoveFocus(void);
void MAP_ProcessShake(void);
void MAPITEMSYSTEM_MakeMsg(int nX, int nY);
void MAPITEMSYSTEM_ProcessMsg(void);
void MAPITEMSYSTEM_ProcessPickupMsg(void);
void MAPITEMSYSTEM_ProcessDrop(void);
void MAPSYSTEM_ChangeMap(int nMapID, int nX, int nY, int nDirection); /* cells */
void NOTIFIER_Process(int nKind);
void UIGameMenu_SetGamePlayShortcutIndex(int nIndex);
int  UIGameMenu_GetShortcutMenuIndex(int64_t nCode);
int64_t UIGameMenu_OpenFromPlay(int64_t nMenu); /* 0: nothing opened */
void UIPlay_Create(int bVirtualKey);
void UIPlay_Init(void);
void UIPlay_Draw(void);
int64_t UIPlay_CallMenu(struct ControlObject *pControl);
void UIPlayPorting_Draw(void);
void UIPortrait_UnloadEvent(void);
void WEATHERSYSTEM_Process(void);

/* ---- the tutorial --------------------------------------------------------------------- */
extern int64_t tutorialsaveslot;
void TutorialInit(void);
void TutorialStart(void);
void T_Mainplayerset(void);

/* ---- helpers -------------------------------------------------------------------------- */
int MATH_GetRandom(int nMin, int nMax);
const char *MEMORYTEXT_GetText(int nTextID);

#ifdef __cplusplus
}
#endif
#endif
