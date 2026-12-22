/* mercenary.c - MERCENARYSYSTEM and MERCENARYGROUPSKILLSYSTEM (see
 * mercenary.h). */
#include "game/char/mercenary.h"

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"

MERCENARYSLOT *MERCENARYSYSTEM_pSlotList;
int8_t         MERCENARYSYSTEM_nSlotCount;
uint64_t       MERCENARYGROUPSKILL_ui32LearnBits;

/* 0x001cb228 size 16 */
void MERCENARYGROUPSKILLSYSTEM_Initialize(void)
{
    MERCENARYGROUPSKILL_ui32LearnBits = 0;
}

/* 0x001cb238 size 16 */
void MERCENARYGROUPSKILLSYSTEM_Create(void)
{
    MERCENARYGROUPSKILL_ui32LearnBits = 0;
}

/* 0x001cb248 size 16 */
void MERCENARYGROUPSKILLSYSTEM_Destroy(void)
{
    MERCENARYGROUPSKILL_ui32LearnBits = 0;
}

/* 0x001cb258 size 120 */
int MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(int nActID)
{
    int nIndex;

    if (nActID < 0 || nActID >= ACTDATABASE_nRecordCount) {
        return -1;
    }
    nIndex = ACTDATABASE_GET(nActID)->nMercenaryGroupSkill;
    return nIndex >= 0 && nIndex < MERCENARYGROUPSKILLBASE_nRecordCount ? nIndex : -1;
}

/* 0x001cb2d0 size 24 */
int MERCENARYGROUPSKILLSYSTEM_Learn(void)
{
    MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit();
    return 1;
}

/* 0x001cb2e8 size 456 : the original looks at one slot per entry of the
 * character pool, 100 of them although there are only 21; the check of the
 * character's own slot number makes that part of no account. */
void MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit(void)
{
    MERCENARYGROUPSKILL_ui32LearnBits = 0;
    for (int i = 0; i < MERCENARYSYSTEM_nSlotCount; i++) {
        const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[i];
        int nIndex;

        if (!(pSlot->nFlags & MERCENARYSLOT_USED)) {
            continue;
        }
        nIndex = MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(pSlot->nGroupSkill1);
        if (nIndex >= 0) {
            MERCENARYGROUPSKILL_ui32LearnBits |= (uint64_t)1 << (nIndex & 0x1f);
        }
        nIndex = MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(pSlot->nGroupSkill2);
        if (nIndex >= 0) {
            MERCENARYGROUPSKILL_ui32LearnBits |= (uint64_t)1 << (nIndex & 0x1f);
        }
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_FREE && pChar->nMercenarySlot >= 0 &&
            pChar->nMercenarySlot < MERCENARYSYSTEM_nSlotCount) {
            CHAR_ResetAttrUpdatedAll(pChar);
        }
    }
}

/* 0x001cb4b0 size 24 */
int MERCENARYGROUPSKILLSYSTEM_Remove(void)
{
    MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit();
    return 1;
}

/* 0x001cb4c8 size 144 */
int MERCENARYGROUPSKILLSYSTEM_CheckCondition(int nActID, int nUnused)
{
    int nIndex = MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(nActID);

    (void)nUnused;
    return nIndex >= 0 && (MERCENARYGROUPSKILL_ui32LearnBits >> nIndex & 1) != 0;
}

/* 0x001cb558 size 120 */
int MERCENARYGROUPSKILLSYSTEM_IsMercenaryGroupSkill(int nActID)
{
    return MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(nActID) >= 0;
}

/* 0x001cb5d0 size 24 */
void MERCENARYSLOT_Initialize(MERCENARYSLOT *pSlot)
{
    pSlot->nFlags &= ~(MERCENARYSLOT_USED | MERCENARYSLOT_FLAG_2 | MERCENARYSLOT_FLAG_4);
    pSlot->nGroupSkill1 = -1;
    pSlot->nGroupSkill2 = -1;
    pSlot->nExperience = 0;
}

