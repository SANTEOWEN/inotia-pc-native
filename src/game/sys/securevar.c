/* SV: shadow copies of the values a memory editor would go for. */
#include "game/sys/securevar.h"

#include <stdlib.h>
#include <string.h>

#include "game/state/state_extern.h"
#include "platform/cs/cs.h"

/* The checked part of a CHAR (0x430 bytes; the rest belongs to the CHAR
 * module). Names invented. */
typedef struct SV_CHARACTER {
    uint8_t unk_0[0x250];
    uint8_t aStat1[5];   /* +0x250 */
    uint8_t unk_255;
    int16_t aStat2[5];   /* +0x256 */
    uint8_t aStat3[5];   /* +0x260 */
    uint8_t unk_265;
    int16_t aStat4[5];   /* +0x266 */
    uint8_t unk_270[0x42];
    uint8_t aStat5[16];  /* +0x2b2 */
    uint8_t unk_2c2[0x16e];
} SV_CHARACTER;

_Static_assert(sizeof(SV_CHARACTER) == 0x430, "SV_CHARACTER");

/* Store handles, -1 = not stored yet */
static intptr_t s_hGold = -1;          /* 0x2d7b28 */
static intptr_t s_hTStatPoint = -1;    /* 0x2d7b30 */
static intptr_t s_hInfoStatPoint = -1; /* 0x2d7b38 */
static intptr_t s_hTSkillPoint = -1;   /* 0x2d7b40 */
static intptr_t s_hMainCharacter = -1; /* 0x2d7b48 */

static void SV_Store(intptr_t *pHandle, const void *pData, int nSize)
{
    if (*pHandle == -1)
        *pHandle = CS_hlpSecureVariableAdd(pData, nSize);
    else
        CS_hlpSecureVariableSet((int)*pHandle, pData, nSize);
}

static int SV_MatchInt(intptr_t hValue, int nValue)
{
    int nStored = 0;

    if (hValue == -1)
        return 1;
    CS_hlpSecureVariableGet((int)hValue, &nStored, sizeof nStored);
    return nStored == nValue;
}

/* 0x2283b0 size 68 */
void SecureVariableInit(void)
{
    CS_hlpSecureVariableCreate(6);
    s_hGold = -1;
    s_hTStatPoint = -1;
    s_hInfoStatPoint = -1;
    s_hTSkillPoint = -1;
    s_hMainCharacter = -1;
}

/* 0x2283f4 size 4 */
void SecureVariableDestroy(void)
{
    CS_hlpSecureVariableDestroy();
}

/* 0x2283f8 size 64 */
void SV_IDInfoInit(void)
{
    if (s_hMainCharacter != -1) {
        CS_hlpSecureVariableRemove((int)s_hMainCharacter);
        s_hMainCharacter = -1;
        PLAYER_pMainPlayer = NULL;
    }
}

/* 0x228438 size 120 */
void SV_GoldSet(int64_t nGold)
{
    SV_Store(&s_hGold, &nGold, sizeof nGold);
}

/* 0x2284b0 size 120 */
int SV_GoldGet(int64_t nGold)
{
    int64_t nStored = 0;

    if (s_hGold == -1)
        return 1;
    CS_hlpSecureVariableGet((int)s_hGold, &nStored, sizeof nStored);
    return nStored == nGold;
}

/* 0x228528 size 120 */
void SV_TStatPointSet(int nPoint)
{
    SV_Store(&s_hTStatPoint, &nPoint, sizeof nPoint);
}

/* 0x2285a0 size 120 */
int SV_TStatPointGet(int nPoint)
{
    return SV_MatchInt(s_hTStatPoint, nPoint);
}

/* 0x228618 size 120 */
void SV_InfoStatPointSet(int nPoint)
{
    SV_Store(&s_hInfoStatPoint, &nPoint, sizeof nPoint);
}

/* 0x228690 size 120 */
int SV_InfoStatPointGet(int nPoint)
{
    return SV_MatchInt(s_hInfoStatPoint, nPoint);
}

/* 0x228708 size 120 */
void SV_TSkillPointSet(int nPoint)
{
    SV_Store(&s_hTSkillPoint, &nPoint, sizeof nPoint);
}

/* 0x228780 size 120 */
int SV_TSkillPointGet(int nPoint)
{
    return SV_MatchInt(s_hTSkillPoint, nPoint);
}

/* 0x2287f8 size 100 */
void SV_MainCharacterSet(const void *pCharacter)
{
    if (PLAYER_pMainPlayer != NULL && PLAYER_pMainPlayer == pCharacter)
        SV_Store(&s_hMainCharacter, pCharacter, sizeof(SV_CHARACTER));
}

/* 0x22885c size 716 */
int SV_MainCharacterGet(const void *pCharacter)
{
    const SV_CHARACTER *pNow = pCharacter;
    SV_CHARACTER *pStored;
    int bMatch;

    if (PLAYER_pMainPlayer == NULL || PLAYER_pMainPlayer != pCharacter || s_hMainCharacter == -1)
        return 1;
    pStored = malloc(sizeof *pStored);
    if (pStored == NULL)
        return 1;
    bMatch = CS_hlpSecureVariableGet((int)s_hMainCharacter, pStored, sizeof *pStored) < 0 ||
             (memcmp(pNow->aStat1, pStored->aStat1, sizeof pNow->aStat1) == 0 &&
              memcmp(pNow->aStat2, pStored->aStat2, sizeof pNow->aStat2) == 0 &&
              memcmp(pNow->aStat3, pStored->aStat3, sizeof pNow->aStat3) == 0 &&
              memcmp(pNow->aStat4, pStored->aStat4, sizeof pNow->aStat4) == 0 &&
              memcmp(pNow->aStat5, pStored->aStat5, sizeof pNow->aStat5) == 0);
    free(pStored);
    return bMatch;
}
