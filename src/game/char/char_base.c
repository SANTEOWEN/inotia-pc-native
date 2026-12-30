/* char_base.c - CHAR: creation, the plain accessors, equipment slots, learned
 * actions and skill grades. */
#include "game/char/char.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/evade.h"
#include "game/char/bossparry.h"
#include "game/char/truesight.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/draw/effect.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"
#include "game/sys/math.h"
#include "game/sys/securevar.h"

/* ---- creation ---------------------------------------------------------------- */

/* 0x001a3994 size 492 */
void CHAR_Initialize(CHAR *pChar)
{
    EVADE_Reset(pChar); /* PORT */
    TRUESIGHT_Reset(pChar); /* PORT */
    BOSSPARRY_Reset(pChar); /* PORT */
    pChar->nLevel = 1;
    pChar->pActList = NULL;
    pChar->pAction = NULL;
    pChar->pTarget = NULL;
    pChar->pNextAction = NULL;
    pChar->pNextTarget = NULL;
    memset(pChar->pEquip, 0, sizeof pChar->pEquip);
    pChar->pBuffList = NULL;
    pChar->nLife = 0;
    pChar->nMana = 0;
    pChar->unk_10 = 0;
    pChar->pPath = NULL;
    pChar->nStateMask = 0;
    pChar->pEffectList = NULL;
    pChar->pStateList = NULL;
    pChar->bWaitCoord = 0;
    pChar->bOnWater = 0;
    pChar->nControl = CHAR_CONTROL_AI;
    CHAR_ResetAttrUpdatedAll(pChar);
    memset(pChar->aStatBase, 0, sizeof pChar->aStatBase);
    memset(pChar->aStatMain, 0, sizeof pChar->aStatMain);
    memset(pChar->aStatBonus, 0, sizeof pChar->aStatBonus);
    memset(pChar->aStatSub, 0, sizeof pChar->aStatSub);
    pChar->nCalculateStat |= 0x1f;
    pChar->nEventState = 0;
    pChar->nTeam = CHAR_TEAM_NEUTRAL;
    pChar->nDisplayType = CHAR_DISPLAY_UNKNOWN;
    pChar->nDisplayInfo = CHAR_DISPLAY_UNKNOWN;
    pChar->nNextExperience = 0;
    pChar->nExperience = 0;
    pChar->pDefaultAttack = NULL;
    pChar->nDirection = 0;
    pChar->nDirection3 = 0;
    pChar->nColorRate = -1;
    pChar->unk_2fb = 0;
    pChar->unk_316 = 0;
    pChar->nSkillPoint = 0;
    pChar->nStatusPoint = 0;
    pChar->nMapID = 0;
    memset(pChar->aShortcutType, 0, sizeof pChar->aShortcutType);
    memset(pChar->aShortcutID, 0, sizeof pChar->aShortcutID);
    pChar->nMercenarySlot = -1;
    pChar->unk_353 = -1;
    pChar->bActionPending = 0;
    pChar->nInfoState = 1;
    pChar->nActFrame = 0;
    CHAR_SetSkillUsage(pChar, 1);
    CHAR_SetAutoAttack(pChar, 0);
    pChar->nSkillOpen = 0;
    pChar->nDisplayFlags = (uint8_t)UTIL_SetBitValue(CHAR_DISPLAYFLAG_HELMET, 2, 4, -1);
    pChar->nAreaType = -1;
    pChar->nX = 0x800;
    pChar->nY = 0x800;
    pChar->pfnMoveEnd = NULL;
    memset(pChar->szName, 0, sizeof pChar->szName);
    pChar->nFlags = 0;
    pChar->unk_408 = 0xff;
    pChar->nAIWait = 0;
    pChar->pForcedTarget = NULL;
    pChar->nTownFlags = 0;
    memset(pChar->aSkillGrade, 0, sizeof pChar->aSkillGrade);
    SV_MainCharacterSet(pChar);
}

/* 0x001a3c3c size 100 */
void CHAR_Destroy(CHAR *pChar)
{
    MERCENARYGROUPSKILLSYSTEM_Remove();
    ACTPOOL_FreeList(pChar->pActList);
    pChar->pActList = NULL;
    if (pChar->pPath != NULL) {
        PATHPOOL_FreeList(pChar->pPath);
        pChar->pPath = NULL;
    }
    BUFFPOOL_FreeList(pChar->pBuffList);
    pChar->pBuffList = NULL;
    CHARSTATEPOOL_FreeList(pChar->pStateList);
    pChar->pStateList = NULL;
    EFFECTPOOL_FreeList(pChar->pEffectList);
    pChar->pEffectList = NULL;
    CHAR_RemoveEquipItemAll(pChar);
}

/* 0x001a3d5c size 180 */
void CHAR_SetDefaultInfo(CHAR *pChar)
{
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    CHAR_MakeDefaultAttack(pChar);
    CHAR_SetAreaType(pChar);
    CHAR_UpdateCostumePieceIndex(pChar);
    CHAR_UpdateTownAsMap(pChar);
}

