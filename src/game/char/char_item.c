/* char_item.c - CHAR: putting on and taking off, picking up, using items,
 * springs and treasure boxes, the shortcut bar. */
#include <stddef.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/trial.h"
#include "game/hud/controllayout.h"
#include "game/item/armortrait.h"
#include "game/item/item.h"
#include "game/item/mixsystem.h"
#include "game/state/clet.h"
#include "game/sys/checktime.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/notifier.h"
#include "game/sys/securevar.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "platform/cs/cs.h"

/* Items the code knows (names invented) */
enum {
    ITEM_ID_HP_POTION      = 5,
    ITEM_ID_MANA_GEM       = 9, /* used up where it lies */
    ITEM_ID_REVIVE10       = 0x1a,
    ITEM_ID_REVIVE100      = 0x1b,
    ITEM_ID_SKILLBOOK      = 0x33,
    ITEM_ID_CALL_NPC       = 0x3e, /* NPC 7 comes */
    ITEM_ID_REVIVE100_SHOP = 0x3f,
    ITEM_ID_RESET_SKILL    = 0x39d,
    ITEM_ID_RESET_STATUS   = 0x39e
};

#define MAPITEM_FLAG_PICKED 2 /* CHAR_ActivePickupEvent is on its way */
#define SPRING_ID_EMPTY 0x26

static const char *char_GetTextData(int nID)
{
    return MEMORYTEXT_GetText(TEXTDATABASE_GET(nID)->nText);
}

/* ---- equipment ---------------------------------------------------------------------- */

/* 0x001a1374 size 376 : only into an empty slot. pItem belongs to pChar when it returns 1 */
int CHAR_EquipItem(CHAR *pChar, ITEM *pItem)
{
    int nSlot = CHAR_FindEquipSlot(pChar, pItem);
    ITEM *pWeapon;

    if (nSlot < 0 || nSlot >= CHAR_EQUIP_COUNT) {
        return 0;
    }
    pWeapon = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);
    if (nSlot == CHAR_EQUIP_OFFHAND && pWeapon != NULL && !(ITEM_GetClass(pWeapon)->nFlags & ITEMCLASS_TWOHANDED)) {
        CHAR_SetEquipItem(pChar, nSlot, pItem); /* does not look at the slot (sic) */
        return 1;
    }
    if (CHAR_GetEquipItem(pChar, nSlot) != NULL) {
        return 0;
    }
    CHAR_SetEquipItem(pChar, nSlot, pItem);
    return 1;
}

/* 0x001a14ec size 1296 : what is worn there goes back to the inventory */
int CHAR_EquipItemFromInvenToSlot(CHAR *pChar, int nBag, int nIndex, int nSlot)
{
    const ITEMCLASSBASE_Record *pClass;
    int aOld[2];
    int nOld = 0;
    ITEM *pItem;

    if (nSlot < 0 || nSlot >= CHAR_EQUIP_COUNT || CHAR_IsSpecialNPC(pChar)) {
        return 0;
    }
    pItem = INVEN_pItem[nBag][nIndex];
    if (pItem == NULL || !CHAR_CanEquipItem(pChar, pItem)) {
        return 0;
    }
    pClass = ITEM_GetClass(pItem);
    if (nSlot == CHAR_EQUIP_RING2) {
        if (pClass->nEquipSlot != CHAR_EQUIP_RING) {
            return 0;
        }
    } else if (nSlot != pClass->nEquipSlot) {
        if ((pChar->nClass != CHAR_CLASS_ASSASSIN && pChar->nClass != CHAR_CLASS_WARRIOR) ||
            nSlot != CHAR_EQUIP_OFFHAND || !(pClass->nFlags & ITEMCLASS_ONEHANDED)) {
            return 0;
        }
    }

    if (pClass->nFlags & ITEMCLASS_TWOHANDED) {
        if (CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON) != NULL) {
            aOld[nOld++] = CHAR_EQUIP_WEAPON;
        }
        if (CHAR_GetEquipItem(pChar, CHAR_EQUIP_OFFHAND) != NULL) {
            aOld[nOld++] = CHAR_EQUIP_OFFHAND;
        }
    } else {
        ITEM *pWeapon = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);

        if (nSlot == CHAR_EQUIP_OFFHAND && pWeapon != NULL &&
            (ITEM_GetClass(pWeapon)->nFlags & ITEMCLASS_TWOHANDED)) {
            aOld[nOld++] = CHAR_EQUIP_WEAPON;
        } else if (CHAR_GetEquipItem(pChar, nSlot) != NULL) {
            aOld[nOld++] = nSlot;
        }
    }
    for (int i = 0; i < nOld; i++) {
        if (!CHAR_CanUnequipItem(pChar, CHAR_GetEquipItem(pChar, aOld[i]))) {
            return 0;
        }
    }
    if (nOld == 2 && !INVEN_IsHavingEmptySlot(1, 0)) {
        return 0;
    }

    INVEN_pItem[nBag][nIndex] = NULL;
    if (nOld > 0) {
        CHAR_UnequipItemToInvenSlot(pChar, aOld[0], nBag, nIndex);
    }
    if (nOld > 1) {
        CHAR_UnequipItemToInven(pChar, aOld[1]);
    }
    CHAR_SetEquipItem(pChar, nSlot, pItem);
    if (pChar->nClass == CHAR_CLASS_WARRIOR && CHAR_HaveWeaponInHands(pChar)) {
        UnlockAchievement("CgkI18jg34wPEAIQHA");
    }
    return 1;
}

