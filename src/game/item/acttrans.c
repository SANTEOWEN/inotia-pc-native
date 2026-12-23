/* acttrans.c - ACTTRANS_*, ACTTRANSSYSTEM_*: see acttrans.h. */
#include "game/item/acttrans.h"
#include "game/char/act.h"

#include <stddef.h>

#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/instanteffect.h"
#include "game/draw/snasys_draw.h"
#include "game/draw/spr_draw.h"
#include "game/item/item_extern.h"
#include "game/monster/charboss.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

#define PACK_EFFECT            7
#define ACT_DIVINE_LIGHTING    0x58
#define EFFECT_DIVINE_LIGHTING 0x17e
#define TRACE_SPEED_DEFAULT    12
#define EFFECTINFO_FLAG_SCREEN 0x20
#define ADD_MODE_RADIATE       4 /* ACTTRANSMIT_ADDBASE_Record.nMode */

ACTTRANS *ACTTRANSSYSTEM_pPool;
uint32_t  ACTTRANSSYSTEM_nUsedInfo; /* PORT: 64 bits in the original, only 32 used */
int       ACTTRANSSYSTEM_nTargetCount;
CHAR     *ACTTRANSSYSTEM_pTarget[ACTTRANSSYSTEM_TARGET_SIZE];
int32_t   ACTTRANSSYSTEM_nCoordX[ACTTRANSSYSTEM_TARGET_SIZE];
int32_t   ACTTRANSSYSTEM_nCoordY[ACTTRANSSYSTEM_TARGET_SIZE];

/* 0x0b37c8: where the twelve bolts strike, around the character */
static const int32_t s_anDivineLighting[12][2] = {
    { 2, -100 }, { 47, -51 }, { 95, -85 }, { 100, 2 }, { 51, 47 }, { 85, 95 },
    { -2, 100 }, { -47, 51 }, { -95, 85 }, { -100, -2 }, { -51, -47 }, { -85, -95 }
};

/* PORT: the original reads rows without a check; these return NULL outside the table. */
static const EFFECTINFOBASE_Record *EffectInfo(int nID)
{
    return nID >= 0 && nID < EFFECTINFOBASE_nRecordCount ? EFFECTINFOBASE_GET(nID) : NULL;
}

static const ACTTRANSMITBASE_Record *Transmit(int nID)
{
    return nID >= 0 && nID < ACTTRANSMITBASE_nRecordCount ? ACTTRANSMITBASE_GET(nID) : NULL;
}

static const ACTTRANSMIT_ADDBASE_Record *TransmitAdd(int nID)
{
    return nID >= 0 && nID < ACTTRANSMIT_ADDBASE_nRecordCount ? ACTTRANSMIT_ADDBASE_GET(nID) : NULL;
}

/* ---- one entry -------------------------------------------------------------------- */

/* 0x1801bc size 12 */
void ACTTRANS_Initialize(ACTTRANS *pTrans)
{
    pTrans->nState = ACTTRANS_STATE_NEW;
    pTrans->pChar = NULL;
    pTrans->pTarget = NULL;
}

/* 0x1801c8 size 96 */
int ACTTRANS_ProcessEffectDivineLighting(ACTTRANS *pTrans)
{
    const int32_t *pOffset;

    if (pTrans->nFrame >= 12)
        return 0;
    pOffset = s_anDivineLighting[pTrans->nFrame];
    EFFECTSYSTEM_AddEffectEx(EFFECT_DIVINE_LIGHTING, (int16_t)(pTrans->pChar->nX + pOffset[0]),
                             (int16_t)(pTrans->pChar->nY + pOffset[1]), 0, 0);
    return 1;
}

/* 0x180228 size 208 */
int ACTTRANS_ProcessEffect(ACTTRANS *pTrans)
{
    if (pTrans->nActID == ACT_DIVINE_LIGHTING && !ACTTRANS_ProcessEffectDivineLighting(pTrans))
        return 0;
    if (pTrans->nState == ACTTRANS_STATE_NEW)
        pTrans->nState = ACTTRANS_STATE_MOVE;
    else
        pTrans->nFrame++;
    if (pTrans->nFrame == pTrans->nHitFrame) {
        pTrans->nState = ACTTRANS_STATE_DONE;
        ACTTRANS_ProcessAction(pTrans);
    }
    return pTrans->nFrame < pTrans->nFrameCount || pTrans->nActID == ACT_DIVINE_LIGHTING;
}

