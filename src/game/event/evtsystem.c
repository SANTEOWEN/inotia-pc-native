/* evtsystem.c - EVTSYSTEM: which event happens when, and running its
 * commands. The drawing is in evtdraw.c. */
#include "game/event/event.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/player.h"
#include "game/core/autosave.h"
#include "game/core/exceldata.h"
#include "game/core/file.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/event/event_extern.h"
#include "game/event/storyway.h"
#include "game/event/npc.h"
#include "game/event/quest.h"
#include "game/event/trial.h"
#include "game/event/tutorial.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/state.h"
#include "game/sys/achievements.h"
#include "game/sys/color.h"
#include "game/sys/flurry.h"
#include "game/sys/key.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"

/* TEXTDATABASE rows (names invented) */
#define TEXTDATA_GOT_ITEM 0x15
#define TEXTDATA_JOINED   0x41

#define EVENT_PRISON 0xd /* the tutorial about the shop begins with it */

#define MESSAGE_SIZE 0x100
#define SHOPTALK_FIRST 28471 /* records of eventdata.dat, evtsystem_RemoveShopTalk */
#define SHOPTALK_LAST  28479

/* Packed cells of the tables: x << 8 | y. The place is the middle of the cell. */
#define CELL_X(nCell) (((int)(nCell) >> 4 & 0xff0) | 8)
#define CELL_Y(nCell) (((int)(nCell) & 0xff) << 4 | 8)

int         EVTSYSTEM_nState;
int         EVTSYSTEM_nID;
int         EVTSYSTEM_nIndex;
EVTCMD     *EVTSYSTEM_pData;
int         EVTSYSTEM_nDataCount;
uint8_t     EVTSYSTEM_nInfo;
CHAR       *EVTSYSTEM_pFocusChar;
int16_t     EVTSYSTEM_nFillTrans;
int         EVTSYSTEM_nFillColor;
int         EVTSYSTEM_nDisplayColor;
int8_t      EVTSYSTEM_nDisplayAlpha;
CHAR       *EVTSYSTEM_pObject;
int8_t      EVTSYSTEM_nObjectType;
int16_t     EVTSYSTEM_nObjectID;
CHAR       *EVTSYSTEM_pTeller;
const char *EVTSYSTEM_pText;
uint8_t     EVTSYSTEM_nTextDataBuf;
TEXTCTRL2   EVTSYSTEM_TextCtrl;
const EVTCMD *EVTSYSTEM_pDataBuf[EVTSYSTEM_DATABUF_SIZE];
int         EVTSYSTEM_nDataBufFrame[EVTSYSTEM_DATABUF_SIZE];
int         EVTSYSTEM_nDataBufSize;
int         EVTSYSTEM_nSaveParam[3];
uint8_t    *EVTSYSTEM_pEventState;
uint8_t     EVTSYSTEM_nEventStateSize;

int EVTUI_nFrameSize;
int EVTUI_nFrameSizeLimit;
int EVTUI_nFrameUnitSize;

/* ---- EVTUI ------------------------------------------------------------------------- */

/* PORT, name invented: part of the next function in the original; the display's
 * size differs from map to map here */
static void evtui_SetSizes(void)
{
    EVTUI_nFrameUnitSize = GRP_nDisplayH * 6 / 320;
    if (EVTUI_nFrameUnitSize < 2)
        EVTUI_nFrameUnitSize = 1;
    EVTUI_nFrameSizeLimit = GRP_nDisplayH * 36 / 320;
}

/* 0x001aaa8c size 116 */
void EVTUI_Initialize(void)
{
    EVTUI_nFrameSize = 0;
    evtui_SetSizes();
}

/* 0x001aab00 size 92 */
int EVTUI_ProcessFrame(int bOpen)
{
    int nSize;

    evtui_SetSizes(); /* PORT */
    if (!bOpen) {
        nSize = EVTUI_nFrameSize - EVTUI_nFrameUnitSize;
        EVTUI_nFrameSize = nSize < 0 ? 0 : nSize;
        return nSize >= 0;
    }
    nSize = EVTUI_nFrameSize + EVTUI_nFrameUnitSize;
    EVTUI_nFrameSize = nSize > EVTUI_nFrameSizeLimit ? EVTUI_nFrameSizeLimit : nSize;
    return nSize <= EVTUI_nFrameSizeLimit;
}

/* ---- the system ---------------------------------------------------------------------- */

/* 0x001aac78 size 84 */
void EVTSYSTEM_ClearDataBuf(void)
{
    EVTSYSTEM_nDataBufSize = 0;
    memset(EVTSYSTEM_pDataBuf, 0, sizeof EVTSYSTEM_pDataBuf);
    memset(EVTSYSTEM_nDataBufFrame, 0, sizeof EVTSYSTEM_nDataBufFrame);
}

/* 0x001aaccc size 56 */
int EVTSYSTEM_AddDataBuf(const EVTCMD *pCmd)
{
    if (EVTSYSTEM_nDataBufSize >= EVTSYSTEM_DATABUF_SIZE)
        return 0;
    EVTSYSTEM_pDataBuf[EVTSYSTEM_nDataBufSize++] = pCmd;
    return 1;
}

/* 0x001aab5c size 284 */
void EVTSYSTEM_Initialize(void)
{
    EVTSYSTEM_nState = EVTSTATE_NONE;
    EVTSYSTEM_nIndex = 0;
    EVTSYSTEM_nDataCount = 0;
    /* PORT: the original forgets the commands of an event that was running */
    if (EVTSYSTEM_pData != NULL)
        MEM_Free(EVTSYSTEM_pData);
    EVTSYSTEM_pData = NULL;
    EVTSYSTEM_nInfo = 0;
    EVTSYSTEM_pFocusChar = NULL;
    EVTSYSTEM_nFillTrans = 100;
    EVTSYSTEM_nFillColor = -1;
    EVTSYSTEM_pObject = NULL;
    EVTSYSTEM_nObjectType = 0;
    EVTSYSTEM_nObjectID = 0;
    EVTSYSTEM_pTeller = NULL;
    EVTSYSTEM_pText = NULL;
    EVTSYSTEM_nDisplayColor = -1;
    EVTSYSTEM_nTextDataBuf = 0;
    EVTSYSTEM_nDisplayAlpha = 100;
    EVTSYSTEM_ClearDataBuf();
}

/* 0x001afb8c size 56 */
void EVTSYSTEM_InitializeVariable(void)
{
    if (EVTSYSTEM_nEventStateSize != 0)
        memset(EVTSYSTEM_pEventState, 0, EVTSYSTEM_nEventStateSize);
}

/* 0x001afbc4 size 116 */
void EVTSYSTEM_CreateVariable(void)
{
    const int nSize = (EVTINFOBASE_nRecordCount + 7) >> 3;

    EVTSYSTEM_pEventState = MEM_Malloc((size_t)nSize);
    if (EVTSYSTEM_pEventState != NULL) {
        EVTSYSTEM_nEventStateSize = (uint8_t)nSize;
        EVTSYSTEM_InitializeVariable();
    }
}

/* 0x001afc38 size 60 */
void EVTSYSTEM_DestroyVariable(void)
{
    if (EVTSYSTEM_pEventState != NULL) {
        MEM_Free(EVTSYSTEM_pEventState);
        EVTSYSTEM_pEventState = NULL;
    }
    EVTSYSTEM_nEventStateSize = 0;
}

/* 0x001aad04 size 508 */
void EVTSYSTEM_Create(void)
{
    EVTSYSTEM_Initialize();
    EVTUI_Initialize();
    EVTSYSTEM_CreateVariable();
}

/* 0x001aaf00 size 60 */
void EVTSYSTEM_Destroy(void)
{
    EVTSYSTEM_DestroyVariable();
}

/* PORT: offline. In one scene the hero is told to buy things with the shop button;
 * these records of eventdata.dat, all of them talk, are taken out. */
static void evtsystem_RemoveShopTalk(int nCmdStart)
{
    int nKept = 0;

    for (int i = 0; i < EVTSYSTEM_nDataCount; i++) {
        const int nRecord = nCmdStart + i;

        if (nRecord < SHOPTALK_FIRST || nRecord > SHOPTALK_LAST)
            EVTSYSTEM_pData[nKept++] = EVTSYSTEM_pData[i];
    }
    EVTSYSTEM_nDataCount = nKept;
}

