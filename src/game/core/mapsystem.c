/* MAPSYSTEM_*: the memory around the current map, and moving the party to
 * another one. */
#include <stddef.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/autosave.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/draw/mapfeature.h"
#include "game/draw/mappalette.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/sgl/grp.h"

#define QUESTLINK_SIZE 0x30 /* MAPSYSTEM_pQuestLink; entries not decoded yet */

MAPLINK *MAPSYSTEM_pLink;       /* MAP_MAX_LINKS entries */
uint8_t  MAPSYSTEM_nLinkCount;
uint8_t *MAPSYSTEM_pQuestLink;
uint8_t  MAPSYSTEM_nQuestLinkCount;
uint8_t *MAPSYSTEM_pSaveNotice; /* a bit for each map */
uint8_t  MAP_nBaseEffect;

MAPPREVLINK MAPPREVLINK_Info;

/* 0x1c4000 size 496: no map */
void MAP_Initialize(void)
{
    MAP_nID = -1;
    MAP_nPaintType = MAP_PAINT_NONE;
    MAP_nW = 0;
    MAP_nH = 0;
    MAP_nDisplayBX = 0;
    MAP_nDisplayBY = 0;
    MAP_nDisplayBTX = 0;
    MAP_nDisplayBTY = 0;
    MAP_nDisplayETX = 0;
    MAP_nDisplayETY = 0;
    MAP_bDisplayWOver = 0;
    MAP_bDisplayHOver = 0;
    MAP_nScrollDX = 0;
    MAP_nScrollDY = 0;
    MAP_nNPCItemLocationCount = 0;
    MAP_nLegendSwordLocationCount = 0;
    WEATHERSYSTEM_Initialize();
    MAP_nShakeType = 0;
    MAP_nShakeFrame = 0;
    if (PLAYER_pActivePlayer != NULL)
        MAP_SetFocus(PLAYER_pActivePlayer->nX, PLAYER_pActivePlayer->nY);
    memset(MAP_nBaseTile, 0, sizeof MAP_nBaseTile);
    MAP_nEventCount = 0;
    memset(MAP_sEventList, 0, sizeof MAP_sEventList);
    MAP_InitializeLayerTile(); /* inlined in the original */
    MAP_nDisplayH = GRP_nDisplayH;
}

/* 0x1c114c size 28 */
void MAP_SetEffect(int nEffect)
{
    MAP_nBaseEffect = (uint8_t)nEffect;
    MAP_nPaintType = MAP_PAINT_ALL;
}

/* 0x1c62bc size 684 */
void MAPSYSTEM_Create(void)
{
    MAP_Initialize(); /* inlined in the original */
    MAP_pTileSprite = NULL;
    MAP_nTileCount = 0;
    MAP_nBaseEffect = 0;
    MAPSYSTEM_pLink = MEM_Malloc(MAP_MAX_LINKS * sizeof *MAPSYSTEM_pLink);
    MAPSYSTEM_nLinkCount = 0;
    MAPSYSTEM_pQuestLink = MEM_Malloc(QUESTLINK_SIZE);
    MAPSYSTEM_nQuestLinkCount = 0;
    MAPITEMSYSTEM_Create();
    WEATHERSYSTEM_Create();
    MAPSYSTEM_pSaveNotice = MEM_Malloc((size_t)MAPSYSTEM_GetSaveNoticeSize());
    MAPSYSTEM_InitializeSaveNotice();
    MAPPALETTE_CreateGroup();
    MAPPALETTE_Initialize();
}

/* 0x1c6568 size 132 */
void MAPSYSTEM_Destroy(void)
{
    MAPPALETTE_DestroyGroup();
    if (MAPSYSTEM_pSaveNotice != NULL)
        MEM_Free(MAPSYSTEM_pSaveNotice);
    MAPSYSTEM_pSaveNotice = NULL;
    WEATHERSYSTEM_Destroy();
    MAPITEMSYSTEM_Destroy();
    if (MAPSYSTEM_pQuestLink != NULL)
        MEM_Free(MAPSYSTEM_pQuestLink);
    MAPSYSTEM_pQuestLink = NULL;
    MAPSYSTEM_nQuestLinkCount = 0;
    if (MAPSYSTEM_pLink != NULL)
        MEM_Free(MAPSYSTEM_pLink);
    MAPSYSTEM_pLink = NULL;
    MAPSYSTEM_nLinkCount = 0;
}

