/* trial.c - see trial.h. */
#include "game/event/trial.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/firetalent.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/trialart.h"
#include "game/hud/fightinfo.h"
#include "game/item/mixsystem.h"
#include "game/monster/gensystem.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"

/* Rows of the tables that ours are copies of, or that they point to */
#define ITEM_MATERIAL   33   /* mithril */
#define ITEM_ID_LIMIT   1024 /* ITEM.nInfo has 10 bits for it */
#define ITEM_WEAPON     64   /* what the recipes that change a weapon have as result */
#define EXPR_COST       176  /* as Chaos: 700 for each level */
#define NPC_MERCHANT    3    /* the purple cloak */
#define NPC_CHEST       212  /* the large one */
#define MAP_VILLAGE     325  /* Mist Village */
#define MAP_ARENA       381  /* Blazing Desert 2, 40 x 40 cells */
#define OPTION_FIRE     17   /* ITEMOPTINFOBASE, the first of six elements */
#define OPTION_ELEMENTS 6
#define FIRE_I          50   /* per mille: half of what the weapons of the original have */

/* ---- rows: the materials and the recipe ------------------------------------------------------ */

static EXTRATABLE s_aItemTable[TRIALITEM_COUNT], s_aDescTable[TRIALITEM_COUNT];
static EXTRATABLE s_aStuffTable[2], s_RecipeTable;
static int s_nFirstItem = -1;
static int s_nRecipe = -1;

static void trial_RemoveRows(EXTRATABLE *pTable, int nCount)
{
    while (nCount-- > 0) { /* the last one first */
        EXTRATABLE_RemoveRow(&pTable[nCount]);
    }
}

void TRIAL_DestroyItems(void)
{
    trial_RemoveRows(&s_RecipeTable, 1);
    trial_RemoveRows(s_aStuffTable, 2);
    trial_RemoveRows(s_aDescTable, TRIALITEM_COUNT);
    trial_RemoveRows(s_aItemTable, TRIALITEM_COUNT);
    s_nFirstItem = s_nRecipe = -1;
}

static int trial_AddItems(void)
{
    static const uint16_t s_aText[TRIALITEM_COUNT][2] = {
        {MEMORYTEXT_TRIAL_EMBER, MEMORYTEXT_TRIAL_EMBER_DESC},
        {MEMORYTEXT_TRIAL_CORE, MEMORYTEXT_TRIAL_CORE_DESC},
        {MEMORYTEXT_TRIAL_RUNE, MEMORYTEXT_TRIAL_RUNE_DESC},
    };

    s_nFirstItem = ITEMDATABASE_nRecordCount;
    for (int i = 0; i < TRIALITEM_COUNT; i++) {
        ITEMDATABASE_Record *pItem = EXTRATABLE_ADD(&s_aItemTable[i], ITEMDATABASE);
        ITEMDESCBASE_Record *pDesc = EXTRATABLE_ADD(&s_aDescTable[i], ITEMDESCBASE);

        if (pItem == NULL || pDesc == NULL) {
            return 0;
        }
        *pItem = *ITEMDATABASE_GET(ITEM_MATERIAL);
        pItem->nNameText = s_aText[i][0];
        pItem->nFlags = ITEMDATA_STACK;
        pItem->nClassMask = ITEMDATA_NODROP | ITEMDATA_NOSHOP;
        pDesc->nItemID = (uint16_t)(s_nFirstItem + i);
        pDesc->nDescText = s_aText[i][1];
    }
    return 1;
}

static int trial_AddRecipe(void)
{
    static const uint8_t s_aStuff[2][2] = {{TRIALITEM_EMBER, 15}, {TRIALITEM_RUNE, 1}};
    const int nFirst = MIXTUREBASE_nRecordCount;
    RECIPEBASE_Record *pRecipe;

    for (int i = 0; i < 2; i++) {
        MIXTUREBASE_Record *pStuff = EXTRATABLE_ADD(&s_aStuffTable[i], MIXTUREBASE);

        if (pStuff == NULL) {
            return 0;
        }
        pStuff->nItemID = (uint16_t)(s_nFirstItem + s_aStuff[i][0]);
        pStuff->nCount = s_aStuff[i][1];
    }
    pRecipe = EXTRATABLE_ADD(&s_RecipeTable, RECIPEBASE);
    if (pRecipe == NULL) {
        return 0;
    }
    *pRecipe = *RECIPEBASE_GET(RECIPE_CHAOS);
    pRecipe->nNameText = MEMORYTEXT_TRIAL_RECIPE;
    pRecipe->nResultItem = ITEM_WEAPON;
    pRecipe->nStuffStart = (uint16_t)nFirst;
    pRecipe->nStuffCount = 2;
    pRecipe->nCostExpr = EXPR_COST;
    s_nRecipe = RECIPEBASE_nRecordCount - 1;
    return 1;
}