/* 0x001aaf3c size 204, with the part at 0x001ab008 */
int EVTSYSTEM_LoadEvent(int nEvent)
{
    const EVTINFOBASE_Record *pInfo;
    uint32_t nRecordCount;
    unsigned nRecordSize;
    int hFile, bLoaded = 0;

    if (nEvent < 0 || nEvent >= EVTINFOBASE_nRecordCount)
        return 0;
    EVTSYSTEM_ClearDataBuf();
    EVTSYSTEM_nInfo &= 0xfe;
    EVTSYSTEM_nFillTrans = 100;
    EVTSYSTEM_nID = nEvent;
    EVTSYSTEM_nIndex = 0;
    UICHOICE_nID = -1;
    EVTSYSTEM_nDisplayColor = -1;

    pInfo = EVTINFOBASE_GET(nEvent);
    EVTSYSTEM_nDataCount = pInfo->nCmdCount;
    EVTSYSTEM_pData = MEM_Malloc(EVTSYSTEM_nDataCount * sizeof(EVTCMD));
    if (EVTSYSTEM_pData == NULL)
        return 0;
    hFile = EXCELDATA_OpenFile("eventdata.dat", &nRecordCount, &nRecordSize);
    if (hFile < 0)
        return 0;
    if ((int)nRecordCount >= pInfo->nCmdStart + EVTSYSTEM_nDataCount) {
        EXCELDATA_SeekFileRecord(hFile, pInfo->nCmdStart, (int)nRecordSize);
        for (int i = 0; i < EVTSYSTEM_nDataCount; i++) {
            EVTCMD *pCmd = &EVTSYSTEM_pData[i];
            uint8_t aRecord[64] = { 0 }; /* 10 bytes used */

            EXCELDATA_ReadFileRecordDirect(hFile, aRecord, (int)nRecordSize);
            pCmd->nOp = MEM_ReadUint8(aRecord);
            pCmd->nP = MEM_ReadUint8(aRecord + 1);
            pCmd->nQ = MEM_ReadUint16(aRecord + 2);
            pCmd->nV = MEM_ReadUint32(aRecord + 4);
            pCmd->szText = MEMORYTEXT_GetText(MEM_ReadUint16(aRecord + 8));
        }
        bLoaded = 1;
        evtsystem_RemoveShopTalk(pInfo->nCmdStart);
    }
    FILE_Close(hFile);
    return bLoaded;
}

/* 0x001ab1b0 size 208 */
void EVTSYSTEM_UnloadEvent(void)
{
    if (EVTSYSTEM_pData != NULL) {
        MEM_Free(EVTSYSTEM_pData);
        EVTSYSTEM_pData = NULL;
    }
    /* PORT: the original would free the text, which belongs to MEMORYTEXT; no
     * event ends with a text on the screen */
    EVTSYSTEM_pText = NULL;
    if (!(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_REPEAT))
        EVTSYSTEM_SetEventState(EVTSYSTEM_nID, 1);
    ACHIEVEMENTS_OnEventEnd(EVTSYSTEM_nID); /* PORT */
}

/* 0x001ab280 size 88 */
void EVTSYSTEM_SetEventState(int nEvent, int bOn)
{
    if (nEvent < 0 || nEvent >= EVTINFOBASE_nRecordCount)
        return;
    if (bOn) {
        EVTSYSTEM_pEventState[nEvent >> 3] |= (uint8_t)(1 << (nEvent & 7));
        Flurry_EventCompleteInfiniteDungeon();
    } else {
        EVTSYSTEM_pEventState[nEvent >> 3] &= (uint8_t)~(1 << (nEvent & 7));
    }
}

/* 0x001ab3ec size 72 */
int EVTSYSTEM_GetEventState(int nEvent)
{
    if (nEvent < 0 || nEvent >= EVTINFOBASE_nRecordCount)
        return 0;
    return EVTSYSTEM_pEventState[nEvent >> 3] >> (nEvent & 7) & 1;
}

/* ---- when an event happens --------------------------------------------------------------- */

/* 0x001ab2d8 size 276 */
void EVTSYSTEM_CheckOnMapLoad(void)
{
    for (int i = 0; i < EVTINFOBASE_nRecordCount; i++) {
        int nBX, nBY, nEX, nEY;

        if (!EVTSYSTEM_GetEventState(i) && EVTSYSTEM_GetEventArea(i, MAP_nID, &nBX, &nBY, &nEX, &nEY)) {
            MAP_SetEventAreaOn(nBX, nBY, nEX, nEY);
            MAP_AddEventID(i, nBX, nBY, nEX, nEY);
        }
    }
}

/* 0x001ab434 size 308 */
int EVTSYSTEM_GetEventArea(int nEvent, int nMapID, int *pnBX, int *pnBY, int *pnEX, int *pnEY)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(nEvent);

    for (int i = 0; i < pInfo->nCondCount; i++) {
        const EVTCONDBASE_Record *pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);

        if (pCond->nType == EVTCOND_LOCATION && pCond->nParam == nMapID) {
            const uint32_t nArea = pCond->nValue;

            *pnBX = (int)(nArea >> 24);
            *pnBY = (int)(nArea >> 16 & 0xff);
            *pnEX = (int)(nArea >> 8 & 0xff);
            *pnEY = (int)(nArea & 0xff);
            return 1;
        }
    }
    return 0;
}

/* The active player is on the map and in the area (inlined, name invented) */
static int evtsystem_IsPlayerInArea(int nMapID, uint32_t nArea)
{
    int nCX, nCY;

    if (MAP_nID != nMapID || PLAYER_pActivePlayer == NULL)
        return 0;
    nCX = PLAYER_pActivePlayer->nX >> 4;
    nCY = PLAYER_pActivePlayer->nY >> 4;
    return nCX >= (int)(nArea >> 24) && nCX <= (int)(nArea >> 8 & 0xff) && nCY >= (int)(nArea >> 16 & 0xff) &&
           nCY <= (int)(nArea & 0xff);
}

/* One condition of an event (inlined, name invented). *pbDone is set when the
 * ones after it do not matter (sic). */
static int evtsystem_CheckCond(const EVTCONDBASE_Record *pCond, int nWhen, int *pbDone)
{
    const int nParam = pCond->nParam;
    const int nValue = (int)pCond->nValue;

    switch (pCond->nType) {
    case EVTCOND_LOCATION:
        return evtsystem_IsPlayerInArea(nParam, pCond->nValue);
    case EVTCOND_EVENT:
        return EVTSYSTEM_GetEventState(nValue) == nParam;
    case EVTCOND_QUEST:
        return nParam >> QUESTSYSTEM_pState[nValue] & 1;
    case EVTCOND_TALK:
        /* an NPC only; with nobody near it counts as fulfilled (sic) */
        return nWhen == EVTWHEN_TALK && nParam == CHAR_TYPE_NPC &&
               (PLAYER_pNearNPC == NULL || PLAYER_pNearNPC->nID == nValue);
    case EVTCOND_ITEM:
        *pbDone = 1;
        return nWhen == EVTWHEN_ITEM && EVTSYSTEM_nObjectType == nParam && EVTSYSTEM_nObjectID == nValue;
    case EVTCOND_LIFE:
        return nWhen == EVTWHEN_LIFE && EVTSYSTEM_pObject != NULL && EVTSYSTEM_pObject->nType == nParam &&
               (nParam == CHAR_TYPE_PLAYER || EVTSYSTEM_pObject->nID == nValue);
    case EVTCOND_NPC_MENU:
        return nWhen == EVTWHEN_NPC_MENU;
    case EVTCOND_CHOICE:
        return nWhen == EVTWHEN_CHOICE && nParam == UICHOICE_nFocusIndex && nValue == UICHOICE_nID;
    default:
        return 0;
    }
}

/* 0x001ab568 size 784 */
int EVTSYSTEM_CheckCondition(int nEvent, int nWhen)
{
    const EVTINFOBASE_Record *pInfo;

    if (nEvent < 0 || nEvent >= EVTINFOBASE_nRecordCount)
        return 0;
    pInfo = EVTINFOBASE_GET(nEvent);
    if (pInfo->nCondCount == 0)
        return 0;
    for (int i = 0; i < pInfo->nCondCount; i++) {
        int bDone = 0;
        const int bFulfilled = evtsystem_CheckCond(EVTCONDBASE_GET(pInfo->nCondStart + i), nWhen, &bDone);

        if (bDone || !bFulfilled)
            return bFulfilled;
    }
    return 1;
}

/* 0x001ab948 size 164 */
void EVTSYSTEM_SetReady(int nEvent)
{
    if (nEvent < 0 || nEvent >= EVTINFOBASE_nRecordCount)
        return;
    EVTUI_nFrameSize = 0;
    EVTSYSTEM_nID = nEvent;
    if (!EVTSYSTEM_LoadEvent(nEvent)) {
        EVTSYSTEM_nState = EVTSTATE_NONE;
        return;
    }
    GAMESTATE_SetState(GAMESTATE_EVENT);
    EVTSYSTEM_SetState(EVTSTATE_READY);
}

/* 0x001ab878 size 208 */
int EVTSYSTEM_DoCheckLocationEvent(int nWhen, int nCX, int nCY)
{
    int nEvent;

    if (nWhen != EVTWHEN_LOCATION)
        return -1;
    nEvent = MAP_GetEventID(nCX, nCY, nWhen);
    if (nEvent < 0)
        return -1;
    EVTSYSTEM_SetReady(nEvent);
    return nEvent;
}

