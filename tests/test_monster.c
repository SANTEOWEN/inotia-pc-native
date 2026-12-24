/* test_monster.c - monsters (src/game/monster, char/monsterai.c) and what is
 * drawn over a map, on the original tables and maps.
 *
 *   test_monster --data RAW_DIR --save DIR --frames 60 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Loads a field map, waits until its
 * monsters are there, kills one and waits for the next; lets every monster
 * that has skills use each of them, fights every boss to its end; then draws
 * a fight. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/instanteffect.h"
#include "game/draw/map_draw.h"
#include "game/draw/mappalette.h"
#include "game/draw/maptrash.h"
#include "game/draw/objviewpool.h"
#include "game/draw/weather.h"
#include "game/item/acttrans.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/monster/charboss.h"
#include "game/monster/gensystem.h"
#include "game/monster/monsystem.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/notifier.h"
#include "platform/cs/cs.h"
#include "platform/platform.h"
#include "test_char_systems.h"
#include "test_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int GAMESTATE_nState;

static int   s_nFailed;
static CHAR *s_pHero;
static int   s_nMap = 30; /* Forest of Shadows 1, the first field map */
static int   s_nX, s_nY; /* free cells around */

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)
#define CHECK_EQ(value, expected)                                                        \
    do {                                                                                 \
        int v_ = (int)(value);                                                           \
        int e_ = (int)(expected);                                                        \
        if (v_ != e_) {                                                                  \
            fprintf(stderr, "%s:%d: %s is %d, expected %d\n", __FILE__, __LINE__, #value, v_, e_); \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

static void InitGame(void)
{
    int i;

    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    CHECK(GRP_Initialize());
    COLOR_Initialize();
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    CHECK(FILEPACK_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        CHECK(FILEPACK_Install(i));
    FILEPACK_CreateComplete();
    CHECK(FILEPACK_Load());
    CHECK(SNASYS_Create());
    for (i = 0; i < FILEPACK_nCount; i++)
        SNASYS_CreateGroup(i);
    CHECK(RES_MoveToFileEx("i_tile.dat", 1));
    CHECK(RES_MoveToFileEx("i_mapfeature.dat", 1));
    MAPPALETTE_Initialize();
    CHECK(MAPPALETTE_CreateGroup());
    OBJVIEWPOOL_Create();
    test_create_char_systems();
    MAPSYSTEM_Create();
    MAPITEMSYSTEM_Create();
    PARTY_Initialize();
    PLAYER_Initialize();
    EFFECTSYSTEM_initialize();
    CHECK(APPINFO_Initialize()); /* also the key that saves need */
    APPINFO_SetDefaultEnv();
    APPINFO_SetShadow(1);
    GAMESTATE_nState = 0;
    SAVE_bSaveFlag = 1;
}

/* Free cells near the middle of the map. */
static int FindPlace(CHAR *p, int nRadius, int *pnX, int *pnY)
{
    const int nSize = 2 * nRadius + 1;

    for (int r = 0; r < MATH_Max(MAP_nW, MAP_nH); r++) {
        for (int cy = MAP_nH / 2 - r; cy <= MAP_nH / 2 + r; cy++) {
            for (int cx = MAP_nW / 2 - r; cx <= MAP_nW / 2 + r; cx++) {
                int bFree = 1;

                for (int d = 0; d < nSize * nSize && bFree; d++) {
                    const int x = cx + d % nSize - nRadius;
                    const int y = cy + d / nSize - nRadius;

                    bFree = x > 0 && y > 0 && x < MAP_nW - 1 && y < MAP_nH - 1 && !MAP_IsBlocking(x, y) &&
                            CHAR_CanLocate(p, x * 16 + 8, y * 16 + 8);
                }
                if (bFree) {
                    *pnX = cx * 16 + 8;
                    *pnY = cy * 16 + 8;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void Place(CHAR *p, int nX, int nY)
{
    p->nX = (int16_t)nX;
    p->nY = (int16_t)nY;
    CHAR_SetSituation(p, CHAR_STATE_NORMAL);
    CHAR_SetActionID(p, ACT_STAND, NULL);
}

/* one frame, as GAMESTATE_ProcessPlay */
static void Tick(void)
{
    EFFECTSYSTEM_Process();
    if (GENSYSTEM_nCheckTime < g_nGlobalCoolTimeCount) {
        GENSYSTEM_Process();
        GENSYSTEM_nCheckTime = g_nGlobalCoolTimeCount + GENSYSTEM_CHECK_GAP;
    }
    CHARSYSTEM_Process();
    MAPITEMSYSTEM_ProcessDrop();
    ACTTRANSSYSTEM_Process();
    WEATHERSYSTEM_Process();
    NOTIFIER_Process(1);
    g_nGlobalFrame++;
    g_nGlobalCoolTimeCount++;
}

static void RemoveMonsters(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == CHAR_TYPE_MONSTER)
            CHARSYSTEM_Remove(pChar);
    }
    ACTTRANSSYSTEM_RemoveAll();
    HATESYSTEM_Initialize();
    CHAR_RemoveBuffAll(s_pHero);
    CHAR_RemoveStateAll(s_pHero);
    CHAR_StopCombat(s_pHero);
}

static int CountMonsters(void)
{
    int nCount = 0;

    CHAR_FOR_EACH (pChar)
        nCount += pChar->nType == CHAR_TYPE_MONSTER;
    return nCount;
}

/* ---- GENSYSTEM ------------------------------------------------------------------- */

static void CheckSpawn(void)
{
    const int nPlaces = GENSYSTEM_nCount;
    const MONDATABASE_Record *pData;
    GENSLOT *pSlot = NULL;
    CHAR *pMonster;
    int nInterval, i;

    CHECK(nPlaces > 0);
    CHECK_EQ(CountMonsters(), 0);
    g_nGlobalCoolTimeCount = 1000;
    Tick();
    CHECK_EQ(CountMonsters(), nPlaces);
    for (i = 0; i < nPlaces; i++) {
        GENSLOT *p = GENSYSTEM_GetSlot(i);

        CHECK(p->nFlags & GENSLOT_FLAG_USED);
        if ((p->nFlags & GENSLOT_FLAG_OUT) && ((CHAR *)p->pObject)->nID == p->nID && pSlot == NULL)
            pSlot = p;
    }
    CHECK(pSlot != NULL);
    if (pSlot == NULL)
        return;
    pMonster = pSlot->pObject;
    pData = MONDATABASE_GET(pSlot->nID);
    printf("map %d: %d places; monster %d in %d,%d, level %d, comes back after %d\n", MAP_nID, nPlaces,
           pSlot->nID, pSlot->nX, pSlot->nY, pMonster->nLevel, pData->nGenID * 15 / 10);
    CHECK_EQ(pMonster->nState, CHAR_STATE_FADE_IN);
    CHECK_EQ(pMonster->nX, pSlot->nX * 16 + 8);
    CHECK_EQ(pMonster->nY, pSlot->nY * 16 + 8);
    CHECK_EQ(pMonster->nLife, CHAR_GetAttr(pMonster, CHAR_ATTR_MAX_HP));
    nInterval = pData->nGenID * 15 / 10;
    if (MAPINFOBASE_GET(MAP_nID)->nFlags & 4)
        nInterval = nInterval * 80 / 100;
    CHECK_EQ(pSlot->nInterval, nInterval);

    /* it dies: its place waits nInterval frames, counted down every 151 */
    for (i = 0; i < 20; i++)
        Tick();
    CHARSYSTEM_Die(pMonster);
    CHECK(!(pSlot->nFlags & GENSLOT_FLAG_OUT));
    CHECK(pSlot->nWait <= nInterval && pSlot->nWait > nInterval - 151);
    for (i = 0; i < nInterval + 400 && !(pSlot->nFlags & GENSLOT_FLAG_OUT); i++)
        Tick();
    printf("back after %d frames\n", i);
    CHECK(i >= nInterval - 151 && i <= nInterval + 151);
    CHECK_EQ(CountMonsters(), nPlaces);
}

/* Bosses leave their place at once and do not come back; a full list. */
static void CheckGenSlots(void)
{
    int nBoss = 0;
    int nCount;

    while (MONDATABASE_GET(nBoss)->nFlags != 1)
        nBoss++;
    RemoveMonsters();
    GENSYSTEM_Initialize();
    CHECK(GENSYSTEM_Add(GENSLOT_TYPE_MONSTER, nBoss, 5, 5, 100));
    GENSYSTEM_Process();
    CHECK_EQ(CountMonsters(), 1);
    CHECK_EQ(GENSYSTEM_pData[0].nFlags, 0);
    GENSYSTEM_Process();
    CHECK_EQ(CountMonsters(), 1);
    RemoveMonsters();

    GENSYSTEM_Initialize();
    for (nCount = 0; GENSYSTEM_Add(GENSLOT_TYPE_MONSTER, 3, 5, 5, 0); nCount++)
        ;
    CHECK_EQ(nCount, GENSYSTEM_POOL_SIZE);
    CHECK(GENSYSTEM_Allocate() == NULL);
    CHECK(GENSYSTEM_GetSlot(GENSYSTEM_POOL_SIZE) == NULL && GENSYSTEM_GetSlot(-1) == NULL);
    GENSYSTEM_Free(GENSYSTEM_GetSlot(7));
    CHECK_EQ(GENSYSTEM_nCount, GENSYSTEM_POOL_SIZE - 1);
    CHECK(GENSYSTEM_Allocate() == GENSYSTEM_GetSlot(7));

    /* 5 in 100 are somebody else where the map allows it */
    if (!MAP_IsNoSave(MAP_nID)) {
        int nOther = 0;

        for (int i = 0; i < 1000; i++) {
            CHAR *p = GENSYSTEM_ProduceMonster(GENSYSTEM_GetSlot(0));

            CHECK(p != NULL);
            if (p == NULL)
                break;
            nOther += p->nID != 3;
            CHARSYSTEM_Remove(p);
        }
        printf("%d of 1000 are guests\n", nOther);
        CHECK(nOther > 20);
    }
    GENSYSTEM_Initialize();
}

/* ---- MONSYSTEM ------------------------------------------------------------------------ */

static void CheckMoney(CHAR *p)
{
    const char *szExpr = MEMORYTEXT_GetText_E(EXPRESSBASE_GET(14)->nExpr);
    int nMin = 1 << 30, nMax = 0;

    for (int i = 0; i < 500; i++) {
        const int n = MONSYSTEM_GetMoney(p);

        nMin = MATH_Min(nMin, n);
        nMax = MATH_Max(nMax, n);
    }
    printf("money at level %d: %d to %d (%s)\n", p->nLevel, nMin, nMax, szExpr);
    /* "3 4a*b*500/+", b from 50 to 100 */
    CHECK_EQ(nMin, 3 + 4 * p->nLevel * 50 / 500);
    CHECK_EQ(nMax, 3 + 4 * p->nLevel * 100 / 500);
    for (int i = 0; i < QUESTDROPBASE_nRecordCount; i++) {
        const QUESTDROPBASE_Record *pDrop = QUESTDROPBASE_GET(i);

        CHECK(MONSYSTEM_GetQuestItemDropRate(pDrop->nMonsterID, pDrop->nItemID) > 0);
    }
    CHECK_EQ(MONSYSTEM_GetQuestItemDropRate(-1, 0), 0);
}

/* ---- MONSTERAI ------------------------------------------------------------------------- */

/* The life in percent at which each MONAIINFOBASE row just holds and just not;
 * read from the disassembly of MONSTERAI_CheckConditionProgress. */
static void CheckConditions(CHAR *p)
{
    static const struct {
        int nAIType, nPercent;
    } aLife[] = { { 0, 30 }, { 4, 20 }, { 9, 70 }, { 10, 50 }, { 11, 95 } };
    const int nMax = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);

    CHECK_EQ(MONAIINFOBASE_nRecordCount, 13);
    for (unsigned i = 0; i < sizeof aLife / sizeof aLife[0]; i++) {
        const int nType = aLife[i].nAIType;

        if (!MONSTERAI_IsConditionProgress(nType))
            continue;
        p->nLife = nMax * aLife[i].nPercent / 100;
        CHECK(MONSTERAI_CheckConditionProgress(p, nType));
        p->nLife++;
        CHECK(!MONSTERAI_CheckConditionProgress(p, nType));
        p->nLife = 0;
        CHECK(!MONSTERAI_CheckConditionProgress(p, nType));
    }
    CHECK(MONSTERAI_CheckConditionProgress(p, 1)); /* dead */
    p->nLife = nMax;
    CHECK(!MONSTERAI_CheckConditionProgress(p, 1));
    CHECK(MONSTERAI_CheckConditionProgress(p, 12)); /* always */
    CHECK(!MONSTERAI_CheckConditionProgress(p, 13) && !MONSTERAI_CheckConditionProgress(p, -1));

    /* the clocks: the truncated time in the original makes 3 and 7 always true
     * and 5 true once in a fight */
    p->ai.nCombatTime = (int32_t)CS_knlCurrentTime();
    CHECK(MONSTERAI_CheckConditionProgress(p, 3) && MONSTERAI_CheckConditionProgress(p, 3));
    CHECK(MONSTERAI_CheckConditionProgress(p, 7) && MONSTERAI_CheckConditionProgress(p, 7));
    CHECK(MONSTERAI_CheckConditionProgress(p, 5));
    CHECK(!MONSTERAI_CheckConditionProgress(p, 5));

    p->ai.nLifeMark = 1000;
    p->nLife = 701;
    CHECK(!MONSTERAI_CheckConditionProgress(p, 8));
    p->nLife = 700;
    CHECK(MONSTERAI_CheckConditionProgress(p, 8));
    CHECK(!MONSTERAI_CheckConditionProgress(p, 8));
    p->nLife = nMax;
}

/* Makes the condition of a skill true */
static void MeetCondition(CHAR *p, int nAIType)
{
    static const int aPercent[] = { 30, 0, 100, 100, 20, 100, 40, 100, 60, 70, 50, 95, 100 };
    const int nMax = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);

    p->ai.nLifeMark = nMax;
    p->nLife = nAIType >= 0 && nAIType < 13 ? nMax * aPercent[nAIType] / 100 : nMax;
    p->ai.nCombatTime = (int32_t)CS_knlCurrentTime() - 10001;
}

static void ProtectHero(void)
{
    s_pHero->nState = CHAR_STATE_NORMAL;
    s_pHero->nLife = 100000000;
    s_pHero->nMana = CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_MP);
}

/* Every monster with skills uses each of them on the hero. */
static void CheckMonsterSkills(void)
{
    static uint8_t abTypeUsed[256], abActUsed[1024];
    int nMonsters = 0, nSkills = 0, nHurt = 0, nTypes = 0, nActs = 0, nRefused = 0;

    for (int nID = 0; nID < MONDATABASE_nRecordCount; nID++) {
        const MONDATABASE_Record *pData = MONDATABASE_GET(nID);

        if (pData->nMonSkillStart < 0)
            continue;
        nMonsters++;
        CHECK(pData->nMonSkillStart + pData->nMonSkillCount <= MONSKILLBASE_nRecordCount);
        for (int i = 0; i < MATH_Min(pData->nMonSkillCount, MONSTERAI_SKILL_COUNT); i++) {
            const MONSKILLBASE_Record *pRow = MONSKILLBASE_GET(pData->nMonSkillStart + i);
            CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
            ACT *pAct = NULL;
            int f;

            CHECK(p != NULL);
            if (p == NULL)
                return;
            CHECK_EQ(p->ai.aSkill[i].nActID, pRow->nActID);
            CHECK_EQ(p->ai.aSkill[i].nAIType, pRow->nAIType);
            CHECK(pRow->nAIType < MONAIINFOBASE_nRecordCount);
            p->nTeam = CHAR_TEAM_ENEMY;
            ProtectHero();
            Place(s_pHero, s_nX, s_nY);
            pAct = CHAR_FindAction(p, pRow->nActID);
            CHECK(pAct != NULL);
            Place(p, s_nX + 8 * MATH_Min(CHAR_GetActDistance(p, pAct), 3), s_nY);
            pAct = NULL;
            p->nMana = 100000;
            CHAR_SetTarget(p, s_pHero);
            HATESYSTEM_Add(p, s_pHero, 100);
            for (int j = 0; j < p->ai.nSkillCount; j++) /* only this one */
                p->ai.aSkill[j].bUse = j == i ? pRow->nParam4 : 0;
            MeetCondition(p, pRow->nAIType);
            abTypeUsed[pRow->nAIType] = 1;
            if (pRow->nParam4 != 1) { /* never used */
                CHECK(!MONSTERAI_RunAIProc(p, &p->ai, &pAct));
                RemoveMonsters();
                continue;
            }
            if (ACTDATABASE_GET(pRow->nActID)->nType != ACT_TARGET_SELF &&
                CHAR_GetActDistance(p, CHAR_FindAction(p, pRow->nActID)) < 2) {
                /* nobody is ever nearer than 2: three monsters have such skills */
                CHECK(!MONSTERAI_RunAIProc(p, &p->ai, &pAct));
                nRefused++;
                RemoveMonsters();
                continue;
            }
            CHECK(MONSTERAI_RunAIProc(p, &p->ai, &pAct));
            CHECK(pAct != NULL && pAct->nID == pRow->nActID);
            if (p->nLife < 1)
                p->nLife = 1;
            CHAR_StartActionEx(p, pAct, 1);
            if (pAct->nAnimation == ACT_ANIMATION_NONE) { /* monster 525 cannot do its act 165 */
                CHECK(CHAR_IsCurrentActionStand(p));
                nRefused++;
                RemoveMonsters();
                continue;
            }
            CHECK(p->pAction == pAct);
            for (f = 0; f < 300 && p->nState == CHAR_STATE_NORMAL && p->pAction == pAct; f++) {
                Tick();
                CHECK(!MAP_IsBlockingByPixel(p->nX, p->nY));
            }
            if (f == 300)
                fprintf(stderr, "monster %d act %d does not end\n", nID, pAct->nID);
            CHECK(f < 300);
            for (f = 0; f < 40; f++)
                Tick();
            nSkills++;
            abActUsed[pRow->nActID] = 1;
            nHurt += s_pHero->nLife < 100000000;
            RemoveMonsters();
        }
    }
    for (int i = 0; i < 256; i++)
        nTypes += abTypeUsed[i];
    for (int i = 0; i < 1024; i++)
        nActs += abActUsed[i];
    printf("%d monsters with skills: %d uses of %d acts, %d hurt, %d refused; %d kinds of condition\n", nMonsters,
           nSkills, nActs, nHurt, nRefused, nTypes);
    CHECK_EQ(nMonsters, 63);
    CHECK_EQ(nRefused, 5);
    CHECK(nHurt > 100);
}

/* Every monster of the table that is more than an ordinary one, steered by the
 * AI for a while and then killed by the hero. */
/* offline: what was only for sale falls from bosses, and from nobody else */
static void CheckPremiumDrops(void)
{
    enum { KILLS = 1500 };
    int nPremium[4] = {0}, nKills[4] = {0};

    for (int nRank = 0; nRank < 4; nRank++) {
        for (int nID = 3; nID < MONDATABASE_nRecordCount && nKills[nRank] < KILLS; nID++) {
            CHAR *p;

            if (MONDATABASE_GET(nID)->nFlags != nRank || MONDATABASE_GET(nID)->nLevel < 40)
                continue;
            p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
            CHECK(p != NULL);
            if (p == NULL)
                return;
            Place(p, s_nX, s_nY);
            p->nLevel = MONDATABASE_GET(nID)->nLevel;
            for (int i = 0; i < 100; i++, nKills[nRank]++) {
                CHARSYSTEM_DropItem(p);
                for (int k = 0; k < MAPITEMSYSTEM_POOL_SIZE; k++) {
                    const ITEM *pItem = MAPITEMSYSTEM_pPool[k].pItem;

                    if (pItem != NULL && (ITEMSYSTEM_IsShopGear(ITEM_GetID(pItem)) ||
                                          ITEM_GetID(pItem) == ITEMID_RESTORE_CHAOS))
                        nPremium[nRank]++;
                }
                MAPITEMSYSTEM_Unload();
            }
            RemoveMonsters();
        }
        printf("rank %d: %d premium things from %d kills\n", nRank, nPremium[nRank], nKills[nRank]);
        CHECK(nKills[nRank] > 0);
    }
    CHECK_EQ(nPremium[0], 0);
    CHECK(nPremium[1] > 0 && nPremium[1] < nPremium[2] && nPremium[2] < nPremium[3]);
}

static void CheckBosses(void)
{
    int nBosses = 0, nDropped = 0, nAttacked = 0;

    for (int nID = 0; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *p;
        int f, nItems, nLevel;

        if (MONDATABASE_GET(nID)->nFlags == 0)
            continue;
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        CHECK(p != NULL);
        if (p == NULL)
            return;
        nBosses++;
        if (p->nTeam != CHAR_TEAM_ENEMY)
            printf("boss %d is in team %d\n", nID, p->nTeam);
        ProtectHero();
        s_pHero->nLevel = 1; /* CHAR_SetLevel only goes up; at the last level nobody learns */
        CHAR_SetLevel(s_pHero, MATH_Min(MATH_Max(1, p->nLevel), 98));
        ProtectHero();
        s_pHero->nExperience = 0;
        nLevel = s_pHero->nLevel;
        Place(s_pHero, s_nX, s_nY);
        Place(p, s_nX + 48, s_nY);
        s_pHero->nControl = CHAR_CONTROL_AI;
        for (f = 0; f < 200 && p->nState == CHAR_STATE_NORMAL; f++) {
            Tick();
            CHECK(!MAP_IsBlockingByPixel(p->nX, p->nY));
        }
        nAttacked += s_pHero->nLife < 100000000;
        nItems = MAPITEMSYSTEM_nCount;
        for (f = 0; f < 1500 && p->nState == CHAR_STATE_NORMAL; f++) {
            ProtectHero();
            if (p->nLife > 1)
                p->nLife = 1;
            if (CHAR_IsCurrentActionStand(s_pHero)) {
                CHAR_SetTarget(s_pHero, p);
                CHAR_StartAction(s_pHero, s_pHero->pDefaultAttack);
            }
            Tick();
        }
        if (f == 1500)
            fprintf(stderr, "boss %d (flags %d, level %d) does not die\n", nID, MONDATABASE_GET(nID)->nFlags,
                    p->nLevel);
        CHECK(f < 1500);
        for (f = 0; f < 60; f++)
            Tick();
        CHECK(s_pHero->nExperience > 0 || s_pHero->nLevel > nLevel);
        nDropped += MAPITEMSYSTEM_nCount > nItems;
        RemoveMonsters();
        MAPITEMSYSTEM_Unload();
    }
    printf("%d bosses fought, %d hurt the hero, %d dropped something\n", nBosses, nAttacked, nDropped);
    CHECK(nBosses > 20 && nAttacked > nBosses / 2 && nDropped > 0);
}

/* ---- the small systems ------------------------------------------------------------------- */

static int s_nFilter;
static void FilterAdd(int n) { s_nFilter = s_nFilter * 10 + n; }
static void FilterRemove(void) { s_nFilter++; }

static void CheckSmallSystems(void)
{
    int nX, nY;

    MAPTRASHSYSTEM_Initialize();
    CHECK_EQ(MAPTRASHSYSTEM_Find(415, MAPTRASH_KIND_MONSTER, 552), -1);
    CHECK(MAPTRASHSYSTEM_Add(3, MAPTRASH_KIND_NPC, 1) && MAPTRASHSYSTEM_Add(415, MAPTRASH_KIND_MONSTER, 552));
    CHECK(MAPTRASHSYSTEM_Add(415, MAPTRASH_KIND_MONSTER, 552)); /* still one */
    CHECK_EQ(MAPTRASHSYSTEM_Find(415, MAPTRASH_KIND_MONSTER, 552), 1);
    CHECK_EQ(MAPTRASHSYSTEM_FindEmptySlot(), 2);
    CHECK(MAPTRASHSYSTEM_pTrash[1] == (int32_t)(0x80000000u | 415u << 21 | 1u << 16 | 552u));
    CHECK(MAPTRASHSYSTEM_Remove(3, MAPTRASH_KIND_NPC, 1) && !MAPTRASHSYSTEM_Remove(3, MAPTRASH_KIND_NPC, 1));
    for (int i = 0; i < MAPTRASHSYSTEM_COUNT - 1; i++)
        CHECK(MAPTRASHSYSTEM_Add(1, MAPTRASH_KIND_NPC, i));
    CHECK(!MAPTRASHSYSTEM_Add(2, MAPTRASH_KIND_NPC, 0)); /* full */
    MAPTRASHSYSTEM_Initialize();

    WEATHERSYSTEM_Initialize();
    APPINFO_SetWeather(1);
    CHECK(WEATHERSYSTEM_Add(0, 100, 40) && WEATHERSYSTEM_Add(5, MAP_nW * 16 - 1, 40) && WEATHERSYSTEM_Add(2, 1, 1));
    CHECK(!WEATHERSYSTEM_Add(6, 0, 0));
    g_nGlobalFrame = 1;
    WEATHERSYSTEM_Process();
    g_nGlobalFrame = 2;
    WEATHERSYSTEM_Process(); /* nothing */
    CHECK_EQ(WEATHERSYSTEM_pPool[0].nX, 101);
    CHECK_EQ(WEATHERSYSTEM_pPool[1].nX, MAP_nW * 16 - 2);
    CHECK_EQ(WEATHERSYSTEM_pPool[2].nX, 1);
    WEATHERSYSTEM_Initialize();

    CHECK(INSTANTEFFECT_IsEmpty());
    for (int i = 0; i < 20; i++) /* a second block of 16 */
        CHECK(INSTANTEFFECT_AddSprite(7, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 10) != NULL);
    CHECK_EQ(g_nInstantEffectPoolMaxSize, 32);
    CHECK_EQ(g_nInstantEffectPoolSize, 20);
    CHECK_EQ(INSTANTEFFECT_GetSlot(19)->nFrameCount, 15);
    for (int i = 0; i < 32; i++)
        INSTANTEFFECT_SetFunc(INSTANTEFFECT_GetSlot(i), NULL);
    for (int i = 0; i < 16; i++) /* 15 frames and one to go */
        CHECK_EQ(INSTANTEFFECT_ProcessAndDraw(), 20);
    CHECK(INSTANTEFFECT_IsEmpty());
    INSTANTEFFECT_Destroy();

    CHARBOSS_PushFilter(FilterAdd, 1, FilterRemove);
    CHARBOSS_PushFilter(FilterAdd, 2, NULL);
    CHARBOSS_AddFilter();
    CHECK_EQ(s_nFilter, 12);
    CHARBOSS_RemoveFilter();
    CHECK_EQ(s_nFilter, 13);
    CHARBOSS_PopFilter();
    CHARBOSS_PopFilter();
    CHARBOSS_PopFilter();
    CHARBOSS_AddFilter();
    CHECK_EQ(s_nFilter, 13);

    CHECK(MAP_IsAdjacentPoint(3, 4, 3, 5) && !MAP_IsAdjacentPoint(3, 4, 4, 5));
    if (MAPSYSTEM_nLinkCount > 0) {
        CHECK(MAP_FindMapLinkAsOutMap(MAPLINK_GetMapID(&MAPSYSTEM_pLink[0]), &nX, &nY));
        CHECK(nX > 0 && nX < MAP_nW * 16 && nY > 0 && nY < MAP_nH * 16);
    }
    CHECK(!MAP_FindMapLinkAsOutMap(1023, &nX, &nY));
}

/* All maps with monsters; INOTIA_TEST_LIST=1 prints them. */
static void CheckMaps(void)
{
    const int bList = getenv("INOTIA_TEST_LIST") != NULL;
    int nMaps = 0;

    for (int nMap = 0; nMap < MAPINFOBASE_nRecordCount; nMap++) {
        int nCount;

        RemoveMonsters();
        GENSYSTEM_Initialize();
        GAME_ChangeMap();
        MAP_Load(nMap, 1);
        if (MAP_nID != nMap)
            continue;
        nCount = GENSYSTEM_nCount;
        if (nCount == 0)
            continue;
        nMaps++;
        if (bList) {
            printf("map %d \"%s\" level %d flags %02x infinite %d %dx%d link %d,%d:", nMap,
                   MEMORYTEXT_GetText(MAPINFOBASE_GET(nMap)->nNameText), MAPINFOBASE_GET(nMap)->nLevel,
                   MAPINFOBASE_GET(nMap)->nFlags, MAP_bInfiniteMap, MAP_nW, MAP_nH,
                   MAPSYSTEM_nLinkCount ? MAPSYSTEM_pLink[0].nX : -1, MAPSYSTEM_nLinkCount ? MAPSYSTEM_pLink[0].nY : -1);
            for (int i = 0; i < nCount; i++)
                printf(" %d(%d)", GENSYSTEM_pData[i].nID, MONDATABASE_GET(GENSYSTEM_pData[i].nID)->nLevel);
            printf("\n");
        }
        GENSYSTEM_Process();
        CHECK(CountMonsters() > 0 || MAP_bInfiniteMap);
        for (int i = 0; i < 12; i++)
            CHARSYSTEM_Process();
    }
    printf("%d maps have monsters\n", nMaps);
    CHECK(nMaps > 100);
}

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    InitGame();
    MATH_SetRandom(1);
    s_pHero = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, 0);
    CHECK(s_pHero != NULL);
    if (s_pHero == NULL)
        return -1;
    s_pHero->nTeam = CHAR_TEAM_PARTY;
    PARTY_AddMember(0, s_pHero);
    PLAYER_SetMainPlayer(s_pHero);
    PLAYER_SetActivePlayer(s_pHero);
    CheckMaps();
    RemoveMonsters();
    GENSYSTEM_Initialize();
    GAME_ChangeMap();
    MAP_Load(s_nMap, 1);
    CHECK_EQ(MAP_nID, s_nMap);
    MAP_bInfiniteMap = 0;
    s_pHero->nState = CHAR_STATE_EVENT; /* out of the way */
    CheckSpawn();
    CheckGenSlots();
    GAME_ChangeMap();
    MAP_Load(1, 1); /* an empty room: nobody gets stuck */
    RemoveMonsters();
    GENSYSTEM_Initialize();
    CHECK(FindPlace(s_pHero, 4, &s_nX, &s_nY));
    MAP_SetFocus(s_nX, s_nY);
    {
        CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 3);

        CHECK(p != NULL);
        CheckMoney(p);
        CheckConditions(p);
        RemoveMonsters();
    }
    CheckMonsterSkills();
    CheckPremiumDrops();
    CheckBosses();
    CheckSmallSystems();
    return s_nFailed != 0 ? -1 : 0;
}

static void Scene_Update(void *user, double dt)
{
    static int s_nFrame;

    (void)user;
    (void)dt;
    if (s_nFrame++ == 0) {
        static const int aID[] = { 3, 4, 5, 6 };

        ProtectHero();
        Place(s_pHero, s_nX, s_nY);
        for (int i = 0; i < 4; i++) {
            CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, aID[i]);

            if (p != NULL)
                Place(p, s_nX + (i & 1 ? 40 : -40), s_nY + (i & 2 ? 24 : -24));
        }
        WEATHERSYSTEM_Add(0, s_nX + 60, s_nY - 40);
    }
    Tick();
    GRPX_Start();
    MAP_DrawBase();
    EFFECTSYSTEM_DrawGround();
    MAP_DrawLayer();
    ACTTRANSSYSTEM_Draw();
    MAP_DrawTopLayer();
    EFFECTSYSTEM_DrawTop();
    WEATHERSYSTEM_Draw();
    GRPX_End();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = {0};
    char szPath[1024];
    FILE *f;
    int nResult;

    setvbuf(stdout, NULL, _IONBF, 0);
    plat_config_defaults(&cfg);
    if (cfg.logical_w < 960) {
        cfg.logical_w = 960;
        cfg.logical_h = 640;
    }
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", cfg.data_dir);
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 60;
    app.title = "test_monster";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    return s_nFailed != 0 ? 1 : nResult;
}
