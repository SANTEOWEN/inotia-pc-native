/* fairy.c - see fairy.h. */
#include "game/char/fairy.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/fairyart.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/hud/instantmsg.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/sys/achievements.h"
#include "game/sys/math.h"

#define BONUS_PERCENT  5  /* damage, experience and money */
#define BONUS_DROP     50 /* per mille, a twentieth too */
#define RESTORE_PERCENT 2 /* of the most, every RESTORE_TIME frames */
#define RESTORE_TIME   75 /* five seconds */

/* Map pixels, seen from the feet of the hero */
#define SIDE_X      20
#define SIDE_Y      40

#define SWAY        3
#define FOLLOW_PART 6   /* of the way in one frame */
#define FLY_MOST    12  /* pixels in one frame, more than the hero has moved */
#define TOO_FAR     220 /* when the hero is suddenly so far away, it is there too */

#define FETCH_SPEED 12
#define FETCH_MIN   3  /* frames for one thing */
#define FETCH_MAX   20
#define FETCH_COUNT 8

/* Game frames for each picture and place that is seen, as the characters have it: about 8 in a second. The
 * game has 16, and with all of them it flies much smoother than anything else moves. */
#define FRAME_TIME 2

typedef struct FETCH {
    int nX, nY;
    int nFrames;
} FETCH;

static const FAIRYINFO s_aInfo[FAIRY_COUNT] = {
    [FAIRY_BLUE] = {"Blue Fairy", "2% MP every 5 seconds", "Luna in Berkel Capital"},
    [FAIRY_GREEN] = {"Green Fairy", "Items drop 5% more often", "Defeat 2,000 monsters"},
    [FAIRY_GOLD] = {"Gold Fairy", "5% more gold", "Sold by merchandise dealers"},
    [FAIRY_PINK] = {"Pink Fairy", "2% HP every 5 seconds", "Finish the main story"},
    [FAIRY_VIOLET] = {"Violet Fairy", "5% more EXP", "Unlock 15 achievements"},
    [FAIRY_RED] = {"Red Fairy", "5% more party damage", "Defeat bosses in Master Mode"},
};

static uint8_t s_nOwned; /* a bit for each */
static int8_t  s_nActive = FAIRY_NONE;
static uint8_t s_bNoLoot;
static uint8_t s_nPotion = FAIRY_POTION_AUTO; /* item */

/* Where it is; not saved */
static double      s_dX, s_dY;
static int         s_nSeenX, s_nSeenY; /* from the hero, for FRAME_TIME frames */
static int         s_nMapID = -1;
static const CHAR *s_pHero; /* whom it is with, and where that one was in the last frame */
static int         s_nHeroX, s_nHeroY;
static int      s_nSide = -1; /* of the hero: -1 left, 1 right */
static unsigned s_nTime;
static FETCH    s_aFetch[FETCH_COUNT];
static int      s_nFetches;
static int      s_nFetchFrame; /* of the first one */
static double   s_dFromX, s_dFromY;

const FAIRYINFO *FAIRY_GetInfo(int nFairy)
{
    return &s_aInfo[nFairy];
}

/* ---- who is there -------------------------------------------------------------------------- */

void FAIRY_Initialize(void)
{
    s_nOwned = 0;
    s_nActive = FAIRY_NONE;
    s_bNoLoot = 0;
    s_nPotion = FAIRY_POTION_AUTO;
    s_nMapID = -1;
    s_nFetches = 0;
}

int FAIRY_Has(int nFairy)
{
    return nFairy >= 0 && nFairy < FAIRY_COUNT && (s_nOwned >> nFairy & 1);
}

int FAIRY_GetCount(void)
{
    int nCount = 0;

    for (int i = 0; i < FAIRY_COUNT; i++) {
        nCount += FAIRY_Has(i);
    }
    return nCount;
}

int FAIRY_GetActive(void)
{
    return s_nActive;
}

void FAIRY_SetActive(int nFairy)
{
    s_nActive = (int8_t)(FAIRY_Has(nFairy) ? nFairy : FAIRY_NONE);
}

/* ---- what they do --------------------------------------------------------------------------- */

int FAIRY_IsLooting(void)
{
    return !s_bNoLoot;
}

void FAIRY_SetLooting(int bOn)
{
    s_bNoLoot = !bOn;
}

/* The row of a potion that gives life, -1 for all else */
static int fairy_FindPotion(int nItemID)
{
    const int nRow = ITEMSYSTEM_FindInRecover(nItemID);

    return nRow >= 0 && (ITEMRECOVERBASE_GET(nRow)->nType & ITEMRECOVER_HP) ? nRow : -1;
}

int FAIRY_GetPotion(void)
{
    return s_nPotion;
}