/* 0x001cb5e8 size 476 */
int MERCENARYSYSTEM_Create(void)
{
    MERCENARYSLOT *pList = MEM_Malloc(MERCENARYSYSTEM_SLOT_COUNT * sizeof(MERCENARYSLOT));

    if (pList == NULL) {
        return 0;
    }
    MERCENARYSYSTEM_pSlotList = pList;
    MERCENARYSYSTEM_nSlotCount = MERCENARYSYSTEM_SLOT_COUNT;
    MERCENARYSYSTEM_Initialize();
    return 1;
}

/* 0x001cb7c4 size 60 */
void MERCENARYSYSTEM_Destroy(void)
{
    if (MERCENARYSYSTEM_pSlotList != NULL) {
        MEM_Free(MERCENARYSYSTEM_pSlotList);
        MERCENARYSYSTEM_pSlotList = NULL;
    }
    MERCENARYSYSTEM_nSlotCount = 0;
}

/* 0x001cb800 size 432 */
void MERCENARYSYSTEM_Initialize(void)
{
    for (int i = 0; i < MERCENARYSYSTEM_SLOT_COUNT; i++) {
        MERCENARYSLOT_Initialize(&MERCENARYSYSTEM_pSlotList[i]);
    }
}

/* 0x001cb9b0 size 100 */
int MERCENARYSYSTEM_Allocate(int nType)
{
    if (nType == CHAR_TYPE_PLAYER) {
        return 0;
    }
    if (nType == CHAR_TYPE_NPC) {
        for (int i = 1; i < MERCENARYSYSTEM_nSlotCount - 2; i++) {
            if ((MERCENARYSYSTEM_pSlotList[i].nFlags & (MERCENARYSLOT_USED | MERCENARYSLOT_FLAG_4)) ==
                MERCENARYSLOT_FLAG_4) {
                return i;
            }
        }
    }
    return -1;
}

/* 0x001cba14 size 136 */
void MERCENARYSYSTEM_Release(int nSlot)
{
    CHAR *pChar = CHARSYSTEM_FindAsMercenarySlot(nSlot);

    MERCENARYSYSTEM_pSlotList[nSlot].nFlags &= ~MERCENARYSLOT_USED;
    if (pChar != NULL) {
        MERCENARYGROUPSKILLSYSTEM_Remove();
        pChar->nMercenarySlot = -1;
        pChar->nDisplayFlags = (uint8_t)UTIL_SetBitValue(pChar->nDisplayFlags, 2, 4, -1);
        CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
    }
    GAMESTATE_SetState(0);
}

/* 0x001cba9c size 92 */
int MERCENARYSYSTEM_IsEmptyManagerSlot(void)
{
    return MERCENARYSYSTEM_Allocate(CHAR_TYPE_NPC) >= 0;
}

/* 0x001cbaf8 size 112 */
int MERCENARYSYSTEM_Set(int nSlot, int nType, int nID, int nClass, const int16_t aGroupSkill[2])
{
    MERCENARYSLOT *pSlot;

    if (nSlot < 0 || nSlot >= MERCENARYSYSTEM_nSlotCount) {
        return 0;
    }
    pSlot = &MERCENARYSYSTEM_pSlotList[nSlot];
    pSlot->nType = (uint8_t)nType;
    pSlot->nID = (uint16_t)nID;
    pSlot->nClass = (uint8_t)nClass;
    pSlot->nFlags = (uint8_t)((pSlot->nFlags & ~MERCENARYSLOT_FLAG_2) | MERCENARYSLOT_USED);
    if (aGroupSkill != NULL) {
        pSlot->nGroupSkill1 = aGroupSkill[0];
        pSlot->nGroupSkill2 = aGroupSkill[1];
    }
    return 1;
}

/* 0x001ccc50 size 256 : learns what a mercenary of this level knows */
void MERCENARYSYSTEM_UpdateSkillLevel(CHAR *pChar, int nLevel)
{
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        int nActID = SKILLTRAINBASE_GET(i)->nActID;
        const ACT *pAct = CHAR_FindAction(pChar, nActID);
        int nActLevel = pAct != NULL ? pAct->nLevel : 0;
        int nNeed = MERCENARYSYSTEM_CheckLevelForNextSkillLevel(pChar, nActID, nActLevel);

        while (nNeed > 0 && nNeed <= nLevel) {
            nActLevel++;
            CHAR_LearnAction(pChar, nActID, nActLevel);
            nNeed = MERCENARYSYSTEM_CheckLevelForNextSkillLevel(pChar, nActID, nActLevel);
        }
    }
}