/* 0x1802f8 size 400 */
void ACTTRANS_ProcessAction(ACTTRANS *pTrans)
{
    const ACTTRANSMITBASE_Record *pTransmit;
    const EFFECTINFOBASE_Record  *pInfo;

    if (pTrans == NULL)
        return;
    CHAR_ProcessActionDirectByActTrans(pTrans);
    pTransmit = Transmit(pTrans->nTransmitID);
    pInfo = pTransmit != NULL ? EffectInfo(pTransmit->nHitEffect) : NULL;
    if (pInfo != NULL)
        EFFECTSYSTEM_AddEffectWithEffectID(pTransmit->nHitEffect, pTrans->nX, pTrans->nY,
                                           pInfo->nLayer, 0);
    /* PORT: for acts 0xb1 and 0xb2 the original shakes when a local that nobody sets is 1
     * (CHAR_ProcessActionDirectByActTrans gets its address and ignores it); never here. */
    if (pTrans->nActID != 0xb1 && pTrans->nActID != 0xb2) {
        const ACTDATABASE_Record *pAct = ACTDATABASE_GET(pTrans->nActID);

        if (pAct->nFlags & ACT_FLAG_SHAKE)
            MAP_SetShake(1);
        if (pAct->nVibration != 0)
            VIBRATION_Play(pAct->nVibration);
    }
    CHARBOSS_AddEffectHolyBless(pTrans);
}

/* One step of nSpeed pixels towards nDestX, nDestY, in the original's integer arithmetic.
 * The original has it twice, in ProcessTrace and ProcessPosition. */
static void MoveToDest(ACTTRANS *pTrans, int nSpeed)
{
    int nDX = pTrans->nDestX - pTrans->nX;
    int nDY = pTrans->nDestY - pTrans->nY;
    int nSignX = nDX < 0 ? -1 : 1;
    int nSignY = nDY < 0 ? -1 : 1;
    int nMoveX, nMoveY;

    if (nDX == 0) {
        nMoveX = 0;
        nMoveY = nSignY * nSpeed;
    } else if (nDY == 0) {
        nMoveX = nSignX * nSpeed;
        nMoveY = 0;
    } else {
        int nSquare = nDX * nDX + nDY * nDY;

        if (MATH_Abs(nDY) < MATH_Abs(nDX)) {
            nMoveX = nSignX * nSpeed * nDX * nDX / nSquare;
            nMoveY = nDY + (nMoveX - nDX) * (nDY * 100 / nDX) / 100;
        } else {
            nMoveY = nSignY * nSpeed * nDY * nDY / nSquare;
            nMoveX = nDX + (nMoveY - nDY) * (nDX * 100 / nDY) / 100;
        }
    }
    pTrans->nX = (int16_t)(pTrans->nX + nMoveX);
    pTrans->nY = (int16_t)(pTrans->nY + nMoveY);
}

static int GetTraceSpeed(const ACTTRANS *pTrans)
{
    const ACTTRANSMITBASE_Record     *pTransmit = Transmit(pTrans->nTransmitID);
    const ACTTRANSMIT_ADDBASE_Record *pAdd =
        pTransmit != NULL ? TransmitAdd(pTransmit->nAddID) : NULL;

    return pAdd != NULL ? pAdd->nTraceSpeed : TRACE_SPEED_DEFAULT;
}

/* 0x180488 size 632 */
int ACTTRANS_ProcessTrace(ACTTRANS *pTrans)
{
    const ACTTRANSMITBASE_Record *pFirst;
    int nSpeed;

    if (pTrans->nState == ACTTRANS_STATE_DONE)
        return 0;
    pFirst = Transmit(ACTDATABASE_GET(pTrans->nActID)->nActTransmit);
    nSpeed = pFirst == NULL || pFirst->nAddID < 0 ? TRACE_SPEED_DEFAULT : GetTraceSpeed(pTrans);
    pTrans->nDestX = pTrans->pTarget->nX;
    pTrans->nDestY = pTrans->pTarget->nY;
    if (MATH_GetDistance(pTrans->nX, pTrans->nY, pTrans->nDestX, pTrans->nDestY) < nSpeed) {
        pTrans->nX = pTrans->nDestX;
        pTrans->nY = pTrans->nDestY;
        ACTTRANS_ProcessAction(pTrans);
        pTrans->nState = ACTTRANS_STATE_DONE;
        return 1;
    }
    MoveToDest(pTrans, nSpeed);
    if (pTrans->nState == ACTTRANS_STATE_NEW)
        pTrans->nState = ACTTRANS_STATE_MOVE;
    else
        pTrans->nFrame++;
    return 1;
}

