/* test_monster.c - monsters (src/game/monster, char/monsterai.c) and what is
 * drawn over a map, on the original tables and maps.
 *
 *   test_monster --data RAW_DIR --save DIR --frames 60 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Loads a field map, waits until its
 * monsters are there, kills one and waits for the next; lets every monster
 * that has skills use each of them, fights every boss to its end; hits one that
 * finds no way to the hero; then draws a fight. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/char/act.h"
#include "game/char/bossparry.h"
#include "game/char/bosssolo.h"
#include "game/char/bossrescale.h"
#include "game/char/char.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/evade.h"
#include "game/char/fairy.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/core/appinfo.h"
#include "game/core/exceldata.h"
#include "game/core/filepack.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/save.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/imgsys.h"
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
#include "game/sys/checktime.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/notifier.h"
#include "game/sys/soundsystem.h"
#include "platform/cs/cs.h"
#include "platform/cs/jni.h"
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
    CHECK_EQ(nMonsters, 63 + 15); /* the others are those of the trials (elementdata.c) */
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

/* ---- offline: Master Mode and what counts the kills of bosses (mastermode.c) ---------------- */

/* The first enemy of this rank from this level on */
static CHAR *ProduceRank(int nRank, int nLevel)
{
    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        const MONDATABASE_Record *pData = MONDATABASE_GET(nID);
        CHAR *p;

        if (pData->nFlags != nRank || pData->nLevel < nLevel || pData->nAttr5B == 0 || pData->nAttr1E < 1000 || pData->nAttr1E > 99999)
            continue;
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        if (p != NULL && p->nTeam == CHAR_TEAM_ENEMY && !CHAR_IsNoMove(p) &&
            !(pData->nDrawFlags & MONSTER_DRAWFLAG_PEACEFUL))
            return p;
        if (p != NULL)
            CHARSYSTEM_Remove(p);
    }
    return NULL;
}

/* Frames until a monster that saw the hero gives up, with the hero nDistance pixels away and
 * walking on, so that it is never caught */
static int GetChaseTime(int bMaster, int nDistance)
{
    CHAR *p;
    int f;

    MASTERMODE_Set(bMaster);
    p = ProduceRank(0, 20);
    CHECK(p != NULL);
    if (p == NULL)
        return 0;
    s_pHero->nLevel = p->nLevel;
    ProtectHero();
    Place(p, s_nX, s_nY);
    Place(s_pHero, s_nX + 32, s_nY);
    s_pHero->nControl = CHAR_CONTROL_EVENT;
    HATESYSTEM_Add(p, s_pHero, p->nLevel + 10); /* as CHAR_ProcessAI when it sees somebody */
    CHECK(HATESYSTEM_Find(p, s_pHero) >= 0);
    for (f = 0; f < 2000 && HATESYSTEM_Find(p, s_pHero) >= 0; f++) {
        s_pHero->nX = (int16_t)(p->nX + nDistance);
        s_pHero->nY = p->nY;
        g_nGlobalCoolTimeCount++;
        if (CHECKTIME_nLifeTick < g_nGlobalCoolTimeCount) {
            CHECKTIME_nLifeTick = g_nGlobalCoolTimeCount + 30;
            HATESYSTEM_Process();
        }
    }
    RemoveMonsters();
    return f;
}

/* How far a boss gets on a free way in nFrames */
static int GetWay(int bMaster, int nID, int nFrames)
{
    CHAR *p;
    int nWay = 0;

    MASTERMODE_Set(bMaster);
    p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
    if (p == NULL)
        return 0;
    s_pHero->nLevel = p->nLevel;
    CHAR_ResetAttrUpdatedAll(p);
    Place(p, s_nX, s_nY);
    for (int f = 0; f < nFrames; f++) {
        const int nX = p->nX, nY = p->nY;

        if (p->pPath == NULL) { /* back and forth */
            CHAR_SearchPathAsLocationEx(p, nX > s_nX ? s_nX - 48 : s_nX + 48, s_nY, 0, 1);
            CHAR_SetActionID(p, ACT_WALK, NULL);
        }
        CHAR_Process(p);
        nWay += MATH_Abs(p->nX - nX) + MATH_Abs(p->nY - nY);
        g_nGlobalCoolTimeCount++;
    }
    RemoveMonsters();
    return nWay;
}

/* What nKills of a character drop: things, and heaps of money */
static void CountDrops(int nID, int nKills, int *pnItems, int *pnMoney)
{
    CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);

    *pnItems = *pnMoney = 0;
    CHECK(p != NULL);
    if (p == NULL)
        return;
    s_pHero->nLevel = CHARSYSTEM_GetMonsterLevel(nID, MAP_nID);
    Place(p, s_nX, s_nY);
    for (int i = 0; i < nKills; i++) {
        CHARSYSTEM_DropItem(p);
        for (int k = 0; k < MAPITEMSYSTEM_POOL_SIZE; k++) {
            const ITEM *pItem = MAPITEMSYSTEM_pPool[k].pItem;

            if (pItem != NULL)
                ++*(ITEM_GetID(pItem) == ITEM_MONEY ? pnMoney : pnItems);
        }
        MAPITEMSYSTEM_Unload();
    }
    RemoveMonsters();
}

static void CheckMasterDrops(void)
{
    static const struct {
        const char *szName;
        int nRank, nKills; /* rank -1: a chest */
        int nRate;         /* percent that Master Mode gives */
    } aCase[] = {{"monster", 0, 20000, 150}, {"boss", 2, 4000, 150}, {"chest", -1, 4000, 100}};
    const int nOldMap = MAP_nID;

    while (MAPINFOBASE_GET(MAP_nID)->nLevel < 30) /* the things in chests are of its level */
        MAP_nID++;
    for (int i = 0; i < 3; i++) {
        int anItems[2], anMoney[2], nID = 0, nRate, nMoneyRate;

        if (aCase[i].nRank >= 0) {
            CHAR *p = ProduceRank(aCase[i].nRank, 30);

            nID = p->nID;
            RemoveMonsters();
        }
        for (int bMaster = 0; bMaster < 2; bMaster++) {
            MASTERMODE_Set(bMaster);
            CountDrops(nID, aCase[i].nKills, &anItems[bMaster], &anMoney[bMaster]);
        }
        CHECK(anItems[0] > 100);
        nRate = anItems[1] * 100 / MATH_Max(1, anItems[0]);
        nMoneyRate = anMoney[1] * 100 / MATH_Max(1, anMoney[0]);
        printf("%s %d: %d and %d things (%d%%), money %d and %d times\n", aCase[i].szName, nID, anItems[0], anItems[1],
               nRate, anMoney[0], anMoney[1]);
        CHECK(MATH_Abs(nRate - aCase[i].nRate) <= 15);
        CHECK(anMoney[0] < 500 || MATH_Abs(nMoneyRate - 100) <= 10);
    }
    MAP_nID = nOldMap;
    MASTERMODE_Set(1);
    CHECK_EQ(MASTERMODE_GetQuestDropRate(30), 45);
    MASTERMODE_Set(0);
    CHECK_EQ(MASTERMODE_GetQuestDropRate(30), 30);
}

