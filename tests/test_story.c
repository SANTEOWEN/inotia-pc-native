/* test_story.c - the story in the running game: every event, every quest, and
 * the way from the new game to the ending.
 *
 *   test_story --data RAW_DIR --save DIR --frames 1
 *
 * RAW_DIR is the output of "assetx --raw". Starts the game as main.c does and
 * then runs MainProcess frame by frame without waiting. INOTIA_TEST_STORY names
 * the part to run; with INOTIA_TEST_STORY_LOOT auto loot is on, with
 * INOTIA_TEST_STORY_SCROLL the hero goes to a village and back all the time. Exits 77 (skipped) when RAW_DIR has no packs. */
#include "game/char/char.h"
#include "game/char/element.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/maptrash.h"
#include "game/event/event.h"
#include "game/event/trial.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/questreward.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/hud/instantmsg.h"
#include "game/monster/gensystem.h"
#include "game/state/clet.h"
#include "game/state/gameplay.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/securevar.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"
#include "platform/platform.h"
#include "cs_internal.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_nFailed;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);     \
            s_nFailed++;                                                                 \
        }                                                                                \
    } while (0)

/* ---- driving the game -------------------------------------------------------- */

static CS_Timer s_Timer;

/* The clock goes with the frames: ITEM.nUID holds minutes and a count that
 * starts again after 1024 items, so two things on the ground were taken for
 * one another when hours of play passed in half a minute. */
#define FRAME_MS 66
static int64_t s_nClock = 1700000000000ll;

int64_t __wrap_CS_knlCurrentTime(void);
int64_t __wrap_CS_knlCurrentTime(void)
{
    return s_nClock;
}

static int s_bLoot; /* a fairy is out: more things than the scripts give */

static void Frame(void)
{
    if (!s_bLoot)
        FAIRY_SetActive(FAIRY_NONE);
    else if (FAIRY_GetCount() == 0)
        FAIRY_Give(FAIRY_BLUE);
    s_nClock += FRAME_MS;
    APPINFO_nTimer = 1;
    MainProcess(&s_Timer, NULL);
}

/* As the platform layer does it; needed until the main menu is there */
static void SlowFrame(void)
{
    const int64_t nEnd = (int64_t)g_nGlobalFrame + 1;

    APPINFO_nTimer = 1;
    for (int i = 0; i < 100 && (int64_t)g_nGlobalFrame < nEnd; i++) {
        SDL_Delay(2);
        s_nClock += 2;
        Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeProcess();
        cs_render_requested(1);
    }
}


/* Drawing is what takes the time; without it a frame is some 20 times faster.
 * The linker sends these calls here (-Wl,--wrap). */
static int s_bDraw = 1;
#define WRAP_DRAW(name)                                                                  \
    void __real_##name(void);                                                            \
    void __wrap_##name(void);                                                            \
    void __wrap_##name(void)                                                             \
    {                                                                                    \
        if (s_bDraw)                                                                     \
            __real_##name();                                                             \
    }
WRAP_DRAW(MAP_DrawBase)
WRAP_DRAW(MAP_DrawLayer)
WRAP_DRAW(MAP_DrawTopLayer)
WRAP_DRAW(EFFECTSYSTEM_DrawGround)
WRAP_DRAW(EFFECTSYSTEM_DrawTop)
WRAP_DRAW(WEATHERSYSTEM_Draw)
WRAP_DRAW(ACTTRANSSYSTEM_Draw)
WRAP_DRAW(INSTANTMSGSYSTEM_Draw)
WRAP_DRAW(EVTSYSTEMPorting_Draw)
WRAP_DRAW(UIPlay_Draw)
WRAP_DRAW(UIPlayPorting_Draw)
WRAP_DRAW(UIPopupMsg_Draw)
WRAP_DRAW(SGL_FrameBufferToScreen)

void __real_SGL_grpFillRect(intptr_t x, intptr_t y, intptr_t w, intptr_t h, unsigned int color);
void __wrap_SGL_grpFillRect(intptr_t x, intptr_t y, intptr_t w, intptr_t h, unsigned int color);
void __wrap_SGL_grpFillRect(intptr_t x, intptr_t y, intptr_t w, intptr_t h, unsigned int color)
{
    if (s_bDraw)
        __real_SGL_grpFillRect(x, y, w, h, color);
}

void __real_GRP_FillRect(int x, int y, int w, int h);
void __wrap_GRP_FillRect(int x, int y, int w, int h);
void __wrap_GRP_FillRect(int x, int y, int w, int h)
{
    if (s_bDraw)
        __real_GRP_FillRect(x, y, w, h);
}

void __real_gles1_glDrawArrays(unsigned nMode, int nFirst, int nCount);
void __wrap_gles1_glDrawArrays(unsigned nMode, int nFirst, int nCount);
void __wrap_gles1_glDrawArrays(unsigned nMode, int nFirst, int nCount)
{
    if (s_bDraw)
        __real_gles1_glDrawArrays(nMode, nFirst, nCount);
}

/* Hiring saves the game: not here */
int __real_SAVE_Save(void);
int __wrap_SAVE_Save(void);
int __wrap_SAVE_Save(void)
{
    return s_bDraw ? __real_SAVE_Save() : 1;
}

/* The game ends itself when a number does not match its hidden copy */
void __wrap_CS_knlExit(int nCode);
void __wrap_CS_knlExit(int nCode)
{
    fprintf(stderr, "CS_knlExit(%d)\n", nCode);
    abort();
}

/* Android's key codes, as the platform layer sends them */
#define KEY_ENTER_CODE  66
#define KEY_ESCAPE_CODE 111
#define KEY_DOWN_CODE   20

static void Key(int nCode)
{
    handleCletEvent(EVENT_KEY_PRESS, nCode, 0);
    Frame();
    handleCletEvent(EVENT_KEY_RELEASE, nCode, 0);
    Frame();
}

/* ---- where everybody lives ---------------------------------------------------- */

typedef struct PLACE {
    int16_t nMap, nX, nY; /* cells; nMap -1: nowhere */
    int16_t nEvent;       /* who has put it there; -1: always there */
} PLACE;
typedef struct PLACES {
    int   nCount;
    PLACE aPlace[24];
} PLACES;
#define CHAR_ID_MAX 700
#define MAP_COUNT   416
static PLACES  s_aHome[3][CHAR_ID_MAX]; /* by CHAR_TYPE_* and id */
static uint8_t s_aBlock[MAP_COUNT][MAP_MAX_H][MAP_MAX_W];

static void AddPlace(PLACES *pPlaces, int nMap, int nX, int nY, int nEvent)
{
    PLACE *pPlace = &pPlaces->aPlace[pPlaces->nCount];

    if (pPlaces->nCount == 24)
        return;
    pPlaces->nCount++;
    pPlace->nMap = (int16_t)nMap;
    pPlace->nX = (int16_t)nX;
    pPlace->nY = (int16_t)nY;
    pPlace->nEvent = (int16_t)nEvent;
}

/* Command k of event n, from the file through EVTSYSTEM_LoadEvent */
static EVTCMD *s_apScript[1000];
static int s_nEvents;

static void LoadScripts(void)
{
    s_nEvents = EVTINFOBASE_nRecordCount;
    for (int i = 0; i < s_nEvents; i++) {
        const int nCount = EVTINFOBASE_GET(i)->nCmdCount;

        EVTSYSTEM_Initialize();
        CHECK(EVTSYSTEM_LoadEvent(i) == (nCount > 0)); /* an empty one never begins (sic) */
        s_apScript[i] = calloc((size_t)nCount + 1, sizeof(EVTCMD));
        if (nCount > 0)
            memcpy(s_apScript[i], EVTSYSTEM_pData, (size_t)nCount * sizeof(EVTCMD));
    }
    EVTSYSTEM_Initialize();
}

