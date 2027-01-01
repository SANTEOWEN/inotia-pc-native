/* char_attr.c - CHAR: stats (STR ... MEN), attributes (hit points, damage,
 * ...), level and experience.
 *
 * An attribute is worked out when it is read and its aAttrUpdated bit is not
 * set: default, equipment, stats, item options, skills, buffs. Whoever changes
 * one of those clears the bits of the attributes it touches. */
#include "game/char/char.h"

#include "game/char/act.h"
#include "game/char/bosssolo.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/util.h"
#include "game/item/armortrait.h"
#include "game/sys/achievements.h"
#include "game/sys/flurry.h"
#include "game/sys/math.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"

#define ITEMCLASS_SHIELD 0x40
#define RATE_LIMIT       750 /* of evasion and magic resistance, per mille */

void CHAR_CheckSecure(const CHAR *pChar)
{
    if (!SV_MainCharacterGet(pChar)) {
        CS_knlExit(0);
    }
}

/* ---- the bits ------------------------------------------------------------- */

/* 0x00185a1c size 36 */
void CHAR_SetAttrUpdated(CHAR *pChar, int nAttr)
{
    pChar->aAttrUpdated[nAttr >> 3] |= (uint8_t)(1 << (nAttr & 7));
}

/* 0x00185a40 size 76 */
void CHAR_ResetAttrUpdated(CHAR *pChar, int nAttr)
{
    switch (nAttr) {
    case CHAR_ATTR_DAMAGE:
    case CHAR_ATTR_DAMAGE_RATE:
    case CHAR_ATTR_MAGIC_DAMAGE:
    case CHAR_ATTR_MAGIC_DAMAGE_RATE:
        pChar->aAttrUpdated[CHAR_ATTR_BEST_DAMAGE >> 3] &= (uint8_t)~(1 << (CHAR_ATTR_BEST_DAMAGE & 7));
        break;
    }
    pChar->aAttrUpdated[nAttr >> 3] &= (uint8_t)~(1 << (nAttr & 7));
}

/* 0x00185a8c size 28 */
int CHAR_IsAttrUpdated(const CHAR *pChar, int nAttr)
{
    return pChar->aAttrUpdated[nAttr >> 3] >> (nAttr & 7) & 1;
}

/* 0x00185aa8 size 44 */
void CHAR_SetAttribute(CHAR *pChar, int nAttr, int nValue)
{
    pChar->aAttr[nAttr] = nValue;
    CHAR_SetAttrUpdated(pChar, nAttr);
}

/* 0x00185ad4 size 104 */
void CHAR_ResetAttrUpdatedAll(CHAR *pChar)
{
    for (int i = 0; i < CHAR_ATTR_COUNT; i++) {
        CHAR_ResetAttrUpdated(pChar, i);
        pChar->aAttr[i] = 0;
    }
}

/* ---- where attributes come from ------------------------------------------- */

/* 0x00185b3c size 1220 */
void CHAR_UpdateAttrFromEquip(CHAR *pChar, int nAttr, int nSlot)
{
    const ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);
    const ITEMCLASSBASE_Record *pClass;
    int *pnValue;

    if (pItem == NULL) {
        if (nAttr == CHAR_ATTR_ATTACK_FRAME && nSlot == CHAR_EQUIP_WEAPON) {
            pChar->aAttr[nAttr] = 10;
        }
        return;
    }
    pClass = ITEM_GetClass(pItem);
    pnValue = &pChar->aAttr[nAttr];
    if (pClass->nFlags & ITEMCLASS_WEAPON) {
        if (nSlot == CHAR_EQUIP_WEAPON) {
            switch (nAttr) {
            case CHAR_ATTR_CRITICAL_RATE:
                *pnValue += pClass->nCriticalRate;
                break;
            case CHAR_ATTR_DAMAGE:
                *pnValue += ITEM_GetDamage(pItem);
                break;
            case CHAR_ATTR_MAGIC_DAMAGE:
                *pnValue += pItem->nMagicRate * ITEM_GetDamage(pItem) * 10 / 1000;
                break;
            case CHAR_ATTR_HIT_RATE:
                *pnValue += pClass->nHitRate;
                break;
            case CHAR_ATTR_ATTACK_FRAME:
                *pnValue = ITEM_GetAttackFrame(pItem);
                break;
            }
            return;
        }
        if (nSlot != CHAR_EQUIP_OFFHAND) {
            return;
        }
        if (nAttr == CHAR_ATTR_WEAPON_BLOCK_RATE) {
            const ITEM *pWeapon = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);

            if (pWeapon != NULL && (ITEM_GetClass(pWeapon)->nFlags & ITEMCLASS_WEAPON)) {
                *pnValue += 20;
            }
            return;
        }
    } else if (pClass->nFlags & ITEMCLASS_ARMOUR) {
        switch (nAttr) {
        case CHAR_ATTR_CRITICAL_RATE:
            *pnValue += pClass->nCriticalRate;
            return;
        case CHAR_ATTR_MAGIC_DAMAGE_RATE:
            *pnValue += pClass->nAttr09;
            return;
        case CHAR_ATTR_DEFENSE:
            *pnValue += ITEM_GetDefense(pItem);
            return;
        case CHAR_ATTR_SHIELD_BLOCK_RATE:
            if (nSlot == CHAR_EQUIP_OFFHAND && (pClass->nFlags & ITEMCLASS_SHIELD)) {
                *pnValue += 120;
            }
            return;
        case CHAR_ATTR_MP_REGEN:
            *pnValue += pClass->nMPRegen;
            return;
        case CHAR_ATTR_MAX_MP:
            *pnValue = (pClass->nAttr1FRate + 1000) * *pnValue / 1000;
            return;
        }
    } else {
        return;
    }
    if (nAttr == CHAR_ATTR_LEFT_DAMAGE_RATE &&
        (pChar->nClass == CHAR_CLASS_ASSASSIN || pChar->nClass == CHAR_CLASS_WARRIOR)) {
        *pnValue += pClass->nAttr34;
    }
}