/* 0x001a3e10 size 144 */
void CHAR_UpdateTownAsMap(CHAR *pChar)
{
    if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_COSTUME && MAP_nID >= 0 &&
        (MAPINFOBASE_GET(MAP_nID)->nFlags & 0x40)) {
        pChar->nTownFlags |= CHAR_TOWNFLAG_TOWN;
    } else {
        pChar->nTownFlags &= (uint8_t)~CHAR_TOWNFLAG_TOWN;
    }
}

/* 0x00185704 size 80 */
void CHAR_SetSituation(CHAR *pChar, int nState)
{
    if (pChar == NULL) {
        return;
    }
    pChar->nState = (uint8_t)nState;
    pChar->nStateFrame = 0;
    if (nState == CHAR_STATE_DYING && CHAR_IsNormalDying(pChar) && pChar->nMercenarySlot < 0) {
        EFFECTSYSTEM_AddEffectEx(0xa1, pChar->nX, pChar->nY, 0, 0);
    }
}

/* 0x00185754 size 40 : the first three monsters are chests and the like */
int CHAR_IsNormalDying(CHAR *pChar)
{
    return pChar->nType != CHAR_TYPE_MONSTER || pChar->nID >= 3;
}

/* ---- accessors ----------------------------------------------------------------- */

/* 0x00185850 size 8 */
int CHAR_GetSkillPoint(const CHAR *pChar)
{
    return pChar->nSkillPoint;
}

/* 0x00185858 size 8 */
void CHAR_SetSkillPoint(CHAR *pChar, int nPoint)
{
    pChar->nSkillPoint = (uint8_t)nPoint;
}

/* 0x00185860 size 8 */
int CHAR_GetStatusPoint(const CHAR *pChar)
{
    return pChar->nStatusPoint;
}

/* 0x00185868 size 8 */
void CHAR_SetStatusPoint(CHAR *pChar, int nPoint)
{
    pChar->nStatusPoint = (uint16_t)nPoint;
}

/* 0x00185870 size 188 */
const char *CHAR_GetName(const CHAR *pChar)
{
    int nText;

    if (NAMEHIDESYSTEM_Find(pChar->nType, pChar->nID) >= 0) {
        nText = SYMBOLBASE_GET(0x59)->nText;
    } else if (pChar->nType == CHAR_TYPE_PLAYER) {
        nText = SYMBOLBASE_GET(0x82)->nText;
    } else if (pChar->nType == CHAR_TYPE_MONSTER) {
        nText = MONDATABASE_GET(pChar->nID)->nNameText;
    } else if (pChar->nType == CHAR_TYPE_NPC) {
        nText = NPCINFOBASE_GET(pChar->nID)->nNameText;
    } else {
        return NULL;
    }
    return MEMORYTEXT_GetText(nText);
}

/* 0x0018592c size 128 : an empty name clears the caller's buffer, which has to
 * have room for CHAR_NAME_SIZE bytes */
void CHAR_SetName(CHAR *pChar, char *szName)
{
    if (pChar->nType == CHAR_TYPE_PLAYER) {
        strncpy(CHARSYSTEM_pHeroName, szName, CHAR_NAME_SIZE - 1);
        CHARSYSTEM_pHeroName[CHAR_NAME_SIZE - 1] = '\0';
    }
    if (szName[0] == '\0') {
        memset(szName, 0, CHAR_NAME_SIZE);
    } else if (strcmp(szName, pChar->szName) != 0) {
        strncpy(pChar->szName, szName, CHAR_NAME_SIZE - 1);
    }
}

/* 0x001859ac size 8 */
int CHAR_GetMap(const CHAR *pChar)
{
    return pChar->nMapID;
}

/* 0x001859b4 size 8 */
void CHAR_SetMap(CHAR *pChar, int nMapID)
{
    pChar->nMapID = (uint16_t)nMapID;
}

/* 0x001859bc size 28 */
int CHAR_GetShortcutType(const CHAR *pChar, int nIndex)
{
    return nIndex >= 0 && nIndex < CHAR_SHORTCUT_COUNT ? pChar->aShortcutType[nIndex] : 0;
}

/* 0x001859d8 size 20 */
void CHAR_SetShortcutType(CHAR *pChar, int nIndex, int nType)
{
    if (nIndex >= 0 && nIndex < CHAR_SHORTCUT_COUNT) {
        pChar->aShortcutType[nIndex] = (uint8_t)nType;
    }
}

/* 0x001859ec size 28 */
int CHAR_GetShortcutID(const CHAR *pChar, int nIndex)
{
    return nIndex >= 0 && nIndex < CHAR_SHORTCUT_COUNT ? pChar->aShortcutID[nIndex] : 0;
}