void TRIAL_CreateItems(void)
{
    TRIAL_DestroyItems();
    if (ITEMDATABASE_nRecordCount <= ITEM_MATERIAL || ITEMDATABASE_nRecordCount + TRIALITEM_COUNT > ITEM_ID_LIMIT ||
        RECIPEBASE_nRecordCount <= RECIPE_CHAOS || !trial_AddItems() || !trial_AddRecipe()) {
        TRIAL_DestroyItems();
    }
}

int TRIAL_GetItemID(int nItem)
{
    return s_nFirstItem < 0 ? -1 : s_nFirstItem + nItem;
}

int TRIAL_GetItemIcon(int nItemID)
{
    return s_nFirstItem >= 0 && nItemID >= s_nFirstItem && nItemID < s_nFirstItem + TRIALITEM_COUNT
               ? TRIALICON_EMBER + nItemID - s_nFirstItem
               : -1;
}

int TRIAL_IsRecipe(int nRecipe)
{
    return s_nRecipe >= 0 && nRecipe == s_nRecipe;
}

int TRIAL_GetElement(const ITEM *pItem)
{
    for (const ITEMOPT *pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
        const int nID = ITEMOPT_GetID(pOption);

        if (nID >= OPTION_FIRE && nID < OPTION_FIRE + OPTION_ELEMENTS) {
            return nID;
        }
    }
    return 0;
}

int TRIAL_HasElement(const ITEM *pItem)
{
    return TRIAL_GetElement(pItem) != 0;
}

int TRIAL_MakeWeapon(ITEM *pItem)
{
    if (!ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, OPTION_FIRE, FIRE_I)) {
        return 0;
    }
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, TRIAL_GetMonsterID(TRIALMONSTER_WEAPON), 0);
    return 1;
}

/* ---- rows: the monsters and the quest ----------------------------------------------------------- */

static EXTRATABLE s_aMonsterTable[TRIALMONSTER_COUNT];
static EXTRATABLE s_aGoalTable[2], s_GroupTable, s_QuestTable;
static int s_nFirstMonster = -1;
static int s_nQuestID = -1;

void TRIAL_DestroyQuest(void)
{
    trial_RemoveRows(&s_QuestTable, 1);
    trial_RemoveRows(&s_GroupTable, 1);
    trial_RemoveRows(s_aGoalTable, 2);
    trial_RemoveRows(s_aMonsterTable, TRIALMONSTER_COUNT);
    s_nFirstMonster = s_nQuestID = -1;
}

static int trial_AddMonsters(void)
{
    static const uint16_t s_aLook[TRIALMONSTER_COUNT][2] = {
        {504, MEMORYTEXT_TRIAL_GHOST}, {478, MEMORYTEXT_TRIAL_CACTUS}, {456, MEMORYTEXT_TRIAL_BOSS1},
        {521, MEMORYTEXT_TRIAL_BOSS2}, {504, MEMORYTEXT_TRIAL_WEAPON},
    };

    s_nFirstMonster = MONDATABASE_nRecordCount;
    for (int i = 0; i < TRIALMONSTER_COUNT; i++) {
        MONDATABASE_Record *pMonster = EXTRATABLE_ADD(&s_aMonsterTable[i], MONDATABASE);

        if (pMonster == NULL) {
            return 0;
        }
        *pMonster = *MONDATABASE_GET(s_aLook[i][0]);
        pMonster->nNameText = s_aLook[i][1];
        if (i == TRIALMONSTER_BOSS1 || i == TRIALMONSTER_BOSS2) {
            pMonster->nFlags = i == TRIALMONSTER_BOSS1 ? 1 : 2;
            pMonster->nDrawFlags |= MONSTER_NO_DROP; /* the chest has it */
        }
    }
    return 1;
}

void TRIAL_CreateQuest(void)
{
    static const uint8_t s_aGoal[2] = {TRIALMONSTER_BOSS2, TRIALMONSTER_WEAPON};
    QUESTGROUPBASE_Record *pGroup;
    QUESTINFOBASE_Record *pInfo;

    TRIAL_DestroyQuest();
    if (MONDATABASE_nRecordCount <= 521 || !trial_AddMonsters()) {
        TRIAL_DestroyQuest();
        return;
    }
    for (int i = 0; i < 2; i++) {
        QUESTCOMPLETEBASE_Record *pGoal = EXTRATABLE_ADD(&s_aGoalTable[i], QUESTCOMPLETEBASE);

        if (pGoal == NULL) {
            TRIAL_DestroyQuest();
            return;
        }
        pGoal->nItemID = (uint16_t)(s_nFirstMonster + s_aGoal[i]);
        pGoal->nCount = 1;
    }
    pGroup = EXTRATABLE_ADD(&s_GroupTable, QUESTGROUPBASE);
    pInfo = EXTRATABLE_ADD(&s_QuestTable, QUESTINFOBASE);
    if (pGroup == NULL || pInfo == NULL) {
        TRIAL_DestroyQuest();
        return;
    }
    pGroup->nNameText = MEMORYTEXT_TRIAL_QUEST;
    pInfo->nGroupID = (uint16_t)(QUESTGROUPBASE_nRecordCount - 1);
    pInfo->nNameText = MEMORYTEXT_TRIAL_QUEST;
    pInfo->nPrevQuest = pInfo->nNpcID = -1; /* TRIAL_CreateKeeper */
    pInfo->nMapLink = MAP_VILLAGE;
    pInfo->nRewardExp = UINT16_MAX;
    pInfo->nType = QUESTTYPE_KILL;
    pInfo->nBeginText = MEMORYTEXT_TRIAL_QUEST_TASK;
    pInfo->nText16 = MEMORYTEXT_TRIAL_QUEST_OFFER;
    pInfo->nText18 = MEMORYTEXT_TRIAL_QUEST_DONE;
    pInfo->nCompleteStart = (uint16_t)(QUESTCOMPLETEBASE_nRecordCount - 2);
    pInfo->nCompleteCount = 2;
    s_nQuestID = QUESTINFOBASE_nRecordCount - 1;
}