/* 0x001ab9ec size 296 */
int EVTSYSTEM_DoCheckAllEvent(int nWhen)
{
    if (GAMESTATE_nState == GAMESTATE_EVENT || TRIAL_IsOn() || TRIAL_IsTravelling()) /* PORT: second check */
        return -1;
    for (int i = 0; i < EVTINFOBASE_nRecordCount; i++) {
        if (!EVTSYSTEM_GetEventState(i) && EVTSYSTEM_CheckCondition(i, nWhen)) {
            EVTSYSTEM_SetReady(i);
            return i;
        }
    }
    return -1;
}

/* A talk to nNPCID would start the event (inlined, name invented) */
static int evtsystem_IsTalkEvent(const EVTINFOBASE_Record *pInfo, int nNPCID)
{
    int bTalk = 0, bFulfilled = 1;

    for (int i = 0; i < pInfo->nCondCount; i++) {
        const EVTCONDBASE_Record *pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);
        const int nValue = (int)pCond->nValue;

        switch (pCond->nType) {
        case EVTCOND_EVENT:
            bFulfilled &= EVTSYSTEM_GetEventState(nValue) == pCond->nParam;
            break;
        case EVTCOND_QUEST:
            bFulfilled &= pCond->nParam >> QUESTSYSTEM_pState[nValue] & 1;
            break;
        case EVTCOND_TALK:
            bTalk = 1;
            bFulfilled &= nValue == nNPCID && pCond->nParam == CHAR_TYPE_NPC;
            break;
        default:
            bFulfilled = 0;
            break;
        }
    }
    return bTalk && bFulfilled;
}

/* 0x001abb14 size 592 */
int EVTSYSTEM_GetTalkEvent(int nNPCID)
{
    for (int i = 0; i < EVTINFOBASE_nRecordCount; i++) {
        const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(i);

        if (!EVTSYSTEM_GetEventState(i) && !(pInfo->nFlags & EVTINFO_NOTALKMARK) &&
            evtsystem_IsTalkEvent(pInfo, nNPCID))
            return i;
    }
    return -1;
}

/* 0x001abd64 size 276 */
int EVTSYSTEM_GetEventAsMapLocation(int nMapID, int nCX, int nCY)
{
    for (int i = 0; i < EVTINFOBASE_nRecordCount; i++) {
        int nBX, nBY, nEX, nEY;

        if (!EVTSYSTEM_GetEventState(i) && EVTSYSTEM_GetEventArea(i, nMapID, &nBX, &nBY, &nEX, &nEY) &&
            nBX <= nCX && nBY <= nCY && nCX <= nEX && nCY <= nEY)
            return i;
    }
    return -1;
}

/* 0x001abe78 size 136 */
void EVTSYSTEM_SetEventAreaOff(int nEvent, int nMapID)
{
    int nBX, nBY, nEX, nEY;

    if (EVTSYSTEM_GetEventArea(nEvent, nMapID, &nBX, &nBY, &nEX, &nEY))
        MAP_SetEventAreaOff(nBX, nBY, nEX, nEY);
}

/* ---- the course of an event ------------------------------------------------------------- */

/* The members of the party but the hero (inlined, name invented) */
static CHAR *evtsystem_GetFollower(int nIndex)
{
    CHAR *pChar = PARTY_GetMember(nIndex);

    return pChar == PLAYER_pMainPlayer ? NULL : pChar;
}

/* Those disappear who can be seen (inlined, name invented) */
static void evtsystem_HideParty(void)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = evtsystem_GetFollower(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL)
            CHAR_SetSituation(pChar, CHAR_STATE_VANISH);
    }
}

/* Dying, dead or without life (inlined, name invented) */
static int evtsystem_IsDown(const CHAR *pChar)
{
    return pChar->nState == CHAR_STATE_DYING || pChar->nState == CHAR_STATE_DEAD || pChar->nLife < 1;
}

/* EVTSTATE_READY (inlined, name invented). bScene: with bars and without the
 * interface. */
static void evtsystem_Begin(int bScene)
{
    HATESYSTEM_Initialize();
    CHAR_FOR_EACH (pChar) {
        if (pChar->pAction == NULL)
            CHAR_GetDisplayType(pChar);
        pChar->nControl = CHAR_CONTROL_EVENT;
        EFFECTPOOL_FreeList(pChar->pEffectList);
        pChar->pEffectList = NULL;
        if (bScene) {
            if (pChar->nEventState == 1)
                CHAR_SetSituation(pChar, CHAR_STATE_VANISH);
            CHAR_RemoveBuffAll(pChar);
            CHAR_RemoveStateAll(pChar);
            CHAR_ResetAttrUpdatedAll(pChar);
        }
        CHAR_CheckOnWater(pChar);
    }
    if (!bScene)
        return;
    evtsystem_HideParty();
    if (PLAYER_pMainPlayer != NULL && evtsystem_IsDown(PLAYER_pMainPlayer)) {
        const CHAR *pAt = PLAYER_pActivePlayer != NULL ? PLAYER_pActivePlayer : PLAYER_pMainPlayer;

        CHARSYSTEM_Revive(PLAYER_pMainPlayer, pAt->nX, pAt->nY, 10, 0);
    }
}

/* Whoever left because of the event comes back (inlined, name invented) */
static void evtsystem_ShowOthers(void)
{
    CHAR_FOR_EACH (pChar) {
        if (pChar->nState == CHAR_STATE_EVENT && pChar->nEventState == 1)
            CHAR_SetSituation(pChar, CHAR_STATE_FADE_IN);
    }
}

/* EVTSTATE_PARTY (inlined, name invented) */
static void evtsystem_ShowParty(void)
{
    int nDirection = 1;

    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = evtsystem_GetFollower(i);

        if (pChar != NULL && pChar->nState == CHAR_STATE_EVENT) {
            CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
            CHAR_AppearFromCharacter(pChar, PLAYER_pActivePlayer, nDirection++, 1);
        }
    }
    evtsystem_ShowOthers();
}

/* Scenario people who joined for the event only leave (inlined, name invented) */
static void evtsystem_DismissMercenaries(void)
{
    for (CHAR *pChar = CHARSYSTEM_pPool; pChar < CHARSYSTEM_pPool + CHARSYSTEM_POOL_SIZE; pChar++) {
        const int nSlot = pChar->nMercenarySlot;

        if (pChar->nState == CHAR_STATE_NORMAL && pChar != PLAYER_pMainPlayer && nSlot >= 0 &&
            nSlot <= MERCENARYSYSTEM_nSlotCount - 3 &&
            !(MERCENARYSYSTEM_pSlotList[nSlot].nFlags & MERCENARYSLOT_FLAG_2) && CHAR_GetPartyIndex(pChar) == -1)
            CHAR_SetSituation(pChar, CHAR_STATE_VANISH);
    }
}

/* EVTSTATE_END (inlined, name invented) */
static void evtsystem_End(void)
{
    evtsystem_DismissMercenaries();
    CHAR_FOR_EACH (pChar) {
        pChar->nControl = pChar == PLAYER_pActivePlayer ? CHAR_CONTROL_PLAYER : CHAR_CONTROL_AI;
        EFFECTPOOL_FreeList(pChar->pEffectList);
        pChar->pEffectList = NULL;
    }
    CHARSYSTEM_ResetInfoState();
    CHARSYSTEM_UpdateTownAll();
    EVTSYSTEM_UnloadEvent();
    EVTSYSTEM_nState = EVTSTATE_NONE;
    GAMESTATE_SetState(UICHOICE_nID < 0 ? GAMESTATE_PLAY : GAMESTATE_CHOICE);
    CHARSYSTEM_ResetInfoState();
    STORYWAY_LeaveWalls(); /* PORT */
    if (UICHOICE_nID < 0)
        EVTSYSTEM_DoCheckAllEvent(EVTWHEN_EVENT);
    if (GAMESTATE_nState == GAMESTATE_PLAY && (int8_t)MAP_nBGM >= 0)
        SOUNDSYSTEM_SetBGM(MAP_nBGM, 10);
}

/* EVTSTATE_SKIP_END: everybody stands where they belong (inlined, name invented) */
static void evtsystem_EndSkip(int bScene)
{
    CHAR *pHero = PLAYER_pMainPlayer;
    int nDirection = 1;

    CHARSYSTEM_RemoveEffectAll();
    EFFECTSYSTEM_RemoveAll();
    SURFACE_Command(SURFACE_SHOW, (int)0xff000000, 0);
    if (!bScene)
        return;
    PLAYER_SetActivePlayer(pHero);
    EVTUI_nFrameSize = 0;
    MAP_bFocusMove = 0;
    MAP_SetFocus(pHero->nX, pHero->nY);
    CHAR_SetActionID(pHero, 0, NULL);
    CHAR_FOR_EACH (pChar) {
        if (pChar->nEventState == 1 && (pChar->nState == CHAR_STATE_FADE_IN || pChar->nState == CHAR_STATE_VANISH ||
                                        pChar->nState == CHAR_STATE_EVENT))
            CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    }
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = evtsystem_GetFollower(i);

        if (pChar != NULL && pChar->nState != CHAR_STATE_DEAD) {
            CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
            CHAR_AppearFromCharacter(pChar, pHero, nDirection++, 0);
        }
    }
}