/* 0x001a1a50 size 132 */
int CHAR_UnequipItemToInvenSlot(CHAR *pChar, int nSlot, int nBag, int nIndex)
{
    ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);

    if (pItem == NULL || INVEN_pItem[nBag][nIndex] != NULL) {
        return 0;
    }
    INVEN_pItem[nBag][nIndex] = pItem;
    CHAR_ResetEquipItem(pChar, nSlot);
    return 1;
}

/* 0x001a1ad4 size 236 */
int CHAR_UnequipItemToInven(CHAR *pChar, int nSlot)
{
    ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);
    uint8_t nInvSlot;

    return pItem != NULL && INVEN_FindSaveSlot(pItem, &nInvSlot) &&
           CHAR_UnequipItemToInvenSlot(pChar, nSlot, INVEN_SLOT_BAG(nInvSlot), INVEN_SLOT_POS(nInvSlot));
}

/* 0x001a1cd4 size 140 : a second ring goes to the other hand */
int CHAR_EquipItemFromInven(CHAR *pChar, int nBag, int nIndex)
{
    int nSlot = CHAR_FindEquipSlot(pChar, INVEN_pItem[nBag][nIndex]);

    if (nSlot == CHAR_EQUIP_RING && CHAR_GetEquipItem(pChar, CHAR_EQUIP_RING) != NULL &&
        CHAR_GetEquipItem(pChar, CHAR_EQUIP_RING2) == NULL) {
        nSlot = CHAR_EQUIP_RING2;
    }
    return CHAR_EquipItemFromInvenToSlot(pChar, nBag, nIndex, nSlot);
}

/* 0x001a1d60 size 220 */
int CHAR_EquipItemInInven(CHAR *pChar, ITEM *pItem)
{
    uint8_t nInvSlot;

    return INVEN_FindItemSlot(pItem, &nInvSlot) &&
           CHAR_EquipItemFromInven(pChar, INVEN_SLOT_BAG(nInvSlot), INVEN_SLOT_POS(nInvSlot));
}

/* ---- picking up ----------------------------------------------------------------------- */

/* Name invented; nRange is half the side of a square. */
static int char_IsMapItemNear(const CHAR *pChar, const MAPITEM *pMapItem, int nRange)
{
    return MATH_Abs(pMapItem->nX - pChar->nX) <= nRange && MATH_Abs(pMapItem->nY - pChar->nY) <= nRange;
}

/* PORT: it is used at once, and never comes into the bags */
static int char_IsGem(int nItemID)
{
    return nItemID == ITEM_ID_MANA_GEM || nItemID == TRIAL_GetGemID();
}

/* Uses the gems at nSlot, all of them of one kind; what comes after one moves up into the slot. How
 * many there were (name invented) */
static int char_UseManaGemAt(CHAR *pChar, int nSlot, int nRange)
{
    const int nGemID = ITEM_GetID(MAPITEMSYSTEM_pPool[nSlot].pItem);
    int nCount = 0;

    while (nSlot < MAPITEMSYSTEM_nCount && char_IsGem(nGemID)) {
        MAPITEM *pMapItem = &MAPITEMSYSTEM_pPool[nSlot];
        ITEM *pItem = pMapItem->pItem;

        if (!char_IsMapItemNear(pChar, pMapItem, nRange) || (pMapItem->nFlags & MAPITEM_FLAG_PICKED) ||
            ITEM_GetID(pItem) != nGemID || !CHAR_UseItemEx(pChar, pItem, 1)) {
            break;
        }
        MAPITEMSYSTEM_RemoveSlot(nSlot);
        ITEMPOOL_Free(pItem);
        nCount++;
    }
    return nCount;
}

/* 0x001a0cb8 size 408 : 1 when there was one */
int CHAR_PickManaGem(CHAR *pChar, int nRange)
{
    int bPicked = 0;

    if (pChar == NULL) {
        return 0;
    }
    for (int i = 0; i < MAPITEMSYSTEM_nCount; i++) {
        bPicked |= char_UseManaGemAt(pChar, i, nRange) > 0;
    }
    return bPicked;
}

/* What CHAR_PickItemAll hands to CHAR_ActivePickupEvent (name invented) */
typedef struct PICKUPEVENT {
    CHAR *pChar;
    int   nX; /* where it stood */
    int   nY;
    ITEM *pItem;
    int   bAuto; /* PORT: no message when the bags are full */
} PICKUPEVENT;

static uint8_t s_bInvenFullShown; /* 0x2eacb4: the message comes once for each CHAR_PickItemAll */