/* 0x180700 size 564 */
int ACTTRANS_ProcessPosition(ACTTRANS *pTrans)
{
    int nSpeed;

    if (pTrans->nState == ACTTRANS_STATE_DONE)
        return 0;
    nSpeed = GetTraceSpeed(pTrans);
    if (MATH_GetDistance(pTrans->nX, pTrans->nY, pTrans->nDestX, pTrans->nDestY) >= nSpeed) {
        MoveToDest(pTrans, nSpeed);
        if (pTrans->nState == ACTTRANS_STATE_NEW) {
            pTrans->nState = ACTTRANS_STATE_MOVE;
            return 1;
        }
        pTrans->nFrame++;
        if (pTrans->nFrame < pTrans->nHitFrame)
            return 1;
    }
    pTrans->nX = pTrans->nDestX;
    pTrans->nY = pTrans->nDestY;
    pTrans->nState = ACTTRANS_STATE_DONE;
    ACTTRANS_ProcessAction(pTrans);
    return 1;
}

/* 0x180934 size 456 */
int ACTTRANS_AddEffect(ACTTRANS *pTrans, int nEffectID)
{
    const EFFECTINFOBASE_Record *pInfo = EffectInfo(nEffectID);
    EFFECT *pEffect;
    int     nFrameCount;

    if (pTrans == NULL || pInfo == NULL || pInfo->nAnimation < 0)
        return 0;
    nFrameCount = SNASYS_GetFrameSize(pInfo->nSprite, pInfo->nAnimation);
    if (nFrameCount <= 0)
        return 0;
    pEffect = EFFECTPOOL_Allocate();
    if (pEffect == NULL)
        return 0;
    pEffect->nPack = pInfo->nSprite;
    pEffect->nEffectID = (int16_t)nEffectID;
    pEffect->nAnimation = pInfo->nAnimation;
    pEffect->nFrame = 0;
    pEffect->nFrameCount = (int8_t)nFrameCount;
    if (pInfo->nFlags & EFFECTINFO_FLAG_SCREEN) {
        pEffect->nX = (int16_t)(MAP_nDisplayBTX * 16 + (GRP_nScreenWidth >> 1) - MAP_nDisplayBX);
        pEffect->nY = (int16_t)(MAP_nDisplayBTY * 16 + (GRP_nScreenHeight >> 1) - MAP_nDisplayBY);
    } else {
        pEffect->nX = pTrans->nX;
        pEffect->nY = pTrans->nY;
    }
    EFFECTLIST_AddHead(pInfo->nLayer != 0 ? &EFFECTSYSTEM_pGroundList : &EFFECTSYSTEM_pTopList,
                       pEffect);
    return 1;
}

/* ---- the pool ---------------------------------------------------------------------- */

/* 0x180afc size 340 */
void ACTTRANSSYSTEM_Initialize(void)
{
    int i;

    ACTTRANSSYSTEM_nUsedInfo = 0;
    if (ACTTRANSSYSTEM_pPool == NULL) /* PORT: not checked in the original */
        return;
    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++)
        ACTTRANS_Initialize(&ACTTRANSSYSTEM_pPool[i]);
}

/* 0x180c50 size 380 */
void ACTTRANSSYSTEM_Create(void)
{
    ACTTRANSSYSTEM_pPool = (ACTTRANS *)MEM_Malloc(ACTTRANSSYSTEM_POOL_SIZE * sizeof(ACTTRANS));
    ACTTRANSSYSTEM_Initialize();
}