static void FindHomes(void)
{
    for (int m = 0; m < MAPINFOBASE_nRecordCount; m++) {
        MAPSYSTEM_ChangeMap(m, 1, 1, 0);
        for (int y = 0; y < MAP_MAX_H; y++) {
            for (int x = 0; x < MAP_MAX_W; x++)
                s_aBlock[m][y][x] = x >= MAP_nW || y >= MAP_nH || MAP_IsBlocking(x, y);
        }
        for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            const CHAR *pChar = &CHARSYSTEM_pPool[i];

            if (pChar->nState != CHAR_STATE_FREE && pChar->nType == CHAR_TYPE_NPC)
                AddPlace(&s_aHome[CHAR_TYPE_NPC][pChar->nID], m, pChar->nX >> 4, pChar->nY >> 4, -1);
        }
        for (int i = 0; i < GENSYSTEM_POOL_SIZE; i++) {
            const GENSLOT *pSlot = &GENSYSTEM_pData[i];

            if ((pSlot->nFlags & GENSLOT_FLAG_USED) && (pSlot->nFlags & GENSLOT_FLAG_TYPE) == GENSLOT_TYPE_MONSTER)
                AddPlace(&s_aHome[CHAR_TYPE_MONSTER][pSlot->nID], m, pSlot->nX, pSlot->nY, -1);
        }
    }
    /* those an event puts somewhere for good */
    for (int n = 0; n < s_nEvents; n++) {
        int nType = 0, nID = 0;

        for (int k = 0; k < EVTINFOBASE_GET(n)->nCmdCount; k++) {
            const EVTCMD *pCmd = &s_apScript[n][k];

            if (pCmd->nOp == EVTCMD_OBJECT) {
                nType = pCmd->nP;
                nID = pCmd->nQ;
            } else if (pCmd->nOp == EVTCMD_CHARLOC_ADD) {
                AddPlace(&s_aHome[nType][nID], pCmd->nQ, (int)(pCmd->nV >> 8 & 0xff), (int)(pCmd->nV & 0xff), n);
            }
        }
    }
}

/* ---- what the scripts ask for --------------------------------------------------- */

#define QUEST_COUNT 509 /* two of ours */
#define ITEM_COUNT  1200
#define MASK(state) (1 << (state))

typedef struct MODEL {
    uint8_t aQuest[QUEST_COUNT]; /* mask of the states that are right */
    uint8_t aEvent[1000];
    int     aItem[ITEM_COUNT];
    int64_t nMoney;
    int     nChoiceQuest; /* that has given one of its rewards; 0 none */
    int     nExp; /* of the rewards */
    int     nMap;
    int     bParty; /* somebody joined or left */
    int     bBuff;  /* the wrong answer to a riddle: burns or poisons the party */
    int     nRun;
    int     anRun[64];
} MODEL;
static MODEL s_Model;

static void CountItems(int aItem[ITEM_COUNT])
{
    memset(aItem, 0, ITEM_COUNT * sizeof aItem[0]);
    for (int i = 0; i < INVEN_BAG_COUNT; i++) {
        for (int j = 0; j < INVEN_SLOT_COUNT; j++) {
            ITEM *pItem = INVEN_pItem[i][j];

            if (pItem != NULL && ITEM_GetID(pItem) < ITEM_COUNT)
                aItem[ITEM_GetID(pItem)] += ITEM_GetCumulateCount(pItem);
        }
    }
}

static int s_bWay, s_nEventsRunTotal;
static int s_anRuns[1024]; /* of each event */
static int s_bModel; /* the way: s_Model follows the game */

static CHAR *s_apParty[PARTY_MAX]; /* before the event */

static void ModelStart(void)
{
    memcpy(s_apParty, PARTY_pChar, sizeof s_apParty);
    memset(&s_Model, 0, sizeof s_Model);
    for (int i = 0; i < QUEST_COUNT; i++)
        s_Model.aQuest[i] = (uint8_t)MASK(QUESTSYSTEM_pState[i]);
    for (int i = 0; i < s_nEvents; i++)
        s_Model.aEvent[i] = (uint8_t)EVTSYSTEM_GetEventState(i);
    CountItems(s_Model.aItem);
    s_Model.nMoney = INVEN_GetMoney();
    s_Model.nMap = MAP_nID;
}

static void ModelTake(int nItem, int nCount)
{
    if (nCount < 0 || nCount > s_Model.aItem[nItem])
        nCount = s_Model.aItem[nItem];
    s_Model.aItem[nItem] -= nCount;
}

/* Quests that want nItem may be ready now, or not any more */
static void ModelItemChanged(int nItem)
{
    for (int q = 0; q < QUEST_COUNT; q++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);

        if (!(s_Model.aQuest[q] & (MASK(QUESTSTATE_GOING) | MASK(QUESTSTATE_READY))) ||
            (pInfo->nType != QUESTTYPE_COLLECT && pInfo->nType != QUESTTYPE_DELIVER))
            continue;
        for (int i = 0; i < pInfo->nCompleteCount; i++) {
            if (QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i)->nItemID == nItem)
                s_Model.aQuest[q] |= MASK(QUESTSTATE_GOING) | MASK(QUESTSTATE_READY);
        }
    }
}

static void ModelQuest(int q, int nState)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);
    const uint8_t nOld = s_Model.aQuest[q];
    const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX];
    int nRows;

    if (nOld == MASK(nState))
        return;
    if (nState == QUESTSTATE_GOING && !(nOld & MASK(QUESTSTATE_READY))) {
        for (int i = 0; i < pInfo->nPrepareCount; i++) {
            const QUESTPREPAREBASE_Record *pItem = QUESTPREPAREBASE_GET(pInfo->nPrepareStart + i);

            s_Model.aItem[pItem->nItemID] += pItem->nCount;
        }
        for (int i = 0; pInfo->nType == QUESTTYPE_DELIVER && i < pInfo->nCompleteCount; i++) {
            const QUESTCOMPLETEBASE_Record *pItem = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

            s_Model.aItem[pItem->nItemID] += pItem->nCount;
        }
        s_Model.aQuest[q] = pInfo->nType == QUESTTYPE_TALK || pInfo->nType == QUESTTYPE_DELIVER ? MASK(QUESTSTATE_READY)
                            : pInfo->nType == QUESTTYPE_COLLECT ? MASK(QUESTSTATE_READY) | MASK(QUESTSTATE_GOING)
                                                                : MASK(QUESTSTATE_GOING);
        return;
    }
    if (nState == QUESTSTATE_ENDED) {
        for (int i = 0; i < pInfo->nCompleteCount; i++) {
            const QUESTCOMPLETEBASE_Record *pItem = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

            if (pInfo->nType == QUESTTYPE_COLLECT || pInfo->nType == QUESTTYPE_DELIVER)
                ModelTake(pItem->nItemID,
                          ITEMCLASSBASE_GET(ITEMDATABASE_GET(pItem->nItemID)->nItemClass)->nFlags & ITEMCLASS_QUEST
                              ? -1 : pItem->nCount);
        }
        nRows = QUESTREWARD_GetRows(q, PLAYER_pMainPlayer, apRow);
        if (QUESTREWARD_IsChoice(q)) { /* chance has not decided yet: CheckModel */
            s_Model.nChoiceQuest = q;
            nRows = 0;
        }
        for (int i = 0; i < nRows; i++) {
            const QUESTREWARDBASE_Record *pReward = apRow[i];

            if (pReward->nItemID == 0)
                s_Model.nMoney += pReward->nCount;
            else
                s_Model.aItem[pReward->nItemID] += pReward->nCount;
        }
        s_Model.nExp += pInfo->nRewardExp;
        if (pInfo->nFlags & QUESTFLAG_REPEAT)
            nState = QUESTSTATE_NONE;
    }
    s_Model.aQuest[q] = (uint8_t)MASK(nState);
}

