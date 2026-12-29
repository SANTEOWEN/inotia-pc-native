/* storyway.c - see storyway.h. */
#include "game/event/storyway.h"

#include <stddef.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/char/teleport.h"
#include "game/core/map.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/event/event.h"
#include "game/sys/math.h"

/* TELEPORT_GetVisited has a bit for each */
enum {
    AT_BERKEL    = 1 << 0,
    AT_OASIS     = 1 << 1,
    AT_KAMURAN   = 1 << 2,
    AT_DWARVES   = 1 << 3,
    AT_PENDRIK   = 1 << 4,
    AT_STEEL_ORC = 1 << 5,
    AT_DEPONIN   = 1 << 6,
    AT_RINOEN    = 1 << 7,
    AT_SNOW_FEY  = 1 << 8,
    AT_MIST      = 1 << 9
};

#define EVENT_PIT 148 /* they fall from Smugglers Secret Entrance 2 to the Land of Exile */

/* In the order of the story: the events that take the party to another part of the world, the cell where
 * it comes to (or the first one behind it where the game can be saved), and the villages from which one can
 * walk there. test_story.c finds the parts that are missing here. The memory layers after the end are not:
 * somebody in Berkel Capital takes the party there again and again. */
static const struct {
    int16_t    nEvent;
    uint16_t   nVillages;
    STORYPLACE place;
} s_aPart[] = {
    {49, 0, {28, 32, 37, DIR_UP}},                                 /* Arnen Castle */
    {19, AT_OASIS | AT_KAMURAN | AT_DWARVES, {42, 9, 7, DIR_RIGHT}}, /* Hakan Desert */
    {89, AT_STEEL_ORC, {123, 25, 10, DIR_DOWN}},                   /* Secret Sanctum */
    {125, AT_PENDRIK, {85, 10, 9, DIR_DOWN}},                      /* Border Gateway */
    {EVENT_PIT, 0, {100, 7, 24, DIR_DOWN}},                        /* Land of Exile */
    {156, AT_BERKEL, {37, 37, 21, DIR_LEFT}},                      /* back in Berkel Capital */
    {219, AT_DEPONIN | AT_RINOEN, {221, 16, 14, DIR_DOWN}},        /* Piolren Meadows */
    {198, 0, {172, 26, 37, DIR_UP}},                               /* Eternal World */
    {203, AT_DEPONIN | AT_RINOEN, {176, 24, 39, DIR_UP}},          /* Eldorn Forest */
    {337, AT_SNOW_FEY, {228, 28, 30, DIR_UP}},                     /* Snow Fey Village */
    {316, AT_MIST, {277, 31, 33, DIR_UP}},                         /* Eternal Snowy Forest */
    {391, 0, {348, 12, 12, DIR_DOWN}},                             /* Final Seal's Center */
    {402, 0, {345, 12, 12, DIR_DOWN}},                             /* Elven Sanctuary */
    {362, 0, {278, 9, 28, DIR_UP}},                                /* Lonely Plains */
    {372, 0, {356, 34, 32, DIR_UP}},                               /* Phantom Forest */
    {412, 0, {358, 10, 33, DIR_UP}},                               /* Sellen Meadows */
    {445, AT_BERKEL, {37, 37, 21, DIR_LEFT}},                      /* the end, in Berkel Capital */
};
#define PART_COUNT ((int)(sizeof s_aPart / sizeof s_aPart[0]))

/* The last one that has begun, -1: none */
static int storyway_FindPart(void)
{
    for (int i = PART_COUNT - 1; i >= 0; i--) {
        if (EVTSYSTEM_GetEventState(s_aPart[i].nEvent)) {
            return i;
        }
    }
    return -1;
}

const STORYPLACE *STORYWAY_Get(unsigned nVisited)
{
    const int nPart = storyway_FindPart();

    return nPart < 0 || (s_aPart[nPart].nVillages & nVisited) ? NULL : &s_aPart[nPart].place;
}

/* ---- the pits -------------------------------------------------------------------------- */

