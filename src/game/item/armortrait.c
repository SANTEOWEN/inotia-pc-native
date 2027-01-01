/* armortrait.c - see armortrait.h. */
#include "game/item/armortrait.h"

#include "game/char/element.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/event/npc.h"
#include "game/event/trial.h"
#include "game/event/trialart.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"

#define OPTION_FIRST   44 /* behind those of element.h */
#define OPTION_KIND    3  /* ITEMOPTINFOBASE.nKind: no attribute, flag or skill */
#define OPTION_PERMILLE 1 /* ITEMOPTINFOBASE.nFlags */
#define ITEM_LIKE      33 /* mithril */
#define SLOT_CLOAK     2  /* cloaks are no armour in ITEMCLASSBASE */
#define SECOND         15 /* frames of the game */
#define MEND_TIME      5  /* seconds */
#define LOW_LIFE       30 /* percent */
#define DROP_CHANCE    180 /* per mille */
#define DROP_BOSS      3
#define GOLD_RATE       4 /* copper, for each level of the armour and of the attribute */

static const ARMORTRAIT s_aTrait[ARMORTRAIT_COUNT] = {
    [ARMORTRAIT_STONE]  = {"Stone Skin", "You take less damage from every hit.", 10, 250, ELEMENT_NATURE},
    [ARMORTRAIT_HEART]  = {"Giant's Heart", "You have more life.", 20, 500, ELEMENT_BLOOD},
    [ARMORTRAIT_MEND]   = {"Mending", "Heals a part of your life every 5 seconds.", 2, 50, ELEMENT_DIVINE},
    [ARMORTRAIT_THORNS] = {"Thorns", "Enemies who hit you take a part of your damage.", 50, 1000, ELEMENT_POISON},
    [ARMORTRAIT_WARD]   = {"Boss Ward", "You take less damage from bosses.", 20, 500, ELEMENT_LIGHTNING},
    [ARMORTRAIT_STAND]  = {"Last Stand", "Below 30% of your life you take less damage.", 30, 600, ELEMENT_FIRE},
    [ARMORTRAIT_GEM]    = {"Gem Blessing", "Red and blue gems give you more.", 100, 3000, ELEMENT_MOON},
    [ARMORTRAIT_FOCUS]  = {"Battle Focus", "Your skills are ready sooner.", 10, 250, ELEMENT_WIND},
};

enum { TEXT_TRAIT, TEXT_MATERIAL = TEXT_TRAIT + ARMORTRAIT_COUNT, TEXT_DESC = TEXT_MATERIAL + ARMORTRAIT_MATERIALS,
       TEXT_TASK = TEXT_DESC + ARMORTRAIT_MATERIALS, TEXT_COUNT };

static const char *const s_aaszMaterial[2][ARMORTRAIT_MATERIALS] = {
    {"Beast Scale", "Iron Plate", "Silver Thread", "Obsidian Scale", "Star Metal", "Guardian Sigil"},
    {"Strengthens armor below level 20. Dropped by monsters below level 20.",
     "Strengthens armor of level 20 to 39. Dropped by monsters of these levels.",
     "Strengthens armor of level 40 to 59. Dropped by monsters of these levels.",
     "Strengthens armor of level 60 to 79. Dropped by monsters of these levels.",
     "Strengthens armor of level 80 and more. Dropped by monsters of level 80 and more.",
     "For the highest attributes of armor. Every boss outside of the trials has one."},
};

const ARMORTRAIT *ARMORTRAIT_GetInfo(int nTrait)
{
    return &s_aTrait[nTrait];
}

const char *ARMORTRAIT_GetText(int nText)
{
    if (nText < 0 || nText >= TEXT_COUNT) {
        return NULL;
    }
    return nText == TEXT_TASK       ? "Enhance armor"
           : nText >= TEXT_MATERIAL ? s_aaszMaterial[(nText - TEXT_MATERIAL) / ARMORTRAIT_MATERIALS][(nText - TEXT_MATERIAL) % ARMORTRAIT_MATERIALS]
                                    : s_aTrait[nText].szName;
}

/* ---- rows --------------------------------------------------------------------------------- */