/* An event begins: everything its script does to the state of the game */
static void ModelEvent(int n)
{
    if (getenv("INOTIA_TEST_STORY_LOG") != NULL)
        printf("event %d on map %d\n", n, MAP_nID);
    if (s_Model.nRun < 64)
        s_Model.anRun[s_Model.nRun] = n;
    s_Model.nRun++;
    for (int k = 0; k < EVTINFOBASE_GET(n)->nCmdCount; k++) {
        const EVTCMD *pCmd = &s_apScript[n][k];

        switch (pCmd->nOp) {
        case EVTCMD_QUEST:
            ModelQuest(pCmd->nQ, pCmd->nP);
            break;
        case EVTCMD_QUEST_EVENT:
            s_Model.aQuest[pCmd->nQ] |= MASK(QUESTSTATE_READY);
            break;
        case EVTCMD_MAP:
            s_Model.nMap = pCmd->nQ;
            break;
        case EVTCMD_ITEM:
            s_Model.aItem[pCmd->nQ] += pCmd->nP;
            ModelItemChanged(pCmd->nQ);
            break;
        case EVTCMD_TAKE:
            if (pCmd->nQ == 0) {
                s_Model.nMoney = s_Model.nMoney > (int64_t)pCmd->nV ? s_Model.nMoney - (int64_t)pCmd->nV : 0;
            } else {
                ModelTake(pCmd->nQ, (int)pCmd->nV);
                ModelItemChanged(pCmd->nQ);
            }
            break;
        case EVTCMD_EVENT:
            s_Model.aEvent[pCmd->nQ] = pCmd->nP != 0;
            break;
        case EVTCMD_CLEAR_QUESTS:
            for (int q = 0; q < QUEST_COUNT; q++) {
                if ((s_Model.aQuest[q] & (MASK(QUESTSTATE_GOING) | MASK(QUESTSTATE_READY))) &&
                    !(QUESTGROUPBASE_GET(QUESTINFOBASE_GET(q)->nGroupID)->nFlags & 1)) {
                    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);

                    s_Model.aQuest[q] = MASK(QUESTSTATE_NONE);
                    for (int i = 0; i < pInfo->nCompleteCount && (pInfo->nType == QUESTTYPE_COLLECT ||
                                                                  pInfo->nType == QUESTTYPE_DELIVER); i++)
                        ModelTake(QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i)->nItemID, -1);
                }
            }
            break;
        case EVTCMD_JOIN:
        case EVTCMD_LEAVE:
        case EVTCMD_HERO:
            s_Model.bParty = 1;
            break;
        case EVTCMD_BUFF:
            s_Model.bBuff = 1;
            break;
        default:
            break;
        }
    }
    if (!(EVTINFOBASE_GET(n)->nFlags & EVTINFO_REPEAT))
        s_Model.aEvent[n] = 1;
}

/* EVTSYSTEM_SetReady comes here when an event begins */
void __real_GAMESTATE_SetState(int nState);
void __wrap_GAMESTATE_SetState(int nState);
void __wrap_GAMESTATE_SetState(int nState)
{
    __real_GAMESTATE_SetState(nState);
    if (nState == GAMESTATE_EVENT && s_nEvents > 0) {
        if (s_bWay && !s_bModel) {
            ModelStart();
            s_bModel = 1;
        }
        s_nEventsRunTotal++;
        s_anRuns[EVTSYSTEM_nID]++;
        ModelEvent(EVTSYSTEM_nID);
    }
}

enum { WAY_PLAY, WAY_SKIP };

/* ---- checks ----------------------------------------------------------------------- */

static char s_szWhat[128]; /* the event and the way it is run */
static int s_nBad;

#define BAD(...)                                                                         \
    do {                                                                                 \
        fprintf(stderr, "%s: ", s_szWhat);                                               \
        fprintf(stderr, __VA_ARGS__);                                                    \
        fprintf(stderr, "\n");                                                           \
        s_nBad++;                                                                        \
        s_nFailed++;                                                                     \
    } while (0)

static void CheckModel(void)
{
    static int aItem[ITEM_COUNT];

    for (int q = 0; q < QUEST_COUNT; q++) {
        if (!(s_Model.aQuest[q] >> QUESTSYSTEM_pState[q] & 1))
            BAD("quest %d has state %d, not of the mask %#x", q, QUESTSYSTEM_pState[q], s_Model.aQuest[q]);
        if ((QUESTSYSTEM_Find(q) >= 0) != (QUESTSYSTEM_pState[q] == QUESTSTATE_GOING || QUESTSYSTEM_pState[q] == QUESTSTATE_READY))
            BAD("quest %d in state %d %s in the pool", q, QUESTSYSTEM_pState[q], QUESTSYSTEM_Find(q) >= 0 ? "is" : "is not");
    }
    for (int i = 0; i < s_nEvents; i++) {
        if (EVTSYSTEM_GetEventState(i) != s_Model.aEvent[i])
            BAD("the state of event %d is %d", i, EVTSYSTEM_GetEventState(i));
    }
    if (s_Model.nChoiceQuest != 0) {
        const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX];

        if (QUESTREWARD_GetGiven(s_Model.nChoiceQuest, PLAYER_pMainPlayer, apRow) != 1)
            BAD("quest %d did not choose", s_Model.nChoiceQuest);
        s_Model.aItem[apRow[0]->nItemID] += apRow[0]->nCount;
    }
    CountItems(aItem);
    for (int i = 1; i < ITEM_COUNT; i++) {
        if (s_bLoot ? aItem[i] < s_Model.aItem[i] : aItem[i] != s_Model.aItem[i])
            BAD("there are %d of item %d, not %d", aItem[i], i, s_Model.aItem[i]);
    }
    if (s_bLoot ? INVEN_GetMoney() < s_Model.nMoney : INVEN_GetMoney() != s_Model.nMoney)
        BAD("money %lld, not %lld", (long long)INVEN_GetMoney(), (long long)s_Model.nMoney);
    if (MAP_nID != s_Model.nMap)
        BAD("on map %d, not %d", MAP_nID, s_Model.nMap);
}

static int s_nLife, s_nMaxLife, s_nLevel;

/* A script that began for this check put somebody on cell x, y. Some that hang
 * on whom one talks to can begin on another map than they were written for, one
 * counts wrongly: then the cell is not on the map (sic) */
static int IsPlaced(const CHAR *pChar)
{
    for (int i = 0; i < s_Model.nRun && i < 64; i++) {
        const int n = s_Model.anRun[i];

        for (int k = 0; k < EVTINFOBASE_GET(n)->nCmdCount; k++) {
            const EVTCMD *pCmd = &s_apScript[n][k];

            if (pCmd->nP == pChar->nType && pCmd->nQ == pChar->nID && (int)(pCmd->nV >> 8 & 0xff) == pChar->nX >> 4 &&
                (int)(pCmd->nV & 0xff) == pChar->nY >> 4)
                return 1;
        }
    }
    return 0;
}