static void CheckMasterMode(void)
{
    CHAR *p, *pBoss;
    CHAR *pFriend;
    int anLife[2], anSight[2], anHurt[2], anMoney[2] = {0}, anExperience[2];
    int nID, nKinds = 0, nStrikes = 0, nBlows;
    uint64_t nLast = 0;

    s_pHero->nControl = CHAR_CONTROL_EVENT;
    for (int bMaster = 0; bMaster < 2; bMaster++) {
        FAIRY_SetActive(FAIRY_NONE); /* the red one may have come from a boss */
        MASTERMODE_Set(bMaster);
        p = ProduceRank(0, 30);
        s_pHero->nLevel = p->nLevel;
        Place(p, s_nX + 48, s_nY);
        Place(s_pHero, s_nX, s_nY);
        CHAR_ResetAttrUpdatedAll(p);
        CHECK_EQ(MASTERMODE_IsFoe(p), bMaster);
        CHECK(!MASTERMODE_IsFoe(s_pHero));
        CHECK_EQ(p->nLife, CHAR_GetAttr(p, CHAR_ATTR_MAX_HP)); /* it comes with all of it */
        anLife[bMaster] = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
        anSight[bMaster] = CHAR_GetAttr(p, CHAR_ATTR_SIGHT);
        s_pHero->nLife = CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_HP);
        CHAR_AddDamage(p, s_pHero, 100, CHAR_HIT_NORMAL, 0);
        anHurt[bMaster] = CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_HP) - s_pHero->nLife;
        for (int i = 0; i < 2000; i++)
            anMoney[bMaster] += MONSYSTEM_GetMoney(p);
        p->nLife = 1000;
        CHAR_AddDamage(s_pHero, p, 100, CHAR_HIT_NORMAL, 0);
        CHECK_EQ(p->nLife, 900); /* the party is as strong as before */
        s_pHero->nExperience = 0;
        MERCENARYSYSTEM_AddExperience(p);
        anExperience[bMaster] = s_pHero->nExperience;
        RemoveMonsters();
    }
    printf("life %d %d, sight %d %d, hurt %d %d, money %d %d, experience %d %d\n", anLife[0], anLife[1], anSight[0],
           anSight[1], anHurt[0], anHurt[1], anMoney[0], anMoney[1], anExperience[0], anExperience[1]);
    CHECK_EQ(anLife[1], anLife[0] * 2);
    CHECK_EQ(anSight[1], anSight[0] * 2);
    CHECK_EQ(anHurt[0], 100);
    CHECK_EQ(anHurt[1], 200);
    CHECK(anMoney[1] > anMoney[0] * 29 / 10 && anMoney[1] < anMoney[0] * 31 / 10);
    CHECK(anExperience[0] > 0 && MATH_Abs(anExperience[1] - anExperience[0] * 2) <= 2);

    /* the chase */
    {
        const int nNormal = GetChaseTime(0, 1000), nMaster = GetChaseTime(1, 1000);

        printf("out of sight, it gives up after %d frames, in Master Mode %d\n", nNormal, nMaster);
        CHECK(nMaster >= nNormal * 3 && nMaster < 1000);
    }

    /* the speed of all bosses */
    {
        int nLow = 1000, nHigh = 0, nSum = 0, nBosses = 0;

        for (nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
            const MONDATABASE_Record *pData = MONDATABASE_GET(nID);
            int nNormal, nMaster;

            if (pData->nFlags < 1 || pData->nFlags > 3)
                continue;
            nNormal = GetWay(0, nID, 400);
            nMaster = GetWay(1, nID, 400);
            if (nNormal == 0)
                continue;
            nBosses++;
            nMaster = nMaster * 1000 / nNormal - 1000;
            if (getenv("INOTIA_TEST_LIST"))
                printf("speed of %d: %d + %d per mille\n", nID, nNormal / 400, nMaster);
            nSum += nMaster;
            nLow = MATH_Min(nLow, nMaster);
            nHigh = MATH_Max(nHigh, nMaster);
        }
        printf("%d bosses are %d to %d per mille faster, on average %d\n", nBosses, nLow, nHigh, nSum / nBosses);
        CHECK(nBosses > 50 && nLow >= 50 && nHigh <= 125);
        p = ProduceRank(0, 30);
        for (int i = 0; i < 100; i++, g_nGlobalCoolTimeCount++)
            CHECK(!MASTERMODE_HasExtraStep(p)); /* only bosses */
        RemoveMonsters();
    }

    /* whom it goes for */
    pFriend = CHARSYSTEM_Produce(CHAR_TYPE_NPC, 3);
    CHECK(pFriend != NULL);
    pFriend->nTeam = CHAR_TEAM_PARTY;
    for (int bMaster = 0; bMaster < 2; bMaster++) {
        MASTERMODE_Set(bMaster);
        p = ProduceRank(0, 30);
        Place(p, s_nX, s_nY);
        Place(s_pHero, s_nX + 32, s_nY);
        Place(pFriend, s_nX - 32, s_nY);
        HATESYSTEM_Add(p, s_pHero, 1000);
        CHAR_SetTarget(p, s_pHero);
        HATESYSTEM_Add(p, pFriend, 1500);
        CHECK(CHAR_FindTargetAsAI(p) == (bMaster ? s_pHero : pFriend));
        HATESYSTEM_Add(p, pFriend, 1000);
        CHECK(CHAR_FindTargetAsAI(p) == pFriend);
        HATESYSTEM_Initialize();
        HATESYSTEM_Add(p, s_pHero, 1000000);
        HATESYSTEM_Add(p, pFriend, 1000);
        CHAR_Taunt(pFriend, p);
        CHECK(CHAR_FindTargetAsAI(p) == pFriend); /* also from the most hated */
        RemoveMonsters();
    }
    CHARSYSTEM_Remove(pFriend);

    /* the blows of the one boss that has no attack to give a warning with (Tethered Oogle Queen) */
    MASTERMODE_Set(1);
    pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 331);
    CHECK(pBoss != NULL && MASTERMODE_IsBoss(pBoss) && !BOSSPARRY_CanWarn(pBoss));
    s_pHero->nLevel = pBoss->nLevel;
    Place(pBoss, s_nX + 32, s_nY);
    for (nBlows = 0; nBlows < 3000; nBlows++) {
        int nKind;

        g_nGlobalCoolTimeCount += 15;
        s_pHero->nLife = CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_HP);
        MASTERMODE_StrikeByBoss(pBoss, s_pHero);
        nKind = (s_pHero->nStateMask & CHARSTATE_BIT(CHARSTATE_STUN)) != 0 ? 1
                : CHAR_FindBuff(s_pHero, 0x08) != NULL                     ? 2
                : CHAR_FindBuff(s_pHero, 0x3c) != NULL                     ? 4
                                                                          : 0;
        if (nKind == 0)
            continue;
        nKinds |= nKind;
        nStrikes++;
        CHECK(nLast == 0 || (uint64_t)g_nGlobalCoolTimeCount - nLast >= 60);
        nLast = (uint64_t)g_nGlobalCoolTimeCount;
        if (nKind != 1 && nStrikes < 60) { /* what it costs, and that it ends */
            const int nMax = CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_HP);
            int f, nLost = 0;

            s_pHero->nControl = CHAR_CONTROL_EVENT;
            for (f = 0; f < 400 && s_pHero->pBuffList != NULL; f++) {
                s_pHero->nLife = nMax;
                CHAR_Process(s_pHero);
                nLost += nMax - s_pHero->nLife;
            }
            CHECK(f < 200 && nLost > nMax / 20 && nLost < nMax / 4);
            if (nStrikes < 8)
                printf("%s: %d of %d life in %d frames\n", nKind == 2 ? "burn" : "poison", nLost, nMax, f);
        }
        CHAR_RemoveBuffAll(s_pHero);
        CHAR_RemoveStateAll(s_pHero);
    }
    printf("%d of %d blows, one a second, did more than hurt\n", nStrikes, nBlows);
    CHECK_EQ(nKinds, 7);
    CHECK(nStrikes > nBlows / 20 && nStrikes < nBlows / 4);
    /* a dead boss does not burn anybody */
    for (nBlows = 0; nBlows < 3000 && CHAR_FindBuff(s_pHero, 0x08) == NULL; nBlows++) {
        g_nGlobalCoolTimeCount += 100;
        MASTERMODE_StrikeByBoss(pBoss, s_pHero);
    }
    CHECK(CHAR_FindBuff(s_pHero, 0x08) != NULL);
    CHARSYSTEM_Remove(pBoss);
    CHECK(CHAR_FindBuff(s_pHero, 0x08) == NULL && CHAR_FindBuff(s_pHero, 0x3c) == NULL);
    RemoveMonsters();
    MASTERMODE_Initialize();
    ProtectHero();
}

/* Until this boss warns of a blow of this kind. 0: it never does */
static int WaitForWarning(CHAR *pBoss, int nBlow)
{
    for (int f = 0; f < 6000; f++) {
        const BOSSPARRY *q;

        ProtectHero();
        CHAR_RemoveStateAll(s_pHero);
        CHAR_RemoveBuffAll(s_pHero);
        g_nGlobalCoolTimeCount++;
        Tick();
        q = BOSSPARRY_Get(pBoss);
        if (q != NULL && q->bWarns && !q->bStruck && q->nWarn > 3 && q->nBlow == nBlow)
            return 1;
    }
    return 0;
}

/* Frames until the warning is over; *pnStunned: the hero is stunned then */
static int WaitForBlow(CHAR *pBoss, int *pnStunned)
{
    int f;

    for (f = 0; f < 200; f++) {
        const BOSSPARRY *q = BOSSPARRY_Get(pBoss);

        if (q == NULL || !q->bWarns)
            break;
        ProtectHero();
        g_nGlobalCoolTimeCount++;
        Tick();
    }
    *pnStunned = (s_pHero->nStateMask & CHARSTATE_BIT(CHARSTATE_STUN)) != 0;
    return f;
}

/* The warning of a boss, the parry and what it brings (bossparry.c): one that is immune to a stun and
 * fights close by, and one that throws */