/* 0x00186000 size 232 */
void CHAR_UpdateAttrFromEquipOpt(CHAR *pChar, int nAttr, int nSlot)
{
    const ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);

    if (pItem == NULL) {
        return;
    }
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const ITEMOPTINFOBASE_Record *pInfo = ITEMOPTINFOBASE_GET(UTIL_GetBitValue(pOption->nInfo, 6, 0));

        if (pInfo->nKind == 1 && pInfo->nAttr == nAttr) {
            pChar->aAttr[nAttr] += ITEM_GetOptionValue(pItem, pOption);
        }
    }
}

/* 0x001860e8 size 444 */
void CHAR_UpdateAttrFromStat(CHAR *pChar, int nAttr)
{
    int aParam[2] = { 0, pChar->nLevel };

    for (int i = 0; i < STATUSBASE_nRecordCount; i++) {
        const STATUSBASE_Record *pRow = STATUSBASE_GET(i);
        int nStat = pRow->nStat & 0x7f;

        if (pRow->nAttr != nAttr || !CHAR_CheckCondition(pChar, pRow->nCondition)) {
            continue;
        }
        if (nStat < CHAR_STAT_COUNT) {
            aParam[0] = CHAR_GetStat(pChar, nStat);
        }
        pChar->aAttr[nAttr] = UTIL_Calculate(pRow->nCalcOp, pChar->aAttr[nAttr],
                                             CAL_Calculate(MEMORYTEXT_GetText_E(pRow->nExpr), aParam, 2));
    }
}

/* 0x001862a4 size 720 */
int CHAR_CheckCondition(CHAR *pChar, int nCondition)
{
    const CONDITIONBASE_Record *pRow = CONDITIONBASE_GET(nCondition);
    uint32_t nValue = pRow->nValue;
    int nSlot;
    int nItemClass;

    switch (pRow->nType) {
    case 0:
        return 1;
    case 1: /* one of these character classes */
        return nValue >> pChar->nClass & 1;
    case 2: /* one of these item classes, 0 = nothing */
        nSlot = CHAR_EQUIP_WEAPON;
        break;
    case 3:
        nSlot = CHAR_EQUIP_OFFHAND;
        break;
    case 5:
        nSlot = CHAR_EQUIP_BODY;
        break;
    case 4: /* in this state */
        return pChar->nStateMask >> (nValue & 0x3f) & 1;
    case 6: /* at most nValue percent of the hit points left; only if the greatest is known */
        return CHAR_IsAttrUpdated(pChar, CHAR_ATTR_MAX_HP) &&
               (int)(pChar->aAttr[CHAR_ATTR_MAX_HP] * nValue / 100) >= pChar->nLife;
    case 10: /* more */
        return CHAR_IsAttrUpdated(pChar, CHAR_ATTR_MAX_HP) &&
               (int)(pChar->aAttr[CHAR_ATTR_MAX_HP] * nValue / 100) < pChar->nLife;
    case 11:
        return CHARSYSTEM_FindSummon(pChar) != NULL;
    default:
        return 0;
    }
    nItemClass = CHAR_GetEquipClassID(pChar, nSlot);
    if (nItemClass < 0) {
        nItemClass = CHAR_GetCostumeItemClass(pChar, nSlot);
    }
    if (nItemClass < 0) {
        return nValue == 0;
    }
    return nValue >> nItemClass & 1;
}

/* 0x001865b0 size 500 */
void CHAR_UpdateAttrFromActID(CHAR *pChar, int nAttr, int nActID, int nActLevel)
{
    const ACTDATABASE_Record *pData;

    if (nActID < 0 || nActID >= ACTDATABASE_nRecordCount) { /* the original lets nRecordCount pass */
        return;
    }
    pData = ACTDATABASE_GET(nActID);
    if (!(pData->nFlags & ACT_FLAG_SKILL) || !CHAR_CheckCondition(pChar, pData->nCondition)) {
        return;
    }
    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);
        int aParam[4];

        if (pUnit->nType != ACTUNIT_ATTR || pUnit->nBuffID != nAttr ||
            !CHAR_CheckCondition(pChar, pUnit->nCondition)) {
            continue;
        }
        ACTSYSTEM_GetSkillParam(pChar, nActID, nActLevel, aParam);
        pChar->aAttr[nAttr] = UTIL_Calculate(pUnit->nCalcOp, pChar->aAttr[nAttr],
                                             ACTSYSTEM_CalculateSkill(pChar, nActID,
                                                                      MEMORYTEXT_GetText_E(pUnit->nExpr1), aParam));
    }
}

/* 0x001867a4 size 76 */
void CHAR_UpdateAttrFromSkill(CHAR *pChar, int nAttr)
{
    for (const ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        CHAR_UpdateAttrFromActID(pChar, nAttr, pAct->nID, pAct->nLevel);
    }
}

/* 0x001867f0 size 212 */
void CHAR_UpdateAttrFromMercenaryGroupSkill(CHAR *pChar, int nAttr)
{
    if (!CHAR_IsMercenary(pChar)) {
        return;
    }
    for (int i = 0; i < MERCENARYGROUPSKILLBASE_nRecordCount; i++) {
        if (MERCENARYGROUPSKILL_ui32LearnBits >> (i & 0x3f) & 1) {
            CHAR_UpdateAttrFromActID(pChar, nAttr, MERCENARYGROUPSKILLBASE_GET(i)->nActID, 1);
        }
    }
}

/* 0x00186a08 size 364 */
void CHAR_UpdateAttrFromBuff(CHAR *pChar, int nAttr)
{
    for (const BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pBuff = pBuff->pNext) {
        const BUFFDATABASE_Record *pData = BUFFDATABASE_GET(pBuff->nID);

        for (int i = 0; i < pData->nBuffUnitCount; i++) {
            const BUFFUNITBASE_Record *pUnit = BUFFUNITBASE_GET(pData->nBuffUnitStart + i);

            if (pUnit->nType == 0 && pUnit->nAttr == nAttr) {
                pChar->aAttr[nAttr] = UTIL_Calculate(pUnit->nCalcOp, pChar->aAttr[nAttr],
                                                     CHAR_GetBuffUnitValue(pChar, pBuff, pUnit) * pBuff->nStack);
            }
        }
    }
}

