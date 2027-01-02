/* devoptions.c - see devoptions.h. */
#include "game/state/devoptions.h"

#ifdef INOTIA_DEV_OPTIONS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/char/fairy.h"
#include "game/char/mercenary.h"
#include "game/char/element.h"
#include "game/char/teleport.h"
#include "game/event/trial.h"
#include "game/event/trialtrap.h"
#include "game/core/map.h"
#include "game/core/save.h"
#include "game/draw/map_draw.h"
#include "game/data/tables.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/ui/ui.h"

/* INOTIA_LOG_HERO: one line whenever the numbers of the hero change */
static void DEVOPTIONS_LogHero(const CHAR *pHero)
{
    static int s_nFrame, s_nWaveBefore, s_bFightBefore;

    s_nFrame++;
    if (getenv("INOTIA_LOG_TRIAL") != NULL && TRIAL_IsOn() &&
        (TRIAL_GetWave() != s_nWaveBefore || TRIAL_IsFighting() != s_bFightBefore || s_nFrame % 75 == 0)) { /* 5 s */
        s_nWaveBefore = TRIAL_GetWave();
        s_bFightBefore = TRIAL_IsFighting();
        fprintf(stderr, "[trial] %d s wave %d fight %d left %d life", s_nFrame / 15, s_nWaveBefore, s_bFightBefore, TRIAL_GetLeft());
        for (int i = 0; i < PARTY_MAX; i++) {
            if (PARTY_GetMember(i) != NULL)
                fprintf(stderr, " %d%s", PARTY_GetMember(i)->nLife, PARTY_GetMember(i)->nState == CHAR_STATE_DEAD ? "(dead)" : "");
        }
        fprintf(stderr, "\n");
    }

    static int s_nLevel, s_nLife, s_nExperience;
    const int  nExperience = (int)pHero->nExperience;

    if (getenv("INOTIA_LOG_HERO") == NULL ||
        (pHero->nLevel == s_nLevel && pHero->nLife == s_nLife && nExperience == s_nExperience)) {
        return;
    }
    s_nLevel = pHero->nLevel;
    s_nLife = pHero->nLife;
    s_nExperience = nExperience;
    fprintf(stderr, "[hero] level %d life %d experience %d\n", s_nLevel, s_nLife, s_nExperience);
}

/* INOTIA_TRIAL_BOT: goes to the next monster, or to the chest, every time the fight is over for 2 s */
static void DEVOPTIONS_GoToNext(void)
{
    static int s_nIdle;
    CHAR *pHero = PLAYER_pActivePlayer, *pNext = NULL;
    int nBest = 1 << 30;

    if (!TRIAL_IsOn() || GAMESTATE_nState != GAMESTATE_PLAY) {
        return;
    }
    CHAR_FOR_EACH (pChar) {
        const int nDistance = MATH_GetDistance(pChar->nX, pChar->nY, pHero->nX, pHero->nY);

        if (pChar->nState == CHAR_STATE_NORMAL && nDistance < nBest &&
            ((pChar->nType == CHAR_TYPE_MONSTER && CHAR_GetPartyIndex(pChar) < 0 && CHAR_FindSummoner(pChar) == NULL) ||
             (pChar->nType == CHAR_TYPE_NPC && pChar->nID == 212))) {
            nBest = nDistance;
            pNext = pChar;
        }
    }
    s_nIdle = nBest > (s_nIdle > 0 ? 40 : 110) ? s_nIdle + 1 : 0;
    if (pNext == NULL || (s_nIdle < 30 && pNext->nType == CHAR_TYPE_MONSTER)) {
        return;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        if (PARTY_GetMember(i) != NULL && PARTY_GetMember(i)->nState == CHAR_STATE_NORMAL) {
            PARTY_GetMember(i)->nX = pNext->nX;
            PARTY_GetMember(i)->nY = (int16_t)(pNext->nY + (pNext->nType == CHAR_TYPE_MONSTER ? 8 : 24));
        }
    }
    s_nIdle = 0;
    MAP_SetFocus(pHero->nX, pHero->nY);
    if (pNext->nType == CHAR_TYPE_NPC) {
        CHAR_OpenTreasureBox(pHero, pNext);
    }
}

