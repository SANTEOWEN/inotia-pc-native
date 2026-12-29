/* char_buff.c - CHAR: buffs (BUFFDATABASE, a list of BUFFUNITBASE each) and
 * states (CHARACTERSTATEBASE: stun, sleep, summoned, ...). */
#include <stddef.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/sys/math.h"

/* BUFFUNITBASE nType. CHAR_InitializeFromBuff handles those that work once,
 * CHAR_ApplyDot those that work at every tick. */
enum {
    BUFFUNIT_ATTR          = 0,
    BUFFUNIT_STAT          = 1,
    BUFFUNIT_LIFE          = 2, /* both */
    BUFFUNIT_MANA          = 3, /* both */
    BUFFUNIT_STATE         = 4,
    BUFFUNIT_HATE          = 5,
    BUFFUNIT_RATE          = 6, /* of the most life or mana */
    BUFFUNIT_CANCEL        = 7, /* ends another buff */
    BUFFUNIT_DRAIN         = 8, /* tick: life goes to the caster */
    BUFFUNIT_COLOR         = 9,
    BUFFUNIT_CASTER_EFFECT = 10, /* tick */
    BUFFUNIT_HEAL          = 12, /* tick: by an attribute of the caster */
    BUFFUNIT_CASTER_MANA   = 13, /* tick */
    BUFFUNIT_EFFECT        = 14, /* tick */
    BUFFUNIT_ATTR2         = 15,
    BUFFUNIT_ATTR_DAMAGE   = 16, /* tick: by an attribute of the caster */
    BUFFUNIT_SET_ATTR      = 17, /* tick */
    BUFFUNIT_CLASS_DAMAGE  = 18, /* tick: by the caster's damage, physical or magic by class */
    BUFFUNIT_DAMAGE        = 19  /* tick: by the caster's damage, nAttr says which */
};

/* BUFFDATABASE nType */
#define BUFFTYPE_BAD  0x01 /* CHAR_RemoveBadState takes it away */
#define BUFFTYPE_TICK 0x02
#define BUFFTYPE_STACK(nType) ((nType) >> 2) /* how often it adds up */

#define EFFECT_LIFE_DRAIN 0xc4

/* ---- buffs ------------------------------------------------------------------------ */
/* 0x00190a60 size 32 */
BUFF *CHAR_FindBuff(CHAR *pChar, int nBuffID)
{
    BUFF *pBuff = pChar->pBuffList;

    while (pBuff != NULL && pBuff->nID != nBuffID) {
        pBuff = pBuff->pNext;
    }
    return pBuff;
}

/* 0x00195e0c size 64 */
void CHAR_AddBuff(CHAR *pChar, BUFF *pBuff)
{
    if (pChar != NULL && pBuff != NULL) {
        BUFFPOOL_AddHead(&pChar->pBuffList, pBuff);
        CHAR_InitializeFromBuff(pChar, pBuff, 1);
    }
}

/* PORT: the skill of a buff whose duration the original rounds to seconds, -1 for any other buff */
static int char_GetSkillOfBuff(int nBuffID)
{
    switch (nBuffID) {
    case 0x05: return 27; /* Guardian of Darkness */
    case BUFF_WHIST: return ACT_WHIST;
    case 0x15: return 45; /* Dark Sense */
    case 0x16: return 48; /* Deep Breath */
    case 0x19: return 83; /* Celestial Armor */
    case 0x20: return 98; /* Net Shackles */
    case 0x2a: return 72; /* Storm of Frenzy */
    default:   return -1;
    }
}

/* PORT: a formula of a buff with the level of its skill */
static int char_CalculateBuff(const CHAR *pCaster, int nBuffID, int nLevel, int nText)
{
    const char *szExpr = MEMORYTEXT_GetText_E(nText);
    const int nActID = char_GetSkillOfBuff(nBuffID);
    int aParam[4];

    BUFFSYSTEM_GetBuffParam(nLevel, aParam);
    if (nActID < 0 || pCaster == NULL || pCaster->nType != CHAR_TYPE_PLAYER ||
        aParam[0] != SKILLTRAINBASE_GET(ACTDATABASE_GET(nActID)->nLevelStep)->nNeedLevel) {
        return CAL_Calculate(szExpr, aParam, 4);
    }
    return ACTSYSTEM_CalculateSkill(pCaster, nActID, szExpr, aParam);
}

