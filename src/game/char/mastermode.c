/* mastermode.c - see mastermode.h. */
#include "game/char/mastermode.h"

#include <stdio.h>

#include "game/char/bossparry.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/state/clet.h"
#include "game/sys/math.h"

#define LAST_CHEST_ID 2 /* MONDATABASE rows 0..2 are chests */

#define LIFE_RATE         200 /* percent */
#define DAMAGE_RATE       200
#define EXPERIENCE_RATE   200
#define MONEY_RATE        300
#define DROP_RATE         150 /* percent, any whole number from 100 on */
#define SPEED_MIN         6   /* percent more, by the boss */
#define SPEED_MAX         12
#define HATE_MARGIN       110 /* as in the original */
#define HATE_MARGIN_MASTER 200
#define STRONG_CHANCE        2 /* percent of the ordinary monsters, as in the original */
#define STRONG_CHANCE_MASTER 5
#define STRONG_LIMIT         1 /* on the map at a time, as in the original */
#define STRONG_LIMIT_MASTER  2

#define FRAMES_PER_SECOND 15
#define STRIKE_CHANCE     20                      /* percent of a boss's blows */
#define STRIKE_PAUSE      (4 * FRAMES_PER_SECOND) /* the party has at least this long between two */
#define STUN_FRAMES       (FRAMES_PER_SECOND * 3 / 2)

/* BUFFDATABASE rows: what the options Fire and Poison of weapons bring (names invented) */
#define BUFF_BURN   0x08
#define BUFF_POISON 0x3c
#define BURN_FRAMES   (5 * FRAMES_PER_SECOND)
#define POISON_FRAMES (10 * FRAMES_PER_SECOND)
#define BURN_RATE     40 /* of the most life, per mille, for each of its ticks */
#define POISON_RATE   20

#define SAVE_MAGIC   0x344d /* "M4" */
#define SAVE_VERSION 1
#define SAVE_HEADER  5      /* magic, version, mode, number of bosses */
#define SAVE_BOSS    3      /* row, kills */
#define BOSS_MAX     200

typedef struct BOSSKILLS {
    uint16_t nMonsterID;
    uint8_t  nCount;
    uint8_t  nGiven; /* guaranteed drops so far */
} BOSSKILLS;

static int       s_bOn;
static uint64_t  s_nStrikeTime; /* g_nGlobalCoolTimeCount of the last stun, burn or poison; 0 none */
static BOSSKILLS s_aBoss[BOSS_MAX];
static int       s_nBossCount;
static BOSSKILLS s_aUnsaved[BOSS_MAX]; /* the most kills of each since the last save */
static int       s_nUnsavedCount;

/* ---- the mode ------------------------------------------------------------------- */

void MASTERMODE_Initialize(void)
{
    s_bOn = 0;
    s_nStrikeTime = 0;
    s_nBossCount = 0;
    s_nUnsavedCount = 0;
}

void MASTERMODE_Set(int bOn)
{
    s_bOn = bOn != 0;
}

int MASTERMODE_IsOn(void)
{
    return s_bOn;
}

int MASTERMODE_IsEnemy(const CHAR *pChar)
{
    return pChar != NULL && pChar->nType == CHAR_TYPE_MONSTER && pChar->nID > LAST_CHEST_ID &&
           pChar->nTeam != CHAR_TEAM_PARTY;
}

int MASTERMODE_IsFoe(const CHAR *pChar)
{
    return s_bOn && MASTERMODE_IsEnemy(pChar);
}

int MASTERMODE_IsBoss(const CHAR *pChar)
{
    int nRank;

    if (pChar == NULL || pChar->nType != CHAR_TYPE_MONSTER) {
        return 0;
    }
    nRank = MONDATABASE_GET(pChar->nID)->nFlags;
    return nRank >= 1 && nRank <= 3;
}

/* ---- strength ------------------------------------------------------------------- */

int MASTERMODE_GetLife(int nLife)
{
    return nLife * (LIFE_RATE / 100);
}