static EXTRATABLE s_aOptionTable[ARMORTRAIT_COUNT], s_aItemTable[ARMORTRAIT_MATERIALS], s_aDescTable[ARMORTRAIT_MATERIALS];
static EXTRATABLE s_TaskTable;
static int s_nFirstItem = -1;
static int s_bOptions;

static void armortrait_RemoveRows(EXTRATABLE *pTable, int nCount)
{
    while (nCount-- > 0) { /* the last one first */
        if (pTable[nCount].pNew != NULL) {
            EXTRATABLE_RemoveRow(&pTable[nCount]);
        }
    }
}

void ARMORTRAIT_Destroy(void)
{
    armortrait_RemoveRows(s_aDescTable, ARMORTRAIT_MATERIALS);
    armortrait_RemoveRows(s_aItemTable, ARMORTRAIT_MATERIALS);
    armortrait_RemoveRows(s_aOptionTable, ARMORTRAIT_COUNT);
    s_nFirstItem = -1;
    s_bOptions = 0;
}

static int armortrait_AddOption(int nTrait)
{
    ITEMOPTINFOBASE_Record *pRow = EXTRATABLE_ADD(&s_aOptionTable[nTrait], ITEMOPTINFOBASE);

    if (pRow == NULL) {
        return 0;
    }
    *pRow = *ITEMOPTINFOBASE_GET(0);
    pRow->nNameText = (uint16_t)(MEMORYTEXT_ARMOR + TEXT_TRAIT + nTrait);
    pRow->nKind = OPTION_KIND;
    pRow->nAttr = 0;
    pRow->nFlags = OPTION_PERMILLE;
    pRow->nItemClassMask = 0; /* nothing rolls it */
    return 1;
}

static int armortrait_AddItem(int nMaterial)
{
    ITEMDATABASE_Record *pItem = EXTRATABLE_ADD(&s_aItemTable[nMaterial], ITEMDATABASE);
    ITEMDESCBASE_Record *pDesc = EXTRATABLE_ADD(&s_aDescTable[nMaterial], ITEMDESCBASE);

    if (pItem == NULL || pDesc == NULL) {
        return 0;
    }
    *pItem = *ITEMDATABASE_GET(ITEM_LIKE);
    pItem->nNameText = (uint16_t)(MEMORYTEXT_ARMOR + TEXT_MATERIAL + nMaterial);
    pItem->nFlags = ITEMDATA_STACK;
    pItem->nClassMask = ITEMDATA_NODROP | ITEMDATA_NOSHOP;
    pDesc->nItemID = (uint16_t)(s_nFirstItem + nMaterial);
    pDesc->nDescText = (uint16_t)(MEMORYTEXT_ARMOR + TEXT_DESC + nMaterial);
    return 1;
}

void ARMORTRAIT_Create(void)
{
    ARMORTRAIT_Destroy();
    if (ITEMOPTINFOBASE_nRecordCount != OPTION_FIRST || TRIAL_GetItemID(0, TRIALITEM_CORE) < 0 ||
        ITEMDATABASE_nRecordCount + ARMORTRAIT_MATERIALS > ITEM_ID_LIMIT) {
        return; /* the data of another version */
    }
    s_nFirstItem = ITEMDATABASE_nRecordCount;
    s_bOptions = 1;
    for (int i = 0; i < ARMORTRAIT_COUNT && s_bOptions; i++) {
        s_bOptions = armortrait_AddOption(i);
    }
    for (int i = 0; i < ARMORTRAIT_MATERIALS && s_bOptions; i++) {
        s_bOptions = armortrait_AddItem(i);
    }
    if (!s_bOptions) {
        ARMORTRAIT_Destroy();
    }
}

void ARMORTRAIT_DestroyTask(void)
{
    armortrait_RemoveRows(&s_TaskTable, 1);
}

void ARMORTRAIT_CreateTask(void)
{
    NPCFUNCBASE_Record *pFunc;

    ARMORTRAIT_DestroyTask();
    if (!s_bOptions || NPCFUNCBASE_nRecordCount != NPCFUNC_ENHANCE) {
        return;
    }
    pFunc = EXTRATABLE_ADD(&s_TaskTable, NPCFUNCBASE);
    if (pFunc != NULL) {
        pFunc->nNameText = MEMORYTEXT_ARMOR + TEXT_TASK;
        pFunc->nPriceRate = 100;
    }
}

