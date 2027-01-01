/* element.c - see element.h. */
#include "game/char/element.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"

#define OPTION_FIRST   17 /* of the six of the original */
#define OPTION_LAST    22
#define OPTION_ATTR    5  /* the attribute of one of those is so much higher */
#define OPTION_NEW     37 /* ours come behind all others */
#define OPTION_KIND    3  /* ITEMOPTINFOBASE.nKind: no attribute, flag or skill */
#define SECOND         15 /* frames of the game */
#define MARK_TIME      4  /* seconds */
#define SPLASH_REACH   2  /* cells */
#define JUMP_REACH     5
#define CHAIN_REACH    6
#define SPREAD_REACH   3
#define REGEN_TIME     5  /* seconds */
#define LOW_LIFE       30 /* percent */
#define HIGH_LIFE      80
#define GUARD_MAX      60 /* percent */
#define SAVED_LIFE     25 /* percent: after a blow that would have been the last */
#define EFFECT_BURST   315 /* EFFECTINFOBASE */
#define EFFECT_BURNING 121
#define BUFF_STUN      0x47 /* 2 seconds */

/* ---- options -------------------------------------------------------------------------------- */

static EXTRATABLE s_aOptionTable[ELEMENT_COUNT];

void ELEMENT_DestroyOptions(void)
{
    for (int i = ELEMENT_COUNT; i-- > 0;) { /* the last one first */
        if (s_aOptionTable[i].pNew != NULL) {
            EXTRATABLE_RemoveRow(&s_aOptionTable[i]);
        }
    }
}

void ELEMENT_CreateOptions(void)
{
    ELEMENT_DestroyOptions();
    if (ITEMOPTINFOBASE_nRecordCount != OPTION_NEW) { /* the data of another version */
        return;
    }
    for (int i = ELEMENT_CALM; i < ELEMENT_COUNT; i++) {
        ITEMOPTINFOBASE_Record *pRow = EXTRATABLE_ADD(&s_aOptionTable[i], ITEMOPTINFOBASE);

        if (pRow == NULL) {
            ELEMENT_DestroyOptions();
            return;
        }
        *pRow = *ITEMOPTINFOBASE_GET(OPTION_FIRST);
        pRow->nNameText = (uint16_t)(MEMORYTEXT_ELEMENTS + i * ELEMENTTEXT_COUNT + ELEMENTTEXT_NAME);
        pRow->nKind = OPTION_KIND;
        pRow->nAttr = 0;
        pRow->nItemClassMask = 0; /* nothing rolls it */
    }
}

int ELEMENT_FromOption(int nOptionID)
{
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        if (ELEMENT_GetInfo(i)->nOption == nOptionID) {
            return i;
        }
    }
    return -1;
}

int ELEMENT_FromItem(const ITEM *pItem)
{
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const int nElement = ELEMENT_FromOption(ITEMOPT_GetID(pOption));

        if (nElement >= 0) {
            return nElement;
        }
    }
    return -1;
}

int ELEMENT_GetChance(const CHAR *pChar, int nElement)
{
    const int nOption = ELEMENT_GetInfo(nElement)->nOption;
    int nChance = 0;

    if (nOption <= OPTION_LAST) {
        return CHAR_GetAttr((CHAR *)pChar, nOption + OPTION_ATTR);
    }
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        const ITEM *pItem = CHAR_GetEquipItem((CHAR *)pChar, i);

        for (const ITEMOPT *pOption = pItem != NULL ? pItem->pOption : NULL; pOption != NULL; pOption = pOption->pNext) {
            if (ITEMOPT_GetID(pOption) == nOption) {
                nChance += ITEM_GetOptionValue(pItem, pOption);
            }
        }
    }
    return nChance;
}

/* ---- learning --------------------------------------------------------------------------- */

static uint8_t s_aaRank[ELEMENT_COUNT][ELEMENT_TALENTS];
static uint8_t s_aPoints[ELEMENT_COUNT]; /* not spent */
static int s_aaValue[ELEMENT_COUNT][ELEMENTKIND_COUNT];

int ELEMENT_GetRing(int nTalent)
{
    static const uint8_t s_aRing[ELEMENT_NODES] = {0, 1, 1, 2, 2, 3};

    return s_aRing[nTalent % ELEMENT_NODES];
}