/* PORT: BUFFUNIT_GetValue, but Dark Sense gets more evasion with the levels after the original last */
int CHAR_GetBuffUnitValue(const CHAR *pChar, const BUFF *pBuff, const BUFFUNITBASE_Record *pUnit)
{
    static const char s_szEvasion[] = "15 10*"; /* as in the description; the buff has it as 150 */
    int aParam[4];

    if (pBuff->nID != 0x15 || pUnit->nAttr != CHAR_ATTR_EVASION_RATE || pChar->nType != CHAR_TYPE_PLAYER) {
        return BUFFUNIT_GetValue(pUnit, pBuff->nLevel);
    }
    BUFFSYSTEM_GetBuffParam(pBuff->nLevel, aParam);
    return ACTSYSTEM_CalculateSkill(pChar, 45, s_szEvasion, aParam);
}

/* 0x00191c64 size 944 : pCaster gives pChar the buff; nLevel is the act and its
 * level (BUFF.nLevel). 0 when it cannot have it or has a better one. */
int CHAR_CreateBuff(CHAR *pCaster, CHAR *pChar, int nBuffID, int nLevel)
{
    const BUFFDATABASE_Record *pData;
    BUFF *pBuff;
    const BUFF *pOther;
    int nStack = 0;

    if (pChar == NULL || nBuffID < 0 || nBuffID >= BUFFDATABASE_nRecordCount) {
        return 0;
    }
    if (pChar->nType == CHAR_TYPE_MONSTER && MONDATABASE_GET(pChar->nID)->nSoundType == '!') {
        return 0; /* things */
    }
    if (nBuffID == 0x51) { /* always for one monster */
        pChar = CHARSYSTEM_Find(CHAR_TYPE_MONSTER, 0x164);
        if (pChar == NULL) {
            return 0;
        }
    }
    pBuff = CHAR_FindBuff(pChar, nBuffID);
    if (pBuff != NULL) {
        BUFF *pPrev = NULL;

        if (nLevel < pBuff->nLevel) {
            return 0;
        }
        for (BUFF *p = pChar->pBuffList; p != pBuff; p = p->pNext) {
            pPrev = p;
        }
        nStack = pBuff->nStack;
        CHAR_InitializeFromBuff(pChar, pBuff, 0);
        BUFFPOOL_RemoveNode(&pChar->pBuffList, pPrev, pBuff);
    }
    pBuff = BUFFPOOL_Allocate();
    if (pBuff == NULL) {
        return 0;
    }
    pData = BUFFDATABASE_GET(nBuffID);
    pBuff->nID = (uint16_t)nBuffID;
    pBuff->nDuration =
        (int16_t)(char_CalculateBuff(pCaster, nBuffID, nLevel, pData->nDurationExpr) * 15 / 10);
    switch (nBuffID) {
    case 0xe: /* as long as the caster has 0xc */
        pOther = CHAR_FindBuff(pCaster, 0xc);
        if (pOther != NULL) {
            pBuff->nDuration = pOther->nDuration;
        }
        break;
    case 0x14:
        if (CHAR_IsAttrPositive(pCaster, 0x39)) {
            pBuff->nDuration = (int16_t)(pBuff->nDuration + CHAR_GetAttr(pCaster, 0x39) * 15 / 10);
        }
        break;
    case 0x16:
        pOther = CHAR_FindBuff(pCaster, 0x14);
        if (pOther != NULL) {
            pBuff->nDuration = pOther->nDuration;
        }
        break;
    case 0x22:
        pBuff->nDuration = (int16_t)((CHAR_GetAttr(pCaster, 0x49) + 1000) * (uint16_t)pBuff->nDuration / 1000);
        break;
    default:
        break;
    }
    pBuff->nFrame = 0;
    pBuff->nLevel = nLevel;
    pBuff->pCaster = pCaster;
    if (nStack < BUFFTYPE_STACK(pData->nType)) {
        nStack++;
    }
    pBuff->nStack = (uint8_t)nStack;
    CHAR_AddBuff(pChar, pBuff);
    if (pData->nEffectID >= 0) {
        CHAR_AddActEffect(pCaster, pChar, pData->nEffectID);
    }
    return 1;
}

/* name invented: life or mana gained by a buff */
static void char_AddUnitValue(CHAR *pChar, const BUFFUNITBASE_Record *pUnit, int nBase, int nLevel, int nStack,
                              int bMana)
{
    int nChange = UTIL_Calculate(pUnit->nCalcOp, nBase, BUFFUNIT_GetValue(pUnit, nLevel) * nStack) - nBase;

    if (bMana) {
        CHAR_AddMana(pChar, nChange);
    } else {
        CHAR_AddLife(pChar, nChange);
    }
}