/* 0x00185a08 size 20 */
void CHAR_SetShortcutID(CHAR *pChar, int nIndex, int nID)
{
    if (nIndex >= 0 && nIndex < CHAR_SHORTCUT_COUNT) {
        pChar->aShortcutID[nIndex] = (uint16_t)nID;
    }
}

/* 0x001a01b8 size 244 */
int CHAR_AddShortcut(CHAR *pChar, int nType, int nID)
{
    if (PLAYER_pActivePlayer == pChar) {
        return PLAYER_AddShortcut(pChar, nType, nID);
    }
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        if (pChar->aShortcutType[i] == CHAR_SHORTCUT_NONE) {
            CHAR_SetShortcutType(pChar, i, nType);
            CHAR_SetShortcutID(pChar, i, nID);
            return 1;
        }
    }
    return 0;
}

/* 0x001a3930 size 16 */
int CHAR_IsSkillOpen(const CHAR *pChar, int nIndex)
{
    return pChar->nSkillOpen >> nIndex & 1;
}

/* 0x001a3940 size 24 */
void CHAR_SetSkillOpenOn(CHAR *pChar, int nIndex)
{
    pChar->nSkillOpen |= (uint16_t)(1 << nIndex);
}

/* 0x001a3958 size 24 */
void CHAR_SetSkillOpenOff(CHAR *pChar, int nIndex)
{
    pChar->nSkillOpen &= (uint16_t)~(1 << nIndex);
}

/* 0x001a3970 size 16 */
int CHAR_IsSkillOpenAll(const CHAR *pChar)
{
    return pChar->nSkillOpen == 0xffff;
}

/* 0x001a3980 size 12 */
void CHAR_OpenAllSkill(CHAR *pChar)
{
    pChar->nSkillOpen = 0xffff;
}

/* 0x001a398c size 8 */
void CHAR_CloseAllSkill(CHAR *pChar)
{
    pChar->nSkillOpen = 0;
}

/* 0x001903a4 size 16 */
int CHAR_GetSkillUsage(const CHAR *pChar)
{
    return UTIL_GetBitValue(pChar->ai.nUsage, 3, 0);
}

/* 0x001a38c8 size 52 */
void CHAR_SetSkillUsage(CHAR *pChar, int nUsage)
{
    pChar->ai.nUsage = (uint8_t)UTIL_SetBitValue(pChar->ai.nUsage, 3, 0, nUsage);
}

/* 0x00190aac size 16 */
int CHAR_GetAutoAttack(const CHAR *pChar)
{
    return UTIL_GetBitValue(pChar->ai.nUsage, 7, 4);
}

/* 0x001a38fc size 52 */
void CHAR_SetAutoAttack(CHAR *pChar, int nAutoAttack)
{
    pChar->ai.nUsage = (uint8_t)UTIL_SetBitValue(pChar->ai.nUsage, 7, 4, nAutoAttack);
}

/* The byte of aSkillGrade that belongs to an act, -1 no skill of a class
 * (name invented) */
static int CHAR_GetSkillSlot(int nActID)
{
    int nTrain = ACTDATABASE_GET(nActID)->nSkillTrain;

    return nTrain >= 0 ? SKILLTRAINBASE_GET(nTrain)->nSlot : -1;
}

/* 0x001a3ea0 size 172 */
int CHAR_GetActGrade(CHAR *pChar, int nActID)
{
    int nSlot = CHAR_GetSkillSlot(nActID);

    if (nSlot < 0) {
        return 0;
    }
    CHAR_CheckSecure(pChar);
    return UTIL_GetBitValue(pChar->aSkillGrade[nSlot], 7, 5);
}

/* 0x001a3f4c size 348 */
int CHAR_SetActGrade(CHAR *pChar, int nActID, int nGrade)
{
    int nSlot = CHAR_GetSkillSlot(nActID);

    if (nSlot < 0) {
        return 0;
    }
    CHAR_CheckSecure(pChar);
    pChar->aSkillGrade[nSlot] = (uint8_t)UTIL_SetBitValue(pChar->aSkillGrade[nSlot], 7, 5, nGrade);
    SV_MainCharacterSet(pChar);
    return CHAR_GetActGrade(pChar, nActID);
}

/* 0x001a40a8 size 172 */
int CHAR_GetActMaxLevel(CHAR *pChar, int nActID)
{
    int nSlot = CHAR_GetSkillSlot(nActID);
    int nLevel;

    if (nSlot < 0) {
        return 0;
    }
    CHAR_CheckSecure(pChar);
    nLevel = UTIL_GetBitValue(pChar->aSkillGrade[nSlot], 4, 1);
    /* PORT: a skill that is open goes to the end of its table, 8. Mercenaries are made, and
     * saved, with 4 or 3 and got further with skill books only. */
    return nLevel > 0 ? MATH_Max(nLevel, SKILLTRAINBASE_GET(ACTDATABASE_GET(nActID)->nSkillTrain)->nMaxLevel) : 0;
}

