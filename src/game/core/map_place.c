/* map_place.c - MAP: what a map puts on itself when it is loaded (chests,
 * springs, the legendary sword), areas that start events, and how the map
 * lies on the screen. */
#include "game/core/map.h"

#include <stddef.h>

#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/core_extern.h"
#include "game/core/save.h"
#include "game/data/tables.h"
#include "game/draw/map_draw.h"
#include "game/draw/weather.h"
#include "game/monster/gensystem.h"
#include "game/monster/monster_extern.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/state/state.h"
#include "game/sys/math.h"

uint8_t  MAP_nNPCItemLocationXList[MAP_NPCITEM_COUNT];
uint8_t  MAP_nNPCItemLocationYList[MAP_NPCITEM_COUNT];
int16_t  MAP_nNPCItemLocationIDList[MAP_NPCITEM_COUNT];
uint8_t  MAP_nLegendSwordLocationXList[MAP_LEGENDSWORD_COUNT];
uint8_t  MAP_nLegendSwordLocationYList[MAP_LEGENDSWORD_COUNT];
uint16_t MAP_nSkillEffect = MAP_SKILLEFFECT_NONE;

/* NPCINFOBASE rows (names invented) */
enum {
    NPC_ITEM_6       = 6,
    NPC_CHEST_A      = 0x24,
    NPC_CHEST_B      = 0x25,
    NPC_SPRING       = 0x26, /* becomes one of NPC_SPRING_FIRST... */
    NPC_LEGEND_SWORD = 0x27,
    NPC_SPRING_FIRST = 0x91,
    NPC_SPRING_LAST  = 0x95,
    NPC_ITEM_D4      = 0xd4
};

/* ---- things that stand on a map -------------------------------------------------- */

/* 0x001c119c size 52 */
int MAP_AddLocationEx(int nCX, int nCY, int nID, uint8_t *pnCount, uint8_t *pXList, uint8_t *pYList,
                      int16_t *pIDList, unsigned nMax)
{
    if (*pnCount == nMax) {
        return 0;
    }
    pXList[*pnCount] = (uint8_t)nCX;
    pYList[*pnCount] = (uint8_t)nCY;
    if (pIDList != NULL) {
        pIDList[*pnCount] = (int16_t)nID;
    }
    (*pnCount)++;
    return 1;
}

static void map_AddNPCItem(int nID, int nCX, int nCY)
{
    MAP_AddLocationEx(nCX, nCY, nID, &MAP_nNPCItemLocationCount, MAP_nNPCItemLocationXList,
                      MAP_nNPCItemLocationYList, MAP_nNPCItemLocationIDList, MAP_NPCITEM_COUNT);
}

/* 0x001c11d0 size 776 */
int MAP_AddNPCItemLocation(int nMapID, int nID, int nCX, int nCY)
{
    if (MAP_IsNoSave(nMapID)) {
        return 0;
    }
    switch (nID) {
    case NPC_ITEM_6:
        if (MATH_GetRandom(1, 99) < 5) {
            map_AddNPCItem(nID, nCX, nCY);
        }
        return 1;
    case NPC_CHEST_A:
        if (MATH_GetRandom(1, 99) < 30) {
            map_AddNPCItem(nID, nCX, nCY);
        }
        return 1;
    case NPC_CHEST_B:
        if (MATH_GetRandom(1, 99) < 30) {
            map_AddNPCItem(MATH_GetRandom(1, 99) < 60 ? NPC_CHEST_A : NPC_CHEST_B, nCX, nCY);
        }
        return 1;
    case NPC_SPRING: /* PORT: level 1 without a player */
        map_AddNPCItem(CHAR_MakeSpring(PLAYER_pMainPlayer != NULL ? PLAYER_pMainPlayer->nLevel : 1), nCX,
                       nCY);
        return 1;
    case NPC_LEGEND_SWORD:
        MAP_AddLocationEx(nCX, nCY, 0, &MAP_nLegendSwordLocationCount, MAP_nLegendSwordLocationXList,
                          MAP_nLegendSwordLocationYList, NULL, MAP_LEGENDSWORD_COUNT);
        return 1;
    case NPC_ITEM_D4:
        if (MATH_GetRandom(1, 99) < 100) { /* always */
            map_AddNPCItem(nID, nCX, nCY);
        }
        return 1;
    default:
        return 0;
    }
}

