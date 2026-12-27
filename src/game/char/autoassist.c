/* autoassist.c - see autoassist.h. */
#include "game/char/autoassist.h"

#include <stddef.h>
#include <stdint.h>

#include "game/char/char.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/data/tables.h"
#include "game/event/tutorial.h"
#include "game/item/item.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/checktime.h"
#include "game/ui/popup.h"

#define LOOT_RANGE   64 /* pixels, four cells to every side; walking over things has 12 */
#define LOOT_TIME    10 /* frames that a thing can be seen before it is taken */
#define GEM_MANA     80 /* percent: a mana gem gives 20 */
#define POTION_SHIFT 2  /* of APPENV_PLAY_AUTO_POTION */

int AUTOASSIST_IsLootOn(void)
{
    return !(g_sEnv.bAutoSave & APPENV_PLAY_NO_AUTO_LOOT);
}

void AUTOASSIST_SetLoot(int bOn)
{
    g_sEnv.bAutoSave = (uint8_t)((g_sEnv.bAutoSave & ~APPENV_PLAY_NO_AUTO_LOOT) | (bOn ? 0 : APPENV_PLAY_NO_AUTO_LOOT));
}

int AUTOASSIST_GetPotion(void)
{
    return (g_sEnv.bAutoSave & APPENV_PLAY_AUTO_POTION) >> POTION_SHIFT;
}

void AUTOASSIST_StepPotion(int nStep)
{
    const int nPotion = (AUTOASSIST_GetPotion() + nStep + AUTOASSIST_POTION_COUNT) % AUTOASSIST_POTION_COUNT;

    g_sEnv.bAutoSave = (uint8_t)((g_sEnv.bAutoSave & ~APPENV_PLAY_AUTO_POTION) | nPotion << POTION_SHIFT);
}

const char *AUTOASSIST_GetPotionText(void)
{
    static const char *const aText[AUTOASSIST_POTION_COUNT] = {"Off", "30%", "50%", "70%"};

    return aText[AUTOASSIST_GetPotion()];
}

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

static void autoassist_DrinkPotion(CHAR *pHero)
{
    static const uint8_t aPercent[AUTOASSIST_POTION_COUNT] = {0, 30, 50, 70};
    const int nPercent = aPercent[AUTOASSIST_GetPotion()];
    ITEM *pPotion;
    int nMissing, nItemID;

    if (nPercent == 0 || g_nGlobalCoolTimeCount <= CHECKTIME_nPotionTick || tutorialstate == TUTORIAL_POTION) {
        return;
    }
    nMissing = autoassist_GetMissingLife(nPercent);
    if (nMissing == 0) {
        return;
    }
    pPotion = CHAR_FindHealingPotion(pHero, nMissing);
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

    if (GAMESTATE_nState != GAMESTATE_PLAY || POPUPSTATE_Exist() || pHero == NULL ||
        pHero->nState != CHAR_STATE_NORMAL || pHero->nLife <= 0) {
        return;
    }
    autoassist_DrinkPotion(pHero);
    if (AUTOASSIST_IsLootOn() && MAPITEMSYSTEM_nCount > 0) {
        CHAR_PickItemAuto(pHero, LOOT_RANGE, LOOT_TIME, autoassist_NeedsMana());
    }
}