/* 0x001cd0b8 size 336 */
int MERCENARYSYSTEM_AddCharacter(CHAR *pChar)
{
    MERCENARYSLOT *pSlot;
    int nSlot;

    if (pChar == NULL || pChar->nMercenarySlot != -1) {
        return 0;
    }
    nSlot = MERCENARYSYSTEM_Allocate(pChar->nType);
    if (nSlot < 0 || !MERCENARYSYSTEM_Set(nSlot, pChar->nType, pChar->nID, pChar->nClass, NULL)) {
        return 0;
    }
    pChar->nMercenarySlot = (int8_t)nSlot;
    pSlot = &MERCENARYSYSTEM_pSlotList[nSlot];
    if (pChar == PLAYER_pMainPlayer || CHAR_IsSpecialNPC(pChar)) {
        pSlot->nFlags |= MERCENARYSLOT_FLAG_2;
    } else {
        pSlot->nFlags &= ~MERCENARYSLOT_FLAG_2;
    }
    return 1;
}

/* The slot of pChar, if it is the one entered there (name invented) */
static MERCENARYSLOT *MERCENARYSYSTEM_GetSlot(const CHAR *pChar)
{
    MERCENARYSLOT *pSlot;

    if (pChar->nMercenarySlot < 0 || pChar->nMercenarySlot >= MERCENARYSYSTEM_nSlotCount) {
        return NULL;
    }
    pSlot = &MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot];
    if (pChar->nType != pSlot->nType || pChar->nID != pSlot->nID || pChar->nClass != pSlot->nClass) {
        return NULL;
    }
    return pSlot;
}

/* 0x001cd208 size 316 */
int MERCENARYSYSTEM_IncludeParty(CHAR *pChar)
{
    if (PARTY_GetSize() == PARTY_MAX) {
        UIPopupMsg_CreateOKFromTextData(0x42, 0, 0, 0);
        return 0;
    }
    if (!PARTY_Include(pChar)) {
        UIPopupMsg_CreateOKFromTextData(12, 0, 0, 0);
        return 0;
    }
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    pChar->nTeam = CHAR_TEAM_PARTY;
    CHAR_AppearFromCharacter(pChar, PLAYER_pActivePlayer, 1, 1);
    if (!SAVE_IsSaveLocation() && (int8_t)SAVE_nLiveMercenarySlot >= 0) {
        MERCENARYSLOT *pSlot = MERCENARYSYSTEM_GetSlot(pChar);

        if (pSlot != NULL) {
            const MERCENARYSLOT *pLive = &MERCENARYSYSTEM_pSlotList[SAVE_nLiveMercenarySlot];

            pSlot->nMapID = pLive->nMapID;
            pSlot->nX = pLive->nX;
            pSlot->nY = pLive->nY;
        }
    }
    return 1;
}

/* 0x001cd344 size 140 */
int MERCENARYSYSTEM_SetLocation(CHAR *pChar, int nMapID, int nX, int nY)
{
    MERCENARYSLOT *pSlot = MERCENARYSYSTEM_GetSlot(pChar);

    if (pSlot == NULL) {
        return 0;
    }
    pSlot->nMapID = (int16_t)nMapID;
    pSlot->nX = (int16_t)nX;
    pSlot->nY = (int16_t)nY;
    return 1;
}

/* 0x001cd3d0 size 104 */
int MERCENARYSYSTEM_ExcludeParty(CHAR *pChar)
{
    if (!PARTY_Exclude(pChar, 0)) {
        UIPopupMsg_CreateOKFromTextData(0x2c, 0, 0, 0);
        return 0;
    }
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
    return 1;
}

/* The members of the party that are not above nLevel get the experience at
 * once, the characters outside the party when they come back (name invented) */