/* name invented: gives or takes the state of a BUFFUNIT_STATE */
static void char_InitializeStateFromBuff(CHAR *pChar, const BUFF *pBuff, int nState, int bOn)
{
    CHARSTATE *pState;

    if (bOn) {
        int nDuration = (uint16_t)pBuff->nDuration;

        /* bosses shake off states 0..3, 6 and 10 in half the time */
        if (pChar->nType == CHAR_TYPE_MONSTER && MONDATABASE_GET(pChar->nID)->nFlags != 0 &&
            (unsigned)nState < 11 && (0x44fu >> nState & 1) != 0) {
            nDuration >>= 1;
        }
        CHAR_SetCharState(pBuff->pCaster, pChar, nState, nDuration);
        pState = CHAR_FindCharState(pChar, nState);
        if (pState != NULL) {
            pState->nBuffID = (int16_t)pBuff->nID;
        }
    } else {
        pState = CHAR_FindCharState(pChar, nState);
        if (pState != NULL) {
            pState->nBuffID = -1; /* else CHAR_RemoveState would end the buff again */
        }
        CHAR_RemoveState(pChar, nState);
    }
}

/* 0x00195508 size 2308 : what changes when a buff begins (bOn) or ends */
void CHAR_InitializeFromBuff(CHAR *pChar, BUFF *pBuff, int bOn)
{
    const BUFFDATABASE_Record *pData;
    int nBuffID;
    int nLevel;
    int nStack;
    int nMaxLife;
    int nMaxMana;
    int bOnce;

    if (pChar == NULL || pBuff == NULL) {
        return;
    }
    nBuffID = pBuff->nID;
    nLevel = pBuff->nLevel;
    nStack = pBuff->nStack;
    pData = BUFFDATABASE_GET(nBuffID);
    nMaxLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    nMaxMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    bOnce = bOn && (pData->nType & BUFFTYPE_TICK) == 0;
    for (int i = 0; i < pData->nBuffUnitCount; i++) {
        const BUFFUNITBASE_Record *pUnit = BUFFUNITBASE_GET(pData->nBuffUnitStart + i);

        switch (pUnit->nType) {
        case BUFFUNIT_ATTR:
        case BUFFUNIT_ATTR2:
            CHAR_ResetAttrUpdated(pChar, pUnit->nAttr);
            break;
        case BUFFUNIT_STAT:
            CHAR_SetCalculateStatusOn(pChar, pUnit->nAttr);
            break;
        case BUFFUNIT_LIFE:
            if (bOnce) {
                char_AddUnitValue(pChar, pUnit, pChar->nLife, nLevel, nStack, 0);
            }
            break;
        case BUFFUNIT_MANA:
            if (bOnce) {
                char_AddUnitValue(pChar, pUnit, pChar->nMana, nLevel, nStack, 1);
            }
            break;
        case BUFFUNIT_STATE:
            char_InitializeStateFromBuff(pChar, pBuff, pUnit->nAttr, bOn);
            break;
        case BUFFUNIT_HATE:
            if (bOn) {
                HATESYSTEM_CalculateAll(pChar, pUnit->nCalcOp, BUFFUNIT_GetValue(pUnit, nLevel));
            }
            break;
        case BUFFUNIT_RATE:
            if (bOnce) {
                int bMana = pUnit->nAttr != CHAR_ATTR_MAX_HP;
                int nMax = bMana ? nMaxMana : nMaxLife;
                int nValue = UTIL_Calculate(pUnit->nCalcOp, nMax, BUFFUNIT_GetValue(pUnit, nLevel) * nStack);

                if (nValue > nMax) {
                    char_AddUnitValue(pChar, pUnit, nMax, nLevel, nStack, bMana);
                }
            }
            break;
        case BUFFUNIT_CANCEL:
            if (bOn && CHAR_FindBuff(pChar, pUnit->nAttr) != NULL) {
                CHAR_RemoveBuffbyID(pChar, pUnit->nAttr);
                return; /* as the original: units after it are skipped */
            }
            break;
        case BUFFUNIT_COLOR:
            if (bOn) {
                pChar->nColorRate = (int8_t)pUnit->nAttr;
            } else if (pChar->nColorRate == pUnit->nAttr) {
                pChar->nColorRate = -1;
                CHAR_InitializeColorRateByRemoveBuff(pChar, nBuffID);
            }
            break;
        default:
            break;
        }
    }
}