/* 0x001a0e50 size 592 : a NOTIFIER_PROC; an item comes into the inventory */
void CHAR_ActivePickupEvent(struct NOTIFIER *pNotifier)
{
    PICKUPEVENT *pEvent = pNotifier->pParam;
    ITEM *pItem = pEvent->pItem;
    int nMsg = MAPITEMPICKUPMSG_GetCount();
    MAPITEM *pMapItem;
    int nSlot = 0;
    int nX;
    int nY;

    while (nSlot < MAPITEMSYSTEM_nCount && MAPITEMSYSTEM_pPool[nSlot].pItem->nUID != pItem->nUID) {
        nSlot++;
    }
    if (nSlot >= MAPITEMSYSTEM_nCount) { /* somebody else took it */
        MEM_Free(pEvent); /* PORT: lost in the original */
        return;
    }
    pMapItem = &MAPITEMSYSTEM_pPool[nSlot];
    if ((pMapItem->nFlags & MAPITEM_FLAG_PICKED) && INVEN_SaveItem(pItem)) {
        SOUNDSYSTEM_Play(6);
        MAPITEMSYSTEM_RemoveSlot(nSlot);
        if (ITEM_GetClass(pItem)->nFlags & ITEMCLASS_QUEST) {
            GENSYSTEM_Reset(1, pItem);
        }
        CHAR_GetFaceOffset(pEvent->pChar, &nX, &nY); /* the result is not used (sic) */
        MAPITEMSYSTEM_AddPickupMsg(pEvent->pChar, pEvent->nX, pEvent->nY, 0x1c, nMsg * 12 - 37, pItem, 1, 3);
        MAPITEMPICKUPMSG_IncCount();
    } else {
        pMapItem->nFlags &= (uint8_t)~MAPITEM_FLAG_PICKED;
        if (!s_bInvenFullShown && !pEvent->bAuto) {
            s_bInvenFullShown = 1;
            INSTANTMSGSYSTEM_Add(0, char_GetTextData(6), 0, 0, 0, 30, 0, NULL);
            MAPITEMSYSTEM_bCheck = 1;
        }
    }
    MEM_Free(pEvent);
}

/* The item comes nDelay frames later; 0: no memory (inline in the original, name invented) */
static int char_PickItemLater(CHAR *pChar, MAPITEM *pMapItem, int nDelay, int bAuto)
{
    PICKUPEVENT *pEvent = MEM_Malloc(sizeof *pEvent);

    if (pEvent == NULL) {
        return 0;
    }
    pEvent->pChar = pChar;
    pEvent->nX = pChar->nX;
    pEvent->nY = pChar->nY;
    pEvent->pItem = pMapItem->pItem;
    pEvent->bAuto = bAuto;
    NOTIFIER_Add(1, nDelay, CHAR_ActivePickupEvent, pEvent);
    pMapItem->nFlags |= MAPITEM_FLAG_PICKED;
    return 1;
}

/* 0x001a10a0 size 724 : one after the other, two frames apart */
int CHAR_PickItemAll(CHAR *pChar, int nRange)
{
    int bGem = 0;
    int nDelay = 0;

    if (pChar == NULL || MAPITEMSYSTEM_nCount <= 0) {
        return 0;
    }
    s_bInvenFullShown = 0;
    for (int i = 0; i < MAPITEMSYSTEM_nCount; i++) {
        MAPITEM *pMapItem = &MAPITEMSYSTEM_pPool[i];

        if (!char_IsMapItemNear(pChar, pMapItem, nRange)) {
            continue;
        }
        if (NOTIFIER_IsEmpty()) {
            pMapItem->nFlags &= (uint8_t)~MAPITEM_FLAG_PICKED; /* nothing is on its way */
        }
        if (char_UseManaGemAt(pChar, i, nRange) > 0) {
            bGem = 1;
            if (i >= MAPITEMSYSTEM_nCount || !char_IsMapItemNear(pChar, pMapItem, nRange)) {
                continue;
            }
            if (NOTIFIER_IsEmpty()) {
                pMapItem->nFlags &= (uint8_t)~MAPITEM_FLAG_PICKED;
            }
        }
        if ((pMapItem->nFlags & MAPITEM_FLAG_PICKED) || char_IsGem(ITEM_GetID(pMapItem->pItem))) {
            continue;
        }
        if (!char_PickItemLater(pChar, pMapItem, nDelay, 0)) {
            return 0;
        }
        nDelay += 2;
    }
    if (bGem) {
        SOUNDSYSTEM_Play(6);
    }
    return 1;
}

/* PORT: for autoassist.c. What has lain there for nMinTime frames and fits into the bags; the
 * rest stays without a message. bMana, bLife: the gems too, which are used at once. */