/* INOTIA_START_ITEMS: "id,id,...": into the bags */
static void DEVOPTIONS_AddItems(const char *szItems)
{
    while (szItems != NULL && *szItems != '\0') {
        char *pEnd;
        const int nID = (int)strtol(szItems, &pEnd, 10);

        if (pEnd == szItems)
            return;
        if (nID > 0 && nID < ITEMDATABASE_nRecordCount)
            INVEN_SaveItem(ITEMSYSTEM_CreatePerfectItem((int)nID));
        szItems = *pEnd == ',' ? pEnd + 1 : pEnd;
    }
}

/* INOTIA_START_ARMOR: so many of each material for armour, which also lie on the ground, and of the cores; what the
 * hero wears gets attributes */
static void DEVOPTIONS_AddArmor(const char *szCount)
{
    for (int i = 0; szCount != NULL && i < ARMORTRAIT_MATERIALS + ELEMENT_COUNT; i++) {
        const int nItemID = i < ARMORTRAIT_MATERIALS ? ARMORTRAIT_GetItemID(i) : TRIAL_GetItemID(i - ARMORTRAIT_MATERIALS, TRIALITEM_CORE);
        ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(nItemID);

        ITEM_SetCount(pItem, atoi(szCount));
        INVEN_SaveItem(pItem);
        if (i < ARMORTRAIT_MATERIALS) {
            MAPITEMSYSTEM_Add(ITEMSYSTEM_CreatePerfectItem(nItemID), PLAYER_pActivePlayer->nX + 24 * (i % ARMORTRAIT_PIECE - 3),
                              PLAYER_pActivePlayer->nY + (i < ARMORTRAIT_PIECE ? 30 : 54));
        }
    }
    for (int i = 0; szCount != NULL && i < CHAR_EQUIP_COUNT; i++) {
        ITEM *pItem = CHAR_GetEquipItem(PLAYER_pMainPlayer, i);

        if (ARMORTRAIT_IsArmor(pItem)) {
            ARMORTRAIT_Put(pItem, i % ARMORTRAIT_COUNT, 1 + i % ARMORTRAIT_LEVELS);
        }
    }
}

/* INOTIA_TRIAL_SHOW: all four monsters of the element around the hero */
static void DEVOPTIONS_ShowMonsters(int nElement)
{
    for (int i = 0; i < 4; i++) {
        CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, TRIAL_GetMonsterID(nElement, i));
        fprintf(stderr, "[trial] show %d %p\n", TRIAL_GetMonsterID(nElement, i), (void *)pMonster);

        if (pMonster != NULL) {
            pMonster->nX = (int16_t)(PLAYER_pActivePlayer->nX + (i % 2 ? 72 : -72));
            pMonster->nY = (int16_t)(PLAYER_pActivePlayer->nY + (i / 2 ? 24 : -32));
            pMonster->nLife = 1000000;
            CHAR_SetSituation(pMonster, CHAR_STATE_NORMAL);
        }
    }
}

/* INOTIA_START_MONSTER: one of MONDATABASE beside the hero */
static void DEVOPTIONS_AddMonster(const char *szMonster)
{
    CHAR *pMonster;

    if (szMonster == NULL || atoi(szMonster) <= 0 || atoi(szMonster) >= MONDATABASE_nRecordCount ||
        (pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, atoi(szMonster))) == NULL)
        return;
    pMonster->nX = (int16_t)(PLAYER_pActivePlayer->nX + 32);
    pMonster->nY = PLAYER_pActivePlayer->nY;
    CHAR_SetSituation(pMonster, CHAR_STATE_NORMAL);
    PLAYER_pActivePlayer->pTarget = pMonster;
}

