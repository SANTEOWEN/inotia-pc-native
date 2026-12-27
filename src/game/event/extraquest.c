/* extraquest.c - see extraquest.h. */
#include "game/event/extraquest.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "game/char/fairy.h"
#include "game/core/mem.h"
#include "game/data/tables.h"
#include "game/event/quest.h"
#include "game/sys/memorytext.h"

#define MAP_CAPITAL       37   /* Berkel Capital, the first town of the story */
#define REWARD_EXPERIENCE 1660 /* as the other quests there */

/* A table with one more row, in memory of its own */
typedef struct EXTRATABLE {
    uint8_t **ppData;
    uint16_t *pnRecordCount;
    uint8_t  *pOld;
    uint8_t  *pNew; /* NULL: not in use */
} EXTRATABLE;

enum { TABLE_GROUP, TABLE_COMPLETE, TABLE_INFO, TABLE_COUNT };

static EXTRATABLE s_aTable[TABLE_COUNT];
static int s_nQuestID = -1;

/* The new row, or NULL */
static void *extraquest_AddRow(int nTable, uint8_t **ppData, uint16_t *pnRecordCount, size_t nSize)
{
    EXTRATABLE *pTable = &s_aTable[nTable];
    const size_t nOld = *pnRecordCount * nSize;

    pTable->ppData = ppData;
    pTable->pnRecordCount = pnRecordCount;
    pTable->pOld = *ppData;
    pTable->pNew = MEM_Malloc(nOld + nSize);
    if (pTable->pNew == NULL) {
        return NULL;
    }
    memcpy(pTable->pNew, pTable->pOld, nOld);
    memset(pTable->pNew + nOld, 0, nSize);
    *ppData = pTable->pNew;
    ++*pnRecordCount;
    return pTable->pNew + nOld;
}

void EXTRAQUEST_Destroy(void)
{
    for (int i = 0; i < TABLE_COUNT; i++) {
        EXTRATABLE *pTable = &s_aTable[i];

        if (pTable->pNew == NULL) {
            continue;
        }
        if (*pTable->ppData == pTable->pNew) { /* or the tables were loaded again */
            *pTable->ppData = pTable->pOld;
            --*pTable->pnRecordCount;
        }
        MEM_Free(pTable->pNew);
        pTable->pNew = NULL;
    }
    s_nQuestID = -1;
}

void EXTRAQUEST_Create(void)
{
    QUESTGROUPBASE_Record *pGroup;
    QUESTCOMPLETEBASE_Record *pComplete;
    QUESTINFOBASE_Record *pInfo;

    EXTRAQUEST_Destroy();
    if (QUESTINFOBASE_pData == NULL || QUESTGROUPBASE_pData == NULL || QUESTCOMPLETEBASE_pData == NULL ||
        QUESTINFOBASE_nRecordSize != sizeof *pInfo || QUESTGROUPBASE_nRecordSize != sizeof *pGroup ||
        QUESTCOMPLETEBASE_nRecordSize != sizeof *pComplete) {
        return;
    }
    pGroup = extraquest_AddRow(TABLE_GROUP, &QUESTGROUPBASE_pData, &QUESTGROUPBASE_nRecordCount, sizeof *pGroup);
    pComplete = extraquest_AddRow(TABLE_COMPLETE, &QUESTCOMPLETEBASE_pData, &QUESTCOMPLETEBASE_nRecordCount,
                                  sizeof *pComplete);
    pInfo = extraquest_AddRow(TABLE_INFO, &QUESTINFOBASE_pData, &QUESTINFOBASE_nRecordCount, sizeof *pInfo);
    if (pGroup == NULL || pComplete == NULL || pInfo == NULL) {
        EXTRAQUEST_Destroy();
        return;
    }
    pGroup->nNameText = MEMORYTEXT_LIGHT_NAME;
    pComplete->nItemID = EXTRAQUEST_SLIME;
    pComplete->nCount = EXTRAQUEST_KILLS;
    pInfo->nGroupID = (uint16_t)(QUESTGROUPBASE_nRecordCount - 1);
    pInfo->nNameText = MEMORYTEXT_LIGHT_NAME;
    pInfo->nPrevQuest = pInfo->nNpcID = EXTRAQUEST_LUNA;
    pInfo->nMapLink = MAP_CAPITAL;
    pInfo->nRewardExp = REWARD_EXPERIENCE;
    pInfo->nType = QUESTTYPE_KILL;
    pInfo->nBeginText = MEMORYTEXT_LIGHT_TASK;
    pInfo->nText16 = MEMORYTEXT_LIGHT_OFFER;
    pInfo->nText18 = MEMORYTEXT_LIGHT_DONE;
    pInfo->nCompleteStart = (uint16_t)(QUESTCOMPLETEBASE_nRecordCount - 1);
    pInfo->nCompleteCount = 1;
    s_nQuestID = QUESTINFOBASE_nRecordCount - 1;
}

int EXTRAQUEST_GetID(void)
{
    return s_nQuestID;
}

int EXTRAQUEST_GetTarget(int nQuestID, int nMonster)
{
    /* Everything called a slime: the maps around Luna have others later in the story */
    static const uint16_t s_aSlime[] = {12,  13,  63,  92,  101, 142, 209, 223, 256, 276, 297,
                                        315, 319, 327, 338, 358, 403, 406, 429, 451, 541};

    if (s_nQuestID < 0 || nQuestID != s_nQuestID) {
        return nMonster;
    }
    for (size_t i = 0; i < sizeof s_aSlime / sizeof s_aSlime[0]; i++) {
        if (s_aSlime[i] == nMonster) {
            return EXTRAQUEST_SLIME;
        }
    }
    return nMonster;
}

int EXTRAQUEST_GetFairy(int nQuestID)
{
    return s_nQuestID >= 0 && nQuestID == s_nQuestID ? FAIRY_BLUE : FAIRY_NONE;
}
