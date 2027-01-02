/* char_combat.c - CHAR: blows, what follows from them, healing, summoning, and
 * the units of an action (ACTUNITBASE) at work. */
#include <stddef.h>
#include <string.h>

#include "game/char/bossparry.h"
#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/evade.h"
#include "game/char/fairy.h"
#include "game/char/element.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/event/trial.h"
#include "game/item/acttrans.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"

void VIBRATION_Play(int nStrength);

/* Rows of CONSTBASE */
enum {
    CONST_HEAL_HATE_NEAR = 1,
    CONST_HEAL_HATE_FAR  = 2,
    CONST_SHIELD_RATE    = 3,
    CONST_STATE_HATE     = 4
};

/* EFFECTINFOBASE rows */
enum {
    EFFECT_MISS       = 0x33,
    EFFECT_LIFE       = 0xbf,
    EFFECT_LIFE_DRAIN = 0xc4
};

#define CHAR_TARGET_MAX   16
#define CHAR_ATTR_HATE    0x5e /* how much hate it draws, per mille */
#define CHAR_ATTR_SPLASH  0x16 /* chance to hurt those around the target */
#define EQUIP_CLASS_COUNT 9    /* ITEMCLASSBASE rows of the weapons */

/* All members of the party who are up (name invented) */
#define PARTY_FOR_EACH_UP(pMember)                                                       \
    for (int iMember_ = 0; iMember_ < PARTY_MAX; iMember_++)                             \
        for (CHAR *pMember = PARTY_GetMember(iMember_);                                  \
             pMember != NULL && pMember->nState == CHAR_STATE_NORMAL; pMember = NULL)

/* ---- sounds ----------------------------------------------------------------------- */
/* 0x001854a0 size 32 */
void CHAR_AddSound(CHAR *pChar, int nSound)
{
    if (PLAYER_pActivePlayer == pChar) {
        SOUNDSYSTEM_Play(nSound);
    }
}

/* 0x001854c0 size 536 */
void CHAR_AddDefaultAttackSound(CHAR *pChar, CHAR *pTarget, int nHit)
{
    /* 0x000b39c8 */
    static const int s_anCritical[EQUIP_CLASS_COUNT] = {45, 32, 32, 49, 49, 41, 41, 36, 36};
    /* sound of a hit, from the comparisons; now and then the next one */
    static const int s_anHit[EQUIP_CLASS_COUNT] = {0x2b, 0x1e, 0x1e, 0x33, 0x2f, 0x26, 0x26, 0x22, 0x22};
    int nClass;

    if (PLAYER_pActivePlayer != pChar) {
        return;
    }
    if (pTarget->nID <= 2) { /* the first three monsters, but also the hero */
        SOUNDSYSTEM_SetReserved(0xb + pTarget->nID, 0);
        return;
    }
    nClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON);
    if (nHit == 3) {
        SOUNDSYSTEM_Play(-1);
    } else if (nHit == CHAR_HIT_CRITICAL) {
        SOUNDSYSTEM_Play(nClass >= 0 && nClass < EQUIP_CLASS_COUNT ? s_anCritical[nClass] : 0x37);
    } else if (nHit == CHAR_HIT_NORMAL && nClass >= 0 && nClass < EQUIP_CLASS_COUNT) {
        SOUNDSYSTEM_Play(s_anHit[nClass] + (MATH_GetRandom(1, 10) < 3));
    } else {
        SOUNDSYSTEM_Play(0x36);
    }
}

/* ---- small things ----------------------------------------------------------------- */
/* 0x00196e1c size 68 */
void CHAR_AddEffect(CHAR *pCaster, CHAR *pChar, int nEffectID)
{
    EFFECT *pEffect = EFFECTPOOL_Allocate();

    (void)pCaster;
    if (pEffect != NULL) {
        pEffect->nEffectID = (int16_t)nEffectID;
        pEffect->nFrame = 0;
        EFFECTLIST_AddHead(&pChar->pEffectList, pEffect);
    }
}

/* 0x00192a70 size 28 : all skills are ready */
void CHAR_InitCoolTime(CHAR *pChar)
{
    if (pChar == NULL) {
        return;
    }
    for (ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        pAct->nNextTime = 0;
    }
}

/* 0x00191084 size 612 */
void CHAR_AddLife(CHAR *pChar, int nLife)
{
    int nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    int nLow = nMax * 3 / 10;
    int nNew = pChar->nLife + nLife;
    int bCross = 0; /* below 30 % some skills of the party work */

    if (nLife >= 0) {
        bCross = pChar->nLife < nLow && nLow <= nNew;
    } else {
        if (nLow < pChar->nLife && nNew <= nLow) {
            int bEvent = QUESTSYSTEM_CheckQuestObjectChange(pChar);

            if (!bEvent) {
                EVTSYSTEM_pObject = pChar;
                bEvent = EVTSYSTEM_DoCheckAllEvent(5) != -1;
                if (!bEvent) {
                    EVTSYSTEM_pObject = NULL;
                }
            }
            if (bEvent && nNew < 2) { /* has something to say first */
                nNew = 1;
            }
            bCross = 1;
        }
        if ((pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_SLEEP)) != 0) {
            CHAR_RemoveState(pChar, CHARSTATE_SLEEP);
        }
    }
    if (bCross && pChar->nMercenarySlot >= 0 && pChar->nMercenarySlot <= MERCENARYSYSTEM_nSlotCount) {
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE_RESIST);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAGIC_RESIST);
    }
    pChar->nLife = nNew < 0 ? 0 : MATH_Min(nNew, nMax);
}

/* 0x00196030 size 116 */
void CHAR_AddMana(CHAR *pChar, int nMana)
{
    int nNew = pChar->nMana + nMana;

    pChar->nMana = nNew < 0 ? 0 : MATH_Min(nNew, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP));
}

/* name invented: the player sees it all when his character or one it summoned is in it */
static int char_IsActivePlayerIn(CHAR *pChar, CHAR *pTarget)
{
    return CHAR_IsActivePlayerGroup(pChar) || CHAR_IsActivePlayerGroup(pTarget);
}

/* 0x00191340 size 52 : a number rises from it */
void CHAR_AddDamageEffect(CHAR *pChar, int nDamage, int bCritical)
{
    int nType;

    if (pChar == NULL) {
        return;
    }
    nType = pChar->nTeam != CHAR_TEAM_PARTY ? 1 : 3;
    EFFECTSYSTEM_AddDamage(nType + (bCritical != 0), nDamage, pChar->nX, pChar->nY);
}

/* name invented: the splash of blood, or for a critical hit much more */
static void char_AddHitEffect(CHAR *pChar, CHAR *pTarget, int nHit, int bSkill)
{
    static const int s_anEffect[5] = {0x1e0, 0x1e6, 0x1e7, 0x1ed, 0x1f3}; /* from the comparisons */

    if (nHit == CHAR_HIT_CRITICAL) {
        if (!char_IsActivePlayerIn(pChar, pTarget)) {
            return;
        }
        if (APPINFO_GetCriticalEffect()) {
            CHAR_AddActEffect(pChar, pTarget, bSkill ? 0x1df : 0x52);
            CHAR_AddActEffect(pChar, pTarget, 0x5a);
            CHAR_AddActEffect(pChar, pTarget, MATH_GetRandom(0x1f, 0x22));
            if (PLAYER_pActivePlayer == pChar) {
                MAP_SetShake(1);
            }
            VIBRATION_Play(3);
            return;
        }
    } else if (nHit != CHAR_HIT_NORMAL) {
        return;
    }
    CHAR_AddActEffect(pChar, pTarget, bSkill ? 0x1df : s_anEffect[MATH_GetRandom(0, 4)]);
}