/* INOTIA_START_FAIRY: a bit for each; the lowest one is out */
static void DEVOPTIONS_AddFairies(const char *szFairies)
{
    const int nFairies = szFairies != NULL ? atoi(szFairies) : 0;

    for (int i = 0; i < FAIRY_COUNT; i++) {
        if (nFairies >> i & 1) {
            FAIRY_Give(i);
        }
    }
}

/* INOTIA_START_PARTY: so many mercenaries, of the classes after that of the hero */
static void DEVOPTIONS_AddMercenaries(const char *szCount)
{
    CHAR *pHero = PLAYER_pActivePlayer;

    for (int i = 1; szCount != NULL && i <= atoi(szCount); i++) {
        CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_PLAYER, (pHero->nClass + i) % CHARCLASSBASE_nRecordCount);

        if (pChar == NULL)
            return;
        CHAR_SetLevel(pChar, pHero->nLevel);
        pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        pChar->nX = pHero->nX;
        pChar->nY = pHero->nY;
        if (!PARTY_Include(pChar))
            CHARSYSTEM_Free(pChar);
    }
}

/* A new item nItemID into its place, whatever the level of pChar */
static void DEVOPTIONS_Wear(CHAR *pChar, int nItemID)
{
    ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(nItemID);

    for (int i = 0; pItem != NULL && i < CHARACTERCOSTUMEGROUPBASE_nRecordCount; i++) {
        if (CHARACTERCOSTUMEGROUPBASE_GET(i)->nItemClassMask >> ITEM_GetData(pItem)->nItemClass & 1) {
            pChar->pEquip[CHARACTERCOSTUMEGROUPBASE_GET(i)->nEquipSlot] = pItem;
            break;
        }
    }
}

/* INOTIA_START_WEAR: "item:item...": the hero wears them; the game is saved */
static void DEVOPTIONS_WearHero(const char *szItems)
{
    if (szItems == NULL || PLAYER_pMainPlayer == NULL) {
        return;
    }
    for (char *p = (char *)szItems; *p != '\0'; p += *p == ':') {
        char *pEnd;

        DEVOPTIONS_Wear(PLAYER_pMainPlayer, (int)strtol(p, &pEnd, 10));
        if (pEnd == p) {
            break;
        }
        p = pEnd;
    }
    CHAR_UpdateCostumePieceIndex(PLAYER_pMainPlayer);
    SAVE_Save();
}

/* INOTIA_START_HIRED: "npc:class:item:item...,...": these into the party, wearing the items; the game is saved */
static void DEVOPTIONS_AddHired(const char *szHired)
{
    const int bAny = szHired != NULL;

    while (szHired != NULL && *szHired != '\0') {
        char *p;
        CHAR *pChar = CHARSYSTEM_Produce(CHAR_TYPE_NPC, (int)strtol(szHired, &p, 10));

        if (pChar == NULL) {
            return;
        }
        pChar->nClass = (uint8_t)(*p == ':' ? strtol(p + 1, &p, 10) : 0);
        CHAR_SetLevel(pChar, PLAYER_pMainPlayer->nLevel);
        while (*p == ':') {
            DEVOPTIONS_Wear(pChar, (int)strtol(p + 1, &p, 10));
        }
        pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        MERCENARYSYSTEM_AddCharacter(pChar);
        MERCENARYSYSTEM_IncludeParty(pChar);
        CHAR_UpdateCostumePieceIndex(pChar);
        szHired = *p == ',' ? p + 1 : p;
    }
    if (bAny) {
        SAVE_Save();
    }
}

