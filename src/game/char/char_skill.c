/* char_skill.c - CHAR: skills that need more than striking in one frame of
 * their animation. CHAR_Process calls the one for the current action. */
#include <stddef.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/item/acttrans.h"
#include "game/item/buff.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

/* Attributes that say how often a skill strikes */
#define CHAR_ATTR_MULTISHOT_COUNT 0x43
#define CHAR_ATTR_FINGER_COUNT    0x68

#define ACT_FINGER_OF_PAIN  0x32
#define ACT_MULTIFLY_SHOOT  0x60
#define ACT_METEO_BLUE      0xb1

/* The skill has struck for the last time (name invented). */
static void char_EndSkill(CHAR *pChar)
{
    pChar->nFlags &= (uint8_t)~CHAR_FLAG_SKILL;
}

/* The same animation once more (name invented). */
static void char_RepeatSkill(CHAR *pChar)
{
    CHAR_SetFrameNum(pChar, 0);
    pChar->nActHitCount++;
}

/* 0x0019c694 size 148 : not called; CHAR_Process does it every 20 frames */
void CHAR_ProcessBuffHolySacrifice(CHAR *pChar, BUFF *pBuff)
{
    static const int16_t aEffect[] = { 0x1e, 0x1c4 };

    if (pBuff->nID != 0x1a || (uint16_t)pBuff->nFrame % 10 != 0) {
        return;
    }
    for (int i = 0; i < 2; i++) {
        EFFECT *pEffect = EFFECTPOOL_Allocate();

        if (pEffect != NULL) {
            pEffect->nFrame = 0;
            pEffect->nEffectID = aEffect[i];
            EFFECTLIST_AddHead(&pChar->pEffectList, pEffect);
        }
    }
}

/* 0x0019c728 size 144 : not called; CHAR_Process does the same */
void CHAR_ProcessBuffSpiritOfNature(CHAR *pChar, BUFF *pBuff)
{
    if (pBuff->nID != 0x22) {
        return;
    }
    if ((uint16_t)pBuff->nFrame % 25 == 0) {
        CHAR_AddActEffect(pChar, pChar, 0x1f9);
    }
    if ((uint16_t)pBuff->nFrame % 15 == 0) {
        CHAR_AddActEffect(pChar, pChar, 0xc1);
    }
}

/* nMask has a bit for each frame in which the skill strikes (name invented) */
static void char_ProcessActionOnFrames(CHAR *pChar, unsigned nMask)
{
    if ((uint8_t)pChar->nActFrame < 32 && (nMask >> pChar->nActFrame & 1)) {
        CHAR_ProcessAction(pChar);
    }
}

/* 0x0019c7b8 size 40 */
void CHAR_ProcessWheelWind(CHAR *pChar)
{
    char_ProcessActionOnFrames(pChar, 1u << 3 | 1u << 6 | 1u << 9 | 1u << 12 | 1u << 15);
}

/* 0x0019cf58 size 40 */
void CHAR_ProcessShowerHitting(CHAR *pChar)
{
    char_ProcessActionOnFrames(pChar, 1u << 1 | 1u << 7 | 1u << 11);
}

/* 0x0019d14c size 20 */
void CHAR_ProcessSwordDancingOfDeath(CHAR *pChar)
{
    char_ProcessActionOnFrames(pChar, 1u << 10);
}

/* 0x0019d160 size 20 */
void CHAR_ProcessFlameStorm(CHAR *pChar)
{
    char_ProcessActionOnFrames(pChar, 1u << 8);
}

