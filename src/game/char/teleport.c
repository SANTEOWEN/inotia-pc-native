/* teleport.c - see teleport.h. */
#include "game/char/teleport.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/player.h"
#include "game/char/teleportart.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/res.h"
#include "game/core/snasys.h"
#include "game/core/util.h"
#include "game/data/extratable.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/draw/weather.h"
#include "game/event/storyway.h"
#include "game/hud/hud.h"
#include "game/item/item.h"
#include "game/sgl/grp.h"
#include "game/sgl/image_decode.h"
#include "game/state/state.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/ui.h"
#include "platform/cs/cs.h"

#define ITEM_ID_LIMIT 1024 /* ITEM.nInfo has 10 bits for it */
#define SCROLL_PRICE  1000 /* merchandise dealers ask for half of it */

/* ---- the item ------------------------------------------------------------------------ */

static EXTRATABLE s_ItemTable;
static EXTRATABLE s_DescTable;
static int s_nScrollID = -1;

void TELEPORT_Destroy(void)
{
    EXTRATABLE_RemoveRow(&s_DescTable);
    EXTRATABLE_RemoveRow(&s_ItemTable);
    s_nScrollID = -1;
}

void TELEPORT_Create(void)
{
    ITEMDATABASE_Record *pItem;
    ITEMDESCBASE_Record *pDesc;

    TELEPORT_Destroy();
    if (ITEMDATABASE_nRecordCount <= ITEMID_ENCHANT_WEAPON_FIRST || ITEMDATABASE_nRecordCount >= ITEM_ID_LIMIT) {
        return;
    }
    pItem = EXTRATABLE_ADD(&s_ItemTable, ITEMDATABASE);
    pDesc = EXTRATABLE_ADD(&s_DescTable, ITEMDESCBASE);
    if (pItem == NULL || pDesc == NULL) {
        TELEPORT_Destroy();
        return;
    }
    s_nScrollID = ITEMDATABASE_nRecordCount - 1;
    *pItem = *ITEMDATABASE_GET(ITEMID_ENCHANT_WEAPON_FIRST);
    pItem->nNameText = MEMORYTEXT_TELEPORT_NAME;
    pItem->nFlags = ITEMDATA_STACK;
    pItem->nClassMask = ITEMDATA_NODROP | ITEMDATA_NOSHOP;
    pItem->nPrice = SCROLL_PRICE;
    pDesc->nItemID = (uint16_t)s_nScrollID;
    pDesc->nDescText = MEMORYTEXT_TELEPORT_DESC;
}

int TELEPORT_IsScroll(int nItemID)
{
    return s_nScrollID >= 0 && nItemID == s_nScrollID;
}

int TELEPORT_GetScrollID(void)
{
    return s_nScrollID;
}

/* ---- its picture --------------------------------------------------------------------- */

#define ICON_FILE    "item_001.png"
#define ICON_X       136 /* the weapon scroll there: the third in the third row */
#define ICON_Y       136
#define ICON_SIZE    64
#define SHEET_MARGIN 2   /* of the cells of a sheet */
#define TEXTURE_SIZE 256 /* SGL_grpResume makes all of them this large */

/* The texture takes its pixels from here again after a pause */
static uint8_t s_aPixel[TEXTURE_SIZE][TEXTURE_SIZE][4];
static SGL_Texture *s_pTexture;

/* The red signs turn yellow; the paper has none of these colours and stays */
static void teleport_Tint(uint8_t *pPixel)
{
    static const uint8_t s_aSign[][2][3] = {
        {{110, 59, 0}, {168, 118, 0}},
        {{185, 79, 0}, {232, 176, 0}},
        {{237, 139, 96}, {255, 218, 72}},
    };

    for (size_t i = 0; i < sizeof s_aSign / sizeof s_aSign[0]; i++) {
        if (memcmp(pPixel, s_aSign[i][0], 3) == 0) {
            memcpy(pPixel, s_aSign[i][1], 3);
            return;
        }
    }
}