/* 0x1c6ddc size 24: in bytes */
int MAPSYSTEM_GetSaveNoticeSize(void)
{
    return (MAPINFOBASE_nRecordCount + 7) >> 3;
}

/* 0x1c6df4 size 48 */
void MAPSYSTEM_InitializeSaveNotice(void)
{
    if (MAPSYSTEM_pSaveNotice != NULL)
        memset(MAPSYSTEM_pSaveNotice, 0, (size_t)MAPSYSTEM_GetSaveNoticeSize());
}

/* 0x1c6eac size 168 */
int MAPSYSTEM_IsSaveNotice(int nMapID)
{
    if (nMapID < 0 || nMapID >= MAPINFOBASE_nRecordCount)
        return 0;
    if (MAPINFOBASE_GET(nMapID)->nFlags & 0x20)
        return 1;
    return MAPSYSTEM_pSaveNotice[nMapID >> 3] >> (nMapID & 7) & 1;
}

/* 0x1c6f54 size 84 */
void MAPSYSTEM_SetSaveNoticeOn(int nMapID)
{
    if (nMapID >= 0 && nMapID < MAPINFOBASE_nRecordCount)
        MAPSYSTEM_pSaveNotice[nMapID >> 3] |= (uint8_t)(1 << (nMapID & 7));
}

/* 0x1c5614 size 368: the bodies of dead members lie on the map where they fell */
void MAP_LoadDeadMercenary(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_DEAD && pChar->nMercenarySlot >= 0 &&
            MERCENARYSYSTEM_pSlotList[pChar->nMercenarySlot].nMapID == MAP_nID && !INVEN_HaveDeadMercenary())
            MAPITEMSYSTEM_AddDeadMercenary();
    }
}

/* Puts a character at the way in (part of the next function, name invented) */
static void MAPSYSTEM_PlaceCharacter(CHAR *pChar, int nX, int nY, int nDirection)
{
    pChar->nX = (int16_t)(nX << 4 | 8);
    pChar->nY = (int16_t)(nY << 4 | 8);
    CHAR_SetDirection(pChar, nDirection);
    CHAR_StopCombat(pChar);
}

/* 0x1c65f4 size 648: nX and nY are cells. Within the same map the monsters only
 * stop what they do. */
void MAPSYSTEM_ChangeMap(int nMapID, int nX, int nY, int nDirection)
{
    CHAR *pPlayer = PLAYER_pActivePlayer;
    int i;

    if (pPlayer != NULL) {
        const int nBack = (pPlayer->nDirection + 2) % 4;
        int nPrevX = pPlayer->nX >> 4, nPrevY = pPlayer->nY >> 4;

        UTIL_GetCoordFromDirection(nPrevX, nPrevY, nBack, 2, &nPrevX, &nPrevY);
        MAPPREVLINK_Info.nMapID = (int16_t)MAP_nID;
        MAPPREVLINK_Info.nX = (int16_t)nPrevX;
        MAPPREVLINK_Info.nY = (int16_t)nPrevY;
        MAPPREVLINK_Info.nDirection = (int16_t)nBack;
    }
    if (MAP_nID == nMapID) {
        for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
            CHAR *pChar = &CHARSYSTEM_pPool[i];

            if (pChar->nState != CHAR_STATE_FREE && pChar != pPlayer && pChar->nType == CHAR_TYPE_MONSTER)
                CHAR_SetActionID(pChar, 0, pChar);
        }
    } else {
        GAME_ChangeMap();
        MAP_Load(nMapID, 1);
        AUTOSAVE_Request(); /* PORT */
    }
    HATESYSTEM_Initialize();
    if (pPlayer != NULL) /* PORT: check */
        MAPSYSTEM_PlaceCharacter(pPlayer, nX, nY, nDirection);
    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && pChar != pPlayer)
            MAPSYSTEM_PlaceCharacter(pChar, nX, nY, nDirection);
    }
    if (pPlayer != NULL)
        MAP_SetFocus(pPlayer->nX, pPlayer->nY);
    CHARSYSTEM_ResetInfoState();
    GOBJSYSTEM_RemoveAll();
    ACTTRANSSYSTEM_RemoveAll();
    EFFECTSYSTEM_RemoveAll();
    INSTANTEFFECT_RemoveAll();
    CHARSYSTEM_LoadResourceAll();
    CHARSYSTEM_UpdateTownAll();
    CHARSYSTEM_InitializeMap();
    MAPITEMPICKUPMSG_Create();
}