/* 0x180dcc size 60 */
void ACTTRANSSYSTEM_Destroy(void)
{
    ACTTRANSSYSTEM_nUsedInfo = 0;
    if (ACTTRANSSYSTEM_pPool != NULL) {
        MEM_Free(ACTTRANSSYSTEM_pPool);
        ACTTRANSSYSTEM_pPool = NULL;
    }
    INSTANTEFFECT_Destroy();
}

/* 0x180e08 size 72 */
void ACTTRANSSYSTEM_Free(int nIndex)
{
    ACTTRANS_Initialize(&ACTTRANSSYSTEM_pPool[nIndex]);
    ACTTRANSSYSTEM_nUsedInfo &= ~((uint32_t)1 << nIndex);
}

/* 0x180e50 size 448 */
void ACTTRANSSYSTEM_Process(void)
{
    int i;

    if (ACTTRANSSYSTEM_nUsedInfo == 0)
        return;
    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++) {
        ACTTRANS *pTrans = &ACTTRANSSYSTEM_pPool[i];
        int bLive = 0;

        if (!(ACTTRANSSYSTEM_nUsedInfo >> i & 1))
            continue;
        switch (pTrans->nMoveType) {
        case ACTTRANS_MOVE_EFFECT:
            bLive = ACTTRANS_ProcessEffect(pTrans);
            break;
        case ACTTRANS_MOVE_TRACE:
            bLive = ACTTRANS_ProcessTrace(pTrans);
            break;
        case ACTTRANS_MOVE_POSITION:
        case ACTTRANS_MOVE_TARGETLIST:
            bLive = ACTTRANS_ProcessPosition(pTrans);
            break;
        }
        if (!bLive)
            ACTTRANSSYSTEM_Free(i);
    }
}

/* 0x181010 size 100 */
void ACTTRANSSYSTEM_RemoveAll(void)
{
    int i;

    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++)
        if (ACTTRANSSYSTEM_nUsedInfo >> i & 1)
            ACTTRANSSYSTEM_Free(i);
}

/* 0x181884 size 80 */
int ACTTRANSSYSTEM_Allocate(void)
{
    int i;

    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++) {
        if (!(ACTTRANSSYSTEM_nUsedInfo >> i & 1)) {
            ACTTRANSSYSTEM_nUsedInfo |= (uint32_t)1 << i;
            return i;
        }
    }
    return -1;
}

/* ---- drawing ------------------------------------------------------------------------ */

/* 0x181074 size 1604 */
void ACTTRANSSYSTEM_Draw(void)
{
    /* Original bug: only a sprite that turns sets this, so a sprite that does not turn
     * takes the offset of the one before it. */
    int nSpriteOffset = 0;
    int i;

    for (i = 0; i < ACTTRANSSYSTEM_POOL_SIZE; i++) {
        ACTTRANS *pTrans = &ACTTRANSSYSTEM_pPool[i];
        const ACTTRANSMITBASE_Record *pTransmit;
        const EFFECTINFOBASE_Record  *pInfo;
        int x, y, nDX, nDY;

        if (!(ACTTRANSSYSTEM_nUsedInfo >> i & 1))
            continue;
        if (pTrans->nMoveType > ACTTRANS_MOVE_TARGETLIST) {
            ACTTRANSSYSTEM_Free(i);
            continue;
        }
        x = pTrans->nX - MAP_nDisplayBTX * 16 + MAP_nDisplayBX;
        y = pTrans->nY - MAP_nDisplayBTY * 16 + MAP_nDisplayBY;
        pInfo = EffectInfo(pTrans->nEffectID);
        if (pTrans->nMoveType == ACTTRANS_MOVE_EFFECT) {
            if (pInfo != NULL)
                SNASYS_DrawAnimationAsPaletteID(pInfo->nSprite, pInfo->nAnimation, pTrans->nFrame,
                                                x, y, 0, pInfo->nPalette);
            continue;
        }
        pTransmit = Transmit(pTrans->nTransmitID);
        if (pTransmit == NULL)
            continue;
        nDX = pTrans->nDestX - pTrans->pChar->nX;
        nDY = pTrans->nDestY - pTrans->pChar->nY;
        if (pTransmit->nFlags & ACTTRANSMIT_FLAG_SPRITE) {
            const SPR *pSpr;

            if (pTransmit->nFlags & ACTTRANSMIT_FLAG_ROTATE)
                nSpriteOffset = ACTTRANSSYSTEM_GetSpriteOffset(pTrans, nDX, nDY);
            pSpr = SNASYS_GetSprite(PACK_EFFECT, pTrans->nEffectID + nSpriteOffset);
            if (pSpr == NULL)
                continue;
            if (pTransmit->nFlags & ACTTRANSMIT_FLAG_SCREEN) {
                GRP_AddFilter(GRP_FILTER_SCREEN);
                SPR_DrawRotate(pSpr, x, y, pTrans->nAngle);
                GRP_RemoveFilter();
            } else {
                SPR_DrawRotate(pSpr, x, y, pTrans->nAngle);
            }
        } else if (pInfo != NULL) {
            int nFrame = pTrans->nFrame;

            if (pTransmit->nFlags & ACTTRANSMIT_FLAG_ROTATE)
                ACTTRANSSYSTEM_SetRotate(pTrans, nDX, nDY);
            if (pTrans->nFrameCount != 0)
                nFrame %= pTrans->nFrameCount;
            SNASYS_DrawAnimationTransmit(pInfo->nSprite, pInfo->nAnimation, nFrame, x, y,
                                         pTrans->nAngle,
                                         SNASYS_GetPalette(pInfo->nSprite, pInfo->nPalette));
        }
    }
    if (!INSTANTEFFECT_IsEmpty())
        INSTANTEFFECT_ProcessAndDraw();
}

