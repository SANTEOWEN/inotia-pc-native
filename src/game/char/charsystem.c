/* charsystem.c - CHARSYSTEM: the pool of characters on the map, their
 * creation, death and what they leave behind. */
#include "game/char/charsystem.h"

#include <stdio.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/fairy.h"
#include "game/char/element.h"
#include "game/char/mastermode.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/char/truesight.h"
#include "game/core/save.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/trial.h"
#include "game/hud/instantmsg.h"
#include "game/item/armortrait.h"
#include "game/monster/monsystem.h"
#include "game/state/clet.h"
#include "game/sys/checktime.h"
#include "game/sys/flurry.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"

CHAR  *CHARSYSTEM_pPool;
int8_t CHARSYSTEM_nHeroMercenarySlot;
char   CHARSYSTEM_pHeroName[CHAR_NAME_SIZE];

#define MAP_ID_SAME_LEVEL 0xc /* its monsters have the level of the hero */

/* ---- the pool --------------------------------------------------------------------- */

/* 0x001a4d2c size 84 */
void CHARSYSTEM_Initialize(void)
{
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR_SetSituation(&CHARSYSTEM_pPool[i], CHAR_STATE_FREE);
        CHAR_Initialize(&CHARSYSTEM_pPool[i]);
    }
}

/* 0x001a4d80 size 124 */
void CHARSYSTEM_Create(void)
{
    CHARSYSTEM_pPool = MEM_Malloc(CHARSYSTEM_POOL_SIZE * sizeof(CHAR));
    if (CHARSYSTEM_pPool == NULL) {
        return;
    }
    CHARSYSTEM_Initialize();
    MERCENARYSYSTEM_Create();
    MERCENARYGROUPSKILLSYSTEM_Create();
}

/* 0x001a4dfc size 112 */
void CHARSYSTEM_Destroy(void)
{
    MERCENARYGROUPSKILLSYSTEM_Destroy();
    MERCENARYSYSTEM_Destroy();
    if (CHARSYSTEM_pPool != NULL) {
        CHARSYSTEM_ClearAll();
        MEM_Free(CHARSYSTEM_pPool);
        CHARSYSTEM_pPool = NULL;
    }
}

/* 0x001a4e6c size 96 : nState stays as it is */
void CHARSYSTEM_ClearAll(void)
{
    if (CHARSYSTEM_pPool != NULL) {
        CHAR_FOR_EACH (pChar) {
            CHAR_Destroy(pChar);
        }
    }
}

/* 0x001a4ecc size 96 */
CHAR *CHARSYSTEM_Allocate(void)
{
    int i;

    if (CHARSYSTEM_pPool != NULL) {
        for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            CHAR *pChar = &CHARSYSTEM_pPool[i];

            if (pChar->nState == CHAR_STATE_FREE) {
                CHAR_Initialize(pChar);
                CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
                return pChar;
            }
        }
    }
    return NULL;
}

/* 0x001a4f2c size 56 */
void CHARSYSTEM_Free(CHAR *pChar)
{
    if (pChar != NULL && pChar->nState != CHAR_STATE_FREE) {
        CHAR_SetSituation(pChar, CHAR_STATE_FREE);
        CHAR_Destroy(pChar);
    }
}

/* 0x001a4f64 size 108 */
void CHARSYSTEM_FreeAll(void)
{
    if (CHARSYSTEM_pPool != NULL) {
        CHAR_FOR_EACH (pChar) {
            CHARSYSTEM_Free(pChar);
        }
    }
}

/* ---- looking for somebody ------------------------------------------------------------ */

/* 0x001a4fd0 size 188 : nType 0 (event scripts): nID 0 the hero, loaded from
 * the saved game if needed, 1 the hero, 2 the steered character */
CHAR *CHARSYSTEM_Find(int nType, int nID)
{
    if (nType == CHAR_TYPE_PLAYER) {
        if (GAMESTATE_nState != 1 || nID == 0) {
            return SAVE_LoadCharacterEx(GAMEINFO_nActiveSlot, CHARSYSTEM_nHeroMercenarySlot);
        }
        if (nID == 1) {
            return PLAYER_pMainPlayer;
        }
        if (nID == 2) {
            return PLAYER_pActivePlayer;
        }
    }
    return CHARSYSTEM_FindCharacter(nType, nID);
}

/* 0x001a79d0 size 80 */
CHAR *CHARSYSTEM_FindCharacter(int nType, int nID)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == nType && pChar->nID == nID) {
            return pChar;
        }
    }
    return NULL;
}

/* 0x001a508c size 80 */
CHAR *CHARSYSTEM_FindByLocation(int nX, int nY)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nX == nX && pChar->nY == nY) {
            return pChar;
        }
    }
    return NULL;
}

/* 0x001a6078 size 68 */
CHAR *CHARSYSTEM_FindAsMercenarySlot(int nSlot)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nMercenarySlot == nSlot) {
            return pChar;
        }
    }
    return NULL;
}

/* (name invented) */
static int charsystem_IsSummonOf(CHAR *pChar, const CHAR *pSummoner)
{
    const CHARSTATE *pState;

    if (pChar->nState != CHAR_STATE_NORMAL || !(pChar->nStateMask & (1u << CHARSTATE_SUMMONED))) {
        return 0;
    }
    pState = CHAR_FindCharState(pChar, CHARSTATE_SUMMONED);
    return pState != NULL && pState->pCaster == pSummoner;
}

/* 0x001a62c0 size 152 */
CHAR *CHARSYSTEM_FindSummon(CHAR *pSummoner)
{
    CHAR_FOR_EACH (pChar) {
        if (charsystem_IsSummonOf(pChar, pSummoner)) {
            return pChar;
        }
    }
    return NULL;
}