static void CheckBossParry(void)
{
    static const int s_anBoss[] = {52, 120};

    MASTERMODE_Set(1);
    for (size_t i = 0; i < sizeof s_anBoss / sizeof s_anBoss[0]; i++) {
        CHAR *pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, s_anBoss[i]);
        CHAR *pFriend = CHARSYSTEM_Produce(CHAR_TYPE_NPC, 3);
        int nLanded = 0, nOpen = 0, nCritical = 0, nActive = 0, nStunned;

        CHECK(pBoss != NULL && pFriend != NULL && BOSSPARRY_CanWarn(pBoss));
        if (pBoss == NULL || pFriend == NULL)
            return;
        pFriend->nTeam = CHAR_TEAM_PARTY;
        Place(pFriend, s_nX - 200, s_nY);
        s_pHero->nControl = CHAR_CONTROL_EVENT; /* stands there */
        s_pHero->nLevel = pBoss->nLevel;
        Place(s_pHero, s_nX, s_nY);
        Place(pBoss, s_nX + 24, s_nY);
        HATESYSTEM_Add(pBoss, s_pHero, 1000000);
        CHAR_SetTarget(pBoss, s_pHero);

        /* without a parry it lands, unless it misses as any blow may */
        for (int k = 0; k < 8; k++) {
            CHECK(WaitForWarning(pBoss, BOSSBLOW_STUN));
            CHECK((s_pHero->nStateMask & CHARSTATE_BIT(CHARSTATE_STUN)) == 0);
            CHECK(WaitForBlow(pBoss, &nStunned) < 60);
            nLanded += nStunned;
        }
        CHECK(nLanded >= 3);

        /* the others cannot be parried, and a parry for nothing makes the button rest */
        CHECK(WaitForWarning(pBoss, BOSSBLOW_BURN));
        CHECK_EQ(BOSSPARRY_GetCoolTime(), 0);
        CHECK_EQ(BOSSPARRY_Press(), 0);
        CHECK_EQ(BOSSPARRY_GetCoolTime(), 75);

        g_nGlobalCoolTimeCount += 75;
        CHECK(WaitForWarning(pBoss, BOSSBLOW_STUN));
        CHECK_EQ(BOSSPARRY_GetDamage(pBoss, 1000), 1000);
        CHECK_EQ(BOSSPARRY_TakeCounter(s_pHero, pBoss), 0);
        CHECK_EQ(BOSSPARRY_Press(), 1);
        CHECK_EQ(BOSSPARRY_GetCoolTime(), 0);
        CHECK_EQ(BOSSPARRY_GetDamage(pBoss, 1000), 1500);
        /* the first blow is critical, once, and only that of the hero */
        CHECK_EQ(BOSSPARRY_TakeCounter(pFriend, pBoss), 0);
        for (int k = 0; k < 2; k++) {
            const int nMana = pBoss->nMana;

            pBoss->nLife = CHAR_GetAttr(pBoss, CHAR_ATTR_MAX_HP);
            nCritical += CHAR_Act_DD(s_pHero, pBoss, 1000, s_pHero->pDefaultAttack->nID) > 0;
            pBoss->nMana = nMana;
            CHECK_EQ(BOSSPARRY_TakeCounter(s_pHero, pBoss), 0);
        }
        CHECK(nCritical >= 1);
        for (nOpen = 0; nOpen < 200 && BOSSPARRY_GetDamage(pBoss, 1000) == 1500; nOpen++) {
            const int nX = pBoss->nX, nY = pBoss->nY;

            pBoss->nLife = CHAR_GetAttr(pBoss, CHAR_ATTR_MAX_HP);
            ProtectHero();
            Tick();
            nActive += s_pHero->nLife < CHAR_GetAttr(s_pHero, CHAR_ATTR_MAX_HP) || /* or it gets some back */
                       pBoss->nX != nX || pBoss->nY != nY;
        }
        CHECK_EQ(nOpen, 45); /* three seconds */
        CHECK_EQ(nActive, 0); /* in which it does nothing */

        /* with magic as well, and without a miss or a shield */
        for (int k = 0; k < 20; k++) {
            CHECK(WaitForWarning(pBoss, BOSSBLOW_STUN));
            CHECK_EQ(BOSSPARRY_Press(), 1);
            pBoss->nLife = CHAR_GetAttr(pBoss, CHAR_ATTR_MAX_HP);
            if (k % 2 == 0)
                CHECK(CHAR_Act_M_DD(s_pHero, pBoss, 1000, s_pHero->pDefaultAttack->nID) > 0);
            else
                CHECK(CHAR_Act_DD(s_pHero, pBoss, 1000, s_pHero->pDefaultAttack->nID) > 0);
        }
        CHARSYSTEM_Remove(pFriend);
        RemoveMonsters();
    }
    CHAR_RemoveBuffAll(s_pHero);
    CHAR_RemoveStateAll(s_pHero);
    MASTERMODE_Initialize();
    ProtectHero();
}

/* The skills that stun by themselves (bossparry.c): each is announced, stuns without a parry and does not
 * with one, in both modes */
static void CheckStunSkills(void)
{
    int nMonsters = 0, nSkills = 0, nOrdinary = 0;

    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        int bHas = 0;

        if (pBoss == NULL)
            continue;
        s_pHero->nControl = CHAR_CONTROL_EVENT;
        s_pHero->nLevel = pBoss->nLevel;
        for (ACT *pAct = pBoss->pActList; pAct != NULL; pAct = pAct->pNext) {
            const int n = pAct->nID;
            int nLanded = 0, nWarned = 0;

            if (n != 157 && n != 160 && n != 169 && n != 172 && n != 173)
                continue;
            bHas = 1;
            nSkills++;
            /* 1 to 6: nobody parries, and it may miss; 0 and 7: parried. The even ones in Normal Mode */
            for (int k = 0; k < 8; k++) {
                int nStunned = 0, bParried = 0, nFrames = 0;

                MASTERMODE_Set(k % 2);
                BOSSPARRY_Reset(pBoss);
                pBoss->nFlags |= CHAR_FLAG_COMBAT;
                pBoss->nMana = CHAR_GetAttr(pBoss, CHAR_ATTR_MAX_MP);
                Place(s_pHero, s_nX, s_nY);
                Place(pBoss, s_nX + 24, s_nY);
                HATESYSTEM_Add(pBoss, s_pHero, 1000000);
                CHAR_SetTarget(pBoss, s_pHero);
                g_nGlobalCoolTimeCount += 1000;
                CHAR_RemoveBuffAll(s_pHero);
                CHAR_RemoveStateAll(s_pHero);
                CHAR_SetAction(pBoss, pAct, s_pHero);
                for (int f = 0; f < 60 && !nStunned; f++) {
                    const BOSSPARRY *q = BOSSPARRY_Get(pBoss);

                    if (q != NULL && q->bWarns && q->bSkill) {
                        nFrames += !q->bStruck;
                        if (k % 7 == 0 && nFrames == 8)
                            bParried = BOSSPARRY_Press();
                    }
                    if (bParried && f > 50)
                        break;
                    ProtectHero();
                    g_nGlobalCoolTimeCount++;
                    Tick();
                    nStunned = (s_pHero->nStateMask & CHARSTATE_BIT(CHARSTATE_STUN)) != 0;
                }
                if (k % 7 == 0) {
                    CHECK_EQ(bParried, 1);
                    CHECK_EQ(nStunned, 0);
                } else {
                    nLanded += nStunned;
                    nWarned += nFrames >= BOSSPARRY_WARN - 1;
                }
            }
            if (nLanded < 1 || nWarned != 6)
                printf("%d %s, skill %d: %d of 6 stunned, %d announced\n", nID, CHAR_GetName(pBoss), n, nLanded, nWarned);
            CHECK_EQ(nWarned, 6);
            CHECK(nLanded >= 1);
        }
        CHECK_EQ(BOSSPARRY_HasStunSkill(pBoss), bHas);
        nMonsters += bHas;
        nOrdinary += bHas && !MASTERMODE_IsBoss(pBoss);
        RemoveMonsters();
    }
    printf("%d monsters with %d skills that stun, %d of them no boss\n", nMonsters, nSkills, nOrdinary);
    CHECK(nMonsters > 25);
    CHECK_EQ(nOrdinary, 1);
    CHAR_RemoveBuffAll(s_pHero);
    CHAR_RemoveStateAll(s_pHero);
    MASTERMODE_Initialize();
    ProtectHero();
}

/* Pixels it comes nearer in five seconds to a hero who walks away from it */
static int GetChaseGain(CHAR *pBoss)
{
    const int nStep = CHAR_GetAttr(s_pHero, CHAR_ATTR_MOVE_SPEED);
    int nWalked = 0;

    for (int f = 0; f < 75; f++) {
        const int nTimes = 1 + CHAR_HasExtraStep(pBoss);

        nWalked += CHAR_GetAttr(pBoss, CHAR_ATTR_MOVE_SPEED) * nTimes;
        g_nGlobalCoolTimeCount++;
    }
    return nWalked - 75 * nStep;
}

/* Frames from one blow of its usual attack to the next */
static int GetBlowGap(CHAR *pBoss)
{
    int nLast = -1, nGap = 1000;

    Place(s_pHero, s_nX, s_nY);
    Place(pBoss, s_nX + 24, s_nY);
    HATESYSTEM_Add(pBoss, s_pHero, 1000000);
    CHAR_SetTarget(pBoss, s_pHero);
    for (int f = 0; f < 200; f++) {
        const int nCount = pBoss->nActHitCount;

        ProtectHero();
        CHAR_RemoveStateAll(s_pHero);
        CHAR_RemoveBuffAll(s_pHero);
        Tick();
        if (pBoss->nActHitCount > nCount) {
            if (nLast >= 0)
                nGap = MATH_Min(nGap, f - nLast);
            nLast = f;
        }
    }
    return nGap;
}