int TRIAL_GetMonsterID(int nMonster)
{
    return s_nFirstMonster < 0 ? -1 : s_nFirstMonster + nMonster;
}

int TRIAL_GetQuestID(void)
{
    return s_nQuestID;
}

static int trial_IsTooYoung(void)
{
    return PLAYER_pMainPlayer == NULL || PLAYER_pMainPlayer->nLevel < TRIAL_LEVEL;
}

int TRIAL_IsQuestLocked(int nQuestID)
{
    return s_nQuestID >= 0 && nQuestID == s_nQuestID && trial_IsTooYoung();
}

/* ---- rows: the woman in black --------------------------------------------------------------------- */

enum { KEEPER_ENTER, KEEPER_TALENTS, KEEPER_LEAVE, KEEPER_FUNCS };

static EXTRATABLE s_InfoTable, s_TalkTable, s_LinkTable, s_aFuncTable[KEEPER_FUNCS];
static NPCDESCBASE_Record *s_pTalk; /* changes with the moment */
static int s_nKeeperID = -1;

void TRIAL_DestroyKeeper(void)
{
    trial_RemoveRows(&s_LinkTable, 1);
    trial_RemoveRows(&s_TalkTable, 1);
    trial_RemoveRows(s_aFuncTable, KEEPER_FUNCS);
    trial_RemoveRows(&s_InfoTable, 1);
    s_nKeeperID = -1;
    s_pTalk = NULL;
}

void TRIAL_CreateKeeper(void)
{
    NPCINFOBASE_Record *pInfo;
    NPCFUNCLINKBASE_Record *pLink;
    QUESTINFOBASE_Record *pQuest;

    TRIAL_DestroyKeeper();
    if (NPCFUNCBASE_nRecordCount != NPCFUNC_TRIAL || s_nQuestID < 0 || s_nFirstItem < 0) {
        return; /* the data of another version */
    }
    pInfo = EXTRATABLE_ADD(&s_InfoTable, NPCINFOBASE);
    for (int i = 0; i < KEEPER_FUNCS; i++) {
        NPCFUNCBASE_Record *pFunc = EXTRATABLE_ADD(&s_aFuncTable[i], NPCFUNCBASE);

        if (pFunc != NULL) {
            pFunc->nNameText = (uint16_t)(MEMORYTEXT_TRIAL_ENTER + i);
            pFunc->nPriceRate = 100;
        }
    }
    s_pTalk = EXTRATABLE_ADD(&s_TalkTable, NPCDESCBASE);
    pLink = EXTRATABLE_ADD(&s_LinkTable, NPCFUNCLINKBASE);
    if (pInfo == NULL || s_pTalk == NULL || pLink == NULL ||
        NPCFUNCBASE_nRecordCount != NPCFUNC_TRIAL + KEEPER_FUNCS) {
        TRIAL_DestroyKeeper();
        return;
    }
    s_nKeeperID = NPCINFOBASE_nRecordCount - 1;
    *pInfo = *NPCINFOBASE_GET(NPC_MERCHANT);
    pInfo->nNameText = MEMORYTEXT_TRIAL_KEEPER;
    pInfo->nFlags = 0;
    pInfo->nMinimapIcon = 0;
    s_pTalk->nNpcID = (uint16_t)s_nKeeperID;
    s_pTalk->nDescText = MEMORYTEXT_TRIAL_TALK;
    pLink->nNpcID = (uint16_t)s_nKeeperID;
    pLink->nFuncID = NPCFUNC_TRIAL;
    pQuest = (QUESTINFOBASE_Record *)(QUESTINFOBASE_pData + (size_t)s_nQuestID * QUESTINFOBASE_nRecordSize);
    pQuest->nPrevQuest = pQuest->nNpcID = (int16_t)s_nKeeperID;
}

int TRIAL_GetKeeperID(void)
{
    return s_nKeeperID;
}

