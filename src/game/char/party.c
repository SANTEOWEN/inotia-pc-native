/* party.c - PARTY: the up to three characters that travel together. */
#include "game/char/player.h"

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/draw/map_draw.h"
#include "game/draw/spr_draw.h"
#include "game/sgl/grp.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"

CHAR   *PARTY_pChar[PARTY_MAX];
uint8_t PARTY_nSize;
int8_t  PARTY_nMenuIndex;
int16_t PARTY_nWipeoutX;
int16_t PARTY_nWipeoutY;

/* ---- members ------------------------------------------------------------------------- */

/* 0x001d3a54 size 36 */
void PARTY_Initialize(void)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        PARTY_pChar[i] = NULL;
    }
    PARTY_nSize = 0;
}

/* 0x001d3a78 size 32 */
CHAR *PARTY_GetMember(int nIndex)
{
    return nIndex >= 0 && nIndex < PARTY_MAX ? PARTY_pChar[nIndex] : NULL;
}

/* 0x001d3a98 size 96 */
int PARTY_GetSize(void)
{
    int i;

    if (PARTY_nSize == 0) {
        for (i = 0; i < PARTY_MAX; i++) {
            if (PARTY_pChar[i] != NULL) {
                PARTY_nSize++;
            }
        }
    }
    return PARTY_nSize;
}

/* 0x001d3af8 size 52 */
int PARTY_SetMember(int nIndex, CHAR *pChar)
{
    if (nIndex < 0 || nIndex >= PARTY_MAX) {
        return 0;
    }
    pChar->nTeam = CHAR_TEAM_PARTY;
    PARTY_pChar[nIndex] = pChar;
    PARTY_nSize = 0;
    return 1;
}

/* 0x001d3b2c size 276 : a free place only */
int PARTY_AddMember(int nIndex, CHAR *pChar)
{
    MERCENARYSLOT *pSlot;

    if (pChar == NULL || PARTY_GetMember(nIndex) != NULL) {
        return 0;
    }
    if (pChar->nMercenarySlot == -1 && !MERCENARYSYSTEM_AddCharacter(pChar)) {
        return 0;
    }
    pSlot = &MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot];
    if (PLAYER_pMainPlayer == pChar || CHAR_IsSpecialNPC(pChar)) {
        pSlot->nFlags |= MERCENARYSLOT_FLAG_2;
    } else {
        pSlot->nFlags &= (uint8_t)~MERCENARYSLOT_FLAG_2;
    }
    if (!PARTY_SetMember(nIndex, pChar)) {
        return 0;
    }
    CHARSYSTEM_ResetAttributeAsParty();
    return 1;
}

/* 0x001d3c40 size 296 */
int PARTY_Include(CHAR *pChar)
{
    int i;

    if (pChar == NULL || CHAR_GetPartyIndex(pChar) != -1) {
        return 0;
    }
    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] == NULL) {
            return PARTY_AddMember(i, pChar);
        }
    }
    return 0;
}

/* 0x001d3d68 size 744 : without bForce, somebody able to go on must stay */
int PARTY_Exclude(CHAR *pChar, int bForce)
{
    int nIndex;
    int i;

    if (pChar == NULL) {
        return 0;
    }
    if (!bForce) {
        int nSize = PARTY_GetSize();

        for (i = 0; i < nSize; i++) {
            if (PARTY_pChar[i] != NULL && PARTY_pChar[i] != pChar && PARTY_pChar[i]->nState == CHAR_STATE_NORMAL) {
                break;
            }
        }
        if (i >= nSize) {
            return 0;
        }
    }
    if (PARTY_FindMember(pChar, &nIndex) == NULL) {
        return 0;
    }
    if (pChar->nType == CHAR_TYPE_NPC) {
        pChar->nTeam = CHAR_TEAM_NEUTRAL;
    }
    if (CHAR_IsSpecialNPC(pChar)) {
        MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot].nFlags &= (uint8_t)~MERCENARYSLOT_USED;
        pChar->nMercenarySlot = -1;
    }
    PARTY_pChar[nIndex] = NULL;
    PARTY_nSize = 0;
    if (PLAYER_pActivePlayer == pChar && !PARTY_SetActivePlayer((nIndex + 1) % PARTY_MAX)) {
        PARTY_SetActivePlayer((nIndex + 2) % PARTY_MAX);
    }
    CHARSYSTEM_ResetAttributeAsParty();
    return 1;
}