/* 0x001abf00 size 2216 */
void EVTSYSTEM_SetState(int nState)
{
    const int bScene = !(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_INPLAY);

    switch (nState) {
    case EVTSTATE_READY:
        evtsystem_Begin(bScene);
        break;
    case EVTSTATE_BAR_CLOSE:
        if (bScene) {
            PLAYER_SetActivePlayer(PLAYER_pMainPlayer);
            evtsystem_ShowOthers();
            evtsystem_HideParty();
        }
        break;
    case EVTSTATE_PARTY:
        if (bScene)
            evtsystem_ShowParty();
        break;
    case EVTSTATE_END:
        evtsystem_End(); /* may have begun the next event */
        return;
    case EVTSTATE_SKIP:
        SURFACE_Command(SURFACE_HIDE, (int)0xff000000, 0);
        break;
    case EVTSTATE_SKIP_END:
        evtsystem_EndSkip(bScene);
        break;
    case EVTSTATE_SKIP_MAP:
        SURFACE_Command(SURFACE_SHOW, (int)0xff000000, 0);
        EVTUI_nFrameSize = EVTUI_nFrameSizeLimit;
        EVTSYSTEM_nInfo &= 0xfe;
        break;
    default:
        break;
    }
    EVTSYSTEM_nState = nState;
}

/* ---- the commands -------------------------------------------------------------------------- */

/* Dead people get up for the event; 0 when that fails (inlined, name invented) */
static int evtsystem_Awake(CHAR *pChar)
{
    return !evtsystem_IsDown(pChar) ||
           CHARSYSTEM_Revive(pChar, PLAYER_pMainPlayer->nX, PLAYER_pMainPlayer->nY, 10, 0);
}

/* PLACE and its relatives (inlined, name invented) */
static void evtsystem_Place(const EVTCMD *pCmd)
{
    const int bFade = (pCmd->nOp == EVTCMD_PLACE || pCmd->nOp == EVTCMD_PRODUCE) && !(EVTSYSTEM_nInfo & 1);
    CHAR *pChar;

    if (pCmd->nOp == EVTCMD_PRODUCE || pCmd->nOp == EVTCMD_PRODUCE_NOW)
        pChar = CHARSYSTEM_Produce(pCmd->nP, pCmd->nQ);
    else if (pCmd->nOp == EVTCMD_PLACE_HERO)
        pChar = PLAYER_pMainPlayer;
    else
        pChar = EVTSYSTEM_FindCharacterSure(pCmd->nP, pCmd->nQ);
    if (pChar == NULL)
        return;
    pChar->nX = (int16_t)CELL_X(pCmd->nV);
    pChar->nY = (int16_t)CELL_Y(pCmd->nV);
    CHAR_SetDirection(pChar, 0);
    CHAR_SetActionID(pChar, 0, NULL);
    CHAR_SetSituation(pChar, bFade ? CHAR_STATE_FADE_IN : CHAR_STATE_NORMAL);
    CHAR_CheckOnWater(pChar);
}

/* A walk is over: on the cell at once (inlined, name invented) */
static void evtsystem_EndWalk(CHAR *pChar, uint32_t nCell)
{
    CHAR_RemovePath(pChar);
    pChar->nX = (int16_t)CELL_X(nCell);
    pChar->nY = (int16_t)CELL_Y(nCell);
    CHAR_SetActionID(pChar, 0, NULL);
    CHAR_CheckOnWater(pChar);
}

/* 1 when it found a way (inlined, name invented) */
static int evtsystem_BeginWalk(CHAR *pChar, uint32_t nCell)
{
    if (!CHAR_SearchPathAsLocation(pChar, CELL_X(nCell), CELL_Y(nCell), 0))
        return 0;
    CHAR_SetActionID(pChar, 2, NULL);
    return 1;
}

/* The commands below that take time get the frame they are in and return the
 * one to count on from; EVTFRAME_LAST asks for their end and as an answer means
 * that the next call shall be the last. EVTFRAME_DONE: it is over now. */
#define EVTFRAME_LAST (-1)
#define EVTFRAME_DONE (-2)

/* WALK, WALK_AT and WALK_FROM_HERO (inlined, name invented) */
static int evtsystem_Walk(const EVTCMD *pCmd, int nFrame)
{
    CHAR *pChar = pCmd->nOp == EVTCMD_WALK_AT ? CHARSYSTEM_FindByLocation(pCmd->nP, pCmd->nQ)
                                              : EVTSYSTEM_FindCharacterSure(pCmd->nP, pCmd->nQ);

    if (pChar == NULL)
        return EVTFRAME_DONE;
    if (pCmd->nOp == EVTCMD_WALK_FROM_HERO && nFrame == 0) {
        pChar->nX = PLAYER_pMainPlayer->nX;
        pChar->nY = PLAYER_pMainPlayer->nY;
        CHAR_CheckOnWater(pChar);
    }
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    if (nFrame == EVTFRAME_LAST) {
        evtsystem_EndWalk(pChar, pCmd->nV);
        return EVTFRAME_DONE;
    }
    if (nFrame == 0)
        return evtsystem_BeginWalk(pChar, pCmd->nV) ? 0 : EVTFRAME_LAST;
    return pChar->pPath == NULL ? EVTFRAME_LAST : nFrame;
}

/* WALK_FOCUS (inlined, name invented) */
static int evtsystem_WalkFocus(const EVTCMD *pCmd, int nFrame)
{
    CHAR *pChar = EVTSYSTEM_FindCharacterSure(pCmd->nP, pCmd->nQ);

    if (pChar == NULL)
        return EVTFRAME_DONE;
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    if (nFrame == EVTFRAME_LAST) {
        MAP_SetFocus(pChar->nX, pChar->nY); /* before it is moved to the cell (sic) */
        evtsystem_EndWalk(pChar, pCmd->nV);
        return EVTFRAME_DONE;
    }
    if (nFrame == 0)
        return 0;
    if (nFrame == 1)
        return evtsystem_BeginWalk(pChar, pCmd->nV) ? 1 : EVTFRAME_LAST;
    if (pChar->pPath == NULL)
        nFrame = EVTFRAME_LAST;
    MAP_SetFocusMove(pChar->nX, pChar->nY, 12);
    if (MAP_bFocusMove)
        MAP_MoveFocus();
    return nFrame;
}

/* GLIDE_CELL and GLIDE_CHAR (inlined, name invented) */
static int evtsystem_Glide(const EVTCMD *pCmd, int nFrame)
{
    int x = CELL_X(pCmd->nV), y = CELL_Y(pCmd->nV);

    if (pCmd->nOp == EVTCMD_GLIDE_CHAR) {
        const CHAR *pChar = CHARSYSTEM_Find(pCmd->nP, pCmd->nQ);

        if (pChar == NULL)
            return EVTFRAME_DONE;
        x = pChar->nX;
        y = pChar->nY;
    }
    if (nFrame == EVTFRAME_LAST) {
        MAP_SetFocus(x, y);
        return EVTFRAME_DONE;
    }
    if (nFrame == 0)
        MAP_SetFocusMove(x, y, 12);
    else if (!MAP_bFocusMove)
        return EVTFRAME_LAST;
    else
        MAP_MoveFocus();
    return nFrame;
}

/* No text on the screen (inlined, name invented) */
static int evtsystem_EndText(void)
{
    TEXTCTRL2_Initialize(&EVTSYSTEM_TextCtrl);
    EVTSYSTEM_pText = NULL;
    return EVTFRAME_DONE;
}

/* TELL (inlined, name invented): stays until EVTSYSTEM_PressKey */
static int evtsystem_Tell(const EVTCMD *pCmd, int nBuf, int nFrame)
{
    int nWidth;

    EVTSYSTEM_pTeller = CHARSYSTEM_Find(pCmd->nP, pCmd->nQ);
    EVTSYSTEM_nSaveParam[1] = EVTCMD_TELL;
    EVTSYSTEM_nSaveParam[0] = (int)pCmd->nV;
    if (nFrame == EVTFRAME_LAST)
        return evtsystem_EndText();
    if (nFrame != 0)
        return nFrame;
    EVTSYSTEM_pText = pCmd->szText;
    EVTSYSTEM_nTextDataBuf = (uint8_t)nBuf;
    /* PORT: the original has the width of the screen less 412 with a portrait or less 50
     * without, at most 1024 then, and 12 between the lines */
    nWidth = EVTSYSTEMPorting_GetDialogTextWidth(EVTSYSTEM_pTeller);
    EVTSYSTEMPorting_PlaceDialog();
    TEXTCTRL2_Set(&EVTSYSTEM_TextCtrl, EVTSYSTEM_pText, nWidth, (int)GRPX_GetFontHeight(1) * 3 + 12, 6, 0,
                  TEXTCTRL2_PAGE, (int)GRP_procGetPixelFromRGB(0xff, 0xff, 0xff), 1);
    return 0;
}