void CHAR_PickItemAuto(CHAR *pChar, int nRange, int nMinTime, int bMana, int bLife)
{
    const uint64_t nTime = (uint64_t)g_nGlobalCoolTimeCount;
    const int bIdle = NOTIFIER_IsEmpty();
    int bGem = 0;
    int nDelay = 0;

    for (int i = 0; i < MAPITEMSYSTEM_nCount; i++) {
        MAPITEM *pMapItem = &MAPITEMSYSTEM_pPool[i];

        if (!char_IsMapItemNear(pChar, pMapItem, nRange) || nTime < pMapItem->nTime + (uint64_t)nMinTime) {
            continue;
        }
        if (bIdle) {
            pMapItem->nFlags &= (uint8_t)~MAPITEM_FLAG_PICKED; /* nothing is on its way */
        }
        if (char_IsGem(ITEM_GetID(pMapItem->pItem))) {
            if ((ITEM_GetID(pMapItem->pItem) == ITEM_ID_MANA_GEM ? bMana : bLife) && !bGem && char_UseManaGemAt(pChar, i, nRange) > 0) {
                bGem = 1;
                i--; /* another one is in the slot now */
            }
            continue;
        }
        if ((pMapItem->nFlags & MAPITEM_FLAG_PICKED) || !INVEN_FindSaveSlot(pMapItem->pItem, NULL)) {
            continue;
        }
        nDelay = MATH_Max(nDelay, FAIRY_Fetch(pMapItem->nX, pMapItem->nY));
        if (!char_PickItemLater(pChar, pMapItem, nDelay, 1)) {
            break;
        }
        nDelay += 2;
    }
    if (bGem) {
        SOUNDSYSTEM_Play(6);
    }
}

/* ---- using items ------------------------------------------------------------------------ */

/* 0x001a21cc size 128 : anybody just getting up again */
int CHAR_FindReviveStateInParty(CHAR *pChar)
{
    if (pChar == NULL) {
        return 0;
    }
    if (pChar->nState == CHAR_STATE_REVIVE) {
        return 1;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_REVIVE) {
            return 1;
        }
    }
    return 0;
}

/* 0x001a224c size 216 : the first dead one, and where it would get up */
CHAR *CHAR_FindReviveTarget(CHAR *pChar, int *pnX, int *pnY)
{
    if (pChar == NULL) {
        return NULL;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_DEAD && pMember->nMercenarySlot >= 0) {
            if (!CHAR_FindCharacterLocation(pChar, pMember, pChar->nDirection, 32, 32, pnX, pnY)) {
                *pnX = pChar->nX;
                *pnY = pChar->nY;
            }
            return pMember;
        }
    }
    return NULL;
}

/* 0x001a2324 size 552 */
int CHAR_ProcessReviveScroll(CHAR *pChar, int nItemID)
{
    const char *szText;
    CHAR *pTarget;
    int nRate;
    int nX;
    int nY;

    if (pChar == NULL) {
        return 0;
    }
    if (nItemID == ITEM_ID_REVIVE10) {
        nRate = 10;
    } else if (nItemID == ITEM_ID_REVIVE100 || nItemID == ITEM_ID_REVIVE100_SHOP) {
        nRate = 100;
    } else {
        return 0;
    }
    pTarget = CHAR_FindReviveTarget(pChar, &nX, &nY);
    if (pTarget != NULL && CHARSYSTEM_Revive(pTarget, nX, nY, nRate, 0)) {
        int nDirection = UTIL_GetDirection(pChar->nX, pChar->nY, nX, nY);

        CHAR_SetDirection(pChar, nDirection); /* they look at each other */
        CHAR_SetDirection(pTarget, CHAR_TurnDirection(nDirection, 2));
        CHAR_SetSituation(pTarget, CHAR_STATE_REVIVE);
        return 1;
    }
    szText = MEMORYTEXT_GetText(SYMBOLBASE_GET(pTarget == NULL ? 0x77 : 0x78)->nText);
    if (POPUPSTATE_Exist()) {
        UIPopupMsg_CreateOK(szText, 1, 0, 0, 0);
    } else {
        INSTANTMSGSYSTEM_Add(0, szText, 0, 0, 0, 30, 0, NULL);
    }
    return 0;
}

/* Name invented; the hero's points have a hidden copy. */
static void char_AddSkillPoint(CHAR *pChar, int nCount)
{
    if (!SV_TSkillPointGet(PLAYER_pMainPlayer->nSkillPoint)) {
        CS_knlExit(0);
    }
    pChar->nSkillPoint = (uint8_t)(pChar->nSkillPoint + nCount);
    SV_TSkillPointSet(PLAYER_pMainPlayer->nSkillPoint);
}

/* 0x001a254c size 132 : one more skill point; not where the game cannot be saved */
int CHAR_ProcessSuperPotion(CHAR *pChar)
{
    if (!SAVE_IsOK()) {
        UIPopupMsg_CreateOKFromTextData(0x25, 0, 0, 0);
        return 0;
    }
    char_AddSkillPoint(pChar, 1);
    return 1;
}