/* Makes somebody of the map's level in a cell (inlined, name invented) */
static int map_ProduceInCell(int nType, int nID, int nCX, int nCY)
{
    CHAR *pChar = CHARSYSTEM_Produce(nType, nID);

    if (pChar == NULL) {
        return 0;
    }
    pChar->nX = (int16_t)(nCX << 4 | 8);
    pChar->nY = (int16_t)(nCY << 4 | 8);
    pChar->nLevel = MAPINFOBASE_GET(MAP_nID)->nLevel;
    return 1;
}

/* 0x001c1700 size 180 : in one of the places */
int MAP_ProduceLegendSword(void)
{
    const int nPlace = MATH_GetRandom(0, MAP_nLegendSwordLocationCount - 1);

    return map_ProduceInCell(CHAR_TYPE_NPC, NPC_LEGEND_SWORD, MAP_nLegendSwordLocationXList[nPlace],
                             MAP_nLegendSwordLocationYList[nPlace]);
}

static int map_IsNPCItem(int nID)
{
    return nID == NPC_ITEM_6 || (nID >= NPC_CHEST_A && nID <= NPC_SPRING) ||
           (nID >= NPC_SPRING_FIRST && nID <= NPC_SPRING_LAST) || nID == NPC_ITEM_D4;
}

/* 0x001c152c size 468 */
int MAP_ProduceNPCItem(void)
{
    for (int i = 0; i < MAP_nNPCItemLocationCount; i++) {
        if (map_IsNPCItem(MAP_nNPCItemLocationIDList[i])) {
            map_ProduceInCell(CHAR_TYPE_NPC, MAP_nNPCItemLocationIDList[i], MAP_nNPCItemLocationXList[i],
                              MAP_nNPCItemLocationYList[i]);
        }
    }
    if (MAP_nLegendSwordLocationCount != 0 && MATH_GetRandom(1, 99) < 10) {
        MAP_ProduceLegendSword();
    }
    return 1;
}

/* 0x001c17b4 size 292 : the ordinary monster of that place does not come back */
int MAP_ProduceInGenLocation(int nType, int nID)
{
    GENSLOT *pSlot;

    if (GENSYSTEM_nCount < 1) {
        return 0;
    }
    pSlot = GENSYSTEM_GetSlot(MATH_GetRandom(0, GENSYSTEM_nCount - 1));
    if (pSlot == NULL || /* PORT: check */
        (pSlot->nFlags & GENSLOT_FLAG_TYPE) != GENSLOT_TYPE_MONSTER ||
        MONDATABASE_GET(pSlot->nID)->nFlags != 0) {
        return 0;
    }
    pSlot->nFlags &= (uint8_t)~GENSLOT_FLAG_USED;
    return map_ProduceInCell(nType, nID, pSlot->nX, pSlot->nY);
}

/* 0x001c3ee0 size 288 : clouds everywhere; nothing calls it, the map files say
 * where they are */
void MAP_LoadWeather(void)
{
    const int nGap = 150;

    if (MAP_nW * 16 <= -nGap || MAP_nH * 16 <= -nGap) {
        return;
    }
    for (int x = 0; x <= MAP_nW * 16 / nGap; x++) {
        for (int y = 0; y <= MAP_nH * 16 / nGap; y++) {
            if (MATH_GetRandom(1, 99) >= 30) {
                const int nID = MATH_GetRandom(0, WEATHERSYSTEM_KINDS - 1);
                const int nX = MATH_GetRandom(x * nGap + 40, x * nGap + 110);
                const int nY = MATH_GetRandom(y * nGap + 40, y * nGap + 110);

                WEATHERSYSTEM_Add(nID, nX, nY);
            }
        }
    }
}

/* ---- cells and events ------------------------------------------------------------- */

/* 0x001c4a08 size 88 */
int MAP_IsAdjacentPoint(int x1, int y1, int x2, int y2)
{
    if (x1 == x2) {
        return y2 + 1 == y1 || y2 - 1 == y1;
    }
    return y1 == y2 && (x2 + 1 == x1 || x2 - 1 == x1);
}