/* TELL_CENTER and TELL_ENDING (inlined, name invented): fades in for 2 frames
 * and out for 4; between them TELL_CENTER waits for a key */
static int evtsystem_TellCenter(const EVTCMD *pCmd, int nBuf, int nFrame)
{
    const int bEnding = pCmd->nOp == EVTCMD_TELL_ENDING;
    const int nEnd = bEnding ? (int)pCmd->nV : 10;

    EVTSYSTEM_nSaveParam[1] = pCmd->nOp;
    if (bEnding)
        EVTSYSTEM_nSaveParam[2] = nEnd;
    if (nFrame == EVTFRAME_LAST)
        return evtsystem_EndText();
    if (nFrame == 0) {
        EVTSYSTEM_nSaveParam[0] = 0;
        EVTSYSTEM_pText = pCmd->szText;
        EVTSYSTEM_nTextDataBuf = (uint8_t)nBuf;
        TEXTCTRL2_Set(&EVTSYSTEM_TextCtrl, EVTSYSTEM_pText, 360, (int)GRPX_GetScreenHeight(), 4, 1, TEXTCTRL2_PAGE,
                      COLOR_nValue[0], 3);
        return 0;
    }
    if (nFrame > nEnd)
        return EVTFRAME_LAST;
    if (nFrame < 3) {
        EVTSYSTEM_nSaveParam[0] = nFrame * 50;
    } else if (nFrame < nEnd - 4) {
        EVTSYSTEM_nSaveParam[0] = 100;
        return bEnding ? nFrame : nFrame - 1; /* the same frame again */
    } else {
        EVTSYSTEM_nSaveParam[0] = (nEnd - nFrame) * 25;
    }
    return nFrame;
}

/* SHAKE (inlined, name invented) */
static int evtsystem_Shake(int nFrame)
{
    static const int8_t aOffset[6][2] = { { -1, 3 }, { 1, -3 }, { 0, 3 }, { -1, -3 }, { 1, 1 }, { 0, -1 } };

    if (nFrame == 0) {
        EVTSYSTEM_nSaveParam[0] = MAP_nFocusX;
        EVTSYSTEM_nSaveParam[1] = MAP_nFocusY;
    }
    if (nFrame >= 0 && nFrame < 6) {
        MAP_SetFocus(EVTSYSTEM_nSaveParam[0] + aOffset[nFrame][0], EVTSYSTEM_nSaveParam[1] + aOffset[nFrame][1]);
        return nFrame;
    }
    MAP_SetFocus(EVTSYSTEM_nSaveParam[0], EVTSYSTEM_nSaveParam[1]);
    return nFrame == EVTFRAME_LAST ? EVTFRAME_DONE : EVTFRAME_LAST;
}

static int evtsystem_GetPixel(uint32_t nRGB)
{
    return (int)GRP_procGetPixelFromRGB((int)(nRGB >> 16 & 0xff), (int)(nRGB >> 8 & 0xff), (int)(nRGB & 0xff));
}

/* FADE_IN, FADE_OUT and FLASH (inlined, name invented) */
static int evtsystem_Fade(const EVTCMD *pCmd, int nFrame)
{
    if (pCmd->nOp != EVTCMD_FADE_IN)
        EVTSYSTEM_nFillColor = evtsystem_GetPixel(pCmd->nV);
    if (nFrame == EVTFRAME_LAST) {
        EVTSYSTEM_nFillTrans = pCmd->nOp == EVTCMD_FADE_OUT ? 0 : 100;
        return EVTFRAME_DONE;
    }
    if (pCmd->nOp == EVTCMD_FLASH) {
        EVTSYSTEM_nFillTrans = 0;
        return nFrame > 1 ? EVTFRAME_LAST : nFrame;
    }
    if (pCmd->nOp == EVTCMD_FADE_IN) {
        EVTSYSTEM_nFillTrans += 10;
        if (EVTSYSTEM_nFillTrans < 100)
            return nFrame;
        EVTSYSTEM_nFillTrans = 100;
    } else {
        EVTSYSTEM_nFillTrans -= 10;
        if (EVTSYSTEM_nFillTrans > 0)
            return nFrame;
        EVTSYSTEM_nFillTrans = 0;
    }
    return EVTFRAME_LAST;
}

/* A message box with nText made with szArg (inlined, name invented); 0 when
 * there is no memory */
static int evtsystem_ShowMessage(int nText, const char *szArg)
{
    char *szMessage = MEM_Malloc(MESSAGE_SIZE);

    if (szMessage == NULL)
        return 0;
    snprintf(szMessage, MESSAGE_SIZE, MEMORYTEXT_GetText(TEXTDATABASE_GET(nText)->nText), szArg);
    UIPopupMsg_CreateOK(szMessage, UTIL_TEXT_FREE, UIPOPUPMSG_BANNER, NULL, 0);
    return 1;
}

/* JOIN (inlined, name invented) */
static int evtsystem_Join(const EVTCMD *pCmd, int nFrame)
{
    CHAR *pChar;

    if (nFrame != 0)
        return nFrame == EVTFRAME_LAST ? EVTFRAME_DONE : nFrame;
    pChar = EVTSYSTEM_FindScenarioMercenary(pCmd->nP, pCmd->nQ);
    if (pChar == NULL)
        return EVTFRAME_DONE;
    if (PARTY_IncludeEvent(pChar)) {
        CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
        if (pCmd->nV == 1)
            evtsystem_ShowMessage(TEXTDATA_JOINED, CHAR_GetName(pChar));
    }
    return EVTFRAME_LAST;
}

/* ITEM (inlined, name invented): on the ground when the bags are full */
static void evtsystem_GiveItem(int nItemID, int nCount)
{
    const ITEM *pItem;
    char szName[256]; /* PORT: 64 in the original */

    if (!INVEN_SaveItemData(nItemID, nCount)) {
        MAPITEMSYSTEM_CreateItem(nItemID, nCount, PLAYER_pMainPlayer->nX, PLAYER_pMainPlayer->nY);
        return;
    }
    pItem = INVEN_FindItem(nItemID);
    if (pItem != NULL)
        evtsystem_ShowMessage(TEXTDATA_GOT_ITEM, ITEM_GetName(pItem, szName));
}

/* EQUIP (inlined, name invented) */
static void evtsystem_Equip(CHAR *pChar, int nItemID)
{
    const int nSlot = ITEMCLASSBASE_GET(ITEMDATABASE_GET(nItemID)->nItemClass)->nEquipSlot;
    ITEM *pItem = CHAR_GetEquipItem(pChar, nSlot);

    if (pItem != NULL && !CHAR_UnequipItemToInven(pChar, nSlot))
        MAPITEMSYSTEM_Add(pItem, pChar->nX, pChar->nY);
    pItem = ITEMSYSTEM_CreateItem(nItemID);
    if (pItem != NULL)
        CHAR_SetEquipItem(pChar, nSlot, pItem);
}

/* UNEQUIP (inlined, name invented) */
static void evtsystem_Unequip(CHAR *pChar, int nItemID)
{
    for (int i = 0; i < CHAR_EQUIP_COUNT; i++) {
        ITEM *pItem = CHAR_GetEquipItem(pChar, i);

        if (pItem != NULL && ITEM_GetID(pItem) == nItemID) {
            CHAR_SetEquipItem(pChar, i, NULL);
            ITEMPOOL_Free(pItem);
        }
    }
}

/* MAP (inlined, name invented) */
static void evtsystem_ChangeMap(const EVTCMD *pCmd)
{
    /* PORT: offline, a game loaded on the first map came here with TUTORIAL_2 */
    const int bFirstMap = MAP_nID == 0 && tutorialstate == TUTORIAL_NONE && PLAYER_pMainPlayer != NULL &&
                          PLAYER_pMainPlayer->nLevel < 3;

    if ((tutorialstate >= TUTORIAL_1 && tutorialstate <= TUTORIAL_3) || bFirstMap) {
        tutorialstate = TUTORIAL_4;
        tutorialdraw = 1;
    }
    if (MAP_nID != -1) {
        ITEMLOCSYSTEM_Save();
        GAME_ChangeMap();
    }
    MAP_Load(pCmd->nQ, 0);
    AUTOSAVE_Request(); /* PORT */
    HATESYSTEM_Initialize();
    if (EVTSYSTEM_nInfo & 1)
        EVTSYSTEM_SetState(EVTSTATE_SKIP_MAP);
    CHARSYSTEM_LoadResourceAll();
    CHARSYSTEM_UpdateTownAll();
    if (pCmd->nP == 1)
        INSTANTMSGSYSTEM_Add(3, MEMORYTEXT_GetText(MAPINFOBASE_GET(pCmd->nQ)->nNameText), 0, 0, 5, 21, 0, NULL);
    CHARSYSTEM_RemoveEffectAll();
}

