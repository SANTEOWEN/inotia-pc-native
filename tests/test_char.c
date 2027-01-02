/* test_char.c - characters (src/game/char) on the original tables and maps.
 *
 *   test_char --data RAW_DIR --save DIR --frames 60 --screenshot out.png
 *
 * RAW_DIR is the output of "assetx --raw". Makes a hero of every class and
 * compares his values with the formulas evaluated by hand, lets him walk into
 * walls and along paths on a real map, fights a monster, then draws the
 * heroes on the map. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/char/act.h"
#include "game/char/autoassist.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/herolook.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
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
#include "game/draw/map_draw.h"
#include "game/draw/imgsys.h"
#include "game/draw/mappalette.h"
#include "game/draw/objviewpool.h"
#include "game/event/tutorial.h"
#include "game/hud/instantmsg.h"
#include "game/item/acttrans.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/color.h"
#include "game/sys/key.h"
#include "game/sys/achievements.h"
#include "game/sys/math.h"
#include "game/sys/checktime.h"
#include "game/sys/memorytext.h"
#include "game/sys/notifier.h"
#include "game/sys/securevar.h"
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
static CHAR *s_apHero[CHAR_CLASS_COUNT];
static int   s_nMap = 20;
static int   s_nX, s_nY; /* where the tests start */
static int   s_nFrame;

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
    CS_fsRemove(ACHIEVEMENTS_FILE, 1); /* or the fairies of the last run are there */
    ACHIEVEMENTS_Load();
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
}

/* Level 1, from CHARCLASSBASE, STATUSBASE and the EXPRESSBASE formulas worked
 * out by hand; the weapon is the class's first equipment. */
static const struct {
    int aStat[CHAR_STAT_COUNT]; /* STR DEX VIT INT MEN */
    int nStartAct, nWeapon, nDefaultAttack;
    int nMaxHP;       /* 640 + 72 * level + 80 * VIT */
    int nDamage;      /* weapon + STR * a / 1000 + DEX / 2, a by weapon class */
    int nMagicDamage; /* weapon + INT + MEN; the warlock's: weapon + 6/10 of each */
    int nHit;         /* 4 * DEX + 4 * MEN */
    int nDefense;     /* VIT + shield 12 */
} s_aExpected[CHAR_CLASS_COUNT] = {
    { { 13, 9, 12, 9, 5 }, 20, 463, 5, 1672, 18, 19, 56, 24 },
    { { 9, 15, 11, 7, 5 }, 35, 462, 5, 1592, 16, 17, 80, 11 },
    { { 5, 7, 9, 15, 11 }, 50, 470, 10, 1432, 12, 24, 72, 9 },
    { { 11, 7, 9, 9, 15 }, 80, 465, 5, 1432, 17, 32, 88, -1 }, /* 30 in the game; not worked out */
    { { 7, 15, 10, 5, 11 }, 96, 471, 8, 1512, 19, 25, 104, 10 },
    { { 13, 11, 12, 5, 6 }, 65, 466, 5, 1672, 25, 21, 68, 12 },
};

static void MakeHeroes(void)
{
    /* The options of the first equipment are rolled. A first run with an empty
     * save folder has already drawn one number, a later one has not. */
    MATH_SetRandom(1);
    for (int i = 0; i < CHAR_CLASS_COUNT; i++) {
        CHAR *p = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, i);

        CHECK(p != NULL);
        if (p == NULL)
            continue;
        s_apHero[i] = p;
        for (int k = 0; k < CHAR_STAT_COUNT; k++)
            CHECK_EQ(CHAR_GetStat(p, k), s_aExpected[i].aStat[k]);
        CHECK(CHAR_FindAction(p, s_aExpected[i].nStartAct) != NULL);
        CHECK(p->pDefaultAttack != NULL && p->pDefaultAttack->nID == s_aExpected[i].nDefaultAttack);
        CHECK(p->pEquip[5] != NULL && ITEM_GetID(p->pEquip[5]) == s_aExpected[i].nWeapon);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MAX_HP), s_aExpected[i].nMaxHP);
        CHECK_EQ(p->nLife, s_aExpected[i].nMaxHP);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MAX_MP), 200);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_DAMAGE), s_aExpected[i].nDamage);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MAGIC_DAMAGE), s_aExpected[i].nMagicDamage);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_HIT), s_aExpected[i].nHit);
        CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_MOVE_SPEED), 8);
        if (s_aExpected[i].nDefense >= 0)
            CHECK_EQ(CHAR_GetAttr(p, CHAR_ATTR_DEFENSE), s_aExpected[i].nDefense);
    }
}