/* 0x001a4154 size 348 */
int CHAR_SetActMaxLevel(CHAR *pChar, int nActID, int nLevel)
{
    int nSlot = CHAR_GetSkillSlot(nActID);

    if (nSlot < 0) {
        return 0;
    }
    CHAR_CheckSecure(pChar);
    pChar->aSkillGrade[nSlot] = (uint8_t)UTIL_SetBitValue(pChar->aSkillGrade[nSlot], 4, 1, nLevel);
    SV_MainCharacterSet(pChar);
    return CHAR_GetActMaxLevel(pChar, nActID);
}

/* 0x001a42b0 size 24 */
void CHAR_InitAIRepeatCount(CHAR *pChar)
{
    memset(pChar->ai.aRepeat, 0, sizeof pChar->ai.aRepeat);
}

/* 0x001a42c8 size 28 */
void CHAR_AddAIRepeatCount(CHAR *pChar, int nIndex)
{
    if (nIndex >= 0 && nIndex < MONSTERAI_SKILL_COUNT) {
        pChar->ai.aRepeat[nIndex]++;
    }
}

/* 0x001a42e4 size 28 */
int CHAR_GetAIRepeatCount(const CHAR *pChar, int nIndex)
{
    return nIndex >= 0 && nIndex < MONSTERAI_SKILL_COUNT ? pChar->ai.aRepeat[nIndex] : -1;
}

/* 0x001a4300 size 32 : hurts everybody of that type */
void CHAR_SetLifeValueForTest(CHAR *pChar, int nType, int nLife)
{
    if (pChar->nType == nType && pChar->nLife > nLife) {
        pChar->nLife = nLife;
    }
}

/* ---- who is it ------------------------------------------------------------------- */

/* 0x00197f6c size 32 : the original lets nSlotCount pass */
int CHAR_IsMercenary(const CHAR *pChar)
{
    return pChar->nMercenarySlot >= 0 && pChar->nMercenarySlot < MERCENARYSYSTEM_nSlotCount;
}

/* 0x0018bbc4 size 108 */
int CHAR_GetPartyIndex(const CHAR *pChar)
{
    if (pChar != NULL) {
        for (int i = 0; i < PARTY_MAX; i++) {
            if (PARTY_GetMember(i) == pChar) {
                return i;
            }
        }
    }
    return -1;
}

/* 0x001a202c size 180 */
int CHAR_IsInPartyGroup(CHAR *pChar)
{
    return CHAR_GetPartyIndex(pChar) >= 0 || CHAR_GetPartyIndex(CHAR_FindSummoner(pChar)) >= 0;
}

/* 0x001912e8 size 88 */
int CHAR_IsActivePlayerGroup(CHAR *pChar)
{
    return PLAYER_pActivePlayer == pChar || ((pChar->nStateMask >> CHARSTATE_SUMMONED & 1) &&
                                             CHAR_FindSummoner(pChar) == PLAYER_pActivePlayer);
}

/* 0x001a19fc size 84 : one of the story */
int CHAR_IsSpecialNPC(const CHAR *pChar)
{
    return pChar->nType == CHAR_TYPE_NPC && (NPCINFOBASE_GET(pChar->nID)->nFlags & 4) != 0;
}

/* 0x00187118 size 8 */
int CHAR_IsSiegeBase(const CHAR *pChar)
{
    (void)pChar;
    return 0;
}

/* 0x00187120 size 8 */
int CHAR_IsSiegeGateKeeper(const CHAR *pChar)
{
    (void)pChar;
    return 0;
}

/* 0x00186d2c size 44 */
CHAR *CHAR_FindSummoner(CHAR *pChar)
{
    CHARSTATE *pState = CHAR_FindCharState(pChar, CHARSTATE_SUMMONED);

    return pState != NULL ? pState->pCaster : NULL;
}

/* 0x00196e60 size 56 : looks only if the summoned bit is clear, so it finds
 * nobody; as in the original */
CHAR *CHAR_GetSummoner(CHAR *pChar)
{
    if (pChar == NULL || (pChar->nStateMask >> CHARSTATE_SUMMONED & 1)) {
        return NULL;
    }
    return CHAR_FindSummoner(pChar);
}

/* 0x0018bc50 size 48 */
int CHAR_GetInfoState(CHAR *pChar)
{
    if (pChar->nInfoState == 0) {
        CHAR_UpdateInfoState(pChar);
    }
    return pChar->nInfoState;
}

/* 0x001a3778 size 20 */
void CHAR_SetInfoState(CHAR *pChar, int nInfoState)
{
    if (pChar->nInfoState < nInfoState) {
        pChar->nInfoState = (uint8_t)nInfoState;
    }
}