/* 0x0019f2b8 size 132 : the buff ends; the caller takes it off the list */
BUFF *CHAR_RemoveBuff(CHAR *pChar, BUFF *pBuff)
{
    if (pBuff->nID == BUFF_DOOM) {
        pChar->nLife = 0;
        CHAR_SetSituation(pChar, CHAR_STATE_DYING);
    }
    CHAR_InitializeFromBuff(pChar, pBuff, 0);
    return pBuff;
}

/* 0x00192d80 size 216 */
void CHAR_RemoveBuffbyID(CHAR *pChar, int nBuffID)
{
    BUFF *pPrev = NULL;

    if (pChar == NULL) {
        return;
    }
    for (BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pPrev = pBuff, pBuff = pBuff->pNext) {
        if (pBuff->nID == nBuffID) {
            CHAR_RemoveBuff(pChar, pBuff);
            BUFFPOOL_RemoveNode(&pChar->pBuffList, pPrev, pBuff);
            return;
        }
    }
}

/* 0x0019f8d4 size 188 : but 0x5b and 0x5c */
void CHAR_RemoveBuffAll(CHAR *pChar)
{
    BUFF *pPrev = NULL;
    BUFF *pBuff = pChar->pBuffList;

    while (pBuff != NULL) {
        if (pBuff->nID == 0x5b || pBuff->nID == 0x5c) {
            pPrev = pBuff;
            pBuff = pBuff->pNext;
        } else {
            CHAR_RemoveBuff(pChar, pBuff);
            /* PORT: the original always passes NULL for pPrev and so loses 0x5b
             * and 0x5c when a buff behind them ends */
            pBuff = BUFFPOOL_RemoveNode(&pChar->pBuffList, pPrev, pBuff);
        }
    }
}

/* 0x00196688 size 20 */
void CHAR_CancelBuff(CHAR *pChar, BUFF *pBuff)
{
    CHAR_InitializeFromBuff(pChar, pBuff, 0);
}

/* 0x00195e4c size 224 */
int CHAR_InitializeColorRateByBuffID(CHAR *pChar, int nBuffID)
{
    const BUFFDATABASE_Record *pData;

    if (pChar == NULL) {
        return 0;
    }
    pData = BUFFDATABASE_GET(nBuffID);
    for (int i = 0; i < pData->nBuffUnitCount; i++) {
        const BUFFUNITBASE_Record *pUnit = BUFFUNITBASE_GET(pData->nBuffUnitStart + i);

        if (pUnit->nType == BUFFUNIT_COLOR) {
            pChar->nColorRate = (int8_t)pUnit->nAttr;
            return 1;
        }
    }
    return 0;
}

/* 0x00195f2c size 260 : nBuffID ends; another one may bring its colour */
void CHAR_InitializeColorRateByRemoveBuff(CHAR *pChar, int nBuffID)
{
    for (const BUFF *pBuff = pChar->pBuffList; pBuff != NULL; pBuff = pBuff->pNext) {
        if (pBuff->nID != nBuffID && CHAR_InitializeColorRateByBuffID(pChar, pBuff->nID)) {
            return;
        }
    }
}

/* name invented: BUFFUNIT_DRAIN */
static void char_ApplyDrain(CHAR *pChar, const BUFF *pBuff, const BUFFUNITBASE_Record *pUnit)
{
    CHAR *pCaster = pBuff->pCaster;
    int nValue = BUFFUNIT_GetValue(pUnit, pBuff->nLevel) * pBuff->nStack;

    if (pBuff->nID == 9) {
        nValue = (CHAR_GetAttr(pCaster, CHAR_ATTR_MAGIC_DAMAGE) + CHAR_GetStat(pCaster, CHAR_STAT_INT) +
                  CHAR_GetStat(pCaster, CHAR_STAT_MEN) * 12 / 10) * nValue / 1000;
    }
    if (CHAR_IsAttrPositive(pCaster, 0x2a)) { /* shares it with the party */
        nValue = (CHAR_GetAttr(pCaster, 0x2a) + 1000) * nValue / 1000;
        for (int i = 0; i < PARTY_MAX; i++) {
            CHAR *pMember = PARTY_GetMember(i);

            if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL) {
                CHAR_AddLife(pMember, nValue);
                CHAR_AddEffect(pCaster, pMember, EFFECT_LIFE_DRAIN);
            }
        }
    } else {
        CHAR_AddLife(pCaster, nValue);
        CHAR_AddEffect(pCaster, pCaster, EFFECT_LIFE_DRAIN);
    }
    CHAR_AddDamage(pCaster, pChar, nValue, 8, 0);
}