/* 0x001a7054 size 176 */
int CHARSYSTEM_FindPortrait(int nType, int nID)
{
    int i;

    for (i = 0; i < PORTRAITBASE_nRecordCount; i++) {
        if (PORTRAITBASE_GET(i)->nCharType == nType && PORTRAITBASE_GET(i)->nCharID == nID) {
            return i;
        }
    }
    return -1;
}

/* ---- creation ------------------------------------------------------------------------- */

/* 0x001a50dc size 372 : the class, level, stats and equipment of an NPC */
int CHARSYSTEM_ApplyNPCInfo(CHAR *pChar)
{
    int nLevel = 1;
    int i;

    if (pChar == NULL || pChar->nType != CHAR_TYPE_NPC) {
        return 0;
    }
    for (i = 0; i < NPCABILITYBASE_nRecordCount; i++) {
        const NPCABILITYBASE_Record *pAbility = NPCABILITYBASE_GET(i);
        ITEM *pItem;

        if (pAbility->nNpcID != pChar->nID) {
            continue;
        }
        switch (pAbility->nKind) {
        case 0:
            pChar->nClass = (int8_t)pAbility->nIndex;
            nLevel = pAbility->nValue;
            break;
        case 1:
            CHAR_SetStatBase(pChar, pAbility->nIndex,
                             CHAR_GetStatBase(pChar, pAbility->nIndex) + pAbility->nValue);
            break;
        case 2:
            pItem = ITEMSYSTEM_CreateItem(pAbility->nValue);
            if (pItem != NULL) {
                CHAR_SetEquipItem(pChar, pAbility->nIndex, pItem);
            }
            break;
        default:
            break;
        }
    }
    CHAR_SetLevel(pChar, nLevel);
    return 1;
}

/* 0x001a5930 size 152 */
int CHARSYSTEM_GetMonsterLevel(int nMonsterID, int nMapID)
{
    if (nMapID == MAP_ID_SAME_LEVEL) {
        return PLAYER_pMainPlayer->nLevel;
    }
    if (nMonsterID >= 0 && nMonsterID < 3) {
        return MAPINFOBASE_GET(nMapID)->nLevel;
    }
    return MONDATABASE_GET(nMonsterID)->nLevel;
}

/* (name invented) */
static void charsystem_EquipStartItem(CHAR *pChar, int nItemID)
{
    ITEM *pItem;

    if (nItemID == -1) {
        return;
    }
    pItem = ITEMSYSTEM_CreateItem(nItemID);
    if (pItem != NULL) {
        CHAR_SetEquipItem(pChar, ITEMCLASSBASE_GET(ITEM_GetData(pItem)->nItemClass)->nEquipSlot, pItem);
    }
}

/* CHARSYSTEM_Produce, a character of a class (name invented) */
static void charsystem_InitPlayer(CHAR *pChar, int nClass)
{
    const CHARCLASSBASE_Record *pClass = CHARCLASSBASE_GET(nClass);
    int i;

    pChar->nClass = (int8_t)nClass;
    pChar->nID = 0;
    pChar->nLevel = 1;
    CHAR_LearnAction(pChar, ACT_STAND, 1);
    CHAR_LearnAction(pChar, ACT_STAND_TOWN, 1);
    CHAR_LearnAction(pChar, ACT_WALK, 1);
    CHAR_LearnAction(pChar, ACT_WALK_TOWN, 1);
    for (i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatBase(pChar, i, CHAR_GetStatBase(pChar, i) + pClass->nStatBase[i]);
    }
    CHAR_OpenAllSkill(pChar);
    for (i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);

        if (pTrain->nClass == pChar->nClass) {
            CHAR_SetActGrade(pChar, pTrain->nActID, 0);
            CHAR_SetActMaxLevel(pChar, pTrain->nActID, pTrain->nMaxLevel);
        }
    }
    if (pClass->nStartAct != -1) {
        CHAR_LearnAction(pChar, pClass->nStartAct, 1);
    }
    pChar->nTeam = CHAR_TEAM_PARTY;
    charsystem_EquipStartItem(pChar, pClass->nStartItem1);
    charsystem_EquipStartItem(pChar, pClass->nStartItem2);
}

static void charsystem_InitMonster(CHAR *pChar, int nID)
{
    pChar->nClass = 0;
    pChar->nID = (uint16_t)nID;
    pChar->nLevel = (uint8_t)CHARSYSTEM_GetMonsterLevel(nID, MAP_nID);
    CHAR_LearnAction(pChar, ACT_STAND, 1);
    if (CHAR_GetDisplayType(pChar) != CHAR_DISPLAY_AREA) {
        CHAR_LearnAction(pChar, ACT_WALK, 1);
    }
    CHAR_LearnAction(pChar, ACT_STAND, 1);
    CHAR_LearnAction(pChar, ACT_DIE, 1);
    CHAR_LearnMonSkillSheet(pChar, 0, 1);
    pChar->nTeam = CHAR_TEAM_ENEMY;
}