/* 0x001a378c size 284 */
void CHAR_UpdateInfoState(CHAR *pChar)
{
    int bTalk;

    if (pChar == NULL) {
        return;
    }
    pChar->nInfoState = 1;
    if (pChar->nType == CHAR_TYPE_NPC) {
        for (int i = 0; i < QUESTINFOBASE_nRecordCount; i++) {
            if (QUESTSYSTEM_pState[i] != 3) {
                int nInfoState = CHARSYSTEM_GetInfoStateFromQuest(pChar->nID, i);

                CHAR_SetInfoState(pChar, nInfoState);
                if (nInfoState == 5) {
                    return;
                }
            }
        }
    }
    bTalk = EVTSYSTEM_GetTalkEvent(pChar->nID) >= 0;
    for (int i = 0; !bTalk && i < QUESTSYSTEM_nCount; i++) {
        bTalk = QUESTSYSTEM_GetUseItemCompleteIndex(i, pChar->nID) >= 0;
    }
    if (bTalk) {
        CHAR_SetInfoState(pChar, 4);
    }
}

/* 0x001a38a8 size 32 */
int CHAR_GetInfoStateFromQuest(CHAR *pChar, int nQuestID)
{
    if (pChar == NULL || pChar->nType != CHAR_TYPE_NPC) {
        return 1;
    }
    return CHARSYSTEM_GetInfoStateFromQuest(pChar->nID, nQuestID);
}

/* ---- equipment ---------------------------------------------------------------------- */

/* 0x001856d8 size 44 */
ITEM *CHAR_GetEquipItem(const CHAR *pChar, int nSlot)
{
    if (pChar == NULL || nSlot < 0 || nSlot >= CHAR_EQUIP_COUNT || pChar->nType < CHAR_TYPE_PLAYER ||
        pChar->nType > CHAR_TYPE_NPC) {
        return NULL;
    }
    return pChar->pEquip[nSlot];
}

/* 0x001a0c6c size 24 */
void CHAR_SetEquipItem(CHAR *pChar, int nSlot, ITEM *pItem)
{
    pChar->pEquip[nSlot] = pItem;
    CHAR_InitializeFromEquip(pChar, pItem, nSlot);
}

/* 0x001a0c84 size 52 */
void CHAR_ResetEquipItem(CHAR *pChar, int nSlot)
{
    ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);

    if (pItem != NULL) {
        pChar->pEquip[nSlot] = NULL;
        CHAR_InitializeFromEquip(pChar, pItem, nSlot);
    }
}

/* 0x001a3b80 size 188 */
void CHAR_RemoveEquipItemAll(CHAR *pChar)
{
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        if (pChar->pEquip[i] != NULL) {
            ITEMPOOL_Free(pChar->pEquip[i]);
            pChar->pEquip[i] = NULL;
        }
    }
}

/* 0x001a0658 size 108 : characters of the story keep what they wear */
int CHAR_CanChangeEquip(CHAR *pChar)
{
    return pChar != NULL && pChar->nMercenarySlot >= 0 && !CHAR_IsSpecialNPC(pChar);
}

/* 0x001a05a0 size 184 */
int CHAR_CanUnequipItem(CHAR *pChar, ITEM *pItem)
{
    return pItem != NULL && CHAR_CanChangeEquip(pChar) &&
           !(ITEM_GetData(pItem)->nClassMask & ITEMDATA_NOCHANGE);
}

/* 0x001a06c4 size 332 */
int CHAR_CanEquipItem(CHAR *pChar, ITEM *pItem)
{
    if (pChar == NULL || pItem == NULL || !ITEM_IsRealEquip(pItem) || !CHAR_CanUnequipItem(pChar, pItem) ||
        ITEM_GetEquipLevel(pItem) > pChar->nLevel) {
        return 0;
    }
    return ITEM_GetClass(pItem)->nClassMask >> pChar->nClass & 1;
}

/* 0x001a0810 size 604 */
int CHAR_FindEquipSlot(CHAR *pChar, ITEM *pItem)
{
    if (!CHAR_CanEquipItem(pChar, pItem)) {
        return -1;
    }
    /* those two may hold a second weapon */
    if ((pChar->nClass == CHAR_CLASS_ASSASSIN || pChar->nClass == CHAR_CLASS_WARRIOR) &&
        (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_ONEHANDED)) {
        ITEM *pWeapon = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);

        if (pWeapon != NULL) {
            if (ITEM_GetClass(pWeapon)->nFlags & ITEMCLASS_TWOHANDED) {
                return CHAR_CanUnequipItem(pChar, pWeapon) ? CHAR_EQUIP_WEAPON : -1;
            }
            if (CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND) == NULL) {
                return CHAR_EQUIP_OFFHAND;
            }
            if (!CHAR_CanUnequipItem(pChar, pWeapon)) {
                return -1;
            }
        }
    }
    return ITEM_GetClass(pItem)->nEquipSlot;
}

/* 0x001a0a6c size 512 */
int CHAR_FindSlotInEquip(CHAR *pChar, ITEM *pItem)
{
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        if (CHAR_GetEquipItem(pChar, i) == pItem) {
            return i;
        }
    }
    return -1;
}