/* 0x00190c20 size 1124 : takes nDamage off pTarget, which hates pChar for it */
int CHAR_AddDamage(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int bSkill)
{
    const int bAlive = pTarget->nLife > 0;
    int nHate;

    nDamage = FAIRY_GetDamage(pChar, pTarget, MASTERMODE_GetDamage(pChar, pTarget, nDamage)); /* PORT */
    nDamage = ELEMENT_GetDamage(pChar, pTarget, ARMORTRAIT_GetDamage(pChar, pTarget, nDamage)); /* PORT */
    nDamage = BOSSPARRY_GetDamage(pTarget, nDamage);
    nHate = nDamage;
    if (nDamage < 1 || (pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_IMMUNE)) != 0) {
        return 0;
    }
    CHAR_AddLife(pTarget, -nDamage);
    pTarget->aAttr[0x63] = nDamage; /* the last damage; formulas read it */
    pTarget->aAttrUpdated[0x63 >> 3] |= 1 << (0x63 & 7);
    if (pChar == NULL) { /* PORT: the original crashes */
        return 1;
    }
    if (bAlive && pTarget->nLife <= 0) { /* PORT */
        ELEMENT_OnKill(pChar, pTarget);
    }
    if (CHAR_GetDistance(pChar, pTarget) - 2 > 30) {
        nHate = nDamage * 80 / 100;
    }
    HATESYSTEM_Add(pTarget, pChar, CHAR_GetAttr(pChar, CHAR_ATTR_HATE) * nHate / 1000);
    if (nHit != CHAR_HIT_TICK) {
        EVADE_OnHit(pChar, pTarget); /* PORT */
        ELEMENT_OnHurt(pTarget, pChar); /* PORT */
        ARMORTRAIT_OnHurt(pTarget, pChar); /* PORT */
    }
    char_AddHitEffect(pChar, pTarget, nHit, bSkill);
    pTarget->bHit |= 1;
    if (char_IsActivePlayerIn(pChar, pTarget) || CHAR_GetPartyIndex(pTarget) >= 0) {
        CHAR_AddDamageEffect(pTarget, nDamage, nHit == CHAR_HIT_CRITICAL);
    }
    CHAR_SetCombatOn(pChar);
    if (pChar->nType == CHAR_TYPE_MONSTER) {
        SOUNDPLAY_MonsterAttack(pChar);
    }
    if (pTarget->nType == CHAR_TYPE_MONSTER) {
        if (nHit == CHAR_HIT_TICK) {
            SOUNDPLAY_TickDamage(); /* PORT: not at every tick */
        }
        SOUNDPLAY_MonsterDeath(pTarget);
    }
    return 1;
}

/* 0x00191374 size 184 */
int CHAR_AddDamageByDefaultCheck(CHAR *pChar, CHAR *pTarget, int nDamage, int bPhysical)
{
    nDamage = bPhysical ? CHAR_CalcPhysicalDefense(pChar, pTarget, nDamage)
                        : CHAR_CalcMagicalDefense(pChar, pTarget, nDamage);
    return CHAR_AddDamage(pChar, pTarget, nDamage, CHAR_HIT_NORMAL, 0);
}

/* ---- by options of the weapon ------------------------------------------------------- */
/* name invented: damage for the enemies around the target; without a target around itself */
static void char_SplashDamage(CHAR *pChar, const CHAR *pExcept, int nDistance, int nDamage)
{
    CHAR *apTarget[CHAR_TARGET_MAX];
    int nX = pChar->nX;
    int nY = pChar->nY;
    int nCount;

    if (CHAR_SetOneTarget(pChar, nDistance)) {
        nX = pChar->pTarget->nX;
        nY = pChar->pTarget->nY;
    }
    nCount = CHAR_MakeTargetList(pChar, NULL, nX, nY, ACT_TARGET_AREA, nDistance, apTarget, 15);
    for (int i = 0; i < nCount; i++) {
        if (apTarget[i] != pExcept && apTarget[i]->nState == CHAR_STATE_NORMAL) {
            CHAR_AddDamage(pChar, apTarget[i], nDamage, CHAR_HIT_NORMAL, 0);
        }
    }
}

/* PORT: a usual blow */
int CHAR_GetUsualDamage(CHAR *pChar)
{
    return CHAR_IsMagicClass(pChar) ? CHAR_GetNormalMagicDamage(pChar) : CHAR_GetNormalDamage(pChar);
}

/* 0x00191740 size 468 */
int CHAR_AttrAttackDamageByType(CHAR *pChar, CHAR *pTarget, int nAttr, int nDamage, int nChance)
{
    if (nAttr != CHAR_ATTR_SPLASH || MATH_GetRandom(1, 999) >= nChance) {
        return 0;
    }
    char_SplashDamage(pChar, pTarget, 4, nDamage / 2);
    return nDamage / 2;
}

/* 0x00191914 size 816 : more damage and a buff by six options */
int CHAR_AttrAttackDamage(CHAR *pChar, CHAR *pTarget)
{
    static const struct {
        int nAttr; /* the chance */
        int nRate; /* percent of the normal damage */
        int nBuffID;
        int bDamage;
    } s_aOption[] = {
        {0x17, 70, 0x39, 1},
        {CHAR_ATTR_SPLASH, 50, 0, 1},
        {0x18, 70, 0x3a, 1},
        {0x19, 70, 0x3b, 1},
        {0x1a, 300, 0x3d, 1},
        {0x1b, 15, 0x3c, 0},
    };
    static int s_nDepth; /* 0x002eacb0 */
    int nNormal;

    if (s_nDepth > 0) {
        return 0;
    }
    s_nDepth++;
    nNormal = pChar == NULL ? 0 : CHAR_GetUsualDamage(pChar);
    if (pChar != NULL && ELEMENT_OnBlow(pChar, pTarget, nNormal)) { /* PORT: the party, with its talents */
        s_nDepth--;
        return 0;
    }
    for (size_t i = 0; pChar != NULL && i < sizeof s_aOption / sizeof s_aOption[0]; i++) {
        int nDamage = s_aOption[i].nRate * nNormal / 100;

        if (!CHAR_RollAttr(pChar, s_aOption[i].nAttr)) {
            continue;
        }
        if (s_aOption[i].nAttr == CHAR_ATTR_SPLASH) {
            char_SplashDamage(pChar, NULL, 3, nDamage);
            continue;
        }
        if (s_aOption[i].bDamage) {
            CHAR_AddDamage(pChar, pTarget, nDamage, CHAR_HIT_NORMAL, 0);
        }
        CHAR_CreateBuff(pChar, pTarget, s_aOption[i].nBuffID, 0);
    }
    s_nDepth--;
    return 0;
}

/* ---- what follows from a blow --------------------------------------------------------- */
/* name invented: the buff of a skill the character has */
static void char_CreateBuffFromSkill(CHAR *pChar, CHAR *pTarget, int nActID, int nBuffID)
{
    const ACT *pAct = CHAR_FindAction(pChar, nActID);
    int aParam[4];

    if (pAct != NULL && ACTSYSTEM_GetSkillParam(pChar, nActID, pAct->nLevel, aParam)) {
        CHAR_CreateBuff(pChar, pTarget, nBuffID, aParam[0] * 100 + aParam[1]);
    }
}

/* name invented: the attribute is the level of the buff */
static int char_CreateBuffFromAttr(CHAR *pChar, CHAR *pTarget, int nAttr, int nBuffID)
{
    int nLevel = CHAR_GetAttr(pChar, nAttr);

    return nLevel > 0 && CHAR_CreateBuff(pChar, pTarget, nBuffID, nLevel);
}

/* Demon's Shield (name invented): a block, a parry or a miss makes the mana of pTarget come back faster.
 * PORT: it is seen at once, and then as long as it lasts (char_ProcessBuffs) */
void CHAR_StartDemonMana(CHAR *pTarget)
{
    if (char_CreateBuffFromAttr(pTarget, pTarget, 0x4d, BUFF_DEMON_MANA)) {
        CHAR_ShowDemonMana(pTarget);
    }
}

/* PORT: the cross, unless the last one is still there */
void CHAR_ShowDemonMana(CHAR *pChar)
{
    const EFFECT *pEffect = pChar->pEffectList;

    while (pEffect != NULL && pEffect->nEffectID != EFFECT_MANA_CROSS) {
        pEffect = pEffect->pNext;
    }
    if (pEffect == NULL) {
        CHAR_AddActEffect(pChar, pChar, EFFECT_MANA_CROSS);
    }
}

