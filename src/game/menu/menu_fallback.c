/* menu_fallback.c - stand-ins for the symbols of menu_extern.h, char/ and
 * item/ that the menu and the save files need before their owners land.
 *
 * NOT decompiled code. Each definition sits inside "#ifndef INOTIA_HAVE_<name>",
 * which cmake/inotia_core.cmake defines as soon as another source file defines
 * the symbol. The accessors and pools work, so that save files can be tested. */
#include "game/menu/menu_extern.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/state/state.h"
#include "game/sys/securevar.h"
#include "game/todo.h"

#if defined(__GNUC__) || defined(__clang__)
#define MENU_FALLBACK_UNUSED __attribute__((unused))
#else
#define MENU_FALLBACK_UNUSED
#endif


/* ---- items ----------------------------------------------------------------- */
#ifndef INOTIA_HAVE_INVEN_nMoney
int64_t INVEN_nMoney;
#endif
#ifndef INOTIA_HAVE_INVEN_pBagSlot
ITEM *INVEN_pBagSlot[INVEN_BAG_COUNT];
#endif
#ifndef INOTIA_HAVE_INVEN_pItem
ITEM *INVEN_pItem[INVEN_BAG_COUNT][INVEN_SLOT_COUNT];
#endif
#ifndef INOTIA_HAVE_INVEN_GetMoney
int64_t INVEN_GetMoney(void) { return INVEN_nMoney; }
#endif
#ifndef INOTIA_HAVE_INVEN_Initialize
void INVEN_Initialize(void)
{
    INVEN_nMoney = 0;
    memset(INVEN_pBagSlot, 0, sizeof INVEN_pBagSlot);
    memset(INVEN_pItem, 0, sizeof INVEN_pItem);
}
#endif
#ifndef INOTIA_HAVE_ITEMPOOL_Allocate
ITEM *ITEMPOOL_Allocate(void) { return calloc(1, sizeof(ITEM)); }
#endif
#ifndef INOTIA_HAVE_ITEMPOOL_Free
void ITEMPOOL_Free(ITEM *pItem)
{
    while (pItem->pOption != NULL) {
        ITEMOPT *pNext = pItem->pOption->pNext;

        free(pItem->pOption);
        pItem->pOption = pNext;
    }
    free(pItem);
}
#endif
#ifndef INOTIA_HAVE_ITEM_AddOptionEx
int ITEM_AddOptionEx(ITEM *pItem, int nKind, int nID, int nValue)
{
    ITEMOPT **pp = &pItem->pOption;

    while (*pp != NULL)
        pp = &(*pp)->pNext;
    *pp = calloc(1, sizeof(ITEMOPT));
    if (*pp == NULL)
        return 0;
    (*pp)->nInfo = (uint16_t)(nKind << 13 | (nID & 0x7f));
    (*pp)->nValue = (int16_t)nValue;
    return 1;
}
#endif

/* ---- mercenaries ----------------------------------------------------------- */
MENU_FALLBACK_UNUSED static MERCENARYSLOT fallback_aMercenarySlot[MERCENARYSYSTEM_SLOT_COUNT];
#ifndef INOTIA_HAVE_MERCENARYSYSTEM_pSlotList
MERCENARYSLOT *MERCENARYSYSTEM_pSlotList = fallback_aMercenarySlot;
#endif
#ifndef INOTIA_HAVE_MERCENARYSYSTEM_nSlotCount
int8_t MERCENARYSYSTEM_nSlotCount = MERCENARYSYSTEM_SLOT_COUNT;
#endif
#ifndef INOTIA_HAVE_MERCENARYGROUPSKILL_ui32LearnBits
uint32_t MERCENARYGROUPSKILL_ui32LearnBits;
#endif
#ifndef INOTIA_HAVE_MERCENARYSYSTEM_Initialize
void MERCENARYSYSTEM_Initialize(void)
{
    int i;

    for (i = 0; i < MERCENARYSYSTEM_nSlotCount; i++) {
        MERCENARYSYSTEM_pSlotList[i].nFlags &= 0xf8;
        MERCENARYSYSTEM_pSlotList[i].unk_c = -1;
        MERCENARYSYSTEM_pSlotList[i].unk_e = -1;
        MERCENARYSYSTEM_pSlotList[i].nExperience = 0;
    }
}
#endif
#ifndef INOTIA_HAVE_MERCENARYSYSTEM_UpdateSkillLevel
void MERCENARYSYSTEM_UpdateSkillLevel(CHAR *pChar, int nLevel) { (void)pChar; (void)nLevel; }
#endif
#ifndef INOTIA_HAVE_MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit
void MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit(void) {}
#endif