void TRIAL_PrepareTalk(int nNPCID)
{
    if (s_nKeeperID >= 0 && nNPCID == s_nKeeperID && s_pTalk != NULL) {
        s_pTalk->nDescText = TRIAL_IsOn()          ? MEMORYTEXT_TRIAL_TALK_INSIDE
                             : trial_IsTooYoung() ? MEMORYTEXT_TRIAL_YOUNG
                                                  : MEMORYTEXT_TRIAL_TALK;
    }
}

int TRIAL_AddTasks(int nNPCID)
{
    if (s_nKeeperID < 0 || nNPCID != s_nKeeperID) {
        return 0;
    }
    if (TRIAL_IsOn()) {
        NPCTASKLIST_Add(NPCTASK_FUNCTION, NPCFUNC_TRIAL + KEEPER_LEAVE);
    } else if (!trial_IsTooYoung()) {
        NPCTASKLIST_Add(NPCTASK_FUNCTION, NPCFUNC_TRIAL + KEEPER_ENTER);
        NPCTASKLIST_Add(NPCTASK_FUNCTION, NPCFUNC_TRIAL + KEEPER_TALENTS);
    }
    return 1;
}

void TRIAL_ExeFunction(int nFuncID)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    switch (nFuncID - NPCFUNC_TRIAL) {
    case KEEPER_ENTER:
        TRIAL_Start();
        break;
    case KEEPER_TALENTS:
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_TALENTS);
        return;
    default:
        TRIAL_Leave();
        break;
    }
    UIPlayPorting_bDrawFlag = 1;
}

/* ---- her cloak --------------------------------------------------------------------------------------- */

#define CLOAK_SPRITES 12

static SPR *s_apCloak[CLOAK_SPRITES];
static uint16_t s_aaCloak[CLOAK_SPRITES][256];
static int s_nCloaks;

/* Purple becomes nearly black; skin, hair and gold stay */
static unsigned trial_Blacken(unsigned nColor)
{
    const int r = (int)(nColor >> 11) * 255 / 31, g = (int)(nColor >> 5 & 63) * 255 / 63, b = (int)(nColor & 31) * 255 / 31;
    const int nMax = MATH_Max(r, MATH_Max(g, b)), nMin = MATH_Min(r, MATH_Min(g, b));
    const int nRange = nMax - nMin;
    int nHue, nGrey;

    if (nMax == 0 || nRange * 100 < nMax * 12) {
        return nColor;
    }
    nHue = nMax == r ? (360 + 60 * (g - b) / nRange) % 360 : nMax == g ? 120 + 60 * (b - r) / nRange : 240 + 60 * (r - g) / nRange;
    if (nHue < 198 || nHue > 352) {
        return nColor;
    }
    nGrey = nMax / 2; /* a quarter of the colour is left */
    return (unsigned)((nGrey - (nMax - r) * nGrey / nMax / 4) >> 3) << 11 |
           (unsigned)((nGrey - (nMax - g) * nGrey / nMax / 4) >> 2) << 5 |
           (unsigned)((nGrey - (nMax - b) * nGrey / nMax / 4) >> 3);
}

void TRIAL_BeginCloak(const CHAR *pChar, int nPack, int nAnimation, int nFrame)
{
    const SNAANIFRAME *pKey;
    const SNAFRAME *pFrame;

    s_nCloaks = 0;
    if (s_nKeeperID < 0 || pChar->nType != CHAR_TYPE_NPC || pChar->nID != s_nKeeperID || GRP_nBPP != 2) {
        return;
    }
    pKey = SNAANI_GetAniFrame(SNASYS_GetAnimation(nPack, nAnimation), nFrame);
    pFrame = pKey != NULL ? SNASYS_GetFrame(nPack, pKey->nFrameID) : NULL;
    for (int i = 0; pFrame != NULL && i < pFrame->nLayers && s_nCloaks < CLOAK_SPRITES; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SPR *pSpr = pLayer->nFlags & SNAFRAMELAYER_COSTUME ? NULL : SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        int bDone = pSpr == NULL || pSpr->pPalette == NULL;

        for (int j = 0; j < s_nCloaks; j++) {
            bDone |= s_apCloak[j] == pSpr;
        }
        if (bDone) {
            continue;
        }
        for (int j = 0; j < SPR_COLOR_COUNT(pSpr); j++) {
            const unsigned nColor = ((const uint16_t *)pSpr->pPalette)[j];

            s_aaCloak[s_nCloaks][j] = (uint16_t)(j == pSpr->nTransparent ? nColor : trial_Blacken(nColor));
        }
        SPR_SetPalette(pSpr, s_aaCloak[s_nCloaks]);
        s_apCloak[s_nCloaks++] = pSpr;
    }
}

void TRIAL_EndCloak(void)
{
    while (s_nCloaks > 0) {
        SPR_ResetPalette(s_apCloak[--s_nCloaks]);
    }
}

/* ---- the arena -------------------------------------------------------------------------------------------- */