/* 0x00186b74 size 440 : the two creatures warlocks and priests call are as
 * strong as their summoner */
int CHAR_GetAttrFromSummonMonster(CHAR *pChar, int nAttr, int nValue)
{
    CHAR *pSummoner = CHAR_FindSummoner(pChar);

    if (pSummoner == NULL) {
        return nValue;
    }
    if (nAttr == 0x5e) { /* how much hate its damage causes, per mille */
        return 5000;
    }
    if (pChar->nID == 0x30) {
        switch (nAttr) {
        case CHAR_ATTR_DAMAGE_RESIST:
            return 70;
        case CHAR_ATTR_MAGIC_DAMAGE:
            return CHAR_GetAttr(pSummoner, 0x65) * (pSummoner->nLevel * 4 + 12) / 1000;
        case CHAR_ATTR_MAGIC_RESIST:
            return 180;
        case CHAR_ATTR_MAX_HP:
            return pSummoner->nLevel * 90 + 800;
        }
    } else if (pChar->nID == 0x31) {
        switch (nAttr) {
        case CHAR_ATTR_DAMAGE:
            return pSummoner->nLevel * 3 + 9;
        case CHAR_ATTR_DAMAGE_RESIST:
            return 250;
        case CHAR_ATTR_MAGIC_RESIST:
            return 120;
        case CHAR_ATTR_MAX_HP:
            return (CHAR_GetAttr(pSummoner, 0x61) + 1000) * (pSummoner->nLevel * 120 + 1000) / 1000;
        }
    }
    return nValue;
}

/* 0x00187110 size 8 */
int CHAR_GetAttrFromControlMonster(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr;
    return nValue;
}

/* 0x00187128 size 8 */
int CHAR_GetAttrFromNetworkMine(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr;
    return nValue;
}

/* 0x00187130 size 8 */
int CHAR_GetAttrFromDifficultyMap(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr;
    return nValue;
}

/* 0x00187138 size 8 */
int CHAR_GetAttrFromGateKeeper(CHAR *pChar, int nAttr, int nValue)
{
    (void)pChar; (void)nAttr;
    return nValue;
}

/* 0x00187140 size 1180 */
void CHAR_UpdateAttrFromMonster(CHAR *pChar, int nAttr)
{
    const MONDATABASE_Record *pData = MONDATABASE_GET(pChar->nID);
    int bHard = (pChar->nTownFlags & CHAR_TOWNFLAG_HARD) != 0;
    int nValue = pChar->aAttr[nAttr];
    int aParam[2];

    switch (nAttr) {
    case CHAR_ATTR_CRITICAL_RATE:
        nValue = pData->nCriticalRate * 10;
        break;
    case CHAR_ATTR_CRITICAL_RESIST:
        nValue = pData->nCriticalResist * 10;
        break;
    case CHAR_ATTR_CRITICAL_DMG_RESIST:
        nValue = pData->nCriticalDamageResist * 10;
        break;
    case CHAR_ATTR_DAMAGE:
    case CHAR_ATTR_MAGIC_DAMAGE:
        nValue = bHard ? pData->nAttr04 * 120 / 100 : pData->nAttr04;
        break;
    case CHAR_ATTR_DAMAGE_RESIST:
        nValue = pData->nAttr07 * 10;
        break;
    case CHAR_ATTR_MAGIC_RESIST:
        nValue = pData->nMagicDamageResist * 10;
        break;
    case CHAR_ATTR_EVASION_RATE:
        nValue = pData->nEvasionRate * 10;
        break;
    case CHAR_ATTR_EVASION:
        nValue = pChar->nLevel + 10;
        break;
    case CHAR_ATTR_HIT:
        nValue = pChar->nLevel * 4 + 40;
        break;
    case CHAR_ATTR_SIGHT:
        nValue = pData->nAttr10;
        break;
    case CHAR_ATTR_MAX_HP:
        nValue = bHard ? (int)(pData->nAttr1E * 360) / 100 : (int)pData->nAttr1E;
        break;
    case CHAR_ATTR_MOVE_SPEED:
        nValue = pData->nAttr5B;
        break;
    case CHAR_ATTR_ATTACK_FRAME:
        nValue = pData->nAttr5D;
        break;
    }
    if (pChar->nStateMask >> CHARSTATE_SUMMONED & 1) {
        pChar->aAttr[nAttr] = CHAR_GetAttrFromSummonMonster(pChar, nAttr, nValue);
        return;
    }
    switch (nAttr) {
    case CHAR_ATTR_DAMAGE:
        if (PARTY_GetSize() >= 2) {
            aParam[0] = nValue;
            aParam[1] = PARTY_GetSize();
            nValue = EXPRESS_Calculate(EXPRESS_PARTY_MONSTER_DAMAGE, aParam, 2);
        }
        break;
    case CHAR_ATTR_MAX_HP:
        if (PARTY_GetSize() >= 2 && nValue <= 99999999) {
            aParam[0] = nValue;
            aParam[1] = PARTY_GetSize();
            nValue = EXPRESS_Calculate(EXPRESS_PARTY_MONSTER_HP, aParam, 2);
        }
        if (MASTERMODE_IsFoe(pChar) && nValue <= 99999999) { /* PORT */
            nValue = MASTERMODE_GetLife(nValue);
        }
        break;
    case CHAR_ATTR_SIGHT:
        nValue += pChar->nLevel - PLAYER_pMainPlayer->nLevel;
        if (nValue < 4) {
            nValue = 4;
        } else if (nValue > pChar->aAttr[nAttr] + 8) { /* the default + 8 */
            nValue = pChar->aAttr[nAttr] + 8;
        }
        if (MASTERMODE_IsFoe(pChar)) { /* PORT */
            nValue *= 2;
        }
        break;
    case CHAR_ATTR_MOVE_SPEED:
        nValue += pChar->nLevel - PLAYER_pMainPlayer->nLevel;
        if (nValue > 8) {
            nValue = 8;
        } else if (nValue < 5) {
            nValue = 4;
        }
        nValue = BOSSSOLO_GetMoveSpeed(pChar, nValue); /* PORT */
        break;
    case CHAR_ATTR_ATTACK_FRAME:
        nValue = BOSSSOLO_GetAttackFrame(pChar, nValue); /* PORT */
        break;
    }
    pChar->aAttr[nAttr] = nValue;
}