/* name invented */
static void char_AddLifeWithEffect(CHAR *pChar, int nLife, int nEffectID)
{
    CHAR_AddLife(pChar, nLife);
    CHAR_AddEffect(pChar, pChar, nEffectID);
}

/* 0x00198c64 size 388 */
int CHAR_SuccessOnShieldBlock(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    int nBlock = CHAR_GetAttr(pTarget, CHAR_ATTR_SHIELD_BLOCK_RATE);
    int aParam[2];

    (void)pChar;
    if (nBlock > 0) {
        aParam[0] = (CHAR_GetAttr(pTarget, CHAR_ATTR_DEFENSE_RATE) + 1000) *
                    (nBlock * CONSTBASE_GET(CONST_SHIELD_RATE)->nValue / 1000) / 1000;
        aParam[1] = pTarget->nLevel;
        nDamage = (1000 - EXPRESS_Calculate(EXPRESS_DAMAGE_REDUCE, aParam, 2)) * nDamage / 1000;
        if (nDamage < 0) {
            nDamage = 1;
        }
        CHAR_AddSound(pTarget, 0x38);
    }
    return nDamage;
}

/* 0x00192a8c size 756 */
void CHAR_SuccessOnMiss(CHAR *pChar, CHAR *pTarget)
{
    static const int s_anSwing[EQUIP_CLASS_COUNT] = {42, 29, 29, 50, 46, 37, 37, 33, 33}; /* 0x000b39ec */
    int bSeen = char_IsActivePlayerIn(pChar, pTarget);
    int nClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON);
    int nRate;

    if (nClass >= 0 && nClass < EQUIP_CLASS_COUNT) {
        CHAR_AddSound(pChar, s_anSwing[nClass]);
    }
    if (bSeen || CHAR_GetPartyIndex(pTarget) >= 0) {
        CHAR_AddActEffect(pChar, pTarget, EFFECT_MISS);
        EFFECTSYSTEM_AddDamage(5, 0, pTarget->nX, pTarget->nY);
    }
    nRate = CHAR_GetAttr(pTarget, 0x52);
    if (nRate > 0) {
        char_AddLifeWithEffect(pTarget, CHAR_GetAttr(pTarget, CHAR_ATTR_MAX_HP) * nRate / 1000, EFFECT_LIFE);
    }
}

/* The next functions are what CHAR_SuccessOnPhysicalAttack and
 * CHAR_SuccessOnMagicalAttack have in common (names invented). */

/* a Ranger's or mage's critical shot sends another one */
static void char_ShootAgain(CHAR *pChar, CHAR *pTarget, int nActID)
{
    if ((nActID == 0x56 || nActID == 0x57) && CHAR_RollAttr(pChar, 0x31)) {
        const ACT *pAct = CHAR_FindAction(pChar, 0x58);

        if (pAct == NULL) {
            pAct = CHAR_FindActionSure(pChar, 0xbc);
        }
        if (pAct != NULL) {
            ACTTRANSSYSTEM_Make(pChar, pTarget, pAct->nID, pAct->nLevel);
        }
    }
    if (CHAR_RollAttr(pChar, 0x6e)) {
        CHAR_CreateBuff(pChar, pTarget, 0x3e, 0);
    }
}

static void char_StrikeBackOnParry(CHAR *pChar, CHAR *pTarget)
{
    int nDuration = CHAR_GetAttr(pTarget, 0x45);

    if (nDuration > 0) {
        CHAR_Act_State(pTarget, pChar, CHARSTATE_STUN, nDuration, 1000);
    }
    char_CreateBuffFromAttr(pTarget, pChar, 0x3a, 0x13);
}

/* 0x28: members of the party grow angry when one of them is hit */
static void char_EncourageParty(const CHAR *pTarget)
{
    if (PLAYER_pActivePlayer != NULL && PLAYER_pActivePlayer->nTeam == pTarget->nTeam) {
        PARTY_FOR_EACH_UP (pMember) {
            char_CreateBuffFromAttr(pMember, pMember, 0x28, 0xd);
        }
    }
}

/* the blow of a summoned monster gives its master mana */
static CHAR *char_GiveManaToSummoner(CHAR *pChar)
{
    CHAR *pSummoner = CHAR_FindSummoner(pChar);

    if (pSummoner != NULL && CHAR_IsAttrPositive(pSummoner, 0x27)) {
        CHAR_AddMana(pSummoner, CHAR_GetAttr(pSummoner, 0x27));
        CHAR_AddEffect(pSummoner, pSummoner, EFFECT_MANA);
    }
    return pSummoner;
}

/* 0x48: a sturdier friend draws the attacker off */
static void char_CallProtector(CHAR *pChar, CHAR *pTarget)
{
    if (CHAR_RollAttr(pTarget, 0x48)) {
        CHAR *pFriend = CHAR_FindSkillDisturbTarget(pTarget, 0x40);

        if (pFriend != NULL && pFriend != pChar->pTarget) {
            CHAR_Taunt(pFriend, pChar);
        }
    }
}

/* 0x26 with 0x4c: burns */
static void char_IgniteTarget(CHAR *pChar, CHAR *pTarget, int nActID)
{
    if (CHAR_RollAttr(pChar, 0x26) && (nActID == 0x18 || CHAR_IsAttrPositive(pChar, 0x4c))) {
        CHAR_CreateBuff(pChar, pTarget, 8, CHAR_GetAttr(pChar, 0x64));
    }
}

/* 0x2c: who gave the buff 0x1a takes a part of the damage. Returns the rest. */
static int char_ShareDamage(CHAR *pChar, CHAR *pTarget, int nDamage, int bPhysical)
{
    int nRate = CHAR_GetAttr(pTarget, 0x2c);
    const BUFF *pBuff = nRate > 0 ? CHAR_FindBuff(pTarget, 0x1a) : NULL;
    int nShare = nRate * nDamage / 1000;

    if (pBuff == NULL || pBuff->pCaster == NULL || pBuff->pCaster->nState != CHAR_STATE_NORMAL ||
        nShare >= nDamage || (bPhysical && nShare < 1)) {
        return nDamage;
    }
    CHAR_AddDamageByDefaultCheck(pChar, pBuff->pCaster, nShare, bPhysical);
    return nDamage - nShare;
}

static void char_WakeUp(CHAR *pTarget)
{
    if ((pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_SLEEP)) != 0) {
        CHAR_RemoveState(pTarget, CHARSTATE_SLEEP);
    }
}

/* 0x25: all hate of pTarget turns to pChar */
static void char_DrawHate(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    if (CHAR_FindBuff(pChar, 0x25) == NULL) {
        return;
    }
    for (int i = 0; i < HATESYSTEM_nCount; i++) {
        HATE *pHate = &HATESYSTEM_pPool[i];

        if (pHate->pWho == pTarget && pHate->pTarget->nTeam == pChar->nTeam) {
            HATESYSTEM_Add(pTarget, pHate->pTarget,
                           pHate->pTarget == pChar ? pHate->nHate + nDamage * 3 : pHate->nHate * -50 / 100);
        }
    }
}

/* 0x4c: the target throws a part of its strength back */
static void char_ReflectDamage(CHAR *pChar, CHAR *pTarget)
{
    int nRate = CHAR_GetAttr(pTarget, 0x4c);
    int nBase;
    int nDamage;

    if (nRate <= 0) {
        return;
    }
    nBase = pTarget->nType == CHAR_TYPE_MONSTER
                ? CHAR_GetAttr(pTarget, CHAR_ATTR_DAMAGE)
                : (CHAR_GetAttr(pTarget, CHAR_ATTR_DEFENSE_RATE) + 1000) * CHAR_GetAttr(pTarget, CHAR_ATTR_DEFENSE) /
                      1000;
    nDamage = nBase * nRate / 1000;
    CHAR_AddDamage(pTarget, pChar, nDamage, CHAR_HIT_NORMAL, 0);
    CHAR_AttrAttackDamageByType(pTarget, pChar, CHAR_ATTR_SPLASH, nDamage, CHAR_GetAttr(pTarget, CHAR_ATTR_SPLASH));
    if (CHAR_RollAttr(pTarget, 0x26)) {
        CHAR_CreateBuff(pTarget, pChar, 8, CHAR_GetAttr(pTarget, 0x64));
    }
}