int MASTERMODE_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage)
{
    return MASTERMODE_IsFoe(pChar) && pTarget->nTeam == CHAR_TEAM_PARTY ? nDamage * DAMAGE_RATE / 100 : nDamage;
}

int MASTERMODE_GetStrongChance(void)
{
    return s_bOn ? STRONG_CHANCE_MASTER : STRONG_CHANCE;
}

int MASTERMODE_GetStrongLimit(void)
{
    return s_bOn ? STRONG_LIMIT_MASTER : STRONG_LIMIT;
}

int MASTERMODE_GetExperience(const CHAR *pDead, int nExperience)
{
    return MASTERMODE_IsFoe(pDead) ? (int)((int64_t)nExperience * EXPERIENCE_RATE / 100) : nExperience;
}

int MASTERMODE_GetMoney(const CHAR *pDead, int nMoney)
{
    return MASTERMODE_IsFoe(pDead) ? nMoney * (MONEY_RATE / 100) : nMoney;
}

/* More draws and not a higher chance: that would have no effect on what is certain. The
 * part of the rate below 100 percent is the chance of one more draw, so that with 150
 * there is one or two, each as often. */
int MASTERMODE_GetDropTimes(const CHAR *pDead)
{
    if (!MASTERMODE_IsFoe(pDead)) {
        return 1;
    }
    return DROP_RATE / 100 + (MATH_GetRandom(1, 100) <= DROP_RATE % 100);
}

/* One at most falls from each kill. */
int MASTERMODE_GetQuestDropRate(int nRate)
{
    return s_bOn ? nRate * DROP_RATE / 100 : nRate;
}

/* A speed is a small whole number of pixels, so a boss that is some percent faster goes
 * a second step in some of the frames. */
int MASTERMODE_HasExtraStep(const CHAR *pChar)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;
    uint64_t nRate;

    if (!MASTERMODE_IsFoe(pChar) || !MASTERMODE_IsBoss(pChar) || GAMESTATE_nState == 1) {
        return 0;
    }
    nRate = SPEED_MIN + pChar->nID % (SPEED_MAX - SPEED_MIN + 1);
    return (nTime + 1) * nRate / 100 != nTime * nRate / 100;
}

/* ---- targets -------------------------------------------------------------------- */

/* Every two seconds. The original halves the hate, so that a monster that only saw
 * somebody gives up after two or three times; here it takes about twelve. */
int MASTERMODE_FadeHate(const CHAR *pChar, int nHate)
{
    return MASTERMODE_IsFoe(pChar) ? nHate - nHate / 8 - 2 : (nHate >> 1) - 10;
}

int MASTERMODE_GetHateMargin(const CHAR *pChar)
{
    return MASTERMODE_IsFoe(pChar) ? HATE_MARGIN_MASTER : HATE_MARGIN;
}

/* ---- the blows of bosses -------------------------------------------------------- */

/* A buff with a duration of its own (name invented) */
static int mastermode_CreateBuff(CHAR *pChar, CHAR *pTarget, int nBuffID, int nFrames)
{
    BUFF *pBuff;

    if (!CHAR_CreateBuff(pChar, pTarget, nBuffID, MASTERMODE_BUFF_LEVEL)) {
        return 0;
    }
    pBuff = CHAR_FindBuff(pTarget, nBuffID);
    if (pBuff != NULL) {
        pBuff->nDuration = (int16_t)nFrames;
    }
    return 1;
}