/* 0x001875dc size 864 */
void CHAR_UpdateAttr(CHAR *pChar, int nAttr)
{
    pChar->aAttr[nAttr] = CHARSYSTEM_GetDefaultAttributeValue(pChar->nType, nAttr);
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        CHAR_UpdateAttrFromMonster(pChar, nAttr);
    } else {
        int nLevel = pChar->nLevel;

        if (nAttr == CHAR_ATTR_MAX_HP) {
            pChar->aAttr[nAttr] = EXPRESS_Calculate(EXPRESS_MAX_HP, &nLevel, 1);
        } else if (nAttr == CHAR_ATTR_HP_REGEN) {
            pChar->aAttr[nAttr] = EXPRESS_Calculate(EXPRESS_HP_REGEN, &nLevel, 1);
        }
        for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
            CHAR_UpdateAttrFromEquip(pChar, nAttr, i);
        }
        CHAR_UpdateAttrFromStat(pChar, nAttr);
        for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
            CHAR_UpdateAttrFromEquipOpt(pChar, nAttr, i);
        }
        CHAR_UpdateAttrFromSkill(pChar, nAttr);
        CHAR_UpdateAttrFromMercenaryGroupSkill(pChar, nAttr);
        ARMORTRAIT_ChangeAttr(pChar, nAttr); /* PORT */
    }
    CHAR_UpdateAttrFromBuff(pChar, nAttr);
    if (nAttr == CHAR_ATTR_MAGIC_RESIST || nAttr == CHAR_ATTR_EVASION_RATE) {
        if (pChar->aAttr[nAttr] > RATE_LIMIT) {
            pChar->aAttr[nAttr] = RATE_LIMIT;
        }
    } else if (nAttr == CHAR_ATTR_MOVE_SPEED && pChar->bOnWater) {
        pChar->aAttr[nAttr] >>= 1;
    }
}

/* 0x00186d58 size 952 */
int CHAR_GetAttr(CHAR *pChar, int nAttr)
{
    int *pnValue = &pChar->aAttr[nAttr];

    if (CHAR_IsAttrUpdated(pChar, nAttr)) {
        return *pnValue;
    }
    CHAR_UpdateAttr(pChar, nAttr);
    CHAR_SetAttrUpdated(pChar, nAttr);
    switch (nAttr) {
    case CHAR_ATTR_CRITICAL_RESIST:
    case CHAR_ATTR_DAMAGE_RESIST:
    case 0x32:
        return *pnValue; /* may be negative */
    case CHAR_ATTR_MAGIC_RESIST:
        if (*pnValue > RATE_LIMIT) {
            *pnValue = RATE_LIMIT;
        }
        return *pnValue; /* this one too */
    case CHAR_ATTR_EVASION_RATE:
        if (*pnValue > RATE_LIMIT) {
            *pnValue = RATE_LIMIT;
        }
        break;
    case CHAR_ATTR_SHIELD_BLOCK_RATE: {
        const ITEM *pItem = CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND);

        if (pItem == NULL || !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_SHIELD)) {
            *pnValue = 0;
        }
        break;
    }
    case CHAR_ATTR_MAX_HP:
        if (pChar->nLife > *pnValue) {
            pChar->nLife = *pnValue;
        }
        break;
    case CHAR_ATTR_MAX_MP:
        if (pChar->nMana > *pnValue) {
            pChar->nMana = *pnValue;
        }
        break;
    case CHAR_ATTR_BEST_DAMAGE: {
        int nDamage = CHAR_GetNormalDamage(pChar);
        int nMagicDamage = CHAR_GetNormalMagicDamage(pChar);

        *pnValue = nMagicDamage < nDamage ? nDamage : nMagicDamage;
        break;
    }
    }
    if (*pnValue < 0) {
        *pnValue = 0;
    }
    return *pnValue;
}

/* 0x00199c48 size 56 */
int CHAR_GetAttrEx(CHAR *pChar, int nAttr, int nKind)
{
    if (nKind == 0x6e) {
        CHAR *pSummoner = CHAR_FindSummoner(pChar);

        if (pSummoner != NULL) {
            return CHAR_GetAttr(pSummoner, nAttr);
        }
    }
    return CHAR_GetAttr(pChar, nAttr);
}

/* 0x00187b64 size 148 */
int CHAR_GetSight(CHAR *pChar)
{
    int nSight = CHAR_GetAttr(pChar, CHAR_ATTR_SIGHT);

    return nSight + CHAR_GetAttr(pChar, CHAR_ATTR_ACT_RANGE);
}

/* ---- what has to be worked out again --------------------------------------- */

/* 0x00187bf8 size 268 */
void CHAR_ResetAttrFromStat(CHAR *pChar, int nStat)
{
    for (int i = 0; i < STATUSBASE_nRecordCount; i++) {
        const STATUSBASE_Record *pRow = STATUSBASE_GET(i);

        if ((pRow->nStat & 0x7f) == nStat && CHAR_CheckCondition(pChar, pRow->nCondition)) {
            CHAR_ResetAttrUpdated(pChar, pRow->nAttr);
        }
    }
}

/* 0x00187f98 size 212 */
void CHAR_ResetAttrFromActData(CHAR *pChar, const uint8_t *pActData)
{
    const ACTDATABASE_Record *pData = (const ACTDATABASE_Record *)pActData;

    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if (pUnit->nType == ACTUNIT_ATTR) {
            CHAR_ResetAttrUpdated(pChar, pUnit->nBuffID);
        }
    }
}

