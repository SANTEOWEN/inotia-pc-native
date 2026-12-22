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

#ifndef INOTIA_HAVE_CHAR_ResetAttributeFromCharState
/* 0x001979a0 size 264 */
void CHAR_ResetAttributeFromCharState(CHAR *pChar, int nCharState)
{
    (void)pChar; (void)nCharState;
    INOTIA_TODO("CHAR_ResetAttributeFromCharState");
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

#ifndef INOTIA_HAVE_CHAR_InitCoolTime
/* 0x00192a70 size 28 */
void CHAR_InitCoolTime(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_InitCoolTime");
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

#ifndef INOTIA_HAVE_CHAR_ActionAI
/* 0x00190a88 size 36 */
int CHAR_ActionAI(CHAR *pChar, ACT *pAct)
{
    (void)pChar; (void)pAct;
    INOTIA_TODO("CHAR_ActionAI");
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

#ifndef INOTIA_HAVE_CHAR_ProcessAIDying
/* 0x0019f990 size 292 */
void CHAR_ProcessAIDying(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("CHAR_ProcessAIDying");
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
void CHAR_ProcessAIOnCombat(CHAR *pChar, int bParam2)
{
    (void)pChar; (void)bParam2;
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

#ifndef INOTIA_HAVE_CHAR_AddEffect
/* 0x00196e1c size 68 */
void CHAR_AddEffect(CHAR *pCaster, CHAR *pChar, int nEffectID)
{
    (void)pCaster; (void)pChar; (void)nEffectID;
    INOTIA_TODO("CHAR_AddEffect");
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

#ifndef INOTIA_HAVE_GAMEINFO_nActiveSlot
uint8_t GAMEINFO_nActiveSlot;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectType
int16_t EVTSYSTEM_nObjectType;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nObjectID
int16_t EVTSYSTEM_nObjectID;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_nState
int EVTSYSTEM_nState;
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_pFocusChar
CHAR *EVTSYSTEM_pFocusChar;
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_pState
uint8_t *QUESTSYSTEM_pState;
#endif

#ifndef INOTIA_HAVE_UIPlayPorting_bDrawFlag
unsigned char UIPlayPorting_bDrawFlag;
#endif

#ifndef INOTIA_HAVE_SCROLLTEXT_Target
SCROLLTEXT SCROLLTEXT_Target;
#endif

#ifndef INOTIA_HAVE_t_barricadecheck
uint8_t t_barricadecheck;
#endif

#ifndef INOTIA_HAVE_t_barricadesaveinfo
uint8_t t_barricadesaveinfo;
#endif

#ifndef INOTIA_HAVE_t_levelupsaveinfo
uint8_t t_levelupsaveinfo;
#endif

#ifndef INOTIA_HAVE_tutorialdraw
uint8_t tutorialdraw;
#endif

#ifndef INOTIA_HAVE_tutorialstate
int64_t tutorialstate;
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

#ifndef INOTIA_HAVE_EVTSYSTEM_GetTalkEvent
/* 0x001abb14 size 592 */
int EVTSYSTEM_GetTalkEvent(int nNPCID)
{
    (void)nNPCID;
    INOTIA_TODO("EVTSYSTEM_GetTalkEvent");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_GetUseItemCompleteIndex
/* 0x001da0ac size 372 */
int QUESTSYSTEM_GetUseItemCompleteIndex(int nIndex, int nNPCID)
{
    (void)nIndex; (void)nNPCID;
    INOTIA_TODO("QUESTSYSTEM_GetUseItemCompleteIndex");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_NPCBOX_Initialize
/* 0x001f2c3c size 64 */
void NPCBOX_Initialize(void)
{
    INOTIA_TODO("NPCBOX_Initialize");
}
#endif

#ifndef INOTIA_HAVE_EVTSYSTEM_DoCheckLocationEvent
/* 0x001ab878 size 208 */
int EVTSYSTEM_DoCheckLocationEvent(int nWhen)
{
    (void)nWhen;
    INOTIA_TODO("EVTSYSTEM_DoCheckLocationEvent");
    return 0;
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