/* 0x1816b8 size 208 */
int ACTTRANSSYSTEM_GetSpriteOffset(ACTTRANS *pTrans, int nDX, int nDY)
{
    int nSlope = nDX != 0 ? MATH_Abs(nDY * 100 / nDX) : 504;
    int nFlat, nSteep; /* steps from the x axis, from the y axis */

    if (nSlope >= 504) {
        pTrans->nAngle = nDY < 1 ? 180 : 0;
        return 0;
    }
    if (nSlope < 21) {
        pTrans->nAngle = nDX < 1 ? 90 : 270;
        return 0;
    }
    nSteep = nSlope < 68 ? 3 : nSlope <= 150 ? 2 : 1;
    nFlat = nSlope < 68 ? 1 : nSlope <= 150 ? 2 : 3;
    if (nDX < 0) {
        pTrans->nAngle = nDY >= 0 ? 90 : 180;
        return nDY >= 0 ? nFlat : nSteep;
    }
    pTrans->nAngle = nDY >= 0 ? 0 : 270;
    return nDY >= 0 ? nSteep : nFlat;
}

/* 0x181788 size 252 */
void ACTTRANSSYSTEM_SetRotate(ACTTRANS *pTrans, int nDX, int nDY)
{
    int nSlope = nDX != 0 ? MATH_Abs(nDY * 100 / nDX) : 504;
    int nAngle;

    if (nSlope >= 504)
        nAngle = nDY < 1 ? 270 : 90;
    else if (nSlope < 21)
        nAngle = nDX < 1 ? 180 : 0;
    else if (nSlope < 68)
        nAngle = nDX < 0 ? (nDY >= 0 ? 157 : 203) : (nDY >= 0 ? 23 : 337);
    else if (nSlope <= 150)
        nAngle = nDX < 0 ? (nDY >= 0 ? 135 : 225) : (nDY >= 0 ? 45 : 315);
    else
        nAngle = nDX < 0 ? (nDY >= 0 ? 112 : 248) : (nDY >= 0 ? 68 : 292);
    pTrans->nAngle = (int16_t)nAngle;
}

/* ---- creation ------------------------------------------------------------------------ */

static int GetFrameCount(const ACTTRANSMITBASE_Record *pTransmit)
{
    const EFFECTINFOBASE_Record *pInfo = EffectInfo(pTransmit->nEffectID);

    return pInfo != NULL ? SNASYS_GetFrameSize(pInfo->nSprite, pInfo->nAnimation) : 0;
}

static void SetStart(ACTTRANS *pTrans, const CHAR *pChar, const ACTTRANSMIT_ADDBASE_Record *pAdd)
{
    pTrans->nX = (int16_t)(pChar->nX + pAdd->nOffsetX);
    pTrans->nY = (int16_t)(pChar->nY + pAdd->nOffsetY);
}