/* The game goes on as before the event */
static void CheckControl(int nWay)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    /* the last event had bars; the others leave the party and the view alone */
    const int bScene = s_Model.nRun > 0 && !(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_INPLAY);
    int nFX, nFY;

    if (GAMESTATE_nState != GAMESTATE_PLAY || EVTSYSTEM_nState != EVTSTATE_NONE)
        BAD("game state %d, event state %d", GAMESTATE_nState, EVTSYSTEM_nState);
    if (pHero == NULL || PLAYER_pActivePlayer != pHero) {
        BAD("the hero is not the active player");
        return;
    }
    /* on the way through the story monsters may beat him just as the event ends */
    if (s_bWay && pHero->nState == CHAR_STATE_DYING && pHero->nLife <= 0)
        return;
    /* a skip may leave him fading in (sic); CheckActors sees to the end of it */
    if (pHero->nControl != CHAR_CONTROL_PLAYER ||
        (pHero->nState != CHAR_STATE_NORMAL && !(nWay == WAY_SKIP && pHero->nState == CHAR_STATE_FADE_IN)))
        BAD("the hero has control %d, state %d", pHero->nControl, pHero->nState);
    if (pHero->nX < 0 || pHero->nY < 0 || pHero->nX >= MAP_nW * 16 || pHero->nY >= MAP_nH * 16 ||
        MAP_IsBlocking(pHero->nX >> 4, pHero->nY >> 4))
        BAD("the hero stands at %d,%d of map %d", pHero->nX >> 4, pHero->nY >> 4, MAP_nID);
    if (!s_Model.bParty) {
        for (int i = 0; i < PARTY_MAX; i++) {
            if (PARTY_pChar[i] != s_apParty[i])
                BAD("the party has changed at %d", i);
        }
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pChar = PARTY_GetMember(i);

        if (pChar == NULL || pChar == pHero)
            continue;
        if (pChar->nState != CHAR_STATE_NORMAL || pChar->nControl != CHAR_CONTROL_AI || pChar->nLife <= 0)
            BAD("member %d (%d/%d) has state %d, control %d, life %d", i, pChar->nType, pChar->nID, pChar->nState,
                pChar->nControl, pChar->nLife);
        if (bScene && (abs(pChar->nX - pHero->nX) > 64 || abs(pChar->nY - pHero->nY) > 64))
            BAD("member %d is at %d,%d, the hero at %d,%d", i, pChar->nX, pChar->nY, pHero->nX, pHero->nY);
    }
    if (EVTSYSTEM_pData != NULL || EVTSYSTEM_pText != NULL)
        BAD("the event is still loaded");
    if (SURFACE_nType != SURFACE_NONE)
        BAD("the screen is still covered (%d)", SURFACE_nType);
    if (MAP_bFocusMove)
        BAD("the view still glides");
    nFX = MAP_nFocusX;
    nFY = MAP_nFocusY;
    MAP_SetFocus(pHero->nX, pHero->nY);
    if (bScene && (MAP_nFocusX != nFX || MAP_nFocusY != nFY))
        BAD("the view is at %d,%d, not %d,%d", nFX, nFY, MAP_nFocusX, MAP_nFocusY);
    if (!UIPlayPorting_bDrawFlag)
        BAD("the interface is not shown");
}

/* Some frames later everybody has come to rest */
static void CheckActors(void)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState == CHAR_STATE_FREE)
            continue;
        if (pChar->nMercenarySlot >= 0 && CHAR_GetPartyIndex(pChar) == -1)
            continue; /* made room for somebody of the story; hidden until the map changes */
        if (pChar->nState == CHAR_STATE_EVENT && pChar->nEventState == 2 && CHAR_GetPartyIndex(pChar) == -1)
            continue; /* somebody of the story who has left; the same */
        if (pChar->nX == 0x800 && pChar->nY == 0x800 && CHAR_GetPartyIndex(pChar) == -1)
            continue; /* made by a command although it was not there, and never placed (sic) */
        if (pChar->nState == CHAR_STATE_FADE_IN && pChar->nType == CHAR_TYPE_MONSTER && pChar->nStateFrame < 10)
            continue; /* GENSYSTEM_Process has just brought it back */
        if (pChar->nState == CHAR_STATE_FADE_IN || pChar->nState == CHAR_STATE_FADE_OUT ||
            pChar->nState == CHAR_STATE_VANISH || pChar->nState == CHAR_STATE_EVENT || pChar->nState > CHAR_STATE_REVIVE)
            BAD("%d/%d is left in state %d", pChar->nType, pChar->nID, pChar->nState);
        if (pChar->nControl != (pChar == PLAYER_pActivePlayer ? CHAR_CONTROL_PLAYER : CHAR_CONTROL_AI))
            BAD("%d/%d is left with control %d", pChar->nType, pChar->nID, pChar->nControl);
        if (pChar->nX < 0 || pChar->nY < 0 || pChar->nX >= MAP_nW * 16 || pChar->nY >= MAP_nH * 16) {
            if (s_bWay && pChar->nX >= 0 && pChar->nY >= 0 && IsPlaced(pChar))
                continue;
            BAD("%d/%d is at %d,%d of map %d", pChar->nType, pChar->nID, pChar->nX, pChar->nY, MAP_nID);
        }
    }
}

/* ---- a state for an event ------------------------------------------------------------ */

static uint8_t s_abDone[1000]; /* the event has been run to its end */
static int16_t s_anEndMap[1000]; /* where; -1 not yet */

static CHAR *Hire(int nSeal)
{
    ITEM *pItem = ITEMSYSTEM_CreateItem(nSeal);
    CHAR *pChar;

    CHECK(INVEN_SaveItem(pItem));
    pChar = MERCENARYSYSTEM_MakeMercenary(pItem);

    CHECK(pChar != NULL);
    if (pChar != NULL)
        MERCENARYSYSTEM_IncludeParty(pChar);
    return pChar;
}

static void NewGame(int nClass)
{
    GAME_Exit();
    MAINMENU_bMasterMode = getenv("INOTIA_TEST_MASTER") != NULL;
    GAME_StartNewGame(0, nClass, "Hero");
    EVTSYSTEM_Initialize();
    SURFACE_nType = SURFACE_NONE;
}

/* To the free cell of map nMap next to nX, nY; bOthers: people do not count */
static void GoTo(int nMap, int nX, int nY, int bOthers)
{
    int nBest = 1 << 30, nBX = nX, nBY = nY;
    const CHAR *pBlock;

    MAPSYSTEM_ChangeMap(nMap, nX < 1 ? 1 : nX, nY < 1 ? 1 : nY, 0);
    for (int y = 0; y < MAP_nH; y++) {
        for (int x = 0; x < MAP_nW; x++) {
            const int d = (x - nX) * (x - nX) + (y - nY) * (y - nY);

            if (d >= nBest || MAP_IsBlockingByPixel(x * 16 + 8, y * 16 + 8))
                continue;
            pBlock = CHARSYSTEM_GetCharacterBlock(PLAYER_pMainPlayer, 0, 0, x * 16 + 8, y * 16 + 8);
            if (pBlock == NULL || bOthers || CHAR_GetPartyIndex(pBlock) != -1) {
                nBest = d;
                nBX = x;
                nBY = y;
            }
        }
    }
    MAPSYSTEM_ChangeMap(nMap, nBX, nBY, 0);
}

/* As if quest q had come to nState */
static void PutQuest(int q, int nState)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);

    if (nState == QUESTSTATE_GOING || nState == QUESTSTATE_READY) {
        QUESTSYSTEM_Add(q);
        for (int i = 0; nState == QUESTSTATE_READY && i < pInfo->nCompleteCount; i++) {
            const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

            if (pInfo->nType == QUESTTYPE_COLLECT || pInfo->nType == QUESTTYPE_DELIVER)
                INVEN_SaveItemData(pWant->nItemID, pWant->nCount);
            else if (i < QUEST_COUNT_MAX)
                QUESTSYSTEM_FindQuest(q)->aCount[i] = (uint8_t)pWant->nCount;
        }
    }
    QUESTSYSTEM_pState[q] = (uint8_t)nState;
}