static void MERCENARYSYSTEM_ShareExperience(int nLevel, int nExperience, int nLowerExperience)
{
    uint32_t nPartyBits = 0;

    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember == NULL) {
            continue;
        }
        if (pMember->nLevel <= nLevel) {
            CHAR_AddExperience(pMember, pMember->nLevel < nLevel ? nLowerExperience : nExperience, 1);
        }
        if (pMember->nMercenarySlot >= 0 && pMember->nMercenarySlot < MERCENARYSYSTEM_nSlotCount) {
            nPartyBits |= 1u << pMember->nMercenarySlot;
        }
    }
    for (int i = 0; i < MERCENARYSYSTEM_nSlotCount; i++) {
        if (!(nPartyBits >> i & 1) && (MERCENARYSYSTEM_pSlotList[i].nFlags & MERCENARYSLOT_USED)) {
            MERCENARYSYSTEM_pSlotList[i].nExperience += nExperience;
        }
    }
}

/* 0x001cd438 size 932 : for a killed monster */
void MERCENARYSYSTEM_AddExperience(CHAR *pDead)
{
    int aParam[3];
    int nLevel;
    int nExperience;

    if (pDead->nType != CHAR_TYPE_MONSTER) {
        return;
    }
    aParam[0] = MONDATABASE_GET(pDead->nID)->nAttr04;
    aParam[1] = MONDATABASE_GET(pDead->nID)->nAttr1E;
    aParam[2] = PARTY_GetAlivePartySize();
    nExperience = CAL_Calculate(MEMORYTEXT_GetText_E(EXPRESSBASE_GET(3)->nExpr), aParam, 3);
    if (nExperience <= 0) {
        return;
    }
    if (PLAYER_pMainPlayer == NULL) {
        nLevel = CONSTBASE_GET(0)->nValue;
    } else {
        int nDifference = pDead->nLevel - PLAYER_pMainPlayer->nLevel;

        nLevel = PLAYER_pMainPlayer->nLevel;
        if (nDifference < -8) {
            nDifference = -8;
        } else if (nDifference > 5) {
            nDifference = 5;
        }
        nExperience = (nDifference + 10) * nExperience / 10;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && CHAR_GetAttr(pMember, CHAR_ATTR_EXPERIENCE_RATE) > 0) {
            nExperience = (CHAR_GetAttr(pMember, CHAR_ATTR_EXPERIENCE_RATE) + 100) * nExperience / 100;
            break;
        }
    }
    MERCENARYSYSTEM_ShareExperience(nLevel, nExperience, nExperience * 110 / 100);
}

/* 0x001cd7dc size 444 */
void MERCENARYSYSTEM_AddExpFixed(int nExperience)
{
    int nLevel = PLAYER_pMainPlayer != NULL ? PLAYER_pMainPlayer->nLevel : CONSTBASE_GET(0)->nValue;

    MERCENARYSYSTEM_ShareExperience(nLevel, nExperience, nExperience);
}

/* 0x001cd998 size 548 : the level at which a mercenary learns the next level
 * of a skill, -1 never */
int MERCENARYSYSTEM_CheckLevelForNextSkillLevel(CHAR *pChar, int nActID, int nLevel)
{
    static const int anGradeRate[4] = { 8, 12, 16, 16 };
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);
    const SKILLTRAINBASE_Record *pTrain;
    int nNeed = 0;

    if (!(pData->nFlags & ACT_FLAG_SKILL) || pData->nMercenaryGroupSkill >= 0) {
        return -1;
    }
    pTrain = SKILLTRAINBASE_GET(pData->nSkillTrain);
    if (pChar->nClass != pTrain->nClass || !CHAR_IsSkillOpen(pChar, pTrain->nSlot) ||
        CHAR_GetActMaxLevel(pChar, nActID) == nLevel) {
        return -1;
    }
    if (nLevel == 0) {
        return pTrain->nNeedLevel;
    }
    for (int i = 0; i <= nLevel; i++) {
        int aParam[3];

        aParam[0] = SKILLTRAINPOINTBASE_GET(i + pTrain->nTrainPointStart)->nNeedLevel;
        aParam[1] = anGradeRate[CHAR_GetActGrade(pChar, nActID)];
        aParam[2] = pTrain->nNeedLevel;
        nNeed += CAL_Calculate(MEMORYTEXT_GetText_E(EXPRESSBASE_GET(0x23)->nExpr), aParam, 3);
    }
    return nNeed + pTrain->nNeedLevel;
}