/* Bosses are held back when the hero has nobody with him (bosssolo.c), and only then */
static void CheckSoloBosses(void)
{
    CHAR *pFriend = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, 1);
    const int nOldLevel = s_pHero->nLevel;
    int nBosses = 0, nWalk = 0, nStrike = 0;

    CHECK(pFriend != NULL);
    if (pFriend == NULL)
        return;
    Place(pFriend, s_nX, s_nY);
    pFriend->nState = CHAR_STATE_EVENT; /* out of the way */
    CHECK_EQ(PARTY_GetSize(), 1);
    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        int nMove, nAttack, nLife;

        if (p == NULL)
            continue;
        s_pHero->nLevel = MATH_Max(1, p->nLevel - 5);
        CHAR_ResetAttrUpdatedAll(p);
        Place(p, s_nX + 24, s_nY);
        nMove = CHAR_GetAttr(p, CHAR_ATTR_MOVE_SPEED);
        nAttack = CHAR_GetAttr(p, CHAR_ATTR_ATTACK_FRAME);
        nLife = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
        /* somebody joins in the middle of the fight, and leaves */
        CHECK(PARTY_Include(pFriend));
        if (MASTERMODE_IsBoss(p)) {
            const int nPartyMove = CHAR_GetAttr(p, CHAR_ATTR_MOVE_SPEED);
            const int nPartyAttack = CHAR_GetAttr(p, CHAR_ATTR_ATTACK_FRAME);

            nBosses++;
            nWalk += nPartyMove > nMove;
            nStrike += nPartyAttack < nAttack;
            CHECK_EQ(nMove, MATH_Min(nPartyMove, BOSSSOLO_MOVE_MAX));
            CHECK_EQ(nAttack, MATH_Max(nPartyAttack, BOSSSOLO_ATTACK_MIN));
            CHECK_EQ(nPartyAttack, MONDATABASE_GET(nID)->nAttr5D);
        } else {
            CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MOVE_SPEED), nMove);
            CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_ATTACK_FRAME), nAttack);
        }
        CHECK(PARTY_Exclude(pFriend, 1));
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MOVE_SPEED), nMove);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_ATTACK_FRAME), nAttack);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MAX_HP), nLife);
        RemoveMonsters();
    }
    printf("alone, %d of %d bosses walk slower and %d strike slower\n", nWalk, nBosses, nStrike);
    CHECK(nWalk > 100 && nStrike > 50 && nStrike < nBosses);

    /* Yirzuch, who strikes every 10 frames, in both modes: with somebody he catches up in Master Mode */
    s_pHero->nControl = CHAR_CONTROL_EVENT;
    for (int i = 0; i < 4; i++) {
        const int bAlone = i & 1;
        CHAR *p;
        int nGain;

        MASTERMODE_Set(i > 1);
        if (!bAlone)
            CHECK(PARTY_Include(pFriend));
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 104);
        CHECK(p != NULL);
        if (p == NULL)
            break;
        s_pHero->nLevel = p->nLevel - 5;
        CHAR_ResetAttrUpdatedAll(p);
        nGain = GetChaseGain(p);
        CHECK(bAlone ? nGain < -75 : i > 1 ? nGain > 0 : nGain == 0);
        CHECK_EQ(GetBlowGap(p), bAlone ? BOSSSOLO_ATTACK_MIN : 10);
        RemoveMonsters();
        if (!bAlone)
            CHECK(PARTY_Exclude(pFriend, 1));
    }
    MASTERMODE_Initialize();
    CHARSYSTEM_Remove(pFriend);
    s_pHero->nLevel = nOldLevel;
    CHAR_ResetAttrUpdatedAll(s_pHero);
    ProtectHero();
}

/* Normal Mode: a boss announces usual blows, never one that burns, poisons or stuns, and they can be parried */
static void CheckNormalParry(void)
{
    CHAR *pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 158); /* has no skill */
    int nParried = 0, nLast = 0, nFrames = 0, nOpen = 0, nStates = 0;

    MASTERMODE_Set(0);
    CHECK(pBoss != NULL && BOSSPARRY_CanWarn(pBoss) && !BOSSPARRY_HasStunSkill(pBoss));
    s_pHero->nControl = CHAR_CONTROL_EVENT;
    s_pHero->nLevel = pBoss->nLevel;
    Place(s_pHero, s_nX, s_nY);
    Place(pBoss, s_nX + 24, s_nY);
    HATESYSTEM_Add(pBoss, s_pHero, 1000000);
    CHAR_SetTarget(pBoss, s_pHero);
    CHAR_RemoveBuffAll(s_pHero);
    CHAR_RemoveStateAll(s_pHero);
    g_nGlobalCoolTimeCount += 1000;
    for (int k = 0; k < 24; k++) { /* every other one lands */
        CHECK(WaitForWarning(pBoss, BOSSBLOW_STUN));
        if (k % 2 != 0) {
            CHECK(WaitForBlow(pBoss, &nOpen) < 60);
            nStates += nOpen || s_pHero->pBuffList != NULL || s_pHero->nStateMask != 0;
            continue;
        }
        CHECK_EQ(BOSSPARRY_Press(), 1);
        nParried++;
        CHECK_EQ(BOSSPARRY_GetDamage(pBoss, 1000), 1500);
        CHECK_EQ(BOSSPARRY_TakeCounter(s_pHero, pBoss), 1);
    }
    CHECK_EQ(nStates, 0);
    CHECK_EQ(nParried, 12);
    /* how often */
    for (int f = 0, n = 0; n < 30 && f < 30000; f++) {
        const BOSSPARRY *q = BOSSPARRY_Get(pBoss);
        const int bNow = q != NULL && q->bWarns;

        CHECK(!bNow || q->nBlow == BOSSBLOW_STUN);
        n += bNow && !nLast;
        nLast = bNow;
        nFrames = f / (n > 0 ? n : 1);
        ProtectHero();
        g_nGlobalCoolTimeCount++;
        Tick();
    }
    printf("Normal Mode: a blow to parry every %d frames\n", nFrames);
    CHECK(nFrames > 200 && nFrames < 420);
    RemoveMonsters();
    MASTERMODE_Initialize();
    ProtectHero();
}

/* 1: an effect has been played since the last call */
static int WasSoundPlayed(void)
{
    const int bPlayed = jGetCurrentPlaying(0) != -1;

    jStopAll(0);
    return bPlayed;
}

/* A burning monster is heard once, not at every tick (Firestorm). */
static void CheckBurnSound(void)
{
    const int nOldVolume = APPINFO_SetVolume(1);
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 163); /* does not die of it */
    int nTicks = 0, nSounds = 0, nProgress = 0;

    IMGSYS_LoadTitleImg(); /* the progress bar */
    SOUNDSYSTEM_Create(&nProgress);
    IMGSYS_UnLoadTitleImg();
    Place(pMonster, s_nX, s_nY);
    CHECK(CHAR_CreateBuff(s_pHero, pMonster, 0x08, 0x18 << 16 | 1));
    WasSoundPlayed();
    for (int i = 0; i < 160; i++) {
        BUFF *pBuff = CHAR_FindBuff(pMonster, 0x08);
        const int nLife = pMonster->nLife;

        g_nGlobalFrame++;
        if (pBuff != NULL && pBuff->nFrame++ % 30 == 0) {
            CHAR_ApplyDot(pMonster, pBuff);
        }
        nTicks += pMonster->nLife < nLife;
        nSounds += WasSoundPlayed();
    }
    CHECK(nTicks >= 5);
    CHECK_EQ(nSounds, 1);
    g_nGlobalFrame += 60; /* it has stopped burning: the next one is heard */
    CHAR_AddDamage(s_pHero, pMonster, 1, CHAR_HIT_TICK, 0);
    CHECK(WasSoundPlayed());
    CHARSYSTEM_Remove(pMonster);
    APPINFO_SetVolume(nOldVolume);
}

