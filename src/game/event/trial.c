/* trial.c - see trial.h. */
#include "game/event/trial.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/element.h"
#include "game/char/weaponfxart.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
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
#include "game/event/triallook.h"
#include "game/event/trialmap.h"
#include "game/event/trialtrap.h"
#include "game/hud/fightinfo.h"
#include "game/item/mixsystem.h"
#include "game/monster/gensystem.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"

/* Rows of the tables that ours are copies of, or that they point to */
#define ITEM_MATERIAL   33   /* mithril */
#define ITEM_MANA_GEM   9
#define ITEM_WEAPON     64   /* what the recipes that change a weapon have as result */
#define EXPR_COST       176  /* as Chaos: 700 for each level */
#define NPC_MERCHANT    3    /* the purple cloak */
#define NPC_CHEST       212  /* the large one */
#define MAP_VILLAGE     325  /* Mist Village */
#define MAP_ARENA       381  /* Blazing Desert 2: its music; its place in the tables */

/* ---- rows: the materials and the recipes ------------------------------------------------------ */

/* In this order, since saves hold the numbers: shard and core of Fire, the rune, the gem, shard and core of each
 * other element */
#define ROW_RUNE     2
#define ROW_GEM      3
#define ROW_ELEMENTS 4
#define ROWS         (ROW_ELEMENTS + 2 * (ELEMENT_COUNT - 1))

static EXTRATABLE s_aItemTable[ROWS], s_aDescTable[ROWS];
static EXTRATABLE s_aStuffTable[ELEMENT_COUNT * 2], s_aRecipeTable[ELEMENT_COUNT];
static int s_nFirstItem = -1;
static int s_nFirstRecipe = -1;

static void trial_RemoveRows(EXTRATABLE *pTable, int nCount)
{
    while (nCount-- > 0) { /* the last one first */
        if (pTable[nCount].pNew != NULL) {
            EXTRATABLE_RemoveRow(&pTable[nCount]);
        }
    }
}

void TRIAL_DestroyItems(void)
{
    trial_RemoveRows(s_aRecipeTable, ELEMENT_COUNT);
    trial_RemoveRows(s_aStuffTable, ELEMENT_COUNT * 2);
    trial_RemoveRows(s_aDescTable, ROWS);
    trial_RemoveRows(s_aItemTable, ROWS);
    s_nFirstItem = s_nFirstRecipe = -1;
}

static uint16_t trial_GetElementText(int nElement, int nText)
{
    return (uint16_t)(MEMORYTEXT_ELEMENTS + nElement * ELEMENTTEXT_COUNT + nText);
}

static int trial_AddItem(int nRow, int nLike, int nNameText, int nDescText)
{
    ITEMDATABASE_Record *pItem = EXTRATABLE_ADD(&s_aItemTable[nRow], ITEMDATABASE);
    ITEMDESCBASE_Record *pDesc;

    if (pItem == NULL) {
        return 0;
    }
    *pItem = *ITEMDATABASE_GET(nLike);
    pItem->nNameText = (uint16_t)nNameText;
    if (nDescText == 0) {
        return 1;
    }
    pItem->nFlags = ITEMDATA_STACK;
    pItem->nClassMask = ITEMDATA_NODROP | ITEMDATA_NOSHOP;
    pDesc = EXTRATABLE_ADD(&s_aDescTable[nRow], ITEMDESCBASE);
    if (pDesc == NULL) {
        return 0;
    }
    pDesc->nItemID = (uint16_t)(s_nFirstItem + nRow);
    pDesc->nDescText = (uint16_t)nDescText;
    return 1;
}

static int trial_GetRow(int nElement, int nItem)
{
    return nItem == TRIALITEM_RUNE ? ROW_RUNE : nElement == ELEMENT_FIRE ? nItem : ROW_ELEMENTS + (nElement - 1) * 2 + nItem;
}

static int trial_AddItems(void)
{
    s_nFirstItem = ITEMDATABASE_nRecordCount;
    for (int i = 0; i < ROWS; i++) {
        const int nElement = i < ROW_ELEMENTS ? ELEMENT_FIRE : (i - ROW_ELEMENTS) / 2 + 1, nItem = i % 2; /* both begin even */
        const int bDone = i == ROW_GEM    ? trial_AddItem(i, ITEM_MANA_GEM, MEMORYTEXT_TRIAL_GEM, 0)
                          : i == ROW_RUNE ? trial_AddItem(i, ITEM_MATERIAL, MEMORYTEXT_TRIAL_RUNE, MEMORYTEXT_TRIAL_RUNE_DESC)
                                          : trial_AddItem(i, ITEM_MATERIAL, trial_GetElementText(nElement, ELEMENTTEXT_MATERIAL + nItem),
                                                          trial_GetElementText(nElement, ELEMENTTEXT_MATERIAL_DESC + nItem));

        if (!bDone) {
            return 0;
        }
    }
    return 1;
}