/* 0x0019c7e0 size 812 : one arrow after the other, in turn at everybody in reach */
void CHAR_ProcessMultiflyShoot(CHAR *pChar)
{
    CHAR *apTarget[8];
    CHAR *pTarget;
    const ACT *pAct;
    int nCount;

    if (pChar->nActHitCount >= CHAR_GetAttr(pChar, CHAR_ATTR_MULTISHOT_COUNT)) {
        char_EndSkill(pChar);
        return;
    }
    pAct = CHAR_FindAction(pChar, ACT_MULTIFLY_SHOOT);
    if (pAct == NULL || pChar->nActFrame < pAct->nFrameCount ||
        pChar->nActFrame != ANIMATIONDEFINEBASE_GET(pChar->pAction->nAnimation)->nHitFrame) {
        return;
    }
    nCount = CHAR_MakeTargetList(pChar, pChar->pTarget, pChar->nX, pChar->nY,
                                 ACTDATABASE_GET(ACT_MULTIFLY_SHOOT)->nType,
                                 CHAR_GetAttr(pChar, CHAR_ATTR_ACT_RANGE) + ACTDATABASE_GET(pAct->nID)->nRange,
                                 apTarget, 8);
    pTarget = nCount > 0 ? apTarget[pChar->nActHitCount % nCount] : pChar->pTarget;
    if (pTarget == NULL) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return;
    }
    CHAR_SetTarget(pChar, pTarget);
    SCROLLTEXT_Initialize(&SCROLLTEXT_Target);
    SCROLLTEXT_SetTarget(pTarget);
    CHAR_SetDirection(pChar, UTIL_GetDirection(pChar->nX, pChar->nY, pTarget->nX, pTarget->nY));
    if (ACTTRANSSYSTEM_Make(pChar, pTarget, ACT_MULTIFLY_SHOOT, pAct->nLevel) != NULL) {
        char_RepeatSkill(pChar);
    }
}

/* In the frame in which nAnimation strikes: appears behind the target and
 * strikes (name invented) */
static void char_StrikeFromBehind(CHAR *pChar, int nAnimation)
{
    CHAR *pTarget = pChar->pTarget;
    int nX;
    int nY;

    if (nAnimation == ACT_ANIMATION_NONE ||
        pChar->nActFrame != ANIMATIONDEFINEBASE_GET(nAnimation)->nHitFrame) {
        return;
    }
    if (pTarget != NULL && CHAR_FindCharacterBackLocation(pChar, pTarget, &nX, &nY)) {
        pChar->nX = (int16_t)nX;
        pChar->nY = (int16_t)nY;
        CHAR_SetDirection(pChar, UTIL_GetDirection(nX, nY, pTarget->nX, pTarget->nY));
        if (PLAYER_pActivePlayer == pChar) {
            MAP_SetFocus(nX, nY);
        }
        CHAR_ProcessAction(pChar);
    }
    char_EndSkill(pChar);
}

/* 0x0019cb0c size 368 */
void CHAR_ProcessDarknessAssault(CHAR *pChar)
{
    if (pChar->pAction != NULL) {
        char_StrikeFromBehind(pChar, pChar->pAction->nAnimation);
    }
}

/* 0x0019e280 size 368 */
void CHAR_ProcessShadowAttack(CHAR *pChar)
{
    if (pChar->pDefaultAttack != NULL) {
        char_StrikeFromBehind(pChar, pChar->pDefaultAttack->nAnimation);
    }
}

/* Somewhere on the screen around pChar (name invented). The original throws for a place twice
 * and takes the second. */
static void char_AddRandomEffect(CHAR *pChar, int nEffectID)
{
    int nHalfW = (GRP_nScreenWidth >> 1) - 16;
    int nHalfH = (GRP_nScreenHeight >> 1) - 16;
    int nX, nY;

    MATH_GetRandom(-nHalfW, nHalfW);
    MATH_GetRandom(-nHalfH, nHalfH);
    nX = pChar->nX + MATH_GetRandom(-nHalfW, nHalfW);
    nY = pChar->nY + MATH_GetRandom(-nHalfH, nHalfH);
    EFFECTSYSTEM_AddEffectEx(nEffectID, (int16_t)nX, (int16_t)nY, 0, 0);
}

/* 0x0019cf80 size 216 */
void CHAR_ProcessHellFire(CHAR *pChar)
{
    char_AddRandomEffect(pChar, 0x165);
    if (pChar->nActFrame == 3) {
        CHAR_ProcessAction(pChar);
    }
}

/* 0x0019d708 size 216 */
void CHAR_ProcessThunder(CHAR *pChar)
{
    char_AddRandomEffect(pChar, 0x17e);
    if (pChar->nActFrame == 3) {
        CHAR_ProcessAction(pChar);
    }
}