static const EVTCONDBASE_Record *FindCond(int n, int nType)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);

    for (int i = 0; i < pInfo->nCondCount; i++) {
        if (EVTCONDBASE_GET(pInfo->nCondStart + i)->nType == nType)
            return EVTCONDBASE_GET(pInfo->nCondStart + i);
    }
    return NULL;
}

static int LowestState(int nMask)
{
    int n = 0;

    while (n < 3 && !(nMask >> n & 1))
        n++;
    return n;
}

/* How many cells the script of event n uses on the map it begins on that are
 * walls there */
static int CountWalls(int n, int nMap)
{
    static int s_nDepth;
    int nWalls = 0;

    if (s_nDepth > 1)
        return 0;

    for (int k = 0; k < EVTINFOBASE_GET(n)->nCmdCount && s_apScript[n][k].nOp != EVTCMD_MAP; k++) {
        const EVTCMD *pCmd = &s_apScript[n][k];
        const int x = (int)(pCmd->nV >> 8 & 0xff), y = (int)(pCmd->nV & 0xff);

        if (pCmd->nOp == EVTCMD_CHOICE) { /* goes on there with an answer */
            s_nDepth++;
            for (int m = 0; m < s_nEvents; m++) {
                if (FindCond(m, EVTCOND_CHOICE) != NULL && FindCond(m, EVTCOND_CHOICE)->nValue == pCmd->nP)
                    nWalls += CountWalls(m, nMap);
            }
            s_nDepth--;
        }
        if (pCmd->nOp != EVTCMD_PRODUCE && pCmd->nOp != EVTCMD_PRODUCE_NOW && pCmd->nOp != EVTCMD_WALK && pCmd->nOp != EVTCMD_WALK_FOCUS && pCmd->nOp != EVTCMD_PLACE &&
            pCmd->nOp != EVTCMD_PLACE_NOW && pCmd->nOp != EVTCMD_PLACE_HERO && pCmd->nOp != EVTCMD_WALK_FROM_HERO)
            continue;
        nWalls += x >= MAP_MAX_W || y >= MAP_MAX_H || s_aBlock[nMap][y][x];
    }
    return nWalls;
}

static PLACE *s_pBest;
static PLACE  s_Best;
static int    s_nBestWalls;

/* nMap: the map the quest names, the best there is; or -1 */
static void TryPlace(int n, const PLACE *pPlace, int nMap)
{
    const int nWalls = pPlace->nMap == nMap ? -1 : CountWalls(n, pPlace->nMap);

    if (pPlace->nEvent >= n)
        return;
    /* the last place an earlier event has given somebody counts most */
    if (s_pBest == NULL || nWalls < s_nBestWalls || (nWalls == s_nBestWalls && pPlace->nEvent > s_Best.nEvent)) {
        s_Best = *pPlace;
        s_pBest = &s_Best;
        s_nBestWalls = nWalls;
    }
}

static void TryPlaces(int n, int nType, int nID, int nMap)
{
    if (nID < 0)
        return;
    for (int i = 0; i < s_aHome[nType][nID].nCount; i++)
        TryPlace(n, &s_aHome[nType][nID].aPlace[i], nMap);
}

/* Where event n happens */
static PLACE FindPlace(int n)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);
    const EVTCONDBASE_Record *pCond;
    PLACE place = { 0, 10, 10, -1 };

    s_pBest = NULL;
    for (int i = 0; i < pInfo->nCondCount; i++) {
        pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);
        if (pCond->nType == EVTCOND_LOCATION) {
            const uint32_t nArea = pCond->nValue;

            place.nMap = pCond->nParam;
            place.nX = (int16_t)(((nArea >> 24) + (nArea >> 8 & 0xff)) / 2);
            place.nY = (int16_t)(((nArea >> 16 & 0xff) + (nArea & 0xff)) / 2);
            return place;
        }
        if (pCond->nType == EVTCOND_TALK || pCond->nType == EVTCOND_ITEM || pCond->nType == EVTCOND_LIFE)
            TryPlaces(n, pCond->nParam, (int)pCond->nValue, -1);
    }
    if (s_pBest != NULL)
        return s_Best;
    for (int m = 0; m < s_nEvents && FindCond(n, EVTCOND_CHOICE) != NULL; m++) { /* where the choice was given */
        for (int k = 0; k < EVTINFOBASE_GET(m)->nCmdCount; k++) {
            if (s_apScript[m][k].nOp != EVTCMD_CHOICE || s_apScript[m][k].nP != (int)FindCond(n, EVTCOND_CHOICE)->nValue ||
                FindCond(m, EVTCOND_CHOICE) != NULL)
                continue;
            if (s_anEndMap[m] < 0)
                return FindPlace(m);
            place.nMap = s_anEndMap[m];
            place.nEvent = -2;
            TryPlace(n, &place, -1);
        }
    }
    if (s_pBest != NULL)
        return s_Best;
    for (int i = 0; i < pInfo->nCondCount; i++) { /* something about a quest was done just now */
        const QUESTINFOBASE_Record *pQuest;
        int nState;

        pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);
        if (pCond->nType != EVTCOND_QUEST)
            continue;
        pQuest = QUESTINFOBASE_GET(pCond->nValue);
        nState = LowestState(pCond->nParam);
        if (nState == QUESTSTATE_READY && pQuest->nCompleteCount > 0 &&
            (pQuest->nType == QUESTTYPE_KILL || pQuest->nType == QUESTTYPE_OBJECT)) {
            TryPlaces(n, pQuest->nType == QUESTTYPE_KILL ? CHAR_TYPE_MONSTER : CHAR_TYPE_NPC,
                      QUESTCOMPLETEBASE_GET(pQuest->nCompleteStart)->nItemID, -1);
        }
        for (int m = 0; m < n; m++) { /* or an event has just left it so */
            for (int k = 0; k < EVTINFOBASE_GET(m)->nCmdCount; k++) {
                if (s_anEndMap[m] >= 0 && s_apScript[m][k].nOp == EVTCMD_QUEST &&
                    s_apScript[m][k].nQ == (int)pCond->nValue) {
                    place.nMap = s_anEndMap[m];
                    place.nEvent = (int16_t)m;
                    TryPlace(n, &place, -1);
                }
            }
        }
        TryPlaces(n, CHAR_TYPE_NPC, pQuest->nNpcID, pQuest->nMapLink);
    }
    for (int m = n - 1; m >= 0 && (s_pBest == NULL || s_nBestWalls > 0) && n - m < 12; m--) {
        if (s_anEndMap[m] >= 0) { /* goes on from another event */
            place.nMap = s_anEndMap[m];
            place.nEvent = -2;
            TryPlace(n, &place, -1);
        }
    }
    return s_pBest != NULL ? s_Best : place;
}

/* Brings the game to where event n can happen and lets it happen; the event
 * that has begun, or -1. abOff: events that have happened before. */