/* 0x001a1bc0 size 276 : in both of them */
int CHAR_HaveWeaponInHands(CHAR *pChar)
{
    const ITEM *pRight = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);
    const ITEM *pLeft = CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND);

    return pRight != NULL && pLeft != NULL && (ITEM_GetClass(pRight)->nFlags & ITEMCLASS_WEAPON) &&
           (ITEM_GetClass(pLeft)->nFlags & ITEMCLASS_WEAPON);
}

/* ---- learned actions ------------------------------------------------------------------ */

/* 0x0018de1c size 32 */
ACT *CHAR_FindActionForce(CHAR *pChar, int nActID)
{
    ACT *pAct = pChar->pActList;

    while (pAct != NULL && pAct->nID != nActID) {
        pAct = pAct->pNext;
    }
    return pAct;
}

/* 0x001887e8 size 156 */
ACT *CHAR_FindAction(CHAR *pChar, int nActID)
{
    return CHAR_FindActionForce(pChar, CHAR_GetTownActID(pChar, nActID));
}

/* 0x0018cb50 size 312 */
ACT *CHAR_FindActionSure(CHAR *pChar, int nActID)
{
    ACT *pAct = CHAR_FindAction(pChar, nActID);

    if (pAct == NULL && CHAR_LearnAction(pChar, nActID, 1) != NULL) {
        pAct = CHAR_FindAction(pChar, nActID);
    }
    return pAct;
}

/* 0x00188884 size 212 */
ACT *CHAR_LearnAction(CHAR *pChar, int nActID, int nLevel)
{
    ACT *pAct;

    if (pChar == NULL || nActID < 0 || nActID >= ACTDATABASE_nRecordCount) {
        return NULL;
    }
    pAct = CHAR_FindActionForce(pChar, nActID);
    if (pAct == NULL) {
        return CHAR_LearnActionDirect(pChar, nActID, nLevel);
    }
    if (pAct->nLevel != nLevel) {
        pAct->nLevel = (uint8_t)nLevel;
        CHAR_InitializeFromSkill(pChar, nActID);
    }
    return pAct;
}

/* 0x001a02ac size 116 */
ACT *CHAR_LearnActionDirect(CHAR *pChar, int nActID, int nLevel)
{
    ACT *pAct = ACTPOOL_Allocate();

    if (pAct == NULL) {
        return NULL;
    }
    pAct->nID = (uint16_t)nActID;
    pAct->nLevel = (uint8_t)nLevel;
    if (!CHAR_AddAction(pChar, pAct)) {
        ACTPOOL_Free(pAct);
        return NULL;
    }
    CHAR_InitializeFromSkill(pChar, nActID);
    return pAct;
}

/* 0x001a0320 size 640 : the skills of a monster. nSheet is not used. */
int CHAR_LearnMonSkillSheet(CHAR *pChar, int nSheet, int nLevel)
{
    const MONDATABASE_Record *pData = MONDATABASE_GET(pChar->nID);

    (void)nSheet;
    pChar->bSkillSheet = 0;
    for (int i = 0; i < pData->nMonSkillCount; i++) {
        int nActID = MONSKILLBASE_GET(pData->nMonSkillStart + i)->nActID;
        ACT *pAct = CHAR_FindAction(pChar, nActID);

        if (pAct != NULL) {
            if (pAct->nLevel != nLevel) {
                pAct->nLevel = (uint8_t)nLevel;
                CHAR_InitializeFromSkill(pChar, nActID);
            }
        } else {
            pAct = CHAR_LearnActionDirect(pChar, nActID, nLevel);
            CHAR_UpdateActionInfo(pChar, pAct);
        }
    }
    return pData->nMonSkillCount > 0;
}

/* 0x0019ff70 size 584 */
int CHAR_AddAction(CHAR *pChar, ACT *pAct)
{
    int nFlags;

    if (pChar == NULL || pAct == NULL) {
        return 0;
    }
    nFlags = ACTDATABASE_GET(pAct->nID)->nFlags;
    if (!(nFlags & ACT_FLAG_PASSIVE)) {
        CHAR_UpdateActionInfo(pChar, pAct);
    }
    ACTPOOL_AddTail(&pChar->pActList, pAct);
    if ((nFlags & ACT_FLAG_SKILL) && !(nFlags & ACT_FLAG_PASSIVE)) {
        CHAR_AddShortcut(pChar, CHAR_SHORTCUT_ACT, pAct->nID);
    }
    return 1;
}

/* 0x0018871c size 204 : which animation shows the action */
int CHAR_UpdateActionInfo(CHAR *pChar, ACT *pAct)
{
    const ANIMATIONDEFINEBASE_Record *pDefine;
    const SNAANI *pAnimation;
    int nDefine;

    if (pChar == NULL || pAct == NULL) {
        return 0;
    }
    pAct->nAnimation = -1;
    nDefine = CHAR_FindAnimationDefine(pChar, pAct->nID);
    if (nDefine < 0) {
        return 0;
    }
    pDefine = ANIMATIONDEFINEBASE_GET(nDefine);
    pAnimation = SNASYS_GetAnimation(pDefine->nSprite, pDefine->nAnimation);
    if (pAnimation == NULL) {
        return 0;
    }
    pAct->nAnimation = (int16_t)nDefine;
    pAct->nFrameCount = *(const uint8_t *)pAnimation;
    return 1;
}