#define SECOND       15 /* frames of the game */
#define WAVE_SIZE    (11 + s_nWave)
#define BOSS_GUARDS  8  /* monsters beside a boss */
#define ALIVE_MAX    (s_nWave % 5 == 0 ? 5 : 8) /* at once; the others of the wave come when these fall */
#define EMBER_CHANCE 15 /* percent */
#define NEAR_MIN     4  /* cells from the one who is played */
#define NEAR_MAX     7
#define PLACES_MAX   400

/* Cells where she stands and where the party comes to, on both maps */
#define VILLAGE_KEEPER_X 25
#define VILLAGE_KEEPER_Y 18
#define VILLAGE_X        25
#define VILLAGE_Y        20
#define ARENA_KEEPER_X   15 /* not beside them: the big button would talk to her */
#define ARENA_KEEPER_Y   23
#define ARENA_X          20
#define ARENA_Y          27

enum { PHASE_OFF, PHASE_TRAVEL, PHASE_BREAK, PHASE_FIGHT, PHASE_CHEST, PHASE_DONE, PHASE_FAILED };

static int s_nPhase;
static int s_nTime; /* frames left of a break */
static int s_nWave;
static int s_nFirstWave = 1;
static int s_nLeft;  /* monsters of the wave */
static int s_nToCome; /* those of them who are not there yet */
static int s_nBossX, s_nBossY;
static int s_nBestWave, s_nClears; /* in the save file */

int TRIAL_IsOn(void)
{
    return s_nPhase > PHASE_TRAVEL;
}

int TRIAL_GetWave(void)
{
    return s_nWave;
}

int TRIAL_IsFighting(void)
{
    return s_nPhase == PHASE_FIGHT;
}

int TRIAL_GetLeft(void)
{
    return s_nLeft;
}

static void trial_Say(const char *szText, int nSeconds)
{
    INSTANTMSGSYSTEM_Add(0, szText, 0, 0, 0, nSeconds * SECOND, UTIL_TEXT_COPY, NULL);
}

void TRIAL_Initialize(void)
{
    s_nPhase = PHASE_OFF;
    s_nBestWave = s_nClears = 0;
}

#define SAVE_VERSION 1
#define SAVE_SIZE    3 /* without the header */

int TRIAL_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, TRIAL_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    MEM_WriteUint8_S(&q, (uint8_t)s_nBestWave);
    MEM_WriteUint16_S(&q, (uint16_t)s_nClears);
    return (int)(q - p);
}

void TRIAL_Load(const uint8_t *pBlock)
{
    TRIAL_Initialize();
    if (pBlock != NULL && pBlock[3] >= SAVE_SIZE) {
        s_nBestWave = pBlock[4];
        s_nClears = MEM_ReadUint16(pBlock + 5);
    }
}

static CHAR *trial_PlaceNPC(int nID, int nX, int nY)
{
    CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_NPC, nID);

    if (pChar != NULL) {
        pChar->nX = (int16_t)nX;
        pChar->nY = (int16_t)nY;
        CHAR_SetDirection(pChar, DIR_DOWN);
    }
    return pChar;
}

/* Nothing of the story is there while the trial is on, nor a way out */
static void trial_EmptyArena(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState != CHAR_STATE_FREE && CHAR_GetPartyIndex(pChar) < 0 && pChar->nType != CHAR_TYPE_PLAYER &&
            CHAR_FindSummoner(pChar) == NULL) {
            CHARSYSTEM_Free(pChar);
        }
    }
    GENSYSTEM_Initialize();
    MAPSYSTEM_nLinkCount = 0;
    MAP_nEventCount = 0;
    MAP_bInfiniteMap = 0;
    for (int y = 0; y < MAP_nH; y++) {
        for (int x = 0; x < MAP_nW; x++) {
            MAP_nBaseInfo[y][x] &= (uint8_t)~(MAP_INFO_LINK | MAP_INFO_EVENT);
        }
    }
    for (int i = 0; i < MATH_Max(MAP_nW, MAP_nH); i++) { /* the ways out are closed */
        MAP_nBaseInfo[0][MATH_Min(i, MAP_nW - 1)] |= MAP_INFO_BLOCK;
        MAP_nBaseInfo[MAP_nH - 1][MATH_Min(i, MAP_nW - 1)] |= MAP_INFO_BLOCK;
        MAP_nBaseInfo[MATH_Min(i, MAP_nH - 1)][0] |= MAP_INFO_BLOCK;
        MAP_nBaseInfo[MATH_Min(i, MAP_nH - 1)][MAP_nW - 1] |= MAP_INFO_BLOCK;
    }
    MAP_MakeMapLinkArea();
}

void TRIAL_OnMapLoad(void)
{
    const int bEnter = s_nPhase == PHASE_TRAVEL && MAP_nID == MAP_ARENA;

    s_nPhase = PHASE_OFF;
    FIRETALENT_Forget(NULL);
    if (s_nKeeperID < 0) {
        return;
    }
    if (bEnter) {
        trial_EmptyArena();
        trial_PlaceNPC(s_nKeeperID, ARENA_KEEPER_X * 16 + 8, ARENA_KEEPER_Y * 16 + 8);
        s_nPhase = PHASE_BREAK;
        s_nTime = 4 * SECOND;
        s_nWave = s_nFirstWave;
        s_nFirstWave = 1;
        s_nLeft = 0;
    } else if (MAP_nID == MAP_VILLAGE) {
        trial_PlaceNPC(s_nKeeperID, VILLAGE_KEEPER_X * 16 + 8, VILLAGE_KEEPER_Y * 16 + 8);
    }
}