static int trial_AddRecipe(int nElement)
{
    static const uint8_t s_aStuff[2][2] = {{TRIALITEM_SHARD, 15}, {TRIALITEM_RUNE, 1}};
    const int nFirst = MIXTUREBASE_nRecordCount;
    RECIPEBASE_Record *pRecipe;

    for (int i = 0; i < 2; i++) {
        MIXTUREBASE_Record *pStuff = EXTRATABLE_ADD(&s_aStuffTable[nElement * 2 + i], MIXTUREBASE);

        if (pStuff == NULL) {
            return 0;
        }
        pStuff->nItemID = (uint16_t)(s_nFirstItem + trial_GetRow(nElement, s_aStuff[i][0]));
        pStuff->nCount = s_aStuff[i][1];
    }
    pRecipe = EXTRATABLE_ADD(&s_aRecipeTable[nElement], RECIPEBASE);
    if (pRecipe == NULL) {
        return 0;
    }
    *pRecipe = *RECIPEBASE_GET(RECIPE_CHAOS);
    pRecipe->nNameText = trial_GetElementText(nElement, ELEMENTTEXT_RECIPE);
    pRecipe->nResultItem = ITEM_WEAPON;
    pRecipe->nStuffStart = (uint16_t)nFirst;
    pRecipe->nStuffCount = 2;
    pRecipe->nCostExpr = EXPR_COST;
    return 1;
}

void TRIAL_CreateItems(void)
{
    int bDone;

    TRIAL_DestroyItems();
    if (ITEMDATABASE_nRecordCount <= ITEM_MATERIAL || ITEMDATABASE_nRecordCount + ROWS > ITEM_ID_LIMIT ||
        RECIPEBASE_nRecordCount <= RECIPE_CHAOS) {
        return;
    }
    s_nFirstRecipe = RECIPEBASE_nRecordCount;
    bDone = trial_AddItems();
    for (int i = 0; i < ELEMENT_COUNT && bDone; i++) {
        bDone = trial_AddRecipe(i);
    }
    if (!bDone) {
        TRIAL_DestroyItems();
    }
}

int TRIAL_GetItemID(int nElement, int nItem)
{
    return s_nFirstItem < 0 ? -1 : s_nFirstItem + trial_GetRow(nElement, nItem);
}

int TRIAL_GetItemIcon(int nItemID)
{
    const int nRow = nItemID - s_nFirstItem;

    if (s_nFirstItem < 0 || nRow < 0 || nRow >= ROWS || nRow == ROW_GEM) {
        return -1;
    }
    if (nRow < ROW_ELEMENTS) {
        return TRIALICON_EMBER + nRow;
    }
    return TRIALICON_MATERIALS + (nRow - ROW_ELEMENTS) / 2 + nRow % 2 * (ELEMENT_COUNT - 1);
}

int TRIAL_GetGemID(void)
{
    return s_nFirstItem < 0 ? -1 : s_nFirstItem + ROW_GEM;
}

SPR *TRIAL_GetDropSprite(int nItemID)
{
    return s_nFirstItem >= 0 && nItemID == TRIAL_GetGemID() ? TRIALICON_GetDropSprite(TRIALDROP_GEM)
                                                            : TRIALICON_GetDropSprite(TRIAL_GetItemIcon(nItemID));
}

int TRIAL_GetRecipeElement(int nRecipe)
{
    return s_nFirstRecipe >= 0 && nRecipe >= s_nFirstRecipe && nRecipe < s_nFirstRecipe + ELEMENT_COUNT ? nRecipe - s_nFirstRecipe : -1;
}

static int trial_GetQuestThing(void);

int TRIAL_MakeWeapon(ITEM *pItem, int nElement)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(nElement);

    if (pInfo->nOption >= ITEMOPTINFOBASE_nRecordCount ||
        !ITEM_AddOptionEx(pItem, ITEMOPT_KIND_ITEM, pInfo->nOption, pInfo->nChance)) {
        return 0;
    }
    QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, trial_GetQuestThing(), 0);
    return 1;
}

/* ---- rows: the monsters and the quest ----------------------------------------------------------- */

/* Four for each element, and behind those of Fire one that only stands for a thing that the quest counts */
#define MONSTER_WEAPON TRIALMONSTER_COUNT
#define MONSTERS       (ELEMENT_COUNT * TRIALMONSTER_COUNT + 1)

static EXTRATABLE s_aMonsterTable[MONSTERS];
static EXTRATABLE s_aGoalTable[2], s_GroupTable, s_QuestTable;
static int s_nFirstMonster = -1;
static int s_nQuestID = -1;

void TRIAL_DestroyQuest(void)
{
    trial_RemoveRows(&s_QuestTable, 1);
    trial_RemoveRows(&s_GroupTable, 1);
    trial_RemoveRows(s_aGoalTable, 2);
    trial_RemoveRows(s_aMonsterTable, MONSTERS);
    s_nFirstMonster = s_nQuestID = -1;
}

static int trial_GetQuestThing(void)
{
    return s_nFirstMonster < 0 ? -1 : s_nFirstMonster + MONSTER_WEAPON;
}