/* name invented: what the attacker gains from a physical blow */
static void char_GainFromBlow(CHAR *pChar, CHAR *pTarget, int nDamage)
{
    int nRate;
    int bRage;

    if (CHAR_RollAttr(pChar, 0x23)) {
        char_CreateBuffFromSkill(pChar, pChar, 0x14, 0);
        CHAR_AddActEffect(pChar, pChar, 0x1a);
    }
    nRate = CHAR_GetAttr(pChar, CHAR_ATTR_HP_ABSORB) + CHAR_GetAttr(pChar, 0x24);
    if (nRate > 0) {
        char_AddLifeWithEffect(pChar, nRate * nDamage / 1000, EFFECT_LIFE_DRAIN);
    }
    bRage = (pChar->nTownFlags & CHAR_TOWNFLAG_LEFT) != 0 && MATH_GetRandom(1, 999) < CHAR_GetAttr(pChar, 0x38);
    if (bRage || MATH_GetRandom(1, 999) < CHAR_GetAttr(pChar, 0x37)) {
        CHAR_CreateBuff(pChar, pChar, 0x11, MATH_Max(CHAR_GetAttr(pChar, 0x33), 1));
        CHAR_AddActEffect(pChar, pChar, 0xa2);
    }
    (void)pTarget;
}

/* 0x00192e58 size 5928 : returns the damage that is left for pTarget */
int CHAR_SuccessOnPhysicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int nActID)
{
    CHAR *pSummoner;
    int nValue;

    if (nHit == CHAR_HIT_CRITICAL) {
        char_ShootAgain(pChar, pTarget, nActID);
    } else if (nHit == CHAR_HIT_SHIELD) {
        nDamage = CHAR_SuccessOnShieldBlock(pChar, pTarget, nDamage);
    } else if (nHit == CHAR_HIT_PARRY) {
        char_StrikeBackOnParry(pChar, pTarget);
    }
    if (nHit == CHAR_HIT_SHIELD || nHit == CHAR_HIT_PARRY) {
        char_CreateBuffFromAttr(pTarget, pTarget, 0x25, 7);
        nValue = CHAR_GetAttr(pTarget, 0x30);
        if (nValue > 0) {
            PARTY_FOR_EACH_UP (pMember) {
                CHAR_CreateBuff(pTarget, pMember, 0x1d, nValue);
            }
        }
    }
    char_GainFromBlow(pChar, pTarget, nDamage);
    char_EncourageParty(pTarget);
    pSummoner = char_GiveManaToSummoner(pChar);
    if (pSummoner != NULL) {
        if (pTarget->pTarget != pChar && CHAR_RollAttr(pSummoner, 0x62)) {
            CHAR_Taunt(pChar, pTarget);
        }
        if (CHAR_RollAttr(pSummoner, 0x46)) {
            CHAR_InitCoolTime(pSummoner);
        }
    }
    char_CallProtector(pChar, pTarget);
    if (CHAR_RollAttr(pChar, 0x3b)) {
        char_CreateBuffFromSkill(pChar, pTarget, 0x43, 0x27);
    }
    if (CHAR_GetAttr(pChar, 0x3c) > 199 && CHAR_RollAttr(pChar, 0x3c)) {
        char_AddLifeWithEffect(pChar, CHAR_GetAttr(pChar, 0x3d) * nDamage / 1000, EFFECT_LIFE_DRAIN);
        nValue = CHAR_GetAttr(pChar, 0x3f);
        if (nValue > 0) {
            CHAR_AddMana(pChar, nValue);
            CHAR_AddEffect(pChar, pChar, EFFECT_MANA);
        }
    }
    nValue = CHAR_GetAttr(pChar, 0x3e);
    if (nValue > 0) {
        PARTY_FOR_EACH_UP (pMember) {
            CHAR_CreateBuff(pChar, pMember, 0x2b, nValue);
        }
    }
    if (CHAR_RollAttr(pTarget, 0x40)) {
        char_CreateBuffFromSkill(pTarget, pTarget, 0x4d, 0x2d);
    }
    nValue = CHAR_GetAttr(pChar, 0x41);
    if (nValue > 0) {
        int nClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON);

        if (nClass >= 0 && (ITEMCLASSBASE_GET(nClass)->nFlags & ITEMCLASS_TWOHANDED) != 0) {
            nValue = nValue * 15 / 10;
        }
        if (MATH_GetRandom(1, 999) < nValue) {
            CHAR_InitCoolTime(pChar);
        }
    }
    char_ReflectDamage(pChar, pTarget);
    char_DrawHate(pChar, pTarget, nDamage);
    if ((ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0) {
        char_CreateBuffFromAttr(pChar, pTarget, 0x2f, 0x1c);
    }
    char_IgniteTarget(pChar, pTarget, nActID);
    if (CHAR_RollAttr(pChar, 0x6f)) {
        CHAR_CreateBuff(pChar, pTarget, 0x3f, 0);
    }
    nValue = CHAR_GetAttr(pChar, 0x4e);
    if (nValue > 0) {
        CHAR_Act_State(pChar, pTarget, CHARSTATE_STUN, 30, nValue);
    }
    if (CHAR_RollAttr(pTarget, 0x4f)) {
        CHAR_CreateBuff(pTarget, pChar, 0x3a, 0);
    }
    if (CHAR_RollAttr(pChar, 0x50)) {
        char_AddLifeWithEffect(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) / 50, EFFECT_LIFE);
    }
    nDamage = char_ShareDamage(pChar, pTarget, nDamage, 1);
    if (CHAR_RollAttr(pTarget, 0x6b)) {
        CHAR_CreateBuff(pTarget, pTarget, 0x54, CHAR_GetAttr(pTarget, 0x6c));
    }
    nValue = CHAR_GetAttr(pChar, 0x70);
    if (nValue > 0) {
        CHAR_AddMana(pChar, nValue);
        CHAR_AddActEffect(pChar, pChar, EFFECT_MANA);
    }
    if (nDamage > 0) {
        char_WakeUp(pTarget);
        CHAR_AttrAttackDamage(pChar, pTarget);
    }
    return nDamage;
}