void FAIRY_SetPotion(int nItemID)
{
    s_nPotion = (uint8_t)(nItemID > 0 && nItemID <= UINT8_MAX && fairy_FindPotion(nItemID) >= 0 ? nItemID
                                                                                                : FAIRY_POTION_AUTO);
}

int FAIRY_GetNextPotion(int nStep)
{
    int nRow = s_nPotion == FAIRY_POTION_AUTO ? (nStep > 0 ? -1 : ITEMRECOVERBASE_nRecordCount)
                                              : fairy_FindPotion(s_nPotion);

    for (nRow += nStep; nRow >= 0 && nRow < ITEMRECOVERBASE_nRecordCount; nRow += nStep) {
        if (ITEMRECOVERBASE_GET(nRow)->nType & ITEMRECOVER_HP) {
            return ITEMRECOVERBASE_GET(nRow)->nItemID;
        }
    }
    return FAIRY_POTION_AUTO;
}

/* Without a message */
static int fairy_Add(int nFairy)
{
    if (nFairy < 0 || nFairy >= FAIRY_COUNT || FAIRY_Has(nFairy)) {
        return 0;
    }
    s_nOwned |= (uint8_t)(1 << nFairy);
    if (s_nOwned == 1 << nFairy) {
        s_nActive = (int8_t)nFairy;
    }
    return 1;
}

static void fairy_ShowMessage(const char *szText)
{
    INSTANTMSGSYSTEM_Add(INSTANTMSG_NOTICE, szText, 0, 0, 0, 60, UTIL_TEXT_COPY, NULL);
}

static void fairy_ShowNew(int nFairy)
{
    char szText[64];

    snprintf(szText, sizeof szText, "The %s joins you!", s_aInfo[nFairy].szName);
    fairy_ShowMessage(szText);
}

int FAIRY_Give(int nFairy)
{
    if (!fairy_Add(nFairy)) {
        return 0;
    }
    fairy_ShowNew(nFairy);
    return 1;
}

int FAIRY_GetProgress(int nFairy, int *pnGoal)
{
    int nGoal = 1;
    int nValue = 0;

    switch (nFairy) {
    case FAIRY_GREEN:
        nGoal = FAIRY_KILLS;
        nValue = (int)MATH_Min(ACHIEVEMENTS_GetCount(ACHIEVEMENTCOUNT_KILL), FAIRY_KILLS);
        break;
    case FAIRY_PINK:
        nValue = ACHIEVEMENTS_IsUnlocked(ACHIEVEMENT_ENDING);
        break;
    case FAIRY_VIOLET:
        nGoal = FAIRY_ACHIEVEMENTS;
        nValue = MATH_Min(ACHIEVEMENTS_GetUnlockedCount(), FAIRY_ACHIEVEMENTS);
        break;
    case FAIRY_RED:
        nGoal = FAIRY_RED_BOSSES;
        nValue = (int)MATH_Min(ACHIEVEMENTS_GetCount(ACHIEVEMENTCOUNT_MASTER_BOSS), FAIRY_RED_BOSSES);
        break;
    default: /* only given */
        break;
    }
    *pnGoal = nGoal;
    return FAIRY_Has(nFairy) ? nGoal : nValue;
}

void FAIRY_Check(void)
{
    char szText[64];
    int nCount = 0;
    int nLast = FAIRY_NONE;

    for (int i = 0; i < FAIRY_COUNT; i++) {
        int nGoal;

        if (FAIRY_GetProgress(i, &nGoal) >= nGoal && fairy_Add(i)) {
            nCount++;
            nLast = i;
        }
    }
    if (nCount == 1) {
        fairy_ShowNew(nLast);
    } else if (nCount > 1) {
        snprintf(szText, sizeof szText, "%d fairies join you!", nCount);
        fairy_ShowMessage(szText);
    }
}

/* The luck counts for all heroes, as the kills do: nothing is lost without a save */
void FAIRY_OnKill(const CHAR *pDead)
{
    if (!FAIRY_Has(FAIRY_RED) && MASTERMODE_IsOn() && MASTERMODE_IsBoss(pDead) &&
        MATH_GetRandom(1, 100) <= FAIRY_RED_CHANCE) {
        ACHIEVEMENTS_RaiseCount(ACHIEVEMENTCOUNT_MASTER_BOSS, FAIRY_RED_BOSSES);
    }
    FAIRY_Check();
}

/* ---- the bonuses --------------------------------------------------------------------------- */

/* What is less than one is there by chance, or small numbers would never get more */
static int fairy_AddPercent(int nValue)
{
    const int64_t nMore = (int64_t)nValue * BONUS_PERCENT;

    return nValue <= 0 ? nValue : nValue + (int)(nMore / 100) + (MATH_GetRandom(0, 99) < (int)(nMore % 100));
}

