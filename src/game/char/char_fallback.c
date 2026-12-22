/* char_fallback.c - stand-ins for the functions of src/game/char that are not
 * decompiled yet and for foreign symbols whose owners are not in the tree.
 * Each one is dropped by CMake when a real definition appears. */
#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/todo.h"

#ifndef INOTIA_HAVE_CHAR_ProcessShortcut
/* 0x0018e17c size 788 */
int CHAR_ProcessShortcut(CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_ProcessShortcut");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UseItemEx
/* 0x0018e77c size 2408 */
int CHAR_UseItemEx(CHAR *pChar, struct ITEM *pItem, int bCheck)
{
    (void)pChar; (void)pItem; (void)bCheck;
    INOTIA_TODO("CHAR_UseItemEx");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessBuffHolySacrifice
/* 0x0019c694 size 148 */
void CHAR_ProcessBuffHolySacrifice(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_ProcessBuffHolySacrifice");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessBuffSpiritOfNature
/* 0x0019c728 size 144 */
void CHAR_ProcessBuffSpiritOfNature(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_ProcessBuffSpiritOfNature");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessWheelWind
/* 0x0019c7b8 size 40 */
void CHAR_ProcessWheelWind(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessWheelWind");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessMultiflyShoot
/* 0x0019c7e0 size 812 */
void CHAR_ProcessMultiflyShoot(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessMultiflyShoot");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessDarknessAssault
/* 0x0019cb0c size 368 */
void CHAR_ProcessDarknessAssault(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessDarknessAssault");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessShowerHitting
/* 0x0019cf58 size 40 */
void CHAR_ProcessShowerHitting(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessShowerHitting");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessHellFire
/* 0x0019cf80 size 216 */
void CHAR_ProcessHellFire(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessHellFire");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessFingerOfPain
/* 0x0019d058 size 244 */
void CHAR_ProcessFingerOfPain(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessFingerOfPain");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessSwordDancingOfDeath
/* 0x0019d14c size 20 */
void CHAR_ProcessSwordDancingOfDeath(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessSwordDancingOfDeath");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessFlameStorm
/* 0x0019d160 size 20 */
void CHAR_ProcessFlameStorm(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessFlameStorm");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessShieldBash
/* 0x0019d174 size 776 */
void CHAR_ProcessShieldBash(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessShieldBash");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessMeteo
/* 0x0019d47c size 652 */
void CHAR_ProcessMeteo(CHAR *pChar, int nEffectID)
{
    (void)pChar; (void)nEffectID;
    INOTIA_TODO("CHAR_ProcessMeteo");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessThunder
/* 0x0019d708 size 216 */
void CHAR_ProcessThunder(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessThunder");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessDeadSpace
/* 0x0019d7e0 size 580 */
void CHAR_ProcessDeadSpace(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessDeadSpace");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessShinyLight
/* 0x0019da24 size 120 */
void CHAR_ProcessShinyLight(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessShinyLight");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessDoubleAttack
/* 0x0019da9c size 216 */
void CHAR_ProcessDoubleAttack(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessDoubleAttack");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessShadowAttack
/* 0x0019e280 size 368 */
void CHAR_ProcessShadowAttack(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessShadowAttack");
}
#endif

#ifndef INOTIA_HAVE_CHAR_EquipItem
/* 0x001a1374 size 376 */
int CHAR_EquipItem(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_EquipItem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_EquipItemFromInven
/* 0x001a1cd4 size 140 */
int CHAR_EquipItemFromInven(CHAR *pChar, int nBag, int nIndex)
{
    (void)pChar; (void)nBag; (void)nIndex;
    INOTIA_TODO("CHAR_EquipItemFromInven");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_EquipItemFromInvenToSlot
/* 0x001a14ec size 1296 */
int CHAR_EquipItemFromInvenToSlot(CHAR *pChar, int nBag, int nIndex, int nSlot)
{
    (void)pChar; (void)nBag; (void)nIndex; (void)nSlot;
    INOTIA_TODO("CHAR_EquipItemFromInvenToSlot");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_EquipItemInInven
/* 0x001a1d60 size 220 */
int CHAR_EquipItemInInven(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_EquipItemInInven");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UnequipItemToInven
/* 0x001a1ad4 size 236 */
int CHAR_UnequipItemToInven(CHAR *pChar, int nSlot)
{
    (void)pChar; (void)nSlot;
    INOTIA_TODO("CHAR_UnequipItemToInven");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UnequipItemToInvenSlot
/* 0x001a1a50 size 132 */
int CHAR_UnequipItemToInvenSlot(CHAR *pChar, int nSlot, int nBag, int nIndex)
{
    (void)pChar; (void)nSlot; (void)nBag; (void)nIndex;
    INOTIA_TODO("CHAR_UnequipItemToInvenSlot");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_PickManaGem
/* 0x001a0cb8 size 408 */
int CHAR_PickManaGem(CHAR *pChar, int nRange)
{
    (void)pChar; (void)nRange;
    INOTIA_TODO("CHAR_PickManaGem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_PickItemAll
/* 0x001a10a0 size 724 */
int CHAR_PickItemAll(CHAR *pChar, int nRange)
{
    (void)pChar; (void)nRange;
    INOTIA_TODO("CHAR_PickItemAll");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ActivePickupEvent
/* 0x001a0e50 size 592 */
void CHAR_ActivePickupEvent(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ActivePickupEvent");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindReviveStateInParty
/* 0x001a21cc size 128 */
int CHAR_FindReviveStateInParty(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_FindReviveStateInParty");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindReviveTarget
/* 0x001a224c size 216 */
CHAR *CHAR_FindReviveTarget(CHAR *pChar, int *pnX, int *pnY)
{
    (void)pChar; (void)pnX; (void)pnY;
    INOTIA_TODO("CHAR_FindReviveTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessReviveScroll
/* 0x001a2324 size 552 */
int CHAR_ProcessReviveScroll(CHAR *pChar, int nItemID)
{
    (void)pChar; (void)nItemID;
    INOTIA_TODO("CHAR_ProcessReviveScroll");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessSuperPotion
/* 0x001a254c size 132 */
int CHAR_ProcessSuperPotion(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessSuperPotion");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessSkillBook
/* 0x001a27a4 size 652 */
int CHAR_ProcessSkillBook(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_ProcessSkillBook");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessRecipe
/* 0x001a2a30 size 196 */
int CHAR_ProcessRecipe(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_ProcessRecipe");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_MakeSpring
/* 0x001a32b4 size 112 */
int CHAR_MakeSpring(int nSpring)
{
    (void)nSpring;
    INOTIA_TODO("CHAR_MakeSpring");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrinkSpring
/* 0x001a3324 size 1060 */
void CHAR_DrinkSpring(CHAR *pChar, struct MAPFEATURE *pSpring)
{
    (void)pChar; (void)pSpring;
    INOTIA_TODO("CHAR_DrinkSpring");
}
#endif

#ifndef INOTIA_HAVE_CHAR_OpenTreasureBox
/* 0x001a3748 size 48 */
void CHAR_OpenTreasureBox(CHAR *pChar, struct MAPFEATURE *pBox)
{
    (void)pChar; (void)pBox;
    INOTIA_TODO("CHAR_OpenTreasureBox");
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectType
int16_t EVTSYSTEM_nObjectType;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectID
int16_t EVTSYSTEM_nObjectID;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_pObject
CHAR *EVTSYSTEM_pObject;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nState
int EVTSYSTEM_nState;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_pFocusChar
CHAR *EVTSYSTEM_pFocusChar;
#endif

#ifndef INOTIA_HAVE_SCROLLTEXT_Target
SCROLLTEXT SCROLLTEXT_Target;
#endif

#ifndef INOTIA_HAVE_t_levelupsaveinfo
uint8_t t_levelupsaveinfo;
#endif

#ifndef INOTIA_HAVE_SAVE_LoadCharacterEx
/* 0x001de9ac size 176 */
CHAR *SAVE_LoadCharacterEx(int nSaveSlot, int nMercenarySlot)
{
    (void)nSaveSlot; (void)nMercenarySlot;
    INOTIA_TODO("SAVE_LoadCharacterEx");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_MONSYSTEM_GetMoney
/* 0x001d027c size 160 */
int MONSYSTEM_GetMoney(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("MONSYSTEM_GetMoney");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_GENSYSTEM_Reset
/* 0x001b3738 size 220 */
void GENSYSTEM_Reset(int nType, CHAR *pChar)
{
    (void)nType; (void)pChar;
    INOTIA_TODO("GENSYSTEM_Reset");
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_GetEventState
/* 0x001ab3ec size 72 */
int EVTSYSTEM_GetEventState(int nEvent)
{
    (void)nEvent;
    INOTIA_TODO("EVTSYSTEM_GetEventState");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_FindCharacter
/* 0x001ae2bc size 408 */
CHAR *EVTSYSTEM_FindCharacter(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("EVTSYSTEM_FindCharacter");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_DoCheckAllEvent
/* 0x001ab9ec size 296 */
int EVTSYSTEM_DoCheckAllEvent(int nWhen)
{
    (void)nWhen;
    INOTIA_TODO("EVTSYSTEM_DoCheckAllEvent");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_IsReadyToBegin
/* 0x001d7750 size 304 */
int QUESTSYSTEM_IsReadyToBegin(int nQuestID)
{
    (void)nQuestID;
    INOTIA_TODO("QUESTSYSTEM_IsReadyToBegin");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_GetTalkEvent
/* 0x001abb14 size 592 */
int EVTSYSTEM_GetTalkEvent(int nNPCID)
{
    (void)nNPCID;
    INOTIA_TODO("EVTSYSTEM_GetTalkEvent");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_GetUseItemCompleteIndex
/* 0x001da0ac size 372 */
int QUESTSYSTEM_GetUseItemCompleteIndex(int nIndex, int nNPCID)
{
    (void)nIndex; (void)nNPCID;
    INOTIA_TODO("QUESTSYSTEM_GetUseItemCompleteIndex");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_NPCBOX_Initialize
/* 0x001f2c3c size 64 */
void NPCBOX_Initialize(void)
{
    INOTIA_TODO("NPCBOX_Initialize");
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_CheckQuestObjectChange
/* 0x001d9ed0 size 476 */
int QUESTSYSTEM_CheckQuestObjectChange(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("QUESTSYSTEM_CheckQuestObjectChange");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_DoCheckLocationEvent
/* 0x001ab878 size 208 */
int EVTSYSTEM_DoCheckLocationEvent(int nWhen)
{
    (void)nWhen;
    INOTIA_TODO("EVTSYSTEM_DoCheckLocationEvent");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_SetEventAreaOff
/* 0x001abe78 size 136 */
void EVTSYSTEM_SetEventAreaOff(int nEvent, int nMapID)
{
    (void)nEvent; (void)nMapID;
    INOTIA_TODO("EVTSYSTEM_SetEventAreaOff");
}
#endif

#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Add
/* 0x001f21ac size 344 */
int INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
    int nParam7, void *pChar)
{
    (void)nType; (void)szText; (void)x; (void)y; (void)nParam5; (void)nParam6; (void)nParam7;
    (void)pChar;
    INOTIA_TODO("INSTANTMSGSYSTEM_Add");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_GAMEPLAY_GoMapLinkByChar
/* 0x0013c768 size 96 */
int GAMEPLAY_GoMapLinkByChar(CHAR *pChar, int nCX, int nCY, int bParam4)
{
    (void)pChar; (void)nCX; (void)nCY; (void)bParam4;
    INOTIA_TODO("GAMEPLAY_GoMapLinkByChar");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_GAMESTATE_SetState
/* 0x0020a590 size 596 */
void GAMESTATE_SetState(int nState)
{
    (void)nState;
    INOTIA_TODO("GAMESTATE_SetState");
}
#endif

#ifndef INOTIA_HAVE_SCROLLTEXT_SetTarget
/* 0x001f3008 size 172 */
void SCROLLTEXT_SetTarget(CHAR *pTarget)
{
    (void)pTarget;
    INOTIA_TODO("SCROLLTEXT_SetTarget");
}
#endif

#ifndef INOTIA_HAVE_TutorialDelstate
/* 0x0022a09c size 184 */
void TutorialDelstate(int64_t nState)
{
    (void)nState;
    INOTIA_TODO("TutorialDelstate");
}
#endif

#ifndef INOTIA_HAVE_Tutorialaddstate
/* 0x00229fdc size 128 */
void Tutorialaddstate(void)
{
    INOTIA_TODO("Tutorialaddstate");
}
#endif

#ifndef INOTIA_HAVE_AchievementOnKillEnemy
/* 0x0013a63c size 1588 */
void AchievementOnKillEnemy(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("AchievementOnKillEnemy");
}
#endif