int ELEMENT_GetNeed(int nRing)
{
    static const uint8_t s_aNeed[ELEMENT_RINGS] = {0, 2, 5, 9};

    return s_aNeed[nRing];
}

int ELEMENT_GetMaxRank(int nTalent)
{
    static const uint8_t s_aMax[ELEMENT_RINGS] = {3, 3, 2, 1};

    return s_aMax[ELEMENT_GetRing(nTalent)];
}

int ELEMENT_GetRank(int nElement, int nTalent)
{
    return s_aaRank[nElement][nTalent];
}

int ELEMENT_GetSpent(int nElement, int nBranch)
{
    int nSpent = 0;

    for (int i = 0; i < ELEMENT_TALENTS; i++) {
        nSpent += nBranch < 0 || i / ELEMENT_NODES == nBranch ? s_aaRank[nElement][i] : 0;
    }
    return nSpent;
}

int ELEMENT_GetPoints(int nElement)
{
    return s_aPoints[nElement];
}

void ELEMENT_AddPoints(int nElement, int nPoints)
{
    s_aPoints[nElement] = (uint8_t)MATH_Min(s_aPoints[nElement] + nPoints, ELEMENT_POINTS - ELEMENT_GetSpent(nElement, -1));
}

int ELEMENT_IsOpen(int nElement, int nTalent)
{
    return ELEMENT_GetSpent(nElement, nTalent / ELEMENT_NODES) >= ELEMENT_GetNeed(ELEMENT_GetRing(nTalent));
}

int ELEMENT_CanLearn(int nElement, int nTalent)
{
    return s_aPoints[nElement] > 0 && s_aaRank[nElement][nTalent] < ELEMENT_GetMaxRank(nTalent) &&
           ELEMENT_IsOpen(nElement, nTalent);
}

static void element_UpdateValues(void)
{
    memset(s_aaValue, 0, sizeof s_aaValue);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        const ELEMENTINFO *pInfo = ELEMENT_GetInfo(i);

        for (int k = 0; k < 2; k++) {
            s_aaValue[i][pInfo->aBase[k][0]] += pInfo->aBase[k][1];
        }
        for (int k = 0; k < ELEMENT_TALENTS; k++) {
            s_aaValue[i][pInfo->aTalent[k].nKind] += pInfo->aTalent[k].nStep * s_aaRank[i][k];
        }
    }
}

int ELEMENT_Learn(int nElement, int nTalent)
{
    if (!ELEMENT_CanLearn(nElement, nTalent)) {
        return 0;
    }
    s_aaRank[nElement][nTalent]++;
    s_aPoints[nElement]--;
    element_UpdateValues();
    return 1;
}

void ELEMENT_Reset(int nElement)
{
    s_aPoints[nElement] = (uint8_t)(s_aPoints[nElement] + ELEMENT_GetSpent(nElement, -1));
    memset(s_aaRank[nElement], 0, sizeof s_aaRank[nElement]);
    element_UpdateValues();
}

int ELEMENT_GetValue(int nElement, int nKind)
{
    return s_aaValue[nElement][nKind];
}