static void charsystem_InitNPC(CHAR *pChar, int nID)
{
    pChar->nClass = 2;
    pChar->nLevel = 1;
    pChar->nID = (uint16_t)nID;
    switch (NPCINFOBASE_GET(nID)->nClass) {
    case 1:
        CHAR_LearnAction(pChar, ACT_STAND, 1);
        break;
    case 4:
        CHAR_LearnAction(pChar, ACT_STAND, 1);
        CHAR_LearnAction(pChar, ACT_STAND_TOWN, 1);
        CHAR_LearnAction(pChar, ACT_WALK, 1);
        CHAR_LearnAction(pChar, ACT_WALK_TOWN, 1);
        CHAR_LearnAction(pChar, ACT_DIE, 1);
        break;
    case 2:
    case 3:
        CHAR_LearnAction(pChar, ACT_STAND, 1);
        CHAR_LearnAction(pChar, ACT_WALK, 1);
        CHAR_LearnAction(pChar, ACT_DIE, 1);
        break;
    default:
        break;
    }
    CHARSYSTEM_ApplyNPCInfo(pChar);
    pChar->nTeam = CHAR_TEAM_NEUTRAL;
}

/* 0x001a5250 size 1760 */
CHAR *CHARSYSTEM_Produce(int nType, int nID)
{
    CHAR *pChar = CHARSYSTEM_Allocate();

    if (pChar == NULL) {
        return NULL;
    }
    pChar->nType = (int8_t)nType;
    if (nType == CHAR_TYPE_PLAYER) {
        charsystem_InitPlayer(pChar, nID);
    } else if (nType == CHAR_TYPE_MONSTER) {
        charsystem_InitMonster(pChar, nID);
    } else if (nType == CHAR_TYPE_NPC) {
        charsystem_InitNPC(pChar, nID);
    }
    CHAR_SetDefaultInfo(pChar);
    pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    pChar->ai.nLifeMark = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    CHAR_InitAIRepeatCount(pChar);
    if (GAMESTATE_nState == 1) {
        pChar->nControl = CHAR_CONTROL_EVENT;
    }
    MONSTERAI_Init(pChar);
    return pChar;
}

/* 0x001a79c8 size 8 */
CHAR *CHARSYSTEM_ProduceRandomBoss(void)
{
    return NULL;
}

/* 0x001a5c80 size 152 : somebody else in the same place */
CHAR *CHARSYSTEM_Change(CHAR *pChar, int nType, int nID)
{
    CHAR *pNew;

    if (pChar == NULL) {
        return NULL;
    }
    pNew = CHARSYSTEM_Produce(nType, nID);
    if (pNew != NULL) {
        pNew->nX = pChar->nX;
        pNew->nY = pChar->nY;
        CHARSYSTEM_Remove(pChar);
        CHAR_UpdateInfoState(pNew);
    }
    return pNew;
}

/* ---- removal --------------------------------------------------------------------------- */

/* 0x001a59c8 size 332 : bEnemies: only by those pChar is an enemy of */
void CHARSYSTEM_ForgetMeAsTarget(CHAR *pChar, int bEnemies)
{
    if (pChar == NULL) {
        return;
    }
    if (PLAYER_pNearNPC == pChar) {
        PLAYER_pNearNPC = NULL;
    }
    if (PLAYER_pGazeTarget == pChar && (!bEnemies || CHAR_IsHostile(PLAYER_pMainPlayer, pChar))) {
        PLAYER_pGazeTarget = NULL;
    }
    CHAR_FOR_EACH (pOther) {
        if (pOther == pChar || (bEnemies && !CHAR_IsHostile(pOther, pChar))) {
            continue;
        }
        if (bEnemies) { /* PORT: pChar hides, but not from a boss whose eye is open */
            if (TRUESIGHT_IsOn(pOther)) {
                continue;
            }
            TRUESIGHT_OnHide(pOther, pChar);
        }
        if (pOther->pTarget == pChar) {
            CHAR_SetTarget(pOther, NULL);
            if ((pOther->nFlags & CHAR_FLAG_COMBAT) && CHAR_GetPartyIndex(pOther) != -1) {
                pOther->nFlags &= (uint8_t)~CHAR_FLAG_COMBAT;
            }
        }
        if (pOther->pNextTarget == pChar) {
            pOther->pNextTarget = NULL;
            pOther->pNextAction = CHAR_FindAction(pOther, ACT_STAND);
        }
    }
}

/* 0x001a5b14 size 48 */
void CHARSYSTEM_ForgetMe(CHAR *pChar)
{
    if (pChar != NULL) {
        HATESYSTEM_RemoveCharacter(pChar);
        MASTERMODE_EndStrikes(pChar); /* PORT */
        CHARSYSTEM_ForgetMeAsTarget(pChar, 0);
    }
}

/* 0x001a5b44 size 112 : mercenaries keep their place in the pool */
void CHARSYSTEM_Remove(CHAR *pChar)
{
    if (pChar == NULL) {
        return;
    }
    CHARSYSTEM_ForgetMe(pChar);
    if (pChar->nMercenarySlot >= 0) {
        CHAR_SetSituation(pChar, CHAR_STATE_6);
    } else {
        CHARSYSTEM_Free(pChar);
    }
}

/* 0x001a5bb4 size 204 */
void CHARSYSTEM_RemoveByID(int nType, int nID)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nType == nType && pChar->nID == nID) {
            CHARSYSTEM_Remove(pChar);
        }
    }
}

/* 0x001a60bc size 140 */
void CHARSYSTEM_RemoveMap(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nMercenarySlot < 0) {
            CHARSYSTEM_Free(pChar);
        } else if (CHAR_GetPartyIndex(pChar) == -1) {
            CHAR_SetSituation(pChar, CHAR_STATE_6);
        }
    }
}

/* 0x001a6148 size 96 */
void CHARSYSTEM_InitializeMap(void)
{
    CHAR_FOR_EACH (pChar) {
        CHAR_SetOnWater(pChar, 0);
    }
}

