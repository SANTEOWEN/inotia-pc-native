/* mercenary.c - MERCENARYSYSTEM and MERCENARYGROUPSKILLSYSTEM (see
 * mercenary.h). */
#include "game/char/mercenary.h"

#include <stdio.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/hud/fightinfo.h"
#include "game/sys/math.h"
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

/* PORT: offline. The places after the sixth were for sale; now all are open, in a
 * new game and in one that was saved before. */
void MERCENARYSYSTEM_OpenAll(void)
{
    for (int i = 1; i < MERCENARYSYSTEM_nSlotCount - 2; i++) {
        MERCENARYSYSTEM_pSlotList[i].nFlags |= MERCENARYSLOT_FLAG_4;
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

    if (pChar != NULL) {
        MERCENARYGROUPSKILLSYSTEM_Remove();
        pChar->nMercenarySlot = -1;
        pChar->nDisplayFlags = (uint8_t)UTIL_SetBitValue(pChar->nDisplayFlags, 2, 4, -1);
        CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
    }
    MERCENARYSLOT_Initialize(&MERCENARYSYSTEM_pSlotList[nSlot]);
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

/* PORT: what the hero gets is shown over the monster, or if nobody but others of the
 * party get something, their share */
static void MERCENARYSYSTEM_ShowExperience(CHAR *pDead, int nLevel, int nExperience, int nLowerExperience)
{
    int nShown = 0;

    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pMember = PARTY_GetMember(i);

        if (pMember == NULL || pMember->nLife < 1 || pMember->nLevel > nLevel ||
            pMember->nLevel >= CHAR_LEVEL_MAX) { /* as in CHAR_AddExperience */
            continue;
        }
        if (pMember == PLAYER_pMainPlayer) {
            nShown = nExperience;
            break;
        }
        nShown = pMember->nLevel < nLevel ? nLowerExperience : nExperience;
    }
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x85, 0)) {
        nShown += nShown / 50;
    }
    FIGHTINFO_AddExperience(pDead, nShown);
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
        nLevel = CHAR_LEVEL_MAX;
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
    nExperience = FAIRY_GetExperience(MASTERMODE_GetExperience(pDead, nExperience)); /* PORT */
    MERCENARYSYSTEM_ShowExperience(pDead, nLevel, nExperience, nExperience * 110 / 100); /* PORT */
    MERCENARYSYSTEM_ShareExperience(nLevel, nExperience, nExperience * 110 / 100);
}