/* 0x0019d058 size 244 : again and again as long as the target lives */
void CHAR_ProcessFingerOfPain(CHAR *pChar)
{
    const CHAR *pTarget;

    if (pChar->nActHitCount >= CHAR_GetAttr(pChar, CHAR_ATTR_FINGER_COUNT)) {
        char_EndSkill(pChar);
        return;
    }
    if (CHAR_FindAction(pChar, ACT_FINGER_OF_PAIN) == NULL || pChar->nActFrame != 3) {
        return;
    }
    CHAR_ProcessAction(pChar);
    pTarget = pChar->pTarget;
    if (pTarget != NULL && pTarget->nState != CHAR_STATE_DYING && pTarget->nState != CHAR_STATE_DEAD &&
        pTarget->nLife > 0) {
        char_RepeatSkill(pChar);
    } else {
        char_EndSkill(pChar);
    }
}

/* CHAR.aActParam holds places as y | x << 16 (names invented) */
static int64_t char_PackCoord(int nX, int nY)
{
    return (int32_t)((uint32_t)nX << 16 | (uint32_t)nY);
}

/* Frame 0 of the shield bash: where it will jump to, a step back when it is
 * there already (name invented) */
static void char_BeginShieldBash(CHAR *pChar)
{
    CHAR *pTarget = pChar->pTarget;
    int nX = pChar->nX;
    int nY = pChar->nY;
    UTILBOX box;
    UTILBOX boxTarget;

    if (pTarget == NULL) {
        CHAR_SetActionID(pChar, ACT_STAND, NULL);
        return;
    }
    pChar->aActParam[1] = char_PackCoord(nX, nY);
    CHAR_GetAreaRect(pChar, nX, nY, &box);
    CHAR_GetAreaRect(pTarget, pTarget->nX, pTarget->nY, &boxTarget);
    if (UTIL_GetRectDistance(&box, &boxTarget) < 2) {
        int nBackX;
        int nBackY;

        UTIL_GetCoordFromDirection(nX, nY, CHAR_TurnDirection(pChar->nDirection, 2), 8, &nBackX, &nBackY);
        pChar->nX = (int16_t)nBackX;
        pChar->nY = (int16_t)nBackY;
    } else {
        if (!CHAR_SearchPathAsTarget(pChar, pTarget, 3)) {
            CHAR_SetActionID(pChar, ACT_STAND, NULL);
            return;
        }
        /* PORT: the original multiplies its own place by 8 when the path is empty */
        if (pChar->pPath != NULL) {
            const PATH *pLast = pChar->pPath;

            while (pLast->pNext != NULL) {
                pLast = pLast->pNext;
            }
            nX = pLast->nX * 8;
            nY = pLast->nY * 8;
            CHAR_RemovePath(pChar);
        }
    }
    CHAR_SetDirection(pChar, UTIL_GetDirection(nX, nY, pTarget->nX, pTarget->nY));
    pChar->aActParam[0] = char_PackCoord(nX, nY);
}

/* 0x0019d174 size 776 */
void CHAR_ProcessShieldBash(CHAR *pChar)
{
    switch (pChar->nActFrame) {
    case 0:
        char_BeginShieldBash(pChar);
        break;
    case 2:
        pChar->nX = (int16_t)(pChar->aActParam[0] >> 16);
        pChar->nY = (int16_t)pChar->aActParam[0];
        if (PLAYER_pActivePlayer == pChar) {
            MAP_SetFocus(pChar->nX, pChar->nY);
        }
        break;
    case 3:
        CHAR_ProcessAction(pChar);
        pChar->nActHitCount++;
        char_EndSkill(pChar);
        break;
    default:
        break;
    }
}

/* Remembers where a target stands now (name invented). */
static void char_AddTransTarget(CHAR *pTarget)
{
    int i = ACTTRANSSYSTEM_nTargetCount++;

    ACTTRANSSYSTEM_pTarget[i] = pTarget;
    ACTTRANSSYSTEM_nCoordX[i] = pTarget->nX;
    ACTTRANSSYSTEM_nCoordY[i] = pTarget->nY;
}