void TRIAL_SetWave(int nWave)
{
    s_nFirstWave = MATH_Min(MATH_Max(nWave, 1), TRIAL_WAVES);
}

void TRIAL_Start(void)
{
    if (GAMESTATE_nState != GAMESTATE_PLAY || s_nPhase != PHASE_OFF || trial_IsTooYoung()) {
        return;
    }
    s_nPhase = PHASE_TRAVEL;
    TELEPORT_Go(MAP_ARENA, ARENA_X, ARENA_Y, DIR_DOWN);
}

/* What still lies there comes along */
static void trial_CollectMaterials(void)
{
    for (int i = MAPITEMSYSTEM_nCount - 1; i >= 0; i--) {
        ITEM *pItem = MAPITEMSYSTEM_pPool[i].pItem;

        if (pItem != NULL && TRIAL_GetItemIcon(ITEM_GetID(pItem)) >= 0 && INVEN_SaveItem(pItem)) {
            MAPITEMSYSTEM_RemoveSlot(i); /* the bags have the item now */
        }
    }
}

static void trial_ReviveParty(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && (pMember->nState == CHAR_STATE_DEAD || pMember->nLife <= 1)) {
            CHARSYSTEM_Revive(pMember, PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY, 100, 0);
        }
    }
}

void TRIAL_Leave(void)
{
    if (!TRIAL_IsOn() || GAMESTATE_nState != GAMESTATE_PLAY) {
        return;
    }
    trial_CollectMaterials();
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == CHAR_TYPE_MONSTER && pChar->nState != CHAR_STATE_FREE && CHAR_FindSummoner(pChar) == NULL) {
            CHARSYSTEM_Remove(pChar);
        }
    }
    trial_ReviveParty();
    s_nPhase = PHASE_OFF;
    TELEPORT_Go(MAP_VILLAGE, VILLAGE_X, VILLAGE_Y, DIR_UP);
}

/* ---- monsters ----------------------------------------------------------------------------------------------- */

static int trial_Interpolate(int nLevel, int nColumn)
{
    /* What usual monsters of a level have in MONDATABASE */
    static const int s_aStrength[][3] = {{80, 11600, 1720}, {84, 12200, 1790}, {92, 13830, 1954}, {99, 14900, 2060},
                                         {102, 17500, 3400}, {106, 24000, 6000}, {120, 30000, 8000}};
    size_t i = 1;

    while (i + 1 < sizeof s_aStrength / sizeof s_aStrength[0] && nLevel > s_aStrength[i][0]) {
        i++;
    }
    return s_aStrength[i - 1][nColumn] + (s_aStrength[i][nColumn] - s_aStrength[i - 1][nColumn]) *
                                             (nLevel - s_aStrength[i - 1][0]) /
                                             (s_aStrength[i][0] - s_aStrength[i - 1][0]);
}

/* The row of a monster takes the strength of the wave; all of the wave before are dead by then.
 * They come from all sides and
 * all at him, where one meets two or three on a usual map, so each of them is weaker */
static void trial_SetStrength(int nMonster)
{
    static const uint16_t s_aRate[TRIALMONSTER_COUNT][2] = {{100, 100}, {120, 90}, {730, 345}, {1480, 330}, {100, 100}};
    const int nLevel = MATH_Min(MATH_Max(PLAYER_pMainPlayer->nLevel, TRIAL_LEVEL), 120);
    MONDATABASE_Record *pRow =
        (MONDATABASE_Record *)(MONDATABASE_pData + (size_t)TRIAL_GetMonsterID(nMonster) * MONDATABASE_nRecordSize);

    pRow->nLevel = (uint8_t)nLevel;
    pRow->nAttr1E = (uint32_t)(trial_Interpolate(nLevel, 1) * (22 + 2 * s_nWave) / 100 * s_aRate[nMonster][0] / 100);
    pRow->nAttr04 = (uint16_t)(trial_Interpolate(nLevel, 2) * (8 + s_nWave * 3 / 5) / 100 * s_aRate[nMonster][1] / 100);
}