void MASTERMODE_StrikeByBoss(CHAR *pChar, CHAR *pTarget)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;
    int nBlow;
    int bDone;

    if (!MASTERMODE_IsFoe(pChar) || !MASTERMODE_IsBoss(pChar) || GAMESTATE_nState == 1 ||
        CHAR_GetPartyIndex(pTarget) < 0 || pTarget->nState != CHAR_STATE_NORMAL || pTarget->nLife < 1) {
        return;
    }
    if (BOSSPARRY_CanWarn(pChar)) {
        nBlow = BOSSPARRY_Take(pChar, pTarget);
    } else { /* the Tethered Oogle Queen only: at random */
        if ((s_nStrikeTime != 0 && nTime >= s_nStrikeTime && nTime - s_nStrikeTime < STRIKE_PAUSE) ||
            MATH_GetRandom(1, 100) > STRIKE_CHANCE) {
            return;
        }
        nBlow = MATH_GetRandom(0, BOSSBLOW_COUNT - 1);
    }
    switch (nBlow) {
    case BOSSBLOW_STUN:
        bDone = CHAR_Act_State(pChar, pTarget, CHARSTATE_STUN, STUN_FRAMES, 1000);
        break;
    case BOSSBLOW_BURN:
        bDone = mastermode_CreateBuff(pChar, pTarget, BUFF_BURN, BURN_FRAMES);
        break;
    case BOSSBLOW_POISON:
        bDone = mastermode_CreateBuff(pChar, pTarget, BUFF_POISON, POISON_FRAMES);
        break;
    default:
        return;
    }
    if (bDone) {
        s_nStrikeTime = nTime;
    }
}

void MASTERMODE_EndStrikes(const CHAR *pChar)
{
    static const int s_aBuff[] = {BUFF_BURN, BUFF_POISON};

    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        for (int k = 0; pMember != NULL && k < 2; k++) {
            const BUFF *pBuff = CHAR_FindBuff(pMember, s_aBuff[k]);

            if (pBuff != NULL && pBuff->nLevel == MASTERMODE_BUFF_LEVEL && pBuff->pCaster == pChar) {
                CHAR_RemoveBuffbyID(pMember, s_aBuff[k]);
            }
        }
    }
}

/* By the damage of the boss, as for other burns, a few ticks would kill anybody; so
 * these take a part of the greatest life. CHAR_AddDamage doubles it. */
int MASTERMODE_GetTickDamage(const CHAR *pChar, const BUFF *pBuff, int nDamage)
{
    int nRate;

    if (pBuff->nLevel != MASTERMODE_BUFF_LEVEL) {
        return nDamage;
    }
    nRate = pBuff->nID == BUFF_BURN ? BURN_RATE : POISON_RATE;
    nDamage = CHAR_GetAttr((CHAR *)pChar, CHAR_ATTR_MAX_HP) * nRate / 1000 * 100 / DAMAGE_RATE;
    return nDamage > 0 ? nDamage : 1;
}

/* ---- kills of bosses ------------------------------------------------------------ */

/* The entry of a boss in one of the two lists, a new one at the end if there is none;
 * NULL when the list is full */
static BOSSKILLS *bosspity_Get(BOSSKILLS *pList, int *pnCount, int nMonsterID)
{
    for (int i = 0; i < *pnCount; i++) {
        if (pList[i].nMonsterID == nMonsterID) {
            return &pList[i];
        }
    }
    if (*pnCount >= BOSS_MAX) {
        return NULL;
    }
    pList[*pnCount].nMonsterID = (uint16_t)nMonsterID;
    pList[*pnCount].nCount = 0;
    pList[*pnCount].nGiven = 0;
    return &pList[(*pnCount)++];
}

static BOSSKILLS *bosspity_Find(int nMonsterID)
{
    for (int i = 0; i < s_nBossCount; i++) {
        if (s_aBoss[i].nMonsterID == nMonsterID) {
            return &s_aBoss[i];
        }
    }
    return NULL;
}

int BOSSPITY_IsCounted(const CHAR *pChar)
{
    return MASTERMODE_IsBoss(pChar) && !(MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_NO_DROP);
}

/* ---- the kills since the last save. One file for each slot: magic, the time the game was
 * begun, which tells it from another one in the same slot, and for each boss row and kills. The
 * guaranteed drop is not entered: without a save the thing is lost too, and the old count is
 * right. */

#define UNSAVED_MAGIC    0x5042 /* "BP" */
#define UNSAVED_HEADER   10
#define UNSAVED_MAX_SIZE (UNSAVED_HEADER + BOSS_MAX * SAVE_BOSS)

static void bosspity_GetFileName(char *szName, size_t nSize, const char *szEnd)
{
    snprintf(szName, nSize, "bosskills%d.dat%s", GAMEINFO_nActiveSlot, szEnd);
}