/* A place on a multiple of 8 near the middle of the map with free cells around it. */
static int FindPlace(CHAR *p, int *pnX, int *pnY)
{
    for (int r = 0; r < MATH_Max(MAP_nW, MAP_nH); r++) {
        for (int cy = MAP_nH / 2 - r; cy <= MAP_nH / 2 + r; cy++) {
            for (int cx = MAP_nW / 2 - r; cx <= MAP_nW / 2 + r; cx++) {
                int bFree = 1;

                for (int d = 0; d < 9 * 9 && bFree; d++) {
                    int x = cx + d % 9 - 4;
                    int y = cy + d / 9 - 4;
                    bFree = x > 0 && y > 0 && x < MAP_nW - 1 && y < MAP_nH - 1 && !MAP_IsBlocking(x, y)
                            && CHAR_CanLocate(p, x * 16 + 8, y * 16 + 8);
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

/* one frame of the game */
static void Tick(int nKeyDirection)
{
    KEY_bPressed = nKeyDirection >= 0;
    if (KEY_bPressed)
        PLAYER_WalkByKey(nKeyDirection);
    EFFECTSYSTEM_Process();
    g_nGlobalFrame++;
    NOTIFIER_Process(1);
    CHARSYSTEM_Process();
    ACTTRANSSYSTEM_Process();
}

/* With the keys in the four directions until something stops him. */
static void CheckWalk(CHAR *p)
{
    for (int d = 0; d < 4; d++) {
        int nX = s_nX, nY = s_nY, nSteps = 0;

        Place(p, s_nX, s_nY);
        for (int i = 0; i < 400; i++) {
            int nOldX = p->nX, nOldY = p->nY;
            int nMoved;

            Tick(d);
            nMoved = abs(p->nX - nOldX) + abs(p->nY - nOldY);
            CHECK(nMoved <= 8);
            CHECK(!MAP_IsBlockingByPixel(p->nX, p->nY));
            if (i < 4) { /* free cells: straight on, 8 pixels a frame */
                nX += d == DIR_LEFT ? -8 : d == DIR_RIGHT ? 8 : 0;
                nY += d == DIR_UP ? -8 : d == DIR_DOWN ? 8 : 0;
                CHECK_EQ(p->nX, nX);
                CHECK_EQ(p->nY, nY);
                CHECK_EQ(p->nDirection, d);
                CHECK(CHAR_IsCurrentActionWalk(p));
            }
            if (nMoved == 0)
                break;
            nSteps++;
        }
        printf("walk %d: %d steps to %d,%d\n", d, nSteps, p->nX, p->nY);
        CHECK(nSteps >= 4 && nSteps < 400);
    }
}

/* The path of the A* search to a far cell. */
static void CheckPath(CHAR *p)
{
    int nTested = 0;

    for (int k = 0; k < 8; k++) {
        static const int aStep[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
        int nTX = s_nX + aStep[k][0] * 8 * 16;
        int nTY = s_nY + aStep[k][1] * 8 * 16;
        int i;

        Place(p, s_nX, s_nY);
        if (nTX < 16 || nTY < 16 || nTX >= MAP_nW * 16 - 16 || nTY >= MAP_nH * 16 - 16 || !CHAR_CanLocate(p, nTX, nTY))
            continue;
        if (!CHAR_SearchPathAsLocation(p, nTX, nTY, 0)) {
            printf("no path to %d,%d\n", nTX, nTY);
            continue;
        }
        CHAR_SetActionID(p, ACT_WALK, NULL);
        for (i = 0; i < 300 && (p->nX != nTX || p->nY != nTY); i++) {
            Tick(-1);
            CHECK(!MAP_IsBlockingByPixel(p->nX, p->nY));
        }
        CHECK_EQ(p->nX, nTX);
        CHECK_EQ(p->nY, nTY);
        nTested++;
    }
    printf("%d paths walked\n", nTested);
    CHECK(nTested > 0);
    CHAR_RemovePath(p);
}

/* Pixels p walks in nFrames, again and again over the same free cells */
static int WalkFar(CHAR *p, int nFrames, int bPath, int bWhist)
{
    int nSum = 0;

    for (int i = 0; i < nFrames;) {
        Place(p, s_nX, s_nY);
        if (bWhist) {
            CHAR_RemoveBuffbyID(p, BUFF_WHIST);
            CHAR_ProcessActionDirect(p, p, p->nX, p->nY, ACT_WHIST, 1);
            CHECK(p->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN));
        }
        if (bPath) {
            CHECK(CHAR_SearchPathAsLocation(p, s_nX + 64, s_nY, 0));
            CHAR_SetActionID(p, ACT_WALK, NULL);
        }
        for (int k = 0; k < (bPath ? 6 : 3) && i < nFrames; k++, i++) {
            const int nOldX = p->nX;

            g_nGlobalCoolTimeCount++;
            Tick(bPath ? -1 : DIR_RIGHT);
            nSum += p->nX - nOldX;
        }
    }
    CHAR_RemovePath(p);
    CHAR_RemoveBuffbyID(p, BUFF_WHIST);
    CHECK(!(p->nStateMask & CHARSTATE_BIT(CHARSTATE_HIDDEN)));
    return nSum;
}

/* Whist: 1.5% faster, though a speed is a whole number of pixels */
static void CheckWhistSpeed(CHAR *p)
{
    for (int bPath = 0; bPath < 2; bPath++) {
        const int nPlain = WalkFar(p, 6000, bPath, 0);
        const int nWhist = WalkFar(p, 6000, bPath, 1);

        printf("whist, %s: %d pixels, %d without\n", bPath ? "path" : "keys", nWhist, nPlain);
        CHECK_EQ(nPlain, 6000 * 8);
        CHECK(abs(nWhist - nPlain * 1015 / 1000) <= 16);
    }
}

/* A buff changes the attributes while it lasts. */
static void CheckBuff(CHAR *p)
{
    int nCount = 0;

    for (int nID = 0; nID < BUFFDATABASE_nRecordCount && nCount < 5; nID++) {
        int aBefore[CHAR_ATTR_COUNT];
        int bChanged = 0;

        for (int a = 0; a < CHAR_ATTR_COUNT; a++)
            aBefore[a] = CHAR_GetAttr(p, a);
        if (CHAR_CreateBuff(p, p, nID, 1) == 0)
            continue;
        for (int a = 0; a < CHAR_ATTR_COUNT; a++)
            bChanged |= CHAR_GetAttr(p, a) != aBefore[a];
        nCount += bChanged;
        CHAR_RemoveBuffbyID(p, nID);
        for (int a = 0; a < CHAR_ATTR_COUNT; a++)
            CHECK_EQ(CHAR_GetAttr(p, a), aBefore[a]);
    }
    printf("%d buffs change attributes\n", nCount);
    CHECK(nCount > 0);
}

/* The hero against a monster, both steered by the AI, until one falls. */
static void CheckFight(CHAR *p)
{
    CHAR *pMonster;
    int nID = 3; /* 0..2 take the level of the map */
    int nLife, i;
    int64_t nExperience = p->nExperience;

    while (nID < MONDATABASE_nRecordCount
           && (MONDATABASE_GET(nID)->nLevel < 1 || MONDATABASE_GET(nID)->nLevel > 2 || MONDATABASE_GET(nID)->nAttr04 < 5))
        nID++;
    pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, nID);
    CHECK(pMonster != NULL);
    if (pMonster == NULL)
        return;
    Place(p, s_nX, s_nY);
    Place(pMonster, s_nX + 32, s_nY);
    nLife = pMonster->nLife;
    printf("monster %d: level %d life %d damage %d hostile %d\n", nID, pMonster->nLevel, nLife,
           CHAR_GetAttr(pMonster, CHAR_ATTR_DAMAGE), CHAR_IsHostile(p, pMonster));
    CHECK(nLife > 0);
    CHECK(CHAR_IsHostile(p, pMonster));
    CHAR_SetTarget(p, pMonster);
    CHAR_SetActionID(p, p->pDefaultAttack->nID, pMonster);
    for (i = 0; i < 2000 && p->nState == CHAR_STATE_NORMAL && pMonster->nState == CHAR_STATE_NORMAL; i++) {
        if (CHAR_IsCurrentActionStand(p))
            CHAR_StartAction(p, p->pDefaultAttack);
        Tick(-1);
    }
    printf("fight: %d frames, hero %d, monster %d\n", i, p->nLife, pMonster->nLife);
    CHECK(i > 1 && i < 2000);
    CHECK(pMonster->nLife <= 0 || p->nLife <= 0);
    for (i = 0; i < 60; i++) /* it falls and goes */
        Tick(-1);
    CHECK(CHARSYSTEM_FindCharacter(CHAR_TYPE_MONSTER, nID) == NULL);
    printf("experience %+d of %d (%s)\n", (int)(p->nExperience - nExperience), CHAR_GetNextExperience(p),
           MEMORYTEXT_GetText_E(EXPRESSBASE_GET(3)->nExpr));
    CHECK(p->nExperience > nExperience);
}

/* ---- sounds: the test itself is the device ------------------------------------------- */

#define SOUND_FRAMES (44100 / 15) /* in a frame of the game */

static void MixSound(int nFrames)
{
    static int16_t s_aOut[SOUND_FRAMES * 2];

    for (; nFrames > 0; nFrames -= SOUND_FRAMES)
        cs_audio_mix(s_aOut, MATH_Min(nFrames, SOUND_FRAMES));
}

/* Each effect ends where its file ends, the long ones too. */
static void CheckSoundsEnd(void)
{
    int nSounds = 0, nLong = 0;

    cs_audio_init();
    cs_audio_pause_all(1);
    for (int i = 0; i < SOUND_EFFECT_COUNT; i++) {
        const char *szFile = MEMORYTEXT_GetText_E(
            MEM_ReadUint16(SOUNDEFFECTBASE_pData + i * SOUNDEFFECTBASE_nRecordSize));
        char szPath[512];
        intptr_t nSound;
        int nLength;

        snprintf(szPath, sizeof szPath, "SOUND/SE/%s", szFile);
        nSound = jSoundCreate(szPath, 0);
        nLength = cs_audio_get_length(nSound);
        if (nLength == 0)
            continue;
        jSoundPlay(nSound, 0);
        MixSound(nLength * 9 / 10);
        CHECK(cs_audio_is_playing(nSound));
        MixSound(nLength / 10 + 44);
        if (cs_audio_is_playing(nSound)) {
            fprintf(stderr, "sound %d %s does not end\n", i, szFile);
            s_nFailed++;
        }
        jSoundDestroy(nSound);
        nSounds++;
        nLong += nLength > 65536;
    }
    printf("%d sounds end, %d of them long\n", nSounds, nLong);
    CHECK(nSounds > 150 && nLong > 10);
}

static int IsSoundPlaying(void)
{
    for (int i = 1; i < 256; i++) {
        if (cs_audio_is_playing(i))
            return 1;
    }
    return 0;
}

/* Every action of the player classes once against a strong monster: it ends by
 * itself, its sounds too, and nobody lands in a wall. */
static void CheckSkills(void)
{
    const int nOldVolume = APPINFO_SetVolume(1);
    CHAR *const pOldPlayer = PLAYER_pActivePlayer;
    int nCount = 0, nHurt = 0, nHeard = 0, nProgress = 0;

    IMGSYS_LoadTitleImg(); /* the progress bar */
    SOUNDSYSTEM_Create(&nProgress);
    IMGSYS_UnLoadTitleImg();
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        CHAR *p, *pMonster;
        ACT *pAct;
        int nLife, f;

        if (pTrain->nMaxLevel == 0 || pTrain->nClass < 0 || pTrain->nClass >= CHAR_CLASS_COUNT)
            continue;
        p = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, pTrain->nClass);
        pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 6);
        CHECK(p != NULL && pMonster != NULL);
        if (p == NULL || pMonster == NULL)
            return;
        p->nTeam = CHAR_TEAM_PARTY;
        CHAR_SetLevel(p, 60);
        CHAR_SetLevel(pMonster, 60);
        Place(p, s_nX, s_nY);
        Place(pMonster, s_nX + 40, s_nY);
        pMonster->nLife = nLife = 1000000;
        p->nLife = 1000000;
        p->nMana = 100000;
        pAct = CHAR_LearnAction(p, pTrain->nActID, 1);
        CHECK(pAct != NULL);
        if (pAct != NULL && !(ACTDATABASE_GET(pAct->nID)->nFlags & ACT_FLAG_PASSIVE)) {
            int bHeard = 0;

            PLAYER_pActivePlayer = p; /* only his are heard */
            jStopAll(0);
            CHAR_SetTarget(p, pMonster);
            CHAR_BeginAction(p, pAct, pMonster);
            CHECK(p->pAction != NULL);
            for (f = 0; f < 300 && p->pAction == pAct; f++) {
                Tick(-1);
                bHeard |= IsSoundPlaying();
                MixSound(SOUND_FRAMES);
                CHECK(!MAP_IsBlockingByPixel(p->nX, p->nY));
            }
            if (f == 300)
                fprintf(stderr, "act %d does not end\n", pAct->nID);
            CHECK(f < 300);
            for (f = 0; f < 60; f++) { /* arrows are still flying */
                Tick(-1);
                MixSound(SOUND_FRAMES);
            }
            MixSound(45 * SOUND_FRAMES); /* nothing happens any more, and nothing is heard */
            if (IsSoundPlaying()) {
                fprintf(stderr, "class %d act %d: its sound does not end\n", pTrain->nClass, pAct->nID);
                s_nFailed++;
            }
            nHeard += bHeard;
            nCount++;
            nHurt += pMonster->nLife < nLife;
        }
        CHARSYSTEM_Remove(pMonster);
        CHARSYSTEM_Remove(p);
        CHAR_FOR_EACH (pChar) { /* the summoned */
            if (pChar->nType == CHAR_TYPE_MONSTER)
                CHARSYSTEM_Remove(pChar);
        }
    }
    PLAYER_pActivePlayer = pOldPlayer;
    APPINFO_SetVolume(nOldVolume);
    printf("%d skills used, %d of them hurt, %d heard\n", nCount, nHurt, nHeard);
    CHECK(nCount > 30 && nHurt > 15 && nHeard > 20);
}

/* Every skill that is open goes up to level 8, also with the 4 or 3 of an older save. */
static void CheckSkillCap(void)
{
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        CHAR *p;

        if (pTrain->nMaxLevel == 0 || pTrain->nClass < 0 || pTrain->nClass >= CHAR_CLASS_COUNT)
            continue;
        CHECK(pTrain->nMaxLevel == 8);
        p = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, pTrain->nClass);
        CHECK(p != NULL);
        if (p == NULL)
            return;
        CHAR_SetSkillOpenOn(p, pTrain->nSlot);
        CHAR_SetActMaxLevel(p, pTrain->nActID, pTrain->nInitLevel - 1);
        CHECK(CHAR_GetActMaxLevel(p, pTrain->nActID) == 8);
        /* mercenaries learn it by themselves, the last one at level 112 */
        for (int nLevel = 0, nBefore = 0; nLevel < 8; nLevel++) {
            const int nNeed = MERCENARYSYSTEM_CheckLevelForNextSkillLevel(p, pTrain->nActID, nLevel);

            CHECK(nNeed > nBefore && nNeed <= CHAR_LEVEL_MAX);
            nBefore = nNeed;
        }
        CHECK(MERCENARYSYSTEM_CheckLevelForNextSkillLevel(p, pTrain->nActID, 8) == -1);
        CHARSYSTEM_Free(p);
    }
}

static int GetUnitValue(const CHAR *p, int nActID, const ACTUNITBASE_Record *pUnit, int nLevel)
{
    int anParam[4];

    CHECK(ACTSYSTEM_GetSkillParam(p, nActID, nLevel, anParam));
    return ACTSYSTEM_CalculateSkill(p, nActID, MEMORYTEXT_GetText_E(pUnit->nExpr1), anParam);
}