/* 0x001cd7dc size 444 */
void MERCENARYSYSTEM_AddExpFixed(int nExperience)
{
    int nLevel = PLAYER_pMainPlayer != NULL ? PLAYER_pMainPlayer->nLevel : CHAR_LEVEL_MAX;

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

/* ---- making them ------------------------------------------------------------------------ */

#define MERCENARY_GRADE_COUNT 5
#define MERCENARY_RANDOM_CLASS (-1)
#define SKILL_GROUP_COUNT 6 /* a class has six groups of up to three skills */
#define NPC_FLAG_HIRE 8 /* NPCINFOBASE nFlags: may come out of a seal of grade 2 or 3 (name invented) */

/* The seals: whom they give, and how likely each grade is in percent; the rest is grade 4 */
static const struct {
    uint16_t nItemID;
    int8_t   nClass;
    uint8_t  aRate[MERCENARY_GRADE_COUNT - 1];
} s_aSeal[] = {
    { 0x2a, 0, { 80, 20, 0, 0 } },
    { 0x2b, 1, { 80, 20, 0, 0 } },
    { 0x2c, 4, { 80, 20, 0, 0 } },
    { 0x2d, 2, { 80, 20, 0, 0 } },
    { 0x2e, 3, { 80, 20, 0, 0 } },
    { 0x2f, 5, { 80, 20, 0, 0 } },
    { 0x30, MERCENARY_RANDOM_CLASS, { 40, 40, 20, 0 } },
    { 0x31, MERCENARY_RANDOM_CLASS, { 0, 0, 80, 20 } },
    { 0x32, MERCENARY_RANDOM_CLASS, { 100, 0, 0, 0 } },
    { 0x3a0, 0, { 0, 0, 80, 20 } },
    { 0x3a1, 1, { 0, 0, 80, 20 } },
    { 0x3a2, 2, { 0, 0, 80, 20 } },
    { 0x3a3, 3, { 0, 0, 80, 20 } },
    { 0x3a4, 4, { 0, 0, 80, 20 } },
    { 0x3a5, 5, { 0, 0, 80, 20 } },
};

/* Removes one of the entries by chance and returns it (name invented). */
static int mercenary_Draw(int16_t *pList, int *pnCount)
{
    int i = MATH_GetRandom(0, *pnCount - 1);
    int nValue = pList[i];

    pList[i] = pList[--*pnCount];
    return nValue;
}

/* The character may learn a skill, up to the level it starts with (name invented). */
static int mercenary_OpenSkill(CHAR *pChar, const SKILLTRAINBASE_Record *pTrain)
{
    CHAR_SetSkillOpenOn(pChar, pTrain->nSlot);
    CHAR_SetActMaxLevel(pChar, pTrain->nActID, pTrain->nInitLevel);
    return pTrain->nActID;
}

/* Grades 0 and 1: some skills out of each group, and one of its own. Fills pActID
 * and returns how many (name invented) */
static int mercenary_RollSkills(CHAR *pChar, int nGrade, int nInfo, int16_t *pActID)
{
    static const int8_t aSlot[SKILL_GROUP_COUNT][3] = { /* 0xb3c40 */
        { 0, 6, 9 }, { 1, -1, 10 }, { 2, 7, 11 }, { 3, -1, 12 }, { 4, 8, 13 }, { 5, -1, 14 }
    };
    static const uint8_t aRate[2][SKILL_GROUP_COUNT][3] = { /* 0xb3c54: percent for one, two, three skills */
        { { 70, 30, 0 }, { 70, 30, 0 }, { 50, 0, 0 }, { 50, 0, 0 }, { 50, 0, 0 }, { 0, 0, 0 } },
        { { 30, 40, 30 }, { 70, 30, 0 }, { 70, 30, 0 }, { 70, 30, 0 }, { 70, 30, 0 }, { 50, 0, 0 } }
    };
    int nCount = 0;

    for (int g = 0; g < SKILL_GROUP_COUNT; g++) {
        int nRoll = MATH_GetRandom(0, 99);
        int16_t aTrain[3];
        int nTrain = 0;
        int nPick = 0;

        for (int i = 0, nSum = 0; i < 3 && nPick == 0; i++) {
            nSum += aRate[nGrade][g][i];
            if (nRoll < nSum) {
                nPick = i + 1;
            }
        }
        for (int i = 0; i < SKILLTRAINBASE_nRecordCount && nTrain < 3; i++) {
            const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);

            if (pTrain->nClass == pChar->nClass &&
                (pTrain->nSlot == aSlot[g][0] || pTrain->nSlot == aSlot[g][1] || pTrain->nSlot == aSlot[g][2])) {
                aTrain[nTrain++] = (int16_t)i;
            }
        }
        while (nPick-- > 0 && nTrain > 0) { /* PORT: the original takes for granted that there are enough */
            pActID[nCount++] = (int16_t)mercenary_OpenSkill(pChar, SKILLTRAINBASE_GET(mercenary_Draw(aTrain, &nTrain)));
        }
    }
    /* the row of MERCENARYSKILLBASE with the number of the mercenary, not the one its
     * nSkillStart names (sic) */
    if (MERCENARYINFOBASE_GET(nInfo)->nSkillStart >= 0 && nInfo < MERCENARYSKILLBASE_nRecordCount) {
        int nTrain = ACTDATABASE_GET(MERCENARYSKILLBASE_GET(nInfo)->nActID)->nSkillTrain;

        if (nTrain >= 0 && !CHAR_IsSkillOpen(pChar, SKILLTRAINBASE_GET(nTrain)->nSlot)) { /* PORT: first check */
            pActID[nCount++] = (int16_t)mercenary_OpenSkill(pChar, SKILLTRAINBASE_GET(nTrain));
        }
    }
    return nCount;
}

