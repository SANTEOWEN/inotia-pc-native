/* bossrescale.c - see bossrescale.h.
 *
 * Only the level, the life and the damage change. The experience is worked out from the
 * life and the damage, and the money and the things that fall from the level, so that they
 * follow. */
#include "game/char/bossrescale.h"

#include "game/data/tables.h"

#define LEVEL_KNEE     80 /* from here on the levels move faster: 80 becomes 97 */
#define LEVEL_KNEE_NEW 97 /* and above this new level each one counts more */

#define GROWTH_LOW     173 /* for each level more, in 1/10000 */
#define GROWTH_HIGH    350
#define GROWTH_UNIT    10000
#define RATE_ONE       1000000 /* 1.0 */
#define LIFE_RATE_MAX   (RATE_ONE * 2)
#define DAMAGE_RATE_MAX (RATE_ONE / 10 * 18)

/* nFrom..nTo becomes nNewFrom..nNewTo, evenly and rounded */
static int bossrescale_Map(int nLevel, int nFrom, int nTo, int nNewFrom, int nNewTo)
{
    const int nSpan = nTo - nFrom;

    return nNewFrom + (2 * (nLevel - nFrom) * (nNewTo - nNewFrom) + nSpan) / (2 * nSpan);
}

int BOSSRESCALE_GetLevel(int nLevel)
{
    if (nLevel < BOSSRESCALE_FIRST || nLevel > BOSSRESCALE_LAST) {
        return nLevel;
    }
    if (nLevel < LEVEL_KNEE) {
        return bossrescale_Map(nLevel, BOSSRESCALE_FIRST, LEVEL_KNEE, 70, LEVEL_KNEE_NEW);
    }
    return bossrescale_Map(nLevel, LEVEL_KNEE, BOSSRESCALE_LAST, LEVEL_KNEE_NEW, 120);
}

/* What the levels gained multiply life and damage with, in 1/RATE_ONE */
static int64_t bossrescale_GetRate(int nLevel, int64_t nMax)
{
    const int nNew = BOSSRESCALE_GetLevel(nLevel);
    int64_t nRate = RATE_ONE;

    for (int i = nLevel; i < nNew; i++) {
        nRate += nRate * (i < LEVEL_KNEE_NEW ? GROWTH_LOW : GROWTH_HIGH) / GROWTH_UNIT;
    }
    return nRate < nMax ? nRate : nMax;
}

uint32_t BOSSRESCALE_GetLife(int nLevel, uint32_t nLife)
{
    return (uint32_t)(nLife * bossrescale_GetRate(nLevel, LIFE_RATE_MAX) / RATE_ONE);
}

uint32_t BOSSRESCALE_GetDamage(int nLevel, uint32_t nDamage)
{
    return (uint32_t)(nDamage * bossrescale_GetRate(nLevel, DAMAGE_RATE_MAX) / RATE_ONE);
}

void BOSSRESCALE_Apply(void)
{
    for (int i = 0; i < MONDATABASE_nRecordCount; i++) {
        /* MONDATABASE_GET is for reading; the table lies in memory of our own */
        MONDATABASE_Record *pData = (MONDATABASE_Record *)(MONDATABASE_pData + i * MONDATABASE_nRecordSize);
        const int nLevel = pData->nLevel;
        uint32_t nDamage;

        if (pData->nFlags < 1 || pData->nFlags > 3 || nLevel < BOSSRESCALE_FIRST || nLevel > BOSSRESCALE_LAST) {
            continue;
        }
        nDamage = BOSSRESCALE_GetDamage(nLevel, pData->nAttr04);
        pData->nAttr1E = BOSSRESCALE_GetLife(nLevel, pData->nAttr1E);
        pData->nAttr04 = (uint16_t)(nDamage < UINT16_MAX ? nDamage : UINT16_MAX);
        pData->nLevel = (uint8_t)BOSSRESCALE_GetLevel(nLevel);
    }
}
