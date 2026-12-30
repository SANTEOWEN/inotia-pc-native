/* achievements.c - see achievements.h.
 * PORT: apart from the two names the original calls, nothing of it is in the original. */
#include "game/sys/achievements.h"

#include <stddef.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/herolook.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/file.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/draw/imgsys.h"
#include "game/event/event.h"
#include "game/event/quest.h"
#include "game/item/item.h"
#include "platform/cs/cs.h"

/* The quests that end a part of the story, and the event with the end of it all */
#define QUEST_GRAFTON 2
#define QUEST_YIRZUCH 36
#define QUEST_SANCTUM 129
#define QUEST_BORGIA  141
#define EVENT_ENDING  559

#define RARITY_UNIQUE 3
#define RARITY_EPIC   4
#define MONSTER_FIRST 3 /* before them: the boxes that are broken open */
#define LOOK_MAX      64

#define SKILL1 IMGSYS_UI_ICONSKILL75_001
#define SKILL2 IMGSYS_UI_ICONSKILL75_002
#define SKILL3 IMGSYS_UI_ICONSKILL75_003
#define SKILL4 IMGSYS_UI_ICONSKILL75_004
#define STORE(id) "CgkI18jg34wPEAIQ" id
#define ONCE   ACHIEVEMENTCOUNT_NONE, 1