static void bosspity_WriteUnsaved(void)
{
    uint8_t aData[UNSAVED_MAX_SIZE];
    uint8_t *q = aData;
    char szName[32], szTemp[32];
    int hFile, nSize, nWritten;

    MEM_WriteUint16_S(&q, UNSAVED_MAGIC);
    MEM_WriteUint64_S(&q, (uint64_t)GAMEINFO_nCreateTime);
    for (int i = 0; i < s_nUnsavedCount; i++) {
        MEM_WriteUint16_S(&q, s_aUnsaved[i].nMonsterID);
        MEM_WriteUint8_S(&q, s_aUnsaved[i].nCount);
    }
    nSize = (int)(q - aData);
    bosspity_GetFileName(szName, sizeof szName, "");
    bosspity_GetFileName(szTemp, sizeof szTemp, ".tmp");
    hFile = FILE_Open(szTemp, 4, 1); /* as APPINFO_SaveEnv */
    if (hFile < 0) {
        return;
    }
    nWritten = FILE_Write(hFile, aData, nSize);
    if (FILE_Close(hFile) < 0 || nWritten != nSize || CS_fsRename(szTemp, szName, 1) != 0) {
        CS_fsRemove(szTemp, 1);
    }
}

void BOSSPITY_OnSave(void)
{
    char szName[32];

    s_nUnsavedCount = 0;
    bosspity_GetFileName(szName, sizeof szName, "");
    if (FILE_IsExist(szName)) {
        CS_fsRemove(szName, 1);
    }
}

void BOSSPITY_Restore(void)
{
    char szName[32];
    uint8_t *pData = NULL;
    const uint8_t *p;
    int nSize = 0;

    s_nUnsavedCount = 0;
    bosspity_GetFileName(szName, sizeof szName, "");
    if (!FILE_IsExist(szName) || !UTIL_ReadFile(szName, &pData, &nSize) || pData == NULL) {
        return;
    }
    p = pData;
    if (nSize >= UNSAVED_HEADER && nSize <= UNSAVED_MAX_SIZE && (nSize - UNSAVED_HEADER) % SAVE_BOSS == 0 &&
        MEM_ReadUint16_S(&p) == UNSAVED_MAGIC && (int64_t)MEM_ReadUint64_S(&p) == GAMEINFO_nCreateTime) {
        for (int i = (nSize - UNSAVED_HEADER) / SAVE_BOSS; i > 0; i--) {
            const int nID = MEM_ReadUint16_S(&p);
            const int nCount = MEM_ReadUint8_S(&p);
            BOSSKILLS *pUnsaved, *pBoss;

            if (nID >= MONDATABASE_nRecordCount || nCount < 1 || nCount >= BOSSPITY_KILLS) {
                continue;
            }
            pUnsaved = bosspity_Get(s_aUnsaved, &s_nUnsavedCount, nID);
            pBoss = bosspity_Get(s_aBoss, &s_nBossCount, nID);
            if (pUnsaved != NULL) {
                pUnsaved->nCount = (uint8_t)nCount;
            }
            if (pBoss != NULL && pBoss->nCount < nCount) {
                pBoss->nCount = (uint8_t)nCount;
            }
        }
    }
    MEM_Free(pData);
}

int BOSSPITY_GetCount(int nMonsterID)
{
    const BOSSKILLS *pBoss = bosspity_Find(nMonsterID);

    return pBoss == NULL ? 0 : pBoss->nCount;
}

int BOSSPITY_IsDue(const CHAR *pChar)
{
    return MASTERMODE_IsBoss(pChar) && BOSSPITY_GetCount(pChar->nID) >= BOSSPITY_KILLS - 1;
}

/* The next guaranteed drop of a boss is rolled from the game, the boss and how many there were: whoever
 * loads and kills it again gets the same thing. Saves of older versions have 0 for the number. */