/* 0x00194b10 size 2552 : the same for magic */
int CHAR_SuccessOnMagicalAttack(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int nActID)
{
    if (nHit == CHAR_HIT_CRITICAL) {
        if (CHAR_RollAttr(pChar, 0x2b)) {
            const ACT *pAct = CHAR_FindAction(pChar, 0x40);
            const ACT *pExtra = pAct != NULL ? CHAR_FindActionSure(pChar, 0x6f) : NULL;

            if (pExtra != NULL) {
                ACTTRANSSYSTEM_Make(pChar, pTarget, pExtra->nID, pAct->nLevel);
            }
        }
        char_ShootAgain(pChar, pTarget, nActID);
    } else if (nHit == CHAR_HIT_SHIELD) {
        return CHAR_SuccessOnShieldBlock(pChar, pTarget, nDamage);
    } else if (nHit == CHAR_HIT_PARRY) {
        char_StrikeBackOnParry(pChar, pTarget);
    }
    if (CHAR_RollAttr(pChar, 0x23)) {
        char_CreateBuffFromSkill(pChar, pChar, 0x14, 0);
        CHAR_AddActEffect(pChar, pChar, 0x19);
        CHAR_AddActEffect(pChar, pChar, 0x1a);
    }
    if ((ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0) {
        char_CreateBuffFromAttr(pChar, pTarget, 0x2f, 0x1c);
    }
    if (CHAR_RollAttr(pChar, 0x6f)) {
        CHAR_CreateBuff(pChar, pTarget, 0x3f, 0);
    }
    char_IgniteTarget(pChar, pTarget, nActID);
    char_EncourageParty(pTarget);
    char_GiveManaToSummoner(pChar);
    char_CallProtector(pChar, pTarget);
    nDamage = char_ShareDamage(pChar, pTarget, nDamage, 0);
    if (nDamage > 0) {
        char_WakeUp(pTarget);
        CHAR_AttrAttackDamage(pChar, pTarget);
    }
    return nDamage;
}

/* ---- a blow --------------------------------------------------------------------------- */
/* name invented: 0x22 makes one skill stronger and is used up */
static int char_UseSkillRate(CHAR *pChar, int nActID)
{
    int nRate = (ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0 ? CHAR_GetAttr(pChar, 0x22) : 0;

    if (nRate > 0) {
        CHAR_RemoveBuffbyID(pChar, 0);
    }
    return nRate;
}

/* name invented: chance per mille of a miss */
static int char_GetMissRate(CHAR *pChar, CHAR *pTarget)
{
    return CHAR_GetAttr(pTarget, CHAR_ATTR_EVASION_RATE) - CHAR_GetHitRate1000(pChar, pTarget) + 1000;
}

/* name invented: what a shield takes off beside the defense */
static int char_GetShieldBlock(CHAR *pTarget)
{
    int nBlock = CHAR_GetAttr(pTarget, CHAR_ATTR_SHIELD_BLOCK_RATE);

    return nBlock / (nBlock + pTarget->nLevel * 20 + 60); /* (sic) always 0 */
}

/* name invented: the end of CHAR_Act_DD and CHAR_Act_M_DD */
static void char_EndBlow(CHAR *pChar, CHAR *pTarget, int nDamage, int nHit, int nActID)
{
    CHAR_AddDamage(pChar, pTarget, nDamage, nHit, (ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0);
    CHAR_SetCombatOn(pChar);
    CHAR_AddDefaultAttackSound(pChar, pTarget, nHit);
    if (nDamage > 0) {
        CHARSYSTEM_DropManaGem(pChar, pTarget, nActID);
        MASTERMODE_StrikeByBoss(pChar, pTarget); /* PORT */
    }
}

/* name invented: the throw against the next slice of the 1000, which lies behind the slices
 * tried before (nEnd is where they end). A chance of 0 or less has no slice. */
static int char_IsInSlice(int nRandom, int nRate, int *pnEnd)
{
    if (nRate < 1) {
        return 0;
    }
    *pnEnd += nRate;
    return nRandom < *pnEnd;
}

/* name invented: one throw decides between miss, shield, parry, critical and normal */
static int char_RollHit(CHAR *pChar, CHAR *pTarget, int nActID)
{
    int nRandom = MATH_GetRandom(0, 999);
    int aParam[2] = {pChar->nLevel, pTarget->nLevel};
    int nAdvantage; /* by the level */
    int nMiss = char_GetMissRate(pChar, pTarget);
    int nEnd = 0;
    int nHit;
    int nShield;
    int nParry;

    if (aParam[0] < aParam[1]) {
        nAdvantage = -MATH_Abs(EXPRESS_Calculate(EXPRESS_LEVEL_BELOW, aParam, 2));
    } else {
        nAdvantage = EXPRESS_Calculate(EXPRESS_LEVEL_ABOVE, aParam, 2);
    }
    if (nActID == 0x26) {
        nMiss -= CHAR_GetAttr(pChar, 0x32);
    }
    nShield = CHAR_GetAttr(pTarget, CHAR_ATTR_SHIELD_BLOCK_RATE);
    nParry = CHAR_GetAttr(pTarget, CHAR_ATTR_WEAPON_BLOCK_RATE);
    if (char_IsInSlice(nRandom, nMiss, &nEnd)) {
        nHit = CHAR_HIT_MISS;
    } else if (nShield > 0 && char_IsInSlice(nRandom, nShield - nAdvantage, &nEnd)) {
        nHit = CHAR_HIT_SHIELD;
    } else if (nParry > 0 && char_IsInSlice(nRandom, nParry - nAdvantage, &nEnd)) {
        nHit = CHAR_HIT_PARRY;
    } else {
        return char_IsInSlice(nRandom,
                              CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_RATE) + nAdvantage -
                                  CHAR_GetAttr(pTarget, CHAR_ATTR_CRITICAL_RESIST),
                              &nEnd)
                   ? CHAR_HIT_CRITICAL
                   : CHAR_HIT_NORMAL;
    }
    CHAR_StartDemonMana(pTarget);
    if (nHit != CHAR_HIT_SHIELD && CHAR_RollAttr(pTarget, 0x36)) {
        CHAR_InitCoolTime(pTarget);
    }
    return nHit;
}

/* 0x00192014 size 2380 */
int CHAR_Act_DD(CHAR *pChar, CHAR *pTarget, int nDamage, int nActID)
{
    int bSkill;
    int nHit;
    int nRate;

    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    nHit = BOSSPARRY_TakeCounter(pChar, pTarget) ? CHAR_HIT_CRITICAL /* PORT */
                                                 : char_RollHit(pChar, pTarget, nActID);
    if (nHit == CHAR_HIT_MISS) {
        CHAR_SuccessOnMiss(pChar, pTarget);
        return 0;
    }
    bSkill = (ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0;
    nRate = CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE_RATE) + char_UseSkillRate(pChar, nActID);
    if (CHAR_IsAttrPositive(pChar, 0x6a)) {
        nRate += CHAR_GetAttr(pChar, 0x6d);
    }
    if (pTarget->pTarget != pChar) { /* from behind, so to say */
        nRate += CHAR_GetAttr(pChar, 0x47);
    }
    nRate += CHAR_GetAttr(pChar, 0x51);
    if (bSkill) {
        nRate += CHAR_GetAttr(pChar, 0x06);
    }
    nDamage = (nRate + 1000) * nDamage / 1000;
    if (bSkill && CHAR_IsAttrPositive(pChar, 0x6a)) {
        nDamage += (CHAR_GetAttr(pChar, 0x6d) + 1000) * CHAR_GetAttr(pChar, CHAR_ATTR_DAMAGE) / 1000;
    }
    if (CHAR_FindBuff(pTarget, BUFF_FROZEN) != NULL) {
        CHAR_RemoveBuffbyID(pTarget, BUFF_FROZEN);
    }
    if (nHit == CHAR_HIT_PARRY) {
        nDamage = nDamage * 700 / 1000;
    }
    nDamage = CHAR_CalcPhysicalDefense(pChar, pTarget, nDamage);
    if (nHit == CHAR_HIT_CRITICAL) {
        nDamage = (CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_DMG) + 1000) * nDamage / 1000;
        nDamage = (1000 - CHAR_GetAttr(pTarget, CHAR_ATTR_CRITICAL_DMG_RESIST)) * nDamage / 1000;
    } else if (nHit == CHAR_HIT_SHIELD) {
        nDamage -= char_GetShieldBlock(pTarget);
    }
    nDamage = CHAR_SuccessOnPhysicalAttack(pChar, pTarget, nDamage, nHit, nActID);
    char_EndBlow(pChar, pTarget, nDamage, nHit, nActID);
    return nDamage;
}

/* 0x00194580 size 1424 : cannot be parried */
int CHAR_Act_M_DD(CHAR *pChar, CHAR *pTarget, int nDamage, int nActID)
{
    int nRandom;
    int nLevels;
    int nEnd = 0;
    int nHit = CHAR_HIT_NORMAL;
    int nRate;
    int bCounter;

    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    nRandom = MATH_GetRandom(0, 999);
    nLevels = MATH_Abs(pChar->nLevel - pTarget->nLevel);
    nLevels = nLevels / (nLevels + 100) * 10; /* (sic) always 0 */
    bCounter = BOSSPARRY_TakeCounter(pChar, pTarget); /* PORT */
    if (!bCounter && char_IsInSlice(nRandom, char_GetMissRate(pChar, pTarget), &nEnd)) {
        CHAR_StartDemonMana(pTarget); /* PORT: the original has it for blows of weapons only */
        CHAR_SuccessOnMiss(pChar, pTarget);
        return 0;
    }
    nRate = CHAR_GetAttr(pTarget, CHAR_ATTR_SHIELD_BLOCK_RATE);
    if (bCounter) {
        nHit = CHAR_HIT_CRITICAL;
    } else if (nRate > 0 && char_IsInSlice(nRandom, nRate - nLevels, &nEnd)) {
        nHit = CHAR_HIT_SHIELD;
        CHAR_StartDemonMana(pTarget); /* PORT: as above */
    } else if (char_IsInSlice(nRandom,
                              CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_RATE) + nLevels -
                                  CHAR_GetAttr(pTarget, CHAR_ATTR_CRITICAL_RESIST),
                              &nEnd)) {
        nHit = CHAR_HIT_CRITICAL;
    }
    nRate = CHAR_GetAttr(pChar, CHAR_ATTR_MAGIC_DAMAGE_RATE);
    if ((ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) != 0) {
        nRate += CHAR_GetAttr(pChar, 0x0a);
    }
    nRate += char_UseSkillRate(pChar, nActID);
    nDamage = CHAR_CalcMagicalDefense(pChar, pTarget, (nRate + 1000) * nDamage / 1000);
    if (nHit == CHAR_HIT_CRITICAL) {
        nDamage = (CHAR_GetAttr(pChar, CHAR_ATTR_CRITICAL_DMG) + 1000) * nDamage / 1000;
        nDamage = (1000 - CHAR_GetAttr(pTarget, CHAR_ATTR_CRITICAL_DMG_RESIST)) * nDamage / 1000;
    } else if (nHit == CHAR_HIT_SHIELD) {
        nDamage -= char_GetShieldBlock(pTarget);
    }
    nDamage = CHAR_SuccessOnMagicalAttack(pChar, pTarget, nDamage, nHit, nActID);
    char_EndBlow(pChar, pTarget, nDamage, nHit, nActID);
    return nDamage;
}