static const ACHIEVEMENT s_aAchievement[ACHIEVEMENT_COUNT] = {
    [ACHIEVEMENT_GRAFTON] = {"The Fallen Earl", "Defeat Earl Grafton", NULL, ONCE, SKILL1, 16},
    [ACHIEVEMENT_YIRZUCH] = {"Goblin Hunter", "Defeat the head goblin Yirzuch", NULL, ONCE, SKILL1, 1},
    [ACHIEVEMENT_SANCTUM] = {"Into the Dark", "Get through the Noxious Sanctum", NULL, ONCE, SKILL1, 8},
    [ACHIEVEMENT_BORGIA] = {"Down with the Baron", "Win the battle against Baron Borgia", NULL, ONCE, SKILL3,
                            31},
    [ACHIEVEMENT_ENDING] = {"The Last Page", "Finish the story", NULL, ONCE, SKILL3, 29},
    [ACHIEVEMENT_LEVEL_10] = {"First Steps", "Reach level 10", STORE("Aw"), ACHIEVEMENTCOUNT_LEVEL, 10, SKILL1, 23},
    [ACHIEVEMENT_LEVEL_30] = {"Adventurer", "Reach level 30", NULL, ACHIEVEMENTCOUNT_LEVEL, 30, SKILL1, 13},
    [ACHIEVEMENT_LEVEL_50] = {"Veteran", "Reach level 50", STORE("BA"), ACHIEVEMENTCOUNT_LEVEL, 50, SKILL1, 15},
    [ACHIEVEMENT_LEVEL_70] = {"Champion", "Reach level 70", NULL, ACHIEVEMENTCOUNT_LEVEL, 70, SKILL2, 5},
    [ACHIEVEMENT_LEVEL_105] = {"Hero of the Land", "Reach level 105", STORE("BQ"), ACHIEVEMENTCOUNT_LEVEL, 105, SKILL3,
                               30},
    [ACHIEVEMENT_LEVEL_MAX] = {"Living Legend", "Reach level 120, the highest", NULL, ACHIEVEMENTCOUNT_LEVEL,
                               CHAR_LEVEL_MAX, SKILL3, 15},
    [ACHIEVEMENT_KILL_100] = {"Monster Hunter", "Defeat 100 monsters", NULL, ACHIEVEMENTCOUNT_KILL, 100, SKILL1, 0},
    [ACHIEVEMENT_KILL_1000] = {"Monster Slayer", "Defeat 1,000 monsters", NULL, ACHIEVEMENTCOUNT_KILL, 1000, SKILL1,
                               4},
    [ACHIEVEMENT_KILL_10000] = {"One Against All", "Defeat 10,000 monsters", NULL, ACHIEVEMENTCOUNT_KILL, 10000,
                                SKILL3, 27},
    [ACHIEVEMENT_BOSS_1] = {"Big Game", "Defeat a boss", NULL, ACHIEVEMENTCOUNT_BOSS, 1, SKILL2, 8},
    [ACHIEVEMENT_BOSS_10] = {"Boss Hunter", "Defeat 10 bosses", NULL, ACHIEVEMENTCOUNT_BOSS, 10, SKILL3, 12},
    [ACHIEVEMENT_BOSS_50] = {"Boss Slayer", "Defeat 50 bosses", NULL, ACHIEVEMENTCOUNT_BOSS, 50, SKILL3, 5},
    [ACHIEVEMENT_MASTER_BOSS] = {"The Hard Way", "Defeat a boss in Master Mode", NULL, ONCE, SKILL3, 13},
    [ACHIEVEMENT_MASTER_ENDING] = {"True Master", "Finish the story in Master Mode", NULL, ONCE, SKILL3, 28},
    [ACHIEVEMENT_UNIQUE] = {"One of a Kind", "Get a yellow item", NULL, ONCE, SKILL3, 16},
    [ACHIEVEMENT_EPIC] = {"Purple Glow", "Get a purple item", NULL, ONCE, SKILL2, 32},
    [ACHIEVEMENT_PREMIUM] = {"Only the Best", "Get a piece of the premium equipment", NULL, ONCE, SKILL4, 4},
    [ACHIEVEMENT_ENCHANT_8] = {"Enchanter", "Enchant a piece of equipment to +8", STORE("FQ"), ONCE, SKILL3, 33},
    [ACHIEVEMENT_ENCHANT_12] = {"Master Enchanter", "Enchant a piece of equipment to +12", STORE("Fg"), ONCE, SKILL4,
                                5},
    [ACHIEVEMENT_JEWEL] = {"Jeweler", "Put a jewel in a socket", NULL, ONCE, SKILL3, 19},
    [ACHIEVEMENT_CRAFT] = {"Alchemist", "Craft something 10 times", NULL, ACHIEVEMENTCOUNT_CRAFT, 10, SKILL1, 17},
    [ACHIEVEMENT_LEGEND_SWORD] = {"The Legendary Sword", "Receive a gift from the legendary sword", STORE("Gg"), ONCE,
                                  SKILL2, 34},
    [ACHIEVEMENT_TWO_WEAPONS] = {"Two Are Better", "Equip a warrior with a weapon in each hand", STORE("HA"), ONCE,
                                 SKILL1, 9},
    [ACHIEVEMENT_DICE] = {"Roll the Dice", "Give a hero new stats with the dice", STORE("HQ"), ONCE, SKILL2, 14},
    [ACHIEVEMENT_COMPANION] = {"Hands Off!", "Try to take the equipment of a story companion", STORE("GQ"), ONCE,
                               SKILL2, 19},
    [ACHIEVEMENT_MERCENARY] = {"Band of Heroes", "Have 5 mercenaries", NULL, ACHIEVEMENTCOUNT_MERCENARY, 5, SKILL1,
                               31},
    [ACHIEVEMENT_QUEST] = {"Helping Hand", "Finish 100 quests with one hero", NULL, ACHIEVEMENTCOUNT_QUEST, 100,
                           SKILL3, 22},
    [ACHIEVEMENT_GOLD] = {"Millionaire", "Own 1,000,000 gold", NULL, ACHIEVEMENTCOUNT_GOLD, 1000000, SKILL2, 20},
    [ACHIEVEMENT_WARDROBE] = {"Dressed to Impress", "Collect 25 looks in the wardrobe of one hero", NULL,
                              ACHIEVEMENTCOUNT_LOOK, 25, SKILL3, 20},
};

static uint8_t  s_abUnlocked[ACHIEVEMENT_COUNT];
static uint32_t s_anCount[ACHIEVEMENTCOUNT_COUNT];
static int      s_bLoaded;
static int      s_bDirty;     /* the file is older */
static int      s_nChecking;  /* several may come: one write, one notice */