int TRIAL_GetMonsterID(int nElement, int nMonster)
{
    return s_nFirstMonster < 0 ? -1 : s_nFirstMonster + nElement * TRIALMONSTER_COUNT + nMonster + (nElement > 0);
}

/* The element of a monster of ours, -1: another one. *pnMonster: which of the four */
static int trial_FindMonster(const CHAR *pChar, int *pnMonster)
{
    int nRow = pChar->nID - s_nFirstMonster;

    if (pChar->nType != CHAR_TYPE_MONSTER || s_nFirstMonster < 0 || nRow < 0 || nRow >= MONSTERS || nRow == MONSTER_WEAPON) {
        return -1;
    }
    nRow -= nRow > MONSTER_WEAPON;
    *pnMonster = nRow % TRIALMONSTER_COUNT;
    return nRow / TRIALMONSTER_COUNT;
}

static int trial_AddMonsters(void)
{
    s_nFirstMonster = MONDATABASE_nRecordCount;
    for (int i = 0; i < MONSTERS; i++) {
        const int nRow = i - (i > MONSTER_WEAPON), nMonster = nRow % TRIALMONSTER_COUNT;
        const ELEMENTMONSTER *pLook = &ELEMENT_GetInfo(nRow / TRIALMONSTER_COUNT)->aMonster[nMonster];
        MONDATABASE_Record *pMonster = EXTRATABLE_ADD(&s_aMonsterTable[i], MONDATABASE);

        if (pMonster == NULL) {
            return 0;
        }
        *pMonster = *MONDATABASE_GET(pLook->nLook);
        if (i == MONSTER_WEAPON) {
            pMonster->nNameText = MEMORYTEXT_TRIAL_WEAPON;
            continue;
        }
        pMonster->nNameText = trial_GetElementText(nRow / TRIALMONSTER_COUNT, ELEMENTTEXT_MONSTER + nMonster);
        if (pLook->nPalette != ELEMENT_OWN_PALETTE) {
            pMonster->nPalette = pLook->nPalette;
        }
        pMonster->nFlags = nMonster == TRIALMONSTER_BOSS1 ? 1 : nMonster == TRIALMONSTER_BOSS2 ? 2 : 0;
        if (nMonster >= TRIALMONSTER_BOSS1) {
            pMonster->nDrawFlags |= MONSTER_NO_DROP; /* the chest has it */
        }
    }
    return 1;
}

void TRIAL_CreateQuest(void)
{
    static const uint8_t s_aGoal[2] = {TRIALMONSTER_BOSS2, MONSTER_WEAPON}; /* the boss of any element counts as that of Fire */
    QUESTGROUPBASE_Record *pGroup;
    QUESTINFOBASE_Record *pInfo;

    TRIAL_DestroyQuest();
    if (MONDATABASE_nRecordCount <= 552 || !trial_AddMonsters()) {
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

enum { KEEPER_ELEMENTS, KEEPER_LEAVE, KEEPER_FUNCS };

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
            pFunc->nNameText = (uint16_t)(MEMORYTEXT_TRIAL_ELEMENTS + i);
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
        NPCTASKLIST_Add(NPCTASK_FUNCTION, NPCFUNC_TRIAL + KEEPER_ELEMENTS);
    }
    return 1;
}

int TRIAL_HasHub(int nNPCID)
{
    return s_nKeeperID >= 0 && nNPCID == s_nKeeperID && !TRIAL_IsOn() && !trial_IsTooYoung();
}

int TRIAL_GetQuestMark(void)
{
    const int nState = s_nQuestID < 0 ? QUESTSTATE_ENDED : QUESTSYSTEM_pState[s_nQuestID];

    return nState == QUESTSTATE_NONE ? 1 : nState == QUESTSTATE_READY ? 2 : 0;
}

void TRIAL_ExeFunction(int nFuncID)
{
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
    if (nFuncID == NPCFUNC_TRIAL + KEEPER_ELEMENTS) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_TALENTS);
        return;
    }
    TRIAL_Leave();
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

/* ---- the colours of an element ---- */

static uint16_t s_aMonsterTint[0x10000]; /* RGB565, for s_nTint */
static int s_nTint = -1;

static void trial_MakeTint(int nElement)
{
    if (s_nTint == nElement) {
        return;
    }
    s_nTint = nElement;
    for (int i = 0; i < 0x10000; i++) {
        const int aOld[3] = {(i >> 11) * 255 / 31, (i >> 5 & 63) * 255 / 63, (i & 31) * 255 / 31};
        const int nLight = (aOld[0] * 30 + aOld[1] * 52 + aOld[2] * 18) / 100;
        int aMonster[3];

        for (int k = 0; k < 3; k++) {
            aMonster[k] = TRIALLOOK_Mix(WEAPONFXART_aColor[nElement + 1], WEAPONFXART_STEPS, nLight, k, aOld[k], 78);
        }
        s_aMonsterTint[i] = (uint16_t)(aMonster[0] >> 3 << 11 | aMonster[1] >> 2 << 5 | aMonster[2] >> 3);
    }
}