/* Up to the original last level a skill is as strong as it was; after it blows gain half, the
 * rest gains all of it, and nothing of that is rounded away. */
static void CheckSkillDamage(void)
{
    int nBlow = 0, nOther = 0;

    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
        const ACTDATABASE_Record *pData = ACTDATABASE_GET(pTrain->nActID);

        if (pTrain->nMaxLevel == 0 || pTrain->nClass < 0 || pTrain->nClass >= CHAR_CLASS_COUNT)
            continue;
        for (int j = 0; j < pData->nActUnitCount; j++) {
            const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(pData, j);
            const int bBlow = pUnit->nType == ACTUNIT_DAMAGE || pUnit->nType == ACTUNIT_MAGIC_DAMAGE;
            const CHAR *p = s_apHero[pTrain->nClass];
            int nLast = 0;

            if (!bBlow && pUnit->nType != ACTUNIT_ATTR && pUnit->nType != ACTUNIT_HEAL)
                continue;
            for (int nLevel = 1; nLevel <= 8; nLevel++) {
                const int nValue = GetUnitValue(p, pTrain->nActID, pUnit, nLevel);
                int anParam[4], nFull;

                ACTSYSTEM_GetSkillParam(p, pTrain->nActID, nLevel, anParam);
                nFull = CAL_Calculate(MEMORYTEXT_GetText_E(pUnit->nExpr1), anParam, 4);
                if (nLevel > pTrain->nInitLevel && (pTrain->nActID == 50 || pTrain->nActID == 59 ||
                                                    (pTrain->nActID == 96 && bBlow)))
                    continue; /* CheckSkillGrowth */
                if (nLevel == pTrain->nInitLevel)
                    nLast = nFull;
                if (nLevel <= pTrain->nInitLevel || (!bBlow && pUnit->nBuffID != CHAR_ATTR_CRITICAL_DMG &&
                                                     pUnit->nBuffID != CHAR_ATTR_MULTISHOT_COUNT)) {
                    CHECK(nLevel <= pTrain->nInitLevel || !bBlow ? nValue >= nFull : 0);
                    CHECK(nValue - nFull <= (nLevel <= pTrain->nInitLevel ? 0 : 9));
                    nOther++;
                } else {
                    CHECK(nValue == nLast + (nFull - nLast) / 2);
                    nBlow++;
                }
            }
        }
    }
    printf("%d values of blows above the original levels, %d others\n", nBlow, nOther);
    CHECK(nBlow > 80 && nOther > 300);
}

/* How often in 1000 blows pMonster makes the mana of p rise; each finds him without the buff */
static int CountManaBuffs(CHAR *p, CHAR *pMonster, int (*fpStrike)(CHAR *, CHAR *, int, int), int nActID)
{
    int nCount = 0;

    for (int i = 0; i < 1000; i++) {
        p->nLife = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
        fpStrike(pMonster, p, 1, nActID);
        nCount += CHAR_FindBuff(p, BUFF_DEMON_MANA) != NULL;
        CHAR_RemoveBuffbyID(p, BUFF_DEMON_MANA);
    }
    return nCount;
}

static int CountEffects(const CHAR *p, int nEffectID)
{
    int nCount = 0;

    for (const EFFECT *pEffect = p->pEffectList; pEffect != NULL; pEffect = pEffect->pNext)
        nCount += pEffect->nEffectID == nEffectID;
    return nCount;
}

/* Demon's Shield: while it is up, every blow the Black Knight blocks, parries or evades, of a weapon or of magic,
 * makes his mana come back faster, and it is seen. */
static void CheckDemonShield(void)
{
    CHAR *p = s_apHero[CHAR_CLASS_BLACKKNIGHT];
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 3);
    int nPlain, anGain[2];

    CHECK(pMonster != NULL);
    if (pMonster == NULL)
        return;
    Place(p, s_nX, s_nY);
    Place(pMonster, s_nX + 32, s_nY);
    pMonster->nLevel = p->nLevel; /* much higher ones get through */
    CHAR_ResetAttrUpdatedAll(pMonster);
    CHAR_RemoveBuffAll(p);
    nPlain = CHAR_GetAttr(p, CHAR_ATTR_MP_REGEN);
    CHECK_EQ(CountManaBuffs(p, pMonster, CHAR_Act_DD, 5), 0);
    CHECK_EQ(CountManaBuffs(p, pMonster, CHAR_Act_M_DD, 10), 0);
    CHECK(CHAR_CreateBuff(p, p, BUFF_DEMON_SHIELD, 101));
    CHAR_RemoveEffectAll(p);
    for (int i = 0; i < 2; i++)
        CHAR_StartDemonMana(p);
    CHECK_EQ(CountEffects(p, EFFECT_MANA_CROSS), 1); /* not one on the other */
    {
        const int nBlow = CountManaBuffs(p, pMonster, CHAR_Act_DD, 5);
        const int nMagic = CountManaBuffs(p, pMonster, CHAR_Act_M_DD, 10);

        printf("Demon's Shield: %d of 1000 blows give mana, %d of 1000 of magic\n", nBlow, nMagic);
        CHECK(nBlow > 120);
        CHECK(nMagic > 120);
    }
    CHARSYSTEM_Free(pMonster);
    for (int bBuff = 0; bBuff < 2; bBuff++) { /* three seconds each */
        int nSeen = 0, nCross = 0;

        CHAR_RemoveBuffAll(p);
        CHAR_RemoveEffectAll(p);
        if (bBuff)
            CHECK(CHAR_CreateBuff(p, p, BUFF_DEMON_MANA, 101));
        for (int i = 0; i < 45; i++) {
            CHAR_RemoveEffectAll(p);
            CHAR_Process(p);
            nSeen += CountEffects(p, EFFECT_MANA);
            nCross += CountEffects(p, EFFECT_MANA_CROSS);
        }
        CHECK_EQ(nSeen, bBuff ? 3 : 0);
        CHECK_EQ(nCross, bBuff);
        p->nMana = 0;
        CHARSYSTEM_ProcessAttributeRegen();
        anGain[bBuff] = p->nMana;
    }
    printf("mana at a time: %d, with the shield %d\n", anGain[0], anGain[1]);
    CHECK_EQ(anGain[0], nPlain);
    CHECK(anGain[1] >= nPlain * 2);
    CHAR_RemoveEffectAll(p);
    CHAR_RemoveBuffAll(p);
}

static int GetBuffFrames(CHAR *p, int nBuffID, int nActID, int nLevel)
{
    int anParam[4], nFrames = -1;

    ACTSYSTEM_GetSkillParam(p, nActID, nLevel, anParam);
    CHAR_RemoveBuffbyID(p, nBuffID);
    if (CHAR_CreateBuff(p, p, nBuffID, anParam[0] * 100 + anParam[1]))
        nFrames = CHAR_FindBuff(p, nBuffID)->nDuration;
    return nFrames;
}

/* Every level of every skill shows a higher value than the one before, for the hero and for
 * mercenaries, and what is behind the texts grows with them. */
static void CheckSkillGrowth(void)
{
    static const struct { uint8_t nBuffID, nActID, nValue; } aBuff[] = {
        { 0x05, 27, 2 }, { 0x11, 41, 2 }, { 0x15, 45, 1 }, { 0x19, 83, 0 }, { 0x20, 98, 1 }, { 0x2a, 72, 2 },
    };
    int nLevels = 0;

    for (int i = 0; i < SKILLTRAINBASE_nRecordCount * 2; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i / 2);
        const SKILLDESCBASE_Record *pDesc;
        CHAR *p;
        int nOldSlot;

        if (pTrain->nMaxLevel == 0 || pTrain->nClass < 0 || pTrain->nClass >= CHAR_CLASS_COUNT)
            continue;
        pDesc = SKILLDESCBASE_GET(ACTSYSTEM_FindDescID(pTrain->nActID));
        p = s_apHero[pTrain->nClass];
        nOldSlot = p->nMercenarySlot;
        p->nMercenarySlot = (int8_t)(i % 2);
        for (int nLevel = pTrain->nInitLevel + 1; nLevel <= pTrain->nMaxLevel; nLevel++) {
            int nMore = 0;

            for (int k = 0; k < 3; k++) {
                const char *szExpr = MEMORYTEXT_GetText_E(pDesc->nValueExpr[k]);
                const char *szFormat = MEMORYTEXT_GetText(pDesc->nAbilityText[3 + k]);
                char aszText[2][64];
                int anParam[4], anValue[2];

                if (szExpr == NULL || *szExpr == '\0' || szFormat == NULL)
                    continue;
                for (int j = 0; j < 2; j++) {
                    ACTSYSTEM_GetSkillParam(p, pTrain->nActID, nLevel - 1 + j, anParam);
                    anValue[j] = ACTSYSTEM_CalculateSkillScaled(p, pTrain->nActID, szExpr, anParam, 10);
                    ACTSYSTEM_FormatSkill(aszText[j], sizeof aszText[j], szFormat, p, pTrain->nActID, szExpr,
                                          anParam, pDesc->nFlags4 >> k & 1);
                }
                CHECK(anValue[1] >= anValue[0]);
                nMore += anValue[1] > anValue[0] && strcmp(aszText[0], aszText[1]) != 0;
                if (getenv("INOTIA_SKILLS") != NULL)
                    printf("%s %s %d %s: %s > %s\n", i % 2 ? "mercenary" : "hero",
                           MEMORYTEXT_GetText(ACTDATABASE_GET(pTrain->nActID)->nNameText), nLevel,
                           MEMORYTEXT_GetText(pDesc->nAbilityText[k]), aszText[0], aszText[1]);
            }
            if (nMore == 0)
                printf("%s: level %d adds nothing\n",
                       MEMORYTEXT_GetText(ACTDATABASE_GET(pTrain->nActID)->nNameText), nLevel);
            CHECK(nMore > 0);
            nLevels++;
        }
        for (size_t j = 0; j < sizeof aBuff / sizeof aBuff[0]; j++) {
            if (aBuff[j].nActID != pTrain->nActID)
                continue;
            for (int nLevel = 1; nLevel <= 8; nLevel++) {
                const char *szExpr = MEMORYTEXT_GetText_E(pDesc->nValueExpr[aBuff[j].nValue]);
                int anParam[4], nTenths;

                ACTSYSTEM_GetSkillParam(p, pTrain->nActID, nLevel, anParam);
                nTenths = ACTSYSTEM_CalculateSkillScaled(p, pTrain->nActID, szExpr, anParam, 10);
                CHECK_EQ(GetBuffFrames(p, aBuff[j].nBuffID, pTrain->nActID, nLevel), nTenths * 15 / 10);
                if (aBuff[j].nBuffID == 0x15) { /* 1% more evasion each from level 5 on */
                    int nWith = CHAR_GetAttr(p, CHAR_ATTR_EVASION_RATE);

                    CHAR_RemoveBuffbyID(p, 0x15);
                    CHECK_EQ(nWith - CHAR_GetAttr(p, CHAR_ATTR_EVASION_RATE), 150 + (nLevel > 4 ? nLevel - 4 : 0) * 10);
                }
            }
            CHAR_RemoveBuffbyID(p, aBuff[j].nBuffID);
        }
        if (pTrain->nActID == 58 || pTrain->nActID == 64) { /* the blow is a second act */
            const int nSecond = pTrain->nActID == 58 ? 110 : 111;

            for (int j = 0; j < ACTDATABASE_GET(nSecond)->nActUnitCount; j++) {
                const ACTUNITBASE_Record *pUnit = ACTDATA_GetActUnit(ACTDATABASE_GET(nSecond), j);
                const char *szExpr = MEMORYTEXT_GetText_E(pUnit->nType == ACTUNIT_STATE ? pUnit->nExpr2 : pUnit->nExpr1);
                int nBefore = 0;

                for (int nLevel = 1; nLevel <= 8 && pUnit->nType != ACTUNIT_TAUNT; nLevel++) {
                    int anParam[4], nValue;

                    CHECK(ACTSYSTEM_GetSkillParam(p, nSecond, nLevel, anParam));
                    nValue = ACTSYSTEM_CalculateSkill(p, nSecond, szExpr, anParam);
                    if (nLevel > 1)
                        CHECK(nLevel <= pTrain->nInitLevel ? nValue == nBefore : nValue > nBefore);
                    nBefore = nValue;
                }
            }
        }
        p->nMercenarySlot = (int8_t)nOldSlot;
    }
    printf("%d skill levels above the original last one, each adds something\n", nLevels);
    CHECK(nLevels > 600);
}