/* ---- the other units --------------------------------------------------------------------- */
/* 0x00197bc8 size 932 : those who fight pTarget begin to hate the healer */
int CHAR_Act_Heal(CHAR *pChar, CHAR *pTarget, int nValue)
{
    int nRate;
    int nLife;
    int nHateNear;
    int nHateFar;

    if (pTarget == NULL || pTarget->nState == CHAR_STATE_DYING || pTarget->nState == CHAR_STATE_DEAD ||
        pTarget->nLife < 1) {
        return 0;
    }
    nRate = CHAR_GetAttr(pChar, 0x2d);
    if (nRate > 0) {
        nValue = nRate * nValue / 1000;
    }
    nLife = pTarget->nLife;
    CHAR_AddLife(pTarget, nValue);
    nLife = pTarget->nLife - nLife;
    nRate = CHAR_GetAttr(pChar, CHAR_ATTR_HATE);
    nHateNear = nLife * CONSTBASE_GET(CONST_HEAL_HATE_NEAR)->nValue * nRate / 1000000;
    nHateFar = nLife * CONSTBASE_GET(CONST_HEAL_HATE_FAR)->nValue * nRate / 1000000;
    CHAR_FOR_EACH (pOther) {
        if (pOther->nState == CHAR_STATE_NORMAL && CHAR_IsHostile(pOther, pTarget) && pOther->pTarget == pTarget) {
            HATESYSTEM_Add(pOther, pChar, CHAR_GetDistance(pChar, pOther) - 2 < 31 ? nHateNear : nHateFar);
        }
    }
    if (CHAR_RollAttr(pChar, 0x2e)) {
        char_CreateBuffFromSkill(pChar, pTarget, 0x5a, 0x1b);
    }
    return 1;
}

/* 0x00196e98 size 936 */
int CHAR_Act_Summon(CHAR *pChar, int nMonster, int bMore, int nActID)
{
    CHAR *pSummoned;
    int nDuration = 300;
    int nX;
    int nY;

    if (bMore != 1) {
        CHAR_FOR_EACH (pOther) {
            if (pOther->nState == CHAR_STATE_NORMAL && CHAR_FindSummoner(pOther) == pChar) {
                pOther->nState = CHAR_STATE_FADE_OUT;
                pOther->nStateFrame = 0;
            }
        }
    }
    if (nMonster == 0x30) {
        nDuration = CHAR_GetAttr(pChar, 0x66);
    } else if (nMonster == 0x31) {
        nDuration = (CHAR_GetAttr(pChar, 0x49) * 150 + 150000) / 1000;
    }
    pSummoned = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nMonster);
    if (pSummoned == NULL) {
        return 0;
    }
    if (!CHAR_SetCharState(pChar, pSummoned, CHARSTATE_SUMMONED, nDuration)) {
        CHARSYSTEM_Free(pSummoned);
        return 0;
    }
    CHAR_ResetAttrUpdated(pSummoned, CHAR_ATTR_MAX_HP); /* depends on the summoner */
    pSummoned->nLife = CHAR_GetAttr(pSummoned, CHAR_ATTR_MAX_HP);
    if (!CHAR_FindCharacterLocation(pChar, pSummoned, pChar->nDirection, 0x20, 0x30, &nX, &nY)) {
        nX = pChar->nX;
        nY = pChar->nY;
    }
    if (nActID == 0xb3 || nActID == 0xb4) { /* two of them: one to each side */
        nX += MATH_GetRandom(0, 1) == 1 ? 0x30 : -0x30;
        nX += MATH_GetRandom(-10, 10);
        nY += MATH_GetRandom(-10, 10);
    } else if (nActID == 0xb5) {
        switch (MATH_GetRandom(0, 2)) {
        case 0: nX -= 0x30; break;
        case 1: nX += 0x30; break;
        default: nY += 0x30; break;
        }
        nX += MATH_GetRandom(-10, 10);
        nY += MATH_GetRandom(-10, 10);
    }
    pSummoned->nX = (int16_t)nX;
    pSummoned->nY = (int16_t)nY;
    pSummoned->nTeam = pChar->nTeam;
    CHAR_SetDirection(pSummoned, pChar->nDirection);
    pSummoned->nState = CHAR_STATE_FADE_IN;
    pSummoned->nStateFrame = 0;
    CHAR_AddActEffect(pChar, pSummoned, 0xbb);
    if (nMonster == 0x1c0) {
        CHAR_CreateBuff(pSummoned, pSummoned, BUFF_BOMB, 1000);
    }
    return 1;
}

/* 0x0019751c size 348 */
int CHAR_Act_Action(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel)
{
    ACT *pAct = CHAR_FindAction(pTarget, nActID);

    (void)pChar;
    if (pAct == NULL && CHAR_LearnAction(pTarget, nActID, nLevel) != NULL) {
        pAct = CHAR_FindAction(pTarget, nActID);
    }
    if (pAct == NULL) {
        return 0;
    }
    CHAR_StartActionEx(pTarget, pAct, 1);
    return 1;
}

/* 0x00197678 size 320 : nChance per mille; 1000 always */
int CHAR_Act_State(CHAR *pChar, CHAR *pTarget, int nCharState, int nDuration, int nChance)
{
    if (pChar == NULL || pTarget == NULL) {
        return 0;
    }
    if ((nChance != 1000 && MATH_GetRandom(1, 999) >= nChance) ||
        !CHAR_SetCharState(pChar, pTarget, nCharState, nDuration)) {
        return 0;
    }
    if (CHAR_IsHostile(pChar, pTarget)) {
        HATESYSTEM_Add(pTarget, pChar,
                       pChar->nLevel * CONSTBASE_GET(CONST_STATE_HATE)->nValue *
                           CHAR_GetAttr(pChar, CHAR_ATTR_HATE) / 100000);
    }
    return 1;
}

/* 0x00198de8 size 324 : pTarget goes for pChar */
void CHAR_Taunt(CHAR *pChar, CHAR *pTarget)
{
    int nSlot;
    int nLimit;

    if (pChar == pTarget || pChar == NULL || pTarget == NULL) {
        return;
    }
    if (HATESYSTEM_Find(pTarget, pChar) < 0) {
        HATESYSTEM_Add(pTarget, pChar, CHAR_GetNormalMagicDamage(pChar) + CHAR_GetNormalDamage(pChar));
    }
    nSlot = HATESYSTEM_Find(pTarget, pChar);
    if (nSlot < 0) {
        return;
    }
    nLimit = HATESYSTEM_pPool[nSlot].nHate * 80 / 100;
    for (int i = 0; i < HATESYSTEM_nCount; i++) { /* its friends are hated less */
        HATE *pHate = &HATESYSTEM_pPool[i];

        if (i != nSlot && pHate->pWho == pTarget && pHate->pTarget->nTeam == pChar->nTeam && nLimit < pHate->nHate) {
            pHate->nHate = nLimit;
        }
    }
    CHAR_SetCharState(pChar, pTarget, CHARSTATE_PROVOKED, 20);
}