const uint16_t *TRIAL_GetGroundTint(void)
{
    return TRIAL_IsOn() ? TRIALLOOK_GetTint() : NULL;
}

int TRIAL_GetMapColor(int nMapID, int nColor)
{
    return nMapID == MAP_ARENA && (TRIAL_IsOn() || TRIAL_IsTravelling()) ? TRIALLOOK_GetMapColor() : nColor;
}

/* Gives the sprites of a frame other colours until TRIAL_EndCloak. pPalette: what they would be drawn with, NULL
 * their own; pTint: NULL for the cloak */
static void trial_Recolour(int nPack, int nAnimation, int nFrame, const SNAPAL *pPalette, const uint16_t *pTint)
{
    const SNAANIFRAME *pKey = SNAANI_GetAniFrame(SNASYS_GetAnimation(nPack, nAnimation), nFrame);
    const SNAFRAME *pFrame = pKey != NULL ? SNASYS_GetFrame(nPack, pKey->nFrameID) : NULL;

    for (int i = 0; pFrame != NULL && i < pFrame->nLayers && s_nCloaks < CLOAK_SPRITES; i++) {
        const SNAFRAMELAYER *pLayer = SNAFRAME_GetLayer(pFrame, i);
        SPR *pSpr = pLayer->nFlags & SNAFRAMELAYER_COSTUME ? NULL : SNASYS_GetSprite(nPack, pLayer->nSpriteID);
        const uint16_t *pColor = pSpr == NULL ? NULL : pPalette != NULL ? pPalette->pColors : pSpr->pPalette;
        int nColors, bDone = pColor == NULL;

        for (int j = 0; j < s_nCloaks; j++) {
            bDone |= s_apCloak[j] == pSpr;
        }
        if (bDone) {
            continue;
        }
        nColors = pPalette != NULL ? MATH_Min(pPalette->nColors, 256) : SPR_COLOR_COUNT(pSpr);
        for (int j = 0; j < nColors; j++) {
            s_aaCloak[s_nCloaks][j] =
                (uint16_t)(j == pSpr->nTransparent ? pColor[j] : pTint != NULL ? pTint[pColor[j]] : trial_Blacken(pColor[j]));
        }
        SPR_SetPalette(pSpr, s_aaCloak[s_nCloaks]);
        s_apCloak[s_nCloaks++] = pSpr;
    }
}

void TRIAL_BeginCloak(const CHAR *pChar, int nPack, int nAnimation, int nFrame)
{
    s_nCloaks = 0;
    if (s_nKeeperID >= 0 && pChar->nType == CHAR_TYPE_NPC && pChar->nID == s_nKeeperID && GRP_nBPP == 2) {
        trial_Recolour(nPack, nAnimation, nFrame, NULL, NULL);
    }
}

int TRIAL_BeginTint(const CHAR *pChar, int nPack, int nAnimation, int nFrame, int nPalette)
{
    int nMonster;
    const int nElement = GRP_nBPP == 2 ? trial_FindMonster(pChar, &nMonster) : -1;

    s_nCloaks = 0;
    if (nElement < 0 || !ELEMENT_GetInfo(nElement)->aMonster[nMonster].bTint) {
        return 0;
    }
    trial_MakeTint(nElement);
    trial_Recolour(nPack, nAnimation, nFrame, nPalette < 0 ? NULL : SNASYS_GetPalette(nPack, nPalette), s_aMonsterTint);
    return s_nCloaks > 0;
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
#define BOSS_GUARDS  8  /* monsters in the wave of a boss, half of them beside him */
#define FIRST_BREAK  (4 * SECOND)
#define EMBER_CHANCE 15 /* percent */
#define GEM_CHANCE   30 /* percent of the monsters leave one */
#define PACK_SIZE    5
#define VIEW_X       13 /* cells: a pack waits further away from the party, where nobody sees it */
#define VIEW_Y       10
#define SEARCH_TIME  (20 * SECOND) /* without a kill, then the small map shows who is left */
#define SEARCH_LEFT  4             /* or when there are so few */
#define PLACES_MAX   (MAP_MAX_W * MAP_MAX_H)

/* Cells where she stands and where the party comes to, on both maps */
#define VILLAGE_KEEPER_X 25
#define VILLAGE_KEEPER_Y 18
#define VILLAGE_X        25
#define VILLAGE_Y        20

enum { PHASE_OFF, PHASE_TRAVEL, PHASE_BREAK, PHASE_FIGHT, PHASE_CHEST, PHASE_DONE, PHASE_FAILED };

static int s_nPhase;
static int s_nTime; /* frames left of a break */
static int s_nWave;
static int s_bWarned; /* of the traps, once in each trial */
static int s_nFirstWave = 1;
static int s_nLeft;  /* monsters of the wave */
static int s_nSearch; /* frames since one of them has fallen */
static uint32_t s_nSeed;
static int s_nWishLook = -1, s_nWishShape = -1; /* for tests */
static unsigned s_nDead; /* a bit for each member of the party who was dead on the way in */
static int s_nBossX, s_nBossY;
static int s_nElement;
static uint8_t s_aBestWave[ELEMENT_COUNT]; /* in the save file, as the next one */
static uint16_t s_aClears[ELEMENT_COUNT];

int TRIAL_IsOn(void)
{
    return s_nPhase > PHASE_TRAVEL;
}

const char *TRIAL_GetName(void)
{
    static char s_szName[32];

    snprintf(s_szName, sizeof s_szName, "%s trial", ELEMENT_GetInfo(s_nElement)->szName);
    return s_szName;
}

int TRIAL_IsTravelling(void)
{
    return s_nPhase == PHASE_TRAVEL;
}

int TRIAL_GetWave(void)
{
    return s_nWave;
}

int TRIAL_GetElement(void)
{
    return s_nElement;
}

int TRIAL_GetBestWave(int nElement)
{
    return s_aBestWave[nElement];
}

int TRIAL_GetClears(int nElement)
{
    return s_aClears[nElement];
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
    memset(s_aBestWave, 0, sizeof s_aBestWave);
    memset(s_aClears, 0, sizeof s_aClears);
}

#define SAVE_VERSION 2
#define SAVE_ENTRY   3 /* of an element; version 1 has only Fire */
#define SAVE_SIZE    (ELEMENT_COUNT * SAVE_ENTRY) /* without the header */

int TRIAL_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, TRIAL_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        MEM_WriteUint8_S(&q, s_aBestWave[i]);
        MEM_WriteUint16_S(&q, s_aClears[i]);
    }
    return (int)(q - p);
}