#define PIT_MAP      98  /* Smugglers Secret Entrance 2 */
#define PIT_NPC      308 /* NPCINFOBASE; only EVENT_PIT has it */
#define PASSABLE_NPC 0x80

static const uint8_t s_aPit[][2] = {{4, 31}, {10, 31}}; /* where the event opens them */

/* The original's are only seen in the event and nobody walks into them */
void STORYWAY_Create(void)
{
    if (NPCINFOBASE_nRecordCount > PIT_NPC) {
        ((NPCINFOBASE_Record *)(void *)(NPCINFOBASE_pData + PIT_NPC * NPCINFOBASE_nRecordSize))->nFlags |=
            PASSABLE_NPC;
    }
}

void STORYWAY_OnMapLoad(void)
{
    const int nPart = storyway_FindPart();

    if (MAP_nID != PIT_MAP || nPart < 0 || s_aPart[nPart].nEvent != EVENT_PIT) {
        return;
    }
    for (size_t i = 0; i < sizeof s_aPit / sizeof s_aPit[0]; i++) {
        const STORYPLACE *pBelow = &s_aPart[nPart].place;
        CHAR *pPit = CHARSYSTEM_Produce(CHAR_TYPE_NPC, PIT_NPC);
        MAPLINK *pLink = &MAPSYSTEM_pLink[MAPSYSTEM_nLinkCount];

        if (pPit != NULL) {
            pPit->nX = (int16_t)(s_aPit[i][0] * 16 + 8);
            pPit->nY = (int16_t)(s_aPit[i][1] * 16 + 8);
        }
        if (MAPSYSTEM_nLinkCount >= MAP_MAX_LINKS) {
            continue;
        }
        pLink->nX = s_aPit[i][0];
        pLink->nY = s_aPit[i][1];
        pLink->nTargetX = pBelow->nCX;
        pLink->nTargetY = pBelow->nCY;
        pLink->nTarget = (uint16_t)(MAPLINK_ANY_DIRECTION << 13 | pBelow->nDirection << 10 | pBelow->nMapID);
        MAPSYSTEM_nLinkCount++;
        MAP_nBaseInfo[pLink->nY][pLink->nX] |= MAP_INFO_LINK;
    }
    MAP_MakeMapLinkArea();
}

/* ---- walls ---------------------------------------------------------------------------- */

static int storyway_IsWalled(const CHAR *pChar)
{
    return pChar != NULL && pChar->nState != CHAR_STATE_FREE && pChar->nX >= 0 && pChar->nY >= 0 &&
           MAP_IsBlocking(pChar->nX >> 4, pChar->nY >> 4);
}

/* 0: there is none */
static int storyway_FindFreeCell(int nCX, int nCY, int *pnCX, int *pnCY)
{
    int nBest = 0;

    for (int y = 1; y < MAP_nH - 1; y++) {
        for (int x = 1; x < MAP_nW - 1; x++) {
            const int nDistance = MATH_Abs(x - nCX) + MATH_Abs(y - nCY);

            if (!MAP_IsBlocking(x, y) && (nBest == 0 || nDistance < nBest) &&
                (!MAP_IsBlocking(x - 1, y) || !MAP_IsBlocking(x + 1, y) || !MAP_IsBlocking(x, y - 1) ||
                 !MAP_IsBlocking(x, y + 1))) {
                nBest = nDistance;
                *pnCX = x;
                *pnCY = y;
            }
        }
    }
    return nBest > 0;
}

void STORYWAY_LeaveWalls(void)
{
    const CHAR *pPlayer = PLAYER_pActivePlayer;
    int nCX = 0, nCY = 0;

    if (!storyway_IsWalled(pPlayer) || !storyway_FindFreeCell(pPlayer->nX >> 4, pPlayer->nY >> 4, &nCX, &nCY)) {
        return;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (storyway_IsWalled(pChar)) {
            pChar->nX = (int16_t)(nCX * 16 + 8);
            pChar->nY = (int16_t)(nCY * 16 + 8);
        }
    }
    MAP_SetFocus(pPlayer->nX, pPlayer->nY);
}