/* PORT: some burns of Master Mode are different; else as in the original */
static void char_AddTickDamage(CHAR *pChar, const BUFF *pBuff, int nDamage)
{
    CHAR_AddDamage(pBuff->pCaster, pChar, MASTERMODE_GetTickDamage(pChar, pBuff, nDamage), 8, 0);
}

/* 0x0019669c size 1920 : a tick of a buff that works again and again */
void CHAR_ApplyDot(CHAR *pChar, BUFF *pBuff)
{
    const BUFFDATABASE_Record *pData;
    CHAR *pCaster;

    if (pChar == NULL || pBuff == NULL) {
        return;
    }
    pData = BUFFDATABASE_GET(pBuff->nID);
    if ((pData->nType & BUFFTYPE_TICK) == 0) {
        return;
    }
    pCaster = pBuff->pCaster;
    for (int i = 0; i < pData->nBuffUnitCount; i++) {
        const BUFFUNITBASE_Record *pUnit = BUFFUNITBASE_GET(pData->nBuffUnitStart + i);
        int nValue = BUFFUNIT_GetValue(pUnit, pBuff->nLevel) * pBuff->nStack;
        int nBase;

        switch (pUnit->nType) {
        case BUFFUNIT_LIFE:
            nBase = pChar->nLife;
            nValue = UTIL_Calculate(pUnit->nCalcOp, nBase, nValue);
            if (nValue > nBase) {
                CHAR_AddLife(pCaster, nValue - nBase); /* (sic) the caster */
            } else {
                CHAR_AddDamage(pCaster, pChar, nBase - nValue, 8, 0);
            }
            break;
        case BUFFUNIT_MANA:
            CHAR_AddMana(pChar, UTIL_Calculate(pUnit->nCalcOp, pChar->nMana, nValue) - pChar->nMana);
            break;
        case BUFFUNIT_CASTER_MANA:
            CHAR_AddMana(pCaster, UTIL_Calculate(pUnit->nCalcOp, pCaster->nMana, nValue) - pCaster->nMana);
            break;
        case BUFFUNIT_DRAIN:
            char_ApplyDrain(pChar, pBuff, pUnit);
            break;
        case BUFFUNIT_CASTER_EFFECT:
            CHAR_AddEffect(pCaster, pCaster, pUnit->nAttr);
            break;
        case BUFFUNIT_EFFECT:
            CHAR_AddEffect(pCaster, pChar, pUnit->nAttr);
            break;
        case BUFFUNIT_HEAL:
            nBase = CHAR_GetAttr(pCaster, pUnit->nAttr) * CHAR_GetAttr(pChar, 0x2d) / 1000;
            if (pBuff->nID == 0x18) {
                nBase += CHAR_GetStat(pCaster, CHAR_STAT_MEN) / 10;
            }
            CHAR_AddLife(pChar, UTIL_Calculate(pUnit->nCalcOp, nBase, nValue));
            break;
        case BUFFUNIT_SET_ATTR:
            pChar->aAttr[pUnit->nAttr] =
                UTIL_Calculate(pUnit->nCalcOp, CHAR_GetAttr(pChar, pUnit->nAttr), nValue);
            CHAR_SetAttrUpdated(pChar, pUnit->nAttr);
            break;
        case BUFFUNIT_ATTR_DAMAGE:
            nBase = CHAR_GetAttr(pCaster, pUnit->nAttr);
            char_AddTickDamage(pChar, pBuff, UTIL_Calculate(pUnit->nCalcOp, nBase, nValue));
            break;
        case BUFFUNIT_CLASS_DAMAGE:
            nBase = pCaster == NULL ? 0
                    : CHAR_IsMagicClass(pCaster) ? CHAR_GetNormalMagicDamage(pCaster)
                                                 : CHAR_GetNormalDamage(pCaster);
            char_AddTickDamage(pChar, pBuff, UTIL_Calculate(pUnit->nCalcOp, nBase, nValue));
            break;
        case BUFFUNIT_DAMAGE:
            nBase = pUnit->nAttr == CHAR_ATTR_DAMAGE ? CHAR_GetNormalDamage(pCaster)
                                                     : CHAR_GetNormalMagicDamage(pCaster);
            char_AddTickDamage(pChar, pBuff, UTIL_Calculate(pUnit->nCalcOp, nBase, nValue));
            break;
        default:
            break;
        }
    }
}