/* 0x001868c4 size 300 */
void CHAR_InitializeFromSkill(CHAR *pChar, int nActID)
{
    const ACTDATABASE_Record *pData;

    if (pChar == NULL || nActID < 0 || nActID >= ACTDATABASE_nRecordCount) {
        return;
    }
    pData = ACTDATABASE_GET(nActID);
    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if (pUnit->nType == ACTUNIT_STAT) {
            CHAR_SetCalculateStatusOn(pChar, pUnit->nBuffID);
        } else if (pUnit->nType == ACTUNIT_ATTR) {
            CHAR_ResetAttrUpdated(pChar, pUnit->nBuffID);
        }
    }
}

/* 0x00188958 size 904 : pItem was put into the slot or taken out of it */
void CHAR_InitializeFromEquip(CHAR *pChar, ITEM *pItem, int nSlot)
{
    const ITEMCLASSBASE_Record *pClass;

    CHAR_MakeDefaultAttack(pChar);
    CHAR_UpdateActionInfoAll(pChar);
    CHAR_UpdateCostumePieceIndex(pChar);
    if (pItem == NULL) {
        return;
    }
    ARMORTRAIT_ResetAttr(pChar); /* PORT */
    pClass = ITEM_GetClass(pItem);
    if (pClass->nFlags & ITEMCLASS_WEAPON) {
        if (nSlot == CHAR_EQUIP_OFFHAND) {
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_LEFT_DAMAGE_RATE);
        } else if (nSlot == CHAR_EQUIP_WEAPON) {
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAGIC_DAMAGE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_ATTACK_FRAME);
        }
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_WEAPON_BLOCK_RATE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_CRITICAL_RATE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_CRITICAL_DMG);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE_RATE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAGIC_DAMAGE_RATE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_HIT_RATE);
        CHAR_ResetAttrUpdated(pChar, 0x6f);
    } else if (pClass->nFlags & ITEMCLASS_ARMOUR) {
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_CRITICAL_RESIST);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE_RESIST);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAGIC_RESIST);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_EVASION_RATE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_EVASION);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DEFENSE);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_WEAPON_BLOCK_RATE);
        if (pClass->nFlags & ITEMCLASS_SHIELD) {
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_SHIELD_BLOCK_RATE);
        }
        if (pClass->nEquipSlot == CHAR_EQUIP_BODY) {
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DEFENSE_RATE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAGIC_DAMAGE_RATE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_CRITICAL_RATE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE_RATE);
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_LEFT_DAMAGE_RATE);
        }
    }
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const ITEMOPTINFOBASE_Record *pInfo = ITEMOPTINFOBASE_GET(UTIL_GetBitValue(pOption->nInfo, 6, 0));

        if (pInfo->nKind == 0) {
            CHAR_SetCalculateStatusOn(pChar, pInfo->nAttr);
            CHAR_ResetAttrFromStat(pChar, pInfo->nAttr);
        } else if (pInfo->nKind == 1) {
            CHAR_ResetAttrUpdated(pChar, pInfo->nAttr);
        }
    }
}

/* ---- damage and defense ---------------------------------------------------- */

/* 0x0018793c size 296 */
int CHAR_GetNormalDamage(CHAR *pChar)
{
    int nDamage = CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE);
    int nRate = CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE_RATE);

    if (CHAR_GetAttr(pChar, 0x6a) > 0) {
        nRate += CHAR_GetAttr(pChar, 0x6d);
    }
    return (nRate + 1000) * nDamage / 1000;
}

/* 0x00187a64 size 256 */
int CHAR_GetNormalMagicDamage(CHAR *pChar)
{
    int nDamage = CHAR_GetAttr(pChar, CHAR_ATTR_MAGIC_DAMAGE);

    return (CHAR_GetAttr(pChar, CHAR_ATTR_MAGIC_DAMAGE_RATE) + 1000) * nDamage / 1000;
}

/* 0x00191c44 size 32 */
int CHAR_GetBestNormalDamage(CHAR *pChar)
{
    if (pChar == NULL) {
        return 0;
    }
    if (pChar->nClass == CHAR_CLASS_WARLOCK || pChar->nClass == CHAR_CLASS_PRIEST) {
        return CHAR_GetNormalMagicDamage(pChar);
    }
    return CHAR_GetNormalDamage(pChar);
}

/* 0x00199844 size 140 : rolls 80 to 120 percent */
int CHAR_GetPhysicalDamage(CHAR *pChar)
{
    int nDamage = CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE);

    return MATH_GetRandom(nDamage * 80 / 100, nDamage * 120 / 100);
}

/* 0x001998d0 size 140 */
int CHAR_GetMagicalDamage(CHAR *pChar)
{
    int nDamage = CHAR_GetAttr(pChar, CHAR_ATTR_MAGIC_DAMAGE);

    return MATH_GetRandom(nDamage * 80 / 100, nDamage * 120 / 100);
}

/* 0x00199c80 size 144 : of the second weapon, nDamage is that of the first */
int CHAR_GetLeftDamage(CHAR *pChar, int nDamage)
{
    const ITEM *pRight = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);
    const ITEM *pLeft = CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND);

    if (pRight != NULL) {
        nDamage -= ITEM_GetDamage(pRight);
    }
    nDamage >>= 1;
    return pLeft != NULL ? nDamage + ITEM_GetDamage(pLeft) : nDamage;
}

/* 0x0019995c size 320 : per mille */
int CHAR_GetDisplayDamageReduceRate(CHAR *pChar)
{
    int nDefense = CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE);
    int aParam[2];

    aParam[0] = (CHAR_GetAttr(pChar, CHAR_ATTR_DEFENSE_RATE) + 1000) * nDefense / 1000;
    aParam[1] = pChar->nLevel;
    return EXPRESS_Calculate(EXPRESS_DAMAGE_REDUCE, aParam, 2) + CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE_RESIST);
}