static int Provoke(int n, int nWay, const uint8_t *abOff)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);
    const EVTCONDBASE_Record *pCond;
    const PLACE place = FindPlace(n);
    int nWhen = EVTWHEN_QUEST;
    CHAR *pHero, *pOther;

    NewGame(n % 6);
    pHero = PLAYER_pMainPlayer;
    for (int i = 1; i < INVEN_BAG_QUEST; i++)
        INVEN_pBagSlot[i] = ITEMSYSTEM_CreateItem(ITEM_GetID(INVEN_pBagSlot[0]));
    INVEN_AddMoney(10000);
    for (int i = 0; i < s_nEvents; i++) {
        if (abOff[i])
            EVTSYSTEM_SetEventState(i, 1);
    }
    for (int i = 0; i < pInfo->nCondCount; i++) {
        pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);
        if (pCond->nType == EVTCOND_QUEST)
            PutQuest((int)pCond->nValue, LowestState(pCond->nParam));
        else if (pCond->nType == EVTCOND_EVENT)
            EVTSYSTEM_SetEventState((int)pCond->nValue, pCond->nParam);
    }
    for (int i = 0; i < s_nEvents; i++) { /* these have happened when the quests came so far */
        if (i != n && EVTSYSTEM_CheckCondition(i, EVTWHEN_QUEST) && !(EVTINFOBASE_GET(i)->nFlags & EVTINFO_REPEAT))
            EVTSYSTEM_SetEventState(i, 1);
    }
    for (int k = 0; k < pInfo->nCmdCount; k++) { /* what it takes is there */
        const EVTCMD *pCmd = &s_apScript[n][k];

        if (pCmd->nOp == EVTCMD_TAKE && pCmd->nQ != 0 && INVEN_GetItemCount(pCmd->nQ) < (int)pCmd->nV)
            INVEN_SaveItemData(pCmd->nQ, (int)pCmd->nV - INVEN_GetItemCount(pCmd->nQ));
    }
    SV_TSkillPointSet(CHAR_GetSkillPoint(pHero)); /* GAMESTATE_PLAY does it */
    SV_TStatPointSet(CHAR_GetStatusPoint(pHero));
    if (MAPINFOBASE_GET(place.nMap)->nLevel > 1)
        CHAR_SetLevel(pHero, MAPINFOBASE_GET(place.nMap)->nLevel);
    Hire(42 + n % 5);
    if (nWay == WAY_SKIP)
        Hire(43 + n % 5);
    /* somebody in the way there is gone when the story comes to it */
    GoTo(place.nMap, place.nX, place.nY, FindCond(n, EVTCOND_LOCATION) != NULL);
    for (int i = 0; i < PARTY_MAX; i++) {
        s_apParty[i] = PARTY_pChar[i];
        if (s_apParty[i] != NULL)
            s_apParty[i]->nLife = CHAR_GetAttr(s_apParty[i], CHAR_ATTR_MAX_HP);
    }
    s_nMaxLife = CHAR_GetAttr(pHero, CHAR_ATTR_MAX_HP);
    s_nLife = pHero->nLife;
    s_nLevel = pHero->nLevel;
    GAMESTATE_SetState(GAMESTATE_PLAY);
    INSTANTMSGSYSTEM_Unload();
    UIPopupMsg_bOn = 0;

    if (pInfo->nCondCount == 0 || EVTCONDBASE_GET(pInfo->nCondStart)->nType == 5) { /* 5: GAME_StartNewGame */
        ModelStart();
        EVTSYSTEM_SetReady(n);
        return EVTSYSTEM_nState != EVTSTATE_NONE ? EVTSYSTEM_nID : -1;
    }
    pCond = FindCond(n, EVTCOND_TALK);
    if (pCond != NULL) {
        nWhen = EVTWHEN_TALK;
        pOther = CHARSYSTEM_Find(CHAR_TYPE_NPC, (int)pCond->nValue);
        if (pOther == NULL) { /* an event of the story has put it there */
            pOther = CHARSYSTEM_Produce(CHAR_TYPE_NPC, (int)pCond->nValue);
            pOther->nX = pHero->nX;
            pOther->nY = (int16_t)(pHero->nY + 16);
        }
        PLAYER_pNearNPC = pOther;
    }
    pCond = FindCond(n, EVTCOND_CHOICE);
    if (pCond != NULL) {
        nWhen = EVTWHEN_CHOICE;
        UICHOICE_nID = (int16_t)pCond->nValue;
        UICHOICE_nFocusIndex = (int8_t)pCond->nParam;
    }
    if (FindCond(n, EVTCOND_NPC_MENU) != NULL)
        nWhen = EVTWHEN_NPC_MENU;
    ModelStart();
    if ((pCond = FindCond(n, EVTCOND_ITEM)) != NULL || (pCond = FindCond(n, EVTCOND_LIFE)) != NULL) {
        pOther = CHARSYSTEM_Find(pCond->nParam, (int)pCond->nValue);
        if (pOther == NULL) {
            pOther = CHARSYSTEM_Produce(pCond->nParam, (int)pCond->nValue);
            CHAR_SetLevel(pOther, pHero->nLevel);
            pOther->nX = pHero->nX;
            pOther->nY = (int16_t)(pHero->nY + 16);
        }
        if (pCond->nType == EVTCOND_LIFE) {
            pOther->nLife = CHAR_GetAttr(pOther, CHAR_ATTR_MAX_HP);
            CHAR_AddLife(pOther, -(pOther->nLife * 4 / 5));
        } else {
            CHARSYSTEM_Die(pOther);
        }
    } else if ((pCond = FindCond(n, EVTCOND_LOCATION)) != NULL) {
        if (EVTSYSTEM_DoCheckLocationEvent(EVTWHEN_LOCATION, pHero->nX >> 4, pHero->nY >> 4) < 0)
            return -1;
    } else if (EVTSYSTEM_DoCheckAllEvent(nWhen) < 0) {
        return -1;
    }
    return GAMESTATE_nState == GAMESTATE_EVENT ? EVTSYSTEM_nID : -1;
}

/* ---- running an event ------------------------------------------------------------------- */

#define FRAME_LIMIT 30000

static int s_anChoice[8]; /* the answers seen: choice id */
static int s_nChoices;

/* Runs what has begun until the player has control again; 0 when it does not
 * end. The nAnswer'th answer is given to the first choice, the next one to the
 * second and so on. */
static int RunEvents(int nWay, int nAnswer)
{
    int nFrame;

    s_nChoices = 0;
    for (nFrame = 0; nFrame < FRAME_LIMIT; nFrame++) {
        const int nState = EVTSYSTEM_nState;

        if (GAMESTATE_nState == GAMESTATE_PLAY && !UIPopupMsg_bOn)
            break;
        if (UIPopupMsg_bOn) {
            Key(KEY_ENTER_CODE);
        } else if (GAMESTATE_nState == GAMESTATE_CHOICE) {
            int nPick;

            for (int i = 0; i < 5; i++)
                Frame();
            nPick = (nAnswer + s_nChoices) % (UICHOICE_nItemCount > 0 ? UICHOICE_nItemCount : 1);
            if (s_nChoices < 8)
                s_anChoice[s_nChoices] = UICHOICE_nID;
            s_nChoices++;
            for (int i = 0; i < nPick; i++)
                Key(KEY_DOWN_CODE);
            if (getenv("INOTIA_TEST_STORY_LOG") != NULL)
                printf("choice %d: answer %d of %d\n", UICHOICE_nID, nPick, UICHOICE_nItemCount);
            Key(KEY_ENTER_CODE);
        } else if (nWay == WAY_SKIP && nState != EVTSTATE_NONE && !(EVTSYSTEM_nInfo & 1) &&
                   !(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_NOSKIP)) {
            Key(KEY_ESCAPE_CODE);
        } else if (EVTSYSTEM_pText != NULL) {
            Key(KEY_ENTER_CODE);
        } else {
            Frame();
        }
    }
    return nFrame < FRAME_LIMIT;
}

/* What an event leaves behind. An event that is skipped has to come to the
 * same end as one that is watched; only where he looks to after a walk differs. */