int ARMORTRAIT_GetItemID(int nMaterial)
{
    return s_nFirstItem < 0 ? -1 : s_nFirstItem + nMaterial;
}

int ARMORTRAIT_GetItemIcon(int nItemID)
{
    return s_nFirstItem < 0 || nItemID < s_nFirstItem || nItemID >= s_nFirstItem + ARMORTRAIT_MATERIALS
               ? -1
               : TRIALICON_ARMOR + nItemID - s_nFirstItem;
}

/* ---- pieces ------------------------------------------------------------------------------ */

int ARMORTRAIT_IsArmor(const ITEM *pItem)
{
    const ITEMCLASSBASE_Record *pClass;

    if (!s_bOptions || !ITEM_IsRealEquip(pItem) || ITEM_GetData(pItem)->nClassMask & ITEMDATA_NOCHANGE) {
        return 0;
    }
    pClass = ITEM_GetClass(pItem);
    return (pClass->nFlags & ITEMCLASS_ARMOUR) != 0 || (!(pClass->nFlags & ITEMCLASS_WEAPON) && pClass->nEquipSlot == SLOT_CLOAK);
}

static ITEMOPT *armortrait_FindOption(const ITEM *pItem)
{
    for (ITEMOPT *pOption = s_bOptions && pItem != NULL ? pItem->pOption : NULL; pOption != NULL; pOption = pOption->pNext) {
        const int nTrait = ITEMOPT_GetID(pOption) - OPTION_FIRST;

        if (nTrait >= 0 && nTrait < ARMORTRAIT_COUNT) {
            return pOption;
        }
    }
    return NULL;
}

int ARMORTRAIT_FromItem(const ITEM *pItem, int *pnLevel)
{
    const ITEMOPT *pOption = armortrait_FindOption(pItem);
    const int nTrait = pOption != NULL ? ITEMOPT_GetID(pOption) - OPTION_FIRST : -1;

    if (pnLevel != NULL) {
        *pnLevel = pOption != NULL ? MATH_Min(MATH_Max(pOption->nValue / s_aTrait[nTrait].nStep, 1), ARMORTRAIT_LEVELS) : 0;
    }
    return nTrait;
}

int ARMORTRAIT_GetTier(int nLevel)
{
    return MATH_Min(MATH_Max(nLevel, 0) / ARMORTRAIT_TIER_STEP, ARMORTRAIT_TIERS - 1);
}

int ARMORTRAIT_GetMaxLevel(const ITEM *pItem)
{
    return ARMORTRAIT_GetTier(ITEM_GetAbilityLevel(pItem)) + 1;
}

int ARMORTRAIT_GetNextLevel(const ITEM *pItem, int nTrait)
{
    int nLevel;

    return ARMORTRAIT_FromItem(pItem, &nLevel) == nTrait ? nLevel + 1 : 1;
}

int ARMORTRAIT_GetCost(const ITEM *pItem, int nTrait, ARMORTRAITCOST *pCost)
{
    static const uint8_t s_aCount[ARMORTRAIT_LEVELS] = {3, 5, 7, 9, 12};
    static const uint8_t s_aSigils[ARMORTRAIT_LEVELS] = {0, 0, 0, 1, 2};
    static const uint8_t s_aCores[ARMORTRAIT_LEVELS] = {0, 0, 0, 0, 2};
    const int nLevel = ARMORTRAIT_GetNextLevel(pItem, nTrait);

    *pCost = (ARMORTRAITCOST){0};
    if (!ARMORTRAIT_IsArmor(pItem) || nLevel > ARMORTRAIT_GetMaxLevel(pItem)) {
        return 0;
    }
    pCost->nGold = MATH_Max(ITEM_GetAbilityLevel(pItem), 1) * nLevel * GOLD_RATE;
    pCost->aStuff[pCost->nStuff].nItemID = ARMORTRAIT_GetItemID(ARMORTRAIT_GetTier(ITEM_GetAbilityLevel(pItem)));
    pCost->aStuff[pCost->nStuff++].nCount = s_aCount[nLevel - 1];
    if (s_aSigils[nLevel - 1] > 0) {
        pCost->aStuff[pCost->nStuff].nItemID = ARMORTRAIT_GetItemID(ARMORTRAIT_SIGIL);
        pCost->aStuff[pCost->nStuff++].nCount = s_aSigils[nLevel - 1];
    }
    if (s_aCores[nLevel - 1] > 0) {
        pCost->aStuff[pCost->nStuff].nItemID = TRIAL_GetItemID(s_aTrait[nTrait].nElement, TRIALITEM_CORE);
        pCost->aStuff[pCost->nStuff++].nCount = s_aCores[nLevel - 1];
    }
    return 1;
}