static void CheckBossPity(void)
{
    int nBosses = 0, nByCount = 0, nByLuck = 0;
    uint8_t aSave[1024];
    int nSize;

    MASTERMODE_Initialize();
    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *p;
        int nSince = 0;

        if (MONDATABASE_GET(nID)->nFlags < 1 || MONDATABASE_GET(nID)->nFlags > 3)
            continue;
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        Place(p, s_nX, s_nY);
        if (!ITEMSYSTEM_HasFixedEquip(nID)) {
            CHECK(ITEMSYSTEM_MakeFixedEquip(nID) == NULL);
            CHARSYSTEM_Remove(p);
            continue;
        }
        nBosses++;
        for (int i = 0; i < 60; i++) {
            int bOwn = 0;

            CHARSYSTEM_DropItem(p);
            nSince++;
            for (int k = 0; k < MAPITEMSYSTEM_POOL_SIZE; k++) {
                const ITEM *pItem = MAPITEMSYSTEM_pPool[k].pItem;

                if (pItem == NULL || !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP))
                    continue;
                for (int d = 0; d < MONSTERDROPBASE_nRecordCount; d++)
                    bOwn |= MONSTERDROPBASE_GET(d)->nMonsterID == nID &&
                            MONSTERDROPBASE_GET(d)->nItemID == ITEM_GetID(pItem);
            }
            MAPITEMSYSTEM_Unload();
            CHECK(nSince < BOSSPITY_KILLS || bOwn);
            CHECK_EQ(BOSSPITY_GetCount(nID), nSince % BOSSPITY_KILLS); /* luck does not touch it */
            if (nSince == BOSSPITY_KILLS) {
                nByCount++;
                nSince = 0;
            } else {
                nByLuck += bOwn;
            }
        }
        CHARSYSTEM_Remove(p);
    }
    printf("%d bosses have epic things: %d by luck, %d by count\n", nBosses, nByLuck, nByCount);
    CHECK_EQ(nBosses, 35);
    CHECK(nByCount > 0 && nByLuck > 0);

    /* in the save file */
    MASTERMODE_Initialize();
    nSize = MASTERMODE_Save(aSave);
    CHECK(!MASTERMODE_IsOnInSave(aSave, nSize));
    MASTERMODE_Set(1);
    for (int i = 0; i < 4; i++)
        CHECK(!BOSSPITY_Count(273));
    CHECK(!BOSSPITY_Count(305));
    nSize = MASTERMODE_Save(aSave);
    CHECK(MASTERMODE_IsOnInSave(aSave, nSize) && !MASTERMODE_IsOnInSave(aSave, 0));
    MASTERMODE_Load(aSave, 0); /* a file of an older version */
    CHECK(!MASTERMODE_IsOn() && BOSSPITY_GetCount(273) == 0);
    MASTERMODE_Load(aSave, nSize);
    CHECK(MASTERMODE_IsOn() && BOSSPITY_GetCount(273) == 4 && BOSSPITY_GetCount(305) == 1);
    CHECK(!BOSSPITY_Count(273) && BOSSPITY_GetCount(273) == 5);
    MASTERMODE_Load(aSave, nSize - 1); /* cut */
    CHECK(BOSSPITY_GetCount(273) == 4 && BOSSPITY_GetCount(305) == 0);
    MASTERMODE_Initialize();
}

/* Strong monsters: how many of nTimes, each alone on the map, or how many at once (bStay) */
static int CountStrong(int nTimes, int bStay)
{
    GENSLOT Slot = {0};
    int nStrong = 0;

    Slot.nID = 3;
    while (MONDATABASE_GET(Slot.nID)->nFlags != 0 || MONDATABASE_GET(Slot.nID)->nLevel < 10)
        Slot.nID++;
    Slot.nFlags = GENSLOT_TYPE_MONSTER;
    RemoveMonsters();
    MATH_SetRandom(1);
    for (int i = 0; i < nTimes; i++) {
        CHAR *p = GENSYSTEM_ProduceMonster(&Slot);

        CHECK(p != NULL);
        if (p == NULL)
            break;
        if (p->nTownFlags & CHAR_TOWNFLAG_HARD)
            nStrong++;
        if (!bStay || !(p->nTownFlags & CHAR_TOWNFLAG_HARD))
            CHARSYSTEM_Remove(p);
    }
    RemoveMonsters();
    return nStrong;
}

static void CheckStrongMonsters(void)
{
    int anStrong[2], anAtOnce[2];

    for (int bMaster = 0; bMaster < 2; bMaster++) {
        MASTERMODE_Set(bMaster);
        anStrong[bMaster] = CountStrong(10000, 0);
        anAtOnce[bMaster] = CountStrong(2000, 1);
    }
    MASTERMODE_Initialize();
    printf("strong of 10000: %d %d, at once: %d %d\n", anStrong[0], anStrong[1], anAtOnce[0], anAtOnce[1]);
    /* 2 and 5 in 100, less the guests */
    CHECK(anStrong[0] > 130 && anStrong[0] < 250);
    CHECK(anStrong[1] > 380 && anStrong[1] < 600);
    CHECK_EQ(anAtOnce[0], 1);
    CHECK_EQ(anAtOnce[1], 2);
}

/* What the kill that has to drop something drops, as text without the number of the item; "" if nothing */
static void KillDue(CHAR *p, int64_t nRandom, char *szText, size_t nSize)
{
    const int bEpic = ITEMSYSTEM_HasFixedEquip(p->nID);
    int nFound = 0;

    szText[0] = 0;
    CHECK(BOSSPITY_IsDue(p));
    MATH_SetRandom(nRandom);
    CHARSYSTEM_DropItem(p);
    for (int k = 0; k < MAPITEMSYSTEM_POOL_SIZE; k++) {
        const ITEM *pItem = MAPITEMSYSTEM_pPool[k].pItem;
        int bOwn = 0, n;

        if (pItem == NULL || !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP))
            continue;
        for (int d = 0; d < MONSTERDROPBASE_nRecordCount; d++)
            bOwn |= MONSTERDROPBASE_GET(d)->nMonsterID == p->nID && MONSTERDROPBASE_GET(d)->nItemID == ITEM_GetID(pItem);
        if (bEpic ? !bOwn : !ITEMSYSTEM_IsShopGear(ITEM_GetID(pItem)))
            continue;
        nFound++;
        n = snprintf(szText, nSize, "%d %d %d %d %d", pItem->nInfo, (int)pItem->nValue, pItem->nMagicRate,
                     pItem->nSocket, pItem->nEnchant);
        for (const ITEMOPT *pOpt = pItem->pOption; pOpt != NULL; pOpt = pOpt->pNext)
            n += snprintf(szText + n, nSize - (size_t)n, ", %d %d %d", ITEMOPT_GetID(pOpt),
                          ITEMOPT_GetKind(pOpt), pOpt->nValue);
    }
    CHECK_EQ(nFound, 1); /* nothing of the kind by luck, which loading would change */
    MAPITEMSYSTEM_Unload();
}

/* Who saves before the last kill, and loads after it, gets the same thing again. */
static void CheckPityDropIsFixed(void)
{
    const int64_t nOldTime = GAMEINFO_nCreateTime;
    int nBosses = 0, nOther = 0, nNext = 0;

    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        char szFirst[256], szText[256];
        uint8_t aSave[1024], aGiven[256];
        CHAR *p;
        int nSize;

        if (MONDATABASE_GET(nID)->nFlags < 1 || MONDATABASE_GET(nID)->nFlags > 3)
            continue;
        nBosses++;
        GAMEINFO_nCreateTime = 1234567890123;
        MASTERMODE_Initialize();
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        Place(p, s_nX, s_nY);
        for (int i = 0; i < BOSSPITY_KILLS - 1; i++)
            CHECK(!BOSSPITY_Count(nID));
        nSize = MASTERMODE_Save(aSave);
        KillDue(p, 1, szFirst, sizeof szFirst);
        for (int i = 0; i < 12; i++) { /* a save of an older version: without the second block */
            MASTERMODE_Load(aSave, nSize);
            BOSSPITY_Load(NULL);
            if (i & 1)
                CHECK(!BOSSPITY_Count(nID == 273 ? 142 : 273)); /* another boss before */
            s_pHero->nLevel = i & 2 ? 98 : 5;
            KillDue(p, 1000 + 77 * i, szText, sizeof szText);
            CHECK(strcmp(szText, szFirst) == 0);
        }
        /* the next one is another, and as fixed; the number is in the save */
        for (int i = 0; i < BOSSPITY_KILLS - 1; i++)
            CHECK(!BOSSPITY_Count(nID));
        nSize = MASTERMODE_Save(aSave);
        BOSSPITY_Save(aGiven);
        KillDue(p, 5, szText, sizeof szText);
        nNext += strcmp(szText, szFirst) != 0;
        strcpy(szFirst, szText);
        MASTERMODE_Load(aSave, nSize);
        BOSSPITY_Load(aGiven);
        KillDue(p, 6, szText, sizeof szText);
        CHECK(strcmp(szText, szFirst) == 0);
        GAMEINFO_nCreateTime += 60000; /* another hero has other luck */
        MASTERMODE_Load(aSave, nSize);
        BOSSPITY_Load(aGiven);
        KillDue(p, 6, szText, sizeof szText);
        nOther += strcmp(szText, szFirst) != 0;
        CHARSYSTEM_Remove(p);
    }
    printf("fixed drops of %d bosses; the next one differs for %d, that of another hero for %d\n", nBosses, nNext, nOther);
    CHECK(nNext > nBosses * 9 / 10 && nOther > nBosses * 9 / 10);
    GAMEINFO_nCreateTime = nOldTime;
    MASTERMODE_Initialize();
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

/* Whoever of the party kills it, and also when the hero stands beside it: a kill of a boss
 * counts, also if it dropped its best by itself. */