/* 0x1818d4 size 2628 */
ACTTRANS *ACTTRANSSYSTEM_Make(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel)
{
    const ACTDATABASE_Record *pAct = ACTDATABASE_GET(nActID);
    ACTTRANS *pFirst = NULL;
    int bFailed = 0;
    int i;

    if (pAct->nActTransmit < 0)
        return NULL;
    for (i = 0; i < pAct->nActTransmitCount; i++) {
        int nTransmitID = pAct->nActTransmit + i;
        const ACTTRANSMITBASE_Record *pTransmit = Transmit(nTransmitID);
        int nAddID, nCopies, nCopy;

        if (pTransmit == NULL)
            return NULL;
        nAddID = pTransmit->nAddID;
        nCopies = pTransmit->nCountMode < 2 ? 1 : pTransmit->nCountMode;
        for (nCopy = 0; nCopy < nCopies; nCopy++, nAddID++) {
            int nIndex = ACTTRANSSYSTEM_Allocate();
            const ACTTRANSMIT_ADDBASE_Record *pAdd;
            ACTTRANS *pTrans;
            int nFrames = 0;
            int j;

            if (nIndex < 0)
                return NULL; /* as the original: also when some were made */
            pTrans = &ACTTRANSSYSTEM_pPool[nIndex];
            if (!(pTransmit->nFlags & ACTTRANSMIT_FLAG_SPRITE))
                nFrames = GetFrameCount(pTransmit);
            pTrans->pChar = pChar;
            pTrans->pTarget = pTarget;
            if (pFirst == NULL)
                pFirst = pTrans;
            pTrans->nActID = (uint16_t)nActID;
            pTrans->nActLevel = (uint8_t)nLevel;
            pTrans->nAngle = 0;

            switch (pTransmit->nMoveType) {
            case ACTTRANS_MOVE_EFFECT:
                if (pTarget == NULL) {
                    bFailed = 1;
                    break;
                }
                nAddID = pTransmit->nAddID;
                pAdd = TransmitAdd(nAddID);
                pTrans->nX = pTarget->nX;
                pTrans->nY = pTarget->nY;
                if (pAdd != NULL)
                    SetStart(pTrans, pTarget, pAdd);
                pTrans->nDestX = pTrans->nX;
                pTrans->nDestY = pTrans->nY;
                break;
            case ACTTRANS_MOVE_TRACE:
                if (pTarget == NULL) {
                    bFailed = 1;
                    break;
                }
                pTrans->nDestX = pTarget->nX;
                pTrans->nDestY = (int16_t)(pTarget->nY - 10);
                nAddID = pTransmit->nAddID;
                pAdd = TransmitAdd(nAddID);
                if (pAdd != NULL) {
                    SetStart(pTrans, pChar, pAdd);
                    if (pChar->nDirection < DIR_RIGHT)
                        pTrans->nX = (int16_t)(pChar->nX - pAdd->nOffsetX);
                } else {
                    pTrans->nX = pChar->nX;
                    pTrans->nY = (int16_t)(pChar->nY - 15);
                }
                break;
            case ACTTRANS_MOVE_POSITION:
                pAdd = TransmitAdd(nAddID);
                if (pAdd == NULL)
                    break;
                SetStart(pTrans, pChar, pAdd);
                if (pAdd->nMode > ADD_MODE_RADIATE)
                    break;
                pTrans->nDestX = pTrans->nX;
                pTrans->nDestY = pTrans->nY;
                if (pAdd->nMode == ADD_MODE_RADIATE) {
                    /* the rays count as the copies of this row */
                    nCopy = pAdd->nCount < 2 ? 1 : pAdd->nCount;
                    for (j = 1; j < nCopy; j++)
                        ACTTRANSSYSTEM_MakeRadiate(pChar, pTarget, nActID, nLevel, j, nCopy);
                }
                if (pAdd->nMode >= 2)
                    pTrans->nDestX = (int16_t)(pTrans->nX + pAdd->nOffsetX2);
                if (pAdd->nMode == 1 || pAdd->nMode >= 3)
                    pTrans->nDestY = (int16_t)(pTrans->nY + pAdd->nOffsetY2);
                break;
            case ACTTRANS_MOVE_TARGETLIST:
                pAdd = TransmitAdd(nAddID);
                if (pAdd == NULL)
                    break;
                SetStart(pTrans, pChar, pAdd);
                for (j = 0; j < ACTTRANSSYSTEM_nTargetCount; j++) {
                    const CHAR *pOther = ACTTRANSSYSTEM_pTarget[j];

                    /* PORT: pTarget is not checked in the original */
                    if (pOther != NULL && pTarget != NULL && pOther->nType == pTarget->nType &&
                        pOther->nID == pTarget->nID) {
                        pTrans->nDestX = (int16_t)ACTTRANSSYSTEM_nCoordX[j];
                        pTrans->nDestY = (int16_t)ACTTRANSSYSTEM_nCoordY[j];
                    }
                }
                break;
            }
            if (bFailed) { /* and so do the rows that follow */
                ACTTRANSSYSTEM_Free(nIndex);
                break;
            }
            pTrans->nTransmitID = (uint8_t)nTransmitID;
            pTrans->nFrameCount = (uint8_t)nFrames;
            pTrans->nState = ACTTRANS_STATE_NEW;
            pTrans->nFrame = 0;
            pTrans->nHitFrame = pTransmit->nSpeed;
            pTrans->nMoveType = (uint8_t)pTransmit->nMoveType;
            pTrans->nEffectID = pTransmit->nEffectID;
        }
    }
    return pFirst;
}