int FAIRY_GetDamage(CHAR *pChar, const CHAR *pTarget, int nDamage)
{
    if (s_nActive != FAIRY_RED || pChar == NULL || CHAR_GetPartyIndex(pChar) < 0 || CHAR_GetPartyIndex(pTarget) >= 0) {
        return nDamage;
    }
    return fairy_AddPercent(nDamage);
}

int FAIRY_GetExperience(int nExperience)
{
    return s_nActive == FAIRY_VIOLET ? fairy_AddPercent(nExperience) : nExperience;
}

int FAIRY_GetMoney(int nMoney)
{
    return s_nActive == FAIRY_GOLD ? fairy_AddPercent(nMoney) : nMoney;
}

int FAIRY_GetItemChance(void)
{
    return s_nActive == FAIRY_GREEN ? BONUS_DROP : 0;
}

static int fairy_GetShare(int nMax)
{
    return MATH_Max(1, nMax * RESTORE_PERCENT / 100);
}

static void fairy_Restore(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar == NULL || pChar->nState != CHAR_STATE_NORMAL || pChar->nLife <= 0) {
            continue;
        }
        if (s_nActive == FAIRY_PINK) {
            CHAR_AddLife(pChar, fairy_GetShare(CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP)));
        } else if (s_nActive == FAIRY_BLUE) {
            CHAR_AddMana(pChar, fairy_GetShare(CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP)));
        }
    }
}

/* ---- on the map ---------------------------------------------------------------------------- */

/* The own hero, also while a mercenary is played; the one who is played when the hero has fallen */
static const CHAR *fairy_GetHero(void)
{
    const CHAR *pMain = PLAYER_pMainPlayer;

    if (pMain == NULL || pMain->nState == CHAR_STATE_FREE || pMain->nState == CHAR_STATE_DYING ||
        pMain->nState == CHAR_STATE_DEAD) {
        return PLAYER_pActivePlayer;
    }
    return pMain;
}

/* Beside the head, behind the back when the hero looks to a side */
static void fairy_GetPlace(const CHAR *pHero, double *pdX, double *pdY)
{
    if (pHero->nDirection == DIR_LEFT) {
        s_nSide = 1;
    } else if (pHero->nDirection == DIR_RIGHT) {
        s_nSide = -1;
    }
    *pdX = pHero->nX + s_nSide * SIDE_X + sin(s_nTime * 0.09) * SWAY;
    *pdY = pHero->nY - SIDE_Y + sin(s_nTime * 0.21) * SWAY;
}

/* A part of the way, but not faster than one can see: it is never suddenly somewhere else */
static void fairy_Follow(double dX, double dY, double dHeroMoved)
{
    const double dDistance = hypot(dX - s_dX, dY - s_dY);
    double dPart = 1.0 / FOLLOW_PART;

    if (dDistance * dPart > dHeroMoved + FLY_MOST) {
        dPart = (dHeroMoved + FLY_MOST) / dDistance;
    }
    s_dX += (dX - s_dX) * dPart;
    s_dY += (dY - s_dY) * dPart;
}

static void fairy_Fly(const CHAR *pHero)
{
    const int bSameHero = pHero == s_pHero;
    const double dHeroMoved = bSameHero ? hypot(pHero->nX - s_nHeroX, pHero->nY - s_nHeroY) : 0;
    int bSeen = !bSameHero || s_nTime % FRAME_TIME == 0;
    double dX, dY;

    fairy_GetPlace(pHero, &dX, &dY);
    if (s_nMapID != MAP_nID || dHeroMoved > TOO_FAR) {
        s_nMapID = MAP_nID;
        s_nFetches = 0;
        s_dX = dX;
        s_dY = dY;
        bSeen = 1;
    } else if (s_nFetches > 0) {
        const FETCH *pFetch = &s_aFetch[0];

        s_nFetchFrame++;
        s_dX = s_dFromX + (pFetch->nX - s_dFromX) * s_nFetchFrame / pFetch->nFrames;
        s_dY = s_dFromY + (pFetch->nY - s_dFromY) * s_nFetchFrame / pFetch->nFrames;
        if (s_nFetchFrame >= pFetch->nFrames) {
            s_nFetchFrame = 0;
            s_dFromX = s_dX;
            s_dFromY = s_dY;
            memmove(&s_aFetch[0], &s_aFetch[1], (size_t)--s_nFetches * sizeof s_aFetch[0]);
        }
    } else {
        fairy_Follow(dX, dY, dHeroMoved);
    }
    if (bSeen) { /* from the hero, or it would tremble while the map moves */
        s_nSeenX = (int)lround(s_dX) - pHero->nX;
        s_nSeenY = (int)lround(s_dY) - pHero->nY;
    }
    s_pHero = pHero;
    s_nHeroX = pHero->nX;
    s_nHeroY = pHero->nY;
}