/* 0x001a6358 size 148 */
void CHARSYSTEM_RemoveSummon(CHAR *pSummoner)
{
    CHAR_FOR_EACH (pChar) {
        if (charsystem_IsSummonOf(pChar, pSummoner)) {
            CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
        }
    }
}

/* 0x001a6ef8 size 184 : has no effect but making the others forget them */
void CHARSYSTEM_RemoveAsSave(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState == CHAR_STATE_6 && pChar->nMercenarySlot >= 0 && CHAR_GetPartyIndex(pChar) == -1) {
            CHARSYSTEM_Remove(pChar);
        }
    }
}

/* ---- one frame ---------------------------------------------------------------------------- */

/* 0x001a6d94 size 168 */
void CHARSYSTEM_ProcessAttributeRegen(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState == CHAR_STATE_NORMAL) {
            CHAR_AddLife(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_HP_REGEN));
            CHAR_AddMana(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MP_REGEN));
            if (CHAR_FindBuff(pChar, BUFF_FROZEN) != NULL) {
                CHAR_AddLife(pChar, pChar->nLevel * 3);
            }
        }
    }
}

/* 0x001a5d18 size 864 : only those near the view move */
void CHARSYSTEM_Process(void)
{
    int nBX = 0;
    int nBY = 0;
    int nEX = MAP_nW * 16 - 1;
    int nEY = MAP_nH * 16 - 1;
    int i;

    for (i = 0; i < CHAR_SHORTCUT_COUNT; i++) { /* PORT: only the six shown; the others can be shown too */
        PLAYERSHORTCUT *pShortcut = &PLAYER_ShortcutBar[i];

        if (pShortcut->nType != CHAR_SHORTCUT_NONE) {
            SHORTCUT_ResetState(pShortcut);
        }
    }
    if (GAMESTATE_nState == 0 && !TRIAL_IsOn()) { /* PORT: that; there they come from far away */
        nBX = MATH_Max(0, MAP_nDisplayBTX - 6) * 16;
        nBY = MATH_Max(0, MAP_nDisplayBTY - 6) * 16;
        nEX = MATH_Min(MAP_nW, MAP_nDisplayETX + 6) * 16;
        nEY = MATH_Min(MAP_nH, MAP_nDisplayETY + 6) * 16;
    }
    CHAR_FOR_EACH (pChar) {
        switch (pChar->nState) {
        case CHAR_STATE_NORMAL:
            if (pChar->nX >= nBX && pChar->nX <= nEX && pChar->nY >= nBY && pChar->nY <= nEY) {
                CHAR_Process(pChar);
            }
            break;
        case CHAR_STATE_DYING:
            CHAR_ProcessDying(pChar);
            break;
        case CHAR_STATE_FADE_IN:
            if (++pChar->nStateFrame >= 10) {
                CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
            }
            break;
        case CHAR_STATE_FADE_OUT:
            if (++pChar->nStateFrame >= 10) {
                CHARSYSTEM_Remove(pChar);
            }
            break;
        case CHAR_STATE_VANISH:
            if (++pChar->nStateFrame >= 10) {
                CHAR_SetSituation(pChar, CHAR_STATE_EVENT);
            }
            break;
        case CHAR_STATE_REVIVE:
            if (++pChar->nStateFrame >= SNASYS_GetFrameSize(8, 0x352)) {
                CHAR_SetSituation(pChar, GAMESTATE_nState == 1 ? CHAR_STATE_VANISH : CHAR_STATE_NORMAL);
            }
            break;
        default:
            break;
        }
    }
    if (CHECKTIME_nLifeTick < g_nGlobalCoolTimeCount) {
        CHARSYSTEM_ProcessAttributeRegen();
        CHECKTIME_nLifeTick = g_nGlobalCoolTimeCount + 30;
        HATESYSTEM_Process();
    }
    PLAYER_ProcessHate();
    SOUNDSYSTEM_PlayReserved();
}

/* ---- death and return ------------------------------------------------------------------------ */

/* 0x001a61a8 size 280 : with nRate percent of life and mana */
int CHARSYSTEM_Revive(CHAR *pChar, int nX, int nY, int nRate, int bEffect)
{
    if (pChar == NULL) {
        return 0;
    }
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    pChar->nX = (int16_t)nX;
    pChar->nY = (int16_t)nY;
    pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) * nRate / 100;
    pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP) * nRate / 100;
    CHAR_InitCoolTime(pChar);
    CHECKTIME_nLifeTick = g_nGlobalCoolTimeCount + 30;
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    CHAR_RemoveBuffAll(pChar);
    CHAR_RemoveStateAll(pChar);
    CHAR_ResetAttrUpdatedAll(pChar);
    if (bEffect) {
        CHAR_CreateBuff(pChar, pChar, 0x5a, 0);
    }
    return 1;
}

/* CHARSYSTEM_Die, a member of the party (name invented) */
static void charsystem_DieInParty(CHAR *pChar)
{
    CHAR_SetSituation(pChar, CHAR_STATE_DEAD);
    if (!PARTY_IsWipeout()) {
        if (PLAYER_pActivePlayer == pChar && !PARTY_SetNextActivePlayer()) {
            PARTY_SetNextActivePlayerAnyway();
        }
        MERCENARYSYSTEM_SetLocation(pChar, MAP_nID, pChar->nX, pChar->nY);
        CHARSYSTEM_RemoveSummon(pChar);
        return;
    }
    if (TRIAL_OnWipeout(pChar)) { /* PORT */
        return;
    }
    if (GAMESTATE_nState == 1) {
        pChar->nLife = 1;
        CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
        return;
    }
    PARTY_nWipeoutX = pChar->nX;
    PARTY_nWipeoutY = pChar->nY;
    Flurry_EventWipeOut();
    Flurry_EventWipeOutMap();
    UIPlayPorting_bDrawFlag = 0;
    UI_SetPopupProcessInfo(1, 0x12);
}