int ARMORTRAIT_CanPay(const ARMORTRAITCOST *pCost)
{
    for (int i = 0; i < pCost->nStuff; i++) {
        if (INVEN_GetItemCount(pCost->aStuff[i].nItemID) < pCost->aStuff[i].nCount) {
            return 0;
        }
    }
    return INVEN_GetMoney() >= pCost->nGold;
}

int ARMORTRAIT_Put(ITEM *pItem, int nTrait, int nLevel)
{
    ITEMOPT *pOption = armortrait_FindOption(pItem);
    const int nValue = s_aTrait[nTrait].nStep * nLevel;

    if (pOption == NULL) {
        return ITEM_AddOptionEx(pItem, ITEMOPT_KIND_2, OPTION_FIRST + nTrait, nValue);
    }
    pOption->nInfo = (uint16_t)UTIL_SetBitValue(pOption->nInfo, 6, 0, OPTION_FIRST + nTrait);
    pOption->nValue = (int16_t)nValue;
    return 1;
}

int ARMORTRAIT_Enhance(ITEM *pItem, int nTrait)
{
    ARMORTRAITCOST Cost;

    if (!ARMORTRAIT_GetCost(pItem, nTrait, &Cost) || !ARMORTRAIT_CanPay(&Cost) ||
        !ARMORTRAIT_Put(pItem, nTrait, ARMORTRAIT_GetNextLevel(pItem, nTrait))) {
        return 0;
    }
    INVEN_AddMoney(-(int64_t)Cost.nGold);
    for (int i = 0; i < Cost.nStuff; i++) {
        INVEN_RemoveItemData(Cost.aStuff[i].nItemID, Cost.aStuff[i].nCount);
    }
    for (int i = 0; i < PARTY_MAX; i++) { /* somebody may wear it */
        if (PARTY_GetMember(i) != NULL) {
            ARMORTRAIT_ResetAttr(PARTY_GetMember(i));
        }
    }
    return 1;
}

/* ---- at work ------------------------------------------------------------------------------ */

int ARMORTRAIT_GetValue(const CHAR *pChar, int nTrait)
{
    int nValue = 0;

    for (int i = 0; i < CHAR_EQUIP_COUNT && s_bOptions; i++) {
        const ITEMOPT *pOption = armortrait_FindOption(CHAR_GetEquipItem(pChar, i));

        if (pOption != NULL && ITEMOPT_GetID(pOption) == OPTION_FIRST + nTrait) {
            nValue += pOption->nValue;
        }
    }
    return MATH_Min(nValue, s_aTrait[nTrait].nMax);
}

void ARMORTRAIT_ChangeAttr(CHAR *pChar, int nAttr)
{
    if (nAttr == CHAR_ATTR_MAX_HP) {
        pChar->aAttr[nAttr] += (int)((int64_t)pChar->aAttr[nAttr] * ARMORTRAIT_GetValue(pChar, ARMORTRAIT_HEART) / 1000);
    } else if (nAttr == CHAR_ATTR_COOLTIME_RATE) {
        pChar->aAttr[nAttr] -= pChar->aAttr[nAttr] * ARMORTRAIT_GetValue(pChar, ARMORTRAIT_FOCUS) / 1000;
    }
}

void ARMORTRAIT_ResetAttr(CHAR *pChar)
{
    CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_MAX_HP);
    CHAR_ResetAttrUpdated(pChar, CHAR_ATTR_COOLTIME_RATE);
}

static int armortrait_IsAlive(const CHAR *pChar)
{
    return pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0;
}