/* REPLACE_OBJECT (inlined, name invented) */
static void evtsystem_ReplaceObject(const EVTCMD *pCmd)
{
    CHAR *pChar = CHARSYSTEM_Produce(pCmd->nP, pCmd->nQ);
    CHAR *pObject = EVTSYSTEM_pObject;

    if (pChar == NULL || pObject == NULL)
        return;
    pChar->nX = pObject->nX;
    pChar->nY = pObject->nY;
    CHAR_SetDirection(pChar, (int8_t)pObject->nDirection);
    CHARSYSTEM_Die(pObject);
    CHAR_CheckOnWater(pChar);
}

/* CLEAR_QUESTS (inlined, name invented) */
static void evtsystem_ClearQuests(void)
{
    for (int i = 0; i < QUESTSYSTEM_POOL_SIZE; i++) {
        QUEST *pQuest = &QUESTSYSTEM_pPool[i];
        const int nGroup = QUEST_GetGroupID(pQuest);

        /* QUESTSYSTEM_ChangeQuestState moves the last quest to this place */
        if (nGroup != -1 && !(QUESTGROUPBASE_GET(nGroup)->nFlags & 1) && QUESTSYSTEM_pState[pQuest->nID] != 0) {
            QUESTSYSTEM_RemoveQuestItem(pQuest->nID);
            QUESTSYSTEM_ChangeQuestState(pQuest->nID, 0);
            i--;
        }
    }
    MAPSYSTEM_LoadQuestLink();
}

/* The commands for one character that are over at once; it is looked for on the
 * map only (inlined, name invented) */
static void evtsystem_RunOnMapChar(const EVTCMD *pCmd)
{
    CHAR *pChar = CHARSYSTEM_Find(pCmd->nP, pCmd->nQ);
    CHAR *pWho;
    ACT *pAct;

    if (pChar == NULL)
        return;
    switch (pCmd->nOp) {
    case EVTCMD_FOCUS_TO:
        MAP_SetFocus(pChar->nX, pChar->nY);
        break;
    case EVTCMD_EFFECT:
        CHAR_AddEffect(pChar, pChar, (int)pCmd->nV);
        break;
    case EVTCMD_EFFECT_OFF:
        CHAR_RemoveEffect(pChar, (int)pCmd->nV);
        break;
    case EVTCMD_ACTION:
        pAct = pCmd->nV == 5 ? CHAR_GetDefaultAttack(pChar) : CHAR_FindActionSure(pChar, (int)pCmd->nV);
        if (pAct != NULL)
            CHAR_SetActionForEvent(pChar, pAct);
        break;
    case EVTCMD_VANISH:
    case EVTCMD_REMOVE:
        if (pCmd->nOp == EVTCMD_VANISH && !(EVTSYSTEM_nInfo & 1))
            CHAR_SetSituation(pChar, CHAR_STATE_FADE_OUT);
        else
            CHARSYSTEM_Remove(pChar);
        break;
    case EVTCMD_HATE:
        pWho = CHARSYSTEM_FindByLocation(CELL_X(pCmd->nV), CELL_Y(pCmd->nV));
        if (pWho != NULL)
            HATESYSTEM_Add(pWho, pChar, 100);
        break;
    case EVTCMD_LEAVE:
        PARTY_ExcludeEvent(pChar);
        break;
    default:
        break;
    }
}

/* ... and those that make the character when it is not there (inlined, name
 * invented) */
static void evtsystem_RunOnChar(const EVTCMD *pCmd)
{
    CHAR *pChar = pCmd->nOp == EVTCMD_BALLOON ? EVTSYSTEM_FindCharacterSure(pCmd->nP, pCmd->nQ)
                                              : EVTSYSTEM_FindCharacter(pCmd->nP, pCmd->nQ);

    if (pChar == NULL)
        return;
    switch (pCmd->nOp) {
    case EVTCMD_DIRECTION:
        CHAR_SetDirection(pChar, (int)pCmd->nV);
        break;
    case EVTCMD_BALLOON:
        INSTANTMSGSYSTEM_Add(2, pCmd->szText, 0, 0, 0, 30, 0, pChar);
        break;
    case EVTCMD_HERO:
        PARTY_ExcludeEvent(PLAYER_pMainPlayer);
        CHARSYSTEM_Remove(PLAYER_pMainPlayer);
        PLAYER_SetMainPlayer(pChar);
        break;
    case EVTCMD_TEAM:
        pChar->nTeam = (uint8_t)pCmd->nV;
        break;
    case EVTCMD_LOSE_LIFE:
        CHAR_AddLife(pChar, -(int)pCmd->nV);
        break;
    case EVTCMD_EQUIP:
        evtsystem_Equip(pChar, (int)pCmd->nV);
        break;
    case EVTCMD_UNEQUIP:
        evtsystem_Unequip(pChar, (int)pCmd->nV);
        break;
    case EVTCMD_LEVEL:
        if (pChar != PLAYER_pMainPlayer)
            CHAR_SetLevel(pChar, PLAYER_pMainPlayer->nLevel - 2);
        break;
    default:
        break;
    }
}

/* The other commands that are over at once (inlined, name invented) */
static void evtsystem_RunInstant(const EVTCMD *pCmd)
{
    const int nP = pCmd->nP, nQ = pCmd->nQ;
    const uint32_t nV = pCmd->nV;
    const char *szText;
    ITEM *pItem;
    CHAR *pChar;

    switch (pCmd->nOp) {
    case EVTCMD_FOCUS_CELL:
        MAP_SetFocus(CELL_X(nV), CELL_Y(nV));
        break;
    case EVTCMD_MAP:
        evtsystem_ChangeMap(pCmd);
        break;
    case EVTCMD_FILL:
        EVTSYSTEM_nFillTrans = (int16_t)(nP > 99 ? 100 : nP);
        EVTSYSTEM_nFillColor = evtsystem_GetPixel(nV);
        break;
    case EVTCMD_TIP:
        szText = MEMORYTEXT_GetText(TIPBASE_GET(nV)->nText);
        if (szText != NULL)
            INSTANTMSGSYSTEM_Add(1, szText, 80, 0, INSTANTMSGSYSTEM_nTipCount * 90, 80, 0, NULL);
        break;
    case EVTCMD_ITEM:
        evtsystem_GiveItem(nQ, nP);
        break;
    case EVTCMD_REPLACE_OBJECT:
        evtsystem_ReplaceObject(pCmd);
        break;
    case EVTCMD_QUEST_EVENT:
        QUESTSYSTEM_OnEvent(QUESTSYSTEM_EVENT_CHANGE, nQ, (int)nV);
        break;
    case EVTCMD_OBJECT:
        EVTSYSTEM_nObjectType = (int8_t)nP;
        EVTSYSTEM_nObjectID = (int16_t)nQ;
        break;
    case EVTCMD_CHARLOC_ADD:
        CHARLOCSYSTEM_Add(EVTSYSTEM_nObjectType, EVTSYSTEM_nObjectID, nQ, (int)(nV >> 8 & 0xff), (int)(nV & 0xff),
                          nP);
        break;
    case EVTCMD_CHARLOC_REMOVE:
        CHARLOCSYSTEM_RemoveSlot(CHARLOCSYSTEM_Find(nP, nQ));
        break;
    case EVTCMD_REMOVE_ID:
        CHARSYSTEM_RemoveByID(nP, nQ);
        break;
    case EVTCMD_TRASH_ADD:
        MAPTRASHSYSTEM_Add((int)nV, nP, nQ);
        break;
    case EVTCMD_TRASH_REMOVE:
        MAPTRASHSYSTEM_Remove((int)nV, nP, nQ);
        break;
    case EVTCMD_DROP:
        pItem = ITEMSYSTEM_CreateItem(nQ);
        if (pItem != NULL)
            MAPITEMSYSTEM_Add(pItem, CELL_X(nV), CELL_Y(nV));
        break;
    case EVTCMD_MAPEFFECT_ON:
        MAP_SetEffect(1);
        break;
    case EVTCMD_MAPEFFECT_OFF:
        MAP_SetEffect(0);
        break;
    case EVTCMD_CHOICE:
        UICHOICE_nID = (int16_t)nP;
        break;
    case EVTCMD_COLOR:
        EVTSYSTEM_nDisplayColor = evtsystem_GetPixel(nV);
        EVTSYSTEM_nDisplayAlpha = (int8_t)nQ;
        break;
    case EVTCMD_COLOR_OFF:
        EVTSYSTEM_nDisplayColor = -1;
        EVTSYSTEM_nDisplayAlpha = 0;
        break;
    case EVTCMD_SOUND:
        if (SOUNDINFOBASE_GET(nQ)->nFlags & 1) {
            SOUNDSYSTEM_SetBGM(nQ, 0);
            MAP_nBGM = (uint8_t)nQ;
        } else {
            SOUNDSYSTEM_Play(nQ);
        }
        break;
    case EVTCMD_SILENCE:
        SOUNDSYSTEM_StopAll();
        MAP_nBGM = 0xff;
        break;
    case EVTCMD_NAMEHIDE_ADD:
        NAMEHIDESYSTEM_Add(nP, nQ);
        break;
    case EVTCMD_NAMEHIDE_REMOVE:
        NAMEHIDESYSTEM_RemoveSlot(NAMEHIDESYSTEM_Find(nP, nQ));
        break;
    case EVTCMD_EVENT:
        EVTSYSTEM_SetEventState(nQ, nP);
        break;
    case EVTCMD_BUFF:
        for (int i = 0; i < PARTY_MAX; i++) {
            pChar = PARTY_GetMember(i);
            if (pChar != NULL)
                CHAR_CreateBuff(pChar, pChar, nQ, nP);
        }
        break;
    case EVTCMD_TAKE:
        if (nQ != 0)
            INVEN_RemoveItemData(nQ, (int)nV);
        else if (!INVEN_MinusMoney((int)nV))
            INVEN_SetMoney(0);
        break;
    case EVTCMD_RANDOM_BOSS:
        pChar = CHARSYSTEM_ProduceRandomBoss();
        if (pChar != NULL) {
            pChar->nX = (int16_t)CELL_X(nV);
            pChar->nY = (int16_t)CELL_Y(nV);
            CHAR_CheckOnWater(pChar);
        }
        break;
    case EVTCMD_FIGHT:
        if (nP)
            PLAYER_pMainPlayer->nTownFlags &= (uint8_t)~CHAR_TOWNFLAG_TOWN;
        else
            PLAYER_pMainPlayer->nTownFlags |= CHAR_TOWNFLAG_TOWN;
        break;
    case EVTCMD_SAVE:
        if (nV <= 1)
            SAVE_bSaveFlag = (uint8_t)nV;
        break;
    case EVTCMD_CLEAR_QUESTS:
        evtsystem_ClearQuests();
        break;
    case EVTCMD_EFFECT_CELL:
        EFFECTSYSTEM_AddEffectEx(nQ, (int16_t)CELL_X(nV), (int16_t)CELL_Y(nV), 0, 0);
        break;
    default: /* 0x13, 0x14, 0x1c, 0x1d, 0x36, 0x37: nothing */
        break;
    }
}