static void CheckWhoKills(void)
{
    CHAR *pMercenary = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, 1);
    int nKills = 0, nNone = 0;

    CHECK(pMercenary != NULL && MERCENARYSYSTEM_AddCharacter(pMercenary));
    if (pMercenary == NULL)
        return;
    pMercenary->nTeam = CHAR_TEAM_PARTY;
    CHAR_SetSituation(pMercenary, CHAR_STATE_NORMAL);
    PARTY_AddMember(1, pMercenary);
    pMercenary->nLevel = 98;
    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *p;
        int f, nCount;

        if (MONDATABASE_GET(nID)->nFlags < 1 || MONDATABASE_GET(nID)->nFlags > 3)
            continue;
        MASTERMODE_Initialize();
        CHECK(!BOSSPITY_Count(nID) && !BOSSPITY_Count(nID));
        p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
        ProtectHero();
        s_pHero->nControl = 0;
        s_pHero->pTarget = NULL;
        CHAR_StartAction(s_pHero, CHAR_FindAction(s_pHero, 0));
        Place(s_pHero, s_nX, s_nY);
        Place(pMercenary, s_nX + 24, s_nY);
        Place(p, s_nX + 48, s_nY);
        pMercenary->nControl = CHAR_CONTROL_AI;
        for (f = 0; f < 1500 && p->nState == CHAR_STATE_NORMAL; f++) {
            ProtectHero();
            pMercenary->nLife = 100000;
            pMercenary->nState = CHAR_STATE_NORMAL;
            if (p->nLife > 1)
                p->nLife = 1;
            if (CHAR_IsCurrentActionStand(pMercenary)) {
                CHAR_SetTarget(pMercenary, p);
                CHAR_StartAction(pMercenary, pMercenary->pDefaultAttack);
            }
            Tick();
        }
        CHECK(f < 1500);
        for (f = 0; f < 60; f++)
            Tick();
        nCount = BOSSPITY_GetCount(nID);
        if (MONDATABASE_GET(nID)->nDrawFlags & MONSTER_NO_DROP) {
            CHECK_EQ(nCount, 2);
            nNone++;
        } else {
            CHECK_EQ(nCount, 3);
            nKills++;
        }
        RemoveMonsters();
        MAPITEMSYSTEM_Unload();
    }
    printf("bosses killed by a mercenary: %d counted, %d never drop\n", nKills, nNone);
    CHECK_EQ(nKills, 125);
    CHECK_EQ(nNone, 13);
    MASTERMODE_Initialize();
    CHECK(PARTY_Exclude(pMercenary, 1));
    CHARSYSTEM_Free(pMercenary);
}

/* Kills that were not saved are still there after loading, but not in another game. */
static void CheckUnsavedKills(void)
{
    uint8_t aSave[1024];
    int nSize;

    GAMEINFO_nActiveSlot = 3;
    GAMEINFO_nCreateTime = 1234567890123;
    MASTERMODE_Initialize();
    CHECK(!BOSSPITY_Count(273) && !BOSSPITY_Count(273));
    BOSSPITY_OnSave();
    nSize = MASTERMODE_Save(aSave); /* 273: 2 */
    CHECK(!BOSSPITY_Count(273) && !BOSSPITY_Count(142));
    MASTERMODE_Load(aSave, nSize);
    CHECK(BOSSPITY_GetCount(273) == 2 && BOSSPITY_GetCount(142) == 0);
    BOSSPITY_Restore();
    CHECK(BOSSPITY_GetCount(273) == 3 && BOSSPITY_GetCount(142) == 1);
    CHECK(!BOSSPITY_Count(273)); /* and on from there */
    CHECK(!BOSSPITY_Count(142));
    MASTERMODE_Load(aSave, nSize);
    BOSSPITY_Restore();
    CHECK(BOSSPITY_GetCount(273) == 4 && BOSSPITY_GetCount(142) == 2);
    GAMEINFO_nCreateTime++; /* a new game in the slot */
    MASTERMODE_Load(aSave, nSize);
    BOSSPITY_Restore();
    CHECK(BOSSPITY_GetCount(273) == 2 && BOSSPITY_GetCount(142) == 0);
    GAMEINFO_nCreateTime--;
    while (BOSSPITY_GetCount(273) < BOSSPITY_KILLS - 1)
        CHECK(!BOSSPITY_Count(273));
    CHECK(BOSSPITY_Count(273));
    BOSSPITY_OnSave();
    nSize = MASTERMODE_Save(aSave);
    MASTERMODE_Load(aSave, nSize);
    BOSSPITY_Restore();
    CHECK(BOSSPITY_GetCount(273) == 0 && BOSSPITY_GetCount(142) == 0);
    MASTERMODE_Initialize();
}

static void CheckMonster(int nID, int nLevel, int nLife, int nDamage)
{
    const MONDATABASE_Record *p = MONDATABASE_GET(nID);

    CHECK_EQ(p->nLevel, nLevel);
    CHECK_EQ(p->nAttr1E, nLife);
    CHECK_EQ(p->nAttr04, nDamage);
}

/* The bosses from level 59 to 97 are moved up to 70 to 120, nothing else is. */
static void CheckRescale(void)
{
    static const int aLevel[][2] = {{58, 58}, {59, 70}, {65, 78}, {80, 97}, {81, 98}, {97, 120}, {98, 98}, {107, 107}};
    int nRaised = 0, nTop = 0;
    CHAR *p;

    for (int i = 0; i < 8; i++)
        CHECK_EQ(BOSSRESCALE_GetLevel(aLevel[i][0]), aLevel[i][1]);
    for (int n = BOSSRESCALE_FIRST; n <= BOSSRESCALE_LAST; n++) {
        CHECK(BOSSRESCALE_GetLevel(n) > n && BOSSRESCALE_GetLevel(n) >= BOSSRESCALE_GetLevel(n - 1));
        CHECK(BOSSRESCALE_GetLife(n, 100000) <= 200000 && BOSSRESCALE_GetDamage(n, 100000) <= 180000);
        CHECK(BOSSRESCALE_GetLife(n, 100000) >= BOSSRESCALE_GetLife(MATH_Max(n - 1, BOSSRESCALE_FIRST), 100000) - 1800);
    }
    CHECK_EQ(BOSSRESCALE_GetLife(98, 1000), 1000);
    CHECK_EQ(BOSSRESCALE_GetLife(97, 1000), 2000);
    CHECK_EQ(BOSSRESCALE_GetDamage(97, 1000), 1800);

    for (int nTime = 0; nTime < 2; nTime++) { /* reading the tables again gives the same */
        CheckMonster(454, 78, 53147, 2573);   /* Wild Wolf */
        CheckMonster(290, 70, 125036, 2068);  /* White Head Goblin, 59 */
        CheckMonster(489, 97, 74523, 3340);   /* Frost Werewolf, 80 */
        CheckMonster(344, 120, 306826, 4098); /* Elven Kings Soul, 97 */
        CheckMonster(349, 99, 267255, 4926);  /* Alexander is not among them */
        CheckMonster(526, 107, 781515, 13927);
        CheckMonster(543, 97, 14438, 2013); /* no boss */
        if (nTime == 0)
            CHECK(EXCELDATA_Create()); /* the actions still point into the first ones */
    }
    for (int i = 0; i < MONDATABASE_nRecordCount; i++) {
        const MONDATABASE_Record *pData = MONDATABASE_GET(i);

        nRaised += pData->nFlags != 0 && pData->nLevel > 107;
        nTop = MATH_Max(nTop, pData->nLevel);
    }
    printf("%d bosses are above level 107, the highest is %d\n", nRaised, nTop);
    CHECK(nRaised > 10);
    CHECK_EQ(nTop, 120);

    p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 344);
    CHECK(p != NULL);
    if (p != NULL) {
        int nEmpty = 0;

        CHECK_EQ(p->nLevel, 120);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MAX_HP), 306826);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_DAMAGE), 4098);
        for (int i = 0; i < 1000; i++) {
            ITEM *pItem = ITEMSYSTEM_MakeEquip(p->nLevel, -1, 0);

            if (pItem == NULL)
                nEmpty++;
            else
                ITEMPOOL_Free(pItem);
        }
        printf("equipment from level 120: %d of 1000 draws find nothing\n", nEmpty);
        CHECK(nEmpty < 200);
    }
    RemoveMonsters();
}

/* Up to level 120, also from 105, which was the last */
static void CheckLevels(void)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(790);
    const int nLevel = s_pHero->nLevel;
    int nPoint, nSkill;

    s_pHero->nLevel = 1;
    CHAR_SetLevel(s_pHero, 105);
    s_pHero->nExperience = 0;
    nPoint = s_pHero->nStatusPoint;
    nSkill = s_pHero->nSkillPoint;
    CHAR_AddExperience(s_pHero, CHAR_GetNextExperience(s_pHero) - 1, 0);
    CHECK_EQ(s_pHero->nLevel, 105);
    CHAR_AddExperience(s_pHero, 1, 0);
    CHECK_EQ(s_pHero->nLevel, 106);
    CHECK_EQ(s_pHero->nExperience, 0);
    CHAR_AddExperience(s_pHero, 200000000, 0);
    CHECK_EQ(s_pHero->nLevel, CHAR_LEVEL_MAX);
    CHECK_EQ(s_pHero->nLevel, 120);
    CHECK_EQ(s_pHero->nExperience, 0);
    CHECK_EQ(s_pHero->nStatusPoint - nPoint, 15 * 3);
    CHECK_EQ(s_pHero->nSkillPoint - nSkill, 15);
    CHAR_AddExperience(s_pHero, 1000000, 0);
    CHECK_EQ(s_pHero->nExperience, 0);
    CHECK(pItem != NULL);
    if (pItem != NULL) { /* equipment too */
        ITEM_SetItemLevel(pItem, 118);
        CHECK_EQ(ITEM_GetEquipLevel(pItem), 118);
        ITEM_SetItemLevel(pItem, 125);
        CHECK_EQ(ITEM_GetEquipLevel(pItem), 120);
        ITEMPOOL_Free(pItem);
    }
    s_pHero->nLevel = (uint8_t)nLevel;
    CHAR_ResetAttrUpdatedAll(s_pHero);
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
        CHAR_FOR_EACH (p) { /* nobody starts inside a wall */
            CHECK(p->nType != CHAR_TYPE_MONSTER || CHAR_IsFixed(p) || !MAP_IsBlockingByPixel(p->nX, p->nY));
        }
        for (int i = 0; i < 12; i++)
            CHARSYSTEM_Process();
    }
    printf("%d maps have monsters\n", nMaps);
    CHECK(nMaps > 100);
}