/* # the value, @ what the element sets off, ~ how those are who have its mark */
void ELEMENT_Describe(int nElement, int nTalent, int nRank, char *szText, size_t nSize)
{
    static const char *const s_aszText[ELEMENTKIND_COUNT] = {
        [ELEMENTKIND_CHANCE] = "@ comes #% more often.",
        [ELEMENTKIND_POWER] = "@ does #% more damage.",
        [ELEMENTKIND_REACH] = "@ reaches # further to all sides.",
        [ELEMENTKIND_SPLASH] = "@ also hits the enemies beside your target for #% of your normal damage.",
        [ELEMENTKIND_JUMP] = "@ leaps on to # more.",
        [ELEMENTKIND_DOT] = "~ enemies lose health each second: #% of your normal damage.",
        [ELEMENTKIND_TIME] = "Enemies stay ~ for # longer.",
        [ELEMENTKIND_EXPOSE] = "You do #% more damage to ~ enemies.",
        [ELEMENTKIND_WEAKEN] = "~ enemies do #% less damage.",
        [ELEMENTKIND_STUN] = "@ has a #% chance to stun the enemy for 2 seconds.",
        [ELEMENTKIND_LEECH] = "#% of the damage of @ comes back to you as health.",
        [ELEMENTKIND_LIFEKILL] = "Each enemy that you defeat heals you by #%.",
        [ELEMENTKIND_MANA] = "@ gives back #% of your mana.",
        [ELEMENTKIND_MANAKILL] = "Each enemy that you defeat gives back #% of your mana.",
        [ELEMENTKIND_CHAIN] = "An enemy that you defeat has a #% chance to set off @ on the next one.",
        [ELEMENTKIND_CRIT] = "@ has a #% chance to do double damage.",
        [ELEMENTKIND_TWICE] = "@ has a #% chance to strike a second time.",
        [ELEMENTKIND_NOVA] = "After # blows without it, the next one always sets off @.",
        [ELEMENTKIND_GUARD] = "You take #% less damage.",
        [ELEMENTKIND_SHIELD] = "For 4 seconds after @ you take #% less damage.",
        [ELEMENTKIND_THORNS] = "Who hits you is hurt for #% of your normal damage.",
        [ELEMENTKIND_SURVIVE] = "A blow that would defeat you leaves you with a quarter of your health instead. Once every # seconds.",
        [ELEMENTKIND_PARTY] = "@ heals the whole party by #%.",
        [ELEMENTKIND_REGEN] = "You get back #% of your health every 5 seconds.",
        [ELEMENTKIND_RAGE] = "Below half of your health you do #% more damage.",
        [ELEMENTKIND_EXECUTE] = "You do #% more damage to enemies with less than 30% health.",
        [ELEMENTKIND_OPENER] = "You do #% more damage to enemies with more than 80% health.",
        [ELEMENTKIND_BOSS] = "You do #% more damage to bosses.",
        [ELEMENTKIND_MIGHT] = "You do #% more damage.",
        [ELEMENTKIND_SPREAD] = "When a ~ enemy falls, all enemies close to it become ~ too.",
    };
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(nElement);
    const ELEMENTTALENT *pTalent = &pInfo->aTalent[nTalent];
    const int nValue = pTalent->nStep * MATH_Max(nRank, 1);
    size_t n = 0;

    szText[0] = '\0';
    for (const char *p = s_aszText[pTalent->nKind]; *p != '\0' && n + 1 < nSize; p++) {
        if (*p == '#') {
            const char *szUnit = pTalent->nKind == ELEMENTKIND_REACH  ? (nValue == 1 ? " step" : " steps")
                                 : pTalent->nKind == ELEMENTKIND_JUMP ? (nValue == 1 ? " enemy" : " enemies")
                                 : pTalent->nKind == ELEMENTKIND_TIME ? (nValue == 1 ? " second" : " seconds")
                                                                      : "";

            n += (size_t)snprintf(szText + n, nSize - n, "%d%s", nValue, szUnit);
        } else if (*p == '@' || *p == '~') {
            n += (size_t)snprintf(szText + n, nSize - n, "%s", *p == '@' ? pInfo->szStrike : pInfo->szMarked);
        } else {
            szText[n++] = *p;
            szText[n] = '\0';
        }
    }
    szText[0] = (char)toupper((unsigned char)szText[0]);
}

void ELEMENT_Initialize(void)
{
    memset(s_aaRank, 0, sizeof s_aaRank);
    memset(s_aPoints, 0, sizeof s_aPoints);
    element_UpdateValues();
    ELEMENT_Forget(NULL);
}

#define SAVE_VERSION 1
#define SAVE_SIZE    (ELEMENT_SAVE_SIZE - 4) /* without the header */
#define ELEMENTTARGET_MAX 15 /* enemies that one effect reaches */
_Static_assert(SAVE_SIZE <= 255, "the header has one byte for it");

int ELEMENT_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, ELEMENT_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        MEM_WriteUint8_S(&q, s_aPoints[i]);
        for (int k = 0; k < ELEMENT_TALENTS; k++) {
            MEM_WriteUint8_S(&q, s_aaRank[i][k]);
        }
    }
    return (int)(q - p);
}