int64_t BOSSPITY_GetSeed(int nMonsterID)
{
    const BOSSKILLS *pBoss = bosspity_Find(nMonsterID);
    uint64_t n = (uint64_t)GAMEINFO_nCreateTime;

    n ^= ((uint64_t)nMonsterID << 8 | (pBoss == NULL ? 0u : pBoss->nGiven)) * 0x9e3779b97f4a7c15u;
    n = (n ^ n >> 30) * 0xbf58476d1ce4e5b9u; /* splitmix64: neighbors must not look alike */
    n = (n ^ n >> 27) * 0x94d049bb133111ebu;
    return (int64_t)(n ^ n >> 31);
}

int BOSSPITY_Count(int nMonsterID)
{
    BOSSKILLS *pBoss = bosspity_Get(s_aBoss, &s_nBossCount, nMonsterID);
    BOSSKILLS *pUnsaved;

    if (pBoss == NULL) {
        return 0;
    }
    if (++pBoss->nCount < BOSSPITY_KILLS) {
        pUnsaved = bosspity_Get(s_aUnsaved, &s_nUnsavedCount, nMonsterID);
        if (pUnsaved != NULL && pUnsaved->nCount < pBoss->nCount) {
            pUnsaved->nCount = pBoss->nCount;
            bosspity_WriteUnsaved();
        }
        return 0;
    }
    pBoss->nCount = 0;
    pBoss->nGiven++;
    return 1;
}

/* ---- in the save file ----------------------------------------------------------- */

int MASTERMODE_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, (uint8_t)s_bOn);
    MEM_WriteUint8_S(&q, (uint8_t)s_nBossCount);
    for (int i = 0; i < s_nBossCount; i++) {
        MEM_WriteUint16_S(&q, s_aBoss[i].nMonsterID);
        MEM_WriteUint8_S(&q, s_aBoss[i].nCount);
    }
    return (int)(q - p);
}

/* Files of the original and of older versions have nothing here: Normal Mode. */
static int mastermode_IsValidSave(const uint8_t *p, int nSize)
{
    return nSize >= SAVE_HEADER && MEM_ReadUint16_S(&p) == SAVE_MAGIC && MEM_ReadUint8_S(&p) >= SAVE_VERSION;
}

int MASTERMODE_GetSaveSize(const uint8_t *p, int nSize)
{
    return mastermode_IsValidSave(p, nSize) ? SAVE_HEADER + p[SAVE_HEADER - 1] * SAVE_BOSS : 0;
}

int MASTERMODE_IsOnInSave(const uint8_t *p, int nSize)
{
    return mastermode_IsValidSave(p, nSize) && p[3] != 0;
}

void MASTERMODE_Load(const uint8_t *p, int nSize)
{
    int nCount;

    MASTERMODE_Initialize();
    if (!mastermode_IsValidSave(p, nSize)) {
        return;
    }
    MEM_Skip_S(&p, 3);
    s_bOn = MEM_ReadUint8_S(&p) != 0;
    nCount = MEM_ReadUint8_S(&p);
    for (int i = 0; i < nCount && i < BOSS_MAX && SAVE_HEADER + (i + 1) * SAVE_BOSS <= nSize; i++) {
        s_aBoss[i].nMonsterID = MEM_ReadUint16_S(&p);
        s_aBoss[i].nCount = MEM_ReadUint8_S(&p);
        s_aBoss[i].nGiven = 0;
        s_nBossCount = i + 1;
    }
}

/* The numbers of guaranteed drops, a byte for each boss in the order of the block above. They have
 * their own block because older versions could not read that one with more in it. */
#define GIVEN_VERSION 1
#define GIVEN_HEADER  4

int BOSSPITY_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, BOSSPITY_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, GIVEN_VERSION);
    MEM_WriteUint8_S(&q, (uint8_t)s_nBossCount);
    for (int i = 0; i < s_nBossCount; i++) {
        MEM_WriteUint8_S(&q, s_aBoss[i].nGiven);
    }
    return (int)(q - p);
}

void BOSSPITY_Load(const uint8_t *pBlock)
{
    for (int i = 0; pBlock != NULL && i < s_nBossCount && i < pBlock[GIVEN_HEADER - 1]; i++) {
        s_aBoss[i].nGiven = pBlock[GIVEN_HEADER + i];
    }
}