/* Grades 2 and 3: the skills listed for the mercenary (name invented) */
static int mercenary_SetOwnSkills(CHAR *pChar, int nInfo, int16_t *pActID, int nMax)
{
    int nCount = 0;
    int nRow = MERCENARYINFOBASE_GET(nInfo)->nSkillStart;

    if (nRow < 0) {
        return 0;
    }
    for (; nRow < MERCENARYSKILLBASE_nRecordCount && nCount < nMax; nRow++) {
        const MERCENARYSKILLBASE_Record *pSkill = MERCENARYSKILLBASE_GET(nRow);
        int nTrain = ACTDATABASE_GET(pSkill->nActID)->nSkillTrain;

        if (pSkill->nMercenary == nInfo && nTrain >= 0) { /* PORT: second check */
            CHAR_SetSkillOpenOn(pChar, SKILLTRAINBASE_GET(nTrain)->nSlot);
            CHAR_SetActMaxLevel(pChar, pSkill->nActID, SKILLTRAINBASE_GET(nTrain)->nInitLevel);
            pActID[nCount++] = pSkill->nActID;
        }
    }
    return nCount;
}

/* Some of the skills cannot be learned that far (name invented). PORT: of no effect any more,
 * CHAR_GetActMaxLevel raises every open skill to 8. */
static void mercenary_LowerSkills(CHAR *pChar, int16_t *pActID, int nCount)
{
    int aNumber[2]; /* as they are, one level less; the others two less */
    int nDone = 0;

    aNumber[0] = MATH_GetRandom(4, 7);
    aNumber[1] = MATH_GetRandom(2, 6);
    while (nCount > 0) {
        int nActID = mercenary_Draw(pActID, &nCount);
        int nLess = nDone < aNumber[0] ? 0 : nDone < aNumber[0] + aNumber[1] ? 1 : 2;

        CHAR_SetActMaxLevel(pChar, nActID, CHAR_GetActMaxLevel(pChar, nActID) - nLess);
        nDone++;
    }
}

/* The skills that work for the whole party (name invented) */
static void mercenary_RollGroupSkills(MERCENARYSLOT *pSlot, int nClass, int nGrade)
{
    int16_t aActID[32];
    int nCount = 0;

    for (int i = 0; i < MERCENARYGROUPSKILLBASE_nRecordCount && nCount < 32; i++) {
        if (MERCENARYGROUPSKILLBASE_GET(i)->nGroup == nClass) {
            aActID[nCount++] = (int16_t)MERCENARYGROUPSKILLBASE_GET(i)->nActID;
        }
    }
    if (nCount > 0) {
        pSlot->nGroupSkill1 = (int16_t)mercenary_Draw(aActID, &nCount);
    }
    if (nCount > 0 && nGrade >= 2) {
        pSlot->nGroupSkill2 = (int16_t)mercenary_Draw(aActID, &nCount);
    }
}

/* What the two makers do alike with a new character (name invented) */
static void mercenary_Enter(CHAR *pChar, int nSlot, int nInfo)
{
    const MERCENARYINFOBASE_Record *pInfo = MERCENARYINFOBASE_GET(nInfo);
    char szName[CHAR_NAME_SIZE];

    pChar->nMercenarySlot = (int8_t)nSlot;
    pChar->nDisplayFlags = (uint8_t)UTIL_SetBitValue(pChar->nDisplayFlags, 2, 4, pInfo->nGrade); /* bits 4..7 (sic) */
    CHAR_SetSituation(pChar, CHAR_STATE_6);
    snprintf(szName, sizeof szName, "%s", MEMORYTEXT_GetText(pInfo->nNameText)); /* CHAR_SetName may write to it */
    CHAR_SetName(pChar, szName);
    MERCENARYSYSTEM_Set(nSlot, CHAR_TYPE_NPC, pInfo->nNpcID, pChar->nClass, NULL);
}