/* ---- the units of an action ------------------------------------------------------------- */
#define ACT_SUMMON_BLOW 0x6e /* works with the values of the summoner */

/* name invented */
static CHAR *char_GetActMaster(CHAR *pChar, int nActID)
{
    CHAR *pSummoner = nActID == ACT_SUMMON_BLOW ? CHAR_FindSummoner(pChar) : NULL;

    return pSummoner != NULL ? pSummoner : pChar;
}

/* name invented: ACTUNIT_BUFF */
static int char_ProcessBuffUnit(CHAR *pChar, CHAR *pTarget, int nBuffID, int nLevel, int nChance)
{
    if (nChance != 1000 && MATH_GetRandom(1, 999) >= nChance) {
        return 0;
    }
    if (CHAR_CreateBuff(pChar, pTarget, nBuffID, nLevel)) {
        switch (nBuffID) { /* with a passive skill comes a second one */
        case 0x1f: char_CreateBuffFromAttr(pChar, pChar, 0x4a, 0x24); break;
        case 0x14: char_CreateBuffFromAttr(pChar, pTarget, 0x67, 0x16); break;
        case 0x0c: char_CreateBuffFromAttr(pChar, pChar, 0x29, 0x0e); break;
        default: break;
        }
    }
    return 1;
}

/* 0x00199d10 size 1844 */
int CHAR_ProcessActUnit(CHAR *pChar, CHAR *pTarget, int nActID, int nType, int nAttr, int nCalcOp, int nValue1,
                        int nValue2, int nStatValue)
{
    const ACT *pAct;
    ACT *pReady;
    int nValue;

    if (pChar->nState != CHAR_STATE_NORMAL) {
        return 0;
    }
    if ((pTarget->nStateMask & CHARSTATE_BIT(CHARSTATE_IMMUNE)) != 0 && CHAR_IsHostile(pChar, pTarget)) {
        if (nType == ACTUNIT_DAMAGE || nType == ACTUNIT_MAGIC_DAMAGE) {
            CHAR_AddDamageEffect(pTarget, 0, 0);
        }
        return 0;
    }
    switch (nType) {
    case ACTUNIT_DAMAGE:
        nValue = nStatValue + nValue2 + CHAR_GetAttr(char_GetActMaster(pChar, nActID), nAttr);
        if ((pChar->nTownFlags & CHAR_TOWNFLAG_LEFT) != 0) {
            nValue = CHAR_GetLeftDamage(pChar, nValue);
        }
        if (TRIAL_IsEnemy(pChar)) { /* PORT: all is magic there */
            return CHAR_Act_M_DD(pChar, pTarget, UTIL_Calculate(nCalcOp, nValue, nValue1), nActID) > 0;
        }
        return CHAR_Act_DD(pChar, pTarget, UTIL_Calculate(nCalcOp, nValue, nValue1), nActID) > 0;
    case ACTUNIT_MAGIC_DAMAGE:
        nValue = nStatValue + nValue2 + CHAR_GetAttr(char_GetActMaster(pChar, nActID), nAttr);
        nValue = UTIL_Calculate(nCalcOp, nValue, nValue1);
        if (nActID == 0x35) { /* cannot miss, nothing resists it */
            CHAR_AddDamage(pChar, pTarget, nValue, CHAR_HIT_NORMAL, 0);
            nValue = CHAR_GetAttr(pChar, 0x28);
            if (nValue > 0) {
                CHAR_CreateBuff(pTarget, pTarget, 0xd, nValue);
            }
            break;
        }
        return CHAR_Act_M_DD(pChar, pTarget, nValue, nActID) > 0;
    case ACTUNIT_BUFF:
        return char_ProcessBuffUnit(pChar, pTarget, nAttr, nValue1, nValue2);
    case ACTUNIT_STATE:
        return CHAR_Act_State(pChar, pTarget, nAttr, nValue2, nValue1);
    case ACTUNIT_HEAL:
        nValue = UTIL_Calculate(nCalcOp, CHAR_GetAttr(pChar, nAttr) + nStatValue, nValue1);
        if (nActID == 0xba) { /* always for one monster */
            pTarget = CHARSYSTEM_Find(CHAR_TYPE_MONSTER, 0x164);
        }
        if (pTarget != NULL) {
            CHAR_Act_Heal(pChar, pTarget, nValue);
            CHAR_AddEffect(pChar, pTarget, 0x6c);
        }
        break;
    case ACTUNIT_SUMMON:
        CHAR_Act_Summon(pChar, nAttr, nCalcOp, nActID);
        break;
    case ACTUNIT_SET_ATTR:
        pChar->aAttr[nAttr] = UTIL_Calculate(nCalcOp, CHAR_GetAttr(pChar, nAttr), nValue1);
        CHAR_SetAttrUpdated(pChar, nAttr);
        break;
    case ACTUNIT_RESET_ATTR:
        CHAR_ResetAttrUpdated(pChar, nAttr);
        break;
    case ACTUNIT_COOLTIME:
        pReady = MATH_GetRandom(1, 999) < nValue1 ? CHAR_FindAction(pTarget, nAttr) : NULL;
        if (pReady != NULL) {
            pReady->nNextTime = 0;
        }
        break;
    case ACTUNIT_ACTION:
        pAct = CHAR_FindAction(pChar, nActID);
        if (pAct != NULL) {
            CHAR_Act_Action(pChar, pTarget, nAttr, pAct->nLevel);
        }
        break;
    case ACTUNIT_MANA_DRAIN:
        nValue = UTIL_Calculate(nCalcOp, nStatValue + nValue2 + CHAR_GetAttr(pChar, nAttr), nValue1);
        CHAR_AddMana(pTarget, -nValue);
        CHAR_AddMana(pChar, nValue);
        break;
    case ACTUNIT_TAUNT:
        CHAR_Taunt(pChar, pTarget);
        break;
    default:
        break;
    }
    return 1;
}

/* name invented: works one unit on all targets. Who was missed is remembered in ppMissed and
 * spared by the units that follow. bEffectOnMiss: acts 0xb1 and 0xb2 show the effects anyway. */
static void char_ProcessUnit(CHAR *pChar, const ACTUNITBASE_Record *pUnit, int nActID, int aParam[4],
                             CHAR *const *ppTarget, int nTarget, CHAR **ppMissed, int *pnMissed, int bEffectOnMiss)
{
    const CHAR *pMaster = char_GetActMaster(pChar, nActID);
    int nValue1 = ACTSYSTEM_CalculateSkill(pMaster, nActID, MEMORYTEXT_GetText_E(pUnit->nExpr1), aParam);
    /* PORT: how long a state lasts is not rounded after the original last level */
    int nValue2 = pUnit->nType == ACTUNIT_STATE
                      ? ACTSYSTEM_CalculateSkill(pMaster, nActID, MEMORYTEXT_GetText_E(pUnit->nExpr2), aParam)
                      : CAL_Calculate(MEMORYTEXT_GetText_E(pUnit->nExpr2), aParam, 4);
    int nStatValue = 0;

    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        nStatValue += pUnit->nStatRate[i] * CHAR_GetStat((CHAR *)pMaster, i);
    }
    nStatValue /= 10;
    for (int i = 0; i < nTarget; i++) {
        CHAR *pTarget = ppTarget[i];
        int bMissed = 0;
        int bHit;

        if (pTarget == NULL || pTarget->nState != CHAR_STATE_NORMAL) {
            continue;
        }
        if (pUnit->nType != ACTUNIT_SET_ATTR && pUnit->nType != ACTUNIT_RESET_ATTR) {
            for (int j = 0; j < *pnMissed && !bMissed; j++) {
                bMissed = ppMissed[j] == pTarget;
            }
        }
        if (bMissed) {
            continue;
        }
        bHit = CHAR_ProcessActUnit(pChar, pTarget, nActID, pUnit->nType, pUnit->nBuffID, pUnit->nCalcOp, nValue1,
                                   nValue2, nStatValue);
        if (bHit || bEffectOnMiss) {
            CHAR_AddActEffect(pChar, pTarget, pUnit->nEffect1); /* negative: none */
            CHAR_AddActEffect(pChar, pTarget, pUnit->nEffect2);
        }
        if (!bHit) {
            if (*pnMissed < CHAR_TARGET_MAX) {
                ppMissed[(*pnMissed)++] = pTarget;
            }
        } else if (pUnit->nSound >= 0) {
            CHAR_AddSound(pChar, pUnit->nSound);
        }
    }
}