static int teleport_PaintIcon(void)
{
    DECODE_BITMAP bitmap;
    uint8_t *pFile = NULL;
    int nSize = 0;
    int bDone = 0;

    if (RES_LoadToPool(ICON_FILE, &pFile, &nSize) != 0) {
        return 0;
    }
    DecodePNG(&bitmap, pFile, nSize);
    if (bitmap.hPixels != NULL) {
        if (bitmap.biBitCount == 32 && bitmap.biWidth >= ICON_X + ICON_SIZE && bitmap.biHeight >= ICON_Y + ICON_SIZE) {
            const uint8_t *pPixels = (const uint8_t *)CS_GETDPTR(bitmap.hPixels);

            for (int y = 0; y < ICON_SIZE; y++) {
                for (int x = 0; x < ICON_SIZE; x++) {
                    uint8_t *pTo = s_aPixel[SHEET_MARGIN + y][SHEET_MARGIN + x];

                    memcpy(pTo, pPixels + ((ICON_Y + y) * bitmap.biWidth + ICON_X + x) * 4, 4);
                    teleport_Tint(pTo);
                }
            }
            bDone = 1;
        }
        CS_knlFree(bitmap.hPixels);
    }
    MEM_Free(pFile);
    return bDone;
}

SGL_Texture *TELEPORT_GetIconSheet(void)
{
    static int s_bTried;

    if (!s_bTried) {
        s_bTried = 1;
        if (teleport_PaintIcon()) {
            s_pTexture = SGL_CreateTextureFromMem(TEXTURE_SIZE, TEXTURE_SIZE, s_aPixel);
        }
    }
    return s_pTexture;
}

/* ---- the villages -------------------------------------------------------------------- */

/* In the order of the save file: new ones only at the end. The cells are those where one comes out of
 * a house, mostly the inn. */
static const STORYPLACE s_aVillage[TELEPORT_VILLAGE_COUNT] = {
    {37, 37, 21, DIR_LEFT},  /* Berkel Capital */
    {59, 15, 20, DIR_UP},    /* Oasis */
    {63, 19, 20, DIR_LEFT},  /* Kamuran Village */
    {67, 16, 6, DIR_DOWN},   /* Dwarf Village */
    {93, 33, 28, DIR_LEFT},  /* Pendrik Village */
    {125, 7, 12, DIR_DOWN},  /* Steel Orc Village */
    {178, 17, 10, DIR_DOWN}, /* Deponin Village */
    {185, 21, 18, DIR_DOWN}, /* Rinoen Village */
    {228, 10, 25, DIR_DOWN}, /* Snow Fey Village */
    {325, 8, 17, DIR_DOWN},  /* Mist Village */
};

static unsigned s_nVisited;
static int s_bChoosing; /* the list of the villages is open */

void TELEPORT_Initialize(void)
{
    s_nVisited = 0;
    s_bChoosing = 0;
    TELEPORT_Stop();
}

static void teleport_ProcessArrival(void);

void TELEPORT_Process(void)
{
    for (int i = 0; i < TELEPORT_VILLAGE_COUNT; i++) {
        if (s_aVillage[i].nMapID == MAP_nID) {
            s_nVisited |= 1u << i;
        }
    }
    teleport_ProcessArrival();
}

unsigned TELEPORT_GetVisited(void)
{
    return s_nVisited;
}

void TELEPORT_SetVisited(unsigned nVisited)
{
    s_nVisited = nVisited & ((1u << TELEPORT_VILLAGE_COUNT) - 1);
}

#define SAVE_VERSION 1
#define SAVE_SIZE    2 /* without the header */

int TELEPORT_Save(uint8_t *p)
{
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, TELEPORT_SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, SAVE_SIZE);
    MEM_WriteUint16_S(&q, (uint16_t)s_nVisited);
    return (int)(q - p);
}

void TELEPORT_Load(const uint8_t *pBlock)
{
    TELEPORT_Initialize();
    if (pBlock != NULL && pBlock[3] >= SAVE_SIZE) {
        TELEPORT_SetVisited(MEM_ReadUint16(pBlock + 4));
    }
}

/* ---- the circle ---------------------------------------------------------------------- */

#define TOWN_FLAG      0x40 /* of MAPINFOBASE_Record.nFlags, see CHAR_UpdateTownAsMap */
#define FRAME_END      (TELEPORTART_OPEN + TELEPORTART_LOOP)
#define FRAME_GONE     (FRAME_END + 4) /* full light: from here on nobody is seen */
#define FRAME_BACK     (FRAME_END + 7) /* they have arrived and are seen again */
#define ARRIVE_TIME    2               /* frames of the game for each picture, or it is over too soon */
#define NEAR_CIRCLE    12              /* pixels; two circles as near as that would be one bright spot */

enum { PHASE_NONE, PHASE_CAST, PHASE_CHANGE, PHASE_ARRIVE };

static int s_nPhase;
static int s_nTime; /* in the phase */
static int s_nColor;
static struct {
    int nX, nY;
} s_aCircle[PARTY_MAX];
static int s_nCircles;