/* 0x182318 size 1112 */
int ACTTRANSSYSTEM_MakeRadiate(CHAR *pChar, CHAR *pTarget, int nActID, int nLevel, int nIndex,
                               int nCount)
{
    int nTransmitID = ACTDATABASE_GET(nActID)->nActTransmit;
    const ACTTRANSMITBASE_Record *pTransmit = Transmit(nTransmitID);
    const ACTTRANSMIT_ADDBASE_Record *pAdd;
    ACTTRANS *pTrans;
    int nSlot, nLength, nDegree;

    if (pTransmit == NULL || pTransmit->nMoveType != ACTTRANS_MOVE_POSITION)
        return 0;
    pAdd = TransmitAdd(pTransmit->nAddID);
    if (pAdd == NULL || pAdd->nMode != ADD_MODE_RADIATE)
        return 0;
    nSlot = ACTTRANSSYSTEM_Allocate();
    if (nSlot < 0)
        return 0;
    pTrans = &ACTTRANSSYSTEM_pPool[nSlot];
    pTrans->pChar = pChar;
    pTrans->pTarget = pTarget;
    pTrans->nActID = (uint16_t)nActID;
    pTrans->nActLevel = (uint8_t)nLevel;
    pTrans->nAngle = 0; /* PORT: left over from the last user in the original */
    SetStart(pTrans, pChar, pAdd);
    nLength = MATH_GetDistance(0, 0, pAdd->nOffsetX2, pAdd->nOffsetY2);
    nLength += MATH_GetRandom(0, 16);
    nDegree = nCount != 0 ? nIndex * 360 / nCount : 0;
    pTrans->nDestX = (int16_t)(pTrans->nX + MATH_Cos100(nDegree) * nLength / 100);
    pTrans->nDestY = (int16_t)(pTrans->nY + MATH_Sin100(nDegree) * nLength / 100);
    pTrans->nState = ACTTRANS_STATE_NEW;
    pTrans->nFrame = 0;
    pTrans->nFrameCount = (uint8_t)GetFrameCount(pTransmit);
    pTrans->nTransmitID = (uint8_t)nTransmitID;
    pTrans->nHitFrame = pTransmit->nSpeed;
    pTrans->nMoveType = (uint8_t)pTransmit->nMoveType;
    pTrans->nEffectID = (int16_t)(pTransmit->nEffectID + MATH_GetRandom(0, pAdd->nRadiateCount - 1));
    if ((pTransmit->nFlags & ACTTRANSMIT_FLAG_ROTATE) && (pTransmit->nFlags & ACTTRANSMIT_FLAG_SPRITE))
        pTrans->nEffectID = (int16_t)(pTrans->nEffectID +
            ACTTRANSSYSTEM_GetSpriteOffset(pTrans, pTrans->nDestX - pChar->nX,
                                           pTrans->nDestY - pChar->nY));
    return 1;
}