void ELEMENT_Load(const uint8_t *pBlock, const uint8_t *pOld)
{
    ELEMENT_Initialize();
    if (pBlock != NULL && pBlock[3] >= SAVE_SIZE) {
        for (int i = 0; i < ELEMENT_COUNT; i++) {
            const uint8_t *p = pBlock + 4 + i * (1 + ELEMENT_TALENTS);

            for (int k = 0; k < ELEMENT_TALENTS; k++) {
                s_aaRank[i][k] = (uint8_t)MATH_Min(p[1 + k], ELEMENT_GetMaxRank(k));
            }
            ELEMENT_AddPoints(i, p[0]);
        }
    } else if (pOld != NULL) { /* five talents that are not there any more */
        for (int i = 0; i < pOld[3]; i++) {
            ELEMENT_AddPoints(ELEMENT_FIRE, pOld[4 + i]);
        }
    }
    element_UpdateValues();
}

/* ---- in a fight ----------------------------------------------------------------------------- */

typedef struct ELEMENTMARK {
    CHAR *pTarget; /* NULL: free */
    CHAR *pChar;   /* who has set it */
    int   nElement;
    int   nDamage; /* each second */
    int   nTime;   /* frames left */
} ELEMENTMARK;

typedef struct ELEMENTNEXT {
    CHAR *pChar;
    int   nElement;
    int   nX, nY;
} ELEMENTNEXT;

static ELEMENTMARK s_aMark[CHARSYSTEM_POOL_SIZE * 2];
static ELEMENTNEXT s_aNext[8]; /* those of the next frame */
static int s_nNext;
/* Of each member of the party */
static int s_aaBlow[PARTY_MAX][ELEMENT_COUNT];    /* blows since the last time */
static int s_aaShield[PARTY_MAX][ELEMENT_COUNT];  /* frames left */
static int s_aSurvive[PARTY_MAX];                 /* frames until it works again */
static int s_aSaved[PARTY_MAX];                   /* gets its life in the next frame */
static int s_nRegen;

/* 0: somebody whom the talents do not help */
static int element_IsUser(const CHAR *pChar)
{
    return pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && CHAR_GetPartyIndex(pChar) >= 0;
}

static ELEMENTMARK *element_Find(const CHAR *pTarget, int nElement)
{
    for (size_t i = 0; i < sizeof s_aMark / sizeof s_aMark[0]; i++) {
        if (s_aMark[i].pTarget == pTarget && (pTarget == NULL || s_aMark[i].nElement == nElement)) {
            return &s_aMark[i];
        }
    }
    return NULL;
}

int ELEMENT_IsMarked(const CHAR *pTarget, int nElement)
{
    return element_Find(pTarget, nElement) != NULL;
}

static int element_IsAlive(const CHAR *pChar)
{
    return pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0;
}

static void element_Mark(CHAR *pChar, CHAR *pTarget, int nElement, int nNormal)
{
    const int nRate = ELEMENT_GetValue(nElement, ELEMENTKIND_DOT);
    ELEMENTMARK *pMark;

    if (!element_IsAlive(pTarget)) {
        return;
    }
    pMark = element_Find(pTarget, nElement);
    if (pMark == NULL) {
        pMark = element_Find(NULL, nElement);
    }
    if (pMark != NULL) { /* another one begins it anew, it does not add up */
        pMark->pTarget = pTarget;
        pMark->pChar = pChar;
        pMark->nElement = nElement;
        pMark->nDamage = nRate > 0 ? MATH_Max(1, nNormal * nRate / 100) : 0;
        pMark->nTime = (MARK_TIME + ELEMENT_GetValue(nElement, ELEMENTKIND_TIME)) * SECOND;
    }
}

static void element_Heal(CHAR *pChar, int nPercent)
{
    if (nPercent > 0 && element_IsAlive(pChar)) {
        CHAR_AddLife(pChar, MATH_Max(1, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) * nPercent / 100));
    }
}

static void element_AddMana(CHAR *pChar, int nPercent)
{
    if (nPercent > 0 && element_IsAlive(pChar)) {
        CHAR_AddMana(pChar, MATH_Max(1, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP) * nPercent / 100));
    }
}

static int element_Roll(int nPercent)
{
    return nPercent > 0 && MATH_GetRandom(1, 100) <= nPercent;
}