/* name invented: the variables of the formulas; what has no level uses the monster's damage */
static void char_GetActParam(CHAR *pChar, int nActID, int nLevel, int aParam[4])
{
    if (!ACTSYSTEM_GetSkillParam(char_GetActMaster(pChar, nActID), nActID, nLevel, aParam)) {
        memset(aParam, 0, 4 * sizeof aParam[0]);
        if (nActID >= 0x14 && pChar->nType == CHAR_TYPE_MONSTER) {
            aParam[0] = MONDATABASE_GET(pChar->nID)->nAttr04;
        }
    }
}

/* 0x0019aad4 size 1388 : the action works at nX, nY */
int CHAR_ProcessActionDirect(CHAR *pChar, CHAR *pTarget, int nX, int nY, int nActID, int nLevel)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);
    CHAR *apTarget[CHAR_TARGET_MAX];
    CHAR *apMissed[CHAR_TARGET_MAX];
    int aParam[4];
    int nTarget = 0;
    int nMissed = 0;
    int nLast = -1;

    char_GetActParam(pChar, nActID, nLevel, aParam);
    for (int i = 0; i < pData->nActUnitCount; i++) {
        const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, i);

        if (pUnit->nTarget != nLast) {
            nTarget = CHAR_MakeTargetList(pChar, pTarget, nX, nY, pUnit->nTarget, pUnit->nRange, apTarget,
                                          CHAR_TARGET_MAX);
            nLast = pUnit->nTarget;
        }
        char_ProcessUnit(pChar, pUnit, nActID, aParam, apTarget, nTarget, apMissed, &nMissed, 0);
    }
    return 1;
}

/* name invented: the enemies in a circle of nRange map cells */
static int char_MakeTargetListInCircle(CHAR *pChar, int nX, int nY, int nRange, CHAR **ppList)
{
    int nCount = 0;

    if (pChar->nState != CHAR_STATE_NORMAL) {
        return 0;
    }
    CHAR_FOR_EACH (pOther) {
        int nDX = pOther->nX - nX;
        int nDY = pOther->nY - nY;

        if (CHAR_IsHostile(pChar, pOther) && nDX * nDX + nDY * nDY <= nRange * 8 * (nRange * 8)) {
            ppList[nCount++] = pOther;
            if (nCount == 15) {
                break;
            }
        }
    }
    return nCount;
}

/* 0x0019a444 size 1680 : the same for a projectile that has arrived */
int CHAR_ProcessActionDirectByActTrans(ACTTRANS *pTrans)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(pTrans->nActID);
    const ACTUNITBASE_Record *pUnit = NULL;
    CHAR *pChar = pTrans->pChar;
    CHAR *apTarget[CHAR_TARGET_MAX];
    CHAR *apMissed[CHAR_TARGET_MAX];
    int bFalling = pTrans->nActID == 0xb1 || pTrans->nActID == 0xb2;
    int aParam[4];
    int nTarget = 0;
    int nMissed = 0;
    int nLast = -1;

    char_GetActParam(pChar, pTrans->nActID, pTrans->nActLevel, aParam);
    for (int i = 0; i < pData->nActUnitCount; i++) {
        pUnit = ACTDATA_GetActUnit(pData, i);
        if (pUnit->nTarget != nLast) {
            if (pUnit->nTarget == ACT_TARGET_AREA2 && pTrans->nState == ACTTRANS_STATE_DONE) {
                nTarget = char_MakeTargetListInCircle(pChar, pTrans->nX, pTrans->nY, pUnit->nRange, apTarget);
            } else {
                nTarget = CHAR_MakeTargetList(pChar, pTrans->pTarget, pTrans->nX, pTrans->nY, pUnit->nTarget,
                                              pUnit->nRange, apTarget, CHAR_TARGET_MAX);
            }
            nLast = pUnit->nTarget;
        }
        char_ProcessUnit(pChar, pUnit, pTrans->nActID, aParam, apTarget, nTarget, apMissed, &nMissed, bFalling);
    }
    if (bFalling && nTarget < 1 && pUnit != NULL) { /* hits the ground */
        if (pUnit->nEffect1 >= 0) {
            ACTTRANS_AddEffect(pTrans, pUnit->nEffect1);
        }
        if (pUnit->nEffect2 >= 0) {
            ACTTRANS_AddEffect(pTrans, pUnit->nEffect2);
        }
        if (pUnit->nSound >= 0) {
            CHAR_AddSound(pChar, pUnit->nSound);
        }
    }
    return 1;
}

/* name invented: sends the projectiles off */
static void char_ProcessTransmit(CHAR *pChar, const ACT *pAct, const ACTDATABASE_Record *pData)
{
    CHAR *apTarget[CHAR_TARGET_MAX];
    int nTarget;

    if (pAct->nID == 0xb1 || pAct->nID == 0xb2) { /* chosen when it began */
        nTarget = MATH_Min(ACTTRANSSYSTEM_nTargetCount, CHAR_TARGET_MAX);
        for (int i = 0; i < nTarget; i++) {
            apTarget[i] = ACTTRANSSYSTEM_pTarget[i];
        }
    } else {
        nTarget = CHAR_MakeTargetList(pChar, pChar->pTarget, pChar->nX, pChar->nY, pData->nType, pData->nRange,
                                      apTarget, CHAR_TARGET_MAX);
    }
    for (int i = 0; i < nTarget; i++) {
        if (apTarget[i] == NULL || apTarget[i]->nState == CHAR_STATE_NORMAL) {
            ACTTRANSSYSTEM_Make(pChar, apTarget[i], pAct->nID, pAct->nLevel);
        }
    }
}

/* 0x0019b040 size 852 : the frame in which the action strikes */
void CHAR_ProcessAction(CHAR *pChar)
{
    const ACT *pAct = pChar->pAction;
    int nActID = pAct->nID;
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(nActID);
    int bReveal = (pChar->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)) != 0 && (pData->nFlags & ACT_FLAG_REVEAL) != 0;

    if (pData->nProcess == 0) {
        return;
    }
    if (BOSSPARRY_OnStrike(pChar)) { /* PORT: nobody is there any more */
        return;
    }
    if (pData->nProcess == 2) {
        char_ProcessTransmit(pChar, pAct, pData);
    } else {
        CHAR_ProcessActionDirect(pChar, pChar->pTarget, pChar->nX, pChar->nY, nActID, pAct->nLevel);
        if (nActID != 0x36 && nActID != 0x58) {
            CHAR_AddActEffect(pChar, pChar, pData->nEffect1); /* negative: none */
            CHAR_AddActEffect(pChar, pChar, pData->nEffect2);
        }
        if ((pData->nFlags & ACT_FLAG_SHAKE) != 0) {
            MAP_SetShake(1);
            if (pData->nVibration != 0) {
                VIBRATION_Play(pData->nVibration);
            }
        }
    }
    if (bReveal) {
        CHAR_RemoveState(pChar, CHARSTATE_HIDDEN);
        char_CreateBuffFromAttr(pChar, pChar, 0x35, 0x15);
    }
    if (pData->nSound != -1) {
        CHAR_AddSound(pChar, pData->nSound);
    }
}