/* An effect where each of them stood (name invented) */
static void char_AddTransEffect(int nEffectID)
{
    for (int i = 0; i < ACTTRANSSYSTEM_nTargetCount; i++) {
        EFFECTSYSTEM_AddEffectEx(nEffectID, (int16_t)ACTTRANSSYSTEM_nCoordX[i],
                                 (int16_t)ACTTRANSSYSTEM_nCoordY[i], 0, 0);
    }
}

/* Everybody the current action reaches (name invented) */
static int char_MakeActionTargetList(CHAR *pChar, CHAR **ppList)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(pChar->pAction->nID);

    return CHAR_MakeTargetList(pChar, pChar->pTarget, pChar->nX, pChar->nY, pData->nType, pData->nRange, ppList,
                               ACTTRANSSYSTEM_TARGET_SIZE);
}

/* 0x0019d47c size 652 : falls down where the steered hero stood at the beginning */
void CHAR_ProcessMeteo(CHAR *pChar, int nActID)
{
    CHAR *apTarget[ACTTRANSSYSTEM_TARGET_SIZE];
    int nCount;

    switch (pChar->nActFrame) {
    case 0:
        nCount = char_MakeActionTargetList(pChar, apTarget);
        ACTTRANSSYSTEM_nTargetCount = 0;
        for (int i = 0; i < nCount; i++) {
            if (apTarget[i] != NULL && apTarget[i]->nID == PLAYER_pActivePlayer->nID &&
                apTarget[i]->nState == CHAR_STATE_NORMAL) {
                /* PORT: always the first entry; the original writes entry i and then reads the first */
                char_AddTransTarget(apTarget[i]);
                break;
            }
        }
        break;
    case 10:
    case 20:
        char_AddTransEffect(nActID == ACT_METEO_BLUE ? 0xc : 0xa);
        break;
    case 35:
        char_AddTransEffect(0x1d);
        break;
    case 40:
        CHAR_ProcessAction(pChar);
        break;
    default:
        break;
    }
}

/* 0x0019d7e0 size 580 */
void CHAR_ProcessDeadSpace(CHAR *pChar)
{
    CHAR *apTarget[ACTTRANSSYSTEM_TARGET_SIZE];
    int nCount;

    switch (pChar->nActFrame) {
    case 0:
        nCount = char_MakeActionTargetList(pChar, apTarget);
        ACTTRANSSYSTEM_nTargetCount = 0;
        for (int i = 0; i < nCount; i++) {
            /* PORT: the original leaves the entry of a dead one as it was */
            if (apTarget[i] != NULL && apTarget[i]->nState == CHAR_STATE_NORMAL) {
                char_AddTransTarget(apTarget[i]);
            }
        }
        break;
    case 1:
        char_AddTransEffect(0x18);
        break;
    case 5:
        char_AddTransEffect(0x1af);
        break;
    case 13:
        CHAR_ProcessAction(pChar);
        break;
    default:
        break;
    }
}

/* 0x0019da24 size 120 : the screen gets dark before it */
void CHAR_ProcessShinyLight(CHAR *pChar)
{
    switch (pChar->nActFrame) {
    case 0:
        GAMEPLAY_nFillColor = COLOR_nValue[0];
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        GAMEPLAY_nFillTrans = 100 - 20 * pChar->nActFrame;
        break;
    case 8:
        CHAR_ProcessAction(pChar);
        GAMEPLAY_nFillTrans = 100;
        break;
    default:
        break;
    }
}

/* 0x0019da9c size 216 : the second blow comes from the left hand */
void CHAR_ProcessDoubleAttack(CHAR *pChar)
{
    int bFast = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON) <= 0; /* or none: the quicker animation */

    if (pChar->nActFrame == (bFast ? 1 : 2)) {
        CHAR_ProcessAction(pChar);
    } else if (pChar->nActFrame == (bFast ? 3 : 5)) {
        pChar->nTownFlags |= CHAR_TOWNFLAG_LEFT;
        CHAR_ProcessAction(pChar);
        pChar->nTownFlags &= (uint8_t)~CHAR_TOWNFLAG_LEFT;
    }
    pChar->nActHitCount++;
}