/* Lifting items from the ground, the bag, potions, changing weapons, a skill, a spring. */
static void CheckItems(void)
{
    CHAR *p = s_apHero[0];
    CHAR *pWarrior = s_apHero[CHAR_CLASS_WARRIOR];
    ITEM *pBlade, *pPotion;
    int nDamage, nMana, i;

    Place(p, s_nX, s_nY);
    for (i = 0; i < ITEMSTATICBASE_nRecordCount - 1 && ITEMSTATICBASE_GET(i)->nValue != INVEN_SLOT_COUNT; i++)
        ; /* the biggest bag */
    INVEN_pBagSlot[0] = ITEMSYSTEM_CreateItem(ITEMSTATICBASE_GET(i)->nItemID);
    INVEN_SaveItemData(5, 3);
    CHECK_EQ(INVEN_GetItemCount(5), 3);

    MAPITEMSYSTEM_Unload(); /* what the fight left */
    MAPITEMSYSTEM_CreateItem(5, 1, s_nX + 24, s_nY);
    MAPITEMSYSTEM_CreateItem(9, 1, s_nX + 24, s_nY); /* a mana gem works where it lies */
    p->nMana = 1;
    nMana = MAPITEMSYSTEM_nCount;
    CHECK(nMana >= 2);
    for (i = 0; i < 6; i++)
        Tick(DIR_RIGHT);
    printf("items on the map %d -> %d, mana 1 -> %d\n", nMana, MAPITEMSYSTEM_nCount, p->nMana);
    CHECK_EQ(INVEN_GetItemCount(5), 4);
    CHECK_EQ(MAPITEMSYSTEM_nCount, nMana - 2);
    CHECK(p->nMana > 8);

    p->nLife = 100;
    g_nGlobalCoolTimeCount = CHECKTIME_nPotionTick + 1;
    pPotion = INVEN_FindItem(5);
    CHECK(pPotion != NULL && CHAR_UseItemEx(p, pPotion, 0));
    CHECK(p->nLife > 100);
    CHECK_EQ(INVEN_GetItemCount(5), 3);
    CHECK(!CHAR_UseItemEx(p, INVEN_FindItem(5), 0)); /* 165 ticks later */

    /* a warrior's second blade */
    PARTY_AddMember(1, pWarrior);
    nDamage = CHAR_GetAttr(pWarrior, CHAR_ATTR_DAMAGE);
    pBlade = CHAR_GetEquipItem(pWarrior, CHAR_EQUIP_WEAPON);
    CHECK(CHAR_UnequipItemToInven(pWarrior, CHAR_EQUIP_WEAPON));
    CHECK(CHAR_GetEquipItem(pWarrior, CHAR_EQUIP_WEAPON) == NULL);
    CHECK(CHAR_GetAttr(pWarrior, CHAR_ATTR_DAMAGE) < nDamage);
    CHECK(CHAR_EquipItemInInven(pWarrior, pBlade));
    CHECK(CHAR_GetEquipItem(pWarrior, CHAR_EQUIP_WEAPON) == pBlade);
    CHECK_EQ(CHAR_GetAttr(pWarrior, CHAR_ATTR_DAMAGE), nDamage);
    CHECK(!CHAR_EquipItemInInven(pWarrior, pBlade)); /* no longer in a bag */

    for (i = 0; i < 40; i++) {
        CHAR *pSpring = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, CHAR_MakeSpring(MAPINFOBASE_GET(s_nMap)->nLevel));

        CHECK(pSpring != NULL);
        if (pSpring == NULL)
            break;
        Place(pSpring, s_nX + 64, s_nY);
        CHAR_DrinkSpring(p, pSpring);
        CHECK_EQ(pSpring->nID, 0x26);
        CHARSYSTEM_Remove(pSpring);
    }
    CHAR_FOR_EACH (pChar) { /* what came out of them */
        if (pChar->nType == CHAR_TYPE_MONSTER)
            CHARSYSTEM_Remove(pChar);
    }
}

static void Assist(int nFrames)
{
    for (int i = 0; i < nFrames; i++) {
        FAIRY_Process();
        AUTOASSIST_Process();
        Tick(-1);
        g_nGlobalCoolTimeCount++;
    }
}

/* One frame; returns how far it flew */
static int FlyOnce(void)
{
    int nX, nY, nNewX, nNewY;

    FAIRY_GetPosition(&nX, &nY);
    FAIRY_Process();
    CHECK(FAIRY_GetPosition(&nNewX, &nNewY));
    return MATH_Max(abs(nNewX - nX), abs(nNewY - nY));
}

/* It stays with the own hero when a mercenary is played, never jumps, and is seen anew in every second frame */
static void CheckFairyFlight(void)
{
    CHAR *p = s_apHero[0];
    CHAR *pWarrior = s_apHero[CHAR_CLASS_WARRIOR];
    CHAR *pOldMain = PLAYER_pMainPlayer;
    const int nOldState = p->nState;
    int nX, nY, nNewX, nNewY, nFrames = 0, nStill = 0;

    PLAYER_pMainPlayer = p;
    PLAYER_pActivePlayer = p;
    p->nState = pWarrior->nState = CHAR_STATE_NORMAL;
    Place(p, s_nX, s_nY);
    Place(pWarrior, s_nX + 300, s_nY);
    p->nDirection = DIR_RIGHT;
    FAIRY_Initialize();
    CHECK(FAIRY_Give(FAIRY_GREEN));
    FAIRY_Process();

    PLAYER_pActivePlayer = pWarrior;
    for (int i = 0; i < 40; i++) {
        const int nStep = FlyOnce();

        CHECK(nStep <= 3); /* only the swaying */
        nStill += nStep == 0;
    }
    CHECK(nStill >= 20 && nStill < 40);
    PLAYER_pActivePlayer = p;
    CHECK(FlyOnce() <= 3);

    for (int i = 1; i <= 30; i++) { /* it falls behind a little and comes along */
        p->nX = (int16_t)(s_nX + 8 * i);
        CHECK(FlyOnce() <= 16);
        FAIRY_GetPosition(&nX, &nY);
        CHECK(nX <= p->nX && nX >= p->nX - 80);
    }

    Place(p, s_nX, s_nY);
    p->nState = CHAR_STATE_DEAD; /* fallen: over to the one who is played */
    for (int i = 0; i < 40; i++)
        FlyOnce();
    PLAYER_pActivePlayer = pWarrior;
    do {
        CHECK(FlyOnce() <= 24);
        FAIRY_GetPosition(&nNewX, &nNewY);
    } while (abs(nNewX - pWarrior->nX) > 26 && ++nFrames < 100);
    CHECK(nFrames < 60);
    printf("the fairy flies to the warrior in %d frames\n", nFrames);

    p->nState = (uint8_t)nOldState;
    PLAYER_pMainPlayer = pOldMain;
    PLAYER_pActivePlayer = p;
    FAIRY_Initialize();
}