/* The cells where one can walk to from the player, near but not beside him */
static int trial_FindPlaces(uint8_t (*pPlace)[2])
{
    static const int8_t s_aStep[][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
    static uint8_t s_aQueue[MAP_MAX_W * MAP_MAX_H][2];
    static uint8_t s_aSeen[MAP_MAX_H][MAP_MAX_W];
    const int nPX = PLAYER_pActivePlayer->nX >> 4, nPY = PLAYER_pActivePlayer->nY >> 4;
    int nQueue = 1, nPlaces = 0;

    memset(s_aSeen, 0, sizeof s_aSeen);
    s_aQueue[0][0] = (uint8_t)nPX;
    s_aQueue[0][1] = (uint8_t)nPY;
    s_aSeen[nPY][nPX] = 1;
    for (int i = 0; i < nQueue && nPlaces < PLACES_MAX; i++) {
        const int nDistance = MATH_Max(MATH_Abs(s_aQueue[i][0] - nPX), MATH_Abs(s_aQueue[i][1] - nPY));

        if (nDistance >= NEAR_MIN) {
            pPlace[nPlaces][0] = s_aQueue[i][0];
            pPlace[nPlaces++][1] = s_aQueue[i][1];
        }
        for (int k = 0; k < 4; k++) {
            const int x = s_aQueue[i][0] + s_aStep[k][0], y = s_aQueue[i][1] + s_aStep[k][1];

            if (x < 1 || y < 1 || x >= MAP_nW - 1 || y >= MAP_nH - 1 || s_aSeen[y][x] ||
                MATH_Abs(x - nPX) > NEAR_MAX || MATH_Abs(y - nPY) > NEAR_MAX || MAP_IsBlocking(x, y)) {
                continue;
            }
            s_aSeen[y][x] = 1;
            s_aQueue[nQueue][0] = (uint8_t)x;
            s_aQueue[nQueue++][1] = (uint8_t)y;
        }
    }
    return nPlaces;
}

static void trial_AddMonster(int nMonster, uint8_t (*pPlace)[2], int *pnPlaces)
{
    CHAR *pMonster;
    int nPlace;

    if (*pnPlaces <= 0 || (pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, TRIAL_GetMonsterID(nMonster))) == NULL) {
        return;
    }
    nPlace = MATH_GetRandom(0, *pnPlaces - 1);
    pMonster->nX = (int16_t)(pPlace[nPlace][0] * 16 + 8);
    pMonster->nY = (int16_t)(pPlace[nPlace][1] * 16 + 8);
    memcpy(pPlace[nPlace], pPlace[--*pnPlaces], 2);
    CHAR_SetSituation(pMonster, CHAR_STATE_FADE_IN);
    HATESYSTEM_Add(pMonster, PLAYER_pActivePlayer, 100);
}

static void trial_AddUsual(uint8_t (*pPlace)[2], int *pnPlaces)
{
    s_nToCome--;
    trial_AddMonster((s_nToCome + s_nWave) % 3 == 0 ? TRIALMONSTER_CACTUS : TRIALMONSTER_GHOST, pPlace, pnPlaces);
}

static uint8_t s_aPlace[PLACES_MAX][2];

static void trial_BeginWave(void)
{
    const int bBoss = s_nWave % 5 == 0;
    int nPlaces = trial_FindPlaces(s_aPlace);
    char szText[64];

    for (int i = 0; i < TRIALMONSTER_WEAPON; i++) {
        trial_SetStrength(i);
    }
    s_nToCome = bBoss ? BOSS_GUARDS : WAVE_SIZE;
    s_nLeft = s_nToCome + bBoss;
    if (bBoss) {
        trial_AddMonster(s_nWave == TRIAL_WAVES ? TRIALMONSTER_BOSS2 : TRIALMONSTER_BOSS1, s_aPlace, &nPlaces);
    }
    for (int i = 0; i < ALIVE_MAX - 2 * bBoss; i++) {
        trial_AddUsual(s_aPlace, &nPlaces);
    }
    snprintf(szText, sizeof szText, bBoss ? "Wave %d: a boss is coming!" : "Wave %d", s_nWave);
    trial_Say(szText, 2);
    SOUNDSYSTEM_Play(0x1b);
    s_nPhase = PHASE_FIGHT;
}

static int trial_CountMonsters(void)
{
    int nCount = 0;

    CHAR_FOR_EACH (pChar) {
        nCount += pChar->nType == CHAR_TYPE_MONSTER && pChar->nState != CHAR_STATE_FREE && s_nFirstMonster >= 0 &&
                  pChar->nID >= s_nFirstMonster && pChar->nID < s_nFirstMonster + TRIALMONSTER_WEAPON;
    }
    return nCount;
}

void TRIAL_OnDie(CHAR *pChar)
{
    if (!TRIAL_IsOn() || pChar->nType != CHAR_TYPE_MONSTER || s_nFirstMonster < 0 || pChar->nID < s_nFirstMonster ||
        pChar->nID >= s_nFirstMonster + TRIALMONSTER_WEAPON) {
        return;
    }
    if (pChar->nID >= s_nFirstMonster + TRIALMONSTER_BOSS1) {
        s_nBossX = pChar->nX;
        s_nBossY = pChar->nY;
    } else if (MATH_GetRandom(1, 100) <= EMBER_CHANCE) {
        if (MAPITEMSYSTEM_nCount > MAPITEMSYSTEM_POOL_SIZE - 6) { /* before other things take their places */
            trial_CollectMaterials();
        }
        MAPITEMSYSTEM_CreateItem(TRIAL_GetItemID(TRIALITEM_EMBER), 1, pChar->nX, pChar->nY);
    }
}

