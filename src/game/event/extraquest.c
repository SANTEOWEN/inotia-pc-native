/* extraquest.c - see extraquest.h. */
#include "game/event/extraquest.h"

#include <stddef.h>
#include <stdint.h>

#include "game/char/fairy.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/event/quest.h"
#include "game/sys/memorytext.h"

#define MAP_CAPITAL       37   /* Berkel Capital, the first town of the story */
#define REWARD_EXPERIENCE 1660 /* as the other quests there */

enum { TABLE_GROUP, TABLE_COMPLETE, TABLE_INFO, TABLE_COUNT };

static EXTRATABLE s_aTable[TABLE_COUNT];
static int s_nQuestID = -1;

void EXTRAQUEST_Destroy(void)
{
    for (int i = 0; i < TABLE_COUNT; i++) {
        EXTRATABLE_RemoveRow(&s_aTable[i]);
    }
    s_nQuestID = -1;
}

void EXTRAQUEST_Create(void)
{
    QUESTGROUPBASE_Record *pGroup;
    QUESTCOMPLETEBASE_Record *pComplete;
    QUESTINFOBASE_Record *pInfo;

    EXTRAQUEST_Destroy();
    pGroup = EXTRATABLE_ADD(&s_aTable[TABLE_GROUP], QUESTGROUPBASE);
    pComplete = EXTRATABLE_ADD(&s_aTable[TABLE_COMPLETE], QUESTCOMPLETEBASE);
    pInfo = EXTRATABLE_ADD(&s_aTable[TABLE_INFO], QUESTINFOBASE);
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