#define NOTICE_MAX 4 /* more become one */
static struct {
    int nID;
    int nCount;
} s_aNotice[NOTICE_MAX];
static int s_nNotices;

/* ---- the file --------------------------------------------------------------------------- */

/* "INAC", version, the numbers of achievements and counts, a byte for each achievement, the
 * counts, FNV-1a of all before it. What a version does not know stays zero. */
#define FILE_MAGIC   0x43414e49u
#define FILE_VERSION 1
#define FILE_HEAD    8
#define FILE_LIMIT   (FILE_HEAD + 255 + 255 * 4 + 4)

static uint32_t achievements_GetHash(const uint8_t *p, int nSize)
{
    uint32_t nHash = 2166136261u;

    for (int i = 0; i < nSize; i++) {
        nHash = (nHash ^ p[i]) * 16777619u;
    }
    return nHash;
}

static void achievements_Read(const uint8_t *pData, int nSize)
{
    const uint8_t *p = pData;
    int nUnlocked, nCounts;

    if (nSize < FILE_HEAD + 4 || nSize > FILE_LIMIT || MEM_ReadUint32_S(&p) != FILE_MAGIC ||
        MEM_ReadUint16_S(&p) != FILE_VERSION) {
        return;
    }
    nUnlocked = MEM_ReadUint8_S(&p);
    nCounts = MEM_ReadUint8_S(&p);
    if (nSize != FILE_HEAD + nUnlocked + nCounts * 4 + 4 ||
        MEM_ReadUint32(pData + nSize - 4) != achievements_GetHash(pData, nSize - 4)) {
        return;
    }
    for (int i = 0; i < nUnlocked; i++) {
        const int bUnlocked = MEM_ReadUint8_S(&p) != 0;

        if (i < ACHIEVEMENT_COUNT) {
            s_abUnlocked[i] = (uint8_t)bUnlocked;
        }
    }
    for (int i = 0; i < nCounts; i++) {
        const uint32_t nCount = MEM_ReadUint32_S(&p);

        if (i < ACHIEVEMENTCOUNT_COUNT) {
            s_anCount[i] = nCount;
        }
    }
}

void ACHIEVEMENTS_Load(void)
{
    uint8_t *pData = NULL;
    int nSize = 0;

    memset(s_abUnlocked, 0, sizeof s_abUnlocked);
    memset(s_anCount, 0, sizeof s_anCount);
    s_nNotices = 0;
    s_bDirty = 0;
    s_bLoaded = 1;
    if (UTIL_ReadFile(ACHIEVEMENTS_FILE, &pData, &nSize) && pData != NULL) {
        achievements_Read(pData, nSize);
    }
    if (pData != NULL) {
        MEM_Free(pData);
    }
}

static void achievements_Need(void)
{
    if (!s_bLoaded) {
        ACHIEVEMENTS_Load();
    }
}

/* As APPINFO_SaveEnv: the old file stays until the new one is complete */
int ACHIEVEMENTS_Save(void)
{
    static const char szTemp[] = ACHIEVEMENTS_FILE ".tmp";
    uint8_t aData[FILE_HEAD + ACHIEVEMENT_COUNT + ACHIEVEMENTCOUNT_COUNT * 4 + 4];
    const int nSize = (int)sizeof aData;
    uint8_t *p = aData;
    int hFile, nWritten;

    if (!s_bLoaded || !s_bDirty) {
        return 1;
    }
    MEM_WriteUint32_S(&p, FILE_MAGIC);
    MEM_WriteUint16_S(&p, FILE_VERSION);
    MEM_WriteUint8_S(&p, ACHIEVEMENT_COUNT);
    MEM_WriteUint8_S(&p, ACHIEVEMENTCOUNT_COUNT);
    MEM_Write_S(&p, s_abUnlocked, ACHIEVEMENT_COUNT);
    for (int i = 0; i < ACHIEVEMENTCOUNT_COUNT; i++) {
        MEM_WriteUint32_S(&p, s_anCount[i]);
    }
    MEM_WriteUint32_S(&p, achievements_GetHash(aData, nSize - 4));

    hFile = FILE_Open(szTemp, 4, 1);
    if (hFile < 0) {
        return 0;
    }
    nWritten = FILE_Write(hFile, aData, nSize);
    if (FILE_Close(hFile) >= 0 && nWritten == nSize && CS_fsRename(szTemp, ACHIEVEMENTS_FILE, 1) == 0) {
        s_bDirty = 0;
        return 1;
    }
    CS_fsRemove(szTemp, 1);
    return 0;
}

