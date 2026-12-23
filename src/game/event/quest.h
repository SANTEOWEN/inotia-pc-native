/* quest.h - QUESTSYSTEM: the quests (QUESTINFOBASE). Each has a state; those
 * going on or ready to end also have a slot in the pool with what was counted.
 * Several quests form a group (QUESTGROUPBASE), which the quest menu shows. */
#ifndef INOTIA_GAME_EVENT_QUEST_H
#define INOTIA_GAME_EVENT_QUEST_H

#include <stdint.h>

#include "game/ui/textctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

enum { /* QUESTSYSTEM_pState (names invented) */
    QUESTSTATE_NONE  = 0,
    QUESTSTATE_GOING = 1,
    QUESTSTATE_READY = 2, /* all done, not handed in yet */
    QUESTSTATE_ENDED = 3
};

enum { /* QUESTINFOBASE nType (names invented) */
    QUESTTYPE_TALK    = 0,
    QUESTTYPE_COLLECT = 1, /* items */
    QUESTTYPE_DELIVER = 2, /* items that are given at the start */
    QUESTTYPE_OBJECT  = 3, /* use things or talk to people */
    QUESTTYPE_KILL    = 4,
    QUESTTYPE_EVENT   = 5, /* only an event ends it */
    QUESTTYPE_CLOSED  = 6  /* only an event begins and ends it */
};

enum { /* QUESTINFOBASE nFlags (names invented) */
    QUESTFLAG_REPEAT       = 0x01,
    QUESTFLAG_CHAIN        = 0x02, /* the next quest of the NPC opens by itself */
    QUESTFLAG_NOBEGINPOPUP = 0x04,
    QUESTFLAG_NOMESSAGE    = 0x08, /* no "name: 1/5" */
    QUESTFLAG_NOENDPOPUP   = 0x10,
    QUESTFLAG_HIDDEN       = 0x20  /* not in the quest menu */
};

#define QUESTGROUP_FLAG_MAIN 1 /* QUESTGROUPBASE nFlags: the main story (name invented) */

enum { /* nEvent of QUESTSYSTEM_OnEvent (names invented) */
    QUESTSYSTEM_EVENT_ITEM   = 0, /* nParam more pieces of item nID */
    QUESTSYSTEM_EVENT_KILL   = 1, /* monster nID died at nParam = x << 16 | y */
    QUESTSYSTEM_EVENT_CHANGE = 2, /* NPC nParam was used for quest nID */
    QUESTSYSTEM_EVENT_LOST   = 3  /* there are fewer of item nID */
};

#define QUEST_COUNT_MAX 8

typedef struct QUEST { /* 0xc bytes; [0] to [9] are saved */
    uint16_t nID;                      /* +0 QUESTINFOBASE row */
    uint8_t  aCount[QUEST_COUNT_MAX];  /* +2 for each QUESTCOMPLETEBASE row of it */
    uint16_t unk_a;                    /* +10 0xffff */
} QUEST;

#define QUESTSYSTEM_POOL_SIZE 45

extern QUEST     *QUESTSYSTEM_pPool;
extern uint8_t    QUESTSYSTEM_nCount;
extern uint8_t   *QUESTSYSTEM_pState;       /* QUESTSTATE_* for each quest */
extern int16_t    QUESTSYSTEM_nActiveQuest; /* the one the NPC window shows */
extern char      *QUESTSYSTEM_pText;        /* the description of a group */
extern X_TEXTCTRL QUESTSYSTEM_TextCtrl;

void QUEST_Initialize(QUEST *pQuest);
void QUEST_Copy(const QUEST *pSrc, QUEST *pDst);
int  QUEST_GetGroupID(const QUEST *pQuest); /* -1 for NULL */