/* Enemies around a place, the nearest first */
static int element_FindEnemies(CHAR *pChar, int nX, int nY, int nReach, CHAR **ppList)
{
    const int nCount = CHAR_MakeTargetList(pChar, NULL, nX, nY, ACT_TARGET_AREA, nReach, ppList, ELEMENTTARGET_MAX);
    int nFound = 0;

    for (int i = 0; i < nCount; i++) {
        if (element_IsAlive(ppList[i])) {
            CHAR *pFound = ppList[i];
            int k = nFound++;

            for (; k > 0 && MATH_GetDistance(ppList[k - 1]->nX, ppList[k - 1]->nY, nX, nY) >
                                MATH_GetDistance(pFound->nX, pFound->nY, nX, nY); k--) {
                ppList[k] = ppList[k - 1];
            }
            ppList[k] = pFound;
        }
    }
    return nFound;
}

/* Does it to one enemy, returns the damage */
static int element_Hit(CHAR *pChar, CHAR *pTarget, int nElement, int nNormal)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(nElement);
    int nDamage = nNormal * pInfo->nRate / 100 * (100 + ELEMENT_GetValue(nElement, ELEMENTKIND_POWER)) / 100;

    if (element_Roll(ELEMENT_GetValue(nElement, ELEMENTKIND_CRIT))) {
        nDamage *= 2;
    }
    if (nDamage > 0) {
        CHAR_AddDamage(pChar, pTarget, nDamage, CHAR_HIT_NORMAL, 0);
    }
    if (element_IsAlive(pTarget)) {
        if (pInfo->nBuff >= 0) {
            CHAR_CreateBuff(pChar, pTarget, pInfo->nBuff, 0);
        }
        if (element_Roll(ELEMENT_GetValue(nElement, ELEMENTKIND_STUN))) {
            CHAR_CreateBuff(pChar, pTarget, BUFF_STUN, 0);
        }
        element_Mark(pChar, pTarget, nElement, nNormal);
    }
    return nDamage;
}

static void element_StrikeOnce(CHAR *pChar, CHAR *pTarget, int nElement, int nNormal)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(nElement);
    const int nX = pTarget->nX, nY = pTarget->nY; /* it may go away */
    const int nIndex = CHAR_GetPartyIndex(pChar);
    const int nSplash = nNormal * ELEMENT_GetValue(nElement, ELEMENTKIND_SPLASH) / 100;
    const int nReach = pInfo->nReach + ELEMENT_GetValue(nElement, ELEMENTKIND_REACH);
    int nJumps = ELEMENT_GetValue(nElement, ELEMENTKIND_JUMP), nDamage = 0;
    CHAR *apTarget[ELEMENTTARGET_MAX];
    int nCount;

    if (pInfo->nReach > 0) {
        nCount = element_FindEnemies(pChar, nX, nY, nReach, apTarget);
        EFFECTSYSTEM_AddEffectEx(EFFECT_BURST, (int16_t)nX, (int16_t)nY, 0, 0);
        for (int i = 0; i < nCount; i++) {
            nDamage += element_Hit(pChar, apTarget[i], nElement, nNormal);
        }
    } else {
        nCount = nSplash > 0 || nJumps > 0 ? element_FindEnemies(pChar, nX, nY, nJumps > 0 ? JUMP_REACH : SPLASH_REACH, apTarget) : 0;
        nDamage += element_Hit(pChar, pTarget, nElement, nNormal);
        for (int i = 0; i < nCount; i++) {
            if (apTarget[i] == pTarget || !element_IsAlive(apTarget[i])) {
                continue;
            }
            if (nJumps > 0) {
                nJumps--;
                ELEMENTFX_Add(nElement, apTarget[i]->nX, apTarget[i]->nY, 1, 0);
                nDamage += element_Hit(pChar, apTarget[i], nElement, nNormal);
            } else if (nSplash > 0) {
                nDamage += nSplash;
                CHAR_AddDamage(pChar, apTarget[i], nSplash, CHAR_HIT_NORMAL, 0);
            }
        }
    }
    ELEMENTFX_Add(nElement, nX, nY, MATH_Max(pInfo->nReach > 0 ? nReach : 1, nSplash > 0 ? SPLASH_REACH : 1), 1);
    if (ELEMENT_GetValue(nElement, ELEMENTKIND_LEECH) > 0 && nDamage > 0 && element_IsAlive(pChar)) {
        CHAR_AddLife(pChar, MATH_Max(1, nDamage * ELEMENT_GetValue(nElement, ELEMENTKIND_LEECH) / 100));
    }
    element_AddMana(pChar, ELEMENT_GetValue(nElement, ELEMENTKIND_MANA));
    for (int i = 0; i < PARTY_MAX; i++) {
        if (PARTY_GetMember(i) != NULL) {
            element_Heal(PARTY_GetMember(i), ELEMENT_GetValue(nElement, ELEMENTKIND_PARTY));
        }
    }
    if (nIndex >= 0) {
        s_aaShield[nIndex][nElement] = 4 * SECOND;
        s_aaBlow[nIndex][nElement] = 0;
    }
}