/* The one that the player has chosen, and no other when it is gone. Leaves the bags as they were */
static void CheckChosenPotion(CHAR *pHero, CHAR *pHurt, int nSmall, int nLarge, int nElixir)
{
    const int nSmalls = INVEN_GetItemCount(nSmall), nLarges = INVEN_GetItemCount(nLarge);

    FAIRY_SetPotion(9); /* a mana gem heals nobody */
    CHECK_EQ(FAIRY_GetPotion(), FAIRY_POTION_AUTO);
    FAIRY_SetPotion(nSmall);
    if (nSmalls == 0)
        INVEN_SaveItemData(nSmall, 1);
    pHurt->nLife = 1; /* the best one would be the large one */
    CHECK_EQ(ITEM_GetID(CHAR_FindHealingPotion(pHero, 1000000)), nLarge);
    g_nGlobalCoolTimeCount = CHECKTIME_nPotionTick + 1;
    AUTOASSIST_Process();
    CHECK(pHurt->nLife > 1);
    CHECK_EQ(INVEN_GetItemCount(nSmall), (nSmalls == 0 ? 1 : nSmalls) - 1);
    CHECK_EQ(INVEN_GetItemCount(nLarge), nLarges);

    INVEN_RemoveItemData(nSmall, INVEN_GetItemCount(nSmall));
    pHurt->nLife = 1;
    g_nGlobalCoolTimeCount = CHECKTIME_nPotionTick + 1;
    INSTANTMSGSYSTEM_Create();
    INSTANTMSGSYSTEM_Unload();
    for (int i = 0; i < 451; i++) { /* it says so at once, and again after 450 frames */
        AUTOASSIST_Process();
        CHECK_EQ(INSTANTMSGSYSTEM_nCount, i == 0 || i == 450);
        if (i == 0)
            CHECK(strcmp(INSTANTMSGSYSTEM_pPool[0].szText, "Your fairy has no Healing Potion (S) left!") == 0);
        INSTANTMSGSYSTEM_Unload();
        g_nGlobalCoolTimeCount++;
    }
    INSTANTMSGSYSTEM_Destroy();
    CHECK_EQ(pHurt->nLife, 1);
    CHECK_EQ(INVEN_GetItemCount(nLarge), nLarges);

    FAIRY_SetPotion(nElixir);
    AUTOASSIST_Process();
    CHECK_EQ(pHurt->nLife, CHAR_GetAttr(pHurt, CHAR_ATTR_MAX_HP));
    CHECK_EQ(INVEN_GetItemCount(nElixir), 0);
    INVEN_SaveItemData(nElixir, 1);
    FAIRY_SetPotion(FAIRY_POTION_AUTO);
    if (nSmalls > 0)
        INVEN_SaveItemData(nSmall, nSmalls);
}

/* What a fairy does by itself: loot and potions. The warrior is in the party since CheckItems. */
static void CheckAutoAssist(void)
{
    enum { SMALL = 5, MEDIUM = 6, LARGE = 7, ELIXIR = 14, GEM = 9 };
    CHAR *p = s_apHero[0];
    CHAR *pWarrior = s_apHero[CHAR_CLASS_WARRIOR];
    const int nOldState = GAMESTATE_nState;
    const int64_t nOldTutorial = tutorialstate;
    const int nSmall = INVEN_GetItemCount(SMALL);
    int nMax, nMessages, nSword, nFilled = 0;
    int64_t nMoney;

    GAMESTATE_nState = GAMESTATE_PLAY;
    tutorialstate = TUTORIAL_NONE;
    PLAYER_pActivePlayer = p;
    Place(p, s_nX, s_nY);
    FAIRY_Initialize();
    CHECK(FAIRY_Give(FAIRY_GREEN));
    Assist(1);

    /* ---- loot: four cells around, after a moment, without a step */
    MAPITEMSYSTEM_Unload();
    p->nMana = CHAR_GetAttr(p, CHAR_ATTR_MAX_MP);
    pWarrior->nMana = CHAR_GetAttr(pWarrior, CHAR_ATTR_MAX_MP);
    MAPITEMSYSTEM_CreateItem(SMALL, 1, s_nX + 60, s_nY - 60);
    MAPITEMSYSTEM_CreateItem(SMALL, 1, s_nX + 70, s_nY);
    MAPITEMSYSTEM_CreateItem(GEM, 1, s_nX - 20, s_nY);
    nMoney = INVEN_GetMoney();
    MAPITEMSYSTEM_Add(ITEMSYSTEM_MakeMoney(12), s_nX, s_nY + 40);
    Assist(5);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 4);
    Assist(30);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 2); /* too far; a gem that nobody needs */
    CHECK_EQ(INVEN_GetItemCount(SMALL), nSmall + 1);
    CHECK_EQ(INVEN_GetMoney(), nMoney + 12);
    p->nMana = 1;
    Assist(1);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 1);
    CHECK(p->nMana > 1);
    GAMESTATE_nState = GAMESTATE_EVENT;
    Place(p, s_nX + 16, s_nY);
    Assist(15);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 1);
    GAMESTATE_nState = GAMESTATE_PLAY;
    FAIRY_SetActive(FAIRY_NONE);
    Assist(15);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 1);
    FAIRY_SetActive(FAIRY_GREEN);
    FAIRY_SetLooting(0); /* turned off by the player */
    Assist(15);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 1);
    FAIRY_SetLooting(1);
    Assist(15);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 0);
    Place(p, s_nX, s_nY);

    /* ---- room for one of two; the other stays without a word */
    for (nSword = 40; ITEMDATABASE_IsStack(nSword); nSword++)
        ;
    while (INVEN_IsHavingEmptySlot(2, 0) && INVEN_SaveItemData(nSword, 1))
        nFilled++;
    MAPITEMSYSTEM_CreateItem(nSword, 2, s_nX, s_nY);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 2);
    nMessages = INSTANTMSGSYSTEM_nCount;
    Assist(60);
    CHECK_EQ(MAPITEMSYSTEM_nCount, 1);
    CHECK_EQ(INSTANTMSGSYSTEM_nCount, nMessages);
    CHECK(!INVEN_IsHavingEmptySlot(1, 0));
    printf("bags full with %d things, one left on the ground\n", nFilled + 1);
    INVEN_RemoveItemData(nSword, nFilled + 1);
    Assist(15); /* room again */
    CHECK_EQ(MAPITEMSYSTEM_nCount, 0);
    INVEN_RemoveItemData(nSword, 1);

    /* ---- potions */
    INVEN_SaveItemData(MEDIUM, 2);
    INVEN_SaveItemData(LARGE, 1);
    INVEN_SaveItemData(ELIXIR, 1);
    CHECK_EQ(ITEM_GetID(CHAR_FindHealingPotion(p, 1)), SMALL);
    CHECK_EQ(ITEM_GetID(CHAR_FindHealingPotion(p, 2401)), MEDIUM);
    CHECK_EQ(ITEM_GetID(CHAR_FindHealingPotion(p, 7200)), LARGE);
    CHECK_EQ(ITEM_GetID(CHAR_FindHealingPotion(p, 1000000)), LARGE); /* never the elixir */

    nMax = CHAR_GetAttr(pWarrior, CHAR_ATTR_MAX_HP);
    p->nLife = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
    pWarrior->nLife = nMax * 40 / 100;
    g_nGlobalCoolTimeCount = CHECKTIME_nPotionTick + 1;
    FAIRY_SetActive(FAIRY_NONE);
    AUTOASSIST_Process();
    CHECK_EQ(pWarrior->nLife, nMax * 40 / 100);
    FAIRY_SetActive(FAIRY_GREEN);
    pWarrior->nLife = nMax * 60 / 100;
    AUTOASSIST_Process(); /* enough life */
    CHECK_EQ(pWarrior->nLife, nMax * 60 / 100);
    pWarrior->nLife = nMax * 40 / 100;
    GAMESTATE_nState = GAMESTATE_EVENT;
    AUTOASSIST_Process();
    GAMESTATE_nState = GAMESTATE_PLAY;
    tutorialstate = TUTORIAL_POTION;
    AUTOASSIST_Process();
    tutorialstate = TUTORIAL_NONE;
    p->nLife = 0;
    AUTOASSIST_Process();
    p->nLife = CHAR_GetAttr(p, CHAR_ATTR_MAX_HP);
    CHECK_EQ(pWarrior->nLife, nMax * 40 / 100);
    AUTOASSIST_Process();
    CHECK(pWarrior->nLife > nMax * 40 / 100);
    CHECK_EQ(INVEN_GetItemCount(SMALL) + INVEN_GetItemCount(MEDIUM) + INVEN_GetItemCount(LARGE), nSmall + 2 + 3 - 1);
    printf("the warrior drank: %d of %d -> %d\n", nMax * 40 / 100, nMax, pWarrior->nLife);
    CheckChosenPotion(p, pWarrior, SMALL, LARGE, ELIXIR);
    pWarrior->nLife = 1;
    AUTOASSIST_Process(); /* the same wait as by hand */
    CHECK_EQ(pWarrior->nLife, 1);
    INVEN_RemoveItemData(SMALL, INVEN_GetItemCount(SMALL));
    INVEN_RemoveItemData(MEDIUM, INVEN_GetItemCount(MEDIUM));
    INVEN_RemoveItemData(LARGE, INVEN_GetItemCount(LARGE));
    g_nGlobalCoolTimeCount = CHECKTIME_nPotionTick + 1;
    AUTOASSIST_Process();
    CHECK_EQ(pWarrior->nLife, 1);
    CHECK_EQ(INVEN_GetItemCount(ELIXIR), 1);
    INVEN_RemoveItemData(ELIXIR, 1);
    INVEN_SaveItemData(SMALL, nSmall);
    pWarrior->nLife = nMax;
    FAIRY_Initialize();
    GAMESTATE_nState = nOldState;
    tutorialstate = nOldTutorial;
}

/* Frames until a thing that is ready to be picked up is gone */
static int CountLootFrames(int nX, int nY)
{
    int nFrames = 0;

    MAPITEMSYSTEM_Add(ITEMSYSTEM_MakeMoney(1), nX, nY);
    MAPITEMSYSTEM_pPool[MAPITEMSYSTEM_nCount - 1].nTime = 0;
    while (MAPITEMSYSTEM_nCount > 0 && nFrames < 60) {
        Assist(1);
        nFrames++;
    }
    CHECK_EQ(MAPITEMSYSTEM_nCount, 0);
    return nFrames;
}

/* Hundreds of times: 5% more also of a number that is too small for it */
static int GetSum(int (*fpGet)(int), int nValue)
{
    int nSum = 0;

    for (int i = 0; i < 2000; i++)
        nSum += fpGet(nValue);
    return nSum;
}