/* ---- out of reach (char/evade.c) ----------------------------------------------------- */

/* A monster and the hero, who stands where it finds no way to; coordinates in cells */
static CHAR *PlaceApart(int nMap, int nID, int nCX, int nCY, int nHeroCX, int nHeroCY)
{
    CHAR *p;

    RemoveMonsters();
    GENSYSTEM_Initialize();
    GAME_ChangeMap();
    MAP_Load(nMap, 1);
    CHECK_EQ(MAP_nID, nMap);
    GENSYSTEM_Initialize();
    p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
    CHECK(p != NULL);
    if (p == NULL)
        return NULL;
    p->nTeam = CHAR_TEAM_ENEMY;
    s_pHero->nLevel = p->nLevel;
    CHAR_ResetAttrUpdatedAll(p);
    p->nLife = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
    Place(p, nCX * 16 + 8, nCY * 16 + 8);
    ProtectHero();
    Place(s_pHero, nHeroCX * 16 + 8, nHeroCY * 16 + 8);
    s_pHero->nControl = CHAR_CONTROL_EVENT; /* does nothing by itself */
    MAP_SetFocus(s_pHero->nX, s_pHero->nY);
    CHECK(!CHAR_SearchPathAsTarget(p, s_pHero, CHAR_GetActDistance(p, p->pDefaultAttack)));
    return p;
}

#define BOW_REACH 12

static void CheckEvade(int bMaster)
{
    const int nHomeX = 11, nHomeY = 19; /* Hanun Forest 3, below the rocks */
    CHAR *p;
    int nHits = 0, nX, nY, bMoved = 0;

    /* hit once a second for 20 seconds: soon it is too far away for that */
    MASTERMODE_Set(bMaster);
    MATH_SetRandom(1);
    p = PlaceApart(170, 187, nHomeX, nHomeY, 10, 24);
    if (p == NULL)
        return;
    for (int f = 0; f < 300; f++) {
        ProtectHero();
        if (f % 15 == 0 && CHAR_GetDistance(p, s_pHero) <= BOW_REACH) {
            CHAR_AddDamage(s_pHero, p, 1, CHAR_HIT_NORMAL, 0);
            nHits++;
        }
        Tick();
        CHECK(MATH_Abs(p->nX - nHomeX * 16 - 8) <= EVADE_LEASH * 8 && MATH_Abs(p->nY - nHomeY * 16 - 8) <= EVADE_LEASH * 8);
    }
    printf("out of reach, master %d: hit %d times of 20, then %d steps away\n", bMaster, nHits, CHAR_GetDistance(p, s_pHero));
    CHECK(nHits >= 1 && nHits <= 5);
    CHECK(CHAR_GetDistance(p, s_pHero) > BOW_REACH);

    /* left alone it calms down */
    s_pHero->nState = CHAR_STATE_EVENT;
    for (int f = 0; f < 2 * EVADE_FRAMES; f++)
        Tick();
    CHECK(!EVADE_IsHurt(p) && !(p->nFlags & CHAR_FLAG_COMBAT));

    /* a blow of somebody beside it: it fights */
    ProtectHero();
    Place(s_pHero, p->nX, p->nY);
    CHAR_AddDamage(s_pHero, p, 1, CHAR_HIT_NORMAL, 0);
    for (int f = 0; f < 60 && p->pAction != p->pDefaultAttack; f++)
        Tick();
    CHECK(p->pAction == p->pDefaultAttack);

    /* seen, but not hit: it does not stand still either */
    p = PlaceApart(170, 187, nHomeX, nHomeY, 10, 24);
    if (p == NULL)
        return;
    nX = p->nX;
    nY = p->nY;
    HATESYSTEM_Add(p, s_pHero, 1000);
    for (int f = 0; f < 450 && !bMoved; f++) {
        ProtectHero();
        Tick();
        bMoved = p->nX != nX || p->nY != nY;
    }
    CHECK(bMoved);
    MASTERMODE_Set(0);
}

#define PICTURE_MAX (640 * 400)

/* p alone on black, its feet near the lower edge */
static void DrawAlone(CHAR *p, uint16_t *pPicture)
{
    CHECK(GRP_nDisplayW * GRP_nDisplayH <= PICTURE_MAX);
    GRPX_Start();
    GRP_nColor = 0;
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    CHAR_Draw(p, GRP_nDisplayW / 2, GRP_nDisplayH - 24);
    for (int y = 0; y < GRP_nDisplayH; y++) {
        const uint8_t *pLine = (const uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (GRP_nDisplayBY + y);

        memcpy(pPicture + y * GRP_nDisplayW, pLine + 2 * GRP_nDisplayBX, (size_t)GRP_nDisplayW * 2);
    }
    GRPX_End();
}

/* What an enemy has above its head that a neutral one has not: 0 nothing. bFree: no part of the
 * character is there */
static int FindEye(CHAR *p, UTILRECT *pRect, int *pbFree)
{
    static uint16_t s_aWith[PICTURE_MAX], s_aWithout[PICTURE_MAX];
    const int nTeam = p->nTeam;
    int nCount = 0, nBX = PICTURE_MAX, nBY = PICTURE_MAX, nEX = -1, nEY = -1;

    p->bHit = 0; /* no flash */
    DrawAlone(p, s_aWith);
    p->nTeam = CHAR_TEAM_NEUTRAL;
    DrawAlone(p, s_aWithout);
    p->nTeam = (uint8_t)nTeam;
    for (int i = 0; i < GRP_nDisplayW * GRP_nDisplayH; i++) {
        if (s_aWith[i] != s_aWithout[i]) {
            nCount++;
            nBX = MATH_Min(nBX, i % GRP_nDisplayW);
            nEX = MATH_Max(nEX, i % GRP_nDisplayW);
            nBY = MATH_Min(nBY, i / GRP_nDisplayW);
            nEY = MATH_Max(nEY, i / GRP_nDisplayW);
        }
    }
    UTIL_SetRect(pRect, nBX, nBY, nEX - nBX + 1, nEY - nBY + 1);
    *pbFree = 1;
    for (int y = nBY; y <= nEY; y++) {
        for (int x = nBX; x <= nEX; x++)
            *pbFree &= s_aWithout[y * GRP_nDisplayW + x] == 0;
    }
    return nCount;
}

/* The eye is above the middle of every boss, free of it, and never changes. */
static void CheckEye(void)
{
    int nBosses = 0;

    for (int nID = 3; nID < MONDATABASE_nRecordCount; nID++) {
        CHAR *p;

        if (MONDATABASE_GET(nID)->nFlags < 1 || MONDATABASE_GET(nID)->nFlags > 3 ||
            (p = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID)) == NULL)
            continue;
        Place(p, s_nX, s_nY);
        p->nTeam = CHAR_TEAM_ENEMY;
        nBosses++;
        {
            UTILRECT rect;
            int bFree;

            CHECK_EQ(FindEye(p, &rect, &bFree), 0); /* closed */
        }
        CHAR_SetTarget(p, s_pHero);
        TRUESIGHT_OnHide(p, s_pHero);
        for (int f = 0; f < TRUESIGHT_ESCAPE; f++)
            TRUESIGHT_Process(p);
        CHECK(TRUESIGHT_IsOn(p));
        CHAR_SetActionID(p, ACT_STAND, NULL);
        for (int nDirection = 0; nDirection < 4; nDirection++) {
            UTILRECT first;
            int bFree;

            CHAR_SetDirection(p, nDirection);
            g_nGlobalFrame = 0;
            CHECK(FindEye(p, &first, &bFree) >= 40);
            CHECK_EQ(first.nX + first.nW / 2, GRP_nDisplayW / 2);
            if (!bFree || first.nY < 0)
                fprintf(stderr, "the eye touches monster %d, direction %d\n", nID, nDirection);
            CHECK(bFree);
            for (; nID == 88 && g_nGlobalFrame < 60; g_nGlobalFrame++) {
                static uint16_t s_aFirst[PICTURE_MAX], s_aNow[PICTURE_MAX];

                DrawAlone(p, g_nGlobalFrame == 0 ? s_aFirst : s_aNow);
                CHECK(g_nGlobalFrame == 0 || memcmp(s_aFirst, s_aNow, (size_t)(GRP_nDisplayW * GRP_nDisplayH) * 2) == 0);
            }
        }
        CHARSYSTEM_Remove(p);
    }
    CHECK(nBosses > 130);
}