/* Runs a frame of a command (the switch of EVTSYSTEM_Process, name invented) */
static int evtsystem_RunCommand(const EVTCMD *pCmd, int nBuf, int nFrame)
{
    CHAR *pChar;

    switch (pCmd->nOp) {
    case EVTCMD_PLACE:
    case EVTCMD_PRODUCE:
    case EVTCMD_PLACE_NOW:
    case EVTCMD_PRODUCE_NOW:
    case EVTCMD_PLACE_2B:
    case EVTCMD_PLACE_HERO:
        evtsystem_Place(pCmd);
        break;
    case EVTCMD_WALK:
    case EVTCMD_WALK_AT:
    case EVTCMD_WALK_FROM_HERO:
        return evtsystem_Walk(pCmd, nFrame);
    case EVTCMD_WALK_FOCUS:
        return evtsystem_WalkFocus(pCmd, nFrame);
    case EVTCMD_GLIDE_CELL:
    case EVTCMD_GLIDE_CHAR:
        return evtsystem_Glide(pCmd, nFrame);
    case EVTCMD_TELL:
        return evtsystem_Tell(pCmd, nBuf, nFrame);
    case EVTCMD_TELL_CENTER:
    case EVTCMD_TELL_ENDING:
        return evtsystem_TellCenter(pCmd, nBuf, nFrame);
    case EVTCMD_MESSAGE:
        EVTSYSTEM_nTextDataBuf = (uint8_t)nBuf;
        UIPopupMsg_CreateOK(pCmd->szText, UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, NULL, 0);
        return evtsystem_EndText();
    case EVTCMD_SHAKE:
        return evtsystem_Shake(nFrame);
    case EVTCMD_FADE_IN:
    case EVTCMD_FADE_OUT:
    case EVTCMD_FLASH:
        return evtsystem_Fade(pCmd, nFrame);
    case EVTCMD_WAIT:
        return nFrame != EVTFRAME_LAST && nFrame < (int)pCmd->nV ? nFrame : EVTFRAME_DONE;
    case EVTCMD_JOIN:
        return evtsystem_Join(pCmd, nFrame);
    case EVTCMD_QUEST:
        if (nFrame != 0)
            return nFrame == EVTFRAME_LAST ? EVTFRAME_DONE : nFrame;
        if (pCmd->nQ < QUESTINFOBASE_nRecordCount)
            QUESTSYSTEM_ChangeQuestState(pCmd->nQ, pCmd->nP);
        return EVTFRAME_LAST;
    case EVTCMD_FOCUS_CHAR:
        pChar = CHARSYSTEM_Find(pCmd->nP, pCmd->nQ);
        if (pChar != NULL)
            EVTSYSTEM_pFocusChar = pChar;
        break;
    case EVTCMD_FOCUS_TO:
    case EVTCMD_EFFECT:
    case EVTCMD_EFFECT_OFF:
    case EVTCMD_ACTION:
    case EVTCMD_VANISH:
    case EVTCMD_REMOVE:
    case EVTCMD_HATE:
    case EVTCMD_LEAVE:
        evtsystem_RunOnMapChar(pCmd);
        break;
    case EVTCMD_DIRECTION:
    case EVTCMD_BALLOON:
    case EVTCMD_HERO:
    case EVTCMD_TEAM:
    case EVTCMD_LOSE_LIFE:
    case EVTCMD_EQUIP:
    case EVTCMD_UNEQUIP:
    case EVTCMD_LEVEL:
        evtsystem_RunOnChar(pCmd);
        break;
    default:
        evtsystem_RunInstant(pCmd);
        break;
    }
    return EVTFRAME_DONE;
}

/* EVTCMD_JUMP; 1 when the other event has begun (inlined, name invented) */
static int evtsystem_Jump(int nEvent)
{
    if (EVTSYSTEM_nInfo & 1)
        SURFACE_nType = SURFACE_NONE;
    EVTSYSTEM_UnloadEvent();
    if (!EVTSYSTEM_LoadEvent(nEvent))
        return 0;
    EVTSYSTEM_SetState(EVTSTATE_RUN);
    return 1;
}

/* The next command, or a group of them, goes to pDataBuf; 0 at the end of the
 * event (inlined, name invented) */
static int evtsystem_FetchCommands(void)
{
    const EVTCMD *pData = EVTSYSTEM_pData;

    if (EVTSYSTEM_nIndex >= EVTSYSTEM_nDataCount)
        return 0;
    if (pData[EVTSYSTEM_nIndex].nOp == EVTCMD_GROUP) {
        for (EVTSYSTEM_nIndex++; EVTSYSTEM_nIndex < EVTSYSTEM_nDataCount; EVTSYSTEM_nIndex++) {
            const EVTCMD *pCmd = &pData[EVTSYSTEM_nIndex];

            if (pCmd->nOp == EVTCMD_GROUP)
                continue;
            if (pCmd->nOp == EVTCMD_GROUP_END) {
                EVTSYSTEM_nIndex++;
                break;
            }
            if (!EVTSYSTEM_AddDataBuf(pCmd))
                break;
        }
    } else if (pData[EVTSYSTEM_nIndex].nOp == EVTCMD_GROUP_END) {
        EVTSYSTEM_nIndex++;
    } else {
        EVTSYSTEM_AddDataBuf(&pData[EVTSYSTEM_nIndex++]);
    }
    return 1;
}

/* A frame of the commands in pDataBuf; 1 when all are over (inlined, name
 * invented) */