/* 0x0019142c size 452 */
int CHAR_CalcPhysicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    int nReduce = CHAR_GetDisplayDamageReduceRate(pTarget);
    int nPierce = CHAR_GetAttr(pTarget, 0x51);

    (void)pChar;
    if (nPierce > 0) {
        nReduce -= nPierce * nReduce / 1000;
    }
    return (1000 - nReduce) * nDamage / 1000;
}

/* 0x001915f0 size 128 */
int CHAR_CalcMagicalDefense(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    (void)pChar;
    return (1000 - CHAR_GetAttr(pTarget, CHAR_ATTR_MAGIC_RESIST)) * nDamage / 1000;
}

/* 0x00191670 size 208 */
int CHAR_GetCriticalDamage(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    int nRate = MATH_Max(1000 - CHAR_GetAttr(pTarget, CHAR_ATTR_CRITICAL_DMG_RESIST), 0);

    return (CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_DMG) + nRate) * nDamage / 1000 + nDamage;
}

/* 0x00192960 size 272 */
int CHAR_GetHitRate1000(CHAR *pChar, CHAR *pTarget)
{
    int nEvasion = pTarget != NULL ? CHAR_GetAttr(pTarget, CHAR_ATTR_EVASION) : pChar->nLevel + 10;
    int nHit = CHAR_GetAttr(pChar, CHAR_ATTR_HIT);
    int nRate = CHAR_GetAttr(pChar, CHAR_ATTR_HIT_RATE);

    return (nHit * 1000 + 20000) / (nEvasion + nHit + 25) + nRate + 100;
}

/* 0x00199b90 size 184 */
int CHAR_GetNormalHitRate1000(CHAR *pChar)
{
    return CHAR_GetHitRate1000(pChar, NULL);
}

/* 0x00199a9c size 220 */
int CHAR_GetNormalEvasionRate1000(CHAR *pChar)
{
    int nLevel = pChar->nLevel;
    int nEvasion = CHAR_GetAttr(pChar, CHAR_ATTR_EVASION);
    int nRate = CHAR_GetAttr(pChar, CHAR_ATTR_EVASION_RATE);

    nRate += 1000 - (nLevel * 5000 + 1000000) / (nLevel * 5 + nEvasion + 1200);
    CHAR_SetEvasionLimit(&nRate);
    return nRate;
}

/* 0x00199b78 size 24 */
void CHAR_SetEvasionLimit(int *pnRate)
{
    if (*pnRate > RATE_LIMIT) {
        *pnRate = RATE_LIMIT;
    }
}

/* ---- stats ------------------------------------------------------------------ */

/* 0x00186574 size 60 */
int CHAR_GetStat(CHAR *pChar, int nStat)
{
    return pChar->aStatBase[nStat] + pChar->aStatMain[nStat] + pChar->aStatBonus[nStat] +
           CHAR_GetStatSub(pChar, nStat);
}

/* 0x00197f8c size 12 */
int CHAR_GetStatBase(const CHAR *pChar, int nStat)
{
    return pChar->aStatBase[nStat];
}

/* 0x00189474 size 12 */
int CHAR_GetStatMain(const CHAR *pChar, int nStat)
{
    return pChar->aStatMain[nStat];
}

/* 0x00197f98 size 12 */
int CHAR_GetStatBonus(const CHAR *pChar, int nStat)
{
    return pChar->aStatBonus[nStat];
}

/* 0x00197fa4 size 388 */
int CHAR_GetStatSub(CHAR *pChar, int nStat)
{
    if (CHAR_IsCalculateStatusOn(pChar, nStat)) {
        CHAR_CalculateStatus(pChar, nStat);
        CHAR_SetCalculateStatusOff(pChar, nStat);
    }
    return pChar->aStatSub[nStat];
}

/* 0x00198128 size 96 */
int CHAR_GetStatWithoutBase(CHAR *pChar, int nStat)
{
    CHAR_CheckSecure(pChar);
    return pChar->aStatMain[nStat] + pChar->aStatBonus[nStat] + CHAR_GetStatSub(pChar, nStat);
}

/* 0x001987f0 size 88 */
void CHAR_SetStatBase(CHAR *pChar, int nStat, int nValue)
{
    CHAR_CheckSecure(pChar);
    pChar->aStatBase[nStat] = (int8_t)nValue;
    CHAR_ResetAttrFromStat(pChar, nStat);
    SV_MainCharacterSet(pChar);
}

/* 0x0018941c size 88 */
void CHAR_SetStatMain(CHAR *pChar, int nStat, int nValue)
{
    CHAR_CheckSecure(pChar);
    pChar->aStatMain[nStat] = (int16_t)nValue;
    CHAR_ResetAttrFromStat(pChar, nStat);
    SV_MainCharacterSet(pChar);
}

/* 0x00198848 size 88 */
void CHAR_SetStatBonus(CHAR *pChar, int nStat, int nValue)
{
    CHAR_CheckSecure(pChar);
    pChar->aStatBonus[nStat] = (int8_t)nValue;
    CHAR_ResetAttrFromStat(pChar, nStat);
    SV_MainCharacterSet(pChar);
}

/* 0x001988a0 size 88 */
void CHAR_SetStatSub(CHAR *pChar, int nStat, int nValue)
{
    CHAR_CheckSecure(pChar);
    pChar->aStatSub[nStat] = (int16_t)nValue;
    CHAR_ResetAttrFromStat(pChar, nStat);
    SV_MainCharacterSet(pChar);
}

/* 0x00198188 size 16 */
int CHAR_IsCalculateStatusOn(const CHAR *pChar, int nStat)
{
    return pChar->nCalculateStat >> nStat & 1;
}

/* 0x001869f0 size 24 */
void CHAR_SetCalculateStatusOn(CHAR *pChar, int nStat)
{
    pChar->nCalculateStat |= (uint8_t)(1 << nStat);
}

/* 0x001982dc size 24 */
void CHAR_SetCalculateStatusOff(CHAR *pChar, int nStat)
{
    pChar->nCalculateStat &= (uint8_t)~(1 << nStat);
}