static int teleport_IsTraveller(const CHAR *pChar)
{
    return pChar != NULL && pChar->nState == CHAR_STATE_NORMAL;
}

/* One below everybody who travels */
static void teleport_PlaceCircles(void)
{
    s_nColor = MAPINFOBASE_GET(MAP_nID)->nFlags & TOWN_FLAG ? TELEPORTART_BLUE : TELEPORTART_YELLOW;
    s_nCircles = 0;
    for (int i = 0; i < PARTY_MAX; i++) {
        const CHAR *pChar = PARTY_GetMember(i);
        int bFree = teleport_IsTraveller(pChar);

        for (int j = 0; bFree && j < s_nCircles; j++) {
            bFree = MATH_Abs(s_aCircle[j].nX - pChar->nX) >= NEAR_CIRCLE ||
                    MATH_Abs(s_aCircle[j].nY - pChar->nY) >= NEAR_CIRCLE;
        }
        if (bFree) {
            s_aCircle[s_nCircles].nX = pChar->nX;
            s_aCircle[s_nCircles++].nY = pChar->nY;
        }
    }
}

static int teleport_GetFrame(void)
{
    switch (s_nPhase) {
    case PHASE_CAST:
        return s_nTime;
    case PHASE_CHANGE:
        return FRAME_GONE;
    default:
        return FRAME_GONE + s_nTime / ARRIVE_TIME;
    }
}

void TELEPORT_Stop(void)
{
    s_nPhase = PHASE_NONE;
}

int TELEPORT_IsCasting(void)
{
    return s_nPhase == PHASE_CAST;
}

int TELEPORT_IsHidden(const CHAR *pChar)
{
    if (s_nPhase == PHASE_NONE || CHAR_GetPartyIndex(pChar) < 0 || !teleport_IsTraveller(pChar)) {
        return 0;
    }
    return s_nPhase == PHASE_ARRIVE ? teleport_GetFrame() < FRAME_BACK : teleport_GetFrame() >= FRAME_GONE;
}

static void teleport_StartCast(void)
{
    s_nPhase = PHASE_CAST;
    s_nTime = 0;
    teleport_PlaceCircles();
    ACTTRANSSYSTEM_RemoveAll();
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState == CHAR_STATE_NORMAL) {
            CHAR_SetActionID(pChar, ACT_STAND, NULL);
        }
    }
}

/* Everybody stands and breathes, but nobody does anything: no monster can disturb it */
void TELEPORT_ProcessCast(void)
{
    CHAR_FOR_EACH (pChar) {
        int nFrameCount = 0;

        if (pChar->nState != CHAR_STATE_NORMAL) {
            continue;
        }
        if (CHAR_GetDisplayType(pChar) == CHAR_DISPLAY_AREA) {
            nFrameCount = SNASYS_GetFrameSize(10, CHAR_GetAnimationType(pChar));
        } else if (pChar->pAction != NULL) {
            nFrameCount = pChar->pAction->nFrameCount;
        }
        if (nFrameCount > 0) {
            CHAR_SetFrameNum(pChar, (pChar->nActFrame + 1) % nFrameCount);
        }
    }
    EFFECTSYSTEM_Process();
    WEATHERSYSTEM_Process();
    FAIRY_Process();
    if (++s_nTime >= TELEPORTART_FRAMES) {
        s_nPhase = PHASE_CHANGE;
        s_nCircles = 0;
    }
}

/* Cells around the one who is played, and how far they can be */
#define SPREAD_REACH 4
#define SPREAD_SIZE  (2 * SPREAD_REACH + 1)
#define SPREAD_SPACE 2 /* cells between two of them */

static int teleport_IsFreeCell(int nCX, int nCY)
{
    return nCX >= 1 && nCY >= 1 && nCX < MAP_nW - 1 && nCY < MAP_nH - 1 && !MAP_IsBlocking(nCX, nCY);
}

/* Nobody stands there or beside it; the one who still waits for a place does not count */
static int teleport_IsPlace(int nCX, int nCY, CHAR *const *ppWaiting, int nWaiting)
{
    CHAR_FOR_EACH (pChar) {
        const int nSpace = CHAR_GetPartyIndex(pChar) >= 0 ? SPREAD_SPACE : 1;
        int bWaits = pChar->nState == CHAR_STATE_FREE;

        for (int i = 0; i < nWaiting; i++) {
            bWaits |= pChar == ppWaiting[i];
        }
        if (!bWaits && MATH_Abs((pChar->nX >> 4) - nCX) < nSpace && MATH_Abs((pChar->nY >> 4) - nCY) < nSpace) {
            return 0;
        }
    }
    return 1;
}