/* 0x001a27a4 size 652 : one more level of the skill the book is about */
int CHAR_ProcessSkillBook(CHAR *pChar, ITEM *pItem)
{
    const SKILLTRAINBASE_Record *pTrain;
    const ACT *pAct;
    char *szText;
    int nLevel;

    if (pChar == NULL || pItem == NULL || ITEM_GetID(pItem) != ITEM_ID_SKILLBOOK || pItem->pOption == NULL ||
        ITEMOPT_GetID(pItem->pOption) != ITEMOPT_ID_SKILL ||
        SKILLTRAINBASE_GET(pItem->pOption->nValue)->nMaxLevel == 0) {
        UIPopupMsg_CreateOKFromTextData(0xc, 0, 0, 0);
        return 0;
    }
    pTrain = SKILLTRAINBASE_GET(pItem->pOption->nValue);
    if (pTrain->nClass != pChar->nClass) {
        UIPopupMsg_CreateOKFromTextData(0x24, 0, 0, 0);
        return 0;
    }
    pAct = CHAR_FindActionForce(pChar, pTrain->nActID);
    if (pAct == NULL || pAct->nLevel < pTrain->nInitLevel) { /* first as far as points go */
        UIPopupMsg_CreateOKFromTextData(0x2f, 0, 0, 0);
        return 0;
    }
    if (pAct->nLevel >= pTrain->nMaxLevel) {
        UIPopupMsg_CreateOKFromTextData(0x30, 0, 0, 0);
        return 0;
    }
    nLevel = pAct->nLevel + 1;
    if (CHAR_LearnAction(pChar, pTrain->nActID, nLevel) == NULL) {
        UIPopupMsg_CreateOKFromTextData(0xc, 0, 0, 0);
        return 0;
    }
    szText = MEM_Malloc(0x100);
    if (szText != NULL) {
        CS_knlSprintk(szText, char_GetTextData(0x31), CHAR_GetName(pChar),
                      MEMORYTEXT_GetText(CHARCLASSBASE_GET(pChar->nClass)->nNameText),
                      MEMORYTEXT_GetText(ACTDATABASE_GET(pTrain->nActID)->nNameText), nLevel);
        UIPopupMsg_CreateOK(szText, 2, 0, 0, 0);
    }
    return 1;
}

/* 0x001a2a30 size 196 */
int CHAR_ProcessRecipe(int nItemID)
{
    int nRecipe = ITEMSYSTEM_DecideRecipeID(nItemID);
    char *szText;

    if (nRecipe < 0) {
        if (ITEMSYSTEM_IsSpentRecipe(nItemID)) { /* PORT */
            UIPopupMsg_CreateOK("You already know every recipe in this.", UTIL_TEXT_COPY, 0, 0, 0);
        }
        return 0;
    }
    MIXSYSTEM_AddRecipeBook(nRecipe);
    szText = MEM_Malloc(0x80);
    CS_knlSprintk(szText, char_GetTextData(0x11), MEMORYTEXT_GetText(RECIPEBASE_GET(nRecipe)->nNameText));
    UIPopupMsg_CreateOK(szText, 2, 0, 0, 0);
    return 1;
}

/* How much an ITEMRECOVERBASE row gives pChar (name invented) */
static int char_RollRecover(CHAR *pChar, const ITEMRECOVERBASE_Record *pRecover)
{
    int aValue[2];
    int nMin;
    int nMax;

    aValue[0] = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    aValue[1] = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
    nMin = CAL_Calculate(MEMORYTEXT_GetText_E(pRecover->nExpr), aValue, 2);
    nMax = CAL_Calculate(MEMORYTEXT_GetText_E(pRecover->nExpr2), aValue, 2);
    return MATH_GetRandom(nMin, nMax);
}

/* A mana gem (name invented) */
static int char_UseManaGem(CHAR *pChar)
{
    int nRow = ITEMDATABASE_GET(ITEM_ID_MANA_GEM)->nFlags & ITEMDATA_SHORTCUT ? ITEMSYSTEM_FindInRecover(ITEM_ID_MANA_GEM)
                                                                             : -1;
    const ITEMRECOVERBASE_Record *pRecover;
    int nValue;
    int bShown;

    if (nRow < 0) {
        return 0;
    }
    pRecover = ITEMRECOVERBASE_GET(nRow);
    nValue = char_RollRecover(pChar, pRecover);
    if (!(pRecover->nType & ITEMRECOVER_MP)) {
        return 0;
    }
    if (pRecover->nType & ITEMRECOVER_MP_RATE) {
        bShown = PARTY_AddHPMPAsRate(0, nValue, pRecover->nEffectID);
    } else {
        bShown = PARTY_AddHPMP(0, nValue, pRecover->nEffectID);
    }
    ARMORTRAIT_OnGem(0, nValue, (pRecover->nType & ITEMRECOVER_MP_RATE) != 0); /* PORT */
    if (pRecover->nEffectID >= 0 && !bShown) { /* nobody needed it */
        CHAR_AddActEffect(pChar, pChar, pRecover->nEffectID);
    }
    return 1;
}

#define GEM_LIFE 10 /* percent */

/* PORT: the red one. It stays there while nobody needs it */
static int char_UseHealthGem(void)
{
    const int nRow = ITEMSYSTEM_FindInRecover(ITEM_ID_HP_POTION);

    if (!PARTY_AddHPMPAsRate(GEM_LIFE, 0, nRow < 0 ? -1 : ITEMRECOVERBASE_GET(nRow)->nEffectID)) {
        return 0;
    }
    ARMORTRAIT_OnGem(GEM_LIFE, 0, 1);
    return 1;
}

/* PORT: for autoassist.c. The smallest healing potion that gives nLife, else the biggest. An
 * elixir gives everything, is dear and stays for the player to use. */