typedef struct RESULT {
    int     nMap, nX, nY, nBGM, bSave;
    uint8_t aCount[3][CHAR_ID_MAX]; /* the people on the map */
    CHARLOC aCharLoc[CHARLOCSYSTEM_POOL_SIZE];
    int32_t aTrash[MAPTRASHSYSTEM_COUNT];
    int     nCharLoc, nNameHide;
} RESULT;
static RESULT s_aResult[2];

/* Treasure and the like: MAP_ProduceNPCItem draws lots for it */
static int IsBox(const CHAR *pChar)
{
    return pChar->nType == CHAR_TYPE_NPC &&
           (pChar->nID == 6 || (pChar->nID >= 36 && pChar->nID <= 39) || (pChar->nID >= 145 && pChar->nID <= 149));
}

static void GetResult(RESULT *pResult)
{
    const CHAR *pHero = PLAYER_pMainPlayer;

    memset(pResult, 0, sizeof *pResult);
    pResult->nMap = MAP_nID;
    pResult->nX = pHero->nX >> 4;
    pResult->nY = pHero->nY >> 4;
    pResult->nBGM = MAP_nBGM;
    pResult->bSave = SAVE_bSaveFlag;
    pResult->nCharLoc = CHARLOCSYSTEM_nCount;
    pResult->nNameHide = NAMEHIDESYSTEM_nCount;
    memcpy(pResult->aCharLoc, CHARLOCSYSTEM_pPool, (size_t)CHARLOCSYSTEM_nCount * sizeof(CHARLOC));
    memcpy(pResult->aTrash, MAPTRASHSYSTEM_pTrash, sizeof pResult->aTrash);
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_FREE && pChar->nMercenarySlot < 0 && pChar->nX != 0x800 &&
            pChar->nType != CHAR_TYPE_PLAYER && pChar->nState != CHAR_STATE_FADE_OUT && !IsBox(pChar))
            pResult->aCount[pChar->nType][pChar->nID]++;
    }
}

static void CompareResults(void)
{
    const RESULT *pA = &s_aResult[WAY_PLAY], *pB = &s_aResult[WAY_SKIP];

    if (pA->nMap != pB->nMap || pA->nX != pB->nX || pA->nY != pB->nY)
        BAD("the hero is at %d,%d of map %d, else at %d,%d of map %d", pB->nX, pB->nY, pB->nMap, pA->nX, pA->nY, pA->nMap);
    if (pA->nBGM != pB->nBGM)
        BAD("the music is %d, else %d", pB->nBGM, pA->nBGM);
    if (pA->bSave != pB->bSave)
        BAD("saving is allowed: %d, else %d", pB->bSave, pA->bSave);
    if (pA->nCharLoc != pB->nCharLoc || memcmp(pA->aCharLoc, pB->aCharLoc, sizeof pA->aCharLoc) != 0)
        BAD("other people have moved");
    if (memcmp(pA->aTrash, pB->aTrash, sizeof pA->aTrash) != 0)
        BAD("other people have gone");
    if (pA->nNameHide != pB->nNameHide)
        BAD("%d names are hidden, else %d", pB->nNameHide, pA->nNameHide);
    for (int t = 0; t < 3; t++) {
        for (int i = 0; i < CHAR_ID_MAX; i++) {
            if (pA->aCount[t][i] != pB->aCount[t][i])
                BAD("%d of %d/%d are here, else %d", pB->aCount[t][i], t, i, pA->aCount[t][i]);
        }
    }
}

/* ---- the parts --------------------------------------------------------------------------- */

static void TestEvent(int n, int nWay, int nAnswer)
{
    static uint8_t abOff[1000];
    int nBegun = -1;

    memset(abOff, 0, sizeof abOff);
    s_nBad = 0;
    snprintf(s_szWhat, sizeof s_szWhat, "event %d, %s%s", n, nWay == WAY_SKIP ? "skipped" : "played",
             nAnswer > 0 ? ", another answer" : "");
    for (int i = 0; i < 40; i++) { /* others may happen in the same place */
        nBegun = Provoke(n, nWay, abOff);
        if (nBegun < 0 && MAP_nEventCount == MAP_EVENT_COUNT) { /* room for 8 on a map: the first have happened */
            for (int m = 0; m < n; m++) {
                const EVTCONDBASE_Record *pCond = FindCond(m, EVTCOND_LOCATION);

                if (!abOff[m] && pCond != NULL && pCond->nParam == MAP_nID && !(EVTINFOBASE_GET(m)->nFlags & EVTINFO_REPEAT)) {
                    abOff[m] = 1;
                    nBegun = -2;
                }
            }
            if (nBegun == -2) {
                memset(&s_Model, 0, sizeof s_Model);
                nBegun = Provoke(n, nWay, abOff);
            }
        }
        if (nBegun == n || nBegun < 0 || abOff[nBegun])
            break;
        abOff[nBegun] = 1;
    }
    if (EVTINFOBASE_GET(n)->nCmdCount == 0) {
        if (nBegun >= 0 || EVTSYSTEM_nState != EVTSTATE_NONE || GAMESTATE_nState != GAMESTATE_PLAY)
            BAD("is empty but begins");
        s_abDone[n] = 1;
        return;
    }
    if (nBegun != n) {
        BAD("does not begin (%d does); the hero is at %d,%d of map %d", nBegun, PLAYER_pMainPlayer->nX >> 4,
            PLAYER_pMainPlayer->nY >> 4, MAP_nID);
        return;
    }
    if (!RunEvents(nWay, nAnswer)) {
        BAD("does not end: event %d, state %d, command %d of %d", EVTSYSTEM_nID, EVTSYSTEM_nState, EVTSYSTEM_nIndex,
            EVTSYSTEM_nDataCount);
        return;
    }
    for (int i = 0; i < s_Model.nRun && i < 64; i++)
        s_abDone[s_Model.anRun[i]] = 1;
    s_anEndMap[n] = (int16_t)MAP_nID;
    if (PLAYER_pMainPlayer->nLife < (s_Model.bBuff ? s_nLife * 9 / 10 : s_nLife))
        BAD("the hero has %d of %d life", PLAYER_pMainPlayer->nLife, s_nLife);
    if (s_nMaxLife != CHAR_GetAttr(PLAYER_pMainPlayer, CHAR_ATTR_MAX_HP) && PLAYER_pMainPlayer->nLevel == s_nLevel)
        BAD("the most life was %d, now %d", s_nMaxLife, CHAR_GetAttr(PLAYER_pMainPlayer, CHAR_ATTR_MAX_HP));
    CheckControl(nWay);
    CheckModel();
    if (nAnswer == 0)
        GetResult(&s_aResult[nWay]);
    for (int i = 0; i < 60; i++)
        Frame();
    if (GAMESTATE_nState == GAMESTATE_PLAY)
        CheckActors();
    if (nAnswer == 0 && nWay == WAY_SKIP && s_nBad == 0)
        CompareResults();
}