/* The game puts the whole party into one cell. Here the others come out in the nearest places that one can
 * walk to, so that everybody has a circle. Without a place somebody stays with the one who is played */
static void teleport_SpreadParty(void)
{
    static const int8_t s_aStep[][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
    CHAR *apWaiting[PARTY_MAX];
    uint8_t aReached[SPREAD_SIZE][SPREAD_SIZE] = {{0}};
    uint8_t aCell[SPREAD_SIZE * SPREAD_SIZE][2] = {{SPREAD_REACH, SPREAD_REACH}};
    const CHAR *pPlayer = PLAYER_pActivePlayer;
    int nCells = 1, nWaiting = 0, nBX, nBY;

    if (pPlayer == NULL) {
        return;
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        if (teleport_IsTraveller(PARTY_GetMember(i)) && PARTY_GetMember(i) != pPlayer) {
            apWaiting[nWaiting++] = PARTY_GetMember(i);
        }
    }
    nBX = (pPlayer->nX >> 4) - SPREAD_REACH;
    nBY = (pPlayer->nY >> 4) - SPREAD_REACH;
    aReached[SPREAD_REACH][SPREAD_REACH] = 1;
    for (int i = 0; i < nCells && nWaiting > 0; i++) { /* the nearest first */
        if (teleport_IsPlace(nBX + aCell[i][0], nBY + aCell[i][1], apWaiting, nWaiting)) {
            CHAR *pChar = apWaiting[--nWaiting];

            pChar->nX = (int16_t)((nBX + aCell[i][0]) * 16 + 8);
            pChar->nY = (int16_t)((nBY + aCell[i][1]) * 16 + 8);
        }
        for (int k = 0; k < 4; k++) {
            const int x = aCell[i][0] + s_aStep[k][0], y = aCell[i][1] + s_aStep[k][1];

            if (x < 0 || y < 0 || x >= SPREAD_SIZE || y >= SPREAD_SIZE || aReached[y][x] ||
                !teleport_IsFreeCell(nBX + x, nBY + y)) {
                continue;
            }
            aReached[y][x] = 1;
            aCell[nCells][0] = (uint8_t)x;
            aCell[nCells++][1] = (uint8_t)y;
        }
    }
}

void TELEPORT_OnMapChanged(void)
{
    if (s_nPhase == PHASE_CHANGE) {
        teleport_SpreadParty();
        teleport_PlaceCircles();
    }
}

static void teleport_ProcessArrival(void)
{
    if (s_nPhase == PHASE_CHANGE && GAMESTATE_nState == GAMESTATE_PLAY) {
        s_nPhase = PHASE_ARRIVE;
        s_nTime = 0;
        teleport_PlaceCircles(); /* where they are by now */
    } else if (s_nPhase == PHASE_ARRIVE) {
        s_nTime++;
        if (teleport_GetFrame() >= TELEPORTART_FRAMES) {
            TELEPORT_Stop();
        }
    }
}

static unsigned teleport_Mix(unsigned nUnder, unsigned nOver, unsigned nAlpha)
{
    return (nUnder * (255 - nAlpha) + nOver * nAlpha) / 255;
}

/* Into the picture of the map, which has 565 */
static void teleport_DrawPicture(const TELEPORTPICTURE *pPicture, int nLeft, int nTop)
{
    const int nBX = MATH_Max(0, GRP_nClipBX - nLeft), nEX = MATH_Min(TELEPORTART_W - 1, GRP_nClipEX - nLeft);
    const int nBY = MATH_Max(0, GRP_nClipBY - nTop), nEY = MATH_Min(TELEPORTART_H - 1, GRP_nClipEY - nTop);

    for (int y = nBY; y <= nEY; y++) {
        uint16_t *pLine = (uint16_t *)(void *)((uint8_t *)GRP_GetFrameBufferPtr() + (ptrdiff_t)GRP_nBPL * (nTop + y));

        for (int x = nBX; x <= nEX; x++) {
            const uint8_t *pOver;
            const unsigned nUnder = pLine[nLeft + x];

            if ((*pPicture)[y][x] == 0) {
                continue;
            }
            pOver = TELEPORTART_GetColor(s_nColor, (*pPicture)[y][x]);
            pLine[nLeft + x] = (uint16_t)(teleport_Mix(nUnder >> 11, pOver[0] >> 3, pOver[3]) << 11 |
                                          teleport_Mix(nUnder >> 5 & 63, pOver[1] >> 2, pOver[3]) << 5 |
                                          teleport_Mix(nUnder & 31, pOver[2] >> 3, pOver[3]));
        }
    }
}

void TELEPORT_Draw(int bFront)
{
    if (s_nPhase == PHASE_NONE || GRP_nBPP != 2) {
        return;
    }
    for (int i = 0; i < s_nCircles; i++) {
        teleport_DrawPicture(TELEPORTART_Get(teleport_GetFrame(), bFront),
                             GRP_nDisplayBX + MAP_SCREEN_X(s_aCircle[i].nX) - TELEPORTART_MID_X,
                             GRP_nDisplayBY + MAP_SCREEN_Y(s_aCircle[i].nY) - TELEPORTART_MID_Y);
    }
}

/* ---- using it ------------------------------------------------------------------------ */

static STORYPLACE s_aChoice[TELEPORT_VILLAGE_COUNT + 1];
static int s_nChoices;
static int s_bWayBack; /* the last of them is no village: there the story goes on */

static void teleport_Say(const char *szText)
{
    if (POPUPSTATE_Exist()) {
        UIPopupMsg_CreateOK(szText, 1, 0, 0, 0);
    } else {
        INSTANTMSGSYSTEM_Add(0, szText, 0, 0, 0, 30, 0, NULL);
    }
}

void TELEPORT_Open(void)
{
    const STORYPLACE *pWayBack;

    if (GAMESTATE_nState != GAMESTATE_PLAY || s_bChoosing || PLAYER_pActivePlayer == NULL ||
        PLAYER_pActivePlayer->nLife < 1) {
        return;
    }
    if (MAP_IsNoSave(MAP_nID) || CHAR_FindReviveStateInParty(PLAYER_pActivePlayer)) {
        teleport_Say("The scroll does not work here.");
        return;
    }
    s_nChoices = 0;
    for (int i = 0; i < TELEPORT_VILLAGE_COUNT; i++) {
        if ((s_nVisited >> i & 1) && s_aVillage[i].nMapID != MAP_nID) {
            s_aChoice[s_nChoices++] = s_aVillage[i];
        }
    }
    pWayBack = STORYWAY_Get(s_nVisited);
    s_bWayBack = pWayBack != NULL && pWayBack->nMapID != MAP_nID;
    if (s_bWayBack) {
        s_aChoice[s_nChoices++] = *pWayBack;
    }
    if (s_nChoices == 0) {
        teleport_Say("You have not been to another village yet.");
        return;
    }
    s_bChoosing = 1;
    UIPlayPorting_bDrawFlag = 0;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_CHOICE);
}