/* 0x001d40a8 size 332 : a character of the story; sends a mercenary away if
 * the party is full */
int PARTY_IncludeEvent(CHAR *pChar)
{
    int i;

    if (pChar == NULL || CHAR_GetPartyIndex(pChar) != -1 || !CHAR_IsSpecialNPC(pChar)) {
        return 0;
    }
    CHAR_SetSituation(pChar, CHAR_STATE_EVENT);
    if (PARTY_Include(pChar)) {
        return 1;
    }
    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pMember = PARTY_pChar[i];

        if (pMember != NULL && (pMember == PLAYER_pMainPlayer || CHAR_IsSpecialNPC(pMember))) {
            continue;
        }
        if (PARTY_Exclude(pMember, 1)) {
            return PARTY_AddMember(i, pChar);
        }
    }
    return 0;
}

/* 0x001d41f4 size 8 */
int PARTY_ExcludeEvent(CHAR *pChar)
{
    return PARTY_Exclude(pChar, 1);
}

/* 0x001d4888 size 60 */
void PARTY_Swap(int nIndex1, int nIndex2)
{
    CHAR *pChar;

    if (nIndex1 >= 0 && nIndex1 < PARTY_MAX && nIndex2 >= 0 && nIndex2 < PARTY_MAX) {
        pChar = PARTY_pChar[nIndex1];
        PARTY_pChar[nIndex1] = PARTY_pChar[nIndex2];
        PARTY_pChar[nIndex2] = pChar;
    }
}

/* 0x001d4c04 size 140 */
CHAR *PARTY_FindMember(const CHAR *pChar, int *pnIndex)
{
    int nIndex;

    if (pChar == NULL) {
        return NULL;
    }
    nIndex = CHAR_GetPartyIndex(pChar);
    if (nIndex == -1) {
        return NULL;
    }
    if (pnIndex != NULL) {
        *pnIndex = nIndex;
    }
    return PARTY_pChar[nIndex];
}

/* 0x001d4f80 size 136 */
int PARTY_GetIndexAsMercenarySlot(int nSlot)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState == CHAR_STATE_NORMAL &&
            PARTY_pChar[i]->nMercenarySlot == nSlot) {
            return i;
        }
    }
    return -1;
}

/* 0x001d48c4 size 8 */
int PARTY_IsVisible(void)
{
    return 0;
}

/* ---- the steered member ------------------------------------------------------------------ */

/* 0x001d4050 size 88 */
int PARTY_SetActivePlayer(int nIndex)
{
    CHAR *pChar = PARTY_GetMember(nIndex);

    return CHAR_CanBeActive(pChar) && PLAYER_SetActivePlayer(pChar);
}

/* nStep 1 forward, 2 backward; bAnyway: also one that cannot act now (name
 * invented) */