/* ---- unlocking -------------------------------------------------------------------------- */

/* All that wait become one */
static void achievements_JoinNotices(void)
{
    for (int i = 1; i < s_nNotices; i++) {
        s_aNotice[0].nCount += s_aNotice[i].nCount;
        s_aNotice[0].nID = s_aNotice[i].nID;
    }
    s_nNotices = 1;
}

static void achievements_AddNotice(int nID)
{
    if (s_nNotices == NOTICE_MAX) {
        achievements_JoinNotices();
    }
    s_aNotice[s_nNotices].nID = nID;
    s_aNotice[s_nNotices].nCount = 1;
    s_nNotices++;
}

int ACHIEVEMENTS_TakeNotice(int *pnID, int *pnCount)
{
    if (s_nNotices == 0) {
        return 0;
    }
    *pnID = s_aNotice[0].nID;
    *pnCount = s_aNotice[0].nCount;
    s_nNotices--;
    memmove(&s_aNotice[0], &s_aNotice[1], (size_t)s_nNotices * sizeof s_aNotice[0]);
    return 1;
}

static void achievements_Begin(void)
{
    achievements_Need();
    s_nChecking++;
}

static void achievements_End(void)
{
    int nCount = 0;

    if (--s_nChecking > 0) {
        return;
    }
    for (int i = 0; i < s_nNotices; i++) {
        nCount += s_aNotice[i].nCount;
    }
    if (s_nNotices > 1 && nCount > 2) {
        achievements_JoinNotices();
    }
    ACHIEVEMENTS_Save();
}

void ACHIEVEMENTS_Unlock(int nID)
{
    achievements_Need();
    if (nID < 0 || nID >= ACHIEVEMENT_COUNT || s_abUnlocked[nID]) {
        return;
    }
    s_abUnlocked[nID] = 1;
    s_bDirty = 1;
    achievements_AddNotice(nID);
    if (s_nChecking == 0) {
        ACHIEVEMENTS_Save();
    }
}

/* Never less than before */
static void achievements_SetCount(int nCounter, uint32_t nCount)
{
    achievements_Need();
    if (nCount <= s_anCount[nCounter]) {
        return;
    }
    s_anCount[nCounter] = nCount;
    s_bDirty = 1;
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (s_aAchievement[i].nCounter == nCounter && nCount >= s_aAchievement[i].nGoal) {
            ACHIEVEMENTS_Unlock(i);
        }
    }
}

static void achievements_Count(int nCounter)
{
    achievements_Need();
    if (s_anCount[nCounter] < UINT32_MAX) {
        achievements_SetCount(nCounter, s_anCount[nCounter] + 1);
    }
}

/* ---- for the list ------------------------------------------------------------------------- */

const ACHIEVEMENT *ACHIEVEMENTS_Get(int nID)
{
    return &s_aAchievement[nID];
}

int ACHIEVEMENTS_IsUnlocked(int nID)
{
    achievements_Need();
    return s_abUnlocked[nID];
}

uint32_t ACHIEVEMENTS_GetProgress(int nID)
{
    const ACHIEVEMENT *pInfo = &s_aAchievement[nID];

    achievements_Need();
    if (s_abUnlocked[nID]) {
        return pInfo->nGoal;
    }
    if (pInfo->nCounter == ACHIEVEMENTCOUNT_NONE) {
        return 0;
    }
    return s_anCount[pInfo->nCounter] < pInfo->nGoal ? s_anCount[pInfo->nCounter] : pInfo->nGoal;
}