static void TestEvents(int nFrom, int nTo)
{
    const char *szOne = getenv("INOTIA_TEST_STORY_EVENT");
    Uint64 t = SDL_GetTicks64();

    if (getenv("INOTIA_TEST_STORY_DRAW") == NULL)
        s_bDraw = 0;
    LoadScripts();
    FindHomes();
    for (int i = 0; i < s_nEvents; i++)
        s_anEndMap[i] = -1;
    printf("ready after %d ms\n", (int)(SDL_GetTicks64() - t));
    for (int n = nFrom; n < nTo && n < s_nEvents; n++) {
        int nAnswers = 1;

        if (szOne != NULL && n != atoi(szOne))
            continue;
        t = SDL_GetTicks64();
        if (getenv("INOTIA_TEST_STORY_SEED") != NULL)
            MATH_SetRandom(atoi(getenv("INOTIA_TEST_STORY_SEED")));
        TestEvent(n, WAY_PLAY, 0);
        if (s_nChoices > 0) {
            const CHOICEBASE_Record *pChoice = CHOICEBASE_GET(s_anChoice[0]);

            for (nAnswers = 1; nAnswers < 6 && MEMORYTEXT_GetText(pChoice->nItemText[nAnswers]) != NULL &&
                               *MEMORYTEXT_GetText(pChoice->nItemText[nAnswers]) != '\0'; nAnswers++) {
            }
        }
        for (int i = 0; i < nAnswers; i++)
            TestEvent(n, WAY_SKIP, i);
        if (getenv("INOTIA_TEST_STORY_TIME") != NULL)
            printf("event %d: %d ms, %d answers\n", n, (int)(SDL_GetTicks64() - t), nAnswers);
    }
}

static void PartEvents1(void) { TestEvents(0, 608); }

#include "test_story_way.h"
#include "test_story_keep.h"

/* Quests nobody gives and no script begins: left over from the making */
static const int s_anUnused[] = { 0, 1, 3, 4, 8, 13, 14, 15, 16, 17, 19, 20, 27, 101, 147, 451, 488, 489 /* offline: the review */ };
/* Hidden ones that scripts begin and wait for, but never end */
static const int s_anMark[] = { 178, 296, 297, 459, 472 };
/* 463, 464 and 465 begin together, and the end of 463 takes the others back */
#define QUEST_EITHER 465

static int IsIn(const int *pList, int nCount, int q)
{
    for (int i = 0; i < nCount; i++) {
        if (pList[i] == q)
            return 1;
    }
    return 0;
}

static void WholeStory(int bAll)
{
    int nLeft = 0;

    s_bAll = bAll;
    s_bLog = getenv("INOTIA_TEST_STORY_LOG") != NULL;
    s_bDraw = getenv("INOTIA_TEST_STORY_DRAW") != NULL;
    s_bScroll = getenv("INOTIA_TEST_STORY_SCROLL") != NULL;
    s_nWay = getenv("INOTIA_TEST_STORY_WAY") != NULL ? atoi(getenv("INOTIA_TEST_STORY_WAY")) : WAY_SKIP;
    LoadScripts();
    FindHomes();
    FindLinks();
    FindStoryQuests();
    NewGame(0);
    for (int i = 1; i < INVEN_BAG_QUEST; i++)
        INVEN_pBagSlot[i] = ITEMSYSTEM_CreateItem(ITEM_GetID(INVEN_pBagSlot[0]));
    s_bWay = 1;
    snprintf(s_szWhat, sizeof s_szWhat, "the story");
    EVTSYSTEM_SetReady(0);
    CHECK(Play(445, bAll ? 20000 : 6000));
    for (int q = 0; q < QUESTINFOBASE_nRecordCount && bAll; q++) {
        if (s_abHandedIn[q] || QUESTSYSTEM_pState[q] == QUESTSTATE_ENDED)
            continue;
        nLeft++;
        if (IsIn(s_anUnused, (int)(sizeof s_anUnused / sizeof s_anUnused[0]), q) ||
            (IsIn(s_anMark, (int)(sizeof s_anMark / sizeof s_anMark[0]), q) && QUESTSYSTEM_pState[q] != QUESTSTATE_NONE) ||
            q == QUEST_EITHER || q == TRIAL_GetQuestID())
            continue;
        BAD("quest %d is not done: state %d", q, QUESTSYSTEM_pState[q]);
    }
    if (bAll)
        printf("%d of %d quests are not done\n", nLeft, QUESTINFOBASE_nRecordCount);
    printf("%d events, %d maps, %d kills, %d times the whole party died\n", s_nEventsRunTotal, s_nMapsSeen, s_nKills,
           s_nWipeouts);
    if (s_bScroll) {
        printf("%d times to a village, %d of them back with the scroll\n", s_nScrolls, s_nWaysBack);
        CHECK(s_nWaysBack > 0);
    }
}

static void PartMain(void)
{
    WholeStory(0);
}

static void PartQuests(void)
{
    WholeStory(1);
}

/* ---- running ------------------------------------------------------------------- */

static const struct {
    const char *szName;
    void      (*fpRun)(void);
} s_aPart[] = {
    { "events1", PartEvents1 },
    { "main", PartMain },
    { "quests", PartQuests },
};

static void StartGame(void)
{
    int i;

    for (i = 0; i < 6000 && STATE_nState != STATE_MAINMENU; i++)
        SlowFrame();
    CHECK(STATE_nState == STATE_MAINMENU);
    s_bLoot = getenv("INOTIA_TEST_STORY_LOOT") != NULL;
    MATH_SetRandom(getenv("INOTIA_TEST_STORY_SEED") != NULL ? atoi(getenv("INOTIA_TEST_STORY_SEED")) : 1);
    GAMEINFO_nActiveSlot = 0;
    GAMESTATE_bNewGame = 1;
    GAME_ExitSaveSlotSelectCharacter();
    STATE_Set(STATE_GAME);
    for (i = 0; i < 1000 && !(STATE_nState == STATE_GAME && GAMESTATE_nState == GAMESTATE_EVENT); i++)
        SlowFrame();
    CHECK(GAMESTATE_nState == GAMESTATE_EVENT && EVTSYSTEM_nID == 0);
}

static int AppInit(void *pUser)
{
    int w, h;
    cs_config config;

    (void)pUser;
    plat_get_logical_size(&w, &h);
    cs_config_defaults(&config);
    config.display_w = config.device_w = w;
    config.display_h = config.device_h = h;
    config.no_dialogs = 1;
    if (cs_platform_init(&config) != 0)
        return -1;
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStart();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeStartClet();
    return 0;
}

/* The whole test runs in the first frame of the window. */
static void AppUpdate(void *pUser, double dt)
{
    const char *szPart = getenv("INOTIA_TEST_STORY");
    int bFound = 0;
    size_t i;

    (void)pUser;
    (void)dt;
    StartGame();
    if (szPart == NULL)
        szPart = s_aPart[0].szName;
    for (i = 0; s_nFailed == 0 && i < sizeof s_aPart / sizeof s_aPart[0]; i++) {
        if (strcmp(szPart, s_aPart[i].szName) == 0) {
            bFound = 1;
            printf("part %s\n", s_aPart[i].szName);
            fflush(stdout);
            s_aPart[i].fpRun();
        }
    }
    CHECK(bFound);
}

static void AppShutdown(void *pUser)
{
    (void)pUser;
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroyClet();
    Java_com_com2us_wrapper_kernel_CWrapperKernel_nativeDestroy();
    cs_platform_shutdown();
}

int main(int argc, char **argv)
{
    plat_config config;
    plat_app app;
    char szPath[1024];
    FILE *pFile;
    int nResult;

    plat_config_defaults(&config);
    config.window_w = 1280;
    config.window_h = 768;
    nResult = plat_parse_args(&config, argc, argv);
    if (nResult != 0)
        return nResult > 0 ? 0 : 2;
    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", config.data_dir != NULL ? config.data_dir : ".");
    pFile = fopen(szPath, "rb");
    if (pFile == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(pFile);
    config.max_frames = 1;
    memset(&app, 0, sizeof app);
    app.title = "test_story";
    app.init = AppInit;
    app.update = AppUpdate;
    app.shutdown = AppShutdown;
    nResult = plat_run(&app, &config);
    if (nResult != 0 || s_nFailed != 0) {
        fprintf(stderr, "test_story: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_story: ok\n");
    return 0;
}
