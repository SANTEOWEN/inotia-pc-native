/* hatesystem.c - HATE: which character is how angry with whom. Monsters go
 * for the target they hate most. The entries in use come first. */
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"

#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/state/clet.h"

HATE  *HATESYSTEM_pPool;
int8_t HATESYSTEM_nCount;

/* 0x001b3fc4 size 16 */
void HATE_Initialize(HATE *pHate)
{
    pHate->nTime = 0;
    pHate->pWho = NULL;
    pHate->pTarget = NULL;
    pHate->nHate = 0;
}

/* 0x001b3fd4 size 36 */
void HATE_Copy(const HATE *pFrom, HATE *pTo)
{
    if (pFrom != NULL && pTo != NULL) {
        *pTo = *pFrom;
    }
}

/* 0x001b3ff8 size 104 */
int HATESYSTEM_Create(void)
{
    HATESYSTEM_nCount = 0;
    HATESYSTEM_pPool = MEM_Malloc(HATESYSTEM_POOL_SIZE * sizeof(HATE));
    if (HATESYSTEM_pPool == NULL) {
        return 0;
    }
    HATESYSTEM_Initialize();
    return 1;
}

/* 0x001b4060 size 60 */
void HATESYSTEM_Initialize(void)
{
    for (int i = 0; i < HATESYSTEM_POOL_SIZE; i++) {
        HATE_Initialize(&HATESYSTEM_pPool[i]);
    }
    HATESYSTEM_nCount = 0;
    PLAYER_InitializeHate();
}

/* 0x001b409c size 60 */
void HATESYSTEM_Destroy(void)
{
    if (HATESYSTEM_pPool != NULL) {
        MEM_Free(HATESYSTEM_pPool);
        HATESYSTEM_pPool = NULL;
    }
    HATESYSTEM_nCount = 0;
}

/* 0x001b40d8 size 84 */
int HATESYSTEM_GetOldestSlot(void)
{
    int nSlot = 0;

    if (HATESYSTEM_nCount < 1) {
        return -1;
    }
    for (int i = 1; i < HATESYSTEM_nCount; i++) {
        if (HATESYSTEM_pPool[i].nTime < HATESYSTEM_pPool[nSlot].nTime) {
            nSlot = i;
        }
    }
    return nSlot;
}

/* 0x001b412c size 164 : the next free slot; throws the oldest entry out when
 * all are in use */
int HATESYSTEM_AllocateSlot(void)
{
    if (HATESYSTEM_nCount >= HATESYSTEM_POOL_SIZE) {
        HATESYSTEM_RemoveSlot(HATESYSTEM_GetOldestSlot());
    }
    return HATESYSTEM_nCount;
}

/* 0x001b41d0 size 136 : the last entry takes the place of the removed one */
int HATESYSTEM_RemoveSlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= HATESYSTEM_nCount) {
        return 0;
    }
    if (HATESYSTEM_nCount > 1) {
        HATESYSTEM_CopySlot(HATESYSTEM_nCount - 1, nSlot);
    }
    HATE_Initialize(&HATESYSTEM_pPool[HATESYSTEM_nCount - 1]);
    HATESYSTEM_nCount--;
    return 1;
}

/* 0x001b4258 size 100 */
int HATESYSTEM_Find(const CHAR *pWho, const CHAR *pTarget)
{
    for (int i = 0; i < HATESYSTEM_nCount; i++) {
        if (HATESYSTEM_pPool[i].pWho == pWho && HATESYSTEM_pPool[i].pTarget == pTarget) {
            return i;
        }
    }
    return -1;
}

/* 0x001b42bc size 60 */
void HATESYSTEM_CopySlot(int nFrom, int nTo)
{
    if (HATESYSTEM_pPool != NULL) {
        HATE_Copy(&HATESYSTEM_pPool[nFrom], &HATESYSTEM_pPool[nTo]);
    }
}