/* 0x001a63ec size 724 */
void CHARSYSTEM_Die(CHAR *pChar)
{
    if (pChar == NULL) {
        return;
    }
    CHAR_RemoveBuffAll(pChar);
    CHAR_RemoveStateAll(pChar);
    CHAR_ResetAttrUpdatedAll(pChar);
    ELEMENT_Forget(pChar); /* PORT */
    if (CHAR_GetPartyIndex(pChar) != -1) {
        charsystem_DieInParty(pChar);
        return;
    }
    if (!TRIAL_IsOn()) { /* PORT: that */
        MERCENARYSYSTEM_AddExperience(pChar);
    }
    AchievementOnKillEnemy(pChar);
    FAIRY_OnKill(pChar); /* PORT */
    TRIAL_OnDie(pChar);  /* PORT */
    /* reads the monster table even if an NPC died, as the original does */
    if (!(MAPINFOBASE_GET(MAP_nID)->nFlags & 2) && !(MONDATABASE_GET(pChar->nID)->nDrawFlags & MONSTER_NO_DROP)) {
        CHARSYSTEM_DropItem(pChar);
    }
    QUESTSYSTEM_OnEvent(1, pChar->nID, (int)((uint32_t)(uint16_t)pChar->nX << 16) | pChar->nY);
    EVTSYSTEM_nObjectType = pChar->nType;
    EVTSYSTEM_nObjectID = (int16_t)pChar->nID;
    EVTSYSTEM_DoCheckAllEvent(7);
    GENSYSTEM_Reset(0, pChar);
    CHARSYSTEM_Remove(pChar);
}

/* What falls, in the order of DROPINFOBASE's chances (names invented) */
enum {
    DROP_MONEY   = 0,
    DROP_USABLE  = 1,
    DROP_EQUIP   = 2,
    DROP_KIND2   = 3,
    DROP_KIND3   = 4,
    DROP_KIND4   = 5,
    DROP_KIND5   = 6,
    DROP_MIMIC   = 7, /* a monster comes out */
    DROP_MONSTER = 8, /* DROPINFOBASE nMonsterID */
    DROP_UNIQUE  = 9,
    DROP_EPIC    = 10,
    DROP_FIXED   = 11,
    DROP_COUNT   = 12
};

/* PORT: offline. What was only sold for gems falls from bosses and from nobody else:
 * one piece of equipment, and from CATHARSIS_LEVEL on perhaps the jewel, besides
 * everything that they drop anyway. The chances are percent, for the ranks 1..3 of a
 * boss (nFlags of MONDATABASE): the strong ones of the fields, the bosses of the
 * story, and the greatest. */
#define CATHARSIS_LEVEL 40

/* bNoGear: only the jewel. The equipment comes from charsystem_DropPity then. */
static int charsystem_DropPremium(CHAR *pChar, int bNoGear)
{
    static const uint8_t s_aGearChance[3] = {25, 40, 60};
    static const uint8_t s_aCatharsisChance[3] = {5, 10, 15};
    ITEM *pItem;
    int nRank;
    int bGear = 0;

    if (pChar->nType != CHAR_TYPE_MONSTER) {
        return 0;
    }
    nRank = MONDATABASE_GET(pChar->nID)->nFlags;
    if (nRank < 1 || nRank > 3) {
        return 0;
    }
    for (int i = MASTERMODE_GetDropTimes(pChar); i > 0; i--) {
        if (!bNoGear && MATH_GetRandom(1, 100) <= s_aGearChance[nRank - 1]) {
            pItem = ITEMSYSTEM_MakeShopGear(pChar->nLevel);
            if (pItem != NULL) {
                MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
                bGear = 1;
            }
        }
        if (pChar->nLevel >= CATHARSIS_LEVEL && MATH_GetRandom(1, 100) <= s_aCatharsisChance[nRank - 1]) {
            pItem = ITEMSYSTEM_CreateItem(ITEMID_RESTORE_CHAOS);
            if (pItem != NULL) {
                MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
            }
        }
    }
    return bGear;
}

/* PORT: with its own random numbers, which are the same after loading; the others go on as before */
static ITEM *charsystem_MakePityDrop(const CHAR *pChar, int64_t nPitySeed)
{
    const int64_t nSeed = MATH_GetRandomSeed();
    ITEM *pItem;

    MATH_SetRandom(nPitySeed);
    pItem = ITEMSYSTEM_HasFixedEquip(pChar->nID) ? ITEMSYSTEM_MakeFixedEquip(pChar->nID)
                                                 : ITEMSYSTEM_MakeShopGear(pChar->nLevel);
    MATH_SetRandom(nSeed);
    return pItem;
}

/* PORT: counts the kills of a boss; the last one drops the best of what it has, see
 * mastermode.h. bEpic, bGear: it dropped epic or premium equipment by itself. */