static void HideHero(CHAR *p)
{
    HATESYSTEM_Initialize();
    CHAR_SetTarget(p, NULL);
    CHAR_StopCombat(p);
    HATESYSTEM_Add(p, s_pHero, 1000);
    CHAR_SetTarget(p, s_pHero);
    CHAR_ProcessActionDirect(s_pHero, s_pHero, s_pHero->nX, s_pHero->nY, ACT_WHIST, 1);
    CHECK(s_pHero->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN));
    CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN); /* and once more without its end */
    CHECK(CHAR_SetCharState(s_pHero, s_pHero, CHARSTATE_HIDDEN, 20000));
}

/* Does p lose or keep sight of the hidden hero? */
static void CheckSees(CHAR *p, int bSees)
{
    CHAR *apTarget[4];
    UTILRECT rect;
    int bFree;

    CHECK_EQ(p->pTarget == s_pHero, bSees);
    CHECK_EQ(HATESYSTEM_GetMaxHateSlot(p) >= 0, bSees);
    CHECK_EQ(CHAR_LookAroundEnemy(p) == s_pHero, bSees);
    CHECK_EQ(CHAR_MakeTargetList(p, NULL, p->nX, p->nY, ACT_TARGET_AREA, 64, apTarget, 4), bSees);
    CHECK_EQ(FindEye(p, &rect, &bFree) > 0, bSees);
}

/* One frame. 1: p strikes at the hero */
static int TickBlow(CHAR *p)
{
    ProtectHero();
    Tick();
    return p->pAction == p->pDefaultAttack && p->pTarget == s_pHero;
}

/* Frames until the eye of p is open, or closed */
static int WaitEye(CHAR *p, int bOpen, int *pnBlows)
{
    int f = 0;

    for (; f < 1000 && TRUESIGHT_IsOn(p) != bOpen; f++) {
        const int nBlow = TickBlow(p);

        *pnBlows += TRUESIGHT_IsOn(p) != bOpen && nBlow; /* at once when it opens */
    }
    return f;
}

/* Whist hides from all monsters, but from bosses only for a short time, and then not again for a while */
static void CheckTrueSight(void)
{
    for (int nRank = 0; nRank <= 3; nRank++) {
        CHAR *p;
        int nBlows = 0, f;

        MASTERMODE_Set(nRank & 1);
        ProtectHero();
        p = ProduceRank(nRank, 20);
        CHECK(p != NULL);
        if (p == NULL)
            return;
        Place(p, s_nX, s_nY);
        Place(s_pHero, s_nX + 32, s_nY);
        s_pHero->nControl = CHAR_CONTROL_EVENT; /* does nothing by itself */
        CHECK(CHAR_LookAroundEnemy(p) == s_pHero);

        /* a fight without Whist: the eye never opens */
        for (f = 0; f < 2 * TRUESIGHT_ESCAPE; f++) {
            nBlows += TickBlow(p);
            CHECK(!TRUESIGHT_IsOn(p));
        }
        CHECK(nBlows > 0);

        /* hidden in the middle of a fight: lost */
        HideHero(p);
        CheckSees(p, 0);
        nBlows = 0;
        if (nRank == 0) { /* for as long as it lasts */
            for (f = 0; f < 2 * (TRUESIGHT_ESCAPE + TRUESIGHT_OPEN); f++)
                nBlows += TickBlow(p);
            CHECK_EQ(nBlows, 0);
            CheckSees(p, 0);
        } else {
            const int nX = s_pHero->nX;
            UTILRECT rect;
            int bFree;

            CHECK_EQ(WaitEye(p, 1, &nBlows), TRUESIGHT_ESCAPE);
            CHECK_EQ(nBlows, 0);
            CHECK(p->nX == s_nX && p->nY == s_nY); /* it has not walked away meanwhile */
            CHECK(CHAR_LookAroundEnemy(p) == s_pHero);
            s_pHero->nX = (int16_t)(p->nX + 8 * CHAR_GetAttr(p, CHAR_ATTR_SIGHT) + 100); /* not from any distance */
            CHECK(CHAR_LookAroundEnemy(p) == NULL);
            s_pHero->nX = (int16_t)nX;
            CHECK(p->pTarget == s_pHero); /* at once */
            for (f = 0; f < 60; f++)
                nBlows += TickBlow(p);
            CHECK(nBlows > 0);
            CheckSees(p, 1);

            /* to hide again is of no use, and does not make it longer */
            CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
            HideHero(p);
            CheckSees(p, 1);
            GAMESTATE_nState = 1;
            CHECK_EQ(FindEye(p, &rect, &bFree), 0); /* not in a scene */
            GAMESTATE_nState = 0;
            CHECK_EQ(WaitEye(p, 0, &nBlows), TRUESIGHT_OPEN - 60);

            /* it has closed: who is still hidden is lost, for the same time */
            CheckSees(p, 0);
            nBlows = 0;
            CHECK_EQ(WaitEye(p, 1, &nBlows), TRUESIGHT_ESCAPE);
            CHECK_EQ(nBlows, 0);

            /* it closes with nobody hidden, and stays closed until the next Whist */
            CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
            CHECK_EQ(WaitEye(p, 0, &nBlows), TRUESIGHT_OPEN);
            nBlows = 0;
            for (f = 0; f < 2 * TRUESIGHT_ESCAPE; f++) {
                nBlows += TickBlow(p);
                CHECK(!TRUESIGHT_IsOn(p));
            }
            CHECK(nBlows > 0);

            /* a few steps away, farther than it sees: found when the eye opens */
            for (int bShown = 0; bShown < 2; bShown++) { /* 1: hidden no more by then */
                Place(p, s_nX, s_nY);
                Place(s_pHero, s_nX + 32, s_nY);
                HideHero(p);
                CheckSees(p, 0);
                nBlows = 0;
                for (f = 0; f < TRUESIGHT_ESCAPE; f++) {
                    if (bShown && f == TRUESIGHT_ESCAPE - 5)
                        CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
                    CHECK(!TRUESIGHT_IsOn(p));
                    CHECK(p->pTarget == NULL || CHAR_GetAttr(p, CHAR_ATTR_SIGHT) >= 10);
                    Place(p, s_nX, s_nY);
                    Place(s_pHero, s_nX + 80, s_nY);
                    if (CHAR_GetAttr(p, CHAR_ATTR_SIGHT) < 10)
                        CHECK(CHAR_LookAroundEnemy(p) == NULL);
                    TickBlow(p);
                }
                CHECK(TRUESIGHT_IsOn(p));
                CHECK(p->pTarget == s_pHero);
                for (f = 0; f < 100; f++)
                    nBlows += TickBlow(p);
                CHECK(nBlows > 0);
                CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
                WaitEye(p, 0, &nBlows);
            }

            /* each has a time of its own */
            {
                CHAR *pOther = ProduceRank(nRank, 20);

                CHECK(pOther != NULL);
                if (pOther != NULL) {
                    Place(pOther, s_nX - 400, s_nY); /* far away, sees nothing of it */
                    HideHero(p);
                    for (f = 0; f < TRUESIGHT_ESCAPE; f++) {
                        TRUESIGHT_Process(p);
                        TRUESIGHT_Process(pOther);
                    }
                    CHECK(TRUESIGHT_IsOn(p));
                    CHECK(!TRUESIGHT_IsOn(pOther));
                    CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
                }
            }

            /* who comes hidden is seen as well after that time */
            RemoveMonsters();
            ProtectHero();
            CHECK(CHAR_SetCharState(s_pHero, s_pHero, CHARSTATE_HIDDEN, 20000));
            p = ProduceRank(nRank, 20);
            CHECK(p != NULL);
            if (p == NULL)
                return;
            Place(p, s_nX, s_nY);
            Place(s_pHero, s_nX + 32, s_nY);
            CHECK(!TRUESIGHT_IsOn(p));
            for (f = 0; f < TRUESIGHT_ESCAPE + 1; f++)
                TRUESIGHT_Process(p);
            CHECK(TRUESIGHT_IsOn(p));
            CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
        }
        CHAR_RemoveState(s_pHero, CHARSTATE_HIDDEN);
        s_pHero->nControl = CHAR_CONTROL_AI;
        RemoveMonsters();
    }
    MASTERMODE_Set(0);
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
    CheckEvade(0);
    CheckEvade(1);
    MATH_SetRandom(1);
    s_pHero->nControl = CHAR_CONTROL_AI;
    s_pHero->nLevel = 1;
    CHAR_ResetAttrUpdatedAll(s_pHero);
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
    CheckMasterMode();
    CheckBossParry();
    CheckStunSkills();
    CheckNormalParry();
    CheckSoloBosses();
    CheckStrongMonsters();
    CheckMasterDrops();
    CheckTrueSight();
    CheckEye();
    CheckBurnSound();
    CheckBossPity();
    CheckPityDropIsFixed();
    CheckLevels();
    CheckRescale();
    CheckBosses();
    CheckWhoKills();
    CheckUnsavedKills();
    MASTERMODE_Set(1);
    CheckBosses();
    MASTERMODE_Set(0);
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