/* 0x001b42f8 size 524 */
int HATESYSTEM_Add(CHAR *pWho, CHAR *pTarget, int nHate)
{
    HATE *pHate;
    int nSlot;
    int nReduction;

    if (CHAR_IsFriendly(pWho, PLAYER_pActivePlayer)) {
        if (CHAR_IsHostile(pWho, pTarget)) {
            PLAYER_AddHate();
        }
        PLAYER_nDamageCount++;
        return 0;
    }
    if (pWho->nStateMask >> CHARSTATE_PROVOKED & 1) {
        const CHARSTATE *pState = CHAR_FindCharState(pWho, CHARSTATE_PROVOKED);

        if (pState != NULL && pState->pCaster != pTarget) {
            return 0;
        }
    }
    nReduction = CHAR_GetAttr(pTarget, CHAR_ATTR_AGGRO_REDUCTION);
    if (nReduction > 0) {
        nHate -= nReduction * nHate / 1000;
    }
    nSlot = HATESYSTEM_Find(pWho, pTarget);
    if (nSlot < 0) {
        nSlot = HATESYSTEM_AllocateSlot();
        if (nSlot < 0) {
            return 0;
        }
        HATESYSTEM_nCount++;
    }
    CHAR_SetCombatOn(pWho);
    pHate = &HATESYSTEM_pPool[nSlot];
    pHate->pWho = pWho;
    pHate->pTarget = pTarget;
    pHate->nTime = g_nGlobalCoolTimeCount;
    pHate->nHate += nHate;
    return 1;
}

/* 0x001b4504 size 184 */
void HATESYSTEM_RemoveCharacter(const CHAR *pChar)
{
    int i = 0;

    while (i < HATESYSTEM_nCount) {
        if (HATESYSTEM_pPool[i].pWho == pChar || HATESYSTEM_pPool[i].pTarget == pChar) {
            HATESYSTEM_RemoveSlot(i);
        } else {
            i++;
        }
    }
}

/* 0x001b45bc size 168 */
void HATESYSTEM_RemoveWho(const CHAR *pWho)
{
    int i = 0;

    while (i < HATESYSTEM_nCount) {
        if (HATESYSTEM_pPool[i].pWho == pWho) {
            HATESYSTEM_RemoveSlot(i);
        } else {
            i++;
        }
    }
}

/* 0x001b4664 size 288 : forgets targets that are out of sight */
void HATESYSTEM_Process(void)
{
    int i = 0;

    while (i < HATESYSTEM_nCount) {
        HATE *pHate = &HATESYSTEM_pPool[i];

        if (CHAR_GetDistance(pHate->pWho, pHate->pTarget) > CHAR_GetSight(pHate->pWho)) {
            pHate->nHate = MASTERMODE_FadeHate(pHate->pWho, pHate->nHate); /* PORT: (nHate >> 1) - 10 */
        }
        if (pHate->nHate < 1) {
            HATESYSTEM_RemoveSlot(i);
        } else {
            i++;
        }
    }
}

/* 0x001b4784 size 220 */
int HATESYSTEM_GetMaxHateSlot(CHAR *pWho)
{
    int nSlot = -1;

    for (int i = 0; i < HATESYSTEM_nCount; i++) {
        const HATE *pHate = &HATESYSTEM_pPool[i];

        if (pHate->pWho == pWho && CHAR_CanCatchTarget(pWho, pHate->pTarget, 0, -1, 0, 0) &&
            (nSlot == -1 || pHate->nHate > HATESYSTEM_pPool[nSlot].nHate)) {
            nSlot = i;
        }
    }
    return nSlot;
}

/* 0x001b4860 size 168 */
void HATESYSTEM_CalculateAll(CHAR *pTarget, int nOp, int nOperand)
{
    for (int i = 0; i < HATESYSTEM_nCount; i++) {
        HATE *pHate = &HATESYSTEM_pPool[i];

        if (pHate->pWho == pTarget) {
            pHate->nHate = UTIL_Calculate(nOp, pHate->nHate, nOperand);
        }
    }
}