static void charsystem_DropPity(CHAR *pChar, int bEpic, int bGear)
{
    const int nID = pChar->nID;
    const int bHasEpic = MASTERMODE_IsBoss(pChar) && ITEMSYSTEM_HasFixedEquip(nID);
    const int bDropped = bHasEpic ? bEpic : bGear;
    const char *szKind = bHasEpic ? "epic " : "";
    const int64_t nPitySeed = BOSSPITY_GetSeed(nID); /* before this kill is counted */
    char szText[128];

    if (!MASTERMODE_IsBoss(pChar)) {
        return;
    }
    if (bDropped) {
        snprintf(szText, sizeof szText, "Lucky %sdrop!", szKind);
        INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, szText, 0, 0, 0, 45, UTIL_TEXT_COPY, NULL);
    }
    if (BOSSPITY_Count(nID)) {
        ITEM *pItem = charsystem_MakePityDrop(pChar, nPitySeed);

        if (pItem != NULL) {
            MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
        }
        INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, bHasEpic ? "Guaranteed epic drop!" : "Guaranteed drop!", 0, 0,
                             0, 45, UTIL_TEXT_COPY, NULL);
    } else if (BOSSPITY_GetCount(nID) > 0) {
        snprintf(szText, sizeof szText, "%s: %d/%d kills to a guaranteed %sdrop",
                 MEMORYTEXT_GetText(MONDATABASE_GET(nID)->nNameText), BOSSPITY_GetCount(nID), BOSSPITY_KILLS, szKind);
        INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, szText, 0, 0, 0, 45, UTIL_TEXT_COPY, NULL);
    }
}

/* (name invented) */
static ITEM *charsystem_MakeDrop(CHAR *pChar, int nDropInfo, int nDrop, int nLevel)
{
    CHAR *pMonster;
    ITEM *pItem;

    switch (nDrop) {
    case DROP_MONEY:
        return ITEMSYSTEM_MakeMoney(MONSYSTEM_GetMoney(pChar));
    case DROP_USABLE:
        return ITEMSYSTEM_MakeItem(nDropInfo, 0, nLevel);
    case DROP_EQUIP:
        pItem = ITEMSYSTEM_MakeEquip(nLevel, -1, 0);
        ITEMSYSTEM_ApplySocket(pItem);
        return pItem;
    case DROP_KIND2:
        return ITEMSYSTEM_MakeItem(nDropInfo, 2, nLevel);
    case DROP_KIND3:
        return ITEMSYSTEM_MakeItem(nDropInfo, 3, nLevel);
    case DROP_KIND4:
        return ITEMSYSTEM_MakeItem(nDropInfo, 4, nLevel);
    case DROP_KIND5:
        return ITEMSYSTEM_MakeItem(nDropInfo, 5, nLevel);
    case DROP_UNIQUE:
        return ITEMSYSTEM_MakeUnique(nLevel);
    case DROP_EPIC:
        return ITEMSYSTEM_MakeEpic(nLevel);
    case DROP_FIXED:
        return ITEMSYSTEM_MakeFixedItem(pChar->nID);
    default:
        pMonster = nDrop == DROP_MIMIC
                       ? ITEMSYSTEM_MakeMonster(PLAYER_pMainPlayer->nLevel)
                       : CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, DROPINFOBASE_GET(nDropInfo)->nMonsterID);
        if (pMonster != NULL) {
            CHAR_SetLevel(pMonster, MAPINFOBASE_GET(MAP_nID)->nLevel);
            pMonster->nX = pChar->nX;
            pMonster->nY = pChar->nY;
            CHAR_SetSituation(pMonster, CHAR_STATE_FADE_IN);
        }
        return NULL;
    }
}

/* DROPINFOBASE row, level of the things and how often to draw; 0 nothing
 * (name invented) */
static int charsystem_GetDropInfo(CHAR *pChar, int *pnDropInfo, int *pnLevel, int *pnTimes)
{
    static const uint8_t s_aBossDrop[3] = {2, 2, 4}; /* 0xb3a10 */
    static const uint8_t s_aBossTimes[3] = {1, 1, 3}; /* 0xb3a1c */

    *pnTimes = 1;
    if (pChar->nType == CHAR_TYPE_NPC) {
        *pnLevel = MAPINFOBASE_GET(MAP_nID)->nLevel;
        if (pChar->nID == 0xd4 || pChar->nID == 0x25) {
            *pnDropInfo = 3;
            *pnTimes = 3;
            return 1;
        }
        *pnDropInfo = 1;
        return pChar->nID == 0x24;
    }
    if (pChar->nType != CHAR_TYPE_MONSTER) {
        return 0;
    }
    *pnLevel = CHARSYSTEM_GetMonsterLevel(pChar->nID, MAP_nID);
    switch (pChar->nID) { /* chests */
    case 0:
        *pnDropInfo = 5;
        break;
    case 1:
        *pnDropInfo = 7;
        break;
    case 2:
        *pnDropInfo = 6;
        if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x7e, 0) && MATH_GetRandom(1, 999) < 50) {
            *pnDropInfo = 3;
            *pnLevel = MAPINFOBASE_GET(MAP_nID)->nLevel;
        }
        break;
    default: {
        int nRank = MONDATABASE_GET(pChar->nID)->nFlags;

        if (nRank >= 1 && nRank <= 3) {
            *pnDropInfo = s_aBossDrop[nRank - 1];
            *pnTimes = s_aBossTimes[nRank - 1];
        } else {
            *pnDropInfo = pChar->nTownFlags & CHAR_TOWNFLAG_HARD ? 2 : 0;
        }
        *pnLevel = pChar->nLevel;
        break;
    }
    }
    return 1;
}