void ELEMENT_Strike(CHAR *pChar, CHAR *pTarget, int nElement, int nNormal)
{
    element_StrikeOnce(pChar, pTarget, nElement, nNormal);
    if (element_Roll(ELEMENT_GetValue(nElement, ELEMENTKIND_TWICE)) && element_IsAlive(pTarget)) {
        element_StrikeOnce(pChar, pTarget, nElement, nNormal);
    }
}

int ELEMENT_OnBlow(CHAR *pChar, CHAR *pTarget, int nNormal)
{
    int bAny = 0;

    if (!element_IsUser(pChar) || pTarget == NULL || CHAR_GetPartyIndex(pTarget) >= 0) {
        return 0;
    }
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        const int nChance = ELEMENT_GetChance(pChar, i), nNova = ELEMENT_GetValue(i, ELEMENTKIND_NOVA);
        int *pnBlow = &s_aaBlow[CHAR_GetPartyIndex(pChar)][i];

        if (nChance <= 0) {
            continue;
        }
        bAny = 1;
        ++*pnBlow;
        if (element_IsAlive(pTarget) && ((nNova > 0 && *pnBlow > nNova) ||
                                         MATH_GetRandom(1, 1000) <= nChance + 10 * ELEMENT_GetValue(i, ELEMENTKIND_CHANCE))) {
            ELEMENT_Strike(pChar, pTarget, i, nNormal);
        }
    }
    return bAny;
}

/* What pChar does more to pTarget, percent */
static int element_GetMore(const CHAR *pChar, const CHAR *pTarget)
{
    const int nMax = MATH_Max(CHAR_GetAttr((CHAR *)pTarget, CHAR_ATTR_MAX_HP), 1);
    const int64_t nLife = (int64_t)pTarget->nLife * 100 / nMax;
    const int bBoss = pTarget->nType == CHAR_TYPE_MONSTER && MONDATABASE_GET(pTarget->nID)->nFlags != 0;
    const int bHurt = pChar->nLife < CHAR_GetAttr((CHAR *)pChar, CHAR_ATTR_MAX_HP) / 2;
    int nMore = 0;

    for (int i = 0; i < ELEMENT_COUNT; i++) {
        const int *pnValue = s_aaValue[i];

        if (ELEMENT_GetChance(pChar, i) <= 0) {
            continue;
        }
        nMore += pnValue[ELEMENTKIND_MIGHT];
        nMore += bBoss ? pnValue[ELEMENTKIND_BOSS] : 0;
        nMore += bHurt ? pnValue[ELEMENTKIND_RAGE] : 0;
        nMore += nLife < LOW_LIFE ? pnValue[ELEMENTKIND_EXECUTE] : nLife > HIGH_LIFE ? pnValue[ELEMENTKIND_OPENER] : 0;
        nMore += pnValue[ELEMENTKIND_EXPOSE] > 0 && ELEMENT_IsMarked(pTarget, i) ? pnValue[ELEMENTKIND_EXPOSE] : 0;
    }
    return nMore;
}