uint32_t ACHIEVEMENTS_GetCount(int nCounter)
{
    achievements_Need();
    return s_anCount[nCounter];
}

void ACHIEVEMENTS_RaiseCount(int nCounter, uint32_t nCount)
{
    achievements_SetCount(nCounter, nCount);
    ACHIEVEMENTS_Save();
}

int ACHIEVEMENTS_GetUnlockedCount(void)
{
    int nCount = 0;

    achievements_Need();
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        nCount += s_abUnlocked[i];
    }
    return nCount;
}

/* ---- what happens in the game ------------------------------------------------------------- */

/* With an ID of Google Play */
void UnlockAchievement(const char *szID)
{
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (s_aAchievement[i].szStoreID != NULL && strcmp(s_aAchievement[i].szStoreID, szID) == 0) {
            ACHIEVEMENTS_Unlock(i);
        }
    }
}

/* 0x0013a63c size 1588. PORT: what the original counted here is not known; called for all that
 * do not belong to the party. */
void AchievementOnKillEnemy(CHAR *pChar)
{
    if (pChar->nType != CHAR_TYPE_MONSTER || pChar->nID < MONSTER_FIRST || pChar->nTeam == CHAR_TEAM_PARTY) {
        return;
    }
    achievements_Count(ACHIEVEMENTCOUNT_KILL);
    if (MASTERMODE_IsBoss(pChar)) {
        achievements_Count(ACHIEVEMENTCOUNT_BOSS);
        if (MASTERMODE_IsOn()) {
            ACHIEVEMENTS_Unlock(ACHIEVEMENT_MASTER_BOSS);
            ACHIEVEMENTS_RaiseCount(ACHIEVEMENTCOUNT_MASTER_BOSS, s_anCount[ACHIEVEMENTCOUNT_MASTER_BOSS] + 1);
        }
    }
}

void ACHIEVEMENTS_OnItem(const ITEM *pItem)
{
    const int nItemID = ITEM_GetID(pItem);

    if (!(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP)) {
        return;
    }
    if (ITEMSYSTEM_GetRarity(pItem) == RARITY_UNIQUE) {
        ACHIEVEMENTS_Unlock(ACHIEVEMENT_UNIQUE);
    } else if (ITEMSYSTEM_GetRarity(pItem) == RARITY_EPIC) {
        ACHIEVEMENTS_Unlock(ACHIEVEMENT_EPIC);
    }
    if (ITEMSYSTEM_IsShopGear(nItemID)) {
        ACHIEVEMENTS_Unlock(ACHIEVEMENT_PREMIUM);
    }
}

void ACHIEVEMENTS_OnLook(void)
{
    int16_t anItem[LOOK_MAX];
    uint32_t nCount = 0;

    achievements_Need();
    if (s_abUnlocked[ACHIEVEMENT_WARDROBE]) {
        return;
    }
    for (int i = 0; i < HEROLOOK_WEAR_COUNT; i++) {
        nCount += (uint32_t)HEROLOOK_GetWardrobe(i, anItem, LOOK_MAX);
    }
    achievements_SetCount(ACHIEVEMENTCOUNT_LOOK, nCount);
}

void ACHIEVEMENTS_OnLevel(int nLevel)
{
    achievements_SetCount(ACHIEVEMENTCOUNT_LEVEL, nLevel > 0 ? (uint32_t)nLevel : 0);
}

void ACHIEVEMENTS_OnMoney(int64_t nMoney)
{
    if (nMoney > 0) {
        achievements_SetCount(ACHIEVEMENTCOUNT_GOLD, nMoney > UINT32_MAX ? UINT32_MAX : (uint32_t)nMoney);
    }
}

void ACHIEVEMENTS_OnCraft(void)
{
    achievements_Count(ACHIEVEMENTCOUNT_CRAFT);
}