/* 0x00198198 size 324 */
void CHAR_CalculateStatus(CHAR *pChar, int nStat)
{
    CHAR_CheckSecure(pChar);
    pChar->aStatSub[nStat] = 0;
    CHAR_CalculateStatusFromEquip(pChar, nStat);
    CHAR_CalculateStatusFromSkill(pChar, nStat);
    CHAR_CalculateStatusFromBuff(pChar, nStat);
    SV_MainCharacterSet(pChar);
}

/* 0x001982f4 size 172 */
void CHAR_CalculateStatusFromEquip(CHAR *pChar, int nStat)
{
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        CHAR_CalculateStatusFromEquipDetail(pChar, nStat, CHAR_GetEquipItem(pChar, i));
    }
}

/* 0x00198470 size 104 : the first five item options are the stats */
void CHAR_CalculateStatusFromEquipDetail(CHAR *pChar, int nStat, ITEM *pItem)
{
    if (pItem == NULL) {
        return;
    }
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        if (UTIL_GetBitValue(pOption->nInfo, 6, 0) == nStat) {
            pChar->aStatSub[nStat] = (int16_t)(pChar->aStatSub[nStat] + pOption->nValue);
        }
    }
}

/* 0x001983a0 size 136 */
void CHAR_CalculateStatusFromSkill(CHAR *pChar, int nStat)
{
    for (ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        if (ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_SKILL) {
            CHAR_CalculateStatusFromSkillDetail(pChar, nStat, pAct);
        }
    }
}

/* 0x001984d8 size 432 : no skill of version 1.4.2 has such a unit */
void CHAR_CalculateStatusFromSkillDetail(CHAR *pChar, int nStat, ACT *pAct)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(pAct->nID);
    int aParam[2];
    int nValue = pChar->aStatSub[nStat];

    if (!CHAR_CheckCondition(pChar, pData->nCondition)) {
        return;
    }
    aParam[0] = pAct->nLevel;
    aParam[1] = pData->nLevelStep >= 0 ? SKILLTRAINBASE_GET(pData->nLevelStep)->nNeedLevel : 0;
    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if (pUnit->nType == ACTUNIT_STAT && pUnit->nBuffID == nStat &&
            CHAR_CheckCondition(pChar, pUnit->nCondition)) {
            nValue = UTIL_Calculate(pUnit->nCalcOp, nValue,
                                    CAL_Calculate(MEMORYTEXT_GetText_E(pUnit->nExpr1), aParam, 2));
        }
    }
    pChar->aStatSub[nStat] = (int16_t)nValue;
}

/* 0x00198428 size 72 */
void CHAR_CalculateStatusFromBuff(CHAR *pChar, int nStat)
{
    for (BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pBuff = pBuff->pNext) {
        CHAR_CalculateStatusFromBuffDetail(pChar, nStat, pBuff);
    }
}

/* 0x00198688 size 360 : no buff of version 1.4.2 has such a unit. The original
 * would go wrong if one had: it looks the buff up in ACTDATABASE and takes the
 * formula from behind the end of the unit. */
void CHAR_CalculateStatusFromBuffDetail(CHAR *pChar, int nStat, BUFF *pBuff)
{
    const BUFFDATABASE_Record *pData = BUFFDATABASE_GET(pBuff->nID);
    int nValue = pChar->aStatSub[nStat];

    for (int i = 0; i < pData->nBuffUnitCount; i++) {
        const BUFFUNITBASE_Record *pUnit = BUFFUNITBASE_GET(pData->nBuffUnitStart + i);

        if (pUnit->nType == 1 && pUnit->nAttr == nStat) {
            nValue = UTIL_Calculate(pUnit->nCalcOp, nValue,
                                    CAL_Calculate(MEMORYTEXT_GetText_E(pUnit->nValueExpr), &pBuff->nLevel, 1) *
                                        pBuff->nStack);
        }
    }
    pChar->aStatSub[nStat] = (int16_t)nValue;
}

/* 0x001a2af4 size 412 : takes the points back */
void CHAR_InitializeStatus(CHAR *pChar)
{
    static const int s_aOneLevel[2] = { 1, 2 };

    if (pChar == NULL) {
        return;
    }
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatMain(pChar, i, 0);
    }
    pChar->nStatusPoint =
        (uint16_t)((pChar->nLevel - 1) * EXPRESS_Calculate(EXPRESS_STATUS_POINT, s_aOneLevel, 2));
    if (PLAYER_pMainPlayer != NULL) {
        SV_TStatPointSet(PLAYER_pMainPlayer->nStatusPoint);
    }
}

/* ---- level and experience ---------------------------------------------------- */

/* 0x0018577c size 8 */
int CHAR_GetExperience(const CHAR *pChar)
{
    return (int)pChar->nExperience;
}

/* 0x00185784 size 12 */
void CHAR_SetExperience(CHAR *pChar, int nExperience)
{
    pChar->nExperience = nExperience;
}

/* The experience it takes to leave nLevel (name invented) */
static int CHAR_CalculateNextExperience(const CHAR *pChar, int nLevel)
{
    return EXPRESS_Calculate(PLAYER_pMainPlayer != pChar ? EXPRESS_NEXT_EXP_OTHER : EXPRESS_NEXT_EXP_HERO,
                             &nLevel, 1);
}

/* 0x00185790 size 180 */
int CHAR_GetNextExperience(CHAR *pChar)
{
    if (pChar->nNextExperience == 0) {
        pChar->nNextExperience = CHAR_CalculateNextExperience(pChar, pChar->nLevel);
    }
    return (int)pChar->nNextExperience;
}

/* 0x00185844 size 12 */
void CHAR_SetNextExperience(CHAR *pChar, int nExperience)
{
    pChar->nNextExperience = nExperience;
}

/* 0x00187d04 size 660 : everybody but the hero gets the stat points of the
 * levels according to the class */