/* How much less pTarget takes from pChar (may be NULL), percent */
static int element_GetLess(const CHAR *pChar, const CHAR *pTarget)
{
    int nLess = 0;

    for (int i = 0; i < ELEMENT_COUNT; i++) {
        if (ELEMENT_GetChance(pTarget, i) > 0) {
            nLess += s_aaValue[i][ELEMENTKIND_GUARD];
            nLess += s_aaShield[CHAR_GetPartyIndex(pTarget)][i] > 0 ? s_aaValue[i][ELEMENTKIND_SHIELD] : 0;
        }
        if (pChar != NULL && s_aaValue[i][ELEMENTKIND_WEAKEN] > 0 && ELEMENT_IsMarked(pChar, i)) {
            nLess += s_aaValue[i][ELEMENTKIND_WEAKEN];
        }
    }
    return MATH_Min(nLess, GUARD_MAX);
}

static int element_TrySurvive(const CHAR *pTarget)
{
    const int nIndex = CHAR_GetPartyIndex(pTarget);

    for (int i = 0; i < ELEMENT_COUNT; i++) {
        if (s_aSurvive[nIndex] == 0 && s_aaValue[i][ELEMENTKIND_SURVIVE] > 0 && ELEMENT_GetChance(pTarget, i) > 0) {
            s_aSurvive[nIndex] = s_aaValue[i][ELEMENTKIND_SURVIVE] * SECOND;
            s_aSaved[nIndex] = 1;
            ELEMENTFX_Add(i, pTarget->nX, pTarget->nY, 2, 1);
            return 1;
        }
    }
    return 0;
}

int ELEMENT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage)
{
    if (nDamage < 1) {
        return nDamage;
    }
    if (element_IsUser(pChar) && CHAR_GetPartyIndex(pTarget) < 0) {
        nDamage += (int)((int64_t)nDamage * element_GetMore(pChar, pTarget) / 100);
    }
    if (element_IsUser(pTarget)) {
        nDamage = MATH_Max(1, nDamage - (int)((int64_t)nDamage * element_GetLess(pChar, pTarget) / 100));
        if (nDamage >= pTarget->nLife && pTarget->nLife > 0 && element_TrySurvive(pTarget)) {
            nDamage = pTarget->nLife - 1;
        }
    }
    return nDamage;
}

void ELEMENT_OnHurt(CHAR *pTarget, CHAR *pChar)
{
    static int s_nDepth;
    int nThorns = 0;

    if (s_nDepth > 0 || !element_IsUser(pTarget) || CHAR_GetPartyIndex(pChar) >= 0 || !element_IsAlive(pChar)) {
        return;
    }
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        nThorns += s_aaValue[i][ELEMENTKIND_THORNS] > 0 && ELEMENT_GetChance(pTarget, i) > 0 ? s_aaValue[i][ELEMENTKIND_THORNS] : 0;
    }
    if (nThorns > 0) {
        s_nDepth++;
        CHAR_AddDamage(pTarget, pChar, MATH_Max(1, CHAR_GetUsualDamage(pTarget) * nThorns / 100), CHAR_HIT_TICK, 0);
        s_nDepth--;
    }
}

static void element_Spread(CHAR *pChar, const CHAR *pTarget, int nElement)
{
    CHAR *apTarget[ELEMENTTARGET_MAX];
    const int nCount = element_FindEnemies(pChar, pTarget->nX, pTarget->nY, SPREAD_REACH, apTarget);

    for (int i = 0; i < nCount; i++) {
        if (apTarget[i] != pTarget) {
            element_Mark(pChar, apTarget[i], nElement, CHAR_GetUsualDamage(pChar));
            if (ELEMENT_GetInfo(nElement)->nBuff >= 0) {
                CHAR_CreateBuff(pChar, apTarget[i], ELEMENT_GetInfo(nElement)->nBuff, 0);
            }
        }
    }
}

void ELEMENT_OnKill(CHAR *pChar, const CHAR *pTarget)
{
    if (!element_IsUser(pChar) || CHAR_GetPartyIndex(pTarget) >= 0) {
        return;
    }
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        if (ELEMENT_GetChance(pChar, i) <= 0) {
            continue;
        }
        element_Heal(pChar, s_aaValue[i][ELEMENTKIND_LIFEKILL]);
        element_AddMana(pChar, s_aaValue[i][ELEMENTKIND_MANAKILL]);
        if (s_aaValue[i][ELEMENTKIND_SPREAD] > 0 && ELEMENT_IsMarked(pTarget, i)) {
            element_Spread(pChar, pTarget, i);
        }
        if (s_nNext < (int)(sizeof s_aNext / sizeof s_aNext[0]) && element_Roll(s_aaValue[i][ELEMENTKIND_CHAIN])) {
            s_aNext[s_nNext++] = (ELEMENTNEXT){pChar, i, pTarget->nX, pTarget->nY};
        }
    }
}