/* 0x001c5844 size 140 */
int MAP_FindMapLinkAsOutMap(int nMapID, int *pnX, int *pnY)
{
    int nCount = 0;
    int nX = 0;
    int nY = 0;

    for (int i = 0; i < MAPSYSTEM_nLinkCount; i++) {
        const MAPLINK *pLink = &MAPSYSTEM_pLink[i];

        if (MAPLINK_GetMapID(pLink) == nMapID) {
            nCount++;
            nX += pLink->nX * 16 + 8;
            nY += pLink->nY * 16 + 8;
        }
    }
    if (nCount == 0) {
        return 0;
    }
    *pnX = nX / nCount;
    *pnY = nY / nCount;
    return 1;
}

/* 0x001c59f8 size 296 */
void MAP_SetEventAreaOff(int nBX, int nBY, int nEX, int nEY)
{
    for (int nCY = nBY; nCY <= nEY; nCY++) {
        for (int nCX = nBX; nCX <= nEX; nCX++) {
            MAP_nBaseInfo[nCY][nCX] &= (uint8_t)~MAP_INFO_EVENT;
        }
    }
}

/* 0x001c6ff8 size 92 */
int MAP_AddEventID(int nEvent, int nBX, int nBY, int nEX, int nEY)
{
    MAPEVENT *pEvent;

    if (MAP_nEventCount >= MAP_EVENT_COUNT) {
        return -1;
    }
    pEvent = &MAP_sEventList[MAP_nEventCount++];
    pEvent->nEvent = nEvent;
    pEvent->area.nX1 = nBX;
    pEvent->area.nY1 = nBY;
    pEvent->area.nX2 = nEX;
    pEvent->area.nY2 = nEY;
    return MAP_nEventCount;
}

/* 0x001c7054 size 192 */
int MAP_GetEventID(int nCX, int nCY, int nWhen)
{
    for (int i = 0; i < MAP_nEventCount; i++) {
        const MAPEVENT *pEvent = &MAP_sEventList[i];

        if (Rect_IncludePointAbsolute(&pEvent->area, nCX, nCY) && EVTSYSTEM_GetEventState(pEvent->nEvent) == 0 &&
            EVTSYSTEM_CheckCondition(pEvent->nEvent, nWhen)) {
            return pEvent->nEvent;
        }
    }
    return -1;
}

/* ---- a flash over the ground --------------------------------------------------------- */

static const int s_anSkillEffectAlpha[] = { 10, 20, 30, 40, 60, 40, 30, 20, 10 }; /* 0xb3c1c */
#define SKILLEFFECT_FRAMES (sizeof s_anSkillEffectAlpha / sizeof s_anSkillEffectAlpha[0])

/* 0x001c1084 size 40 */
void MAP_ProcessSkillEffect(void)
{
    if (MAP_nSkillEffect != MAP_SKILLEFFECT_NONE) {
        MAP_nSkillEffect =
            (uint16_t)(MAP_nSkillEffect < SKILLEFFECT_FRAMES - 1 ? MAP_nSkillEffect + 1 : MAP_SKILLEFFECT_NONE);
    }
}

/* 0x001c10ac size 44 */
int MAP_GetSkillEffectAlpha(void)
{
    return MAP_nSkillEffect < SKILLEFFECT_FRAMES ? s_anSkillEffectAlpha[MAP_nSkillEffect] : -1;
}

/* 0x001c10d8 size 116 */
void MAP_ApplySkillEffect(void)
{
    if (MAP_nSkillEffect < SKILLEFFECT_FRAMES) {
        GRP_AddAlpha(s_anSkillEffectAlpha[MAP_nSkillEffect]);
        GRP_nColor = (uint64_t)COLOR_nValue[1];
        GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
        GRP_RemoveFilter();
    }
}

/* ---- the map on the screen ------------------------------------------------------------ */

/* 0x001c44c8 size 44 */
int MAP_GetValidFocusX(int nX)
{
    return nX < MAP_nFocusBX ? MAP_nFocusBX : nX > MAP_nFocusEX ? MAP_nFocusEX : nX;
}

/* 0x001c44f4 size 44 */
int MAP_GetValidFocusY(int nY)
{
    return nY < MAP_nFocusBY ? MAP_nFocusBY : nY > MAP_nFocusEY ? MAP_nFocusEY : nY;
}