static int party_StepActivePlayer(int nStep, int bAnyway)
{
    int nIndex = 0; /* not initialised in the original */
    int i;

    PARTY_FindMember(PLAYER_pActivePlayer, &nIndex);
    for (i = 1; i <= PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[(nIndex + i * nStep) % PARTY_MAX];

        if (pChar == NULL || pChar == PLAYER_pActivePlayer) {
            continue;
        }
        if (bAnyway ? (pChar->nState == CHAR_STATE_NORMAL || pChar->nState >= CHAR_STATE_FADE_IN) && pChar->nLife > 0
                    : CHAR_CanBeActive(pChar)) {
            if (PLAYER_SetActivePlayer(pChar)) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x001d4a98 size 364 */
int PARTY_SetPrevActivePlayer(void)
{
    return party_StepActivePlayer(2, 0);
}

/* 0x001d4c90 size 368 */
int PARTY_SetNextActivePlayer(void)
{
    return party_StepActivePlayer(1, 0);
}

/* 0x001d4e00 size 384 */
int PARTY_SetNextActivePlayerAnyway(void)
{
    return party_StepActivePlayer(1, 1);
}

/* 0x001d5008 size 204 : the "follow me" button */
void PARTY_Follow(void)
{
    int i;

    SOUNDSYSTEM_Play(0x13);
    PLAYER_InitializeHate();
    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[i];

        if (pChar != NULL && pChar != PLAYER_pActivePlayer && pChar->nState == CHAR_STATE_NORMAL &&
            pChar->nTeam == CHAR_TEAM_PARTY) {
            CHAR_Follow(pChar, PLAYER_pActivePlayer);
        }
    }
}

/* 0x001d53b4 size 356 : two steps back, and those near it as well */
void PARTY_MoveBack(void)
{
    CHAR *pChar = PLAYER_pActivePlayer;
    int nX;
    int nY;
    int i;

    if (pChar == NULL) {
        return;
    }
    UTIL_GetCoordFromDirection(pChar->nX >> 3, pChar->nY >> 3, CHAR_TurnDirection(pChar->nDirection, 2), 2, &nX,
                               &nY);
    pChar->nX = (int16_t)(nX * 8);
    pChar->nY = (int16_t)(nY * 8);
    CHAR_SetActionID(pChar, ACT_STAND, NULL);
    MAP_SetFocus(nX * 8, nY * 8);
    for (i = 0; i < PARTY_GetSize(); i++) {
        CHAR *pOther = PARTY_pChar[i];

        if (pOther != NULL && pOther != pChar && pOther->nState == CHAR_STATE_NORMAL &&
            CHAR_GetDistance(pChar, pOther) < 4) {
            pOther->nX = pChar->nX;
            pOther->nY = pChar->nY;
        }
    }
}

/* ---- life, mana and death ------------------------------------------------------------------ */

/* 0x001d41fc size 396 */
void PARTY_AddHPAsRate(int nPercent, int nEffectID)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[i];

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL &&
            pChar->nLife < CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP)) {
            CHAR_AddLife(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP) * nPercent / 100);
            CHAR_AddActEffect(pChar, pChar, nEffectID);
        }
    }
}

/* 0x001d4388 size 396 */
void PARTY_AddMPAsRate(int nPercent, int nEffectID)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[i];

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL &&
            pChar->nMana < CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP)) {
            CHAR_AddMana(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP) * nPercent / 100);
            CHAR_AddActEffect(pChar, pChar, nEffectID);
        }
    }
}

/* Gives everybody life and mana, bRate: percent. 1: somebody needed it. Who is
 * full gets the effect too when somebody before needed it, as in the original
 * (name invented). */
static int party_AddHPMP(int nHP, int nMP, int nEffectID, int bRate)
{
    int bUsed = 0;
    int i;

    if (nHP < 1 && nMP < 1) {
        return 0;
    }
    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[i];
        int nMax;

        if (pChar == NULL || pChar->nState != CHAR_STATE_NORMAL) {
            continue;
        }
        nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
        if (nHP > 0 && pChar->nLife < nMax) {
            CHAR_AddLife(pChar, bRate ? nMax * nHP / 100 : nHP);
            bUsed = 1;
        }
        nMax = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
        if (nMP > 0 && pChar->nMana < nMax) {
            CHAR_AddMana(pChar, bRate ? nMax * nMP / 100 : nMP);
            bUsed = 1;
        }
        if (nEffectID >= 0 && bUsed) {
            CHAR_AddActEffect(pChar, pChar, nEffectID);
        }
    }
    return bUsed;
}

/* 0x001d4514 size 332 */
int PARTY_AddHPMPAsRate(int nHPPercent, int nMPPercent, int nEffectID)
{
    return party_AddHPMP(nHPPercent, nMPPercent, nEffectID, 1);
}

/* 0x001d4660 size 552 */
int PARTY_AddHPMP(int nHP, int nMP, int nEffectID)
{
    return party_AddHPMP(nHP, nMP, nEffectID, 0);
}

/* 0x001d48cc size 88 */
int PARTY_GetDeadCount(void)
{
    int nCount = 0;
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState == CHAR_STATE_DEAD) {
            nCount++;
        }
    }
    return nCount;
}

/* 0x001d584c size 152 */
int PARTY_GetAlivePartySize(void)
{
    return PARTY_GetSize() - PARTY_GetDeadCount();
}

/* 0x001d4924 size 124 */
int PARTY_GetReviveCost(void)
{
    int nLevel = 0;
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState == CHAR_STATE_DEAD) {
            nLevel += PARTY_pChar[i]->nLevel;
        }
    }
    return nLevel != 0 ? nLevel * 2 + 10 : 0;
}

/* 0x001d5290 size 292 */
int PARTY_GetRestCost(void)
{
    int aValue[2];

    aValue[0] = PARTY_GetAlivePartySize();
    aValue[1] = PLAYER_pMainPlayer->nLevel;
    return EXPRESS_Calculate(EXPRESS_REST_COST, aValue, 2);
}

