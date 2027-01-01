/* autoassist.c - see autoassist.h. */
#include "game/char/autoassist.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "game/char/char.h"
#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/event/trial.h"
#include "game/event/tutorial.h"
#include "game/hud/instantmsg.h"
#include "game/item/item.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/checktime.h"
#include "game/sys/memorytext.h"
#include "game/ui/popup.h"

#define LOOT_RANGE   64 /* pixels, four cells to every side; walking over things has 12 */
#define LOOT_TIME    10 /* frames that a thing can be seen before it is taken */
#define EMPTY_TIME   450 /* frames until it says again that there is no potion, half a minute */
#define GEM_LIFE     90 /* percent: a health gem of the trial gives 10 */
#define GEM_MANA     80 /* percent: a mana gem gives 20 */

/* Somebody in the party has less mana than a gem fills up */
static int autoassist_NeedsMana(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL &&
            (int64_t)pChar->nMana * 100 <= (int64_t)CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP) * GEM_MANA) {
            return 1;
        }
    }
    return 0;
}

/* How much life the one who misses most does, among those below nPercent; 0: nobody is */
static int autoassist_GetMissingLife(int nPercent)
{
    int nMissing = 0;

    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);
        int nMax;

        if (pChar == NULL || pChar->nState != CHAR_STATE_NORMAL || pChar->nLife <= 0) {
            continue;
        }
        nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        if ((int64_t)pChar->nLife * 100 < (int64_t)nMax * nPercent && nMax - pChar->nLife > nMissing) {
            nMissing = nMax - pChar->nLife;
        }
    }
    return nMissing;
}

static void autoassist_ShowNoPotion(int nItemID)
{
    static int64_t s_nTold = INT64_MIN;
    const int64_t nNow = (int64_t)g_nGlobalCoolTimeCount;
    char szText[128];

    if (s_nTold <= nNow && nNow < s_nTold + EMPTY_TIME) {
        return;
    }
    s_nTold = nNow;
    snprintf(szText, sizeof szText, "Your fairy has no %s left!",
             MEMORYTEXT_GetText(ITEMDATABASE_GET(nItemID)->nNameText));
    INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, szText, 0, 0, 0, 60, UTIL_TEXT_COPY, NULL);
}

static void autoassist_DrinkPotion(CHAR *pHero)
{
    ITEM *pPotion;
    int nMissing, nItemID;

    if (g_nGlobalCoolTimeCount <= CHECKTIME_nPotionTick || tutorialstate == TUTORIAL_POTION || TRIAL_IsOn()) {
        return;
    }
    nMissing = autoassist_GetMissingLife(AUTOASSIST_POTION_PERCENT);
    if (nMissing == 0) {
        return;
    }
    if (FAIRY_GetPotion() == FAIRY_POTION_AUTO) {
        pPotion = CHAR_FindHealingPotion(pHero, nMissing);
    } else if ((pPotion = INVEN_FindItem(FAIRY_GetPotion())) == NULL) {
        autoassist_ShowNoPotion(FAIRY_GetPotion());
    }
    if (pPotion == NULL) {
        return;
    }
    nItemID = ITEM_GetID(pPotion); /* the last one is gone afterwards */
    if (CHAR_UseItemEx(pHero, pPotion, 0)) {
        PLAYER_UpdateShortcut(nItemID);
    }
}

void AUTOASSIST_Process(void)
{
    CHAR *pHero = PLAYER_pActivePlayer;

    if (FAIRY_GetActive() == FAIRY_NONE || GAMESTATE_nState != GAMESTATE_PLAY || POPUPSTATE_Exist() || pHero == NULL ||
        pHero->nState != CHAR_STATE_NORMAL || pHero->nLife <= 0) {
        return;
    }
    autoassist_DrinkPotion(pHero);
    if (FAIRY_IsLooting() && MAPITEMSYSTEM_nCount > 0) {
        CHAR_PickItemAuto(pHero, LOOT_RANGE, LOOT_TIME, autoassist_NeedsMana(), autoassist_GetMissingLife(GEM_LIFE) > 0);
    }
}