void CHAR_InitializeFromLevel(CHAR *pChar, int nLevel)
{
    /* DAT_000b3936: what a pattern gives in five successive levels */
    static const uint8_t s_aLevelPattern[5][5] = {
        { 0, 0, 0, 0, 1 }, { 0, 1, 0, 1, 0 }, { 1, 0, 1, 1, 0 }, { 1, 1, 1, 0, 1 }, { 1, 1, 1, 1, 1 },
    };
    const CHARCLASSBASE_Record *pClass;

    CHAR_CheckSecure(pChar);
    for (int i = 0; i < STATUSBASE_nRecordCount; i++) {
        const STATUSBASE_Record *pRow = STATUSBASE_GET(i);

        if ((pRow->nStat & 0x80) && CHAR_CheckCondition(pChar, pRow->nCondition)) {
            CHAR_ResetAttrUpdated(pChar, pRow->nAttr);
        }
    }
    CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_HP_REGEN);
    CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAX_HP);
    if (pChar->nMercenarySlot == CHARSYSTEM_nHeroMercenarySlot) {
        return;
    }
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        pChar->aStatMain[i] = 0;
    }
    pClass = CHARCLASSBASE_GET(pChar->nClass);
    for (int n = 0; n < nLevel; n++) {
        for (int i = 0; i < pClass->nStatusAssignCount; i++) {
            const STATUSASSIGNBASE_Record *pRow = STATUSASSIGNBASE_GET(pClass->nStatusAssignStart + i);

            pChar->aStatMain[pRow->nStat] += s_aLevelPattern[pRow->nPattern][n % 5];
        }
    }
    SV_MainCharacterSet(pChar);
}

/* 0x00189480 size 572 */
int CHAR_SetLevel(CHAR *pChar, int nLevel)
{
    int nOldLevel;

    if (pChar == NULL || nLevel < pChar->nLevel) {
        return 0;
    }
    nOldLevel = pChar->nLevel;
    pChar->nLevel = (uint8_t)nLevel;
    pChar->nNextExperience = 0;
    CHAR_InitializeFromLevel(pChar, nLevel);
    if (nLevel > nOldLevel && pChar->nMercenarySlot == CHARSYSTEM_nHeroMercenarySlot) {
        int aParam[2] = { nOldLevel, nLevel };

        if (!SV_TSkillPointGet(PLAYER_pMainPlayer->nSkillPoint) ||
            !SV_TStatPointGet(PLAYER_pMainPlayer->nStatusPoint)) {
            CS_knlExit(0);
        }
        pChar->nStatusPoint = (uint16_t)(pChar->nStatusPoint + EXPRESS_Calculate(EXPRESS_STATUS_POINT, aParam, 2));
        pChar->nSkillPoint = (uint8_t)(pChar->nSkillPoint + EXPRESS_Calculate(EXPRESS_SKILL_POINT, aParam, 2));
        SV_TStatPointSet(PLAYER_pMainPlayer->nStatusPoint);
        SV_TSkillPointSet(PLAYER_pMainPlayer->nSkillPoint);
    }
    if (PLAYER_pMainPlayer == pChar) {
        if (nLevel >= 10) {
            UnlockAchievement("CgkI18jg34wPEAIQAw");
        }
        if (nLevel >= 50) {
            UnlockAchievement("CgkI18jg34wPEAIQBA");
        }
        if (nLevel >= 105) { /* once the highest */
            UnlockAchievement("CgkI18jg34wPEAIQBQ");
        }
        ACHIEVEMENTS_OnLevel(nLevel); /* PORT: the levels between them */
    }
    pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    return 1;
}

/* 0x00188ffc size 1056 */
void CHAR_AddExperience(CHAR *pChar, int nExperience, int bShow)
{
    const int nMaxLevel = CHAR_LEVEL_MAX; /* PORT: 105 in the original */
    int nLevel = pChar->nLevel;
    int nTotal;
    int nUsed = 0;
    int nNext;

    if (pChar->nLife < 1 || nLevel >= nMaxLevel) {
        return;
    }
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x85, 0)) {
        nExperience += nExperience / 50;
    }
    nTotal = nExperience + (int)pChar->nExperience;
    if (nExperience < 0) {
        pChar->nExperience = MATH_Max(nTotal, 0);
        return;
    }
    nNext = CHAR_CalculateNextExperience(pChar, nLevel);
    while (nTotal >= nNext) {
        nUsed += nNext;
        nTotal -= nNext;
        nLevel++;
        nNext = CHAR_CalculateNextExperience(pChar, nLevel);
    }
    if (nLevel >= nMaxLevel) {
        nLevel = nMaxLevel;
        nTotal = 0;
    }
    if (nLevel > pChar->nLevel) {
        if (pChar->nMercenarySlot != 0) {
            if (nLevel > PLAYER_pMainPlayer->nLevel) { /* nobody overtakes the hero */
                pChar->nExperience = nUsed;
                return;
            }
            MERCENARYSYSTEM_UpdateSkillLevel(pChar, nLevel);
            if (STATUSDICE_RollRevision(pChar->nClass, nLevel, UTIL_GetBitValue(pChar->nDisplayFlags, 2, 4) > 1)) {
                for (int i = 0; i < CHAR_STAT_COUNT; i++) {
                    CHAR_SetStatMain(pChar, i, pChar->aStatMain[i] + STATUSDICE_nStatus[i]);
                }
            }
        }
        CHAR_SetLevel(pChar, nLevel);
        if (PLAYER_pMainPlayer == pChar) {
            Flurry_EventMainCharacterLevel();
        }
        Flurry_EventCharacterLevel();
        CHAR_AddActEffect(pChar, pChar, 0x21f);
        CHAR_AddActEffect(pChar, pChar, 0x226);
        CHAR_AddActEffect(pChar, pChar, 0x14);
        if (bShow) {
            SOUNDSYSTEM_Play(0x3b);
        }
        if (t_levelupsaveinfo == 0 && nLevel == 2) {
            if (tutorialstate != 7) {
                Tutorialaddstate(tutorialstate);
                tutorialstate = 7;
            }
            tutorialdraw = 1;
        }
    }
    pChar->nExperience = nTotal;
}