/* 0x001cbb68 size 4328 : who is in the seal pItem; the seal is used up and the game
 * saved. NULL when there is no room (or the item is no seal) */
CHAR *MERCENARYSYSTEM_MakeMercenary(ITEM *pItem)
{
    int16_t aActID[32];
    int16_t aInfo[32];
    int nInfoCount = 0;
    int nActCount = 0;
    int aRate[MERCENARY_GRADE_COUNT - 1];
    int nItemID;
    unsigned nSeal = 0;
    int nClass;
    int nGrade;
    int nInfo;
    int nSlot;
    int nLevel = 1;
    int nRoll;
    uint8_t nInvSlot;
    const CHAR *pHero;
    CHAR *pChar;

    if (pItem == NULL) {
        return NULL;
    }
    nItemID = ITEM_GetID(pItem);
    while (nSeal < sizeof s_aSeal / sizeof s_aSeal[0] && s_aSeal[nSeal].nItemID != nItemID) {
        nSeal++;
    }
    if (nSeal == sizeof s_aSeal / sizeof s_aSeal[0]) {
        return NULL;
    }
    nClass = s_aSeal[nSeal].nClass;
    if (nClass == MERCENARY_RANDOM_CLASS) {
        nClass = MATH_GetRandom(0, CHARCLASSBASE_nRecordCount - 1);
    }
    for (int i = 0; i < MERCENARY_GRADE_COUNT - 1; i++) {
        aRate[i] = s_aSeal[nSeal].aRate[i];
    }
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x86, 0) && !ITEMSYSTEM_IsMercenaryHeroSeal(nItemID)) {
        aRate[0] -= 2;
        aRate[2] += 2;
    }
    nRoll = MATH_GetRandom(0, 99);
    for (nGrade = 0; nGrade < MERCENARY_GRADE_COUNT - 1 && nRoll >= aRate[nGrade]; nGrade++) {
        nRoll -= aRate[nGrade];
    }

    for (int i = 0; i < MERCENARYINFOBASE_nRecordCount && nInfoCount < 32; i++) {
        const MERCENARYINFOBASE_Record *pInfo = MERCENARYINFOBASE_GET(i);

        if (pInfo->nGrade == nGrade && pInfo->nClass == nClass &&
            ((nGrade != 2 && nGrade != 3) || (NPCINFOBASE_GET(pInfo->nNpcID)->nFlags & NPC_FLAG_HIRE))) {
            aInfo[nInfoCount++] = (int16_t)i;
        }
    }
    nSlot = MERCENARYSYSTEM_Allocate(CHAR_TYPE_NPC);
    if (nInfoCount == 0 || nSlot < 0) { /* PORT: first check */
        return NULL;
    }
    nInfo = aInfo[MATH_GetRandom(0, nInfoCount - 1)];
    pChar = CHARSYSTEM_Produce(CHAR_TYPE_NPC, MERCENARYINFOBASE_GET(nInfo)->nNpcID);
    if (pChar == NULL) {
        return NULL;
    }
    pChar->nClass = (int8_t)nClass;
    mercenary_Enter(pChar, nSlot, nInfo);

    pChar->nLevel = 1;
    pHero = CHARSYSTEM_Find(CHAR_TYPE_PLAYER, 0);
    if (pHero != NULL) {
        nLevel = MATH_Max(MATH_GetRandom(pHero->nLevel, pHero->nLevel - 3), 1);
    }
    CHAR_SetLevel(pChar, nLevel);
    if (nGrade < 2) {
        nActCount = mercenary_RollSkills(pChar, nGrade, nInfo, aActID);
    } else if (nGrade < 4) {
        nActCount = mercenary_SetOwnSkills(pChar, nInfo, aActID, 32);
    }
    mercenary_LowerSkills(pChar, aActID, nActCount);
    mercenary_RollGroupSkills(&MERCENARYSYSTEM_pSlotList[nSlot], nClass, nGrade);
    MERCENARYGROUPSKILLSYSTEM_Learn();
    MERCENARYSYSTEM_UpdateSkillLevel(pChar, nLevel);
    STATUSDICE_RollForMercenary(nClass, nLevel / 25, nGrade >= 2); /* which divides by 25 again (sic) */
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatBase(pChar, i, STATUSDICE_nStatus[i]);
    }

    if (INVEN_FindItemSlot(pItem, &nInvSlot)) {
        INVEN_ConsumeItem(pItem); /* PORT: emblems stack, the original removes the item */
        QUESTSYSTEM_ExceptionalQuestByItem(nItemID);
        pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
        if (SAVE_Save()) {
            return pChar;
        }
    }
    CHARSYSTEM_Free(pChar);
    MERCENARYSYSTEM_pSlotList[nSlot].nFlags &= (uint8_t)~MERCENARYSLOT_USED;
    return NULL;
}

