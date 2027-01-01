/* npc.c - NPCTASK, NPCTASKLIST, NPCSYSTEM and NPCBOX: what an NPC has to offer. */
#include "game/event/npc.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/char/charsystem.h"
#include "game/char/player.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/snasys_draw.h"
#include "game/event/materialseller.h"
#include "game/event/storyway.h"
#include "game/event/quest.h"
#include "game/event/trial.h"
#include "game/item/armortrait.h"
#include "game/sgl/grp.h"
#include "game/sys/color.h"
#include "game/sys/memorytext.h"

#define TASKTEXT_SIZE 0x40

#define NPCINFO_SHARED_FUNCTION 8    /* NPCINFOBASE nFlags: a sold function ... */
#define NPC_SHARED_FUNCTION     0x1e /* ... that of this NPC */
#define NPCFUNC_SHOW_LIST       1    /* NPCFUNCBASE nFlags: never at once */
#define INFOSTATE_NEW_QUEST     3    /* CHARSYSTEM_GetInfoStateFromQuest */

uint8_t  NPCTASKLIST_nCount;
uint8_t  NPCTASKLIST_nIndex;
NPCTASK *NPCTASKLIST_pData;
const char *NPCTASKLIST_pDescText;
uint8_t  NPCTASKLIST_nSelectedType;
uint16_t NPCTASKLIST_nSelectedID;

int16_t    NPCBOX_nFrameW, NPCBOX_nFrameH, NPCBOX_nFrameBX, NPCBOX_nFrameBY;
SCROLLTEXT NPCBOX_scrollText;

/* ---- NPCTASK ------------------------------------------------------------------------ */

/* 0x001d2708 size 16 */
void NPCTASK_Initialize(NPCTASK *pTask)
{
    if (pTask == NULL)
        return;
    pTask->nTextFlag = 0;
    pTask->szText = NULL;
}

/* 0x001d2718 size 52 */
void NPCTASK_Destroy(NPCTASK *pTask)
{
    if (pTask == NULL)
        return;
    UTIL_ReleaseText(&pTask->szText, pTask->nTextFlag);
    NPCTASK_Initialize(pTask);
}

/* 0x001d274c size 100 */
int NPCTASK_GetIcon(const NPCTASK *pTask)
{
    static const int anQuestIcon[] = { 0x10, 0x17, 0x13 }; /* 0xb3cf0: by state */

    if (pTask == NULL)
        return -1;
    switch (pTask->nType) {
    case NPCTASK_QUEST:
        return QUESTSYSTEM_pState[pTask->nID] < 3 ? anQuestIcon[QUESTSYSTEM_pState[pTask->nID]] : -1;
    case NPCTASK_FUNCTION:
        return 0x18;
    case NPCTASK_2:
    case NPCTASK_USE_ITEM:
    case NPCTASK_OBJECT:
        return 0x16;
    default:
        return -1;
    }
}

/* ---- NPCTASKLIST ------------------------------------------------------------------------ */

/* 0x001d29d8 size 148 */
int NPCTASKLIST_AddEx(int nType, int nID, char *szText, int nTextFlag)
{
    NPCTASK *pTask;

    if (NPCTASKLIST_nCount >= NPCTASKLIST_MAX)
        return 0;
    pTask = &NPCTASKLIST_pData[NPCTASKLIST_nCount];
    if (!UTIL_CopyText(&pTask->szText, szText, (unsigned)nTextFlag))
        return 0;
    pTask->nType = (uint8_t)nType;
    pTask->nID = (uint16_t)nID;
    pTask->nTextFlag = (uint8_t)nTextFlag;
    NPCTASKLIST_nCount++;
    return 1;
}

/* AddEx that releases a text it could not take (inlined, name invented) */
static int npctasklist_AddText(int nType, int nID, char *szText, int nTextFlag)
{
    if (szText == NULL)
        return 0;
    if (NPCTASKLIST_AddEx(nType, nID, szText, nTextFlag))
        return 1;
    UTIL_ReleaseText(&szText, (unsigned)nTextFlag);
    return 0;
}