void QUESTSYSTEM_Initialize(void);
void QUESTSYSTEM_Create(void);
void QUESTSYSTEM_Destroy(void);
int  QUESTSYSTEM_AllocateSlot(void); /* -1 full */
int  QUESTSYSTEM_Find(int nQuestID); /* the slot, or -1 */
void QUESTSYSTEM_CopySlot(int nSrc, int nDst);
int  QUESTSYSTEM_RemoveSlot(int nSlot); /* the last one moves there */
int  QUESTSYSTEM_Add(int nQuestID);     /* 0: full, or it is there already */
QUEST *QUESTSYSTEM_FindQuest(int nQuestID);
int  QUESTSYSTEM_GetUserQuestSize(void); /* the visible ones that go on */
int  QUESTSYSTEM_IsReadyToBegin(int nQuestID);
int  QUESTSYSTEM_IsComplete(int nQuestID);
void QUESTSYSTEM_ApplyPrepare(int nQuestID);
int  QUESTSYSTEM_CheckPrepare(int nQuestID); /* 0: no room in the bags */
void QUESTSYSTEM_MakeGen(int nQuestID);      /* its monsters and items on this map */
int  QUESTSYSTEM_CheckReward(int nQuestID);
void QUESTSYSTEM_ApplyReward(int nQuestID);
int  QUESTSYTEM_GetRewardCount(int nQuestID); /* (sic) */
/* 0 done, 1 no room in the bags, 2 no such quest, 3 too many quests */
int  QUESTSYSTEM_ChangeQuestState(int nQuestID, int nState);
int  QUESTSYSTEM_OnEvent(int nEvent, int nID, int nParam); /* 1: it counted for a quest */
int  QUESTSYSTEM_ExceptionalQuestByItem(int nItemID);
void QUESTSYSTEM_RemoveQuestItem(int nQuestID);
int  QUESTSYSTEM_MakeDetailInfo(int nQuestID, char *szOut); /* the length */
int  QUESTSYSTEM_MakeGroupDesc(int nGroup, char *szOut);
int  QUESTSYSTEM_GetNextQuest(int nQuestID, int nState, int nNPCID); /* -1 none */
void QUESTSYSTEM_LoadGenInfo(void);
int  QUESTSYSTEM_CheckQuestObjectChange(struct CHAR *pChar); /* 1: it turned into somebody else */
int  QUESTSYSTEM_GetUseItemCompleteIndex(int nIndex, int nNPCID); /* QUESTCOMPLETEBASE row, -1 none */
int  QUESTSYSTEM_GetObjectChangeIndex(int nQuestID, int nNPCID);  /* QUESTOBJECTCHANGEBASE row, -1 none */
int  QUESTSYSTEM_CreateGroupDesc(int nGroup);
void QUESTSYSTEM_DestroyGroupDesc(void);
int  QUESTSYSTEM_IsCompletedGroup(int nGroup); /* one of its quests can be handed in */
int  QUESTSYSTEM_CanUseClear(int nGroup);
int  QUESTSYSTEM_UseClearInApp(int nGroup);
void QUESTSYSTEM_AcceptReivew(intptr_t nParam); /* (sic) */
void QUESTSYSTEM_RefuseReview(intptr_t nParam);

/* The marks of finished quests on the exits of the map (MAPSYSTEM) */
#define MAPSYSTEM_QUESTLINK_MAX 8
typedef struct MAPQUESTLINK { /* 6 bytes; name invented */
    int16_t nQuestID; /* +0 -1: taken off */
    int16_t nX;       /* +2 pixels */
    int16_t nY;       /* +4 */
} MAPQUESTLINK;
extern uint8_t *MAPSYSTEM_pQuestLink; /* MAPQUESTLINK */
extern uint8_t  MAPSYSTEM_nQuestLinkCount;
int  MAPSYSTEM_AddQuestLink(int nQuestID, int x, int y);
void MAPSYSTEM_LoadQuestLink(void);
void MAPSYSTEM_AddQuestLinkAsQuest(int nQuestID);
void MAPSYSTEM_RemoveQuestLinkAsQuest(int nQuestID);
void MAPSYSTEM_DrawQuestLink(void);

#ifdef __cplusplus
}
#endif
#endif