/* 0x001a66c0 size 1748 */
void CHARSYSTEM_DropItem(CHAR *pChar)
{
    int nDropInfo;
    int nLevel;
    int nTimes;
    int nItemChance;
    int nDrop;
    int bEpic = 0;
    int bDue; /* PORT */

    if (pChar == NULL || !charsystem_GetDropInfo(pChar, &nDropInfo, &nLevel, &nTimes)) {
        return;
    }
    bDue = BOSSPITY_IsDue(pChar);
    nItemChance = PARTY_GetItemChance() + FAIRY_GetItemChance(); /* PORT: the green fairy */
    while (nTimes-- > 0) {
        for (nDrop = 0; nDrop < DROP_COUNT; nDrop++) {
            const DROPINFOBASE_Record *pInfo = DROPINFOBASE_GET(nDropInfo);
            int aValue[3]; /* chance, level, level of the hero */
            int nChance;
            ITEM *pItem;
            int nDraws; /* PORT: Master Mode; the original draws once */

            aValue[0] = nDrop < DROP_UNIQUE
                            ? pInfo->nRate[nDrop]
                            : CAL_Calculate(MEMORYTEXT_GetText_E(pInfo->nRateExpr[nDrop - DROP_UNIQUE]), &nLevel, 1);
            aValue[1] = nLevel;
            aValue[2] = PLAYER_pMainPlayer->nLevel;
            nChance = EXPRESS_Calculate(EXPRESS_DROP_CHANCE, aValue, 3);
            if (nChance <= 0) {
                continue;
            }
            nChance = nChance * (nItemChance + 1000) / 1000;
            if (nDrop == DROP_MONEY) { /* PORT */
                nChance = nChance * MONSYSTEM_MONEY_CHANCE / 100;
            }
            if (nDrop == DROP_EQUIP && MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x8e, 0)) {
                nChance += 10;
            } else if (nDrop == DROP_KIND3 && MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x82, 0)) {
                nChance += 20;
            } else if (nDrop == DROP_KIND4 && MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x8a, 0)) {
                nChance += 20;
            }
            nDraws = nDrop == DROP_MONEY || nDrop == DROP_MIMIC || nDrop == DROP_MONSTER
                         ? 1
                         : MASTERMODE_GetDropTimes(pChar);
            while (nDraws-- > 0) {
                if (MATH_GetRandom(1, 9999) >= nChance) {
                    continue;
                }
                pItem = charsystem_MakeDrop(pChar, nDropInfo, nDrop, nLevel);
                if (pItem != NULL && nDrop == DROP_FIXED && (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_EQUIP)) {
                    if (bDue) { /* PORT: charsystem_DropPity makes one that loading does not change */
                        ITEMPOOL_Free(pItem);
                        continue;
                    }
                    bEpic = 1;
                }
                if (pItem != NULL) {
                    MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
                }
            }
        }
    }
    ARMORTRAIT_OnDrop(pChar); /* PORT */
    /* PORT: offline */
    charsystem_DropPity(pChar, bEpic, charsystem_DropPremium(pChar, bDue && !ITEMSYSTEM_HasFixedEquip(pChar->nID)));
}

/* A gem flies out of pTarget (inlined, name invented) */
static void charsystem_ThrowGem(CHAR *pChar, CHAR *pTarget, int nItemID)
{
    static const int8_t  s_aX[4] = {18, -51, -18, 51};                         /* 0xadaa0 */
    static const int8_t  s_aY[4] = {41, 13, -57, -24};                         /* 0xad2c0 */
    static const uint16_t s_aAnimation[4] = {1878, 1879, 1877, 1880};          /* 0xadb30 */
    int nFirst;
    int nDirection;
    int nX;
    int nY;
    int nTry;
    ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(nItemID);

    if (pItem == NULL) {
        return;
    }
    nFirst = MATH_GetRandom(0, 3);
    for (nTry = 0;; nTry++) {
        nDirection = (nFirst + nTry) & 3;
        nX = pTarget->nX + MATH_GetRandom(-2, 2) + s_aX[nDirection];
        nY = pTarget->nY + MATH_GetRandom(-2, 2) + s_aY[nDirection];
        if (nTry >= 3 || (CHAR_CanLocate(PLAYER_pActivePlayer, nX, nY) &&
                          CHAR_SearchSimplePath(PLAYER_pActivePlayer, PLAYER_pActivePlayer->nX,
                                                PLAYER_pActivePlayer->nY, nX, nY))) {
            break;
        }
    }
    MAPITEMSYSTEM_AddDrop(pChar, pTarget->nX, pTarget->nY, nX, nY, s_aAnimation[nDirection], pItem);
}

/* 0x001a7104 size 556 : a mana gem, more likely from slow weapons than from
 * skills */
void CHARSYSTEM_DropManaGem(CHAR *pChar, CHAR *pTarget, int nActID)
{
    static const uint8_t s_aChance[9] = {60, 70, 70, 70, 90, 70, 70, 90, 90}; /* 0xb3a28, by ITEMCLASSBASE row */
    int nChance = 0;

    if (ACTDATABASE_GET(nActID)->nFlags & ACT_FLAG_SKILL) {
        nChance = 10;
    } else if (pChar != NULL) {
        int nClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_WEAPON);

        if (nClass < 0) {
            nClass = CHAR_GetEquipClassID(pChar, CHAR_EQUIP_OFFHAND);
        }
        if (nClass < 0) {
            return;
        }
        nChance = nClass < 9 ? s_aChance[nClass] : 0;
    }
    if (MATH_GetRandom(1, 999) < nChance) {
        charsystem_ThrowGem(pChar, pTarget, 9);
    }
    if (TRIAL_IsOn() && MATH_GetRandom(1, 999) < nChance) { /* PORT */
        charsystem_ThrowGem(pChar, pTarget, TRIAL_GetGemID());
    }
}

/* ---- attributes -------------------------------------------------------------------------------- */