/* 0x00188ce0 size 204 */
void CHAR_UpdateActionInfoAll(CHAR *pChar)
{
    for (ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        CHAR_UpdateActionInfo(pChar, pAct);
    }
}

/* Any of the CONDITIONBASE rows of the mask holds (name invented) */
static int CHAR_CheckConditionMask(CHAR *pChar, unsigned nMask)
{
    if (nMask == 0) {
        return 1;
    }
    for (int i = 0; nMask >> i != 0; i++) {
        if ((nMask >> i & 1) && CHAR_CheckCondition(pChar, i)) {
            return 1;
        }
    }
    return 0;
}

/* 0x001a2db8 size 496 : ANIMATIONDEFINEBASE row, -1 none */
int CHAR_FindAnimationDefine(CHAR *pChar, int nActID)
{
    int nType = CHAR_GetAnimationType(pChar);
    const ANIMATIONTYPEBASE_Record *pType;

    if (nType < 0 || nType >= ANIMATIONTYPEBASE_nRecordCount) {
        return -1;
    }
    pType = ANIMATIONTYPEBASE_GET(nType);
    for (int i = pType->nDefineStart; i < pType->nDefineStart + pType->nDefineCount; i++) {
        const ANIMATIONDEFINEBASE_Record *pDefine = ANIMATIONDEFINEBASE_GET(i);

        if (pDefine->nAction == nActID && CHAR_CheckConditionMask(pChar, pDefine->nMask) &&
            CHAR_CheckConditionMask(pChar, pDefine->nAlt)) {
            return i;
        }
    }
    return -1;
}

/* 0x001883d8 size 836 */
int CHAR_MakeDefaultAttack(CHAR *pChar)
{
    int nDisplayType = CHAR_GetDisplayType(pChar);
    int nActID = 5;
    int nItemClass;

    if (nDisplayType == CHAR_DISPLAY_AREA || nDisplayType == CHAR_DISPLAY_ONEVIEW) {
        pChar->pDefaultAttack = NULL;
        return 0;
    }
    if (pChar->nType == CHAR_TYPE_MONSTER && MONDATABASE_GET(pChar->nID)->nDefaultAct >= 0) {
        nActID = MONDATABASE_GET(pChar->nID)->nDefaultAct;
    }
    nItemClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON);
    if (nItemClass < 0) {
        nItemClass = CHAR_GetCostumeItemClass(pChar, CHAR_EQUIP_WEAPON);
    }
    if (nItemClass >= 0) {
        const ITEMCLASSBASE_Record *pClass = ITEMCLASSBASE_GET(nItemClass);

        if (pClass->nFlags & ITEMCLASS_WEAPON) {
            nActID = pClass->nDefaultAct >= 0 ? pClass->nDefaultAct : 5;
        }
    }
    if (pChar->pDefaultAttack == NULL) {
        pChar->pDefaultAttack = CHAR_FindActionSure(pChar, nActID);
        return pChar->pDefaultAttack != NULL;
    }
    if (pChar->pDefaultAttack->nID != nActID) {
        pChar->pDefaultAttack->nID = (uint16_t)nActID;
        CHAR_UpdateActionInfo(pChar, pChar->pDefaultAttack);
    }
    return 1;
}

/* 0x00188178 size 8 */
ACT *CHAR_GetDefaultAttack(const CHAR *pChar)
{
    return pChar->pDefaultAttack;
}

/* 0x0018811c size 92 */
int CHAR_IsDefaultAttack(CHAR *pChar, ACT *pAct)
{
    return pAct != NULL &&
           (pChar->pDefaultAttack == pAct || (ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_ATTACK));
}

/* 0x0018806c size 176 */
int CHAR_IsDoubleAttackOn(CHAR *pChar)
{
    const ITEM *pLeft = CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND);

    return (pChar->nClass == CHAR_CLASS_ASSASSIN || pChar->nClass == CHAR_CLASS_WARRIOR) && pLeft != NULL &&
           (ITEM_GetClass(pLeft)->nFlags & ITEMCLASS_WEAPON);
}

/* 0x001a2c90 size 296 : unlearns all skills */
void CHAR_InitializeSkill(CHAR *pChar)
{
    ACT *pPrev = NULL;
    ACT *pAct;

    if (pChar == NULL) {
        return;
    }
    pAct = pChar->pActList;
    while (pAct != NULL) {
        if (ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) {
            pAct = ACTLIST_RemoveNode(&pChar->pActList, pPrev, pAct);
        } else {
            pPrev = pAct;
            pAct = pAct->pNext;
        }
    }
    pChar->nSkillPoint = pChar->nLevel;
    if (PLAYER_pMainPlayer == pChar) {
        SV_TSkillPointSet(pChar->nSkillPoint);
    }
    PLAYER_RemoveShortcutType(pChar, CHAR_SHORTCUT_ACT);
    CHAR_ResetAttrUpdatedAll(pChar);
}