ITEM *CHAR_FindHealingPotion(CHAR *pChar, int nLife)
{
    ITEM *pBest = NULL;
    int nBest = 0;

    for (int i = 0; i < ITEMRECOVERBASE_nRecordCount; i++) {
        const ITEMRECOVERBASE_Record *pRecover = ITEMRECOVERBASE_GET(i);
        ITEM *pItem;
        int aValue[2];
        int nValue;

        if (pRecover->nType != ITEMRECOVER_HP || (pItem = INVEN_FindItem(pRecover->nItemID)) == NULL) {
            continue;
        }
        aValue[0] = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        aValue[1] = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
        nValue = CAL_Calculate(MEMORYTEXT_GetText_E(pRecover->nExpr), aValue, 2);
        if (pBest == NULL || (nBest < nLife ? nValue > nBest : nValue >= nLife && nValue < nBest)) {
            pBest = pItem;
            nBest = nValue;
        }
    }
    return pBest;
}

/* Potions, for the whole party (name invented) */
static int char_UseRecoverItem(CHAR *pChar, int nItemID)
{
    int nRow = ITEMSYSTEM_FindInRecover(nItemID);
    const ITEMRECOVERBASE_Record *pRecover;
    int nValue = 100;
    int bUsed = 0;

    if (TRIAL_RefusePotion()) { /* PORT */
        return 0;
    }
    if ((pChar->nStateMask & 0x10004) != 0 || nRow < 0) { /* states 2 and 16 */
        return 0;
    }
    pRecover = ITEMRECOVERBASE_GET(nRow);
    if (!(pRecover->nType & ITEMRECOVER_NO_COOLTIME) && g_nGlobalCoolTimeCount <= CHECKTIME_nPotionTick) {
        return 0;
    }
    if (!(pRecover->nType & (ITEMRECOVER_HP_RATE | ITEMRECOVER_MP_RATE))) {
        nValue = char_RollRecover(pChar, pRecover);
    }
    if (pChar->nStateMask & CHARSTATE_BIT(15)) { /* heals only half */
        nValue >>= 1;
    }
    if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x87, 0)) {
        nValue += nValue / 10;
    }
    if (pRecover->nType & ITEMRECOVER_HP) {
        bUsed = pRecover->nType & ITEMRECOVER_HP_RATE ? PARTY_AddHPMPAsRate(nValue, 0, pRecover->nEffectID)
                                                      : PARTY_AddHPMP(nValue, 0, pRecover->nEffectID);
    }
    if (pRecover->nType & ITEMRECOVER_MP) {
        if (pRecover->nType & ITEMRECOVER_MP_RATE) {
            bUsed |= PARTY_AddHPMPAsRate(0, nValue, pRecover->nEffectID);
        } else {
            bUsed = PARTY_AddHPMP(0, nValue, pRecover->nEffectID); /* forgets the life (sic) */
        }
    }
    if (bUsed && !(pRecover->nType & ITEMRECOVER_NO_COOLTIME)) {
        CHECKTIME_nPotionTick = g_nGlobalCoolTimeCount + 165;
        if (nItemID == ITEM_ID_HP_POTION && nRow == 0 && t_hpsaveinfo == 0 && tutorialstate != 6) {
            t_hpsaveinfo = 1; /* no need to explain potions any more */
        }
        if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x8d, 0)) {
            CHECKTIME_nPotionTick -= 45;
        }
    }
    return bUsed;
}

/* Scrolls and food that put a buff on the party (name invented) */
static int char_UseBuffItem(CHAR *pChar, int nItemID)
{
    int nRow;
    int bUsed = 0;

    if (g_nGlobalCoolTimeCount <= CHECKTIME_nBuffItemTick) {
        return 0;
    }
    nRow = ITEMSYSTEM_FindInBuff(nItemID);
    if (nRow < 0) {
        return 0;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_GetMember(i);

        if (pMember != NULL && pMember->nState == CHAR_STATE_NORMAL &&
            CHAR_CreateBuff(pChar, pMember, ITEMBUFFBASE_GET(nRow)->nBuffID, 1)) {
            bUsed = 1;
        }
    }
    if (bUsed) {
        CHECKTIME_nBuffItemTick = g_nGlobalCoolTimeCount + 15;
        if (MERCENARYGROUPSKILLSYSTEM_CheckCondition(0x8d, 0)) {
            CHECKTIME_nBuffItemTick -= 45;
        }
    }
    return bUsed;
}