/* ---- characters ------------------------------------------------------------ */
MENU_FALLBACK_UNUSED static CHAR *fallback_CharPool(void)
{
    static CHAR aPool[CHARSYSTEM_POOL_SIZE];

    /* draw_fallback.c leaves the pool NULL */
    if (CHARSYSTEM_pPool == NULL)
        CHARSYSTEM_pPool = aPool;
    return CHARSYSTEM_pPool;
}
#ifndef INOTIA_HAVE_CHARSYSTEM_nHeroMercenarySlot
int8_t CHARSYSTEM_nHeroMercenarySlot = -1;
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Allocate
CHAR *CHARSYSTEM_Allocate(void)
{
    CHAR *pPool = fallback_CharPool();
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        if (pPool[i].nState == CHAR_STATE_FREE) {
            memset(&pPool[i], 0, sizeof pPool[i]);
            pPool[i].nState = CHAR_STATE_NORMAL;
            pPool[i].nMercenarySlot = -1;
            return &pPool[i];
        }
    }
    return NULL;
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Free
void CHARSYSTEM_Free(CHAR *pChar)
{
    int i;

    for (i = 0; i < CHAR_EQUIP_COUNT; i++)
        if (pChar->pEquip[i] != NULL)
            ITEMPOOL_Free(pChar->pEquip[i]);
    while (pChar->pActList != NULL) {
        ACT *pNext = pChar->pActList->pNext;

        free(pChar->pActList);
        pChar->pActList = pNext;
    }
    memset(pChar, 0, sizeof *pChar);
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Find
CHAR *CHARSYSTEM_Find(int nType, int nID)
{
    CHAR *pPool = fallback_CharPool();
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++)
        if (pPool[i].nState != CHAR_STATE_FREE && pPool[i].nType == nType && pPool[i].nID == nID)
            return &pPool[i];
    return NULL;
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_FindAsMercenarySlot
CHAR *CHARSYSTEM_FindAsMercenarySlot(int nSlot)
{
    CHAR *pPool = fallback_CharPool();
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++)
        if (pPool[i].nState != CHAR_STATE_FREE && pPool[i].nMercenarySlot == nSlot)
            return &pPool[i];
    return NULL;
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Remove
void CHARSYSTEM_Remove(CHAR *pChar) { CHARSYSTEM_Free(pChar); }
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_ClearAll
void CHARSYSTEM_ClearAll(void)
{
    CHAR *pPool = fallback_CharPool();
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++)
        if (pPool[i].nState != CHAR_STATE_FREE)
            CHARSYSTEM_Free(&pPool[i]);
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Initialize
void CHARSYSTEM_Initialize(void)
{
    CHARSYSTEM_ClearAll();
    CHARSYSTEM_nHeroMercenarySlot = -1;
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveAsSave
void CHARSYSTEM_RemoveAsSave(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_ResetInfoState
void CHARSYSTEM_ResetInfoState(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_LoadResourceAll
void CHARSYSTEM_LoadResourceAll(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Revive
int CHARSYSTEM_Revive(CHAR *pChar, int nX, int nY, int nRate, int bEffect)
{
    (void)nRate;
    (void)bEffect;
    pChar->nX = (int16_t)nX;
    pChar->nY = (int16_t)nY;
    pChar->nState = CHAR_STATE_NORMAL;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_CHAR_GetEquipItem
struct ITEM *CHAR_GetEquipItem(const CHAR *pChar, int nSlot) { return pChar->pEquip[nSlot]; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetExperience
int CHAR_GetExperience(const CHAR *pChar) { return (int)pChar->nExperience; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetExperience
void CHAR_SetExperience(CHAR *pChar, int nExperience) { pChar->nExperience = nExperience; }
#endif
#ifndef INOTIA_HAVE_CHAR_AddExperience
void CHAR_AddExperience(CHAR *pChar, int nExperience, int bShow) { (void)bShow; pChar->nExperience += nExperience; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetSkillPoint
int CHAR_GetSkillPoint(const CHAR *pChar) { return pChar->nSkillPoint; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetSkillPoint
void CHAR_SetSkillPoint(CHAR *pChar, int nPoint) { pChar->nSkillPoint = (uint8_t)nPoint; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetStatusPoint
int CHAR_GetStatusPoint(const CHAR *pChar) { return pChar->nStatusPoint; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetStatusPoint
void CHAR_SetStatusPoint(CHAR *pChar, int nPoint) { pChar->nStatusPoint = (uint16_t)nPoint; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetName
const char *CHAR_GetName(const CHAR *pChar) { return pChar->szName; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetName
void CHAR_SetName(CHAR *pChar, char *szName) { snprintf(pChar->szName, sizeof pChar->szName, "%s", szName); }
#endif
#ifndef INOTIA_HAVE_CHAR_GetShortcutType
int CHAR_GetShortcutType(const CHAR *pChar, int nIndex) { return pChar->aShortcutType[nIndex]; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetShortcutType
void CHAR_SetShortcutType(CHAR *pChar, int nIndex, int nType) { pChar->aShortcutType[nIndex] = (uint8_t)nType; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetShortcutID
int CHAR_GetShortcutID(const CHAR *pChar, int nIndex) { return pChar->aShortcutID[nIndex]; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetShortcutID
void CHAR_SetShortcutID(CHAR *pChar, int nIndex, int nID) { pChar->aShortcutID[nIndex] = (uint16_t)nID; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetStat
int CHAR_GetStat(CHAR *pChar, int nStat)
{
    return pChar->aStatBase[nStat] + pChar->aStatMain[nStat] + pChar->aStatBonus[nStat] + pChar->aStatSub[nStat];
}
#endif
#ifndef INOTIA_HAVE_CHAR_GetStatBase
int CHAR_GetStatBase(const CHAR *pChar, int nStat) { return pChar->aStatBase[nStat]; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetStatMain
int CHAR_GetStatMain(const CHAR *pChar, int nStat) { return pChar->aStatMain[nStat]; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetStatBonus
int CHAR_GetStatBonus(const CHAR *pChar, int nStat) { return pChar->aStatBonus[nStat]; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetStatBase
void CHAR_SetStatBase(CHAR *pChar, int nStat, int nValue) { pChar->aStatBase[nStat] = (int8_t)nValue; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetStatMain
void CHAR_SetStatMain(CHAR *pChar, int nStat, int nValue) { pChar->aStatMain[nStat] = (int16_t)nValue; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetStatBonus
void CHAR_SetStatBonus(CHAR *pChar, int nStat, int nValue) { pChar->aStatBonus[nStat] = (int8_t)nValue; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetSituation
void CHAR_SetSituation(CHAR *pChar, int nState) { pChar->nState = (uint8_t)nState; pChar->nStateFrame = 0; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetDefaultInfo
void CHAR_SetDefaultInfo(CHAR *pChar) { (void)pChar; }
#endif
#ifndef INOTIA_HAVE_CHAR_GetPartyIndex
int CHAR_GetPartyIndex(const CHAR *pChar)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++)
        if (PARTY_GetMember(i) == pChar)
            return i;
    return -1;
}
#endif
#ifndef INOTIA_HAVE_CHAR_FindAction
ACT *CHAR_FindAction(CHAR *pChar, int nActID)
{
    ACT *pAct = pChar->pActList;

    while (pAct != NULL && pAct->nID != nActID)
        pAct = pAct->pNext;
    return pAct;
}
#endif
#ifndef INOTIA_HAVE_CHAR_LearnAction
ACT *CHAR_LearnAction(CHAR *pChar, int nActID, int nLevel)
{
    ACT **pp = &pChar->pActList;

    while (*pp != NULL && (*pp)->nID != nActID)
        pp = &(*pp)->pNext;
    if (*pp == NULL)
        *pp = calloc(1, sizeof(ACT));
    if (*pp != NULL) {
        (*pp)->nID = (uint16_t)nActID;
        (*pp)->nLevel = (uint8_t)nLevel;
        (*pp)->nAnimation = -2;
    }
    return *pp;
}
#endif
#ifndef INOTIA_HAVE_MONSTERAI_Init
void MONSTERAI_Init(CHAR *pChar) { (void)pChar; }
#endif

/* ---- party and player ------------------------------------------------------ */
#ifndef INOTIA_HAVE_PARTY_pChar
CHAR *PARTY_pChar[PARTY_MAX];
#endif
#ifndef INOTIA_HAVE_PARTY_GetMember
CHAR *PARTY_GetMember(int nIndex) { return nIndex < 0 || nIndex >= PARTY_MAX ? NULL : PARTY_pChar[nIndex]; }
#endif
#ifndef INOTIA_HAVE_PARTY_AddMember
int PARTY_AddMember(int nIndex, CHAR *pChar)
{
    PARTY_pChar[nIndex] = pChar;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_PARTY_Initialize
void PARTY_Initialize(void) { memset(PARTY_pChar, 0, sizeof PARTY_pChar); }
#endif
#ifndef INOTIA_HAVE_PLAYER_Initialize
void PLAYER_Initialize(void)
{
    PLAYER_pMainPlayer = NULL;
    PLAYER_pActivePlayer = NULL;
}
#endif
#ifndef INOTIA_HAVE_PLAYER_SetActivePlayer
int PLAYER_SetActivePlayer(CHAR *pChar)
{
    PLAYER_pActivePlayer = pChar;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_PLAYER_MakeShortcut
void PLAYER_MakeShortcut(CHAR *pChar) { (void)pChar; }
#endif
#ifndef INOTIA_HAVE_PLAYER_AddShortcut
int PLAYER_AddShortcut(CHAR *pChar, int nType, int nID) { (void)pChar; (void)nType; (void)nID; return 0; }
#endif
#ifndef INOTIA_HAVE_PLAYER_PutShortcut
int PLAYER_PutShortcut(CHAR *pChar, int nIndex, int nType, int nID)
{
    CHAR_SetShortcutType(pChar, nIndex, nType);
    CHAR_SetShortcutID(pChar, nIndex, nID);
    return 1;
}
#endif

/* ---- characters events moved, hidden names --------------------------------- */
MENU_FALLBACK_UNUSED static CHARLOC fallback_aCharLoc[CHARLOCSYSTEM_POOL_SIZE];
MENU_FALLBACK_UNUSED static NAMEHIDE fallback_aNameHide[64];
#ifndef INOTIA_HAVE_CHARLOCSYSTEM_pPool
CHARLOC *CHARLOCSYSTEM_pPool = fallback_aCharLoc;
#endif
#ifndef INOTIA_HAVE_CHARLOCSYSTEM_nCount
int16_t CHARLOCSYSTEM_nCount;
#endif
#ifndef INOTIA_HAVE_CHARLOCSYSTEM_Initialize
void CHARLOCSYSTEM_Initialize(void) { CHARLOCSYSTEM_nCount = 0; }
#endif
#ifndef INOTIA_HAVE_CHARLOCSYSTEM_Add
int CHARLOCSYSTEM_Add(int nType, int nID, int nMapID, int nX, int nY, int nDirection)
{
    CHARLOC *pLoc;

    if (CHARLOCSYSTEM_nCount >= CHARLOCSYSTEM_POOL_SIZE)
        return 0;
    pLoc = &CHARLOCSYSTEM_pPool[CHARLOCSYSTEM_nCount++];
    pLoc->nType = (uint8_t)nType;
    pLoc->nID = (uint16_t)nID;
    pLoc->nMapID = (uint16_t)nMapID;
    pLoc->nX = (uint8_t)nX;
    pLoc->nY = (uint8_t)nY;
    pLoc->nDirection = (uint8_t)nDirection;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_NAMEHIDESYSTEM_pPool
NAMEHIDE *NAMEHIDESYSTEM_pPool = fallback_aNameHide;
#endif
#ifndef INOTIA_HAVE_NAMEHIDESYSTEM_nCount
uint8_t NAMEHIDESYSTEM_nCount;
#endif
#ifndef INOTIA_HAVE_NAMEHIDESYSTEM_Initialize
void NAMEHIDESYSTEM_Initialize(void) { NAMEHIDESYSTEM_nCount = 0; }
#endif
#ifndef INOTIA_HAVE_NAMEHIDESYSTEM_Add
int NAMEHIDESYSTEM_Add(int nType, int nID)
{
    if (NAMEHIDESYSTEM_nCount >= sizeof fallback_aNameHide / sizeof fallback_aNameHide[0])
        return 0;
    NAMEHIDESYSTEM_pPool[NAMEHIDESYSTEM_nCount].nType = (uint8_t)nType;
    NAMEHIDESYSTEM_pPool[NAMEHIDESYSTEM_nCount++].nID = (uint16_t)nID;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_CHAR_StopCombat
void CHAR_StopCombat(CHAR *pChar) { (void)pChar; }
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Produce
CHAR *CHARSYSTEM_Produce(int nType, int nID)
{
    CHAR *pChar = CHARSYSTEM_Allocate();
    int i;

    if (pChar == NULL)
        return NULL;
    pChar->nType = (int8_t)nType;
    pChar->nClass = (int8_t)(nType == CHAR_TYPE_PLAYER ? nID : CHAR_CLASS_WARLOCK);
    pChar->nID = (uint16_t)(nType == CHAR_TYPE_PLAYER ? 0 : nID);
    pChar->nLevel = 1;
    if (nType == CHAR_TYPE_PLAYER)
        for (i = 0; i < CHAR_STAT_COUNT; i++)
            CHAR_SetStatBase(pChar, i, CHARCLASSBASE_GET(nID)->nStatBase[i]);
    return pChar;
}
#endif
#ifndef INOTIA_HAVE_PLAYER_SetMainPlayer
int PLAYER_SetMainPlayer(CHAR *pChar)
{
    PLAYER_pMainPlayer = pChar;
    pChar->nMercenarySlot = 0;
    MERCENARYSYSTEM_pSlotList[0].nFlags |= MERCENARYSLOT_USED;
    PARTY_AddMember(0, pChar);
    SV_MainCharacterSet(pChar);
    return 1;
}
#endif
#ifndef INOTIA_HAVE_INVEN_SaveItem
int INVEN_SaveItem(ITEM *pItem)
{
    int i;

    for (i = 0; i < INVEN_SLOT_COUNT; i++) {
        if (INVEN_pItem[0][i] == NULL) {
            INVEN_pItem[0][i] = pItem;
            return 1;
        }
    }
    return 0;
}
#endif
#ifndef INOTIA_HAVE_ITEMSYSTEM_CreateItem
ITEM *ITEMSYSTEM_CreateItem(int nItemID)
{
    ITEM *pItem = ITEMPOOL_Allocate();

    if (pItem != NULL) {
        pItem->nInfo = (uint16_t)(nItemID << 6);
        pItem->nValue = nItemID == 4 ? INVEN_SLOT_COUNT : 1; /* 4: the first bag */
    }
    return pItem;
}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_SetReady
void EVTSYSTEM_SetReady(int nEvent)
{
    INOTIA_TODO("EVTSYSTEM_SetReady");
    /* The opening is not played: go to the map and cell its first commands use */
    if (nEvent == 0) {
        MAPCHANGE_Set(0, 7, 19, 0);
        GAMESTATE_SetState(GAMESTATE_MAPCHANGE);
    }
}
#endif

/* ---- quests, events, recipes, map state ------------------------------------ */
MENU_FALLBACK_UNUSED static uint8_t fallback_aEventState[256];
MENU_FALLBACK_UNUSED static uint8_t fallback_aRecipeBook[256];
MENU_FALLBACK_UNUSED static uint8_t fallback_aTrash[MAPTRASHSYSTEM_COUNT * 8];
#ifndef INOTIA_HAVE_QUESTSYSTEM_Add
int QUESTSYSTEM_Add(int nQuestID)
{
    static QUESTSYSTEM_ENTRY aPool[256];

    if (QUESTSYSTEM_pPool == NULL)
        QUESTSYSTEM_pPool = aPool;
    if (QUESTSYSTEM_nCount == 255)
        return 0;
    memset(&QUESTSYSTEM_pPool[QUESTSYSTEM_nCount], 0, sizeof *QUESTSYSTEM_pPool);
    QUESTSYSTEM_pPool[QUESTSYSTEM_nCount++].nQuestID = (uint16_t)nQuestID;
    return 1;
}
#endif
#ifndef INOTIA_HAVE_QUESTSYSTEM_Initialize
void QUESTSYSTEM_Initialize(void)
{
    static uint8_t aState[0x1000];

    if (QUESTSYSTEM_pState == NULL)
        QUESTSYSTEM_pState = aState;
    memset(QUESTSYSTEM_pState, 0, (size_t)QUESTINFOBASE_nRecordCount);
    QUESTSYSTEM_nCount = 0;
}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_pEventState
uint8_t *EVTSYSTEM_pEventState = fallback_aEventState;
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_nEventStateSize
uint8_t EVTSYSTEM_nEventStateSize;
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_SetEventState
void EVTSYSTEM_SetEventState(int nEvent, int bOn)
{
    if (nEvent < 0 || nEvent >> 3 >= EVTSYSTEM_nEventStateSize)
        return;
    if (bOn)
        EVTSYSTEM_pEventState[nEvent >> 3] |= (uint8_t)(1 << (nEvent & 7));
    else
        EVTSYSTEM_pEventState[nEvent >> 3] &= (uint8_t)~(1 << (nEvent & 7));
}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_Initialize
void EVTSYSTEM_Initialize(void)
{
    EVTSYSTEM_nEventStateSize = (uint8_t)((EVTINFOBASE_nRecordCount + 7) >> 3);
    memset(EVTSYSTEM_pEventState, 0, EVTSYSTEM_nEventStateSize);
}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_InitializeVariable
void EVTSYSTEM_InitializeVariable(void) {}
#endif
#ifndef INOTIA_HAVE_MIXSYSTEM_pRecipeBook
uint8_t *MIXSYSTEM_pRecipeBook = fallback_aRecipeBook;
#endif
#ifndef INOTIA_HAVE_MIXSYSTEM_GetRecipeBookSize
int MIXSYSTEM_GetRecipeBookSize(void)
{
    int i, nCount = 0;

    for (i = 0; i < RECIPEBASE_nRecordCount; i++)
        nCount += ((const uint8_t *)RECIPEBASE_GET(i))[0xb] >> 5 & 1;
    return (nCount + 7) >> 3;
}
#endif
#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_pTrash
uint8_t *MAPTRASHSYSTEM_pTrash = fallback_aTrash;
#endif
#ifndef INOTIA_HAVE_MAPTRASHSYSTEM_Initialize
void MAPTRASHSYSTEM_Initialize(void) { memset(MAPTRASHSYSTEM_pTrash, 0, MAPTRASHSYSTEM_COUNT * 8); }
#endif
#ifndef INOTIA_HAVE_MAP_bFocusMove
uint8_t MAP_bFocusMove;
#endif
#ifndef INOTIA_HAVE_MAP_IsBlockingByPixel
int MAP_IsBlockingByPixel(int nX, int nY) { (void)nX; (void)nY; return 0; }
#endif

/* ---- what else GAME_Initialize resets -------------------------------------- */
#ifndef INOTIA_HAVE_PLAYER_pGazeTarget
CHAR *PLAYER_pGazeTarget;
#endif
#ifndef INOTIA_HAVE_PLAYER_pNearNPC
CHAR *PLAYER_pNearNPC;
#endif
#ifndef INOTIA_HAVE_INSTANTEFFECT_RemoveAll
void INSTANTEFFECT_RemoveAll(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_UpdateTownAll
void CHARSYSTEM_UpdateTownAll(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_InitializeMap
void CHARSYSTEM_InitializeMap(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Create
void MAPITEMSYSTEM_Create(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Destroy
void MAPITEMSYSTEM_Destroy(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Unload
void MAPITEMSYSTEM_Unload(void) {}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Create
void WEATHERSYSTEM_Create(void) {}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Destroy
void WEATHERSYSTEM_Destroy(void) {}
#endif
#ifndef INOTIA_HAVE_GOBJSYSTEM_RemoveAll
void GOBJSYSTEM_RemoveAll(void) {}
#endif
#ifndef INOTIA_HAVE_ACTPOOL_Initialize
void ACTPOOL_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_BUFFPOOL_Initialize
void BUFFPOOL_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_ASSYSTEM_Initialize
void ASSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_GENSYSTEM_Initialize
void GENSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_GOBJPOOL_Initialize
void GOBJPOOL_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_ITEMSYSTEM_Initialize
void ITEMSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Initialize
void MAPITEMSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Unload
void INSTANTMSGSYSTEM_Unload(void) {}
#endif
#ifndef INOTIA_HAVE_DEALSYSTEM_Initialize
void DEALSYSTEM_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Draw
void WEATHERSYSTEM_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_PATHPOOL_Initialize
void PATHPOOL_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSTATEPOOL_Initialize
void CHARSTATEPOOL_Initialize(void) {}
#endif
#ifndef INOTIA_HAVE_HATESYSTEM_Initialize
void HATESYSTEM_Initialize(void) {}
#endif

/* ---- the running game ------------------------------------------------------ */
#ifndef INOTIA_HAVE_SURFACE_nType
int SURFACE_nType;
#endif
#ifndef INOTIA_HAVE_GAMEPLAY_nFillTrans
int GAMEPLAY_nFillTrans = 100;
#endif
#ifndef INOTIA_HAVE_GAMEPLAY_nFillColor
int GAMEPLAY_nFillColor;
#endif
#ifndef INOTIA_HAVE_GENSYSTEM_nCheckTime
int64_t GENSYSTEM_nCheckTime;
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_bCheck
uint8_t MAPITEMSYSTEM_bCheck;
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_nID
int EVTSYSTEM_nID;
#endif
#ifndef INOTIA_HAVE_tutorialpotion
uint8_t tutorialpotion;
#endif
#ifndef INOTIA_HAVE_SURFACE_CheckProcess
int SURFACE_CheckProcess(void) { return 0; }
#endif
#ifndef INOTIA_HAVE_SURFACE_CheckPressKey
int SURFACE_CheckPressKey(void) { return 0; }
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_PressKey
void EVTSYSTEM_PressKey(int nCode) { (void)nCode; }
#endif
#ifndef INOTIA_HAVE_GAMESTATE_PressKeyPlay
void GAMESTATE_PressKeyPlay(int nCode) { INOTIA_TODO("GAMESTATE_PressKeyPlay"); (void)nCode; }
#endif
#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Add
int INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6, int nParam7, int nParam8)
{
    INOTIA_TODO("INSTANTMSGSYSTEM_Add");
    (void)nType;
    (void)szText;
    (void)x;
    (void)y;
    (void)nParam5;
    (void)nParam6;
    (void)nParam7;
    (void)nParam8;
    return 0;
}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_MakeMsg
void MAPITEMSYSTEM_MakeMsg(int nX, int nY) { (void)nX; (void)nY; }
#endif
#ifndef INOTIA_HAVE_UIGameMenu_GetShortcutMenuIndex
int UIGameMenu_GetShortcutMenuIndex(int64_t nCode) { (void)nCode; return -1; }
#endif
#ifndef INOTIA_HAVE_UIGameMenu_OpenFromPlay
int64_t UIGameMenu_OpenFromPlay(int64_t nMenu) { (void)nMenu; return 0; }
#endif
#ifndef INOTIA_HAVE_UIPlay_Create
void UIPlay_Create(int bVirtualKey) { INOTIA_TODO("UIPlay_Create"); (void)bVirtualKey; }
#endif
#ifndef INOTIA_HAVE_UIPlay_CallMenu
int64_t UIPlay_CallMenu(struct ControlObject *pControl) { INOTIA_TODO("UIPlay_CallMenu"); (void)pControl; return 1; }
#endif
#ifndef INOTIA_HAVE_SURFACEPorting_Process
void SURFACEPorting_Process(void) {}
#endif
#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_RemoveAll
void ACTTRANSSYSTEM_RemoveAll(void) {}
#endif
#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_Process
void ACTTRANSSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_Draw
void ACTTRANSSYSTEM_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_DEALSYSTEM_UnloadAll
void DEALSYSTEM_UnloadAll(void) {}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEM_Process
void EVTSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_EVTSYSTEMPorting_Draw
void EVTSYSTEMPorting_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_GENSYSTEM_Process
void GENSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_GOBJSYSTEM_Process
void GOBJSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Process
void INSTANTMSGSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Draw
void INSTANTMSGSYSTEM_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_ApplySkillEffect
void MAP_ApplySkillEffect(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_ProcessSkillEffect
void MAP_ProcessSkillEffect(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_MoveFocus
void MAP_MoveFocus(void) {}
#endif
#ifndef INOTIA_HAVE_MAP_ProcessShake
void MAP_ProcessShake(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_ProcessMsg
void MAPITEMSYSTEM_ProcessMsg(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_ProcessPickupMsg
void MAPITEMSYSTEM_ProcessPickupMsg(void) {}
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_ProcessDrop
void MAPITEMSYSTEM_ProcessDrop(void) {}
#endif
#ifndef INOTIA_HAVE_UIPlay_Init
void UIPlay_Init(void) {}
#endif
#ifndef INOTIA_HAVE_UIPlay_Draw
void UIPlay_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_UIPlayPorting_Draw
void UIPlayPorting_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_UIPortrait_UnloadEvent
void UIPortrait_UnloadEvent(void) {}
#endif
#ifndef INOTIA_HAVE_WEATHERSYSTEM_Process
void WEATHERSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_Process
void CHARSYSTEM_Process(void) {}
#endif
#ifndef INOTIA_HAVE_CHAR_IsCurrentActionWalk
int CHAR_IsCurrentActionWalk(CHAR *pChar) { (void)pChar; return 0; }
#endif
#ifndef INOTIA_HAVE_CHAR_SetActionID
void CHAR_SetActionID(CHAR *pChar, int nActID, CHAR *pTarget) { (void)pChar; (void)nActID; (void)pTarget; }
#endif
#ifndef INOTIA_HAVE_CHAR_DrawEx
void CHAR_DrawEx(CHAR *pChar, int x, int y, int nDirection, int nAnimation, int nFrame)
{
    INOTIA_TODO("CHAR_DrawEx");
    (void)pChar;
    (void)x;
    (void)y;
    (void)nDirection;
    (void)nAnimation;
    (void)nFrame;
}
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_pHeroName
char CHARSYSTEM_pHeroName[CHAR_NAME_SIZE];
#endif

/* ---- the tutorial ---------------------------------------------------------- */
#ifndef INOTIA_HAVE_tutorialsaveslot
int64_t tutorialsaveslot;
#endif
#ifndef INOTIA_HAVE_TutorialInit
void TutorialInit(void) {}
#endif
#ifndef INOTIA_HAVE_TutorialStart
void TutorialStart(void) {}
#endif
#ifndef INOTIA_HAVE_T_Mainplayerset
void T_Mainplayerset(void) {}
#endif