static void CheckFairies(void)
{
    enum { BOSS = 273 };
    CHAR *p = s_apHero[0];
    CHAR *pWarrior = s_apHero[CHAR_CLASS_WARRIOR];
    CHAR *pBoss;
    const int nOldState = GAMESTATE_nState;
    const int64_t nOldTutorial = tutorialstate;
    int nMana, nLife, nGoal, nPlain;
    uint8_t aSave[16];

    GAMESTATE_nState = GAMESTATE_PLAY;
    tutorialstate = TUTORIAL_NONE;
    PLAYER_pActivePlayer = p;
    Place(p, s_nX, s_nY);
    MAPITEMSYSTEM_Unload();
    FAIRY_Initialize();
    CHECK_EQ(FAIRY_GetCount(), 0);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_NONE);
    FAIRY_SetActive(FAIRY_RED);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_NONE);
    CHECK_EQ(FAIRY_Fetch(s_nX, s_nY), 0);
    CHECK_EQ(GetSum(FAIRY_GetMoney, 100), 200000);

    /* ---- the first one comes out, the next ones wait; it takes a moment to fetch things */
    CHECK(FAIRY_Give(FAIRY_BLUE) && !FAIRY_Give(FAIRY_BLUE) && FAIRY_Give(FAIRY_GOLD));
    CHECK_EQ(FAIRY_GetActive(), FAIRY_BLUE);
    CHECK_EQ(FAIRY_GetCount(), 2);
    Assist(1);
    nPlain = CountLootFrames(s_nX, s_nY - 40);
    Assist(30);
    CHECK(CountLootFrames(s_nX + 60, s_nY) > nPlain); /* it flies there */
    Assist(30);

    /* ---- the bonuses */
    nMana = CHAR_GetAttr(pWarrior, CHAR_ATTR_MAX_MP);
    nLife = CHAR_GetAttr(pWarrior, CHAR_ATTR_MAX_HP) / 2;
    pWarrior->nMana = 0;
    pWarrior->nLife = nLife;
    for (int i = 0; i < 75; i++)
        FAIRY_Process();
    CHECK_EQ(pWarrior->nMana, nMana * 2 / 100 > 0 ? nMana * 2 / 100 : 1);
    CHECK_EQ(pWarrior->nLife, nLife);
    CHECK_EQ(GetSum(FAIRY_GetMoney, 100), 200000);
    FAIRY_SetActive(FAIRY_GOLD);
    CHECK_EQ(GetSum(FAIRY_GetMoney, 100), 210000);
    CHECK(GetSum(FAIRY_GetMoney, 1) > 2020 && GetSum(FAIRY_GetMoney, 1) < 2200);
    CHECK_EQ(GetSum(FAIRY_GetExperience, 100), 200000);
    CHECK(FAIRY_Give(FAIRY_PINK) && FAIRY_Give(FAIRY_GREEN) && FAIRY_Give(FAIRY_VIOLET));
    FAIRY_SetActive(FAIRY_PINK);
    for (int i = 0; i < 75; i++)
        FAIRY_Process();
    CHECK_EQ(pWarrior->nLife, nLife + nLife * 2 * 2 / 100);
    CHECK_EQ(FAIRY_GetItemChance(), 0);
    FAIRY_SetActive(FAIRY_GREEN);
    CHECK_EQ(FAIRY_GetItemChance(), 50);
    FAIRY_SetActive(FAIRY_VIOLET);
    CHECK_EQ(GetSum(FAIRY_GetExperience, 100), 210000);

    /* ---- the red one: from the bosses of Master Mode only, at the latest from the twentieth */
    pBoss = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, BOSS);
    CHECK(pBoss != NULL && MASTERMODE_IsBoss(pBoss));
    MASTERMODE_Set(0);
    for (int i = 0; i < 100; i++) {
        AchievementOnKillEnemy(pBoss);
        FAIRY_OnKill(pBoss);
    }
    CHECK(!FAIRY_Has(FAIRY_RED));
    MASTERMODE_Set(1);
    nGoal = 0;
    while (!FAIRY_Has(FAIRY_RED) && nGoal < 100) {
        AchievementOnKillEnemy(pBoss);
        FAIRY_OnKill(pBoss);
        nGoal++;
    }
    CHECK(nGoal >= 1 && nGoal <= FAIRY_RED_BOSSES);
    printf("the red fairy came with boss %d\n", nGoal);
    MASTERMODE_Set(0);
    CHECK_EQ(FAIRY_GetDamage(p, pBoss, 100), 100);
    FAIRY_SetActive(FAIRY_RED);
    CHECK_EQ(FAIRY_GetDamage(p, pBoss, 100), 105);
    CHECK_EQ(FAIRY_GetDamage(pBoss, p, 100), 100);
    CHECK_EQ(FAIRY_GetDamage(NULL, p, 100), 100);
    CHARSYSTEM_Free(pBoss);

    /* ---- the save file, and one without the block; what is counted for all comes back */
    FAIRY_SetLooting(0);
    FAIRY_SetPotion(6);
    CHECK_EQ(FAIRY_Save(aSave), 8);
    FAIRY_Load(NULL);
    CHECK_EQ(FAIRY_GetCount(), 0);
    CHECK(FAIRY_IsLooting() && FAIRY_GetPotion() == FAIRY_POTION_AUTO);
    ACHIEVEMENTS_RaiseCount(ACHIEVEMENTCOUNT_KILL, FAIRY_KILLS - 1);
    FAIRY_Check();
    CHECK(FAIRY_Has(FAIRY_RED) && !FAIRY_Has(FAIRY_GREEN) && !FAIRY_Has(FAIRY_BLUE));
    CHECK_EQ(FAIRY_GetProgress(FAIRY_GREEN, &nGoal), FAIRY_KILLS - 1);
    ACHIEVEMENTS_RaiseCount(ACHIEVEMENTCOUNT_KILL, FAIRY_KILLS);
    FAIRY_Check();
    CHECK(FAIRY_Has(FAIRY_GREEN));
    FAIRY_Load(aSave);
    CHECK_EQ(FAIRY_GetCount(), FAIRY_COUNT);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_RED);
    CHECK(!FAIRY_IsLooting() && FAIRY_GetPotion() == 6);
    aSave[3] = 2; /* of a version before 1.29: they do what they did there */
    FAIRY_Load(aSave);
    CHECK_EQ(FAIRY_GetActive(), FAIRY_RED);
    CHECK(FAIRY_IsLooting() && FAIRY_GetPotion() == FAIRY_POTION_AUTO);
    FAIRY_Initialize();
    pWarrior->nLife = CHAR_GetAttr(pWarrior, CHAR_ATTR_MAX_HP);
    GAMESTATE_nState = nOldState;
    tutorialstate = nOldTutorial;
}

/* The people in seals of every kind, and each one of the story. */
static void CheckMercenaries(void)
{
    static const int aSeal[] = { 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x3a0, 0x3a5 };
    int nMade = 0, nSkills = 0, nScenario = 0;

    MERCENARYSYSTEM_Initialize();
    MATH_SetRandom(1);
    for (int i = 1; i < 7; i++)
        MERCENARYSYSTEM_pSlotList[i].nFlags |= MERCENARYSLOT_FLAG_4; /* as a new game */
    GAMEINFO_nActiveSlot = 2;
    SV_MainCharacterSet(s_apHero[0]);
    SV_GoldSet(INVEN_nMoney);
    SV_TStatPointSet(CHAR_GetStatusPoint(s_apHero[0]));
    SV_TSkillPointSet(CHAR_GetSkillPoint(s_apHero[0]));
    s_apHero[0]->nMercenarySlot = 0;
    MERCENARYSYSTEM_pSlotList[0].nFlags |= MERCENARYSLOT_USED;
    SAVE_bSaveFlag = 1;
    for (unsigned i = 0; i < sizeof aSeal / sizeof aSeal[0]; i++) {
        for (int n = 0; n < 40; n++) {
            CHAR *p;
            int nItems;

            INVEN_SaveItemData(aSeal[i], 1);
            nItems = INVEN_GetItemCount(aSeal[i]);
            CHECK_EQ(nItems, 1);
            p = MERCENARYSYSTEM_MakeMercenary(INVEN_FindItem(aSeal[i]));
            CHECK(p != NULL);
            if (p == NULL)
                return;
            nMade++;
            CHECK_EQ(INVEN_GetItemCount(aSeal[i]), 0);
            CHECK(p->nLevel >= 1 && p->nLevel <= MATH_Max(s_apHero[0]->nLevel, 1));
            CHECK(p->nLife > 0 && p->nLife == CHAR_GetAttr(p, CHAR_ATTR_MAX_HP));
            CHECK(p->nMercenarySlot > 0);
            CHECK(MERCENARYSYSTEM_pSlotList[p->nMercenarySlot].nGroupSkill1 >= 0);
            for (int j = 0; j < CHAR_STAT_COUNT; j++)
                CHECK(CHAR_GetStatBase(p, j) > 0);
            for (int j = 0; j < 16; j++)
                nSkills += CHAR_IsSkillOpen(p, j) != 0;
            nItems = p->nMercenarySlot;
            MERCENARYSYSTEM_Release(nItems);
            CHECK(MERCENARYSYSTEM_pSlotList[nItems].nFlags == 0); /* 0x1cba14 closes the place too */
            MERCENARYSYSTEM_pSlotList[nItems].nFlags |= MERCENARYSLOT_FLAG_4;
            CHARSYSTEM_Free(p);
        }
    }
    CHECK(MERCENARYSYSTEM_MakeMercenary(INVEN_FindItem(5)) == NULL); /* a potion */
    { /* one of a stack of emblems is used up */
        CHAR *p;
        ITEM *pStack;

        CHECK(INVEN_SaveItemData(0x30, 3));
        pStack = INVEN_FindItem(0x30);
        CHECK(pStack != NULL && ITEM_GetCumulateCount(pStack) == 3);
        p = MERCENARYSYSTEM_MakeMercenary(pStack);
        CHECK(p != NULL && INVEN_FindItem(0x30) == pStack && INVEN_GetItemCount(0x30) == 2);
        INVEN_RemoveItemData(0x30, -1);
        if (p != NULL)
            CHARSYSTEM_Free(p);
    }
    for (int i = 0; i < MERCENARYINFOBASE_nRecordCount; i++) {
        CHAR *p;

        MERCENARYSYSTEM_Initialize();
        p = MERCENARYSYSTEM_MakeScenarioMercenary(MERCENARYINFOBASE_GET(i)->nNpcID);
        CHECK(p != NULL && p->nMercenarySlot >= MERCENARYSYSTEM_nSlotCount - 2);
        if (p == NULL)
            return;
        nScenario++;
        CHARSYSTEM_Free(p);
    }
    MERCENARYSYSTEM_Initialize();
    printf("%d mercenaries out of seals with %d skills, %d of the story\n", nMade, nSkills, nScenario);
}