/* 0x0018e77c size 2408 : 1 when it is used up. bCheck: do not save the game after a recipe */
int CHAR_UseItemEx(CHAR *pChar, ITEM *pItem, int bCheck)
{
    int bCloseMenu = 0;
    int bRecipe = 0;
    int bUsed = 0;
    int nItemID;

    if (pItem == NULL) {
        return 0;
    }
    nItemID = ITEM_GetID(pItem);
    if (TELEPORT_IsScroll(nItemID)) { /* PORT: used up when a village is chosen */
        TELEPORT_Open();
        return 0;
    }
    switch (nItemID) {
    case ITEM_ID_MANA_GEM:
        bUsed = char_UseManaGem(pChar);
        break;
    case ITEM_ID_SKILLBOOK:
        bUsed = CHAR_ProcessSkillBook(pChar, pItem);
        break;
    case ITEM_ID_REVIVE10:
    case ITEM_ID_REVIVE100:
        bUsed = CHAR_ProcessReviveScroll(pChar, nItemID);
        bCloseMenu = 1;
        break;
    case ITEM_ID_CALL_NPC: {
        CHAR *pNPC = CHARSYSTEM_Produce(CHAR_TYPE_NPC, 7);

        if (pNPC != NULL) {
            CHAR_AppearFromCharacter(pNPC, PLAYER_pActivePlayer, 0, 0);
            bUsed = 1;
        }
        break;
    }
    case ITEM_ID_RESET_SKILL:
        CHAR_InitializeSkill(pChar);
        bUsed = 1;
        break;
    case ITEM_ID_RESET_STATUS:
        CHAR_InitializeStatus(pChar);
        bUsed = 1;
        break;
    default:
        if (nItemID == TRIAL_GetGemID()) { /* PORT */
            bUsed = char_UseHealthGem();
        } else if (ITEMDATABASE_GET(nItemID)->nClassMask & ITEMDATA_RECIPE) {
            bUsed = CHAR_ProcessRecipe(nItemID);
            bRecipe = bUsed;
        } else if (ITEMDATABASE_GET(nItemID)->nFlags & ITEMDATA_SHORTCUT) {
            bUsed = char_UseRecoverItem(pChar, nItemID);
        } else if (ITEMDATABASE_GET(nItemID)->nClassMask & ITEMDATA_USABLE) {
            bUsed = char_UseBuffItem(pChar, nItemID);
        } else if (ITEMSYSTEM_IsSuperPotion(nItemID)) {
            bUsed = CHAR_ProcessSuperPotion(pChar);
            bCloseMenu = bUsed;
        } else if (ITEMSYSTEM_IsPackItem(nItemID)) {
            bUsed = ITEMSYSTEM_ProcessUnpack(nItemID);
        }
        break;
    }
    if (bUsed) {
        INVEN_ConsumeItem(pItem);
        if (ITEMDATABASE_GET(nItemID)->nItemClass == 0x16) {
            SOUNDSYSTEM_Play(5);
        }
        if (bRecipe && !bCheck) {
            SAVE_Save();
        }
    }
    if (bCloseMenu && GAMESTATE_nState != 0) {
        PLAYER_MakeShortcut(PLAYER_pActivePlayer);
        GAMESTATE_SetState(0);
    }
    return bUsed;
}

/* 0x0018e17c size 788 : nKeyCode of one of the six keys of the bar; 1: the key is used up */
int CHAR_ProcessShortcut(CHAR *pChar, int nKeyCode)
{
    PLAYERSHORTCUT *pShortcut = NULL;
    int nSymbol;

    for (int i = 0; i < 6 && pShortcut == NULL; i++) {
        if (KEYSET_HasCodeImpl(nKeyCode, KEYSET_SHORTCUT + i)) {
            pShortcut = &PLAYER_ShortcutBar[PLAYER_nShortcutIndex + i];
        }
    }
    if (pShortcut == NULL && CONTROLLAYOUT_FindExtraKey(nKeyCode) >= 0) { /* PORT: of the other page */
        pShortcut = &PLAYER_ShortcutBar[(PLAYER_nShortcutIndex + 6 + CONTROLLAYOUT_FindExtraKey(nKeyCode)) %
                                        CHAR_SHORTCUT_COUNT];
    }
    if (pShortcut == NULL) {
        return 0;
    }
    if (pShortcut->nType == CHAR_SHORTCUT_NONE) {
        return 1;
    }
    switch (SHORTCUT_GetState(pChar, pShortcut)) {
    case SHORTCUT_READY:
        break;
    case SHORTCUT_NO_WEAPON:
        nSymbol = 0x84;
        goto message;
    case SHORTCUT_NO_TARGET:
        nSymbol = 0x85;
        goto message;
    case SHORTCUT_NO_MANA:
        nSymbol = 0x83;
        goto message;
    default:
        if (pShortcut->nType == CHAR_SHORTCUT_ITEM && pShortcut->u.nCount != 0) {
            TRIAL_RefusePotion(); /* PORT */
        }
        return 1;
    }

    if (pShortcut->nType == CHAR_SHORTCUT_ITEM) {
        ITEM *pItem = INVEN_FindItem(pShortcut->nID);

        if (pItem == NULL ||
            (pShortcut->nID != ITEM_ID_HP_POTION && tutorialdraw && tutorialpotion && tutorialstate == 6) ||
            !CHAR_UseItemEx(pChar, pItem, 0)) {
            return 1;
        }
        if (tutorialstate == 6 && pShortcut->nID == ITEM_ID_HP_POTION) { /* that was the lesson */
            tutorialstate = Tutorialgetstate();
            tutorialpotion = 0;
            t_hpsaveinfo = 1;
            tutorialhpotioncheck = 0;
        }
        PLAYER_UpdateShortcut(pShortcut->nID);
        return 1;
    }
    if (pShortcut->nType != CHAR_SHORTCUT_ACT || (tutorialdraw && tutorialpotion && tutorialstate == 6) ||
        (pChar->nStateMask & 0x11c) != 0 || (pChar->nFlags & CHAR_FLAG_SKILL) != 0) {
        return 1;
    }
    if (pChar->nStateMask & CHARSTATE_BIT(17)) {
        return 0;
    }
    if (CHAR_StartActionEx(pChar, pShortcut->u.pAct, 1) && tutorialstate == 5) {
        tutorialstate = Tutorialgetstate(); /* PORT: offline, 2 if it was not done */
    }
    return 1;

message:
    INSTANTMSGSYSTEM_Add(0, MEMORYTEXT_GetText(SYMBOLBASE_GET(nSymbol)->nText), 0, 0, 0, 30, 0, NULL);
    return 1;
}

