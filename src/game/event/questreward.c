/* questreward.c - see questreward.h: the rewards of the quests. */
#include "game/event/questreward.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/event/extraquest.h"
#include "game/event/trial.h"
#include "game/event/quest.h"
#include "game/item/item.h"
#include "game/sys/math.h"

/* QUESTREWARDBASE nClassMask */
#define CLASS_KNIGHT   (1 << CHAR_CLASS_BLACKKNIGHT)
#define CLASS_ASSASSIN (1 << CHAR_CLASS_ASSASSIN)
#define CLASS_WARLOCK  (1 << CHAR_CLASS_WARLOCK)
#define CLASS_PRIEST   (1 << CHAR_CLASS_PRIEST)
#define CLASS_RANGER   (1 << CHAR_CLASS_RANGER)
#define CLASS_WARRIOR  (1 << CHAR_CLASS_WARRIOR)
#define CLASS_CASTER   (CLASS_WARLOCK | CLASS_PRIEST)
#define CLASS_LIGHT    (CLASS_ASSASSIN | CLASS_RANGER)
#define CLASS_HEAVY    (CLASS_KNIGHT | CLASS_WARRIOR)
#define CLASS_ALL      0x3f

#define QUEST_ZEALOT         135
#define ITEMID_ARMOR_OF_TRUTH 787

typedef struct QUESTREWARD_EXTRA {
    uint16_t               nQuestID;
    QUESTREWARDBASE_Record row;
} QUESTREWARD_EXTRA;

/* Equipment that is in ITEMDATABASE but that nothing in the game gave. It comes on top of
 * the reward of the quest; each class gets the piece that is made for it. */
static const QUESTREWARD_EXTRA s_aExtra[] = {
    {179, {741, 1, CLASS_ALL}},     /* Little Fey and the Necklace: Resurrection Cloak */
    {229, {ITEMID_ARMOR_OF_TRUTH, 1, CLASS_ALL}}, /* Stolen Valuables */
    /* Finished Healing Potion: the weapons of level 68 */
    {219, {743, 1, CLASS_ASSASSIN}}, /* Flash Dagger */
    {219, {744, 1, CLASS_KNIGHT}},   /* Bravewarrior Sword */
    {219, {745, 1, CLASS_WARRIOR}},  /* Seven-Branched Sword */
    {219, {746, 1, CLASS_CASTER}},   /* Heat Crystal */
    {219, {747, 1, CLASS_RANGER}},   /* Ice Windy Crossbow */
    /* Abandoned Sword: the weapons of the Drow */
    {304, {750, 1, CLASS_ASSASSIN}}, /* Drow Dagger */
    {304, {751, 1, CLASS_KNIGHT}},   /* Drow Warrior Sword */
    {304, {752, 1, CLASS_WARRIOR}},  /* Dark Hammer */
    {304, {753, 1, CLASS_CASTER}},   /* Drow Wizard Staff */
    {304, {754, 1, CLASS_RANGER}},   /* Dark Chasing Bow */
    /* Endless Snowfield 3: the weapons of level 79 */
    {433, {724, 1, CLASS_CASTER}},   /* Dragon Tears */
    {433, {725, 1, CLASS_ASSASSIN}}, /* Shadowstrike Dagger */
    {433, {726, 1, CLASS_HEAVY}},    /* Landstrike Sword */
    {433, {727, 1, CLASS_RANGER}},   /* Windstrike Bow */
    {433, {755, 1, CLASS_ALL}},      /* Dazzling Boots */
    {436, {729, 1, CLASS_ALL}},      /* Cave of Trials 3: Goblin Hero's Necklace */
    {352, {756, 1, CLASS_ALL}},      /* Bounty Hunter_Mist Village: Hunter's Old Cloak */
    /* To Elven Sanctuary: the armour of Ivan */
    {318, {762, 1, CLASS_CASTER}},   /* Ivan's Robe */
    {318, {763, 1, CLASS_LIGHT}},    /* Ivan's Leather Armor */
    {318, {764, 1, CLASS_HEAVY}},    /* Ivan's Armor */
    {480, {765, 1, CLASS_ALL}},      /* Contaminated Spirits: Dominique's Necklace */
    /* Final Memory 2: the weapons of level 98 */
    {453, {731, 1, CLASS_HEAVY}},    /* Mjollnir */
    {453, {732, 1, CLASS_ASSASSIN}}, /* Colossus Nails */
    {453, {733, 1, CLASS_CASTER}},   /* Prophet's Staff */
    {453, {734, 1, CLASS_RANGER}},   /* Deer Side Bow */
};