/* 0x001c4750 size 284 : a map smaller than the screen lies in the middle */
void MAP_SetInformation(void)
{
    const int nPixelW = MAP_nW * 16;
    const int nPixelH = MAP_nH * 16;

    MAP_nFocusBX = GRP_nDisplayW >> 1;
    MAP_bDisplayWOver = nPixelW > GRP_nDisplayW;
    if (MAP_bDisplayWOver) {
        MAP_nFocusEX = nPixelW - MAP_nFocusBX;
    } else {
        MAP_nDisplayBX = (GRP_nDisplayW - nPixelW) >> 1;
        MAP_nDisplayBTX = 0;
        MAP_nDisplayETX = MAP_nW - 1;
        MAP_nFocusEX = MAP_nFocusBX;
    }
    MAP_nFocusBY = MAP_nDisplayH >> 1;
    MAP_bDisplayHOver = nPixelH > MAP_nDisplayH;
    if (MAP_bDisplayHOver) {
        MAP_nFocusEY = nPixelH - MAP_nFocusBY;
    } else {
        MAP_nDisplayBY = (MAP_nDisplayH - nPixelH) >> 1;
        MAP_nDisplayBTY = 0;
        MAP_nDisplayETY = MAP_nH - 1;
        MAP_nFocusEY = MAP_nFocusBY;
    }
}

/* 0x001c486c size 268 */
void MAP_SetDisplayInformation(void)
{
    if (MAP_bDisplayWOver) {
        const int nLeft = MAP_nFocusX - (GRP_nDisplayW >> 1);

        MAP_nDisplayBTX = nLeft >> 4;
        MAP_nDisplayETX = MATH_Min((nLeft + GRP_nDisplayW - 1) >> 4, MAP_nW - 1);
        MAP_nDisplayBX = -(nLeft & 15);
    }
    if (MAP_bDisplayHOver) {
        const int nTop = MAP_nFocusY - (MAP_nDisplayH >> 1);

        MAP_nDisplayBTY = nTop >> 4;
        MAP_nDisplayETY = MATH_Min((nTop + MAP_nDisplayH - 1) >> 4, MAP_nH - 1);
        MAP_nDisplayBY = -(nTop & 15);
    }
}

/* PORT, name invented: the part of the map that is seen at once. It has the shape
 * of the screen, and it is no wider than the map, so that a small map fills the
 * screen too instead of lying between black bars. */
#define VIEW_MIN_HEIGHT 128
static int s_nViewW, s_nViewH; /* what the map's information was made for */

static void map_GetViewSize(int *pnW, int *pnH)
{
    const int nPixelW = MAP_nW * 16;
    int       nFullW, nFullH;

    SGL_GetWorldFullSize(&nFullW, &nFullH);
    *pnW = nFullW;
    *pnH = nFullH;
    if (STATE_nState != STATE_GAME || nPixelW <= 0 || nPixelW >= nFullW)
        return;
    *pnW = nPixelW;
    *pnH = nPixelW * nFullH / nFullW;
    if (*pnH < VIEW_MIN_HEIGHT) {
        *pnW = nFullW * VIEW_MIN_HEIGHT / nFullH;
        *pnH = VIEW_MIN_HEIGHT;
    }
}

/* PORT, name invented: before the map is drawn; does nothing while the size stays */
void MAP_FitDisplay(void)
{
    int nW, nH;

    map_GetViewSize(&nW, &nH);
    if (GRP_nDisplayW == nW && GRP_nDisplayH == nH && s_nViewW == nW && s_nViewH == nH)
        return;
    GRP_SetScreenSize(nW, nH);
    s_nViewW = GRP_nDisplayW;
    s_nViewH = GRP_nDisplayH;
    MAP_ReapplyDisplaySize();
}

/* 0x001c41f0 size 728 */
void MAP_ReapplyDisplaySize(void)
{
    MAP_nDisplayH = GRP_nDisplayH;
    MAP_SetInformation(); /* inlined in the original, like the next two and the last */
    MAP_nFocusX = MAP_GetValidFocusX(MAP_nFocusX);
    MAP_nFocusY = MAP_GetValidFocusY(MAP_nFocusY);
    if (MAP_nW > 0 && GAMESTATE_nState != GAMESTATE_EVENT && !MAP_bFocusMove && PLAYER_pActivePlayer != NULL &&
        PLAYER_pActivePlayer->nState != CHAR_STATE_FREE) {
        MAP_SetFocus(PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY);
    }
    MAP_nScrollDX = 0;
    MAP_nScrollDY = 0;
    MAP_SetDisplayInformation();
    MAP_nPaintType = MAP_PAINT_ALL;
}