static void trial_EndWave(void)
{
    s_nBestWave = MATH_Max(s_nBestWave, s_nWave);
    if (s_nWave % 5 != 0) {
        s_nWave++;
        s_nPhase = PHASE_BREAK;
        s_nTime = 3 * SECOND;
        return;
    }
    trial_PlaceNPC(NPC_CHEST, s_nBossX, s_nBossY);
    s_nPhase = PHASE_CHEST;
    trial_Say("The boss left a large chest. Open it!", 3);
}

/* Lies beside the chest for them to pick up */
static void trial_Give(int nItem, const CHAR *pBox, int nAside)
{
    MAPITEMSYSTEM_CreateItem(TRIAL_GetItemID(nItem), 1, pBox->nX + nAside, pBox->nY + 14);
}

int TRIAL_OpenChest(const CHAR *pBox)
{
    if (!TRIAL_IsOn() || pBox == NULL || pBox->nID != NPC_CHEST) {
        return 0;
    }
    if (s_nPhase != PHASE_CHEST) {
        return 1; /* it is fading away */
    }
    if (s_nWave < TRIAL_WAVES) {
        trial_Give(TRIALITEM_CORE, pBox, 0);
        trial_ReviveParty(); /* a rest half way */
        for (int i = 0; i < PARTY_MAX; i++) {
            CHAR *pMember = PARTY_GetMember(i);

            if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL) {
                pMember->nLife = CHAR_GetAttr(pMember, CHAR_ATTR_MAX_HP);
                pMember->nMana = CHAR_GetAttr(pMember, CHAR_ATTR_MAX_MP);
            }
        }
        trial_Say("There is 1 Molten Core in it, and its warmth heals the party. The next wave is on its way!", 4);
        s_nWave++;
        s_nPhase = PHASE_BREAK;
        s_nTime = 6 * SECOND;
        return 1;
    }
    trial_Give(TRIALITEM_CORE, pBox, -20);
    trial_Give(TRIALITEM_CORE, pBox, 20);
    trial_Give(TRIALITEM_RUNE, pBox, 0);
    FIRETALENT_AddPoints(1);
    s_nClears = MATH_Min(s_nClears + 1, UINT16_MAX);
    trial_Say("Trial cleared! You get 2 Molten Cores, 1 Blank Rune and 1 talent point.", 6);
    SOUNDSYSTEM_Play(0x3b);
    s_nPhase = PHASE_DONE;
    s_nTime = 8 * SECOND;
    return 1;
}

int TRIAL_OnWipeout(CHAR *pChar)
{
    if (!TRIAL_IsOn()) {
        return 0;
    }
    pChar->nLife = 1;
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    s_nPhase = PHASE_FAILED;
    return 1;
}

void TRIAL_Process(void)
{
    if (!TRIAL_IsOn() || GAMESTATE_nState != GAMESTATE_PLAY || PLAYER_pActivePlayer == NULL) {
        return;
    }
    switch (s_nPhase) {
    case PHASE_BREAK:
        if (--s_nTime <= 0) {
            trial_BeginWave();
        }
        break;
    case PHASE_FIGHT:
        s_nLeft = trial_CountMonsters() + s_nToCome;
        if (s_nToCome > 0 && s_nLeft - s_nToCome < ALIVE_MAX - 1) {
            int nPlaces = trial_FindPlaces(s_aPlace);

            trial_AddUsual(s_aPlace, &nPlaces);
        }
        if (s_nLeft == 0) {
            trial_EndWave();
        }
        break;
    case PHASE_DONE:
        if (--s_nTime <= 0) {
            TRIAL_Leave();
        }
        break;
    case PHASE_FAILED:
        trial_Say("The fire was stronger this time. You keep what you found.", 6);
        TRIAL_Leave();
        break;
    default:
        break;
    }
}

void TRIAL_Draw(void)
{
    char szText[64];

    if (!TRIAL_IsOn()) {
        return;
    }
    if (s_nPhase == PHASE_FIGHT) {
        snprintf(szText, sizeof szText, "Fire trial   Wave %d / %d   Enemies left: %d", s_nWave, TRIAL_WAVES, s_nLeft);
    } else if (s_nPhase == PHASE_BREAK) {
        snprintf(szText, sizeof szText, "Fire trial   Wave %d / %d in %d", s_nWave, TRIAL_WAVES,
                 (s_nTime + SECOND - 1) / SECOND);
    } else if (s_nPhase == PHASE_DONE) {
        snprintf(szText, sizeof szText, "Fire trial cleared   Back to the village in %d", (s_nTime + SECOND - 1) / SECOND);
    } else {
        snprintf(szText, sizeof szText, "Fire trial   Open the chest");
    }
    FIGHTINFO_DrawNote(szText, (int)SGL_GetScreenWidth() / 2, 80); /* below the plate of a boss */
}