/* 0x001a6e3c size 188 */
int CHARSYSTEM_GetDefaultAttributeValue(int nType, int nAttr)
{
    int i;

    for (i = 0; i < ATTRINITBASE_nRecordCount; i++) {
        const ATTRINITBASE_Record *pInit = ATTRINITBASE_GET(i);

        if (pInit->nAttr == nAttr && (pInit->nCharTypeMask >> nType & 1)) {
            return pInit->nValue;
        }
    }
    return 0;
}

/* 0x001a788c size 316 : monsters are stronger against a larger party; they
 * keep their percentage of life */
void CHARSYSTEM_ResetAttributeAsParty(void)
{
    CHAR_FOR_EACH (pChar) {
        int nMax;
        int nPercent;

        if (pChar->nState != CHAR_STATE_NORMAL || pChar->nType != CHAR_TYPE_MONSTER) {
            continue;
        }
        nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        nPercent = nMax != 0 ? pChar->nLife * 100 / nMax : 0;
        nPercent = MATH_Min(MATH_Max(nPercent, 1), 100);
        CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_DAMAGE);
        if (MONDATABASE_GET(pChar->nID)->nFlags != 3) {
            CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAX_HP);
            pChar->nLife = MATH_Max(CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) * nPercent / 100, 1);
        }
    }
}

/* 0x001a7a70 size 96 */
void CHARSYSTEM_SetLifeAll(int nType, int nLife)
{
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR_SetLifeValueForTest(&CHARSYSTEM_pPool[i], nType, nLife);
    }
}

/* 0x001a7330 size 148 : no enemy is left (summoned ones do not count) */
int CHARSYSTEM_IsCombatWin(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState == CHAR_STATE_NORMAL && !CHAR_IsInPartyGroup(pChar) &&
            !(pChar->nStateMask & (1u << CHARSTATE_SUMMONED))) {
            return 0;
        }
    }
    return 1;
}

/* 0x001a7a20 size 8 */
int CHARSYSTEM_GetSkillList(void)
{
    return 0;
}

/* ---- the marks over the heads -------------------------------------------------------------------- */

/* 0x001a6fb0 size 164 */
void CHARSYSTEM_ResetInfoState(void)
{
    if (GAMESTATE_nState == 1) {
        return;
    }
    CHAR_FOR_EACH (pChar) {
        CHAR_UpdateTownAsMap(pChar);
        if (pChar->nState == CHAR_STATE_NORMAL && pChar->nType == CHAR_TYPE_NPC) {
            pChar->nInfoState = 0;
        }
    }
}

/* 0x001a73c4 size 256 : 1 nothing, 2 waits for the end of a quest, 3 has a new
 * one, 5 takes a finished one. nPrevQuest is the NPC that gives the quest. */
int CHARSYSTEM_GetInfoStateFromQuest(int nNPCID, int nQuestID)
{
    const QUESTINFOBASE_Record *pQuest = QUESTINFOBASE_GET(nQuestID);

    switch (QUESTSYSTEM_pState[nQuestID]) {
    case 0:
        if (pQuest->nPrevQuest == nNPCID && QUESTSYSTEM_IsReadyToBegin(nQuestID)) {
            return 3;
        }
        break;
    case 1:
        if (pQuest->nNpcID == nNPCID) {
            return 2;
        }
        break;
    case 2:
        if (pQuest->nNpcID == nNPCID) {
            return 5;
        }
        break;
    default:
        break;
    }
    return 1;
}

/* ---- loading pictures before they are needed ---------------------------------------------------------- */

/* 0x001a76ec size 272 : draws all frames of the action off the screen */
void CHARSYSTEM_LoadSimpleResource(CHAR *pChar, ACT *pAct)
{
    int nDirectionCount = CHAR_GetDisplayType(pChar) != CHAR_DISPLAY_AREA ? 4 : 1;
    int nDirection;
    int i;

    if (pAct == NULL) {
        return;
    }
    for (nDirection = 0; nDirection < nDirectionCount; nDirection++) {
        for (i = 0; i < pAct->nFrameCount; i++) {
            CHAR_DrawEx(pChar, -100, -100, nDirection, pAct->nAnimation, i);
        }
    }
}

/* 0x001a74c4 size 552 */
void CHARSYSTEM_LoadResource(CHAR *pChar)
{
    ACT *pAct;
    int i;

    for (pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        const ACTDATABASE_Record *pData = ACTDATABASE_GET(pAct->nID);

        CHARSYSTEM_LoadSimpleResource(pChar, pAct);
        if (pData->nEffect1 >= 0) {
            SNASYS_LoadAnimationResource(0, pData->nEffect1);
        }
        if (pData->nEffect2 >= 0) {
            SNASYS_LoadAnimationResource(0, pData->nEffect2);
        }
        for (i = 0; i < pData->nActUnitCount; i++) {
            int nAnimation = ACTUNITBASE_GET(pData->nActUnitStart + i)->nEffect1;

            if (nAnimation >= 0) {
                SNASYS_LoadAnimationResource(0, nAnimation);
            }
        }
    }
}

/* 0x001a77fc size 4 */
void CHARSYSTEM_LoadResourceAll(void)
{
}

/* 0x001a7800 size 140 : after a change of map */
void CHARSYSTEM_UpdateTownAll(void)
{
    CHAR_FOR_EACH (pChar) {
        CHAR_UpdateTownAsMap(pChar);
        if (pChar->pAction != NULL) {
            CHAR_SetActionID(pChar, pChar->pAction->nID, pChar->pTarget);
        }
    }
}

/* 0x001a7a28 size 72 */
void CHARSYSTEM_RemoveEffectAll(void)
{
    int i;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR_RemoveEffectAll(&CHARSYSTEM_pPool[i]);
    }
}