int ARMORTRAIT_GetDamage(const CHAR *pChar, const CHAR *pTarget, int nDamage)
{
    int64_t nLeft = nDamage;

    if (nDamage < 1 || CHAR_GetPartyIndex(pTarget) < 0) {
        return nDamage;
    }
    nLeft = nLeft * (1000 - ARMORTRAIT_GetValue(pTarget, ARMORTRAIT_STONE)) / 1000;
    if (pChar != NULL && pChar->nType == CHAR_TYPE_MONSTER && MONDATABASE_GET(pChar->nID)->nFlags != 0) {
        nLeft = nLeft * (1000 - ARMORTRAIT_GetValue(pTarget, ARMORTRAIT_WARD)) / 1000;
    }
    if ((int64_t)pTarget->nLife * 100 < (int64_t)CHAR_GetAttr((CHAR *)pTarget, CHAR_ATTR_MAX_HP) * LOW_LIFE) {
        nLeft = nLeft * (1000 - ARMORTRAIT_GetValue(pTarget, ARMORTRAIT_STAND)) / 1000;
    }
    return (int)(nLeft < 1 ? 1 : nLeft);
}

void ARMORTRAIT_OnHurt(CHAR *pTarget, CHAR *pChar)
{
    static int s_nDepth;
    int nThorns;

    if (s_nDepth > 0 || CHAR_GetPartyIndex(pTarget) < 0 || CHAR_GetPartyIndex(pChar) >= 0 || !armortrait_IsAlive(pChar)) {
        return;
    }
    nThorns = ARMORTRAIT_GetValue(pTarget, ARMORTRAIT_THORNS);
    if (nThorns > 0) {
        s_nDepth++;
        CHAR_AddDamage(pTarget, pChar, MATH_Max(1, (int)((int64_t)CHAR_GetUsualDamage(pTarget) * nThorns / 1000)), CHAR_HIT_TICK, 0);
        s_nDepth--;
    }
}

void ARMORTRAIT_OnGem(int nLife, int nMana, int bRate)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);
        int nMore;

        if (!armortrait_IsAlive(pMember) || (nMore = ARMORTRAIT_GetValue(pMember, ARMORTRAIT_GEM)) == 0) {
            continue;
        }
        if (nLife > 0) {
            CHAR_AddLife(pMember, (int)((int64_t)CHAR_GetAttr(pMember, CHAR_ATTR_MAX_HP) * nLife / 100 * nMore / 1000));
        }
        if (nMana > 0) {
            CHAR_AddMana(pMember, (bRate ? CHAR_GetAttr(pMember, CHAR_ATTR_MAX_MP) * nMana / 100 : nMana) * nMore / 1000);
        }
    }
}

static void armortrait_Drop(const CHAR *pMonster, int nMaterial, int nCount)
{
    while (nCount-- > 0) {
        ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(ARMORTRAIT_GetItemID(nMaterial));

        if (pItem != NULL) {
            MAPITEMSYSTEM_Add(pItem, pMonster->nX, pMonster->nY);
        }
    }
}

void ARMORTRAIT_OnDrop(const CHAR *pMonster)
{
    const int nTier = ARMORTRAIT_GetTier(pMonster->nLevel);

    if (s_nFirstItem < 0 || pMonster->nType != CHAR_TYPE_MONSTER || TRIAL_IsOn()) { /* a trial has materials of its own */
        return;
    }
    for (int nTimes = MASTERMODE_GetDropTimes(pMonster); nTimes > 0; nTimes--) {
        if (MONDATABASE_GET(pMonster->nID)->nFlags != 0) {
            armortrait_Drop(pMonster, nTier, DROP_BOSS);
            armortrait_Drop(pMonster, ARMORTRAIT_SIGIL, 1);
        } else if (MATH_GetRandom(1, 1000) <= DROP_CHANCE * (PARTY_GetItemChance() + 1000) / 1000) {
            armortrait_Drop(pMonster, nTier, 1);
        }
    }
}

void ARMORTRAIT_Process(void)
{
    static int s_nTime;

    if (++s_nTime < MEND_TIME * SECOND) {
        return;
    }
    s_nTime = 0;
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);
        const int nMend = armortrait_IsAlive(pMember) ? ARMORTRAIT_GetValue(pMember, ARMORTRAIT_MEND) : 0;

        if (nMend > 0) {
            CHAR_AddLife(pMember, MATH_Max(1, (int)((int64_t)CHAR_GetAttr(pMember, CHAR_ATTR_MAX_HP) * nMend / 1000)));
        }
    }
}