void DEVOPTIONS_Process(void)
{
    static int s_bDone;
    const char *szMap = getenv("INOTIA_START_MAP");
    const char *szLevel = getenv("INOTIA_START_LEVEL");
    const char *szPopup = getenv("INOTIA_START_POPUP");
    static int s_nFrames, s_nTrialFrames, s_nTrapFrames, s_nShowFrames, s_nDeadFrames;
    int nMap, nX = 10, nY = 10;

    if (PLAYER_pActivePlayer != NULL && szPopup != NULL && ++s_nFrames == 60) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, atoi(szPopup));
    }
    /* INOTIA_START_DEAD: a bit for each member of the party that falls */
    s_nDeadFrames += PLAYER_pActivePlayer != NULL;
    for (int i = 0; PLAYER_pActivePlayer != NULL && getenv("INOTIA_START_DEAD") != NULL && s_nDeadFrames == 10 && i < PARTY_MAX; i++) {
        if (atoi(getenv("INOTIA_START_DEAD")) >> i & 1 && PARTY_GetMember(i) != NULL) {
            PARTY_GetMember(i)->nLife = 0;
            CHARSYSTEM_Die(PARTY_GetMember(i));
        }
    }
    /* INOTIA_TRIAL: begins at this wave */
    if (PLAYER_pActivePlayer != NULL && getenv("INOTIA_TRIAL") != NULL && ++s_nTrialFrames == 20) {
        TRIAL_SetLook(getenv("INOTIA_TRIAL_LOOK") != NULL ? atoi(getenv("INOTIA_TRIAL_LOOK")) : -1,
                      getenv("INOTIA_TRIAL_SHAPE") != NULL ? atoi(getenv("INOTIA_TRIAL_SHAPE")) : -1);
        TRIAL_Start(getenv("INOTIA_TRIAL_ELEMENT") != NULL ? atoi(getenv("INOTIA_TRIAL_ELEMENT")) % ELEMENT_COUNT : 0);
        TRIAL_SetWave(atoi(getenv("INOTIA_TRIAL")));
        TRIAL_SetSeed(getenv("INOTIA_TRIAL_SEED") != NULL ? (uint32_t)atoi(getenv("INOTIA_TRIAL_SEED")) : 0);
    }
    if (PLAYER_pActivePlayer != NULL) {
        DEVOPTIONS_LogHero(PLAYER_pActivePlayer);
        if (getenv("INOTIA_TRIAL_SHOW") != NULL && GAMESTATE_nState == GAMESTATE_PLAY && TRIAL_IsOn() && ++s_nShowFrames == 130) {
            DEVOPTIONS_ShowMonsters(TRIAL_GetElement());
        }
        /* INOTIA_TRIAL_TRAP: the hero goes to the first trap of this kind (trialtrap.h) */
        if (getenv("INOTIA_TRIAL_TRAP") != NULL && GAMESTATE_nState == GAMESTATE_PLAY && TRIAL_IsOn() && ++s_nTrapFrames == 70 &&
            TRIALTRAP_GetCount(atoi(getenv("INOTIA_TRIAL_TRAP")) % TRIALTRAP_KINDS) > 0) {
            int nX, nY;

            TRIALTRAP_GetPlace(atoi(getenv("INOTIA_TRIAL_TRAP")) % TRIALTRAP_KINDS, 0, &nX, &nY);
            PLAYER_pActivePlayer->nX = (int16_t)(nX + 32);
            PLAYER_pActivePlayer->nY = (int16_t)(nY + 30);
            MAP_SetFocus(nX + 32, nY + 30);
        }
        if (getenv("INOTIA_TRIAL_BOT") != NULL) {
            DEVOPTIONS_GoToNext();
        }
    }
    if (s_bDone || PLAYER_pActivePlayer == NULL) {
        return;
    }
    s_bDone = 1;
    DEVOPTIONS_AddMonster(getenv("INOTIA_START_MONSTER"));
    DEVOPTIONS_AddItems(getenv("INOTIA_START_ITEMS"));
    DEVOPTIONS_AddArmor(getenv("INOTIA_START_ARMOR"));
    DEVOPTIONS_AddFairies(getenv("INOTIA_START_FAIRY"));
    if (getenv("INOTIA_START_VISITED") != NULL) { /* a bit for each village */
        TELEPORT_SetVisited((unsigned)strtoul(getenv("INOTIA_START_VISITED"), NULL, 0));
    }
    if (getenv("INOTIA_START_WEAPONS") != NULL) { /* "id,id,...": into the hands of the party */
        const char *szIDs = getenv("INOTIA_START_WEAPONS");

        for (int i = 0; i < PARTY_MAX && szIDs != NULL; i++) {
            if (PARTY_GetMember(i) != NULL) {
                const int nMask = ITEMCLASSBASE_GET(ITEMDATABASE_GET(atoi(szIDs))->nItemClass)->nClassMask;

                PARTY_GetMember(i)->pEquip[CHAR_EQUIP_WEAPON] = ITEMSYSTEM_CreatePerfectItem(atoi(szIDs));
                for (int k = 0; k < CHARCLASSBASE_nRecordCount; k++) { /* of a class that can hold it */
                    if (nMask >> k & 1) {
                        PARTY_GetMember(i)->nClass = (uint8_t)k;
                    }
                }
                CHAR_UpdateCostumePieceIndex(PARTY_GetMember(i));
            }
            szIDs = strchr(szIDs, ',') != NULL ? strchr(szIDs, ',') + 1 : NULL;
        }
    }
    if (getenv("INOTIA_START_ELEMENT") != NULL) { /* an ELEMENT_* for the weapons of the party, those in the bags take the next ones */
        int nElement = atoi(getenv("INOTIA_START_ELEMENT"));

        for (int i = 0; i < PARTY_MAX; i++) {
            ITEM *pWeapon = PARTY_GetMember(i) != NULL ? CHAR_GetEquipItem(PARTY_GetMember(i), CHAR_EQUIP_WEAPON) : NULL;

            if (pWeapon != NULL && ELEMENT_FromItem(pWeapon) < 0) {
                TRIAL_MakeWeapon(pWeapon, nElement % ELEMENT_COUNT);
                CHAR_ResetAttrUpdatedAll(PARTY_GetMember(i));
            }
        }
        for (int i = 0; i < INVEN_BAG_COUNT * INVEN_SLOT_COUNT; i++) {
            ITEM *pItem = INVEN_pItem[i / INVEN_SLOT_COUNT][i % INVEN_SLOT_COUNT];

            if (pItem != NULL && ITEM_GetData(pItem)->nItemClass <= 8 && ELEMENT_FromItem(pItem) < 0) {
                TRIAL_MakeWeapon(pItem, nElement++ % ELEMENT_COUNT);
            }
        }
    }
    for (int i = 0; getenv("INOTIA_START_POINTS") != NULL && i < ELEMENT_COUNT; i++) { /* for the talents of each element */
        ELEMENT_AddPoints(i, atoi(getenv("INOTIA_START_POINTS")));
        for (int k = 0; getenv("INOTIA_START_LEARN") != NULL && k < 3 * ELEMENT_TALENTS; k++) { /* INOTIA_START_LEARN: and spends them */
            ELEMENT_Learn(i, k % ELEMENT_TALENTS);
        }
    }
    if (szLevel != NULL && atoi(szLevel) > 0) {
        CHAR_SetLevel(PLAYER_pActivePlayer, atoi(szLevel));
        PLAYER_pActivePlayer->nLife = CHAR_GetAttr(PLAYER_pActivePlayer, CHAR_ATTR_MAX_HP);
        PLAYER_pActivePlayer->nMana = CHAR_GetAttr(PLAYER_pActivePlayer, CHAR_ATTR_MAX_MP);
    }
    DEVOPTIONS_AddMercenaries(getenv("INOTIA_START_PARTY"));
    DEVOPTIONS_AddHired(getenv("INOTIA_START_HIRED"));
    DEVOPTIONS_WearHero(getenv("INOTIA_START_WEAR"));
    if (szMap != NULL && sscanf(szMap, "%d,%d,%d", &nMap, &nX, &nY) >= 1 && nMap >= 0 &&
        nMap < MAPINFOBASE_nRecordCount) {
        MAPSYSTEM_ChangeMap(nMap, nX, nY, DIR_DOWN);
    }
}
#endif