static void achievements_CheckQuests(void)
{
    static const struct {
        int16_t nQuestID;
        uint8_t nID;
    } aStory[] = {
        {QUEST_GRAFTON, ACHIEVEMENT_GRAFTON},
        {QUEST_YIRZUCH, ACHIEVEMENT_YIRZUCH},
        {QUEST_SANCTUM, ACHIEVEMENT_SANCTUM},
        {QUEST_BORGIA, ACHIEVEMENT_BORGIA},
    };
    uint32_t nEnded = 0;

    for (int i = 0; i < QUESTINFOBASE_nRecordCount; i++) {
        /* the hidden ones only steer the story */
        nEnded += QUESTSYSTEM_pState[i] == QUESTSTATE_ENDED && !(QUESTINFOBASE_GET(i)->nFlags & QUESTFLAG_HIDDEN);
    }
    achievements_SetCount(ACHIEVEMENTCOUNT_QUEST, nEnded);
    for (size_t i = 0; i < sizeof aStory / sizeof aStory[0]; i++) {
        if (aStory[i].nQuestID < QUESTINFOBASE_nRecordCount &&
            QUESTSYSTEM_pState[aStory[i].nQuestID] == QUESTSTATE_ENDED) {
            ACHIEVEMENTS_Unlock(aStory[i].nID);
        }
    }
}

void ACHIEVEMENTS_OnQuestEnd(int nQuestID)
{
    (void)nQuestID;
    achievements_CheckQuests();
}

void ACHIEVEMENTS_OnEventEnd(int nEvent)
{
    if (nEvent == EVENT_ENDING) {
        ACHIEVEMENTS_Unlock(ACHIEVEMENT_ENDING);
        if (MASTERMODE_IsOn()) {
            ACHIEVEMENTS_Unlock(ACHIEVEMENT_MASTER_ENDING);
        }
    }
}

/* One that is there already */
static void achievements_CheckItem(const ITEM *pItem)
{
    if (pItem == NULL || ITEM_GetID(pItem) == ITEM_MONEY) {
        return;
    }
    ACHIEVEMENTS_OnItem(pItem);
    if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP) {
        if (ITEM_GetEnchantLevel(pItem) >= 8) {
            ACHIEVEMENTS_Unlock(ACHIEVEMENT_ENCHANT_8);
        }
        if (ITEM_GetEnchantLevel(pItem) >= 12) {
            ACHIEVEMENTS_Unlock(ACHIEVEMENT_ENCHANT_12);
        }
        if (ITEM_GetJewelCount(pItem) > 0) {
            ACHIEVEMENTS_Unlock(ACHIEVEMENT_JEWEL);
        }
    }
}

static void achievements_CheckMercenaries(void)
{
    uint32_t nCount = 0;

    for (int i = 0; i < MERCENARYSYSTEM_nSlotCount; i++) {
        const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[i];

        nCount += pSlot->nType == CHAR_TYPE_NPC &&
                  (pSlot->nFlags & (MERCENARYSLOT_USED | MERCENARYSLOT_FLAG_2)) == MERCENARYSLOT_USED;
    }
    achievements_SetCount(ACHIEVEMENTCOUNT_MERCENARY, nCount);
}

void ACHIEVEMENTS_Check(void)
{
    if (PLAYER_pMainPlayer == NULL) {
        return;
    }
    achievements_Begin();
    ACHIEVEMENTS_OnLevel(PLAYER_pMainPlayer->nLevel);
    ACHIEVEMENTS_OnMoney(INVEN_GetMoney());
    ACHIEVEMENTS_OnLook();
    achievements_CheckMercenaries();
    achievements_CheckQuests();
    if (EVTSYSTEM_GetEventState(EVENT_ENDING)) {
        ACHIEVEMENTS_OnEventEnd(EVENT_ENDING);
    }
    for (int nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        for (int i = 0; i < INVEN_SLOT_COUNT; i++) {
            achievements_CheckItem(INVEN_pItem[nBag][i]);
        }
    }
    CHAR_FOR_EACH (pChar) {
        /* What a companion of the story wears came with them and stays theirs */
        if (CHAR_GetPartyIndex(pChar) != -1 && !CHAR_IsSpecialNPC(pChar)) {
            for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
                achievements_CheckItem(CHAR_GetEquipItem(pChar, i));
            }
        }
    }
    achievements_End();
}