/* 0x001d27b0 size 552: nID of NPCTASK_USE_ITEM is a QUESTCOMPLETEBASE row */
int NPCTASKLIST_Add(int nType, int nID)
{
    int nNPCID;
    char *szText;

    switch (nType) {
    case NPCTASK_QUEST:
        return npctasklist_AddText(nType, nID, (char *)MEMORYTEXT_GetText(QUESTINFOBASE_GET(nID)->nNameText), 0);
    case NPCTASK_FUNCTION:
        return npctasklist_AddText(nType, nID, (char *)MEMORYTEXT_GetText(NPCFUNCBASE_GET(nID)->nNameText), 0);
    case NPCTASK_OBJECT:
        return npctasklist_AddText(nType, nID, (char *)MEMORYTEXT_GetText(QUESTOBJECTCHANGEBASE_GET(nID)->nMenuText), 0);
    case NPCTASK_USE_ITEM:
        nNPCID = QUESTCOMPLETEBASE_GET(nID)->nItemID;
        szText = MEM_Malloc(TASKTEXT_SIZE);
        if (szText == NULL)
            return 0;
        /* "use on %s", in Korean in every language (sic) */
        snprintf(szText, TASKTEXT_SIZE, "%s\xec\x97\x90\xea\xb2\x8c \xec\x82\xac\xec\x9a\xa9",
                 MEMORYTEXT_GetText(NPCINFOBASE_GET(nNPCID)->nNameText));
        return npctasklist_AddText(nType, nNPCID, szText, UTIL_TEXT_FREE);
    default:
        return 0;
    }
}

/* 0x001d2a6c size 48 */
NPCTASK *NPCTASKLIST_GetSlot(int nIndex)
{
    return nIndex >= 0 && nIndex < NPCTASKLIST_nCount ? &NPCTASKLIST_pData[nIndex] : NULL;
}

/* 0x001d2a9c size 28 */
void NPCTASKLIST_SetSelectedTask(int nType, int nID)
{
    NPCTASKLIST_nSelectedType = (uint8_t)nType;
    NPCTASKLIST_nSelectedID = (uint16_t)nID;
}

/* 0x001d2ab8 size 148 */
int NPCTASKLIST_Create(void)
{
    NPCTASKLIST_nCount = 0;
    NPCTASKLIST_nIndex = 0;
    NPCTASKLIST_SetSelectedTask(0, 0);
    NPCTASKLIST_pDescText = NULL;
    NPCTASKLIST_pData = MEM_Malloc(NPCTASKLIST_MAX * sizeof(NPCTASK));
    if (NPCTASKLIST_pData == NULL)
        return 0;
    for (int i = 0; i < NPCTASKLIST_MAX; i++)
        NPCTASK_Initialize(&NPCTASKLIST_pData[i]);
    return 1;
}

/* 0x001d2b4c size 168. PORT: the original passes the description to MEM_Free,
 * although it lies inside MEMORYTEXT; here it is only forgotten. */
void NPCTASKLIST_Destroy(void)
{
    NPCTASKLIST_pDescText = NULL;
    if (NPCTASKLIST_pData != NULL) {
        for (int i = 0; i < NPCTASKLIST_MAX; i++)
            NPCTASK_Destroy(&NPCTASKLIST_pData[i]);
        MEM_Free(NPCTASKLIST_pData);
        NPCTASKLIST_pData = NULL;
    }
    NPCTASKLIST_nCount = 0;
    NPCTASKLIST_nIndex = 0;
}

/* 0x001d2bf4 size 180: 1 when the task is a quest with something to say. The
 * text it looks up goes nowhere (sic). */
int NPCTASKLIST_MakeDlg(int nIndex)
{
    const NPCTASK *pTask = NPCTASKLIST_pData == NULL ? NULL : NPCTASKLIST_GetSlot(nIndex);

    if (pTask == NULL || pTask->nType != NPCTASK_QUEST)
        return 0;
    return QUESTSYSTEM_pState[pTask->nID] == QUESTSTATE_NONE || QUESTSYSTEM_pState[pTask->nID] == QUESTSTATE_READY;
}

/* ---- NPCSYSTEM ------------------------------------------------------------------------------ */

/* 0x001d2ca8 size 4: empty in the original */
void NPCSYSTEM_Create(void)
{
    MATERIALSELLER_Create(); /* PORT */
    STORYWAY_Create();       /* PORT */
    TRIAL_CreateKeeper();    /* PORT */
    ARMORTRAIT_CreateTask(); /* PORT: the last */
}

/* 0x001d2cac size 4: empty in the original */
void NPCSYSTEM_Destroy(void)
{
    ARMORTRAIT_DestroyTask(); /* PORT: the first */
    TRIAL_DestroyKeeper();    /* PORT */
    MATERIALSELLER_Destroy(); /* PORT */
}