/* ---- springs and boxes (monsters that do not fight) --------------------------------------- */

/* 0x001a32b4 size 112 : the MONDATABASE row of a spring for a map of that level */
int CHAR_MakeSpring(int nLevel)
{
    static const int aSpring[] = { 145, 146, 147, 148, 149 }; /* 0xb39b4 */
    int nMax;

    if (nLevel < 1) {
        nMax = -1;
    } else if (nLevel < 80) {
        nMax = nLevel / 20;
    } else {
        nMax = 4;
    }
    /* PORT: the original may read the int before the table when nLevel is 0 */
    return aSpring[MATH_Max(MATH_GetRandom(0, nMax), 0)];
}

/* 0x001a3324 size 1060 : a surprise from DROPEVTBASE; the spring is empty then */
void CHAR_DrinkSpring(CHAR *pChar, CHAR *pSpring)
{
    int nRoll;
    int nSum = 0;
    int nRow;
    const DROPEVTBASE_Record *pEvent = NULL;
    int bDone = 1;

    if (pChar == NULL || pSpring == NULL) {
        return;
    }
    nRoll = MATH_GetRandom(0, 9999);
    for (nRow = 0; nRow < DROPEVTBASE_nRecordCount; nRow++) {
        pEvent = DROPEVTBASE_GET(nRow);
        if (pEvent->nType == pSpring->nType && pEvent->nID == pSpring->nID) {
            nSum += pEvent->nRate;
            if (nRoll < nSum) {
                break;
            }
        }
    }
    switch (nRow < DROPEVTBASE_nRecordCount ? pEvent->nEffect : -1) {
    case 0:
        PARTY_AddHPMPAsRate(pEvent->nValue, pEvent->nValue, 0xbf);
        break;
    case 1:
        PARTY_AddHPAsRate(pEvent->nValue, 0xbf);
        break;
    case 2:
        PARTY_AddMPAsRate(pEvent->nValue, 0xbf);
        break;
    case 3: {
        ITEM *pItem = ITEMSYSTEM_CreatePerfectItem(pEvent->nValue);
        char szName[256];
        char *szText;

        if (pItem == NULL) {
            break;
        }
        ITEM_GetName(pItem, szName); /* PORT: before the item is merged into a stack */
        if (!INVEN_SaveItem(pItem)) {
            MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
            break;
        }
        szText = MEM_Malloc(0x80);
        if (szText != NULL) {
            CS_knlSprintk(szText, char_GetTextData(0x15), szName);
            INSTANTMSGSYSTEM_Add(0, szText, 0, 0, 0, 30, 2, NULL);
        }
        break;
    }
    case 4:
        CHAR_CreateBuff(pChar, pChar, pEvent->nValue, 1);
        break;
    case 5:
        break;
    case 6: {
        CHAR *pMonster = CHARSYSTEM_Produce(CHAR_TYPE_MONSTER, pEvent->nValue);
        int nX;
        int nY;

        if (pMonster == NULL) {
            break;
        }
        if (!CHAR_FindCharacterLocation(pChar, pSpring, pChar->nDirection, 32, 48, &nX, &nY)) {
            nX = pChar->nX;
            nY = pChar->nY;
        }
        CHAR_SetLevel(pMonster, MAPINFOBASE_GET(MAP_nID)->nLevel);
        pMonster->nX = (int16_t)nX;
        pMonster->nY = (int16_t)nY;
        CHAR_SetSituation(pMonster, CHAR_STATE_FADE_IN);
        break;
    }
    case 7:
        char_AddSkillPoint(pChar, pEvent->nValue);
        break;
    default:
        bDone = 0;
        break;
    }
    if (bDone) {
        INSTANTMSGSYSTEM_Add(0, MEMORYTEXT_GetText(pEvent->nText), 0, 0, 0, 30, 1, NULL);
        SOUNDSYSTEM_Play(0x1b);
    } else {
        INSTANTMSGSYSTEM_Add(2, char_GetTextData(4), 0, 0, 0, 15, 0, pChar);
        SOUNDSYSTEM_Play(0x1c);
    }
    pSpring->nID = SPRING_ID_EMPTY;
    CHAR_MakeDisplayInfo(pSpring);
}

/* 0x001a3748 size 48 */
void CHAR_OpenTreasureBox(CHAR *pChar, CHAR *pBox)
{
    (void)pChar;
    if (!TRIAL_OpenChest(pBox)) /* PORT */
        CHARSYSTEM_DropItem(pBox);
    if (pBox != NULL) {
        CHAR_SetSituation(pBox, CHAR_STATE_FADE_OUT);
    }
}