/* 0x001ccd50 size 872 : one of the story, in one of the last two places */
CHAR *MERCENARYSYSTEM_MakeScenarioMercenary(int nNPCID)
{
    CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_NPC, nNPCID);
    int nSlot = MERCENARYSYSTEM_nSlotCount - 2;
    int16_t *apGroupSkill[2];
    int nGroupSkill = 0;
    int nInfo = 0;

    if (pChar == NULL) {
        return NULL;
    }
    while (nInfo < MERCENARYINFOBASE_nRecordCount && MERCENARYINFOBASE_GET(nInfo)->nNpcID != nNPCID) {
        nInfo++;
    }
    if (MERCENARYSYSTEM_pSlotList[nSlot].nFlags & MERCENARYSLOT_USED) {
        nSlot++;
    }
    if ((MERCENARYSYSTEM_pSlotList[nSlot].nFlags & MERCENARYSLOT_USED) ||
        nInfo == MERCENARYINFOBASE_nRecordCount) { /* PORT: second check */
        CHARSYSTEM_Free(pChar);
        return NULL;
    }
    mercenary_Enter(pChar, nSlot, nInfo);
    apGroupSkill[0] = &MERCENARYSYSTEM_pSlotList[nSlot].nGroupSkill1;
    apGroupSkill[1] = &MERCENARYSYSTEM_pSlotList[nSlot].nGroupSkill2;
    for (int i = MATH_Max(MERCENARYINFOBASE_GET(nInfo)->nSkillStart, 0); i < MERCENARYSKILLBASE_nRecordCount; i++) {
        const MERCENARYSKILLBASE_Record *pSkill = MERCENARYSKILLBASE_GET(i);
        int nTrain;

        if (pSkill->nMercenary != nInfo) {
            continue;
        }
        nTrain = ACTDATABASE_GET(pSkill->nActID)->nSkillTrain;
        if (nTrain > 0) {
            mercenary_OpenSkill(pChar, SKILLTRAINBASE_GET(nTrain));
        } else if (nGroupSkill < 2 && MERCENARYGROUPSKILLSYSTEM_IsMercenaryGroupSkill(pSkill->nActID)) {
            *apGroupSkill[nGroupSkill++] = pSkill->nActID;
        }
    }
    MERCENARYSYSTEM_UpdateSkillLevel(pChar, pChar->nLevel);
    MERCENARYGROUPSKILLSYSTEM_Learn();
    return pChar;
}