/* 0x001d58e4 size 244 */
void PARTY_ApplyRest(void)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_pChar[i];

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL) {
            CHAR_AddLife(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP));
            CHAR_AddMana(pChar, CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP));
        }
    }
}

/* 0x001d49a0 size 100 */
int PARTY_IsWipeout(void)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState != CHAR_STATE_DEAD &&
            PARTY_pChar[i]->nState != CHAR_STATE_FREE) {
            return 0;
        }
    }
    return 1;
}

/* 0x001d59d8 size 120 */
int PARTY_IsCombatAll(void)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState == CHAR_STATE_NORMAL &&
            !(PARTY_pChar[i]->nFlags & CHAR_FLAG_COMBAT)) {
            return 0;
        }
    }
    return 1;
}

/* 0x001d4a04 size 148 : per mille more drops */
int PARTY_GetItemChance(void)
{
    int nChance = 0;
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL && PARTY_pChar[i]->nState == CHAR_STATE_NORMAL) {
            nChance += CHAR_GetAttr(PARTY_pChar[i], CHAR_ATTR_ITEM_CHANCE);
        }
    }
    return nChance;
}

/* ---- the member shown in the menus ------------------------------------------------------------ */

/* 0x001d50d4 size 140 : nStep 1 or -1; goes round */
void PARTY_SetNextMenuIndex(int nStep)
{
    int nIndex = (uint8_t)PARTY_nMenuIndex;
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        nIndex += nStep;
        nIndex = nIndex < 0 ? PARTY_MAX - 1 : nIndex >= PARTY_MAX ? 0 : nIndex;
        if (PARTY_GetMember(nIndex) != NULL) {
            PARTY_nMenuIndex = (int8_t)nIndex;
            return;
        }
    }
}

/* 0x001d5160 size 96 */
void PARTY_SetDefaultMenuIndex(void)
{
    int nIndex = 0;

    PARTY_FindMember(PLAYER_pActivePlayer, &nIndex);
    PARTY_nMenuIndex = (int8_t)nIndex;
}

/* 0x001d51c0 size 40 */
void PARTY_SetMenuIndex(int nIndex)
{
    if (PARTY_GetMember(nIndex) != NULL) {
        PARTY_nMenuIndex = (int8_t)nIndex;
    }
}

/* 0x001d51e8 size 44 */
CHAR *PARTY_GetMenuCharacter(void)
{
    return PARTY_GetMember((uint8_t)PARTY_nMenuIndex);
}

/* 0x001d5214 size 124 : the keys 1, 2 and 3, nStep pixels apart */
void PARTY_DrawNumber(int x, int y, int nStep)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        SPR_Draw(SNASYS_GetSprite(8, KEYSET_nImage[6 + i]), x + i * nStep, y);
    }
}

/* The dead are pale (name invented). */
static void party_DrawMember(CHAR *pChar, int x, int y)
{
    int bDead = pChar->nState == CHAR_STATE_DEAD;

    if (bDead) {
        GRP_AddColorTone(0, 0);
        GRP_AddAlpha(80);
    }
    CHAR_DrawDefault(pChar, x, y);
    if (bDead) {
        GRP_RemoveColorTone();
        GRP_RemoveFilter();
    }
}

/* 0x001d5518 size 820 */
void PARTY_DrawMember(int nMode, int x, int y)
{
    int i;

    if (nMode == 2) {
        for (i = PARTY_MAX - 1; i >= 0; i--) {
            if (PARTY_pChar[i] != NULL) {
                party_DrawMember(PARTY_pChar[i], x + (i - 2) * 25, y);
            }
        }
        return;
    }
    if (nMode != 0 && nMode != 1) {
        return;
    }
    for (i = 0; i < PARTY_MAX; i++) {
        if (PARTY_pChar[i] != NULL) {
            SPR_Draw(SNASYS_GetSprite(8, PARTY_nMenuIndex == i ? 0xe : 0xf), x + 4 + i * 9, y + 4);
        }
    }
    if (PARTY_GetMenuCharacter() != NULL) {
        party_DrawMember(PARTY_GetMenuCharacter(), x + (nMode == 1 ? 42 : 14), y + (nMode == 1 ? 30 : 47));
    }
}