/* The parts of CheckFunctionDisplay and MakeFunctionList, names invented */

/* A quest that ends at this NPC and is ready, or -1 */
static int npc_FindReadyQuest(int nNPCID)
{
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const int nQuestID = QUESTSYSTEM_pPool[i].nID;

        if (QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_READY && QUESTINFOBASE_GET(nQuestID)->nNpcID == nNPCID)
            return nQuestID;
    }
    return -1;
}

/* The first quest from nQuestID on that this NPC can give, or -1 */
static int npc_FindNewQuest(int nNPCID, int nQuestID, int bMain)
{
    for (; nQuestID < QUESTINFOBASE_nRecordCount; nQuestID++) {
        const int nFlags = QUESTGROUPBASE_GET(QUESTINFOBASE_GET(nQuestID)->nGroupID)->nFlags;

        if (((nFlags & QUESTGROUP_FLAG_MAIN) != 0) == bMain &&
            CHARSYSTEM_GetInfoStateFromQuest(nNPCID, nQuestID) == INFOSTATE_NEW_QUEST)
            return nQuestID;
    }
    return -1;
}

static const NPCDESCBASE_Record *npc_FindDesc(int nNPCID)
{
    for (int i = 0; i < NPCDESCBASE_nRecordCount; i++) {
        if (NPCDESCBASE_GET(i)->nNpcID == nNPCID)
            return NPCDESCBASE_GET(i);
    }
    return NULL;
}

/* The NPC whose function this one has */
static int npc_GetFunctionOwner(int nNPCID)
{
    return NPCINFOBASE_GET(nNPCID)->nFlags & NPCINFO_SHARED_FUNCTION ? NPC_SHARED_FUNCTION : nNPCID;
}

/* 0x001d2cb0 size 972 */
int NPCSYSTEM_CheckFunctionDisplay(int nNPCID)
{
    int nOwner, nQuestID;
    int bOne; /* there is one task */

    if (npc_FindReadyQuest(nNPCID) >= 0 || npc_FindNewQuest(nNPCID, 0, 1) >= 0)
        return 1;
    if (npc_FindDesc(nNPCID) != NULL)
        return 0;
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        if (QUESTSYSTEM_GetUseItemCompleteIndex(i, nNPCID) >= 0)
            return 0;
    }
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        nQuestID = QUESTSYSTEM_pPool[i].nID;
        /* who gave it; the list then asks for the NPC where it ends (sic) */
        if (QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_GOING && QUESTINFOBASE_GET(nQuestID)->nPrevQuest == nNPCID)
            return 0;
    }
    nQuestID = npc_FindNewQuest(nNPCID, 0, 0);
    bOne = nQuestID >= 0;
    if (bOne && npc_FindNewQuest(nNPCID, nQuestID + 1, 0) >= 0)
        return 0;
    nOwner = npc_GetFunctionOwner(nNPCID);
    for (int i = 0; i < NPCFUNCLINKBASE_nRecordCount; i++) {
        const NPCFUNCLINKBASE_Record *pLink = NPCFUNCLINKBASE_GET(i);

        if (pLink->nNpcID != nOwner)
            continue;
        if ((NPCFUNCBASE_GET(pLink->nFuncID)->nFlags & NPCFUNC_SHOW_LIST) || bOne)
            return 0;
        bOne = 1;
    }
    return bOne ? 1 : 2;
}