/* 0x001a30ac size 184 */
int CHAR_GetNeededLevelForSkill(CHAR *pChar, int nActID, int nActLevel)
{
    int nTrain = ACTDATABASE_GET(nActID)->nLevelStep;

    (void)pChar;
    if (nTrain < 0) {
        return 0;
    }
    return (nActLevel - 1) * SKILLTRAINBASE_GET(nTrain)->nLevelStep + SKILLTRAINBASE_GET(nTrain)->nNeedLevel;
}

/* 0x001a3164 size 192 */
int64_t CHAR_GetActionCoolTime(CHAR *pChar, ACT *pAct)
{
    return (int64_t)(ACTDATABASE_GET(pAct->nID)->nCoolTime * 15 / 10) *
           CHAR_GetAttr(pChar, CHAR_ATTR_COOLTIME_RATE) / 1000;
}

/* 0x001a3224 size 144 : no skill needs longer than nSecond seconds from now */
void CHAR_SetActionCoolTimeAll(CHAR *pChar, int nSecond)
{
    uint64_t nTime = (uint64_t)(g_nGlobalCoolTimeCount + nSecond * 10);

    for (ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        if ((ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) && pAct->nNextTime > nTime) {
            pAct->nNextTime = nTime;
        }
    }
}

/* ---- effects ------------------------------------------------------------------------------ */

/* 0x001a1f70 size 104 */
void CHAR_RemoveEffect(CHAR *pChar, int nEffectID)
{
    EFFECT *pPrev = NULL;
    EFFECT *pEffect = pChar->pEffectList;

    while (pEffect != NULL) {
        if (pEffect->nEffectID == nEffectID) {
            pEffect = EFFECTLIST_RemoveNode(&pChar->pEffectList, pPrev, pEffect);
        } else {
            pPrev = pEffect;
            pEffect = pEffect->pNext;
        }
    }
}

/* 0x001a1fd8 size 64 */
int CHAR_RemoveEffectAll(CHAR *pChar)
{
    if (pChar->nState == CHAR_STATE_FREE) {
        return 0;
    }
    EFFECTPOOL_FreeList(pChar->pEffectList);
    pChar->pEffectList = NULL;
    return 1;
}

/* 0x001896bc size 620 : an effect that stays with pTarget */
int CHAR_AddActEffect(CHAR *pChar, CHAR *pTarget, int nEffectID)
{
    const EFFECTINFOBASE_Record *pInfo;
    EFFECT *pEffect;
    EFFECT **ppList = &EFFECTSYSTEM_pTopList;
    int nFrameCount;

    if (pChar == NULL || nEffectID < 0 || nEffectID >= EFFECTINFOBASE_nRecordCount) {
        return 0;
    }
    pInfo = EFFECTINFOBASE_GET(nEffectID);
    if ((pInfo->nFlags & 4) && !CHAR_IsActivePlayerGroup(pChar)) {
        return 0;
    }
    if (pInfo->nAnimation < 0) {
        return 0;
    }
    nFrameCount = SNASYS_GetFrameSize(pInfo->nSprite, pInfo->nAnimation);
    if (nFrameCount <= 0) {
        return 0;
    }
    pEffect = EFFECTPOOL_Allocate();
    if (pEffect == NULL) {
        return 0;
    }
    pEffect->nPack = pInfo->nSprite;
    pEffect->nEffectID = (int16_t)nEffectID;
    pEffect->nAnimation = pInfo->nAnimation;
    pEffect->nFrame = 0;
    pEffect->nFrameCount = (int8_t)nFrameCount;
    if (pInfo->nFlags & 0x20) { /* in the middle of the screen */
        pEffect->nX = (int16_t)(MAP_nDisplayBTX * 16 + (GRP_nScreenWidth >> 1) - MAP_nDisplayBX);
        pEffect->nY = (int16_t)(MAP_nDisplayBTY * 16 + (GRP_nScreenHeight >> 1) - MAP_nDisplayBY);
    } else {
        pEffect->nX = pTarget->nX;
        pEffect->nY = pTarget->nY;
    }
    if (pInfo->nLayer == EFFECT_LAYER_GROUND) {
        ppList = &EFFECTSYSTEM_pGroundList;
    } else if (pInfo->nLayer != EFFECT_LAYER_TOP && pTarget->nState != CHAR_STATE_DYING &&
               pTarget->nState != CHAR_STATE_DEAD && pTarget->nLife > 0) {
        ppList = &pTarget->pEffectList;
    }
    EFFECTLIST_AddHead(ppList, pEffect);
    return 1;
}