void ELEMENT_Forget(const CHAR *pChar)
{
    int nLeft = 0;

    for (size_t i = 0; i < sizeof s_aMark / sizeof s_aMark[0]; i++) {
        if (pChar == NULL || s_aMark[i].pTarget == pChar || s_aMark[i].pChar == pChar) {
            s_aMark[i].pTarget = NULL;
        }
    }
    for (int i = 0; i < s_nNext; i++) {
        if (pChar != NULL && s_aNext[i].pChar != pChar) {
            s_aNext[nLeft++] = s_aNext[i];
        }
    }
    s_nNext = nLeft;
    if (pChar == NULL) {
        memset(s_aaBlow, 0, sizeof s_aaBlow);
        memset(s_aaShield, 0, sizeof s_aaShield);
        memset(s_aSaved, 0, sizeof s_aSaved);
        ELEMENTFX_Clear();
    }
}

static void element_ProcessMark(ELEMENTMARK *pMark)
{
    CHAR *const pTarget = pMark->pTarget;

    if (!element_IsAlive(pTarget) || pMark->pChar->nState != CHAR_STATE_NORMAL) {
        pMark->pTarget = NULL;
        return;
    }
    ELEMENTFX_AddMark(pMark->nElement, pTarget);
    if (pMark->nDamage > 0 && pMark->nTime % SECOND == 0 &&
        (pMark->nElement == ELEMENT_FIRE || pMark->nElement == ELEMENT_HELL)) {
        CHAR_AddEffect(pTarget, pTarget, EFFECT_BURNING);
    }
    pMark->nTime--;
    if (pMark->nTime % SECOND == 0) {
        if (pMark->nTime <= 0) {
            pMark->pTarget = NULL;
        }
        if (pMark->nDamage > 0) { /* it may die of it, so the mark is read before */
            CHAR_AddDamage(pMark->pChar, pTarget, pMark->nDamage, CHAR_HIT_TICK, 0);
        }
    }
}

static void element_ProcessParty(void)
{
    const int bRegen = ++s_nRegen >= REGEN_TIME * SECOND;

    s_nRegen = bRegen ? 0 : s_nRegen;
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        s_aSurvive[i] = MATH_Max(s_aSurvive[i] - 1, 0);
        for (int k = 0; k < ELEMENT_COUNT; k++) {
            s_aaShield[i][k] = MATH_Max(s_aaShield[i][k] - 1, 0);
            if (bRegen && s_aaValue[k][ELEMENTKIND_REGEN] > 0 && element_IsUser(pMember) && ELEMENT_GetChance(pMember, k) > 0) {
                element_Heal(pMember, s_aaValue[k][ELEMENTKIND_REGEN]);
            }
        }
        if (s_aSaved[i] && element_IsUser(pMember)) {
            element_Heal(pMember, SAVED_LIFE);
        }
        s_aSaved[i] = 0;
    }
}

void ELEMENT_Process(void)
{
    ELEMENTNEXT aNow[sizeof s_aNext / sizeof s_aNext[0]];
    const int nNow = s_nNext;

    memcpy(aNow, s_aNext, sizeof aNow);
    s_nNext = 0;
    for (int i = 0; i < nNow; i++) {
        CHAR *apTarget[ELEMENTTARGET_MAX];

        if (element_IsUser(aNow[i].pChar) &&
            element_FindEnemies(aNow[i].pChar, aNow[i].nX, aNow[i].nY, CHAIN_REACH, apTarget) > 0) {
            element_StrikeOnce(aNow[i].pChar, apTarget[0], aNow[i].nElement, CHAR_GetUsualDamage(aNow[i].pChar));
        }
    }
    for (size_t i = 0; i < sizeof s_aMark / sizeof s_aMark[0]; i++) {
        if (s_aMark[i].pTarget != NULL) {
            element_ProcessMark(&s_aMark[i]);
        }
    }
    element_ProcessParty();
    ELEMENTFX_Process();
}
