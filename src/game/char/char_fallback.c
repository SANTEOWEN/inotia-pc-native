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

#ifndef INOTIA_HAVE_CHAR_nTargetFrame
int CHAR_nTargetFrame;
#endif

#ifndef INOTIA_HAVE_CHAR_Initialize
/* 0x001a3994 size 492 */
void CHAR_Initialize(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_Initialize");
}
#endif

#ifndef INOTIA_HAVE_CHAR_Destroy
/* 0x001a3c3c size 100 */
void CHAR_Destroy(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_Destroy");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetDefaultInfo
/* 0x001a3d5c size 180 */
void CHAR_SetDefaultInfo(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_SetDefaultInfo");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSituation
/* 0x00185704 size 80 */
void CHAR_SetSituation(CHAR *pChar, int nState)
{
    (void)pChar; (void)nState;
    INOTIA_TODO("CHAR_SetSituation");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsNormalDying
/* 0x00185754 size 40 */
int CHAR_IsNormalDying(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsNormalDying");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetEquipItem
/* 0x001856d8 size 44 */
struct ITEM *CHAR_GetEquipItem(const CHAR *pChar, int nSlot)
{
    (void)pChar; (void)nSlot;
    INOTIA_TODO("CHAR_GetEquipItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetEquipItem
/* 0x001a0c6c size 24 */
void CHAR_SetEquipItem(CHAR *pChar, int nSlot, struct ITEM *pItem)
{
    (void)pChar; (void)nSlot; (void)pItem;
    INOTIA_TODO("CHAR_SetEquipItem");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetEquipItem
/* 0x001a0c84 size 52 */
void CHAR_ResetEquipItem(CHAR *pChar, int nSlot)
{
    (void)pChar; (void)nSlot;
    INOTIA_TODO("CHAR_ResetEquipItem");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveEquipItemAll
/* 0x001a3b80 size 188 */
void CHAR_RemoveEquipItemAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveEquipItemAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetExperience
/* 0x0018577c size 8 */
int CHAR_GetExperience(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetExperience");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetExperience
/* 0x00185784 size 12 */
void CHAR_SetExperience(CHAR *pChar, int nExperience)
{
    (void)pChar; (void)nExperience;
    INOTIA_TODO("CHAR_SetExperience");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNextExperience
/* 0x00185790 size 180 */
int CHAR_GetNextExperience(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetNextExperience");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetNextExperience
/* 0x00185844 size 12 */
void CHAR_SetNextExperience(CHAR *pChar, int nExperience)
{
    (void)pChar; (void)nExperience;
    INOTIA_TODO("CHAR_SetNextExperience");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetSkillPoint
/* 0x00185850 size 8 */
int CHAR_GetSkillPoint(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetSkillPoint");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSkillPoint
/* 0x00185858 size 8 */
void CHAR_SetSkillPoint(CHAR *pChar, int nPoint)
{
    (void)pChar; (void)nPoint;
    INOTIA_TODO("CHAR_SetSkillPoint");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatusPoint
/* 0x00185860 size 8 */
int CHAR_GetStatusPoint(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetStatusPoint");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetStatusPoint
/* 0x00185868 size 8 */
void CHAR_SetStatusPoint(CHAR *pChar, int nPoint)
{
    (void)pChar; (void)nPoint;
    INOTIA_TODO("CHAR_SetStatusPoint");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetName
/* 0x00185870 size 188 */
const char *CHAR_GetName(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetName");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetName
/* 0x0018592c size 128 */
void CHAR_SetName(CHAR *pChar, char *szName)
{
    (void)pChar; (void)szName;
    INOTIA_TODO("CHAR_SetName");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetMap
/* 0x001859ac size 8 */
int CHAR_GetMap(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetMap");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetMap
/* 0x001859b4 size 8 */
void CHAR_SetMap(CHAR *pChar, int nMapID)
{
    (void)pChar; (void)nMapID;
    INOTIA_TODO("CHAR_SetMap");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetShortcutType
/* 0x001859bc size 28 */
int CHAR_GetShortcutType(const CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_GetShortcutType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetShortcutType
/* 0x001859d8 size 20 */
void CHAR_SetShortcutType(CHAR *pChar, int nIndex, int nType)
{
    (void)pChar; (void)nIndex; (void)nType;
    INOTIA_TODO("CHAR_SetShortcutType");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetShortcutID
/* 0x001859ec size 28 */
int CHAR_GetShortcutID(const CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_GetShortcutID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetShortcutID
/* 0x00185a08 size 20 */
void CHAR_SetShortcutID(CHAR *pChar, int nIndex, int nID)
{
    (void)pChar; (void)nIndex; (void)nID;
    INOTIA_TODO("CHAR_SetShortcutID");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddShortcut
/* 0x001a01b8 size 244 */
int CHAR_AddShortcut(CHAR *pChar, int nType, int nID)
{
    (void)pChar; (void)nType; (void)nID;
    INOTIA_TODO("CHAR_AddShortcut");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSkillOpen
/* 0x001a3930 size 16 */
int CHAR_IsSkillOpen(const CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_IsSkillOpen");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSkillOpenOn
/* 0x001a3940 size 24 */
void CHAR_SetSkillOpenOn(CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_SetSkillOpenOn");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSkillOpenOff
/* 0x001a3958 size 24 */
void CHAR_SetSkillOpenOff(CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_SetSkillOpenOff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSkillOpenAll
/* 0x001a3970 size 16 */
int CHAR_IsSkillOpenAll(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsSkillOpenAll");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_OpenAllSkill
/* 0x001a3980 size 12 */
void CHAR_OpenAllSkill(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_OpenAllSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CloseAllSkill
/* 0x001a398c size 8 */
void CHAR_CloseAllSkill(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_CloseAllSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetSkillUsage
/* 0x001903a4 size 16 */
int CHAR_GetSkillUsage(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetSkillUsage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSkillUsage
/* 0x001a38c8 size 52 */
void CHAR_SetSkillUsage(CHAR *pChar, int nUsage)
{
    (void)pChar; (void)nUsage;
    INOTIA_TODO("CHAR_SetSkillUsage");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAutoAttack
/* 0x00190aac size 16 */
int CHAR_GetAutoAttack(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetAutoAttack");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetAutoAttack
/* 0x001a38fc size 52 */
void CHAR_SetAutoAttack(CHAR *pChar, int nAutoAttack)
{
    (void)pChar; (void)nAutoAttack;
    INOTIA_TODO("CHAR_SetAutoAttack");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetActGrade
/* 0x001a3ea0 size 172 */
int CHAR_GetActGrade(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_GetActGrade");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActGrade
/* 0x001a3f4c size 348 */
int CHAR_SetActGrade(CHAR *pChar, int nActID, int nGrade)
{
    (void)pChar; (void)nActID; (void)nGrade;
    INOTIA_TODO("CHAR_SetActGrade");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetActMaxLevel
/* 0x001a40a8 size 172 */
int CHAR_GetActMaxLevel(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_GetActMaxLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActMaxLevel
/* 0x001a4154 size 348 */
int CHAR_SetActMaxLevel(CHAR *pChar, int nActID, int nLevel)
{
    (void)pChar; (void)nActID; (void)nLevel;
    INOTIA_TODO("CHAR_SetActMaxLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitAIRepeatCount
/* 0x001a42b0 size 24 */
void CHAR_InitAIRepeatCount(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_InitAIRepeatCount");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddAIRepeatCount
/* 0x001a42c8 size 28 */
void CHAR_AddAIRepeatCount(CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_AddAIRepeatCount");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAIRepeatCount
/* 0x001a42e4 size 28 */
int CHAR_GetAIRepeatCount(const CHAR *pChar, int nIndex)
{
    (void)pChar; (void)nIndex;
    INOTIA_TODO("CHAR_GetAIRepeatCount");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetLifeValueForTest
/* 0x001a4300 size 32 */
void CHAR_SetLifeValueForTest(CHAR *pChar, int nLife, int nMaxLife)
{
    (void)pChar; (void)nLife; (void)nMaxLife;
    INOTIA_TODO("CHAR_SetLifeValueForTest");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsMercenary
/* 0x00197f6c size 32 */
int CHAR_IsMercenary(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsMercenary");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetPartyIndex
/* 0x0018bbc4 size 108 */
int CHAR_GetPartyIndex(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetPartyIndex");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsInPartyGroup
/* 0x001a202c size 180 */
int CHAR_IsInPartyGroup(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsInPartyGroup");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsActivePlayerGroup
/* 0x001912e8 size 88 */
int CHAR_IsActivePlayerGroup(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsActivePlayerGroup");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSpecialNPC
/* 0x001a19fc size 84 */
int CHAR_IsSpecialNPC(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsSpecialNPC");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSiegeBase
/* 0x00187118 size 8 */
int CHAR_IsSiegeBase(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsSiegeBase");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSiegeGateKeeper
/* 0x00187120 size 8 */
int CHAR_IsSiegeGateKeeper(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsSiegeGateKeeper");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetInfoState
/* 0x0018bc50 size 48 */
int CHAR_GetInfoState(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetInfoState");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetInfoState
/* 0x001a3778 size 20 */
void CHAR_SetInfoState(CHAR *pChar, int nInfoState)
{
    (void)pChar; (void)nInfoState;
    INOTIA_TODO("CHAR_SetInfoState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateInfoState
/* 0x001a378c size 284 */
void CHAR_UpdateInfoState(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_UpdateInfoState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetInfoStateFromQuest
/* 0x001a38a8 size 32 */
int CHAR_GetInfoStateFromQuest(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetInfoStateFromQuest");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetOnWater
/* 0x001a2018 size 20 */
void CHAR_SetOnWater(CHAR *pChar, int bOnWater)
{
    (void)pChar; (void)bOnWater;
    INOTIA_TODO("CHAR_SetOnWater");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetWaitCoord
/* 0x0018c76c size 156 */
void CHAR_SetWaitCoord(CHAR *pChar, int nDirection)
{
    (void)pChar; (void)nDirection;
    INOTIA_TODO("CHAR_SetWaitCoord");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStat
/* 0x00186574 size 60 */
int CHAR_GetStat(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStat");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatBase
/* 0x00197f8c size 12 */
int CHAR_GetStatBase(const CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStatBase");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatMain
/* 0x00189474 size 12 */
int CHAR_GetStatMain(const CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStatMain");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatBonus
/* 0x00197f98 size 12 */
int CHAR_GetStatBonus(const CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStatBonus");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatSub
/* 0x00197fa4 size 388 */
int CHAR_GetStatSub(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStatSub");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatWithoutBase
/* 0x00198128 size 96 */
int CHAR_GetStatWithoutBase(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_GetStatWithoutBase");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetStatBase
/* 0x001987f0 size 88 */
void CHAR_SetStatBase(CHAR *pChar, int nStat, int nValue)
{
    (void)pChar; (void)nStat; (void)nValue;
    INOTIA_TODO("CHAR_SetStatBase");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetStatMain
/* 0x0018941c size 88 */
void CHAR_SetStatMain(CHAR *pChar, int nStat, int nValue)
{
    (void)pChar; (void)nStat; (void)nValue;
    INOTIA_TODO("CHAR_SetStatMain");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetStatBonus
/* 0x00198848 size 88 */
void CHAR_SetStatBonus(CHAR *pChar, int nStat, int nValue)
{
    (void)pChar; (void)nStat; (void)nValue;
    INOTIA_TODO("CHAR_SetStatBonus");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetStatSub
/* 0x001988a0 size 88 */
void CHAR_SetStatSub(CHAR *pChar, int nStat, int nValue)
{
    (void)pChar; (void)nStat; (void)nValue;
    INOTIA_TODO("CHAR_SetStatSub");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsCalculateStatusOn
/* 0x00198188 size 16 */
int CHAR_IsCalculateStatusOn(const CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_IsCalculateStatusOn");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCalculateStatusOn
/* 0x001869f0 size 24 */
void CHAR_SetCalculateStatusOn(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_SetCalculateStatusOn");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCalculateStatusOff
/* 0x001982dc size 24 */
void CHAR_SetCalculateStatusOff(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_SetCalculateStatusOff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatus
/* 0x00198198 size 324 */
void CHAR_CalculateStatus(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_CalculateStatus");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromEquip
/* 0x001982f4 size 172 */
void CHAR_CalculateStatusFromEquip(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_CalculateStatusFromEquip");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromEquipDetail
/* 0x00198470 size 104 */
void CHAR_CalculateStatusFromEquipDetail(CHAR *pChar, int nStat, struct ITEM *pItem)
{
    (void)pChar; (void)nStat; (void)pItem;
    INOTIA_TODO("CHAR_CalculateStatusFromEquipDetail");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromSkill
/* 0x001983a0 size 136 */
void CHAR_CalculateStatusFromSkill(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_CalculateStatusFromSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromSkillDetail
/* 0x001984d8 size 432 */
void CHAR_CalculateStatusFromSkillDetail(CHAR *pChar, int nStat, ACT *pAct)
{
    (void)pChar; (void)nStat; (void)pAct;
    INOTIA_TODO("CHAR_CalculateStatusFromSkillDetail");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromBuff
/* 0x00198428 size 72 */
void CHAR_CalculateStatusFromBuff(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_CalculateStatusFromBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateStatusFromBuffDetail
/* 0x00198688 size 360 */
void CHAR_CalculateStatusFromBuffDetail(CHAR *pChar, int nStat, BUFF *pBuff)
{
    (void)pChar; (void)nStat; (void)pBuff;
    INOTIA_TODO("CHAR_CalculateStatusFromBuffDetail");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttr
/* 0x00186d58 size 952 */
int CHAR_GetAttr(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_GetAttr");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrEx
/* 0x00199c48 size 56 */
int CHAR_GetAttrEx(CHAR *pChar, CHAR *pTarget, int nAttr)
{
    (void)pChar; (void)pTarget; (void)nAttr;
    INOTIA_TODO("CHAR_GetAttrEx");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsAttrUpdated
/* 0x00185a8c size 28 */
int CHAR_IsAttrUpdated(const CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_IsAttrUpdated");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetAttrUpdated
/* 0x00185a1c size 36 */
void CHAR_SetAttrUpdated(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_SetAttrUpdated");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetAttrUpdated
/* 0x00185a40 size 76 */
void CHAR_ResetAttrUpdated(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_ResetAttrUpdated");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetAttrUpdatedAll
/* 0x00185ad4 size 104 */
void CHAR_ResetAttrUpdatedAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ResetAttrUpdatedAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetAttribute
/* 0x00185aa8 size 44 */
void CHAR_SetAttribute(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_SetAttribute");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetAttrFromStat
/* 0x00187bf8 size 268 */
void CHAR_ResetAttrFromStat(CHAR *pChar, int nStat)
{
    (void)pChar; (void)nStat;
    INOTIA_TODO("CHAR_ResetAttrFromStat");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetAttrFromActData
/* 0x00187f98 size 212 */
void CHAR_ResetAttrFromActData(CHAR *pChar, const uint8_t *pActData)
{
    (void)pChar; (void)pActData;
    INOTIA_TODO("CHAR_ResetAttrFromActData");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ResetAttributeFromCharState
/* 0x001979a0 size 264 */
void CHAR_ResetAttributeFromCharState(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_ResetAttributeFromCharState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttr
/* 0x001875dc size 864 */
void CHAR_UpdateAttr(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttr");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromEquip
/* 0x00185b3c size 1220 */
void CHAR_UpdateAttrFromEquip(CHAR *pChar, int nAttr, int nSlot)
{
    (void)pChar; (void)nAttr; (void)nSlot;
    INOTIA_TODO("CHAR_UpdateAttrFromEquip");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromEquipOpt
/* 0x00186000 size 232 */
void CHAR_UpdateAttrFromEquipOpt(CHAR *pChar, int nAttr, int nSlot)
{
    (void)pChar; (void)nAttr; (void)nSlot;
    INOTIA_TODO("CHAR_UpdateAttrFromEquipOpt");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromStat
/* 0x001860e8 size 444 */
void CHAR_UpdateAttrFromStat(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttrFromStat");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromActID
/* 0x001865b0 size 500 */
void CHAR_UpdateAttrFromActID(CHAR *pChar, int nAttr, int nActID, int nActLevel)
{
    (void)pChar; (void)nAttr; (void)nActID; (void)nActLevel;
    INOTIA_TODO("CHAR_UpdateAttrFromActID");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromSkill
/* 0x001867a4 size 76 */
void CHAR_UpdateAttrFromSkill(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttrFromSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromMercenaryGroupSkill
/* 0x001867f0 size 212 */
void CHAR_UpdateAttrFromMercenaryGroupSkill(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttrFromMercenaryGroupSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromBuff
/* 0x00186a08 size 364 */
void CHAR_UpdateAttrFromBuff(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttrFromBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateAttrFromMonster
/* 0x00187140 size 1180 */
void CHAR_UpdateAttrFromMonster(CHAR *pChar, int nAttr)
{
    (void)pChar; (void)nAttr;
    INOTIA_TODO("CHAR_UpdateAttrFromMonster");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrFromSummonMonster
/* 0x00186b74 size 440 */
int CHAR_GetAttrFromSummonMonster(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_GetAttrFromSummonMonster");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrFromControlMonster
/* 0x00187110 size 8 */
int CHAR_GetAttrFromControlMonster(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_GetAttrFromControlMonster");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrFromNetworkMine
/* 0x00187128 size 8 */
int CHAR_GetAttrFromNetworkMine(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_GetAttrFromNetworkMine");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrFromDifficultyMap
/* 0x00187130 size 8 */
int CHAR_GetAttrFromDifficultyMap(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_GetAttrFromDifficultyMap");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAttrFromGateKeeper
/* 0x00187138 size 8 */
int CHAR_GetAttrFromGateKeeper(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr; (void)nValue;
    INOTIA_TODO("CHAR_GetAttrFromGateKeeper");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CheckCondition
/* 0x001862a4 size 720 */
int CHAR_CheckCondition(CHAR *pChar, int nCondition)
{
    (void)pChar; (void)nCondition;
    INOTIA_TODO("CHAR_CheckCondition");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetSight
/* 0x00187b64 size 148 */
int CHAR_GetSight(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetSight");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNormalDamage
/* 0x0018793c size 296 */
int CHAR_GetNormalDamage(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetNormalDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNormalMagicDamage
/* 0x00187a64 size 256 */
int CHAR_GetNormalMagicDamage(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetNormalMagicDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetBestNormalDamage
/* 0x00191c44 size 32 */
int CHAR_GetBestNormalDamage(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetBestNormalDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetPhysicalDamage
/* 0x00199844 size 140 */
int CHAR_GetPhysicalDamage(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetPhysicalDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetMagicalDamage
/* 0x001998d0 size 140 */
int CHAR_GetMagicalDamage(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetMagicalDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetLeftDamage
/* 0x00199c80 size 144 */
int CHAR_GetLeftDamage(CHAR *pChar, int nDamage)
{
    (void)pChar; (void)nDamage;
    INOTIA_TODO("CHAR_GetLeftDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDisplayDamageReduceRate
/* 0x0019995c size 320 */
int CHAR_GetDisplayDamageReduceRate(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetDisplayDamageReduceRate");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNormalEvasionRate1000
/* 0x00199a9c size 220 */
int CHAR_GetNormalEvasionRate1000(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetNormalEvasionRate1000");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNormalHitRate1000
/* 0x00199b90 size 184 */
int CHAR_GetNormalHitRate1000(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetNormalHitRate1000");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetEvasionLimit
/* 0x00199b78 size 24 */
void CHAR_SetEvasionLimit(int *pnRate)
{
    (void)pnRate;
    INOTIA_TODO("CHAR_SetEvasionLimit");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeFromLevel
/* 0x00187d04 size 660 */
void CHAR_InitializeFromLevel(CHAR *pChar, int nLevel)
{
    (void)pChar; (void)nLevel;
    INOTIA_TODO("CHAR_InitializeFromLevel");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeFromSkill
/* 0x001868c4 size 300 */
void CHAR_InitializeFromSkill(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_InitializeFromSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeFromEquip
/* 0x00188958 size 904 */
void CHAR_InitializeFromEquip(CHAR *pChar, struct ITEM *pItem, int bEquip)
{
    (void)pChar; (void)pItem; (void)bEquip;
    INOTIA_TODO("CHAR_InitializeFromEquip");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeFromBuff
/* 0x00195508 size 2308 */
void CHAR_InitializeFromBuff(CHAR *pChar, BUFF *pBuff, int bOn)
{
    (void)pChar; (void)pBuff; (void)bOn;
    INOTIA_TODO("CHAR_InitializeFromBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeStatus
/* 0x001a2af4 size 412 */
void CHAR_InitializeStatus(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_InitializeStatus");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeSkill
/* 0x001a2c90 size 296 */
void CHAR_InitializeSkill(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_InitializeSkill");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetLevel
/* 0x00189480 size 572 */
int CHAR_SetLevel(CHAR *pChar, int nLevel)
{
    (void)pChar; (void)nLevel;
    INOTIA_TODO("CHAR_SetLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddExperience
/* 0x00188ffc size 1056 */
void CHAR_AddExperience(CHAR *pChar, int nExperience, int bShow)
{
    (void)pChar; (void)nExperience; (void)bShow;
    INOTIA_TODO("CHAR_AddExperience");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindAction
/* 0x001887e8 size 156 */
ACT *CHAR_FindAction(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_FindAction");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindActionSure
/* 0x0018cb50 size 312 */
ACT *CHAR_FindActionSure(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_FindActionSure");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindActionForce
/* 0x0018de1c size 32 */
ACT *CHAR_FindActionForce(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_FindActionForce");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_LearnAction
/* 0x00188884 size 212 */
ACT *CHAR_LearnAction(CHAR *pChar, int nActID, int nLevel)
{
    (void)pChar; (void)nActID; (void)nLevel;
    INOTIA_TODO("CHAR_LearnAction");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_LearnActionDirect
/* 0x001a02ac size 116 */
ACT *CHAR_LearnActionDirect(CHAR *pChar, int nActID, int nLevel)
{
    (void)pChar; (void)nActID; (void)nLevel;
    INOTIA_TODO("CHAR_LearnActionDirect");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_LearnMonSkillSheet
/* 0x001a0320 size 640 */
int CHAR_LearnMonSkillSheet(CHAR *pChar, int nSheet, int nLevel)
{
    (void)pChar; (void)nSheet; (void)nLevel;
    INOTIA_TODO("CHAR_LearnMonSkillSheet");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddAction
/* 0x0019ff70 size 584 */
int CHAR_AddAction(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_AddAction");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateActionInfo
/* 0x0018871c size 204 */
int CHAR_UpdateActionInfo(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_UpdateActionInfo");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateActionInfoAll
/* 0x00188ce0 size 204 */
void CHAR_UpdateActionInfoAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_UpdateActionInfoAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindAnimationDefine
/* 0x001a2db8 size 496 */
int CHAR_FindAnimationDefine(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_FindAnimationDefine");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_MakeDefaultAttack
/* 0x001883d8 size 836 */
int CHAR_MakeDefaultAttack(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_MakeDefaultAttack");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDefaultAttack
/* 0x00188178 size 8 */
ACT *CHAR_GetDefaultAttack(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetDefaultAttack");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsDefaultAttack
/* 0x0018811c size 92 */
int CHAR_IsDefaultAttack(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_IsDefaultAttack");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsDoubleAttackOn
/* 0x0018806c size 176 */
int CHAR_IsDoubleAttackOn(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsDoubleAttackOn");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_HaveWeaponInHands
/* 0x001a1bc0 size 276 */
int CHAR_HaveWeaponInHands(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_HaveWeaponInHands");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetNeededLevelForSkill
/* 0x001a30ac size 184 */
int CHAR_GetNeededLevelForSkill(CHAR *pChar, int nActID, int nActLevel)
{
    (void)pChar; (void)nActID; (void)nActLevel;
    INOTIA_TODO("CHAR_GetNeededLevelForSkill");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetActionCoolTime
/* 0x001a3164 size 192 */
int64_t CHAR_GetActionCoolTime(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_GetActionCoolTime");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActionCoolTimeAll
/* 0x001a3224 size 144 */
void CHAR_SetActionCoolTimeAll(CHAR *pChar, int nRate)
{
    (void)pChar; (void)nRate;
    INOTIA_TODO("CHAR_SetActionCoolTimeAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitCoolTime
/* 0x00192a70 size 28 */
void CHAR_InitCoolTime(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_InitCoolTime");
}
#endif

#ifndef INOTIA_HAVE_CHAR_MakeDisplayInfo
/* 0x001a2fa8 size 260 */
void CHAR_MakeDisplayInfo(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_MakeDisplayInfo");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDisplayType
/* 0x0018836c size 52 */
int CHAR_GetDisplayType(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetDisplayType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDisplayInfo
/* 0x001883a0 size 56 */
int CHAR_GetDisplayInfo(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetDisplayInfo");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAnimationType
/* 0x00189e90 size 144 */
int CHAR_GetAnimationType(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetAnimationType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetPaletteID
/* 0x00189f2c size 120 */
int CHAR_GetPaletteID(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetPaletteID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetAreaType
/* 0x0019b970 size 292 */
void CHAR_SetAreaType(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_SetAreaType");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAreaType
/* 0x0018b91c size 8 */
int CHAR_GetAreaType(const CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetAreaType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetCostumeItemClass
/* 0x00188180 size 492 */
int CHAR_GetCostumeItemClass(CHAR *pChar, int nSlot)
{
    (void)pChar; (void)nSlot;
    INOTIA_TODO("CHAR_GetCostumeItemClass");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalculateCostumePieceIndex
/* 0x00189928 size 1372 */
int CHAR_CalculateCostumePieceIndex(CHAR *pChar, int nPart, int *pnPalette)
{
    (void)pChar; (void)nPart; (void)pnPalette;
    INOTIA_TODO("CHAR_CalculateCostumePieceIndex");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetCostumePieceIndex
/* 0x00189e84 size 12 */
int CHAR_GetCostumePieceIndex(const CHAR *pChar, int nPart)
{
    (void)pChar; (void)nPart;
    INOTIA_TODO("CHAR_GetCostumePieceIndex");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetCostumePaletteID
/* 0x00189f20 size 12 */
int CHAR_GetCostumePaletteID(const CHAR *pChar, int nPart)
{
    (void)pChar; (void)nPart;
    INOTIA_TODO("CHAR_GetCostumePaletteID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateCostumePieceIndex
/* 0x00188dac size 592 */
void CHAR_UpdateCostumePieceIndex(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_UpdateCostumePieceIndex");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetShowHelmet
/* 0x001a3ca0 size 28 */
void CHAR_SetShowHelmet(CHAR *pChar, int bShow)
{
    (void)pChar; (void)bShow;
    INOTIA_TODO("CHAR_SetShowHelmet");
}
#endif

#ifndef INOTIA_HAVE_CHAR_UpdateTownAsMap
/* 0x001a3e10 size 144 */
void CHAR_UpdateTownAsMap(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_UpdateTownAsMap");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetFaceOffset
/* 0x0018b80c size 272 */
int CHAR_GetFaceOffset(CHAR *pChar, int *pnX, int *pnY)
{
    (void)pChar; (void)pnX; (void)pnY;
    INOTIA_TODO("CHAR_GetFaceOffset");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAnimationFrame
/* 0x0018b924 size 512 */
int CHAR_GetAnimationFrame(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetAnimationFrame");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsAlpha
/* 0x0018bb24 size 160 */
int CHAR_IsAlpha(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsAlpha");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsDrawShadow
/* 0x001a3cbc size 160 */
int CHAR_IsDrawShadow(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsDrawShadow");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Draw
/* 0x0018a6c0 size 2376 */
void CHAR_Draw(CHAR *pChar, int x, int y)
{
    (void)pChar; (void)x; (void)y;
    INOTIA_TODO("CHAR_Draw");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawEx
/* 0x0018a094 size 1360 */
void CHAR_DrawEx(CHAR *pChar, int x, int y, int nDirection, int nAnimation, int nFrame)
{
    (void)pChar; (void)x; (void)y; (void)nDirection; (void)nAnimation; (void)nFrame;
    INOTIA_TODO("CHAR_DrawEx");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawDefault
/* 0x00189fa4 size 240 */
void CHAR_DrawDefault(CHAR *pChar, int x, int y)
{
    (void)pChar; (void)x; (void)y;
    INOTIA_TODO("CHAR_DrawDefault");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawStand
/* 0x0018bc80 size 200 */
void CHAR_DrawStand(CHAR *pChar, int x, int y)
{
    (void)pChar; (void)x; (void)y;
    INOTIA_TODO("CHAR_DrawStand");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawFace
/* 0x0018bd48 size 376 */
void CHAR_DrawFace(CHAR *pChar, int x, int y, int bFlip)
{
    (void)pChar; (void)x; (void)y; (void)bFlip;
    INOTIA_TODO("CHAR_DrawFace");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawRevive
/* 0x0018a5e4 size 220 */
void CHAR_DrawRevive(CHAR *pChar, int x, int y, int nFrame)
{
    (void)pChar; (void)x; (void)y; (void)nFrame;
    INOTIA_TODO("CHAR_DrawRevive");
}
#endif

#ifndef INOTIA_HAVE_CHAR_DrawDying
/* 0x0019fc00 size 344 */
void CHAR_DrawDying(CHAR *pChar, int x, int y, int nFrame)
{
    (void)pChar; (void)x; (void)y; (void)nFrame;
    INOTIA_TODO("CHAR_DrawDying");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetColorRate
/* 0x0018b574 size 196 */
void CHAR_SetColorRate(int nColorRate, int nFrame)
{
    (void)nColorRate; (void)nFrame;
    INOTIA_TODO("CHAR_SetColorRate");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveColorRate
/* 0x0018b638 size 4 */
void CHAR_RemoveColorRate(void)
{
    INOTIA_TODO("CHAR_RemoveColorRate");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ApplyColorRate
/* 0x0018b63c size 212 */
int CHAR_ApplyColorRate(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ApplyColorRate");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetToxicFilter
/* 0x0018b710 size 68 */
void CHAR_SetToxicFilter(int nFrame)
{
    (void)nFrame;
    INOTIA_TODO("CHAR_SetToxicFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveToxicFilter
/* 0x0018b754 size 4 */
void CHAR_RemoveToxicFilter(void)
{
    INOTIA_TODO("CHAR_RemoveToxicFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetBloodFilter
/* 0x0018b758 size 68 */
void CHAR_SetBloodFilter(int nFrame)
{
    (void)nFrame;
    INOTIA_TODO("CHAR_SetBloodFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveBloodFilter
/* 0x0018b79c size 4 */
void CHAR_RemoveBloodFilter(void)
{
    INOTIA_TODO("CHAR_RemoveBloodFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetDestructionFilter
/* 0x0018b7a0 size 68 */
void CHAR_SetDestructionFilter(int nFrame)
{
    (void)nFrame;
    INOTIA_TODO("CHAR_SetDestructionFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveDestructionFilter
/* 0x0018b7e4 size 4 */
void CHAR_RemoveDestructionFilter(void)
{
    INOTIA_TODO("CHAR_RemoveDestructionFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetInternalDarknessFilter
/* 0x0018b7e8 size 32 */
void CHAR_SetInternalDarknessFilter(int nFrame)
{
    (void)nFrame;
    INOTIA_TODO("CHAR_SetInternalDarknessFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveInternalDarknessFilter
/* 0x0018b808 size 4 */
void CHAR_RemoveInternalDarknessFilter(void)
{
    INOTIA_TODO("CHAR_RemoveInternalDarknessFilter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetTargetColor
/* 0x001a20e0 size 236 */
int CHAR_GetTargetColor(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_GetTargetColor");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetAction
/* 0x0018bfbc size 1788 */
void CHAR_SetAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    (void)pChar; (void)pAct; (void)pTarget;
    INOTIA_TODO("CHAR_SetAction");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActionID
/* 0x0018bec0 size 252 */
void CHAR_SetActionID(CHAR *pChar, int nActID, CHAR *pTarget)
{
    (void)pChar; (void)nActID; (void)pTarget;
    INOTIA_TODO("CHAR_SetActionID");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActionForEvent
/* 0x0018c6b8 size 180 */
void CHAR_SetActionForEvent(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_SetActionForEvent");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetNextAction
/* 0x0018c808 size 412 */
void CHAR_SetNextAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    (void)pChar; (void)pAct; (void)pTarget;
    INOTIA_TODO("CHAR_SetNextAction");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetFrameNum
/* 0x0018cc88 size 16 */
void CHAR_SetFrameNum(CHAR *pChar, int nFrame)
{
    (void)pChar; (void)nFrame;
    INOTIA_TODO("CHAR_SetFrameNum");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetActionNextTime
/* 0x0018cd10 size 224 */
void CHAR_SetActionNextTime(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_SetActionNextTime");
}
#endif

#ifndef INOTIA_HAVE_CHAR_BeginAction
/* 0x0018cdf0 size 744 */
int CHAR_BeginAction(CHAR *pChar, ACT *pAct, CHAR *pTarget)
{
    (void)pChar; (void)pAct; (void)pTarget;
    INOTIA_TODO("CHAR_BeginAction");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_BeginActionID
/* 0x0018d2b0 size 172 */
int CHAR_BeginActionID(CHAR *pChar, int nActID, CHAR *pTarget)
{
    (void)pChar; (void)nActID; (void)pTarget;
    INOTIA_TODO("CHAR_BeginActionID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_StartAction
/* 0x0019b6fc size 8 */
int CHAR_StartAction(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_StartAction");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_StartActionEx
/* 0x0018e4a4 size 728 */
int CHAR_StartActionEx(CHAR *pChar, ACT *pAct, int bNear)
{
    (void)pChar; (void)pAct; (void)bNear;
    INOTIA_TODO("CHAR_StartActionEx");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_StartActionID
/* 0x0019b704 size 160 */
int CHAR_StartActionID(CHAR *pChar, int nActID)
{
    (void)pChar; (void)nActID;
    INOTIA_TODO("CHAR_StartActionID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_StartActionNext
/* 0x0018f6c0 size 164 */
int CHAR_StartActionNext(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_StartActionNext");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ActionAI
/* 0x00190a88 size 36 */
int CHAR_ActionAI(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_ActionAI");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsActionWalk
/* 0x0018c9a4 size 96 */
int CHAR_IsActionWalk(CHAR *pChar, const ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_IsActionWalk");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsCurrentActionWalk
/* 0x0018cad4 size 80 */
int CHAR_IsCurrentActionWalk(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsCurrentActionWalk");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsCurrentActionStand
/* 0x0018f8cc size 96 */
int CHAR_IsCurrentActionStand(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsCurrentActionStand");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsSkillOn
/* 0x0018e128 size 84 */
int CHAR_IsSkillOn(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsSkillOn");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetActionState
/* 0x001903b4 size 308 */
int CHAR_GetActionState(CHAR *pChar, ACT *pAct, int bCheckTime)
{
    (void)pChar; (void)pAct; (void)bCheckTime;
    INOTIA_TODO("CHAR_GetActionState");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetActDistance
/* 0x0018d0d8 size 136 */
int CHAR_GetActDistance(CHAR *pChar, const ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_GetActDistance");
    return 0;
}
#endif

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

#ifndef INOTIA_HAVE_CHAR_Process
/* 0x0019e3f0 size 3156 */
void CHAR_Process(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_Process");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAction
/* 0x0019b040 size 852 */
void CHAR_ProcessAction(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAction");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessActionDirect
/* 0x0019aad4 size 1388 */
int CHAR_ProcessActionDirect(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel, int nParam5, int nParam6)
{
    (void)pChar; (void)pTarget; (void)nActID; (void)nLevel; (void)nParam5; (void)nParam6;
    INOTIA_TODO("CHAR_ProcessActionDirect");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessActUnit
/* 0x00199d10 size 1844 */
int CHAR_ProcessActUnit(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel, int nUnit, int nParam6,
    int x, int y, int nParam9)
{
    (void)pChar; (void)pTarget; (void)nActID; (void)nLevel; (void)nUnit; (void)nParam6; (void)x;
    (void)y; (void)nParam9;
    INOTIA_TODO("CHAR_ProcessActUnit");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessActionDirectByActTrans
/* 0x0019a444 size 1680 */
int CHAR_ProcessActionDirectByActTrans(struct ACTTRANS *pTrans)
{
    (void)pTrans;
    INOTIA_TODO("CHAR_ProcessActionDirectByActTrans");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessDying
/* 0x0019fab4 size 332 */
void CHAR_ProcessDying(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessDying");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAIDying
/* 0x0019f990 size 292 */
void CHAR_ProcessAIDying(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAIDying");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetDirection
/* 0x0018cc98 size 120 */
void CHAR_SetDirection(CHAR *pChar, int nDirection)
{
    (void)pChar; (void)nDirection;
    INOTIA_TODO("CHAR_SetDirection");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetDirectionEx
/* 0x001a1e3c size 112 */
void CHAR_SetDirectionEx(CHAR *pChar, int nDirection, int nDirection3)
{
    (void)pChar; (void)nDirection; (void)nDirection3;
    INOTIA_TODO("CHAR_SetDirectionEx");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetDirectionFromCoord
/* 0x001a1eac size 196 */
void CHAR_SetDirectionFromCoord(CHAR *pChar, int nX, int nY, int nTX, int nTY)
{
    (void)pChar; (void)nX; (void)nY; (void)nTX; (void)nTY;
    INOTIA_TODO("CHAR_SetDirectionFromCoord");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDirectionForCharacter
/* 0x0019b7a4 size 120 */
int CHAR_GetDirectionForCharacter(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_GetDirectionForCharacter");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetDistance
/* 0x0018d160 size 140 */
int CHAR_GetDistance(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_GetDistance");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetFeatureBlock
/* 0x0018d598 size 8 */
int CHAR_GetFeatureBlock(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetFeatureBlock");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetAreaRect
/* 0x0018d5a0 size 300 */
void CHAR_GetAreaRect(CHAR *pChar, int nX, int nY, struct UTILBOX *pBox)
{
    (void)pChar; (void)nX; (void)nY; (void)pBox;
    INOTIA_TODO("CHAR_GetAreaRect");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsBlockedFromObject
/* 0x0019b81c size 184 */
int CHAR_IsBlockedFromObject(CHAR *pChar, int nX, int nY)
{
    (void)pChar; (void)nX; (void)nY;
    INOTIA_TODO("CHAR_IsBlockedFromObject");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsBlockedFromMapFeature
/* 0x0019b8d4 size 156 */
int CHAR_IsBlockedFromMapFeature(CHAR *pChar, int nX, int nY)
{
    (void)pChar; (void)nX; (void)nY;
    INOTIA_TODO("CHAR_IsBlockedFromMapFeature");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsNoMove
/* 0x0018ca04 size 208 */
int CHAR_IsNoMove(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_IsNoMove");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CanLocate
/* 0x00198ac8 size 412 */
int CHAR_CanLocate(CHAR *pChar, int nX, int nY)
{
    (void)pChar; (void)nX; (void)nY;
    INOTIA_TODO("CHAR_CanLocate");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Move
/* 0x0019bbe0 size 1344 */
int CHAR_Move(CHAR *pChar, int nDirection, int nDistance, int bForce)
{
    (void)pChar; (void)nDirection; (void)nDistance; (void)bForce;
    INOTIA_TODO("CHAR_Move");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_MoveAsBlock
/* 0x0019c204 size 720 */
int CHAR_MoveAsBlock(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_MoveAsBlock");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_MoveAsPath
/* 0x0019f4ec size 1000 */
void CHAR_MoveAsPath(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_MoveAsPath");
}
#endif

#ifndef INOTIA_HAVE_CHAR_MoveOnWaitCoord
/* 0x0019f33c size 432 */
void CHAR_MoveOnWaitCoord(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_MoveOnWaitCoord");
}
#endif

#ifndef INOTIA_HAVE_CHAR_MakeMove
/* 0x0018dbd0 size 224 */
int CHAR_MakeMove(CHAR *pChar, int nDirection, int nDistance)
{
    (void)pChar; (void)nDirection; (void)nDistance;
    INOTIA_TODO("CHAR_MakeMove");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CheckOnWater
/* 0x0019c120 size 228 */
void CHAR_CheckOnWater(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_CheckOnWater");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CheckActivePlayerNear
/* 0x0019f044 size 628 */
void CHAR_CheckActivePlayerNear(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_CheckActivePlayerNear");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemovePath
/* 0x0018cb24 size 44 */
void CHAR_RemovePath(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemovePath");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPath
/* 0x0018d6fc size 520 */
int CHAR_SearchPath(CHAR *pChar, int nX, int nY, int nDistance)
{
    (void)pChar; (void)nX; (void)nY; (void)nDistance;
    INOTIA_TODO("CHAR_SearchPath");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchSimplePath
/* 0x0018d904 size 208 */
int CHAR_SearchSimplePath(CHAR *pChar, int nX, int nY, int nTX, int nTY)
{
    (void)pChar; (void)nX; (void)nY; (void)nTX; (void)nTY;
    INOTIA_TODO("CHAR_SearchSimplePath");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPathAsTarget
/* 0x0018d9d4 size 160 */
int CHAR_SearchPathAsTarget(CHAR *pChar, CHAR *pTarget, int nDistance)
{
    (void)pChar; (void)pTarget; (void)nDistance;
    INOTIA_TODO("CHAR_SearchPathAsTarget");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPathAsTargetAndNotify
/* 0x0018d1ec size 196 */
int CHAR_SearchPathAsTargetAndNotify(CHAR *pChar, CHAR *pTarget, int nDistance, CHAR_MoveProc pfnEnd)
{
    (void)pChar; (void)pTarget; (void)nDistance; (void)pfnEnd;
    INOTIA_TODO("CHAR_SearchPathAsTargetAndNotify");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPathAsLocation
/* 0x0018daf4 size 96 */
int CHAR_SearchPathAsLocation(CHAR *pChar, int nX, int nY, int nDistance)
{
    (void)pChar; (void)nX; (void)nY; (void)nDistance;
    INOTIA_TODO("CHAR_SearchPathAsLocation");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPathAsLocationAndNotify
/* 0x0018da74 size 128 */
int CHAR_SearchPathAsLocationAndNotify(CHAR *pChar, int nX, int nY, int nDistance, CHAR_MoveProc pfnEnd)
{
    (void)pChar; (void)nX; (void)nY; (void)nDistance; (void)pfnEnd;
    INOTIA_TODO("CHAR_SearchPathAsLocationAndNotify");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SearchPathAsLocationEx
/* 0x0018db54 size 76 */
int CHAR_SearchPathAsLocationEx(CHAR *pChar, int nX, int nY, int nDistance, int bIgnoreCharacter)
{
    (void)pChar; (void)nX; (void)nY; (void)nDistance; (void)bIgnoreCharacter;
    INOTIA_TODO("CHAR_SearchPathAsLocationEx");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindValidLocationEx
/* 0x0019db74 size 640 */
int CHAR_FindValidLocationEx(CHAR *pChar, int nX, int nY, int nDistance, const int16_t *pOrder, int *pnX,
    int *pnY)
{
    (void)pChar; (void)nX; (void)nY; (void)nDistance; (void)pOrder; (void)pnX; (void)pnY;
    INOTIA_TODO("CHAR_FindValidLocationEx");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindCharacterLocation
/* 0x00197240 size 732 */
int CHAR_FindCharacterLocation(CHAR *pChar, CHAR *pTarget, int nDirection, int nMin, int nMax, int *pnX,
    int *pnY)
{
    (void)pChar; (void)pTarget; (void)nDirection; (void)nMin; (void)nMax; (void)pnX; (void)pnY;
    INOTIA_TODO("CHAR_FindCharacterLocation");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindCharacterBackLocation
/* 0x0019cc7c size 732 */
int CHAR_FindCharacterBackLocation(CHAR *pChar, CHAR *pTarget, int *pnX, int *pnY)
{
    (void)pChar; (void)pTarget; (void)pnX; (void)pnY;
    INOTIA_TODO("CHAR_FindCharacterBackLocation");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AppearFromCharacter
/* 0x0019ddf4 size 1164 */
void CHAR_AppearFromCharacter(CHAR *pChar, CHAR *pTarget, int nDirection, int bFar)
{
    (void)pChar; (void)pTarget; (void)nDirection; (void)bFar;
    INOTIA_TODO("CHAR_AppearFromCharacter");
}
#endif

#ifndef INOTIA_HAVE_CHAR_Knockback
/* 0x001988f8 size 464 */
void CHAR_Knockback(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_Knockback");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetTarget
/* 0x0018dba0 size 48 */
void CHAR_SetTarget(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_SetTarget");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsHostile
/* 0x0018df34 size 84 */
int CHAR_IsHostile(const CHAR *pChar, const CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_IsHostile");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsFriendly
/* 0x0018e104 size 36 */
int CHAR_IsFriendly(const CHAR *pChar, const CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_IsFriendly");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindPartyTarget
/* 0x0018de3c size 248 */
CHAR *CHAR_FindPartyTarget(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_FindPartyTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindTargetAsAI
/* 0x0018df88 size 380 */
CHAR *CHAR_FindTargetAsAI(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_FindTargetAsAI");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindAttackCharacter
/* 0x001994a4 size 300 */
CHAR *CHAR_FindAttackCharacter(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_FindAttackCharacter");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindBestTarget
/* 0x00199718 size 300 */
CHAR *CHAR_FindBestTarget(CHAR *pChar, int nDistance)
{
    (void)pChar; (void)nDistance;
    INOTIA_TODO("CHAR_FindBestTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindBestTargetByAct
/* 0x0019b578 size 388 */
CHAR *CHAR_FindBestTargetByAct(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_FindBestTargetByAct");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindNextTarget
/* 0x0019fd58 size 536 */
CHAR *CHAR_FindNextTarget(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_FindNextTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindSkillDisturbTarget
/* 0x00198f2c size 752 */
CHAR *CHAR_FindSkillDisturbTarget(CHAR *pChar, int nDistance)
{
    (void)pChar; (void)nDistance;
    INOTIA_TODO("CHAR_FindSkillDisturbTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SelectHealTarget
/* 0x0019921c size 648 */
CHAR *CHAR_SelectHealTarget(CHAR *pChar, int nDistance)
{
    (void)pChar; (void)nDistance;
    INOTIA_TODO("CHAR_SelectHealTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetEnemyTarget
/* 0x0019b394 size 484 */
CHAR *CHAR_GetEnemyTarget(CHAR *pChar, ACT *pAct, int bNear)
{
    (void)pChar; (void)pAct; (void)bNear;
    INOTIA_TODO("CHAR_GetEnemyTarget");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_LookAroundEnemy
/* 0x0018fbf4 size 360 */
CHAR *CHAR_LookAroundEnemy(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_LookAroundEnemy");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetOneTarget
/* 0x001995d0 size 328 */
void CHAR_SetOneTarget(CHAR *pChar, int nDistance)
{
    (void)pChar; (void)nDistance;
    INOTIA_TODO("CHAR_SetOneTarget");
}
#endif

#ifndef INOTIA_HAVE_CHAR_MakeTargetList
/* 0x001904e8 size 1400 */
int CHAR_MakeTargetList(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nType, int nDistance,
    CHAR **ppList, int nMax)
{
    (void)pChar; (void)pTarget; (void)nX; (void)nY; (void)nType; (void)nDistance; (void)ppList;
    (void)nMax;
    INOTIA_TODO("CHAR_MakeTargetList");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CanCatchTarget
/* 0x00190ac4 size 280 */
int CHAR_CanCatchTarget(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nParam5, int nDistance)
{
    (void)pChar; (void)pTarget; (void)nX; (void)nY; (void)nParam5; (void)nDistance;
    INOTIA_TODO("CHAR_CanCatchTarget");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCombatOn
/* 0x00190bdc size 68 */
void CHAR_SetCombatOn(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_SetCombatOn");
}
#endif

#ifndef INOTIA_HAVE_CHAR_StopCombat
/* 0x0018f764 size 60 */
void CHAR_StopCombat(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_StopCombat");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CanBeActive
/* 0x00197ae8 size 116 */
int CHAR_CanBeActive(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_CanBeActive");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAI
/* 0x0018f0e4 size 1500 */
void CHAR_ProcessAI(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAI");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAIByType
/* 0x00190a80 size 8 */
int CHAR_ProcessAIByType(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAIByType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAITarget
/* 0x00190abc size 8 */
int CHAR_ProcessAITarget(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAITarget");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessAIOnCombat
/* 0x0018f7a0 size 300 */
void CHAR_ProcessAIOnCombat(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_ProcessAIOnCombat");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessNormalAIOnCombat
/* 0x0019000c size 920 */
int CHAR_ProcessNormalAIOnCombat(CHAR *pChar, CHAR *pTarget, ACT **ppAct)
{
    (void)pChar; (void)pTarget; (void)ppAct;
    INOTIA_TODO("CHAR_ProcessNormalAIOnCombat");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Flee
/* 0x0018dcb0 size 364 */
void CHAR_Flee(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_Flee");
}
#endif

#ifndef INOTIA_HAVE_CHAR_Follow
/* 0x0018f92c size 712 */
void CHAR_Follow(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_Follow");
}
#endif

#ifndef INOTIA_HAVE_CHAR_Wander
/* 0x0018fd5c size 688 */
void CHAR_Wander(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_Wander");
}
#endif

#ifndef INOTIA_HAVE_CHAR_Taunt
/* 0x00198de8 size 324 */
void CHAR_Taunt(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_Taunt");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddDamage
/* 0x00190c20 size 1124 */
int CHAR_AddDamage(CHAR *pChar, CHAR *pTarget, int nDamage, int nType, int bEffect)
{
    (void)pChar; (void)pTarget; (void)nDamage; (void)nType; (void)bEffect;
    INOTIA_TODO("CHAR_AddDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddDamageEffect
/* 0x00191340 size 52 */
void CHAR_AddDamageEffect(CHAR *pChar, int nDamage, int nType)
{
    (void)pChar; (void)nDamage; (void)nType;
    INOTIA_TODO("CHAR_AddDamageEffect");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddDamageByDefaultCheck
/* 0x00191374 size 184 */
int CHAR_AddDamageByDefaultCheck(CHAR *pChar, CHAR *pTarget, int nDamage, int nType)
{
    (void)pChar; (void)pTarget; (void)nDamage; (void)nType;
    INOTIA_TODO("CHAR_AddDamageByDefaultCheck");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddLife
/* 0x00191084 size 612 */
void CHAR_AddLife(CHAR *pChar, int nLife)
{
    (void)pChar; (void)nLife;
    INOTIA_TODO("CHAR_AddLife");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddMana
/* 0x00196030 size 116 */
void CHAR_AddMana(CHAR *pChar, int nMana)
{
    (void)pChar; (void)nMana;
    INOTIA_TODO("CHAR_AddMana");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalcPhysicalDefense
/* 0x0019142c size 452 */
int CHAR_CalcPhysicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    (void)pChar; (void)pTarget; (void)nDamage;
    INOTIA_TODO("CHAR_CalcPhysicalDefense");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CalcMagicalDefense
/* 0x001915f0 size 128 */
int CHAR_CalcMagicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    (void)pChar; (void)pTarget; (void)nDamage;
    INOTIA_TODO("CHAR_CalcMagicalDefense");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetCriticalDamage
/* 0x00191670 size 208 */
int CHAR_GetCriticalDamage(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    (void)pChar; (void)pTarget; (void)nDamage;
    INOTIA_TODO("CHAR_GetCriticalDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetHitRate1000
/* 0x00192960 size 272 */
int CHAR_GetHitRate1000(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_GetHitRate1000");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AttrAttackDamageByType
/* 0x00191740 size 468 */
int CHAR_AttrAttackDamageByType(CHAR *pChar, CHAR *pTarget, int nParam3, int nParam4, int nParam5)
{
    (void)pChar; (void)pTarget; (void)nParam3; (void)nParam4; (void)nParam5;
    INOTIA_TODO("CHAR_AttrAttackDamageByType");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AttrAttackDamage
/* 0x00191914 size 816 */
int CHAR_AttrAttackDamage(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_AttrAttackDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_DD
/* 0x00192014 size 2380 */
int CHAR_Act_DD(CHAR *pChar, CHAR *pTarget, int nParam3, int nParam4)
{
    (void)pChar; (void)pTarget; (void)nParam3; (void)nParam4;
    INOTIA_TODO("CHAR_Act_DD");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_M_DD
/* 0x00194580 size 1424 */
int CHAR_Act_M_DD(CHAR *pChar, CHAR *pTarget, int nParam3, int nParam4)
{
    (void)pChar; (void)pTarget; (void)nParam3; (void)nParam4;
    INOTIA_TODO("CHAR_Act_M_DD");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_Heal
/* 0x00197bc8 size 932 */
int CHAR_Act_Heal(CHAR *pChar, CHAR *pTarget, int nValue)
{
    (void)pChar; (void)pTarget; (void)nValue;
    INOTIA_TODO("CHAR_Act_Heal");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_Summon
/* 0x00196e98 size 936 */
int CHAR_Act_Summon(CHAR *pChar, int nID, int nParam3, int nParam4)
{
    (void)pChar; (void)nID; (void)nParam3; (void)nParam4;
    INOTIA_TODO("CHAR_Act_Summon");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_Action
/* 0x0019751c size 348 */
int CHAR_Act_Action(CHAR *pChar, CHAR *pTarget, int nParam3, int nParam4)
{
    (void)pChar; (void)pTarget; (void)nParam3; (void)nParam4;
    INOTIA_TODO("CHAR_Act_Action");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_Act_State
/* 0x00197678 size 320 */
int CHAR_Act_State(CHAR *pChar, CHAR *pTarget, int nParam3, int nParam4, int nParam5)
{
    (void)pChar; (void)pTarget; (void)nParam3; (void)nParam4; (void)nParam5;
    INOTIA_TODO("CHAR_Act_State");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SuccessOnMiss
/* 0x00192a8c size 756 */
void CHAR_SuccessOnMiss(CHAR *pChar, CHAR *pTarget)
{
    (void)pChar; (void)pTarget;
    INOTIA_TODO("CHAR_SuccessOnMiss");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SuccessOnPhysicalAttack
/* 0x00192e58 size 5928 */
int CHAR_SuccessOnPhysicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nParam4, int nParam5)
{
    (void)pChar; (void)pTarget; (void)nDamage; (void)nParam4; (void)nParam5;
    INOTIA_TODO("CHAR_SuccessOnPhysicalAttack");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SuccessOnMagicalAttack
/* 0x00194b10 size 2552 */
int CHAR_SuccessOnMagicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nParam4, int nParam5)
{
    (void)pChar; (void)pTarget; (void)nDamage; (void)nParam4; (void)nParam5;
    INOTIA_TODO("CHAR_SuccessOnMagicalAttack");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SuccessOnShieldBlock
/* 0x00198c64 size 388 */
int CHAR_SuccessOnShieldBlock(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    (void)pChar; (void)pTarget; (void)nDamage;
    INOTIA_TODO("CHAR_SuccessOnShieldBlock");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddActEffect
/* 0x001896bc size 620 */
int CHAR_AddActEffect(CHAR *pChar, CHAR *pTarget, int nEffectID)
{
    (void)pChar; (void)pTarget; (void)nEffectID;
    INOTIA_TODO("CHAR_AddActEffect");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddEffect
/* 0x00196e1c size 68 */
void CHAR_AddEffect(CHAR *pCaster, CHAR *pChar, int nEffectID)
{
    (void)pCaster; (void)pChar; (void)nEffectID;
    INOTIA_TODO("CHAR_AddEffect");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveEffect
/* 0x001a1f70 size 104 */
void CHAR_RemoveEffect(CHAR *pChar, int nEffectID)
{
    (void)pChar; (void)nEffectID;
    INOTIA_TODO("CHAR_RemoveEffect");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveEffectAll
/* 0x001a1fd8 size 64 */
int CHAR_RemoveEffectAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveEffectAll");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddSound
/* 0x001854a0 size 32 */
void CHAR_AddSound(CHAR *pChar, int nSound)
{
    (void)pChar; (void)nSound;
    INOTIA_TODO("CHAR_AddSound");
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddDefaultAttackSound
/* 0x001854c0 size 536 */
void CHAR_AddDefaultAttackSound(CHAR *pChar, CHAR *pTarget, int bHit)
{
    (void)pChar; (void)pTarget; (void)bHit;
    INOTIA_TODO("CHAR_AddDefaultAttackSound");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindBuff
/* 0x00190a60 size 32 */
BUFF *CHAR_FindBuff(CHAR *pChar, int nBuffID)
{
    (void)pChar; (void)nBuffID;
    INOTIA_TODO("CHAR_FindBuff");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_AddBuff
/* 0x00195e0c size 64 */
void CHAR_AddBuff(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_AddBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CreateBuff
/* 0x00191c64 size 944 */
int CHAR_CreateBuff(CHAR *pCaster, CHAR *pChar, int nBuffID, int nLevel)
{
    (void)pCaster; (void)pChar; (void)nBuffID; (void)nLevel;
    INOTIA_TODO("CHAR_CreateBuff");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveBuff
/* 0x0019f2b8 size 132 */
BUFF *CHAR_RemoveBuff(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_RemoveBuff");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveBuffbyID
/* 0x00192d80 size 216 */
void CHAR_RemoveBuffbyID(CHAR *pChar, int nBuffID)
{
    (void)pChar; (void)nBuffID;
    INOTIA_TODO("CHAR_RemoveBuffbyID");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveBuffAll
/* 0x0019f8d4 size 188 */
void CHAR_RemoveBuffAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveBuffAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_CancelBuff
/* 0x00196688 size 20 */
void CHAR_CancelBuff(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_CancelBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveDebuff
/* 0x001a25d0 size 220 */
void CHAR_RemoveDebuff(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveDebuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveBadState
/* 0x001a26ac size 248 */
void CHAR_RemoveBadState(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveBadState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeColorRateByBuffID
/* 0x00195e4c size 224 */
int CHAR_InitializeColorRateByBuffID(CHAR *pChar, int nBuffID)
{
    (void)pChar; (void)nBuffID;
    INOTIA_TODO("CHAR_InitializeColorRateByBuffID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_InitializeColorRateByRemoveBuff
/* 0x00195f2c size 260 */
void CHAR_InitializeColorRateByRemoveBuff(CHAR *pChar, int nBuffID)
{
    (void)pChar; (void)nBuffID;
    INOTIA_TODO("CHAR_InitializeColorRateByRemoveBuff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_ApplyDot
/* 0x0019669c size 1920 */
void CHAR_ApplyDot(CHAR *pChar, BUFF *pBuff)
{
    (void)pChar; (void)pBuff;
    INOTIA_TODO("CHAR_ApplyDot");
}
#endif

#ifndef INOTIA_HAVE_CHAR_IsInStateGroup
/* 0x0018e490 size 20 */
int CHAR_IsInStateGroup(const CHAR *pChar, int nStateMask)
{
    (void)pChar; (void)nStateMask;
    INOTIA_TODO("CHAR_IsInStateGroup");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CancelStateGroup
/* 0x00197b5c size 108 */
void CHAR_CancelStateGroup(CHAR *pChar, int nStateMask)
{
    (void)pChar; (void)nStateMask;
    INOTIA_TODO("CHAR_CancelStateGroup");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindCharState
/* 0x0018bc30 size 32 */
CHARSTATE *CHAR_FindCharState(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_FindCharState");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCharState
/* 0x001960a4 size 1264 */
int CHAR_SetCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration)
{
    (void)pCaster; (void)pChar; (void)nCharState; (void)nDuration;
    INOTIA_TODO("CHAR_SetCharState");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CreateCharState
/* 0x001977b8 size 256 */
void CHAR_CreateCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration)
{
    (void)pCaster; (void)pChar; (void)nCharState; (void)nDuration;
    INOTIA_TODO("CHAR_CreateCharState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCharStateOn
/* 0x00197aa8 size 64 */
void CHAR_SetCharStateOn(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_SetCharStateOn");
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetCharStateOff
/* 0x001978b8 size 84 */
void CHAR_SetCharStateOff(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_SetCharStateOff");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveState
/* 0x00196594 size 244 */
void CHAR_RemoveState(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_RemoveState");
}
#endif

#ifndef INOTIA_HAVE_CHAR_RemoveStateAll
/* 0x0019790c size 148 */
void CHAR_RemoveStateAll(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_RemoveStateAll");
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindSummoner
/* 0x00186d2c size 44 */
CHAR *CHAR_FindSummoner(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_FindSummoner");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetSummoner
/* 0x00196e60 size 56 */
CHAR *CHAR_GetSummoner(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_GetSummoner");
    return NULL;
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

#ifndef INOTIA_HAVE_CHAR_CanUnequipItem
/* 0x001a05a0 size 184 */
int CHAR_CanUnequipItem(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_CanUnequipItem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CanChangeEquip
/* 0x001a0658 size 108 */
int CHAR_CanChangeEquip(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_CanChangeEquip");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_CanEquipItem
/* 0x001a06c4 size 332 */
int CHAR_CanEquipItem(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_CanEquipItem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindEquipSlot
/* 0x001a0810 size 604 */
int CHAR_FindEquipSlot(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_FindEquipSlot");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindSlotInEquip
/* 0x001a0a6c size 512 */
int CHAR_FindSlotInEquip(CHAR *pChar, struct ITEM *pItem)
{
    (void)pChar; (void)pItem;
    INOTIA_TODO("CHAR_FindSlotInEquip");
    return 0;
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

#ifndef INOTIA_HAVE_CHARSYSTEM_pPool
CHAR *CHARSYSTEM_pPool;
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_nHeroMercenarySlot
int8_t CHARSYSTEM_nHeroMercenarySlot;
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_pHeroName
char CHARSYSTEM_pHeroName[CHAR_NAME_SIZE];
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Initialize
/* 0x001a4d2c size 84 */
void CHARSYSTEM_Initialize(void)
{
    INOTIA_TODO("CHARSYSTEM_Initialize");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Create
/* 0x001a4d80 size 124 */
void CHARSYSTEM_Create(void)
{
    INOTIA_TODO("CHARSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Destroy
/* 0x001a4dfc size 112 */
void CHARSYSTEM_Destroy(void)
{
    INOTIA_TODO("CHARSYSTEM_Destroy");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ClearAll
/* 0x001a4e6c size 96 */
void CHARSYSTEM_ClearAll(void)
{
    INOTIA_TODO("CHARSYSTEM_ClearAll");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Allocate
/* 0x001a4ecc size 96 */
CHAR *CHARSYSTEM_Allocate(void)
{
    INOTIA_TODO("CHARSYSTEM_Allocate");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Free
/* 0x001a4f2c size 56 */
void CHARSYSTEM_Free(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_Free");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FreeAll
/* 0x001a4f64 size 108 */
void CHARSYSTEM_FreeAll(void)
{
    INOTIA_TODO("CHARSYSTEM_FreeAll");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Find
/* 0x001a4fd0 size 188 */
CHAR *CHARSYSTEM_Find(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_Find");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FindCharacter
/* 0x001a79d0 size 80 */
CHAR *CHARSYSTEM_FindCharacter(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_FindCharacter");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FindByLocation
/* 0x001a508c size 80 */
CHAR *CHARSYSTEM_FindByLocation(int nX, int nY)
{
    (void)nX; (void)nY;
    INOTIA_TODO("CHARSYSTEM_FindByLocation");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FindAsMercenarySlot
/* 0x001a6078 size 68 */
CHAR *CHARSYSTEM_FindAsMercenarySlot(int nSlot)
{
    (void)nSlot;
    INOTIA_TODO("CHARSYSTEM_FindAsMercenarySlot");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FindSummon
/* 0x001a62c0 size 152 */
CHAR *CHARSYSTEM_FindSummon(CHAR *pSummoner)
{
    (void)pSummoner;
    INOTIA_TODO("CHARSYSTEM_FindSummon");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_GetCharacterBlock
/* 0x0019ba94 size 332 */
CHAR *CHARSYSTEM_GetCharacterBlock(CHAR *pChar, int nX, int nY, int nParam4, int nParam5)
{
    (void)pChar; (void)nX; (void)nY; (void)nParam4; (void)nParam5;
    INOTIA_TODO("CHARSYSTEM_GetCharacterBlock");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ApplyNPCInfo
/* 0x001a50dc size 372 */
int CHARSYSTEM_ApplyNPCInfo(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_ApplyNPCInfo");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Produce
/* 0x001a5250 size 1760 */
CHAR *CHARSYSTEM_Produce(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_Produce");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ProduceRandomBoss
/* 0x001a79c8 size 8 */
int CHARSYSTEM_ProduceRandomBoss(void)
{
    INOTIA_TODO("CHARSYSTEM_ProduceRandomBoss");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_GetMonsterLevel
/* 0x001a5930 size 152 */
int CHARSYSTEM_GetMonsterLevel(int nMonsterID, int nMapID)
{
    (void)nMonsterID; (void)nMapID;
    INOTIA_TODO("CHARSYSTEM_GetMonsterLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ForgetMeAsTarget
/* 0x001a59c8 size 332 */
void CHARSYSTEM_ForgetMeAsTarget(CHAR *pChar, int bAll)
{
    (void)pChar; (void)bAll;
    INOTIA_TODO("CHARSYSTEM_ForgetMeAsTarget");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ForgetMe
/* 0x001a5b14 size 48 */
void CHARSYSTEM_ForgetMe(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_ForgetMe");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Remove
/* 0x001a5b44 size 112 */
void CHARSYSTEM_Remove(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_Remove");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveByID
/* 0x001a5bb4 size 204 */
void CHARSYSTEM_RemoveByID(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_RemoveByID");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Change
/* 0x001a5c80 size 152 */
CHAR *CHARSYSTEM_Change(CHAR *pChar, int nType, int nID)
{
    (void)pChar; (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_Change");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Process
/* 0x001a5d18 size 864 */
void CHARSYSTEM_Process(void)
{
    INOTIA_TODO("CHARSYSTEM_Process");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ProcessAttributeRegen
/* 0x001a6d94 size 168 */
void CHARSYSTEM_ProcessAttributeRegen(void)
{
    INOTIA_TODO("CHARSYSTEM_ProcessAttributeRegen");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveMap
/* 0x001a60bc size 140 */
void CHARSYSTEM_RemoveMap(void)
{
    INOTIA_TODO("CHARSYSTEM_RemoveMap");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_InitializeMap
/* 0x001a6148 size 96 */
void CHARSYSTEM_InitializeMap(void)
{
    INOTIA_TODO("CHARSYSTEM_InitializeMap");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Revive
/* 0x001a61a8 size 280 */
int CHARSYSTEM_Revive(CHAR *pChar, int nX, int nY, int nRate, int bEffect)
{
    (void)pChar; (void)nX; (void)nY; (void)nRate; (void)bEffect;
    INOTIA_TODO("CHARSYSTEM_Revive");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveSummon
/* 0x001a6358 size 148 */
void CHARSYSTEM_RemoveSummon(CHAR *pSummoner)
{
    (void)pSummoner;
    INOTIA_TODO("CHARSYSTEM_RemoveSummon");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Die
/* 0x001a63ec size 724 */
void CHARSYSTEM_Die(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_Die");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_DropItem
/* 0x001a66c0 size 1748 */
void CHARSYSTEM_DropItem(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_DropItem");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_DropManaGem
/* 0x001a7104 size 556 */
void CHARSYSTEM_DropManaGem(CHAR *pChar, CHAR *pKiller, int nCount)
{
    (void)pChar; (void)pKiller; (void)nCount;
    INOTIA_TODO("CHARSYSTEM_DropManaGem");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_GetDefaultAttributeValue
/* 0x001a6e3c size 188 */
int CHARSYSTEM_GetDefaultAttributeValue(int nType, int nAttr)
{
    (void)nType; (void)nAttr;
    INOTIA_TODO("CHARSYSTEM_GetDefaultAttributeValue");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ResetAttributeAsParty
/* 0x001a788c size 316 */
void CHARSYSTEM_ResetAttributeAsParty(void)
{
    INOTIA_TODO("CHARSYSTEM_ResetAttributeAsParty");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveAsSave
/* 0x001a6ef8 size 184 */
void CHARSYSTEM_RemoveAsSave(void)
{
    INOTIA_TODO("CHARSYSTEM_RemoveAsSave");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_ResetInfoState
/* 0x001a6fb0 size 164 */
void CHARSYSTEM_ResetInfoState(void)
{
    INOTIA_TODO("CHARSYSTEM_ResetInfoState");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_GetInfoStateFromQuest
/* 0x001a73c4 size 256 */
int CHARSYSTEM_GetInfoStateFromQuest(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_GetInfoStateFromQuest");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_FindPortrait
/* 0x001a7054 size 176 */
int CHARSYSTEM_FindPortrait(int nType, int nID)
{
    (void)nType; (void)nID;
    INOTIA_TODO("CHARSYSTEM_FindPortrait");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_IsCombatWin
/* 0x001a7330 size 148 */
int CHARSYSTEM_IsCombatWin(void)
{
    INOTIA_TODO("CHARSYSTEM_IsCombatWin");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_GetSkillList
/* 0x001a7a20 size 8 */
int CHARSYSTEM_GetSkillList(void)
{
    INOTIA_TODO("CHARSYSTEM_GetSkillList");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_LoadResource
/* 0x001a74c4 size 552 */
void CHARSYSTEM_LoadResource(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHARSYSTEM_LoadResource");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_LoadSimpleResource
/* 0x001a76ec size 272 */
void CHARSYSTEM_LoadSimpleResource(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHARSYSTEM_LoadSimpleResource");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_LoadResourceAll
/* 0x001a77fc size 4 */
void CHARSYSTEM_LoadResourceAll(void)
{
    INOTIA_TODO("CHARSYSTEM_LoadResourceAll");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_UpdateTownAll
/* 0x001a7800 size 140 */
void CHARSYSTEM_UpdateTownAll(void)
{
    INOTIA_TODO("CHARSYSTEM_UpdateTownAll");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_RemoveEffectAll
/* 0x001a7a28 size 72 */
void CHARSYSTEM_RemoveEffectAll(void)
{
    INOTIA_TODO("CHARSYSTEM_RemoveEffectAll");
}
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_SetLifeAll
/* 0x001a7a70 size 96 */
void CHARSYSTEM_SetLifeAll(int nLife, int nMaxLife)
{
    (void)nLife; (void)nMaxLife;
    INOTIA_TODO("CHARSYSTEM_SetLifeAll");
}
#endif

#ifndef INOTIA_HAVE_PARTY_pChar
CHAR *PARTY_pChar[PARTY_MAX];
#endif

#ifndef INOTIA_HAVE_PARTY_nSize
uint8_t PARTY_nSize;
#endif

#ifndef INOTIA_HAVE_PARTY_nMenuIndex
int8_t PARTY_nMenuIndex;
#endif

#ifndef INOTIA_HAVE_PARTY_nWipeoutX
int16_t PARTY_nWipeoutX;
#endif

#ifndef INOTIA_HAVE_PARTY_nWipeoutY
int16_t PARTY_nWipeoutY;
#endif

#ifndef INOTIA_HAVE_PARTY_Initialize
/* 0x001d3a54 size 36 */
void PARTY_Initialize(void)
{
    INOTIA_TODO("PARTY_Initialize");
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetMember
/* 0x001d3a78 size 32 */
CHAR *PARTY_GetMember(int nIndex)
{
    (void)nIndex;
    INOTIA_TODO("PARTY_GetMember");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetSize
/* 0x001d3a98 size 96 */
int PARTY_GetSize(void)
{
    INOTIA_TODO("PARTY_GetSize");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetMember
/* 0x001d3af8 size 52 */
int PARTY_SetMember(int nIndex, CHAR *pChar)
{
    (void)nIndex; (void)pChar;
    INOTIA_TODO("PARTY_SetMember");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_AddMember
/* 0x001d3b2c size 276 */
int PARTY_AddMember(int nIndex, CHAR *pChar)
{
    (void)nIndex; (void)pChar;
    INOTIA_TODO("PARTY_AddMember");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_Include
/* 0x001d3c40 size 296 */
int PARTY_Include(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("PARTY_Include");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_Exclude
/* 0x001d3d68 size 744 */
int PARTY_Exclude(CHAR *pChar, int bForce)
{
    (void)pChar; (void)bForce;
    INOTIA_TODO("PARTY_Exclude");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetActivePlayer
/* 0x001d4050 size 88 */
int PARTY_SetActivePlayer(int nIndex)
{
    (void)nIndex;
    INOTIA_TODO("PARTY_SetActivePlayer");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_IncludeEvent
/* 0x001d40a8 size 332 */
int PARTY_IncludeEvent(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("PARTY_IncludeEvent");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_ExcludeEvent
/* 0x001d41f4 size 8 */
int PARTY_ExcludeEvent(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("PARTY_ExcludeEvent");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_AddHPAsRate
/* 0x001d41fc size 396 */
void PARTY_AddHPAsRate(int nPercent, int nEffectID)
{
    (void)nPercent; (void)nEffectID;
    INOTIA_TODO("PARTY_AddHPAsRate");
}
#endif

#ifndef INOTIA_HAVE_PARTY_AddMPAsRate
/* 0x001d4388 size 396 */
void PARTY_AddMPAsRate(int nPercent, int nEffectID)
{
    (void)nPercent; (void)nEffectID;
    INOTIA_TODO("PARTY_AddMPAsRate");
}
#endif

#ifndef INOTIA_HAVE_PARTY_AddHPMPAsRate
/* 0x001d4514 size 332 */
int PARTY_AddHPMPAsRate(int nHPPercent, int nMPPercent, int nEffectID)
{
    (void)nHPPercent; (void)nMPPercent; (void)nEffectID;
    INOTIA_TODO("PARTY_AddHPMPAsRate");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_AddHPMP
/* 0x001d4660 size 552 */
int PARTY_AddHPMP(int nHP, int nMP, int nEffectID)
{
    (void)nHP; (void)nMP; (void)nEffectID;
    INOTIA_TODO("PARTY_AddHPMP");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_Swap
/* 0x001d4888 size 60 */
void PARTY_Swap(int nIndex1, int nIndex2)
{
    (void)nIndex1; (void)nIndex2;
    INOTIA_TODO("PARTY_Swap");
}
#endif

#ifndef INOTIA_HAVE_PARTY_IsVisible
/* 0x001d48c4 size 8 */
int PARTY_IsVisible(void)
{
    INOTIA_TODO("PARTY_IsVisible");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetDeadCount
/* 0x001d48cc size 88 */
int PARTY_GetDeadCount(void)
{
    INOTIA_TODO("PARTY_GetDeadCount");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetReviveCost
/* 0x001d4924 size 124 */
int PARTY_GetReviveCost(void)
{
    INOTIA_TODO("PARTY_GetReviveCost");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_IsWipeout
/* 0x001d49a0 size 100 */
int PARTY_IsWipeout(void)
{
    INOTIA_TODO("PARTY_IsWipeout");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetItemChance
/* 0x001d4a04 size 148 */
int PARTY_GetItemChance(void)
{
    INOTIA_TODO("PARTY_GetItemChance");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetPrevActivePlayer
/* 0x001d4a98 size 364 */
int PARTY_SetPrevActivePlayer(void)
{
    INOTIA_TODO("PARTY_SetPrevActivePlayer");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetNextActivePlayer
/* 0x001d4c90 size 368 */
int PARTY_SetNextActivePlayer(void)
{
    INOTIA_TODO("PARTY_SetNextActivePlayer");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetNextActivePlayerAnyway
/* 0x001d4e00 size 384 */
int PARTY_SetNextActivePlayerAnyway(void)
{
    INOTIA_TODO("PARTY_SetNextActivePlayerAnyway");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_FindMember
/* 0x001d4c04 size 140 */
CHAR *PARTY_FindMember(const CHAR *pChar, int *pnIndex)
{
    (void)pChar; (void)pnIndex;
    INOTIA_TODO("PARTY_FindMember");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetIndexAsMercenarySlot
/* 0x001d4f80 size 136 */
int PARTY_GetIndexAsMercenarySlot(int nSlot)
{
    (void)nSlot;
    INOTIA_TODO("PARTY_GetIndexAsMercenarySlot");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_Follow
/* 0x001d5008 size 204 */
void PARTY_Follow(void)
{
    INOTIA_TODO("PARTY_Follow");
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetNextMenuIndex
/* 0x001d50d4 size 140 */
void PARTY_SetNextMenuIndex(int nStep)
{
    (void)nStep;
    INOTIA_TODO("PARTY_SetNextMenuIndex");
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetDefaultMenuIndex
/* 0x001d5160 size 96 */
void PARTY_SetDefaultMenuIndex(void)
{
    INOTIA_TODO("PARTY_SetDefaultMenuIndex");
}
#endif

#ifndef INOTIA_HAVE_PARTY_SetMenuIndex
/* 0x001d51c0 size 40 */
void PARTY_SetMenuIndex(int nIndex)
{
    (void)nIndex;
    INOTIA_TODO("PARTY_SetMenuIndex");
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetMenuCharacter
/* 0x001d51e8 size 44 */
CHAR *PARTY_GetMenuCharacter(void)
{
    INOTIA_TODO("PARTY_GetMenuCharacter");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_PARTY_DrawNumber
/* 0x001d5214 size 124 */
void PARTY_DrawNumber(int x, int y, int nNumber)
{
    (void)x; (void)y; (void)nNumber;
    INOTIA_TODO("PARTY_DrawNumber");
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetRestCost
/* 0x001d5290 size 292 */
int PARTY_GetRestCost(void)
{
    INOTIA_TODO("PARTY_GetRestCost");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_MoveBack
/* 0x001d53b4 size 356 */
void PARTY_MoveBack(void)
{
    INOTIA_TODO("PARTY_MoveBack");
}
#endif

#ifndef INOTIA_HAVE_PARTY_DrawMember
/* 0x001d5518 size 820 */
void PARTY_DrawMember(int nMode, int x, int y)
{
    (void)nMode; (void)x; (void)y;
    INOTIA_TODO("PARTY_DrawMember");
}
#endif

#ifndef INOTIA_HAVE_PARTY_GetAlivePartySize
/* 0x001d584c size 152 */
int PARTY_GetAlivePartySize(void)
{
    INOTIA_TODO("PARTY_GetAlivePartySize");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PARTY_ApplyRest
/* 0x001d58e4 size 244 */
void PARTY_ApplyRest(void)
{
    INOTIA_TODO("PARTY_ApplyRest");
}
#endif

#ifndef INOTIA_HAVE_PARTY_IsCombatAll
/* 0x001d59d8 size 120 */
int PARTY_IsCombatAll(void)
{
    INOTIA_TODO("PARTY_IsCombatAll");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_GAMEINFO_nActiveSlot
uint8_t GAMEINFO_nActiveSlot;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectType
int16_t EVTSYSTEM_nObjectType;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectID
int16_t EVTSYSTEM_nObjectID;
#endif

#ifndef INOTIA_HAVE_UIPlayPorting_bDrawFlag
unsigned char UIPlayPorting_bDrawFlag;
#endif

#ifndef INOTIA_HAVE_SCROLLTEXT_Target
SCROLLTEXT SCROLLTEXT_Target;
#endif

#ifndef INOTIA_HAVE_MAP_bFocusMove
uint8_t MAP_bFocusMove;
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_CreateItem
/* 0x001ba11c size 1588 */
ITEM *ITEMSYSTEM_CreateItem(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_CreateItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_CreatePerfectItem
/* 0x001babcc size 236 */
ITEM *ITEMSYSTEM_CreatePerfectItem(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_CreatePerfectItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeMoney
/* 0x001bb37c size 44 */
ITEM *ITEMSYSTEM_MakeMoney(int64_t nMoney)
{
    (void)nMoney;
    INOTIA_TODO("ITEMSYSTEM_MakeMoney");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeItem
/* 0x001bb904 size 864 */
ITEM *ITEMSYSTEM_MakeItem(int nDropInfo, int nKind, int nLevel)
{
    (void)nDropInfo; (void)nKind; (void)nLevel;
    INOTIA_TODO("ITEMSYSTEM_MakeItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeEquip
/* 0x001bb44c size 200 */
ITEM *ITEMSYSTEM_MakeEquip(int nLevel, int nGrade, int nKind)
{
    (void)nLevel; (void)nGrade; (void)nKind;
    INOTIA_TODO("ITEMSYSTEM_MakeEquip");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeUnique
/* 0x001bc91c size 720 */
ITEM *ITEMSYSTEM_MakeUnique(int nLevel)
{
    (void)nLevel;
    INOTIA_TODO("ITEMSYSTEM_MakeUnique");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeEpic
/* 0x001bcc78 size 740 */
ITEM *ITEMSYSTEM_MakeEpic(int nLevel)
{
    (void)nLevel;
    INOTIA_TODO("ITEMSYSTEM_MakeEpic");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeFixedItem
/* 0x001bcf5c size 340 */
ITEM *ITEMSYSTEM_MakeFixedItem(int nMonsterID)
{
    (void)nMonsterID;
    INOTIA_TODO("ITEMSYSTEM_MakeFixedItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_MakeMonster
/* 0x001bbc64 size 328 */
CHAR *ITEMSYSTEM_MakeMonster(int nLevel)
{
    (void)nLevel;
    INOTIA_TODO("ITEMSYSTEM_MakeMonster");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_ApplySocket
/* 0x001bc268 size 392 */
void ITEMSYSTEM_ApplySocket(ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEMSYSTEM_ApplySocket");
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_FindInRecover
/* 0x001be34c size 132 */
int ITEMSYSTEM_FindInRecover(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_FindInRecover");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_FindInBuff
/* 0x001be3d0 size 132 */
int ITEMSYSTEM_FindInBuff(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_FindInBuff");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEMPOOL_Free
/* 0x001b9ed0 size 64 */
void ITEMPOOL_Free(ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEMPOOL_Free");
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetDamage
/* 0x001b7d1c size 716 */
int ITEM_GetDamage(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetMagicDamage
/* 0x001b8114 size 64 */
int ITEM_GetMagicDamage(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetMagicDamage");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetDefense
/* 0x001b8154 size 716 */
int ITEM_GetDefense(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetDefense");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetAttackFrame
/* 0x001b8420 size 236 */
int ITEM_GetAttackFrame(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetAttackFrame");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetOptionValue
/* 0x001b857c size 8 */
int ITEM_GetOptionValue(const ITEM *pItem, const ITEMOPT *pOption)
{
    (void)pItem; (void)pOption;
    INOTIA_TODO("ITEM_GetOptionValue");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetEquipLevel
/* 0x001b7b90 size 244 */
int ITEM_GetEquipLevel(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetEquipLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_IsRealBroken
/* 0x001b79ac size 180 */
int ITEM_IsRealBroken(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_IsRealBroken");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_IsRealEquip
/* 0x001b78f8 size 180 */
int ITEM_IsRealEquip(const ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_IsRealEquip");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INVEN_GetItemCount
/* 0x001b64ac size 292 */
int INVEN_GetItemCount(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("INVEN_GetItemCount");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INVEN_FindItem
/* 0x001b65d0 size 220 */
ITEM *INVEN_FindItem(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("INVEN_FindItem");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_INVEN_SaveItem
/* 0x001b5c50 size 316 */
int INVEN_SaveItem(ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("INVEN_SaveItem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INVEN_RemoveItem
/* 0x001b63f8 size 180 */
int INVEN_RemoveItem(ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("INVEN_RemoveItem");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INVEN_ConsumeItem
/* 0x001b67a8 size 312 */
void INVEN_ConsumeItem(ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("INVEN_ConsumeItem");
}
#endif

#ifndef INOTIA_HAVE_INVEN_RemoveItemData
/* 0x001b61b4 size 468 */
void INVEN_RemoveItemData(int nItemID, int nCount)
{
    (void)nItemID; (void)nCount;
    INOTIA_TODO("INVEN_RemoveItemData");
}
#endif

#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Add
/* 0x001c920c size 248 */
int MAPITEMSYSTEM_Add(ITEM *pItem, int x, int y)
{
    (void)pItem; (void)x; (void)y;
    INOTIA_TODO("MAPITEMSYSTEM_Add");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_MAPITEMSYSTEM_AddDrop
/* 0x001cab94 size 144 */
void MAPITEMSYSTEM_AddDrop(void *pUnused, int x, int y, int nItemX, int nItemY, int nAnimation, ITEM *pItem)
{
    (void)pUnused; (void)x; (void)y; (void)nItemX; (void)nItemY; (void)nAnimation; (void)pItem;
    INOTIA_TODO("MAPITEMSYSTEM_AddDrop");
}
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

#ifndef INOTIA_HAVE_GENSYSTEM_Add
/* 0x001b35dc size 348 */
int GENSYSTEM_Add(int nType, int nMonster, int x, int y, int nInterval)
{
    (void)nType; (void)nMonster; (void)x; (void)y; (void)nInterval;
    INOTIA_TODO("GENSYSTEM_Add");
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
    return 0;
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

#ifndef INOTIA_HAVE_QUESTSYSTEM_OnEvent
/* 0x001d8b20 size 2112 */
void QUESTSYSTEM_OnEvent(int nEvent, int nID, int nCount)
{
    (void)nEvent; (void)nID; (void)nCount;
    INOTIA_TODO("QUESTSYSTEM_OnEvent");
}
#endif

#ifndef INOTIA_HAVE_NPCBOX_Initialize
/* 0x001f2c3c size 64 */
void NPCBOX_Initialize(void)
{
    INOTIA_TODO("NPCBOX_Initialize");
}
#endif

#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_Create
/* 0x00180c50 size 380 */
void ACTTRANSSYSTEM_Create(void)
{
    INOTIA_TODO("ACTTRANSSYSTEM_Create");
}
#endif

#ifndef INOTIA_HAVE_ACTTRANSSYSTEM_Destroy
/* 0x00180dcc size 60 */
void ACTTRANSSYSTEM_Destroy(void)
{
    INOTIA_TODO("ACTTRANSSYSTEM_Destroy");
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

#ifndef INOTIA_HAVE_MAP_IsBlockingByPixel
/* 0x001c608c size 524 */
int MAP_IsBlockingByPixel(int nX, int nY)
{
    (void)nX; (void)nY;
    INOTIA_TODO("MAP_IsBlockingByPixel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_MAP_SetFocusMove
/* 0x001c5d14 size 308 */
void MAP_SetFocusMove(int nX, int nY, int nFrame)
{
    (void)nX; (void)nY; (void)nFrame;
    INOTIA_TODO("MAP_SetFocusMove");
}
#endif

#ifndef INOTIA_HAVE_UnlockAchievement
/* 0x0013a150 size 192 */
void UnlockAchievement(const char *szID)
{
    (void)szID;
    INOTIA_TODO("UnlockAchievement");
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