/* The quest of extraquest.h */
static const QUESTREWARDBASE_Record s_FairyQuest = {ITEM_MONEY, 100, CLASS_ALL};

/* That of trial.h: no experience for anything there */
static const QUESTREWARDBASE_Record s_TrialQuest = {ITEM_MONEY, 2500, CLASS_ALL};

/* The last roll, for the message at the end of the quest */
static int s_nRolledQuest = -1;
static int s_nRolledRow;

/* The Armor of Truth is marked as what cannot be put on, taken off or enchanted. Nobody in
 * the game wears it, so as a reward it becomes armour like any other. */
void QUESTREWARD_Create(void)
{
    ITEMDATABASE_Record *pData;

    s_nRolledQuest = -1;
    if (ITEMDATABASE_pData == NULL || ITEMDATABASE_nRecordCount <= ITEMID_ARMOR_OF_TRUTH)
        return;
    pData = (ITEMDATABASE_Record *)(ITEMDATABASE_pData + (size_t)ITEMID_ARMOR_OF_TRUTH * ITEMDATABASE_nRecordSize);
    pData->nClassMask &= (uint8_t)~ITEMDATA_NOCHANGE;
}

int QUESTREWARD_IsChoice(int nQuestID)
{
    return nQuestID == QUEST_ZEALOT;
}

int QUESTREWARD_GetRows(int nQuestID, const CHAR *pChar, const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX])
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(nQuestID);
    const int bChoice = QUESTREWARD_IsChoice(nQuestID); /* between all rows, whatever the class */
    int nCount = 0;

    for (int i = 0; i < pInfo->nRewardCount && nCount < QUESTREWARD_MAX; i++) {
        const QUESTREWARDBASE_Record *pRow = QUESTREWARDBASE_GET(pInfo->nRewardStart + i);

        if (bChoice || QUESTSYSTEM_IsRewardFor(pRow, pChar))
            apRow[nCount++] = pRow;
    }
    for (size_t i = 0; i < sizeof s_aExtra / sizeof s_aExtra[0] && nCount < QUESTREWARD_MAX; i++) {
        if (s_aExtra[i].nQuestID == nQuestID && QUESTSYSTEM_IsRewardFor(&s_aExtra[i].row, pChar))
            apRow[nCount++] = &s_aExtra[i].row;
    }
    if (nQuestID == EXTRAQUEST_GetID() && nCount < QUESTREWARD_MAX)
        apRow[nCount++] = &s_FairyQuest;
    if (nQuestID == TRIAL_GetQuestID() && nCount < QUESTREWARD_MAX)
        apRow[nCount++] = &s_TrialQuest;
    return nCount;
}

int QUESTREWARD_Roll(int nQuestID, const CHAR *pChar, const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX])
{
    const int nCount = QUESTREWARD_GetRows(nQuestID, pChar, apRow);

    if (!QUESTREWARD_IsChoice(nQuestID) || nCount == 0)
        return nCount;
    s_nRolledQuest = nQuestID;
    s_nRolledRow = MATH_GetRandom(0, nCount - 1);
    apRow[0] = apRow[s_nRolledRow];
    return 1;
}

int QUESTREWARD_GetGiven(int nQuestID, const CHAR *pChar, const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX])
{
    const int nCount = QUESTREWARD_GetRows(nQuestID, pChar, apRow);

    if (nQuestID != s_nRolledQuest || s_nRolledRow >= nCount)
        return nCount;
    apRow[0] = apRow[s_nRolledRow];
    return 1;
}