void FAIRY_Process(void)
{
    const CHAR *pHero = fairy_GetHero();

    if (s_nActive == FAIRY_NONE || pHero == NULL) {
        s_nMapID = -1;
        return;
    }
    s_nTime++;
    fairy_Fly(pHero);
    if (s_nTime % RESTORE_TIME == 0) {
        fairy_Restore();
    }
}

int FAIRY_GetPosition(int *pnX, int *pnY)
{
    *pnX = s_nHeroX + s_nSeenX;
    *pnY = s_nHeroY + s_nSeenY;
    return s_nActive != FAIRY_NONE && s_nMapID == MAP_nID;
}

int FAIRY_Fetch(int nX, int nY)
{
    double dX = s_dX, dY = s_dY;
    int nTotal = -s_nFetchFrame;
    FETCH *pFetch;

    if (s_nActive == FAIRY_NONE || s_nMapID != MAP_nID) {
        return 0;
    }
    if (s_nFetches == 0) {
        s_dFromX = s_dX;
        s_dFromY = s_dY;
        s_nFetchFrame = nTotal = 0;
    }
    for (int i = 0; i < s_nFetches; i++) {
        nTotal += s_aFetch[i].nFrames;
        dX = s_aFetch[i].nX;
        dY = s_aFetch[i].nY;
    }
    if (s_nFetches == FETCH_COUNT) {
        return nTotal; /* with the last one */
    }
    pFetch = &s_aFetch[s_nFetches++];
    pFetch->nX = nX;
    pFetch->nY = nY;
    pFetch->nFrames = (int)hypot(nX - dX, nY - dY) / FETCH_SPEED;
    pFetch->nFrames = MATH_Max(FETCH_MIN, MATH_Min(pFetch->nFrames, FETCH_MAX));
    return nTotal + pFetch->nFrames;
}

static int fairy_Mix(int nUnder, int nOver, int nAlpha)
{
    return nUnder + (nOver - nUnder) * nAlpha / 255;
}

/* Into the picture of the map, which has 565 */
static void fairy_DrawPicture(const FAIRYPICTURE *pPicture, int nLeft, int nTop, int bMirror)
{
    for (int y = MATH_Max(0, GRP_nClipBY - nTop); y < FAIRYART_SIZE && nTop + y <= GRP_nClipEY; y++) {
        uint16_t *pLine = (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (nTop + y));

        for (int x = MATH_Max(0, GRP_nClipBX - nLeft); x < FAIRYART_SIZE && nLeft + x <= GRP_nClipEX; x++) {
            const uint8_t *pOver = (*pPicture)[y][bMirror ? FAIRYART_SIZE - 1 - x : x];
            const unsigned nUnder = pLine[nLeft + x];

            if (pOver[3] != 0) {
                pLine[nLeft + x] = (uint16_t)(fairy_Mix((int)(nUnder >> 11), pOver[0] >> 3, pOver[3]) << 11 |
                                              fairy_Mix((int)(nUnder >> 5 & 63), pOver[1] >> 2, pOver[3]) << 5 |
                                              fairy_Mix((int)(nUnder & 31), pOver[2] >> 3, pOver[3]));
            }
        }
    }
}

/* The long wing points away from the hero */
void FAIRY_Draw(void)
{
    int nX, nY;

    if (!FAIRY_GetPosition(&nX, &nY) || GRP_nBPP != 2) {
        return;
    }
    fairy_DrawPicture(FAIRYART_Get(s_nActive, (int)(s_nTime / FRAME_TIME % FAIRYART_FRAMES)),
                      GRP_nDisplayBX + MAP_SCREEN_X(nX) - FAIRYART_MID_X,
                      GRP_nDisplayBY + MAP_SCREEN_Y(nY) - FAIRYART_MID_Y, s_nSeenX < 0);
}

/* ---- in the save file ------------------------------------------------------------------------ */

#define SAVE_VERSION 1
#define SAVE_SIZE    4 /* after the header */
#define SAVE_SIZE_OLD 2 /* before 1.29: without what they do */

int FAIRY_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, FAIRY_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    MEM_WriteUint8_S(&q, s_nOwned);
    MEM_WriteUint8_S(&q, (uint8_t)(s_nActive + 1));
    MEM_WriteUint8_S(&q, s_bNoLoot);
    MEM_WriteUint8_S(&q, s_nPotion);
    return (int)(q - p);
}

void FAIRY_Load(const uint8_t *pBlock)
{
    FAIRY_Initialize();
    if (pBlock == NULL || pBlock[3] < SAVE_SIZE_OLD) {
        return;
    }
    s_nOwned = pBlock[4] & ((1 << FAIRY_COUNT) - 1);
    FAIRY_SetActive(pBlock[5] - 1);
    if (pBlock[3] >= SAVE_SIZE) {
        FAIRY_SetLooting(!pBlock[6]);
        FAIRY_SetPotion(pBlock[7]);
    }
}