/* ---- states ----------------------------------------------------------------------- */
/* 0x001979a0 size 264 */
void CHAR_ResetAttributeFromCharState(CHAR *pChar, int nCharState)
{
    const CHARACTERSTATEBASE_Record *pState = CHARACTERSTATEBASE_GET(nCharState);

    for (int i = 0; i < pState->nChangeCount; i++) {
        CHAR_ResetAttrUpdated(pChar, CHARACTERSTATECHANGEBASE_GET(pState->nChangeStart + i)->nAttr);
    }
}

/* 0x00197aa8 size 64 */
void CHAR_SetCharStateOn(CHAR *pChar, int nCharState)
{
    if (pChar != NULL) {
        CHAR_ResetAttributeFromCharState(pChar, nCharState);
        pChar->nStateMask |= CHARSTATE_BIT(nCharState);
    }
}

/* 0x001978b8 size 84 */
void CHAR_SetCharStateOff(CHAR *pChar, int nCharState)
{
    if (pChar == NULL) {
        return;
    }
    if (nCharState == CHARSTATE_SUMMONED) { /* the summoned one goes away */
        pChar->nState = CHAR_STATE_FADE_OUT;
        pChar->nStateFrame = 0;
    }
    CHAR_ResetAttributeFromCharState(pChar, nCharState);
    pChar->nStateMask &= ~CHARSTATE_BIT(nCharState);
}

/* name invented: part of CHAR_SetCharState */
static int char_IsStateResisted(CHAR *pCaster, CHAR *pChar, int nCharState)
{
    int nAttr = 0;

    switch (nCharState) {
    case 1: nAttr = 0x55; break;
    case CHARSTATE_SLEEP: nAttr = 0x56; break;
    case CHARSTATE_STUN: nAttr = 0x57; break;
    case CHARSTATE_FEAR: nAttr = 0x58; break;
    case CHARSTATE_SILENCE: nAttr = 0x59; break;
    case 10: nAttr = 0x5a; break;
    default: break;
    }
    if (nAttr != 0 && CHAR_IsAttrPositive(pChar, nAttr)) {
        return 1;
    }
    return CHAR_IsAttrPositive(pChar, 0x60) && CHAR_IsHostile(pCaster, pChar) && CHAR_RollAttr(pChar, 0x60);
}

/* name invented: a new node in the pool with the duration in tenths of a second */
static CHARSTATE *char_NewCharState(CHAR *pCaster, const CHAR *pChar, int nCharState, int nDuration)
{
    CHARSTATE *pState = CHARSTATEPOOL_Allocate();

    if (pState != NULL) {
        pState->nID = (uint8_t)nCharState;
        pState->nDuration = (int16_t)(nDuration * 15 / 10);
        if (pChar->nType == CHAR_TYPE_MONSTER && (MONDATABASE_GET(pChar->nID)->nDrawFlags & 0x100) != 0) {
            pState->nDuration >>= 1;
        }
        pState->nFrame = 0;
        pState->pCaster = pCaster;
    }
    return pState;
}

/* name invented: takes the node off the list, nothing else */
static void char_DropCharState(CHAR *pChar, int nCharState)
{
    CHARSTATE *pPrev = NULL;

    for (CHARSTATE *p = pChar->pStateList; p != NULL; pPrev = p, p = p->pNext) {
        if (p->nID == nCharState) {
            CHARSTATELIST_RemoveNode(&pChar->pStateList, pPrev, p);
            return;
        }
    }
}