/* 0x001d307c size 1920. The result is that of the last task (sic). */
int NPCSYSTEM_MakeFunctionList(int nNPCID)
{
    const NPCDESCBASE_Record *pDesc;
    int nFuncID, nQuestID;
    int bResult = 0;

    nQuestID = npc_FindReadyQuest(nNPCID);
    if (nQuestID < 0)
        nQuestID = npc_FindNewQuest(nNPCID, 0, 1);
    if (nQuestID >= 0) { /* nothing else then */
        NPCTASKLIST_Add(NPCTASK_QUEST, nQuestID);
        return 1;
    }
    TRIAL_PrepareTalk(nNPCID); /* PORT */
    pDesc = npc_FindDesc(nNPCID);
    if (pDesc != NULL) {
        NPCTASKLIST_pDescText = MEMORYTEXT_GetText(pDesc->nDescText);
        bResult = 1;
    }
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        const int nComplete = QUESTSYSTEM_GetUseItemCompleteIndex(i, nNPCID);
        int nChange;

        if (nComplete < 0)
            continue;
        nChange = QUESTSYSTEM_GetObjectChangeIndex(QUESTSYSTEM_pPool[i].nID, nNPCID);
        bResult = nChange < 0 ? NPCTASKLIST_Add(NPCTASK_USE_ITEM, nComplete) :
                                NPCTASKLIST_Add(NPCTASK_OBJECT, nChange);
    }
    for (nQuestID = npc_FindNewQuest(nNPCID, 0, 0); nQuestID >= 0;
         nQuestID = npc_FindNewQuest(nNPCID, nQuestID + 1, 0))
        bResult = NPCTASKLIST_Add(NPCTASK_QUEST, nQuestID);
    for (int i = 0; i < QUESTSYSTEM_nCount; i++) {
        nQuestID = QUESTSYSTEM_pPool[i].nID;
        if (QUESTSYSTEM_pState[nQuestID] == QUESTSTATE_GOING && QUESTINFOBASE_GET(nQuestID)->nNpcID == nNPCID)
            bResult = NPCTASKLIST_Add(NPCTASK_QUEST, nQuestID);
    }
    if (TRIAL_AddTasks(nNPCID)) /* PORT */
        return 1;
    nFuncID = NPCSYSTEM_GetFuncID(npc_GetFunctionOwner(nNPCID));
    if (nFuncID >= 0)
        bResult = NPCTASKLIST_Add(NPCTASK_FUNCTION, nFuncID);
    if (nFuncID == NPCFUNC_ARMOR && NPCFUNCBASE_nRecordCount > NPCFUNC_ENHANCE) /* PORT */
        NPCTASKLIST_Add(NPCTASK_FUNCTION, NPCFUNC_ENHANCE);
    return bResult;
}

/* 0x001d37fc size 160 */
int NPCSYSTEM_GetFuncID(int nNPCID)
{
    for (int i = 0; i < NPCFUNCLINKBASE_nRecordCount; i++) {
        if (NPCFUNCLINKBASE_GET(i)->nNpcID == nNPCID)
            return NPCFUNCLINKBASE_GET(i)->nFuncID;
    }
    return -1;
}

/* ---- NPCBOX ------------------------------------------------------------------------------------- */

/* 0x001f2c3c size 64 */
void NPCBOX_Initialize(void)
{
    NPCBOX_nFrameW = 0xf0;
    NPCBOX_nFrameH = 0xf0;
    NPCBOX_nFrameBX = 0;
    NPCBOX_nFrameBY = 0;
    SCROLLTEXT_Initialize(&NPCBOX_scrollText);
}

/* 0x001f2c7c size 12 */
void NPCBOX_Destroy(void)
{
    SCROLLTEXT_Initialize(&NPCBOX_scrollText);
}

/* 0x001f2c88 size 188 */
int NPCBOX_Create(const char *szName)
{
    SCROLLTEXT *pText = &NPCBOX_scrollText;
    int nWidth;

    if (szName == NULL)
        return 1;
    SCROLLTEXT_Initialize(pText);
    pText->nStep = 5;
    pText->nWait = 10;
    pText->nColor = COLOR_nValue[0];
    snprintf(pText->szText, sizeof pText->szText, "%s", szName);
    nWidth = FONT_GetStringWidth(szName);
    pText->nTextWidth = (uint16_t)nWidth;
    pText->nWidth = (uint16_t)(nWidth < 0x3c ? 0x3c : nWidth > 0x50 ? 0x50 : nWidth);
    pText->nX = (uint16_t)(NPCBOX_nFrameBX + 0x34);
    pText->nY = (uint16_t)(NPCBOX_nFrameBY + 10);
    pText->nAlign = 0;
    return 1;
}

/* 0x001f2d44 size 124 */
void NPCBOX_DrawChar(CHAR *pChar)
{
    CHAR_DrawDefault(pChar, NPCBOX_nFrameBX + 0x1c, NPCBOX_nFrameBY + 0x28);
    PARTY_DrawMember(2, NPCBOX_nFrameBX + NPCBOX_nFrameW - 0x23, NPCBOX_nFrameBY + 0x28);
    SNASYS_DrawFrame(8, 0x1bd, NPCBOX_nFrameBX + 2, NPCBOX_nFrameBY + 0x1c, 0, 100);
}

/* 0x001f2dc0 size 12 */
void NPCBOX_DrawName(void)
{
    SCROLLTEXT_Draw(&NPCBOX_scrollText);
}