static int evtsystem_RunCommands(void)
{
    int nDone = 0;

    for (int i = 0; i < EVTSYSTEM_nDataBufSize; i++) {
        const EVTCMD *pCmd = EVTSYSTEM_pDataBuf[i];
        int nFrame = EVTSYSTEM_nDataBufFrame[i];

        if (pCmd == NULL) {
            nDone++;
            continue;
        }
        if (EVTSYSTEM_nInfo & 1) {
            const int nFlags = EVTCMDBASE_GET(pCmd->nOp)->nFlags;

            if (nFlags & EVTCMD_FLAG_FAST) {
                if (!(nFlags & EVTCMD_FLAG_NEEDED) && nFrame == 0) {
                    EVTSYSTEM_pDataBuf[i] = NULL;
                    nDone++;
                    continue;
                }
                nFrame = EVTFRAME_LAST;
            }
        }
        if (pCmd->nOp == EVTCMD_JUMP) {
            if (evtsystem_Jump(pCmd->nQ))
                return 0; /* the buffer is empty now */
            /* PORT: the original goes on with the event it has just freed */
            EVTSYSTEM_nDataCount = 0;
            return 1;
        }
        nFrame = evtsystem_RunCommand(pCmd, i, nFrame);
        if (nFrame == EVTFRAME_DONE) {
            EVTSYSTEM_pDataBuf[i] = NULL;
            nDone++;
        } else {
            EVTSYSTEM_nDataBufFrame[i] = nFrame == EVTFRAME_LAST ? EVTFRAME_LAST : nFrame + 1;
        }
    }
    return nDone >= EVTSYSTEM_nDataBufSize;
}

/* The commands of a frame: those that are over at once make room for the next
 * (inlined, name invented) */
static void evtsystem_Run(void)
{
    for (;;) {
        if (EVTSYSTEM_nDataBufSize == 0 && !evtsystem_FetchCommands()) {
            EVTSYSTEM_SetState(EVTSYSTEM_nInfo & 1 ? EVTSTATE_SKIP_END : EVTSTATE_BAR_CLOSE);
            return;
        }
        if (EVTSYSTEM_nDataBufSize == 0) /* an empty group takes a frame */
            return;
        if (!evtsystem_RunCommands())
            return;
        EVTSYSTEM_ClearDataBuf();
    }
}

/* EVTSTATE_BAR_CLOSE (inlined, name invented): waits until the party is gone */
static void evtsystem_CloseBar(void)
{
    int bGone = 1;

    if (MAP_bFocusMove)
        MAP_MoveFocus();
    if (!(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_INPLAY)) {
        for (int i = 0; i < PARTY_MAX; i++) {
            const CHAR *pChar = evtsystem_GetFollower(i);

            if (pChar != NULL && pChar->nState == CHAR_STATE_VANISH)
                bGone = 0;
        }
    }
    if (!EVTUI_ProcessFrame(0) && !MAP_bFocusMove && bGone)
        EVTSYSTEM_SetState(EVTSTATE_PARTY);
}

/* EVTSTATE_READY (inlined, name invented) */
static void evtsystem_ProcessReady(void)
{
    if (tutorialstate == TUTORIAL_BARRICADE) {
        tutorialstate = Tutorialgetstate();
        t_barricadesaveinfo = 1;
    }
    if (!t_inappitemsaveinfo && EVTSYSTEM_nID == EVENT_PRISON) {
        if (tutorialstate != TUTORIAL_INAPP_ITEM) {
            Tutorialaddstate(tutorialstate);
            tutorialstate = TUTORIAL_INAPP_ITEM;
        }
        tutorialdraw = 1;
    }
    EVTSYSTEM_nState =
        EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_INPLAY ? EVTSTATE_RUN : EVTSTATE_BAR_OPEN;
}

/* 0x001ac7a8 size 6932. PORT: the original also prints the text of each command
 * into a buffer that nobody reads. */
void EVTSYSTEM_Process(void)
{
    switch (EVTSYSTEM_nState) {
    case EVTSTATE_READY:
        evtsystem_ProcessReady();
        break;
    case EVTSTATE_BAR_OPEN:
        if (!EVTUI_ProcessFrame(1))
            EVTSYSTEM_nState = EVTSTATE_RUN;
        break;
    case EVTSTATE_BAR_CLOSE:
        evtsystem_CloseBar();
        break;
    case EVTSTATE_PARTY:
        EVTSYSTEM_SetState(EVTSTATE_END);
        break;
    case EVTSTATE_SKIP:
        if (SURFACE_nType == SURFACE_NONE) {
            SURFACE_Command(SURFACE_BLACK, (int)0xff000000, 0);
            EVTSYSTEM_nState = EVTSTATE_RUN;
        }
        break;
    case EVTSTATE_SKIP_END:
        if (SURFACE_nType == SURFACE_NONE)
            EVTSYSTEM_SetState(EVTSTATE_END);
        break;
    case EVTSTATE_SKIP_MAP:
        if (SURFACE_nType == SURFACE_NONE)
            EVTSYSTEM_nState = EVTSTATE_RUN;
        break;
    default:
        evtsystem_Run();
        break;
    }
}

/* ---- people ----------------------------------------------------------------------------------- */

/* A mercenary who is not on this map, from the save file (inlined, name
 * invented): slots nFirst up to nEnd */
static CHAR *evtsystem_LoadMercenary(int nType, int nID, int nFirst, int nEnd)
{
    for (int i = nFirst; i < nEnd; i++) {
        const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[i];

        if ((pSlot->nFlags & MERCENARYSLOT_USED) && pSlot->nType == nType && pSlot->nID == nID) {
            CHAR *pChar = SAVE_LoadCharacterDirect(GAMEINFO_nActiveSlot, i);

            if (pChar != NULL) {
                pChar->nMercenarySlot = (int8_t)i;
                return pChar;
            }
        }
    }
    return NULL;
}

/* 0x001ae2bc size 408 */
CHAR *EVTSYSTEM_FindCharacter(int nType, int nID)
{
    CHAR *pChar = CHARSYSTEM_Find(nType, nID);

    if (pChar == NULL)
        pChar = evtsystem_LoadMercenary(nType, nID, 1, MERCENARYSYSTEM_SLOT_COUNT);
    if (pChar != NULL)
        return pChar;
    if (nType == CHAR_TYPE_NPC && NPCINFOBASE_GET(nID)->nFlags & 4) /* somebody of the story */
        return EVTSYSTEM_FindScenarioMercenary(nType, nID);
    pChar = CHARSYSTEM_Produce(nType, nID);
    if (pChar != NULL) /* PORT: this check */
        pChar->nEventState = 2;
    return pChar;
}

/* 0x001ae454 size 116 */
CHAR *EVTSYSTEM_FindCharacterSure(int nType, int nID)
{
    CHAR *pChar = EVTSYSTEM_FindCharacter(nType, nID);

    return pChar != NULL && evtsystem_Awake(pChar) ? pChar : NULL;
}

/* 0x001ae4c8 size 232 */
CHAR *EVTSYSTEM_FindScenarioMercenary(int nType, int nID)
{
    CHAR *pChar;

    if (nType != CHAR_TYPE_NPC)
        return NULL;
    pChar = CHARSYSTEM_Find(nType, nID);
    if (pChar == NULL)
        pChar = evtsystem_LoadMercenary(nType, nID, MERCENARYSYSTEM_nSlotCount - 2, MERCENARYSYSTEM_nSlotCount);
    if (pChar == NULL) {
        pChar = MERCENARYSYSTEM_MakeScenarioMercenary(nID);
        if (pChar != NULL)
            pChar->nEventState = 2;
    }
    return pChar;
}

/* ---- keys ---------------------------------------------------------------------------------------- */

/* 0x001af99c size 496 */
void EVTSYSTEM_PressKey(int nCode)
{
    int *pnFrame = &EVTSYSTEM_nDataBufFrame[EVTSYSTEM_nTextDataBuf];

    if (EVTSYSTEM_nInfo & 1)
        return;
    if (KEYSET_HasCodeImpl(nCode, KEYSET_BACK) && !(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_NOSKIP)) {
        EVTSYSTEM_nInfo |= 1;
        EVTSYSTEM_SetState(EVTSTATE_SKIP);
        INSTANTSYSTEM_DestroyType(2);
        GAMESTATE_wasEventSkipped = 1;
        return;
    }
    if (EVTSYSTEM_pText == NULL || !KEYSET_HasCodeImpl(nCode, KEYSET_OK))
        return;
    switch (EVTSYSTEM_nSaveParam[1]) {
    case EVTCMD_TELL_ENDING:
        *pnFrame = *pnFrame < EVTSYSTEM_nSaveParam[2] - 4 ? EVTSYSTEM_nSaveParam[2] - 4 : EVTFRAME_LAST;
        break;
    case EVTCMD_TELL_CENTER:
        *pnFrame = *pnFrame < 6 ? 6 : EVTFRAME_LAST;
        break;
    case EVTCMD_TELL:
        if (!EVTSYSTEM_TextCtrl.bDone)
            EVTSYSTEM_TextCtrl.bDone = 1;
        else if (EVTSYSTEM_TextCtrl.nCurrentPage + 1 < EVTSYSTEM_TextCtrl.nPageCount)
            TEXTCTRL2_MoveNextPage(&EVTSYSTEM_TextCtrl);
        else
            *pnFrame = EVTFRAME_LAST;
        break;
    default:
        break;
    }
}