static int IsLook(const HEROLOOK *pLook)
{
    return memcmp(HEROLOOK_Get()->aStyle, pLook->aStyle, sizeof pLook->aStyle) == 0 &&
           memcmp(HEROLOOK_Get()->anWear, pLook->anWear, sizeof pLook->anWear) == 0;
}

/* PORT: the hero's look. The default one must be what the original draws */
static void CheckLook(CHAR *pHero)
{
    enum { HAT = 282, HAT_DYED = 305, HELM = 345, CROWN = 336, ROBE = 235, PLATE = 271, CLOAK = 495, POTION = 5 };
    static const int anItem[] = {0, HAT, HELM, CROWN, ROBE, PLATE, CLOAK};
    static uint8_t aSave[HEROLOOK_SAVE_SIZE + 32];
    CHAR *pNpc = CHARSYSTEM_Produce(CHAR_TYPE_NPC, 24);
    ITEM *apWorn[CHAR_EQUIP_COUNT];
    HEROLOOK slot;
    int16_t anWardrobe[128];
    int anAttr[CHAR_ATTR_COUNT];
    HEROLOOK look = {{0}, {0}};
    int nCount;

    HEROLOOK_Initialize();
    memcpy(apWorn, pHero->pEquip, sizeof apWorn);
    for (unsigned i = 0; i < sizeof anItem / sizeof anItem[0]; i++) {
        CHAR same;
        ITEM *pItem = NULL;
        const int nSlot = i <= 3 ? 0 : i <= 5 ? CHAR_EQUIP_BODY : 2;

        memset(pHero->pEquip, 0, sizeof pHero->pEquip);
        if (anItem[i] != 0)
            pItem = ITEMSYSTEM_CreateItem(anItem[i]);
        pHero->pEquip[nSlot] = pItem;
        CHAR_UpdateCostumePieceIndex(pHero);
        same = *pHero;
        HEROLOOK_Dress(pHero);
        for (int k = 0; k < CHAR_COSTUME_PARTS; k++) {
            CHECK_EQ(pHero->aCostumePiece[k], same.aCostumePiece[k]);
            if (same.aCostumePiece[k] >= 0)
                CHECK_EQ(pHero->aCostumePalette[k], same.aCostumePalette[k]);
        }
        /* hidden: as if nothing were worn */
        look.anWear[HEROLOOK_HEAD] = look.anWear[HEROLOOK_BODY] = look.anWear[HEROLOOK_CLOAK] = HEROLOOK_HIDDEN;
        HEROLOOK_Set(&look);
        CHAR_UpdateCostumePieceIndex(pHero);
        HEROLOOK_Dress(pHero);
        same = *pHero;
        memset(pHero->pEquip, 0, sizeof pHero->pEquip);
        HEROLOOK_Initialize();
        CHAR_UpdateCostumePieceIndex(pHero);
        HEROLOOK_Dress(pHero);
        CHECK(memcmp(same.aCostumePiece, pHero->aCostumePiece, sizeof same.aCostumePiece) == 0);
        if (pItem != NULL)
            ITEMPOOL_Free(pItem);
    }
    memcpy(pHero->pEquip, apWorn, sizeof apWorn);

    /* the wardrobe: what was found, one for each look, in its own place */
    CHECK_EQ(HEROLOOK_GetWardrobe(HEROLOOK_HEAD, anWardrobe, 128), 0);
    for (unsigned i = 1; i < sizeof anItem / sizeof anItem[0]; i++)
        HEROLOOK_Collect(anItem[i]);
    HEROLOOK_Collect(HAT_DYED);
    HEROLOOK_Collect(POTION);
    HEROLOOK_Collect(-1);
    HEROLOOK_Collect(100000);
    CHECK(HEROLOOK_IsCollected(HAT) && !HEROLOOK_IsCollected(POTION) && !HEROLOOK_IsCollected(HAT + 1));
    CHECK_EQ(HEROLOOK_GetWardrobe(HEROLOOK_HEAD, anWardrobe, 128), 4);
    CHECK_EQ(HEROLOOK_GetWardrobe(HEROLOOK_BODY, anWardrobe, 128), 2);
    CHECK_EQ(HEROLOOK_GetWardrobe(HEROLOOK_CLOAK, anWardrobe, 128), 1);
    HEROLOOK_Initialize();
    for (int i = 1; i < ITEMDATABASE_nRecordCount; i++)
        HEROLOOK_Collect(i);
    nCount = HEROLOOK_GetWardrobe(HEROLOOK_HEAD, anWardrobe, 128);
    CHECK(nCount > 20 && nCount < 128 - 2); /* all fit into the menu's list */

    /* looks only: no value changes, and nobody else does */
    for (int i = 0; i < CHAR_ATTR_COUNT; i++)
        anAttr[i] = CHAR_GetAttr(pHero, i);
    look.aStyle[HEROLOOK_HAIR] = 9;
    look.aStyle[HEROLOOK_HAIR_COLOR] = 3;
    look.aStyle[HEROLOOK_SKIN] = 5;
    look.anWear[HEROLOOK_HEAD] = HAT;
    look.anWear[HEROLOOK_BODY] = PLATE;
    look.anWear[HEROLOOK_CLOAK] = HEROLOOK_HIDDEN;
    HEROLOOK_Set(&look);
    CHECK(IsLook(&look));
    memset(pHero->aAttrUpdated, 0, sizeof pHero->aAttrUpdated); /* all are worked out again */
    for (int i = 0; i < CHAR_ATTR_COUNT; i++)
        CHECK_EQ(CHAR_GetAttr(pHero, i), anAttr[i]);
    CHECK(HEROLOOK_IsHero(pHero) && pNpc != NULL && !HEROLOOK_IsHero(pNpc));
    /* what the portraits show: the piece of the wardrobe, nothing, or what is worn */
    CHECK_EQ(HEROLOOK_GetShownItem(pHero, &look, HEROLOOK_HEAD), HAT);
    CHECK_EQ(HEROLOOK_GetShownItem(pHero, &look, HEROLOOK_CLOAK), HEROLOOK_HIDDEN);
    {
        const HEROLOOK plain = {{0}, {HEROLOOK_AS_WORN, HEROLOOK_AS_WORN, HEROLOOK_AS_WORN}};
        ITEM *pHat = ITEMSYSTEM_CreateItem(HAT);

        pHero->pEquip[0] = NULL;
        CHECK_EQ(HEROLOOK_GetShownItem(pHero, &plain, HEROLOOK_HEAD), HEROLOOK_HIDDEN);
        pHero->pEquip[0] = pHat;
        CHECK_EQ(HEROLOOK_GetShownItem(pHero, &plain, HEROLOOK_HEAD), HAT);
        pHero->pEquip[0] = apWorn[0];
        ITEMPOOL_Free(pHat);
    }
    HEROLOOK_Dress(pHero);
    CHECK_EQ(pHero->aCostumePiece[2], ITEMDATABASE_GET(HAT)->nCostumePiece);
    CHECK_EQ(pHero->aCostumePiece[1], ITEMDATABASE_GET(PLATE)->nCostumePiece);

    /* the save file: behind another block; damaged or missing it is the default look */
    memset(aSave, 'H', sizeof aSave);
    CHECK_EQ(HEROLOOK_Save(aSave + 32), HEROLOOK_SAVE_SIZE);
    HEROLOOK_Initialize();
    HEROLOOK_Load(aSave, (int)sizeof aSave);
    CHECK(IsLook(&look) && HEROLOOK_IsCollected(ROBE));
    HEROLOOK_LoadLook(aSave, (int)sizeof aSave, &slot); /* what the save slots show */
    CHECK(memcmp(slot.aStyle, look.aStyle, sizeof slot.aStyle) == 0);
    CHECK(memcmp(slot.anWear, look.anWear, sizeof slot.anWear) == 0);
    HEROLOOK_Load(aSave, (int)sizeof aSave - 1);
    CHECK(HEROLOOK_Get()->aStyle[HEROLOOK_HAIR] == 0 && !HEROLOOK_IsCollected(ROBE));
    aSave[60] ^= 1;
    HEROLOOK_Load(aSave, (int)sizeof aSave);
    CHECK(HEROLOOK_Get()->aStyle[HEROLOOK_HAIR] == 0);
    HEROLOOK_LoadLook(aSave, (int)sizeof aSave, &slot);
    CHECK(slot.aStyle[HEROLOOK_HAIR] == 0 && slot.aStyle[HEROLOOK_SKIN] == 0 && slot.anWear[HEROLOOK_HEAD] == 0);
    HEROLOOK_Load(aSave, 0);
    CHECK(HEROLOOK_Get()->anWear[HEROLOOK_HEAD] == HEROLOOK_AS_WORN);

    /* nonsense is not taken */
    look.aStyle[HEROLOOK_SKIN] = 200;
    look.anWear[HEROLOOK_HEAD] = PLATE;
    look.anWear[HEROLOOK_BODY] = 30000;
    HEROLOOK_Set(&look);
    CHECK(HEROLOOK_Get()->aStyle[HEROLOOK_SKIN] == 0);
    CHECK(HEROLOOK_Get()->anWear[HEROLOOK_HEAD] == 0 && HEROLOOK_Get()->anWear[HEROLOOK_BODY] == 0);
    HEROLOOK_Initialize();
    CHAR_UpdateCostumePieceIndex(pHero);
    if (pNpc != NULL)
        CHARSYSTEM_Free(pNpc);
}

/* ---- the party: its members walk through each other ----------------------------------- */

/* pixels that two characters of 16x16 share in the direction where they share less */
static int GetOverlap(const CHAR *p1, const CHAR *p2)
{
    return MATH_Max(16 - MATH_Max(abs(p1->nX - p2->nX), abs(p1->nY - p2->nY)), 0);
}

/* Walls above and below the row of s_nY and, if bEnds, at both ends; bOn 0 takes them away */
static void SetCorridor(int bOn, int bEnds)
{
    static uint8_t s_aSaved[3][9];

    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 9; k++) {
            uint8_t *pCell = &MAP_nBaseInfo[(s_nY >> 4) + i - 1][(s_nX >> 4) + k - 4];

            if (!bOn) {
                *pCell = s_aSaved[i][k];
                continue;
            }
            s_aSaved[i][k] = *pCell;
            if (i != 1 || (bEnds && k % 8 == 0))
                *pCell |= MAP_INFO_BLOCK;
        }
    }
}