int TELEPORT_IsChoosing(void)
{
    return s_bChoosing;
}

int TELEPORT_GetChoices(const char **pszText, const char **pszTitle)
{
    static char s_szWayBack[80];

    *pszTitle = "Where do you want to go?";
    for (int i = 0; i < s_nChoices; i++) {
        pszText[i] = MEMORYTEXT_GetText(MAPINFOBASE_GET(s_aChoice[i].nMapID)->nNameText);
    }
    if (s_bWayBack) {
        snprintf(s_szWayBack, sizeof s_szWayBack, "Back to the story: %s", pszText[s_nChoices - 1]);
        pszText[s_nChoices - 1] = s_szWayBack;
    }
    pszText[s_nChoices] = "Stay here";
    return s_nChoices + 1;
}

void TELEPORT_Choose(int nIndex)
{
    ITEM *pItem = INVEN_FindItem(s_nScrollID);

    if (!s_bChoosing) {
        return;
    }
    s_bChoosing = 0;
    if (nIndex < 0 || nIndex >= s_nChoices || pItem == NULL) {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
        return;
    }
    INVEN_ConsumeItem(pItem);
    PLAYER_UpdateShortcut(s_nScrollID);
    SOUNDSYSTEM_Play(5);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0); /* the bags too */
    TELEPORT_Go(s_aChoice[nIndex].nMapID, s_aChoice[nIndex].nCX, s_aChoice[nIndex].nCY,
                s_aChoice[nIndex].nDirection);
}

void TELEPORT_Go(int nMapID, int nCX, int nCY, int nDirection)
{
    MAPCHANGE_Set(nMapID, nCX, nCY, nDirection);
    GAMESTATE_SetState(GAMESTATE_MAPCHANGE); /* waits for the circle */
    teleport_StartCast();
}