/* 0x001960a4 size 1264 */
int CHAR_SetCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration)
{
    CHARSTATE *pState;

    if ((unsigned)nCharState >= CHARSTATE_COUNT) {
        return 0;
    }
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        const MONDATABASE_Record *pData = MONDATABASE_GET(pChar->nID);

        if (pData->nFlags == 3) { /* great bosses */
            if ((CHARACTERSTATEBASE_GET(nCharState)->nFlags & 1) != 0) {
                return 0;
            }
            nDuration >>= 1;
        }
        if (pData->nSoundType == '!') {
            return 0;
        }
    }
    if (char_IsStateResisted(pCaster, pChar, nCharState)) {
        return 0;
    }
    char_DropCharState(pChar, nCharState);
    pState = char_NewCharState(pCaster, pChar, nCharState, nDuration);
    if (pState == NULL) {
        return 0;
    }
    CHAR_SetCharStateOn(pChar, nCharState);
    CHARSTATELIST_AddHead(&pChar->pStateList, pState);
    if ((CHARSTATE_BIT(nCharState) & 0x11d) != 0) { /* 0, 2, 3, 4, 8: what it did is broken off */
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
    }
    if (nCharState == CHARSTATE_FORCED) {
        if (PLAYER_pActivePlayer == pChar && pChar->pTarget != pCaster) {
            SCROLLTEXT_Initialize(&SCROLLTEXT_Target);
            SCROLLTEXT_SetTarget(pCaster);
        }
        CHAR_BeginAction(pChar, pChar->pDefaultAttack, pCaster);
    } else if (nCharState == CHARSTATE_HIDDEN) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        CHARSYSTEM_ForgetMeAsTarget(pChar, 1);
    }
    return 1;
}

/* 0x001977b8 size 256 : (sic) the new node gets on no list */
void CHAR_CreateCharState(CHAR *pCaster, CHAR *pChar, int nCharState, int nDuration)
{
    char_DropCharState(pChar, nCharState);
    char_NewCharState(pCaster, pChar, nCharState, nDuration);
}

/* 0x00196594 size 244 : ends the buff behind it as well */
void CHAR_RemoveState(CHAR *pChar, int nCharState)
{
    const CHARSTATE *pState = CHAR_FindCharState(pChar, nCharState);

    if (pState != NULL) {
        if (pState->nBuffID == -1) {
            char_DropCharState(pChar, nCharState);
        } else {
            CHAR_RemoveBuffbyID(pChar, pState->nBuffID);
        }
    }
    CHAR_SetCharStateOff(pChar, nCharState);
}

/* 0x0019790c size 148 */
void CHAR_RemoveStateAll(CHAR *pChar)
{
    CHARSTATE *pState = pChar->pStateList;

    while (pState != NULL) {
        CHAR_SetCharStateOff(pChar, pState->nID);
        pState = CHARSTATELIST_RemoveNode(&pChar->pStateList, NULL, pState);
    }
    pChar->nStateMask = 0;
}

/* 0x00197b5c size 108 : (sic) one bit set removes all states up to it */
void CHAR_CancelStateGroup(CHAR *pChar, int nStateMask)
{
    unsigned nMask = (unsigned)nStateMask;

    for (int i = 0; nMask != 0 && i < CHARACTERSTATEBASE_nRecordCount; i++) {
        CHAR_RemoveState(pChar, i);
        nMask >>= 1;
    }
}

/* 0x0018bc30 size 32 */
CHARSTATE *CHAR_FindCharState(CHAR *pChar, int nCharState)
{
    CHARSTATE *pState = pChar->pStateList;

    while (pState != NULL && pState->nID != nCharState) {
        pState = pState->pNext;
    }
    return pState;
}

/* 0x001a25d0 size 220 : (sic) the states */
void CHAR_RemoveDebuff(CHAR *pChar)
{
    CHARSTATE *pPrev = NULL;
    CHARSTATE *pState = pChar->pStateList;

    while (pState != NULL) {
        if ((CHARACTERSTATEBASE_GET(pState->nID)->nFlags & 2) != 0) {
            CHAR_SetCharStateOff(pChar, pState->nID);
            pState = CHARSTATELIST_RemoveNode(&pChar->pStateList, pPrev, pState);
        } else {
            pPrev = pState;
            pState = pState->pNext;
        }
    }
}

/* 0x001a26ac size 248 : (sic) the buffs */
void CHAR_RemoveBadState(CHAR *pChar)
{
    BUFF *pPrev = NULL;
    BUFF *pBuff = pChar->pBuffList;

    while (pBuff != NULL) {
        if ((BUFFDATABASE_GET(pBuff->nID)->nType & BUFFTYPE_BAD) != 0) {
            CHAR_RemoveBuff(pChar, pBuff);
            pBuff = BUFFPOOL_RemoveNode(&pChar->pBuffList, pPrev, pBuff);
        } else {
            pPrev = pBuff;
            pBuff = pBuff->pNext;
        }
    }
}