static void CheckPartyWalk(void)
{
    CHAR *pHero = s_apHero[0], *p1 = s_apHero[1], *p2 = s_apHero[2], *pOther = s_apHero[3], *pMonster;
    int nX, nLife, bNear = 0, nMoved = 0, nHits = 0;

    for (int i = 0; i < CHAR_CLASS_COUNT; i++) {
        s_apHero[i]->nLife = CHAR_GetAttr(s_apHero[i], CHAR_ATTR_MAX_HP); /* some have fallen */
        CHAR_SetSituation(s_apHero[i], CHAR_STATE_EVENT); /* out of the way */
    }
    PARTY_SetMember(0, pHero);
    PARTY_SetMember(1, p1);
    PARTY_SetMember(2, p2);

    /* the keys: straight through somebody who stands there, without a stop or a push */
    CHAR_SetSituation(p2, CHAR_STATE_EVENT);
    Place(pHero, s_nX - 32, s_nY);
    Place(p1, s_nX, s_nY);
    for (int i = 1; i <= 8; i++) {
        Tick(DIR_RIGHT);
        CHECK_EQ(pHero->nX, s_nX - 32 + i * 8);
        CHECK_EQ(pHero->nY, s_nY);
        if (i <= 6) {
            CHECK_EQ(p1->nX, s_nX);
            CHECK_EQ(p1->nY, s_nY);
        }
    }

    /* somebody else blocks as ever, for both ways to walk */
    CHAR_SetSituation(p1, CHAR_STATE_EVENT);
    SetCorridor(1, 0);
    Place(pHero, s_nX - 32, s_nY);
    Place(pOther, s_nX, s_nY);
    CHAR_SetSituation(pOther, CHAR_STATE_NORMAL);
    CHECK(!CHAR_SearchPathAsLocation(pHero, s_nX + 48, s_nY, 0));
    for (int i = 0; i < 8; i++)
        Tick(DIR_RIGHT);
    CHECK_EQ(GetOverlap(pHero, pOther), 0);
    CHECK(pHero->nX < s_nX);
    CHAR_SetSituation(pOther, CHAR_STATE_EVENT);

    /* a path leads through a member if there is no other way */
    Place(pHero, s_nX, s_nY);
    Place(p1, s_nX - 48, s_nY);
    CHECK(CHAR_SearchPathAsLocation(p1, s_nX + 48, s_nY, 0));
    CHECK(!CHAR_SearchPathAsLocation(p1, s_nX, s_nY, 0)); /* but not to where one stands */
    CHAR_RemovePath(p1);

    /* both come after the hero in the narrow way, do not end in one place and come to rest */
    Place(p1, s_nX - 40, s_nY);
    Place(p2, s_nX - 64, s_nY);
    Place(pHero, s_nX + 64, s_nY);
    for (int i = 0; i < 80; i++) {
        const int nX1 = p1->nX, nX2 = p2->nX;

        Tick(-1);
        if (i >= 50)
            nMoved += abs(p1->nX - nX1) + abs(p2->nX - nX2);
    }
    printf("party in a narrow way: hero %d, %d and %d\n", pHero->nX, p1->nX, p2->nX);
    CHECK_EQ(nMoved, 0);
    CHECK_EQ(GetOverlap(p1, p2) + GetOverlap(p1, pHero) + GetOverlap(p2, pHero), 0);
    CHECK(p1->nX > s_nX && p2->nX > s_nX - 16);

    /* the hero turns round and gets out past both, at his full speed */
    nX = pHero->nX;
    for (int i = 1; i <= 15; i++) {
        Tick(DIR_LEFT);
        CHECK_EQ(pHero->nX, nX - i * 8);
    }
    SetCorridor(0, 0);

    /* who stands in one place steps apart, both others too */
    Place(pHero, s_nX, s_nY);
    Place(p1, s_nX, s_nY);
    Place(p2, s_nX, s_nY);
    for (int i = 0; i < 40; i++)
        Tick(-1);
    printf("party apart: hero %d,%d and %d,%d and %d,%d\n", pHero->nX, pHero->nY, p1->nX, p1->nY, p2->nX, p2->nY);
    CHECK_EQ(pHero->nX, s_nX);
    CHECK_EQ(GetOverlap(p1, p2) + GetOverlap(p1, pHero) + GetOverlap(p2, pHero), 0);

    /* in a narrow way a member gets to the enemy although the hero stands before it */
    CHAR_SetSituation(p2, CHAR_STATE_EVENT);
    pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, 3);
    CHECK(pMonster != NULL);
    if (pMonster != NULL) {
        SetCorridor(1, 1);
        Place(pHero, s_nX + 24, s_nY);
        Place(pMonster, s_nX + 48, s_nY);
        Place(pOther, s_nX - 48, s_nY); /* the knight's reach is that of a sword */
        CHAR_SetSituation(p1, CHAR_STATE_EVENT);
        PARTY_SetMember(1, pOther);
        nLife = pMonster->nLife = 10000;
        CHAR_BeginAction(pOther, pOther->pDefaultAttack, pMonster);
        for (int i = 0; i < 60; i++) {
            pHero->nLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
            pOther->nLife = CHAR_GetAttr(pOther, CHAR_ATTR_MAX_HP);
            pMonster->nX = (int16_t)(s_nX + 48);
            Tick(-1);
            bNear |= CHAR_GetDistance(pOther, pMonster) <= CHAR_GetActDistance(pOther, pOther->pDefaultAttack);
            nHits += pMonster->nLife < nLife;
            nLife = pMonster->nLife;
        }
        printf("fight past the hero: at %d, %d hits\n", pOther->nX - s_nX, nHits);
        CHECK(bNear);
        CHECK(nHits > 0);
        CHECK(GetOverlap(pOther, pMonster) == 0);
        SetCorridor(0, 0);

        /* where there is room, two who run at an enemy from one place do not strike from one place */
        CHAR_SetSituation(pHero, CHAR_STATE_EVENT);
        PARTY_SetMember(2, s_apHero[5]);
        for (int d = 0; d < 2; d++) {
            Place(pMonster, s_nX + 48, s_nY);
            Place(pOther, s_nX - 48, s_nY);
            Place(s_apHero[5], s_nX - 48 - d * 8, s_nY);
            CHAR_BeginAction(pOther, pOther->pDefaultAttack, pMonster);
            CHAR_BeginAction(s_apHero[5], s_apHero[5]->pDefaultAttack, pMonster);
            for (int i = 0; i < 40; i++) {
                pOther->nLife = CHAR_GetAttr(pOther, CHAR_ATTR_MAX_HP);
                s_apHero[5]->nLife = CHAR_GetAttr(s_apHero[5], CHAR_ATTR_MAX_HP);
                pMonster->nX = (int16_t)(s_nX + 48);
                pMonster->nY = (int16_t)s_nY;
                pMonster->nLife = 10000;
                Tick(-1);
            }
            printf("party at an enemy: %d,%d and %d,%d\n", pOther->nX - s_nX, pOther->nY - s_nY,
                   s_apHero[5]->nX - s_nX, s_apHero[5]->nY - s_nY);
            CHECK_EQ(GetOverlap(pOther, s_apHero[5]), 0);
            CHECK(CHAR_GetDistance(pOther, pMonster) <= CHAR_GetActDistance(pOther, pOther->pDefaultAttack));
            CHECK(CHAR_GetDistance(s_apHero[5], pMonster) <=
                  CHAR_GetActDistance(s_apHero[5], s_apHero[5]->pDefaultAttack));
        }
        CHARSYSTEM_Free(pMonster);
        CHAR_StopCombat(s_apHero[5]);
        CHAR_StopCombat(pOther);
        CHAR_StopCombat(pHero);
    }
    PARTY_Initialize();
    PLAYER_InitializeHate();
    for (int i = 1; i < CHAR_CLASS_COUNT; i++)
        CHAR_SetSituation(s_apHero[i], CHAR_STATE_EVENT);
}

static int Scene_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    InitGame();
    MAP_nID = -1;
    MAP_Load(s_nMap, 0);
    CHECK(MAP_nID == s_nMap);
    MakeHeroes();
    if (s_nFailed != 0)
        return -1;
    PLAYER_SetMainPlayer(s_apHero[0]);
    PLAYER_SetActivePlayer(s_apHero[0]);
    CHECK(FindPlace(s_apHero[0], &s_nX, &s_nY));
    CheckWalk(s_apHero[0]);
    CheckPath(s_apHero[0]);
    CheckWhistSpeed(s_apHero[0]);
    CheckBuff(s_apHero[0]);
    CheckFight(s_apHero[0]);
    CheckItems();
    CheckFairyFlight();
    CheckAutoAssist();
    CheckFairies();
    CheckSoundsEnd();
    CheckSkills();
    CheckSkillCap();
    CheckSkillDamage();
    CheckSkillGrowth();
    CheckDemonShield();
    CheckMercenaries();
    CheckLook(s_apHero[0]);
    CheckPartyWalk();
    for (int i = 0; i < CHAR_CLASS_COUNT; i++)
        Place(s_apHero[i], s_nX - 80 + i * 32, s_nY);
    CHAR_AddLife(s_apHero[0], 10000);
    MAP_bFocusMove = 0;
    MAP_SetFocus(s_nX, s_nY);
    return s_nFailed != 0 ? -1 : 0;
}

static void Scene_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
    for (int i = 1; i < CHAR_CLASS_COUNT; i++) { /* the last three walk in place */
        CHAR_SetDirection(s_apHero[i], i & 3);
        if (i >= 3 && !CHAR_IsCurrentActionWalk(s_apHero[i]))
            CHAR_SetActionID(s_apHero[i], ACT_WALK, NULL);
    }
    if (s_nFrame < 40)
        CHAR_Process(s_apHero[0]);
    s_nFrame++;
    GRPX_Start();
    MAP_DrawBase();
    EFFECTSYSTEM_DrawGround();
    MAP_DrawLayer();
    MAP_DrawTopLayer();
    EFFECTSYSTEM_DrawTop();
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
    app.title = "test_char";
    app.init = Scene_Init;
    app.update = Scene_Update;
    nResult = plat_run(&app, &cfg);
    return s_nFailed != 0 ? 1 : nResult;
}