void TRIAL_Load(const uint8_t *pBlock)
{
    TRIAL_Initialize();
    for (int i = 0; pBlock != NULL && i < ELEMENT_COUNT && (i + 1) * SAVE_ENTRY <= pBlock[3]; i++) {
        s_aBestWave[i] = (uint8_t)MATH_Min(pBlock[4 + i * SAVE_ENTRY], TRIAL_WAVES);
        s_aClears[i] = MEM_ReadUint16(pBlock + 5 + i * SAVE_ENTRY);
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

void TRIAL_SetSeed(uint32_t nSeed)
{
    s_nSeed = nSeed;
}

void TRIAL_SetLook(int nLook, int nShape)
{
    s_nWishLook = nLook;
    s_nWishShape = nShape;
}

uint8_t *TRIAL_BuildMap(int nMapID, const uint8_t *pMap, int nSize)
{
    uint32_t nSeed;

    if (s_nPhase != PHASE_TRAVEL || nMapID != MAP_ARENA) {
        return NULL;
    }
    nSeed = s_nSeed != 0 ? s_nSeed : (uint32_t)MATH_GetRandom(1, 1000000);
    s_nSeed = 0;
    return TRIALMAP_Build(pMap, nSize, TRIALLOOK_GetGround(), TRIALLOOK_GetShape(), nSeed, &nSize);
}

void TRIAL_OnMapLoad(void)
{
    const int bEnter = s_nPhase == PHASE_TRAVEL && MAP_nID == MAP_ARENA;

    s_nPhase = PHASE_OFF;
    ELEMENT_Forget(NULL);
    TRIALTRAP_Clear();
    if (s_nKeeperID < 0) {
        return;
    }
    if (bEnter) {
        trial_EmptyArena();
        for (int i = 0; i < PARTY_MAX; i++) { /* the way in heals nobody */
            if (s_nDead >> i & 1 && PARTY_GetMember(i) != NULL && PARTY_GetMember(i)->nState != CHAR_STATE_DEAD) {
                CHAR_SetSituation(PARTY_GetMember(i), CHAR_STATE_DEAD);
            }
        }
        trial_PlaceNPC(s_nKeeperID, TRIALMAP_KEEPER_X * 16 + 8, TRIALMAP_KEEPER_Y * 16 + 8);
        TRIALTRAP_Place(s_nElement, TRIALMAP_START_X, TRIALMAP_START_Y);
        s_nPhase = PHASE_BREAK;
        s_nTime = FIRST_BREAK;
        s_nWave = s_nFirstWave;
        s_nFirstWave = 1;
        s_nLeft = 0;
        s_bWarned = 0;
    } else if (MAP_nID == MAP_VILLAGE) {
        trial_PlaceNPC(s_nKeeperID, VILLAGE_KEEPER_X * 16 + 8, VILLAGE_KEEPER_Y * 16 + 8);
    }
}

void TRIAL_SetWave(int nWave)
{
    s_nFirstWave = MATH_Min(MATH_Max(nWave, 1), TRIAL_WAVES);
}

void TRIAL_Start(int nElement)
{
    if (GAMESTATE_nState != GAMESTATE_PLAY || s_nPhase != PHASE_OFF || trial_IsTooYoung()) {
        return;
    }
    s_nElement = nElement;
    trial_MakeTint(nElement);
    TRIALLOOK_Choose(nElement, s_nWishLook, s_nWishShape);
    s_nDead = 0;
    for (int i = 0; i < PARTY_MAX; i++) {
        s_nDead |= (unsigned)(PARTY_GetMember(i) != NULL && PARTY_GetMember(i)->nState == CHAR_STATE_DEAD) << i;
    }
    s_nPhase = PHASE_TRAVEL;
    TELEPORT_Go(MAP_ARENA, TRIALMAP_START_X, TRIALMAP_START_Y, DIR_DOWN);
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

/* Who has fallen lies in the village then, and not in a desert that nobody can come back to */
static void trial_CarryDead(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_DEAD && pMember->nMercenarySlot >= 0 &&
            MERCENARYSYSTEM_pSlotList[pMember->nMercenarySlot].nMapID == MAP_ARENA) {
            MERCENARYSYSTEM_SetLocation(pMember, MAP_VILLAGE, VILLAGE_X * 16 + 8, VILLAGE_Y * 16 + 8);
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
    trial_CarryDead();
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

/* The row of a monster takes the strength of the wave; all of the wave before are dead by then. They
 * come in packs, and no potion works, so each of them is weaker than on a usual map */
static void trial_SetStrength(int nMonster)
{
    static const uint16_t s_aRate[TRIALMONSTER_COUNT][2] = {{110, 175}, {130, 160}, {730, 345}, {1480, 260}};
    const int nLevel = MATH_Min(MATH_Max(PLAYER_pMainPlayer->nLevel, TRIAL_LEVEL), 120);
    MONDATABASE_Record *pRow =
        (MONDATABASE_Record *)(MONDATABASE_pData + (size_t)TRIAL_GetMonsterID(s_nElement, nMonster) * MONDATABASE_nRecordSize);

    pRow->nLevel = (uint8_t)nLevel;
    pRow->nAttr1E = (uint32_t)(trial_Interpolate(nLevel, 1) * (22 + 2 * s_nWave) / 100 * s_aRate[nMonster][0] / 100);
    pRow->nAttr04 = (uint16_t)(trial_Interpolate(nLevel, 2) * (8 + s_nWave * 3 / 5) / 100 * s_aRate[nMonster][1] / 100);
}

typedef struct TRIALPLACE {
    uint8_t nX, nY;
} TRIALPLACE;

/* The cells where one can walk to from nCX, nCY and not further away from it than nReach to any side */
static int trial_FindPlaces(int nCX, int nCY, int nReach, TRIALPLACE *pPlace)
{
    static const int8_t s_aStep[][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
    static uint8_t s_aSeen[MAP_MAX_H][MAP_MAX_W];
    int nPlaces = 1;

    memset(s_aSeen, 0, sizeof s_aSeen);
    pPlace[0] = (TRIALPLACE){(uint8_t)nCX, (uint8_t)nCY};
    s_aSeen[nCY][nCX] = 1;
    for (int i = 0; i < nPlaces; i++) {
        for (int k = 0; k < 4; k++) {
            const int x = pPlace[i].nX + s_aStep[k][0], y = pPlace[i].nY + s_aStep[k][1];

            if (x < 1 || y < 1 || x >= MAP_nW - 1 || y >= MAP_nH - 1 || s_aSeen[y][x] || MATH_Abs(x - nCX) > nReach ||
                MATH_Abs(y - nCY) > nReach || MAP_IsBlocking(x, y)) {
                continue;
            }
            s_aSeen[y][x] = 1;
            pPlace[nPlaces++] = (TRIALPLACE){(uint8_t)x, (uint8_t)y};
        }
    }
    return nPlaces;
}

static void trial_AddMonster(int nMonster, TRIALPLACE place)
{
    CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, TRIAL_GetMonsterID(s_nElement, nMonster));

    if (pMonster != NULL) {
        pMonster->nX = (int16_t)(place.nX * 16 + 8);
        pMonster->nY = (int16_t)(place.nY * 16 + 8);
        CHAR_SetSituation(pMonster, CHAR_STATE_FADE_IN);
    }
}

#define PACKS_MAX 8
#define TRIES     60
#define FAR       18 /* cells: far enough */

static TRIALPLACE s_aPack[PACKS_MAX]; /* of this wave */
static int s_nPacks;

/* A place for a pack: out of sight, and far enough from the party and from the others, or the best of some */
static TRIALPLACE trial_ChoosePack(const TRIALPLACE *pPlace, int nPlaces)
{
    const int nPX = PLAYER_pActivePlayer->nX >> 4, nPY = PLAYER_pActivePlayer->nY >> 4;
    TRIALPLACE best = pPlace[nPlaces - 1]; /* the longest way */
    int nBest = -1;

    for (int i = 0; i < TRIES; i++) {
        const TRIALPLACE place = pPlace[MATH_GetRandom(0, nPlaces - 1)];
        int nNear = MATH_Min(MATH_GetDistance(place.nX, place.nY, nPX, nPY), FAR); /* not always the corners */

        if (MATH_Abs(place.nX - nPX) <= VIEW_X && MATH_Abs(place.nY - nPY) <= VIEW_Y) {
            continue;
        }
        for (int k = 0; k < s_nPacks; k++) {
            nNear = MATH_Min(nNear, MATH_GetDistance(place.nX, place.nY, s_aPack[k].nX, s_aPack[k].nY));
        }
        if (nNear > nBest) {
            nBest = nNear;
            best = place;
        }
    }
    return best;
}

/* nCount usual monsters, and a boss (-1 none) in the middle of them */
static void trial_AddPack(int nCount, int nBoss)
{
    static TRIALPLACE s_aPlace[PLACES_MAX];
    int nPlaces = trial_FindPlaces(PLAYER_pActivePlayer->nX >> 4, PLAYER_pActivePlayer->nY >> 4, MAP_MAX_W, s_aPlace);
    const TRIALPLACE pack = trial_ChoosePack(s_aPlace, nPlaces);

    if (s_nPacks < PACKS_MAX) {
        s_aPack[s_nPacks++] = pack;
    }
    nPlaces = trial_FindPlaces(pack.nX, pack.nY, nBoss >= 0 ? 3 : 2, s_aPlace);
    if (nBoss >= 0) {
        trial_AddMonster(nBoss, pack);
    }
    for (int i = 0; i < nCount; i++) {
        const int nPlace = nPlaces > 1 ? MATH_GetRandom(1, nPlaces - 1) : 0; /* 0 is the middle */

        trial_AddMonster((i + s_nPacks + s_nWave) % 3 == 0 ? TRIALMONSTER_SECOND : TRIALMONSTER_FIRST, s_aPlace[nPlace]);
        if (nPlaces > 1) {
            s_aPlace[nPlace] = s_aPlace[--nPlaces];
        }
    }
}

static int trial_CountMonsters(void)
{
    int nCount = 0, nMonster;

    CHAR_FOR_EACH (pChar) {
        nCount += pChar->nState != CHAR_STATE_FREE && trial_FindMonster(pChar, &nMonster) >= 0;
    }
    return nCount;
}

static void trial_BeginWave(void)
{
    const int bBoss = s_nWave % 5 == 0;
    char szText[64];

    for (int i = 0; i < TRIALMONSTER_COUNT; i++) {
        trial_SetStrength(i);
    }
    s_nPacks = 0;
    if (bBoss) {
        trial_AddPack(BOSS_GUARDS / 2, s_nWave == TRIAL_WAVES ? TRIALMONSTER_BOSS2 : TRIALMONSTER_BOSS1);
    }
    for (int nLeft = bBoss ? BOSS_GUARDS / 2 : WAVE_SIZE; nLeft > 0;) {
        const int nPacks = (nLeft + PACK_SIZE - 1) / PACK_SIZE, nCount = (nLeft + nPacks - 1) / nPacks;

        trial_AddPack(nCount, -1);
        nLeft -= nCount;
    }
    s_nLeft = trial_CountMonsters();
    s_nSearch = 0;
    snprintf(szText, sizeof szText, bBoss ? "Wave %d: a boss is here. Find it!" : "Wave %d: find them all!", s_nWave);
    trial_Say(szText, 2);
    SOUNDSYSTEM_Play(0x1b);
    s_nPhase = PHASE_FIGHT;
}

int TRIAL_IsMarked(const CHAR *pChar)
{
    return s_nPhase == PHASE_FIGHT && pChar->nType == CHAR_TYPE_MONSTER && CHAR_GetPartyIndex(pChar) < 0 &&
           (s_nLeft <= SEARCH_LEFT || s_nSearch >= SEARCH_TIME);
}

void TRIAL_OnDie(CHAR *pChar)
{
    int nMonster;

    if (!TRIAL_IsOn() || trial_FindMonster(pChar, &nMonster) < 0) {
        return;
    }
    if (nMonster >= TRIALMONSTER_BOSS1) {
        s_nBossX = pChar->nX;
        s_nBossY = pChar->nY;
        if (nMonster == TRIALMONSTER_BOSS2 && s_nElement != ELEMENT_FIRE) { /* the quest asks for that one */
            QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_KILL, TRIAL_GetMonsterID(ELEMENT_FIRE, TRIALMONSTER_BOSS2), 0);
        }
    } else {
        if (MAPITEMSYSTEM_nCount > MAPITEMSYSTEM_POOL_SIZE - 6) { /* before other things take their places */
            trial_CollectMaterials();
        }
        if (MATH_GetRandom(1, 100) <= EMBER_CHANCE) {
            MAPITEMSYSTEM_CreateItem(TRIAL_GetItemID(s_nElement, TRIALITEM_SHARD), 1, pChar->nX, pChar->nY);
        }
        if (MATH_GetRandom(1, 100) <= GEM_CHANCE) {
            MAPITEMSYSTEM_CreateItem(TRIAL_GetGemID(), 1, pChar->nX + 10, pChar->nY + 4);
        }
    }
}

static void trial_EndWave(void)
{
    s_aBestWave[s_nElement] = (uint8_t)MATH_Max(s_aBestWave[s_nElement], s_nWave);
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
    MAPITEMSYSTEM_CreateItem(TRIAL_GetItemID(s_nElement, nItem), 1, pBox->nX + nAside, pBox->nY + 14);
}

int TRIAL_OpenChest(const CHAR *pBox)
{
    const ELEMENTINFO *pInfo = ELEMENT_GetInfo(s_nElement);
    char szText[160];

    if (!TRIAL_IsOn() || pBox == NULL || pBox->nID != NPC_CHEST) {
        return 0;
    }
    if (s_nPhase != PHASE_CHEST) {
        return 1; /* it is fading away */
    }
    if (s_nWave < TRIAL_WAVES) {
        trial_Give(TRIALITEM_CORE, pBox, 0);
        for (int i = 0; i < PARTY_MAX; i++) {
            CHAR *pMember = PARTY_GetMember(i);

            if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL) { /* a rest half way */
                pMember->nLife = CHAR_GetAttr(pMember, CHAR_ATTR_MAX_HP);
                pMember->nMana = CHAR_GetAttr(pMember, CHAR_ATTR_MAX_MP);
            }
        }
        ELEMENT_AddPoints(s_nElement, 1);
        snprintf(szText, sizeof szText, "You get 1 %s and 1 talent point, and the party is healed. The next wave is on its way!",
                 pInfo->aszMaterial[1][0]);
        trial_Say(szText, 4);
        s_nWave++;
        s_nPhase = PHASE_BREAK;
        s_nTime = 6 * SECOND;
        return 1;
    }
    trial_Give(TRIALITEM_CORE, pBox, -20);
    trial_Give(TRIALITEM_CORE, pBox, 20);
    trial_Give(TRIALITEM_RUNE, pBox, 0);
    ELEMENT_AddPoints(s_nElement, 2);
    s_aClears[s_nElement] = (uint16_t)MATH_Min(s_aClears[s_nElement] + 1, UINT16_MAX);
    snprintf(szText, sizeof szText, "%s trial cleared! You get 2 x %s, 1 Blank Rune and 2 talent points.", pInfo->szName,
             pInfo->aszMaterial[1][0]);
    trial_Say(szText, 6);
    SOUNDSYSTEM_Play(0x3b);
    s_nPhase = PHASE_DONE;
    s_nTime = 8 * SECOND;
    return 1;
}

int TRIAL_RefusePotion(void)
{
    static int64_t s_nTold = INT64_MIN;
    const int64_t nNow = (int64_t)g_nGlobalCoolTimeCount;

    if (!TRIAL_IsOn()) {
        return 0;
    }
    if (nNow < s_nTold || nNow >= s_nTold + 3 * SECOND) {
        s_nTold = nNow;
        trial_Say("No potion works in the trial. Look for red gems!", 2);
    }
    return 1;
}

int TRIAL_OnWipeout(CHAR *pChar)
{
    if (!TRIAL_IsOn()) {
        return 0;
    }
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    pChar->nLife = MATH_Max(CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) / 10, 1);
    s_nPhase = PHASE_FAILED;
    return 1;
}

void TRIAL_Process(void)
{
    int nLeft;

    if (!TRIAL_IsOn() || GAMESTATE_nState != GAMESTATE_PLAY || PLAYER_pActivePlayer == NULL) {
        return;
    }
    TRIALTRAP_Process(s_nPhase == PHASE_FIGHT ? s_nWave : 0);
    switch (s_nPhase) {
    case PHASE_BREAK:
        if (s_nTime == FIRST_BREAK - SECOND / 2 && s_nLeft == 0 && !s_bWarned) {
            s_bWarned = 1;
            trial_Say("The ground is full of traps. Keep moving!", 3);
        }
        if (--s_nTime <= 0) {
            trial_BeginWave();
        }
        break;
    case PHASE_FIGHT:
        nLeft = trial_CountMonsters();
        s_nSearch = nLeft < s_nLeft ? 0 : s_nSearch + 1;
        s_nLeft = nLeft;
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
        trial_Say("The element was stronger this time. You keep what you found.", 6);
        TRIAL_Leave();
        break;
    default:
        break;
    }
}

void TRIAL_Draw(void)
{
    const char *szName = ELEMENT_GetInfo(s_nElement)->szName;
    char szText[80];

    if (!TRIAL_IsOn()) {
        return;
    }
    if (s_nPhase == PHASE_FIGHT) {
        snprintf(szText, sizeof szText, "%s trial   Wave %d / %d   Enemies left: %d", szName, s_nWave, TRIAL_WAVES, s_nLeft);
    } else if (s_nPhase == PHASE_BREAK) {
        snprintf(szText, sizeof szText, "%s trial   Wave %d / %d in %d", szName, s_nWave, TRIAL_WAVES,
                 (s_nTime + SECOND - 1) / SECOND);
    } else if (s_nPhase == PHASE_DONE) {
        snprintf(szText, sizeof szText, "%s trial cleared   Back to the village in %d", szName, (s_nTime + SECOND - 1) / SECOND);
    } else {
        snprintf(szText, sizeof szText, "%s trial   Open the chest", szName);
    }
    FIGHTINFO_DrawNote(szText, (int)SGL_GetScreenWidth() / 2, 80); /* below the plate of a boss */
}
