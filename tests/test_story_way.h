/* test_story_way.h - part of test_story.c: plays the story as a player would.
 *
 * It walks from cell to cell and from map to map (only where one can walk),
 * talks to people with the OK key, answers, picks things up and beats monsters.
 * What to do next it takes from the state of the game: the main quests that are
 * open and the events whose other conditions are fulfilled. */

/* ---- the world -------------------------------------------------------------- */

#define NODE_COUNT (MAP_COUNT * MAP_MAX_H * MAP_MAX_W)
#define NODE(m, x, y) (((m) * MAP_MAX_H + (y)) * MAP_MAX_W + (x))
#define NODE_MAP(n) ((n) / (MAP_MAX_H * MAP_MAX_W))
#define NODE_X(n) ((n) % MAP_MAX_W)
#define NODE_Y(n) ((n) / MAP_MAX_W % MAP_MAX_H)

static MAPLINK s_aLink[MAP_COUNT][MAP_MAX_LINKS];
static int     s_anDist[NODE_COUNT], s_anFrom[NODE_COUNT], s_anQueue[NODE_COUNT];

static void FindLinks(void)
{
    for (int m = 0; m < MAPINFOBASE_nRecordCount; m++) {
        int n = 0;

        MAPSYSTEM_ChangeMap(m, 1, 1, 0);
        for (int i = 0; i < MAPSYSTEM_nLinkCount; i++) {
            const MAPLINK *pLink = &MAPSYSTEM_pLink[i];

            if (pLink->nX < MAP_nW && pLink->nY < MAP_nH && (MAP_nBaseInfo[pLink->nY][pLink->nX] & MAP_INFO_LINK))
                s_aLink[m][n++] = *pLink;
        }
        for (; n < MAP_MAX_LINKS; n++)
            s_aLink[m][n].nX = 0xff;
    }
}

/* Somebody stands there whom one cannot push away */
static int IsPersonAt(int x, int y)
{
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState == CHAR_STATE_NORMAL && pChar->nType == CHAR_TYPE_NPC && CHAR_GetPartyIndex(pChar) == -1 &&
            pChar->nMercenarySlot < 0 && abs(pChar->nX - x * 16) < 96 && abs(pChar->nY - y * 16) < 96 &&
            CHARSYSTEM_GetCharacterBlock(PLAYER_pMainPlayer, 0, 0, x * 16 + 8, y * 16 + 8) == pChar)
            return 1;
    }
    return 0;
}

static int IsOpen(int n, const EVTCONDBASE_Record **ppTrigger);

/* A map knows only the first MAP_EVENT_COUNT of its areas that are left */
static int IsAreaKnown(int n, int nMap)
{
    int nCount = 0, a, b, c, d;

    for (int i = 0; i < n; i++)
        nCount += !EVTSYSTEM_GetEventState(i) && EVTSYSTEM_GetEventArea(i, nMap, &a, &b, &c, &d);
    return nCount < MAP_EVENT_COUNT;
}

/* Where an event that happens again and again takes him somewhere else for now:
 * the node it takes him to + 1 */
static int s_anGate[NODE_COUNT];
static int s_anVia[NODE_COUNT]; /* the cell in such an area that he stepped on */

/* Where event n leaves the hero, who came to node nFrom */
static int GetGateEnd(int n, int nFrom)
{
    int nMap = NODE_MAP(nFrom), nEnd = nFrom;

    for (int k = 0; k < EVTINFOBASE_GET(n)->nCmdCount; k++) {
        const EVTCMD *pCmd = &s_apScript[n][k];
        const int x = (int)(pCmd->nV >> 8 & 0xff), y = (int)(pCmd->nV & 0xff);

        if (pCmd->nOp == EVTCMD_MAP) {
            nMap = pCmd->nQ;
        } else if (pCmd->nOp == EVTCMD_PLACE_HERO ||
                   (pCmd->nP == 0 && pCmd->nQ == 0 &&
                    (pCmd->nOp == EVTCMD_PLACE || pCmd->nOp == EVTCMD_PLACE_NOW || pCmd->nOp == EVTCMD_WALK ||
                     pCmd->nOp == EVTCMD_WALK_FOCUS))) {
            if (x < MAP_MAX_W && y < MAP_MAX_H)
                nEnd = NODE(nMap, x, y);
        }
    }
    return nEnd;
}

static void FindGates(void)
{
    memset(s_anGate, 0, sizeof s_anGate);
    for (int n = 0; n < s_nEvents; n++) {
        const EVTCONDBASE_Record *pCond;
        uint32_t v;

        if (!(EVTINFOBASE_GET(n)->nFlags & EVTINFO_REPEAT) || !IsOpen(n, &pCond) || pCond == NULL ||
            pCond->nType != EVTCOND_LOCATION)
            continue;
        v = pCond->nValue;
        for (uint32_t y = v >> 16 & 0xff; y <= (v & 0xff); y++) {
            for (uint32_t x = v >> 24; x <= (v >> 8 & 0xff); x++) {
                const int nNode = NODE(pCond->nParam, (int)x, (int)y), nEnd = GetGateEnd(n, nNode);

                if (nEnd != nNode)
                    s_anGate[nNode] = nEnd + 1;
            }
        }
    }
}

/* Where people stood when he was there last; forgotten when an event runs */
static uint8_t s_abPerson[MAP_COUNT][MAP_MAX_H][MAP_MAX_W];

/* How far every cell of the world is from the hero */
static void FindWays(void)
{
    static const int8_t aStep[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    const int nStart = NODE(MAP_nID, PLAYER_pMainPlayer->nX >> 4, PLAYER_pMainPlayer->nY >> 4);
    static int s_nEventsSeen;
    int nHead = 0, nTail = 0;

    if (s_nEventsSeen != s_nEventsRunTotal)
        memset(s_abPerson, 0, sizeof s_abPerson);
    s_nEventsSeen = s_nEventsRunTotal;
    for (int y = 0; y < MAP_nH; y++) {
        for (int x = 0; x < MAP_nW; x++)
            s_abPerson[MAP_nID][y][x] = !s_aBlock[MAP_nID][y][x] && IsPersonAt(x, y);
    }
    FindGates();
    for (int i = 0; i < NODE_COUNT; i++)
        s_anDist[i] = -1;
    s_anDist[nStart] = 0;
    s_anFrom[nStart] = -1;
    s_anQueue[nTail++] = nStart;
    while (nHead < nTail) {
        const int n = s_anQueue[nHead++], m = NODE_MAP(n), x = NODE_X(n), y = NODE_Y(n);

        for (int i = 0; i < 4 + MAP_MAX_LINKS; i++) {
            int nNext, nVia = -1;

            if (i < 4) {
                const int nX = x + aStep[i][0], nY = y + aStep[i][1];

                if (nX < 0 || nY < 0 || nX >= MAP_MAX_W || nY >= MAP_MAX_H || s_aBlock[m][nY][nX] ||
                    s_abPerson[m][nY][nX])
                    continue;
                nVia = nNext = NODE(m, nX, nY);
                if (s_anGate[nNext] != 0)
                    nNext = s_anGate[nNext] - 1;
            } else {
                const MAPLINK *pLink = &s_aLink[m][i - 4];

                if (pLink->nX != x || pLink->nY != y)
                    continue;
                nNext = NODE(MAPLINK_GetMapID(pLink), pLink->nTargetX, pLink->nTargetY);
            }
            if (s_anDist[nNext] < 0) {
                s_anVia[nNext] = nVia;
                s_anDist[nNext] = s_anDist[n] + 1;
                s_anFrom[nNext] = n;
                s_anQueue[nTail++] = nNext;
            }
        }
    }
}

/* ---- the player -------------------------------------------------------------- */

static int s_bLog;
static int s_bScroll, s_nScrolls, s_nWaysBack;
static int s_nWay; /* WAY_*, or 2: in turn */
static int s_nMapsSeen, s_nKills;
static uint8_t s_abMapSeen[MAP_COUNT];
/* The quest of the Fire trial is no part of it: test_shop does that one */
static uint8_t s_abHandedIn[QUEST_COUNT]; /* ended once (it may be one that comes again) */
static uint8_t s_anAnswer[64]; /* the next answer of each choice */

#define LOG(...)                                                                         \
    do {                                                                                 \
        if (s_bLog) {                                                                    \
            printf(__VA_ARGS__);                                                         \
            fflush(stdout);                                                              \
        }                                                                                \
    } while (0)

static int s_nWipeouts;

/* The party is always strong enough, and gets up again when it was not */
static void WayFrame(void)
{
    const int nLevel = MAPINFOBASE_GET(MAP_nID)->nLevel + 5;

    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar == NULL)
            continue;
        if (pChar->nState == CHAR_STATE_DEAD) {
            if (PARTY_IsWipeout()) { /* the screen that ends the game: put away, he plays on */
                s_nWipeouts++;
                UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
                UIPlayPorting_bDrawFlag = 1;
            }
            LOG("  %d/%d has died on map %d\n", pChar->nType, pChar->nID, MAP_nID);
            CHARSYSTEM_Revive(pChar, pChar->nX, pChar->nY, 100, 0);
        }
        if (pChar->nLevel < nLevel && pChar->nState == CHAR_STATE_NORMAL) {
            CHAR_SetLevel(pChar, nLevel);
            SV_TSkillPointSet(CHAR_GetSkillPoint(PLAYER_pMainPlayer)); /* the hidden copies */
            SV_TStatPointSet(CHAR_GetStatusPoint(PLAYER_pMainPlayer));
        }
        if (pChar->nLife > 0)
            pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
    }
    Frame();
}

static int IsWanted(int nItem)
{
    for (int q = 0; q < QUESTINFOBASE_nRecordCount; q++) {
        const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);

        for (int i = 0; i < pInfo->nCompleteCount && !s_abHandedIn[q] && QUESTSYSTEM_pState[q] != QUESTSTATE_ENDED; i++) {
            if (QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i)->nItemID == nItem)
                return 1;
        }
    }
    return 0;
}

/* Throws away what fills the bags */
static void EmptyBags(void)
{
    for (int i = 0; i < INVEN_BAG_QUEST; i++) {
        for (int j = 0; j < INVEN_SLOT_COUNT; j++) {
            ITEM *pItem = INVEN_pItem[i][j];

            if (pItem != NULL && !IsWanted(ITEM_GetID(pItem)) &&
                !(ITEM_GetClass(pItem)->nFlags & 8)) {
                INVEN_pItem[i][j] = NULL;
                ITEMPOOL_Free(pItem);
            }
        }
    }
}

static int IsQuiet(void)
{
    return GAMESTATE_nState == GAMESTATE_PLAY && EVTSYSTEM_nState == EVTSTATE_NONE && !UIPopupMsg_bOn &&
           !POPUPSTATE_Exist();
}

/* All that has begun runs to its end: events, choices, messages */
static void Settle(void)
{
    int nFrame, nWay = s_nWay == 2 ? s_nEventsRunTotal & 1 : s_nWay;

    for (nFrame = 0; nFrame < FRAME_LIMIT; nFrame++) {
        if (IsQuiet())
            break;
        if (UIPopupMsg_bOn) {
            Key(KEY_ENTER_CODE);
        } else if (GAMESTATE_nState == GAMESTATE_CHOICE) {
            const int nChoice = UICHOICE_nID;
            int nPick;

            for (int i = 0; i < 5; i++)
                Frame();
            nPick = s_anAnswer[nChoice] % (UICHOICE_nItemCount > 0 ? UICHOICE_nItemCount : 1);
            s_anAnswer[nChoice]++;
            for (int i = 0; i < nPick; i++)
                Key(KEY_DOWN_CODE);
            LOG("  choice %d: answer %d of %d\n", nChoice, nPick, UICHOICE_nItemCount);
            Key(KEY_ENTER_CODE);
        } else if (POPUPSTATE_Exist() && POPUPSTATE_GetCurrentID() == POPUP_SC_NPC_QUEST) {
            const int q = QUESTSYSTEM_nActiveQuest, nState = QUESTSYSTEM_pState[q];

            for (int i = 0; i < 5; i++)
                Frame();
            if (nState == QUESTSTATE_GOING) {
                Key(KEY_ESCAPE_CODE);
                continue;
            }
            LOG("  quest %d %s\n", q, nState == QUESTSTATE_NONE ? "begins" : "is handed in");
            ModelStart();
            s_bModel = 1;
            ModelQuest(q, nState == QUESTSTATE_NONE ? QUESTSTATE_GOING : QUESTSTATE_ENDED);
            s_abHandedIn[q] |= nState == QUESTSTATE_READY;
            Key(KEY_ENTER_CODE);
        } else if (GAMESTATE_nState == GAMESTATE_EVENT && nWay == WAY_SKIP && !(EVTSYSTEM_nInfo & 1) &&
                   !(EVTINFOBASE_GET(EVTSYSTEM_nID)->nFlags & EVTINFO_NOSKIP)) {
            Key(KEY_ESCAPE_CODE);
        } else if (GAMESTATE_nState == GAMESTATE_EVENT && EVTSYSTEM_pText != NULL) {
            Key(KEY_ENTER_CODE);
        } else {
            Frame();
        }
    }
    if (nFrame >= FRAME_LIMIT)
        BAD("does not end: game state %d, event %d, state %d, popup %d", GAMESTATE_nState, EVTSYSTEM_nID,
            EVTSYSTEM_nState, (int)POPUPSTATE_GetCurrentID());
    for (int i = 0; i < 60 && IsQuiet() && (s_bModel || PLAYER_pMainPlayer->nState != CHAR_STATE_NORMAL); i++) {
        if (i == 0 && s_bModel)
            CheckControl(nWay);
        WayFrame();
    }
    if (s_bModel) {
        s_bModel = 0;
        snprintf(s_szWhat, sizeof s_szWhat, "after event %d on map %d", s_Model.nRun > 0 ? s_Model.anRun[0] : -1, MAP_nID);
        CheckModel();
        CheckActors();
    }
}

/* Walks to node nTo; 1 when there */
static int WalkTo(int nTo)
{
    static int anPath[100000];
    int nCount = 0;
    CHAR *pHero = PLAYER_pMainPlayer;

    for (int n = nTo; n >= 0 && nCount < 100000; n = s_anFrom[n])
        anPath[nCount++] = n;
    for (int i = nCount - 2; i >= 0; i--) {
        const int n = s_anVia[anPath[i]] >= 0 ? s_anVia[anPath[i]] : anPath[i], x = NODE_X(n), y = NODE_Y(n);
        const int nCX = pHero->nX >> 4, nCY = pHero->nY >> 4;
        const int nOldMap = MAP_nID;
        int nMove;

        if (NODE_MAP(n) != MAP_nID || abs(x - nCX) + abs(y - nCY) != 1) { /* a link */
            const MAPLINK *pLink = NULL;

            for (int k = 0; k < MAP_MAX_LINKS && pLink == NULL; k++) {
                const MAPLINK *p = &s_aLink[MAP_nID][k];

                if (p->nX == nCX && p->nY == nCY && NODE(MAPLINK_GetMapID(p), p->nTargetX, p->nTargetY) == n)
                    pLink = p;
            }
            if (pLink == NULL) {
                LOG("  no link from %d,%d to map %d %d,%d\n", nCX, nCY, NODE_MAP(n), x, y);
                return 0;
            }
            if (MAPLINK_GetDirection(pLink) < MAPLINK_ANY_DIRECTION)
                CHAR_SetDirection(pHero, MAPLINK_GetDirection(pLink));
            for (int k = 0, bGone = 0; k < 4 && !bGone; k++) { /* the first time it may only warn */
                pHero->nX = (int16_t)(nCX * 16 + 8);
                pHero->nY = (int16_t)(nCY * 16 + 8);
                GAMEPLAY_GoMapLinkByChar(pHero, nCX, nCY, 1);
                bGone = GAMESTATE_nState == GAMESTATE_MAPCHANGE;
                for (int j = 0; j < 60 && !IsQuiet() && GAMESTATE_nState != GAMESTATE_EVENT; j++) {
                    if (UIPopupMsg_bOn)
                        Key(KEY_ENTER_CODE);
                    else
                        WayFrame();
                }
            }
            if (GAMESTATE_nState == GAMESTATE_EVENT)
                return 0;
            if (MAP_nID != NODE_MAP(n)) {
                BAD("the way at %d,%d of map %d does not lead to map %d", nCX, nCY, nOldMap, NODE_MAP(n));
                return 0;
            }
            if (!s_abMapSeen[MAP_nID])
                s_nMapsSeen++;
            s_abMapSeen[MAP_nID] = 1;
            if ((pHero->nX >> 4) != x || (pHero->nY >> 4) != y) {
                LOG("  comes to %d,%d of map %d, not %d,%d\n", pHero->nX >> 4, pHero->nY >> 4, MAP_nID, x, y);
                return 0; /* somebody stood there */
            }
            continue;
        }
        for (int k = 0; k < 3; k++) {
            CHAR *pBlock = CHARSYSTEM_GetCharacterBlock(pHero, 0, 0, x * 16 + 8, y * 16 + 8);

            if (pBlock == NULL)
                break;
            if (pBlock->nType == CHAR_TYPE_NPC && CHAR_GetPartyIndex(pBlock) == -1) {
                LOG("  %d is in the way at %d,%d\n", pBlock->nID, x, y);
                return 0; /* go round */
            }
            pBlock->nX = (int16_t)(nCX * 16 + 8); /* pushed or beaten away */
            pBlock->nY = (int16_t)(nCY * 16 + 8);
        }
        pHero->nX = (int16_t)(nCX * 16 + 8);
        pHero->nY = (int16_t)(nCY * 16 + 8);
        CHAR_SetDirection(pHero, x > nCX ? DIR_RIGHT : x < nCX ? DIR_LEFT : y > nCY ? DIR_DOWN : DIR_UP);
        nMove = CHAR_Move(pHero, pHero->nDirection, 16, 0);
        for (int k = 0; k < 600 && nMove == 3 && IsQuiet(); k++) { /* a blow has stunned him */
            WayFrame();
            nMove = CHAR_IsNoMove(pHero) ? 3 : 0;
            if (nMove == 0)
                return 0;
        }
        if (nMove != 0) {
            LOG("  cannot step to %d,%d (%d): state %d, speed %d, %#llx\n", x, y, nMove, pHero->nState,
                CHAR_GetAttr(pHero, CHAR_ATTR_MOVE_SPEED), (unsigned long long)pHero->nStateMask);
            return 0;
        }
        if (i % 4 == 0)
            WayFrame();
        if (!IsQuiet() || MAP_nID != nOldMap) {
            LOG("  stopped at %d,%d of map %d\n", pHero->nX >> 4, pHero->nY >> 4, MAP_nID);
            return 0;
        }
    }
    return 1;
}

/* ---- what to do next ----------------------------------------------------------------- */

enum { GOAL_AREA, GOAL_TALK, GOAL_HIT, GOAL_ITEM, GOAL_WAIT, GOAL_SEAL, GOAL_LEAVE };
#define ITEM_EMBLEM 50 /* makes a mercenary */

typedef struct GOAL {
    int nKind, nClass; /* the lower class first */
    int nID;           /* who or what */
    int nQuest;        /* the task to pick in the menu of the NPC, or -1 */
    int nMap, nBX, nBY, nEX, nEY;
    int nNode, nDist;
    char szWhy[48];
} GOAL;
static GOAL s_Goal; /* the best */
static int  s_bAll; /* also the side quests, until there is nothing left to do */
static uint8_t s_abGone[3][CHAR_ID_MAX][MAP_COUNT]; /* was not there */
static uint8_t s_abNoItem[ITEM_COUNT][MAP_COUNT];
static uint8_t s_anComeBack[MAP_COUNT]; /* how often he left a map for others to come back there */
static int  s_nGoals, s_nFar, s_bLogFar;

/* nMargin: so many cells beside it are enough */
static void AddGoal(GOAL goal, int nMargin)
{
    goal.nDist = -1;
    for (int y = goal.nBY - nMargin; y <= goal.nEY + nMargin; y++) {
        for (int x = goal.nBX - nMargin; x <= goal.nEX + nMargin; x++) {
            int d;

            if (x < 0 || y < 0 || x >= MAP_MAX_W || y >= MAP_MAX_H || goal.nMap >= MAP_COUNT ||
                (nMargin && x != goal.nBX && y != goal.nBY)) /* not at the corner */
                continue;
            d = s_anDist[NODE(goal.nMap, x, y)];
            if (d >= 0 && (goal.nDist < 0 || d < goal.nDist)) {
                goal.nDist = d;
                goal.nNode = NODE(goal.nMap, x, y);
            }
        }
    }
    s_nGoals++;
    if (goal.nDist < 0) {
        s_nFar++;
        if (s_bLogFar)
            LOG("    no way to %s: map %d at %d,%d\n", goal.szWhy, goal.nMap, goal.nBX, goal.nBY);
        return;
    }
    if (s_Goal.nClass < 0 || goal.nClass < s_Goal.nClass || (goal.nClass == s_Goal.nClass && goal.nDist < s_Goal.nDist))
        s_Goal = goal;
}

/* Everywhere the person or monster may be */
static void AddCharGoals(int nKind, int nClass, int nType, int nID, int nQuest, const char *szWhy)
{
    GOAL goal;
    int bHere = 0;

    memset(&goal, 0, sizeof goal);
    goal.nKind = nKind;
    goal.nClass = nClass;
    goal.nID = nType << 16 | nID;
    goal.nQuest = nQuest;
    snprintf(goal.szWhy, sizeof goal.szWhy, "%s", szWhy);
    if (nKind == GOAL_HIT) { /* whom only a script puts there is gone when he leaves the map */
        goal.nClass = 0;
        for (int i = 0; i < s_aHome[nType][nID].nCount; i++) {
            if (s_aHome[nType][nID].aPlace[i].nEvent == -1)
                goal.nClass = nClass;
        }
        for (int i = 0; i < CHARLOCSYSTEM_nCount; i++) {
            if (CHARLOCSYSTEM_pPool[i].nType == nType && CHARLOCSYSTEM_pPool[i].nID == nID)
                goal.nClass = nClass;
        }
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_NORMAL || pChar->nType != nType || pChar->nID != nID ||
            CHAR_GetPartyIndex(pChar) != -1 || pChar->nX == 0x800)
            continue;
        goal.nMap = MAP_nID;
        goal.nBX = goal.nEX = pChar->nX >> 4;
        goal.nBY = goal.nEY = pChar->nY >> 4;
        bHere = 1;
        AddGoal(goal, 2); /* some are wide */
    }
    if (bHere)
        return;
    goal.nClass = nClass;
    for (int i = 0; i < CHARLOCSYSTEM_nCount; i++) {
        const CHARLOC *pLoc = &CHARLOCSYSTEM_pPool[i];

        if (pLoc->nType != nType || pLoc->nID != nID || s_abGone[nType][nID][pLoc->nMapID])
            continue;
        goal.nMap = pLoc->nMapID;
        goal.nBX = goal.nEX = pLoc->nX;
        goal.nBY = goal.nEY = pLoc->nY;
        AddGoal(goal, 2);
    }
    for (int i = 0; i < s_aHome[nType][nID].nCount; i++) {
        const PLACE *pPlace = &s_aHome[nType][nID].aPlace[i];

        if (pPlace->nEvent != -1 || s_abGone[nType][nID][pPlace->nMap] ||
            MAPTRASHSYSTEM_Find(pPlace->nMap, nType, nID) >= 0)
            continue;
        goal.nMap = pPlace->nMap;
        goal.nBX = goal.nEX = pPlace->nX;
        goal.nBY = goal.nEY = pPlace->nY;
        AddGoal(goal, 2);
    }
}

/* Before it can die it becomes somebody a quest wants: it drops nothing for now */
static int IsChanging(int nMonster)
{
    for (int k = 0; k < QUESTOBJECTCHANGEBASE_nRecordCount; k++) {
        const QUESTOBJECTCHANGEBASE_Record *pChange = QUESTOBJECTCHANGEBASE_GET(k);

        if (pChange->nNpcID == nMonster && QUESTSYSTEM_pState[pChange->nQuestID] == QUESTSTATE_GOING &&
            QUESTSYSTEM_GetUseItemCompleteIndex(QUESTSYSTEM_Find(pChange->nQuestID), pChange->nEventParam) >= 0)
            return 1;
    }
    return 0;
}

static void AddItemGoals(int nClass, int q, int nItem, const char *szWhy)
{
    GOAL goal;

    memset(&goal, 0, sizeof goal);
    goal.nKind = GOAL_ITEM;
    goal.nClass = nClass;
    goal.nID = nItem;
    goal.nQuest = -1;
    snprintf(goal.szWhy, sizeof goal.szWhy, "%s", szWhy);
    for (int i = 0; i < MAPITEMSYSTEM_nCount; i++) {
        if (ITEM_GetID(MAPITEMSYSTEM_pPool[i].pItem) != nItem)
            continue;
        goal.nMap = MAP_nID;
        goal.nBX = goal.nEX = MAPITEMSYSTEM_pPool[i].nX >> 4;
        goal.nBY = goal.nEY = MAPITEMSYSTEM_pPool[i].nY >> 4;
        AddGoal(goal, 0);
        return;
    }
    goal.nKind = GOAL_WAIT;
    for (int i = 0; i < QUESTGENBASE_nRecordCount; i++) {
        const QUESTGENBASE_Record *pGen = QUESTGENBASE_GET(i);

        if (pGen->nQuestID != q || pGen->nItemID != nItem || s_abNoItem[nItem][pGen->nMapID])
            continue;
        goal.nMap = pGen->nMapID;
        goal.nBX = goal.nEX = pGen->nX;
        goal.nBY = goal.nEY = pGen->nY;
        AddGoal(goal, 0);
    }
    for (int i = 0; i < QUESTDROPBASE_nRecordCount; i++) {
        if (QUESTDROPBASE_GET(i)->nItemID == nItem && QUESTDROPBASE_GET(i)->nRate > 0 &&
            !IsChanging(QUESTDROPBASE_GET(i)->nMonsterID))
            AddCharGoals(GOAL_HIT, nClass, CHAR_TYPE_MONSTER, QUESTDROPBASE_GET(i)->nMonsterID, -1, szWhy);
    }
}

static void AddQuestGoals(int q, int nClass)
{
    const QUESTINFOBASE_Record *pInfo = QUESTINFOBASE_GET(q);
    const int nState = QUESTSYSTEM_pState[q];
    const QUEST *pQuest = QUESTSYSTEM_FindQuest(q);
    char szWhy[48];

    snprintf(szWhy, sizeof szWhy, "quest %d, state %d", q, nState);
    if (nState == QUESTSTATE_NONE && pInfo->nPrevQuest >= 0 && QUESTSYSTEM_IsReadyToBegin(q)) {
        AddCharGoals(GOAL_TALK, nClass, CHAR_TYPE_NPC, pInfo->nPrevQuest, q, szWhy);
    } else if (nState == QUESTSTATE_READY && pInfo->nNpcID >= 0) {
        AddCharGoals(GOAL_TALK, nClass, CHAR_TYPE_NPC, pInfo->nNpcID, q, szWhy);
    } else if (nState == QUESTSTATE_GOING && q == 168) { /* use the emblem that he got */
        GOAL goal = { .nKind = GOAL_SEAL, .nClass = nClass, .nQuest = -1, .nMap = MAP_nID };

        goal.nBX = goal.nEX = PLAYER_pMainPlayer->nX >> 4;
        goal.nBY = goal.nEY = PLAYER_pMainPlayer->nY >> 4;
        snprintf(goal.szWhy, sizeof goal.szWhy, "%s", szWhy);
        AddGoal(goal, 0);
    } else if (nState == QUESTSTATE_GOING && pQuest != NULL) {
        for (int i = 0; i < pInfo->nCompleteCount; i++) {
            const QUESTCOMPLETEBASE_Record *pWant = QUESTCOMPLETEBASE_GET(pInfo->nCompleteStart + i);

            switch (pInfo->nType) {
            case QUESTTYPE_KILL:
                if (i < QUEST_COUNT_MAX && pQuest->aCount[i] < pWant->nCount)
                    AddCharGoals(GOAL_HIT, nClass, CHAR_TYPE_MONSTER, pWant->nItemID, -1, szWhy);
                break;
            case QUESTTYPE_OBJECT:
                if (i < QUEST_COUNT_MAX && pQuest->aCount[i] >= pWant->nCount)
                    break;
                AddCharGoals(GOAL_TALK, nClass, CHAR_TYPE_NPC, pWant->nItemID, q, szWhy);
                for (int k = 0; k < QUESTOBJECTCHANGEBASE_nRecordCount; k++) { /* a monster turns into it */
                    const QUESTOBJECTCHANGEBASE_Record *pChange = QUESTOBJECTCHANGEBASE_GET(k);

                    if (pChange->nQuestID == q && pChange->nEventParam == pWant->nItemID && pChange->nNpcID < CHAR_ID_MAX &&
                        s_aHome[CHAR_TYPE_MONSTER][pChange->nNpcID].nCount > 0)
                        AddCharGoals(GOAL_HIT, nClass, CHAR_TYPE_MONSTER, pChange->nNpcID, -1, szWhy);
                }
                break;
            case QUESTTYPE_COLLECT:
            case QUESTTYPE_DELIVER:
                if (INVEN_GetItemCount(pWant->nItemID) < pWant->nCount)
                    AddItemGoals(nClass, q, pWant->nItemID, szWhy);
                break;
            default:
                break;
            }
        }
    }
}

/* Event n could happen but for what the player has to do: *ppTrigger, NULL for
 * nothing. 2: the state of the game is among its conditions */
static int IsOpen(int n, const EVTCONDBASE_Record **ppTrigger)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);
    int nOpen = 1;

    *ppTrigger = NULL;
    if (EVTSYSTEM_GetEventState(n) || pInfo->nCondCount == 0 || pInfo->nCmdCount == 0)
        return 0;
    for (int i = 0; i < pInfo->nCondCount; i++) {
        const EVTCONDBASE_Record *pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);

        switch (pCond->nType) {
        case EVTCOND_EVENT:
            if (EVTSYSTEM_GetEventState((int)pCond->nValue) != pCond->nParam)
                return 0;
            nOpen = 2;
            break;
        case EVTCOND_QUEST:
            if (!(pCond->nParam >> QUESTSYSTEM_pState[pCond->nValue] & 1))
                return 0;
            nOpen = 2;
            break;
        case EVTCOND_CHOICE:
        case 5:
            return 0;
        case EVTCOND_LOCATION:
            if (!IsAreaKnown(n, pCond->nParam))
                return 0;
            *ppTrigger = pCond;
            break;
        default:
            *ppTrigger = pCond;
            break;
        }
    }
    return nOpen;
}

#define EVENT_LAST_REALM 539 /* from here on also places are entered again and again */
#define REPEAT_MAX 12 /* so often he begins one that can happen again and again; the rarest first */

static void AddEventGoals(int n)
{
    const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);
    const EVTCONDBASE_Record *pTrigger;
    const int nOpen = IsOpen(n, &pTrigger);
    int nClass;
    char szWhy[48];

    if (!nOpen)
        return;
    if ((pInfo->nFlags & EVTINFO_REPEAT) &&
        (pTrigger == NULL || s_anRuns[n] >= REPEAT_MAX ||
         (pTrigger->nType != EVTCOND_TALK && !(s_bAll && n >= EVENT_LAST_REALM))))
        return;
    nClass = pInfo->nFlags & EVTINFO_REPEAT ? 4 + s_anRuns[n] : nOpen == 2 ? 2 : 3;
    snprintf(szWhy, sizeof szWhy, "event %d", n);
    if (pTrigger == NULL) {
        GOAL goal = { .nKind = GOAL_WAIT, .nClass = nClass, .nID = -1, .nQuest = -1, .nMap = MAP_nID };

        goal.nBX = goal.nEX = PLAYER_pMainPlayer->nX >> 4;
        goal.nBY = goal.nEY = PLAYER_pMainPlayer->nY >> 4;
        snprintf(goal.szWhy, sizeof goal.szWhy, "%s", szWhy);
        AddGoal(goal, 0);
        return;
    }
    switch (pTrigger->nType) {
    case EVTCOND_LOCATION: {
        const uint32_t v = pTrigger->nValue;
        GOAL goal = { .nKind = GOAL_AREA, .nClass = nClass, .nID = n, .nQuest = -1, .nMap = pTrigger->nParam,
                      .nBX = (int)(v >> 24), .nBY = (int)(v >> 16 & 0xff), .nEX = (int)(v >> 8 & 0xff),
                      .nEY = (int)(v & 0xff) };

        snprintf(goal.szWhy, sizeof goal.szWhy, "%s", szWhy);
        AddGoal(goal, 0);
        break;
    }
    case EVTCOND_TALK:
        AddCharGoals(GOAL_TALK, nClass, CHAR_TYPE_NPC, (int)pTrigger->nValue, -1, szWhy);
        break;
    case EVTCOND_ITEM:
    case EVTCOND_LIFE:
        AddCharGoals(GOAL_HIT, nClass, pTrigger->nParam, (int)pTrigger->nValue, -1, szWhy);
        break;
    default:
        break;
    }
}

/* Of the main story, or an event gives it or waits for it */
static uint8_t s_abStory[QUEST_COUNT];

static int IsMain(int q)
{
    return QUESTGROUPBASE_GET(QUESTINFOBASE_GET(q)->nGroupID)->nFlags & QUESTGROUP_FLAG_MAIN;
}

static void FindStoryQuests(void)
{
    for (int q = 0; q < QUEST_COUNT; q++)
        s_abStory[q] = (uint8_t)IsMain(q);
    for (int n = 0; n < s_nEvents; n++) {
        const EVTINFOBASE_Record *pInfo = EVTINFOBASE_GET(n);

        for (int k = 0; k < pInfo->nCmdCount; k++) {
            if (s_apScript[n][k].nOp == EVTCMD_QUEST)
                s_abStory[s_apScript[n][k].nQ] = 1;
        }
        for (int i = 0; i < pInfo->nCondCount; i++) {
            const EVTCONDBASE_Record *pCond = EVTCONDBASE_GET(pInfo->nCondStart + i);

            if (pCond->nType == EVTCOND_QUEST && !(pInfo->nFlags & EVTINFO_REPEAT))
                s_abStory[pCond->nValue] = 1;
        }
    }
}

static int FindAnyGoal(void)
{
    s_Goal.nClass = -1;
    s_nGoals = s_nFar = 0;
    FindWays();
    for (int q = 0; q < QUESTINFOBASE_nRecordCount; q++) {
        if ((s_abStory[q] || s_bAll) && !(s_bAll && s_abHandedIn[q]) && q != TRIAL_GetQuestID())
            AddQuestGoals(q, IsMain(q) || !s_bAll ? 2 : 1); /* the others as soon as they can be done:
                                                                * parts of the story give up those that go on */
    }
    for (int n = 0; n < s_nEvents; n++)
        AddEventGoals(n);
    return s_Goal.nClass >= 0;
}

/* Someone he needs is not on this map any more: he goes to the next one and
 * comes back. (Original: the place of a monster that became an NPC stays taken,
 * nobody comes there until the map is loaded again.) */
static int FindWayOut(void)
{
    int bHere = 0, bElsewhere = 0;

    for (int m = 0; m < MAP_COUNT; m++) {
        int bGone = 0;

        if (s_anComeBack[m] >= 10)
            continue;
        for (int nType = 0; nType < 3; nType++) {
            for (int nID = 0; nID < CHAR_ID_MAX; nID++) {
                bGone |= s_abGone[nType][nID][m];
                s_abGone[nType][nID][m] = 0;
            }
        }
        s_anComeBack[m] += (uint8_t)bGone;
        bHere |= bGone && m == MAP_nID;
        bElsewhere |= bGone && m != MAP_nID;
    }
    if (bElsewhere && FindAnyGoal())
        return 1;
    if (!bHere)
        return 0;
    memset(&s_Goal, 0, sizeof s_Goal);
    s_Goal.nDist = -1;
    for (int n = 0; n < NODE_COUNT; n++) {
        if (NODE_MAP(n) != MAP_nID && s_anDist[n] >= 0 && (s_Goal.nDist < 0 || s_anDist[n] < s_Goal.nDist)) {
            s_Goal.nNode = n;
            s_Goal.nMap = NODE_MAP(n);
            s_Goal.nDist = s_anDist[n];
        }
    }
    s_Goal.nKind = GOAL_LEAVE;
    snprintf(s_Goal.szWhy, sizeof s_Goal.szWhy, "leaves map %d for a moment", MAP_nID);
    return s_Goal.nDist >= 0;
}

static int FindGoal(void)
{
    if (FindAnyGoal()) {
        if (!s_bAll || s_Goal.nClass < 2)
            return 1;
        return FindWayOut() || FindAnyGoal(); /* before the story goes on he fetches what he had to leave */
    }
    memset(s_abPerson, 0, sizeof s_abPerson); /* maybe they do not stand in the way any more */
    return FindAnyGoal() || FindWayOut();
}

/* ---- doing it --------------------------------------------------------------------------- */

static CHAR *FindNear(int nType, int nID)
{
    CHAR *pBest = NULL;
    int nBest = 0;

    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        CHAR *pChar = &CHARSYSTEM_pPool[i];
        const int d = abs(pChar->nX - PLAYER_pMainPlayer->nX) + abs(pChar->nY - PLAYER_pMainPlayer->nY);

        if (pChar->nState == CHAR_STATE_NORMAL && pChar->nType == nType && pChar->nID == nID &&
            CHAR_GetPartyIndex(pChar) == -1 && (pBest == NULL || d < nBest)) {
            pBest = pChar;
            nBest = d;
        }
    }
    return pBest;
}

/* Up to it, and looks at it: as CHAR_CheckActivePlayerNear and the OK key want */
static int StepUpTo(CHAR *pNPC)
{
    CHAR *pHero = PLAYER_pMainPlayer;

    CHAR_SetDirection(pHero, CHAR_GetDirectionForCharacter(pHero, pNPC));
    for (int i = 0; i < 24 && IsQuiet() && CHAR_GetDistance(pHero, pNPC) > 3; i++) {
        if (CHAR_Move(pHero, pHero->nDirection, 1, 0) != 0)
            break;
    }
    CHAR_SetDirection(pHero, CHAR_GetDirectionForCharacter(pHero, pNPC));
    return CHAR_GetDistance(pHero, pNPC) < 7;
}

static void Talk(CHAR *pNPC, const GOAL *pGoal)
{
    PLAYER_pNearNPC = NULL; /* the others next to it */
    for (int i = 0; i < 4; i++)
        WayFrame();
    if (!IsQuiet())
        return;
    if (PLAYER_pNearNPC != pNPC) {
        LOG("  %d stands nearer\n", PLAYER_pNearNPC == NULL ? -1 : PLAYER_pNearNPC->nID);
        PLAYER_pNearNPC = pNPC;
    }
    Key(KEY_ENTER_CODE);
    for (int i = 0; i < 3 && IsQuiet(); i++)
        WayFrame();
    if (IsQuiet()) {
        LOG("  nothing happens\n");
        return;
    }
    if (POPUPSTATE_Exist() && POPUPSTATE_GetCurrentID() == POPUP_SC_NPC) {
        int nPick = -1;

        for (int i = 0; i < NPCTASKLIST_nCount; i++) {
            const NPCTASK *pTask = NPCTASKLIST_GetSlot(i);

            if ((pTask->nType == NPCTASK_QUEST && pTask->nID == pGoal->nQuest) ||
                (pTask->nType == NPCTASK_OBJECT && pGoal->nQuest >= 0 &&
                 QUESTOBJECTCHANGEBASE_GET(pTask->nID)->nQuestID == pGoal->nQuest) ||
                pTask->nType == NPCTASK_USE_ITEM)
                nPick = i;
        }
        for (int i = 0; i < 5; i++)
            Frame();
        if (nPick < 0) {
            LOG("  the menu does not have it\n");
            Key(KEY_ESCAPE_CODE);
            return;
        }
        for (int i = 0; i < nPick; i++)
            Key(KEY_DOWN_CODE);
        Key(KEY_ENTER_CODE);
    }
}

static void Hit(CHAR *pChar)
{
    const int nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);

    pChar->nLife = nLife;
    EVTSYSTEM_pObject = NULL;
    CHAR_AddLife(pChar, -(nLife * 4 / 5)); /* some have something to say */
    if (!IsQuiet() || pChar->nState != CHAR_STATE_NORMAL || pChar->nType != CHAR_TYPE_MONSTER)
        return;
    CHARSYSTEM_Die(pChar);
    s_nKills++;
}

static void PickUp(int nItem)
{
    int nHave = INVEN_GetItemCount(nItem);

    for (int i = 0; i < MAPITEMSYSTEM_nCount;) { /* loot beside it could reach the bags only when the event has begun */
        const ITEM *pItem = MAPITEMSYSTEM_pPool[i].pItem;

        if (!s_bLoot && ITEM_GetID(pItem) != nItem && !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_QUEST))
            MAPITEMSYSTEM_DestroySlot(i);
        else
            i++;
    }
    CHAR_PickItemAll(PLAYER_pMainPlayer, 12);
    for (int i = 0; i < 40 && INVEN_GetItemCount(nItem) == nHave && IsQuiet(); i++)
        WayFrame();
    if (INVEN_GetItemCount(nItem) == nHave && IsQuiet())
        LOG("  cannot pick up item %d\n", nItem);
}

/* Steps around where he is until the event of the area begins */
static void StepAround(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;

    for (int d = 0; d < 4 && IsQuiet(); d++) {
        const int nX = pHero->nX, nY = pHero->nY;

        CHAR_SetDirection(pHero, d);
        CHAR_Move(pHero, d, 4, 0);
        if (IsQuiet()) {
            pHero->nX = (int16_t)nX;
            pHero->nY = (int16_t)nY;
        }
    }
}

/* The map for the log: walls, people (letters), the hero */
static void LogMap(void)
{
    if (!s_bLog)
        return;
    for (int y = 0; y < MAP_nH; y++) {
        for (int x = 0; x < MAP_nW; x++) {
            int c = s_aBlock[MAP_nID][y][x] ? '#' : MAP_nBaseInfo[y][x] & MAP_INFO_LINK ? '>' :
                    s_anDist[NODE(MAP_nID, x, y)] >= 0 ? '.' : ' ';

            for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
                const CHAR *pChar = &CHARSYSTEM_pPool[i];

                if (pChar->nState != CHAR_STATE_FREE && pChar->nX >> 4 == x && pChar->nY >> 4 == y)
                    c = pChar->nType == CHAR_TYPE_NPC ? 'A' + i % 26 : pChar->nType == CHAR_TYPE_MONSTER ? 'm' : '@';
            }
            putchar(c);
        }
        putchar('\n');
    }
    for (int i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_FREE)
            printf("%c %d/%d state %d at %d,%d\n", 'A' + i % 26, pChar->nType, pChar->nID, pChar->nState, pChar->nX, pChar->nY);
    }
}

/* ---- the Portal Scroll (teleport.h) ------------------------------------------------------ */

/* To one of the places, nPick counts from the last one: the way back when there is one. 0: the scroll
 * does not work here */
static int UseScroll(int nPick)
{
    const char *apText[TELEPORT_CHOICE_MAX], *szTitle;
    const int nOldMap = MAP_nID;
    int nCount;

    if (INVEN_FindItem(TELEPORT_GetScrollID()) == NULL) {
        if (!INVEN_IsHavingEmptySlot(12, 0))
            EmptyBags();
        INVEN_SaveItem(ITEMSYSTEM_CreateItem(TELEPORT_GetScrollID()));
    }
    TELEPORT_Open();
    if (!TELEPORT_IsChoosing())
        return 0;
    nCount = TELEPORT_GetChoices(apText, &szTitle) - 1; /* without "Stay here" */
    TELEPORT_Choose(nCount - 1 - nPick % nCount);
    for (int i = 0; i < 200 && (MAP_nID == nOldMap || !IsQuiet()) && GAMESTATE_nState != GAMESTATE_EVENT; i++)
        Frame();
    LOG("  scroll from map %d to map %d\n", nOldMap, MAP_nID);
    return MAP_nID != nOldMap;
}

/* From where he is he takes the scroll to a village. He must be able to come back: on foot, or with the
 * scroll again. In Berkel Capital somebody brings him to the memory layers, that is taken as given */
#define MAP_FIRST_LAYER 364
static void TestWayBack(void)
{
    const int nHere = NODE(MAP_nID, PLAYER_pMainPlayer->nX >> 4, PLAYER_pMainPlayer->nY >> 4);
    static int s_nEventsThen;
    int nEvents = 0; /* those that come again and again count once */

    for (int i = 0; i < s_nEvents; i++)
        nEvents += s_anRuns[i] > 0;
    if (s_nEventsThen == nEvents || (NODE_MAP(nHere) >= MAP_FIRST_LAYER && EVTSYSTEM_GetEventState(445)))
        return;
    if (!UseScroll(1 + nEvents) || !IsQuiet()) /* not yet, or it is no place for it */
        return;
    s_nEventsThen = nEvents;
    s_nScrolls++;
    FindWays();
    if (s_anDist[nHere] >= 0)
        return;
    s_nWaysBack++;
    for (int i = 0; i < 100 && s_anDist[nHere] < 0; i++) { /* the one where he is, is not in the list: any order */
        UseScroll(i == 0 ? 0 : rand());
        FindWays();
    }
    if (s_anDist[nHere] < 0)
        BAD("the scroll knows no way back to %d,%d of map %d", NODE_X(nHere), NODE_Y(nHere), NODE_MAP(nHere));
}

/* One thing after the other. nEnd: the event that ends it. 1 when it came to it */
static void KeepSaves(void); /* test_story_keep.h */

static int Play(int nEnd, int nMaxSteps)
{
    int nSame = 0;
    GOAL last;

    memset(&last, 0, sizeof last);
    for (int nStep = 0; nStep < nMaxSteps; nStep++) {
        CHAR *pChar;

        Settle();
        if (s_nFailed > 40)
            return 0;
        for (int q = 0; q < QUESTINFOBASE_nRecordCount; q++) /* some begin again, by scripts */
            s_abHandedIn[q] |= QUESTSYSTEM_pState[q] == QUESTSTATE_ENDED;
        if (getenv("INOTIA_TEST_STORY_KEEP") != NULL && s_abHandedIn[324] && IsQuiet()) {
            KeepSaves();
            exit(s_nFailed != 0);
        }
        if (!s_bAll && EVTSYSTEM_GetEventState(nEnd))
            return 1;
        if (!INVEN_IsHavingEmptySlot(12, 0))
            EmptyBags();
        if (s_bScroll && IsQuiet())
            TestWayBack();
        if (!IsQuiet())
            continue;
        if (!FindGoal()) {
            if (s_bAll) {
                s_bLogFar = s_bLog;
                FindGoal();
                return EVTSYSTEM_GetEventState(nEnd);
            }
            BAD("nothing to do at %d,%d of map %d (%d goals, no way to %d)", PLAYER_pMainPlayer->nX >> 4,
                PLAYER_pMainPlayer->nY >> 4, MAP_nID, s_nGoals, s_nFar);
            for (int q = 0; q < QUESTINFOBASE_nRecordCount; q++) {
                if (QUESTSYSTEM_pState[q] == QUESTSTATE_GOING || QUESTSYSTEM_pState[q] == QUESTSTATE_READY)
                    LOG("quest %d, state %d\n", q, QUESTSYSTEM_pState[q]);
            }
            s_bLogFar = 1;
            FindGoal();
            LogMap();
            return 0;
        }
        LOG("step %d: map %d %d,%d: %s, class %d, kind %d, %d: map %d %d,%d, %d steps away\n", nStep, MAP_nID,
            PLAYER_pMainPlayer->nX >> 4, PLAYER_pMainPlayer->nY >> 4, s_Goal.szWhy, s_Goal.nClass, s_Goal.nKind,
            s_Goal.nID & 0xffff, s_Goal.nMap, NODE_X(s_Goal.nNode), NODE_Y(s_Goal.nNode), s_Goal.nDist);
        nSame = strcmp(last.szWhy, s_Goal.szWhy) == 0 ? nSame + 1 : 0;
        last = s_Goal;
        if (nSame > 400) {
            int nUsed = 0, nGold = 0, nBags = 0;

            BAD("no progress with %s on map %d", s_Goal.szWhy, MAP_nID);
            for (int i = 0; i < ITEMPOOL_SIZE; i++) {
                nUsed += ITEMPOOL_pPool[i].nPoolFlags & 1;
                nGold += (ITEMPOOL_pPool[i].nPoolFlags & 1) && ITEM_GetID(&ITEMPOOL_pPool[i]) == ITEM_MONEY;
            }
            for (int i = 0; i < INVEN_BAG_COUNT * INVEN_SLOT_COUNT; i++)
                nBags += INVEN_pItem[i / INVEN_SLOT_COUNT][i % INVEN_SLOT_COUNT] != NULL;
            LOG("items: %d, %d of them gold, %d in the bags, %d on the ground\n", nUsed, nGold, nBags, MAPITEMSYSTEM_nCount);
            return 0;
        }
        if (!WalkTo(s_Goal.nNode))
            continue;
        switch (s_Goal.nKind) {
        case GOAL_LEAVE:
            break;
        case GOAL_AREA:
            StepAround();
            if (IsQuiet() && nSame > 3) {
                BAD("%s does not begin at %d,%d of map %d", s_Goal.szWhy, PLAYER_pMainPlayer->nX >> 4,
                    PLAYER_pMainPlayer->nY >> 4, MAP_nID);
                return 0;
            }
            break;
        case GOAL_TALK:
        case GOAL_HIT:
            pChar = FindNear(s_Goal.nID >> 16, s_Goal.nID & 0xffff);
            for (int i = 0; i < 4000 && pChar == NULL && IsQuiet(); i++) { /* fades in, or comes back */
                WayFrame();
                pChar = FindNear(s_Goal.nID >> 16, s_Goal.nID & 0xffff);
            }
            if (!IsQuiet())
                break;
            if (pChar == NULL) {
                LOG("  %d/%d is not on map %d\n", s_Goal.nID >> 16, s_Goal.nID & 0xffff, MAP_nID);
                s_abGone[s_Goal.nID >> 16][s_Goal.nID & 0xffff][MAP_nID] = 1;
            } else if (s_Goal.nKind == GOAL_HIT) {
                Hit(pChar);
            } else if (StepUpTo(pChar)) {
                Talk(pChar, &s_Goal);
            } else {
                UTILBOX rt;

                CHAR_GetAreaRect(pChar, pChar->nX, pChar->nY, &rt);
                LOG("  %d cannot be reached: it is at %d,%d (%d,%d-%d,%d), he at %d,%d\n", pChar->nID, pChar->nX,
                    pChar->nY, rt.nX1, rt.nY1, rt.nX2, rt.nY2, PLAYER_pMainPlayer->nX, PLAYER_pMainPlayer->nY);
            }
            break;
        case GOAL_ITEM:
            PickUp(s_Goal.nID);
            break;
        case GOAL_SEAL:
            CHECK(INVEN_FindItem(ITEM_EMBLEM) != NULL);
            pChar = MERCENARYSYSTEM_MakeMercenary(INVEN_FindItem(ITEM_EMBLEM));
            CHECK(pChar != NULL);
            if (pChar != NULL)
                MERCENARYSYSTEM_IncludeParty(pChar);
            break;
        case GOAL_WAIT: {
            int bThere = 0;

            for (int i = 0; i < 700 && !bThere && IsQuiet(); i++) {
                WayFrame();
                for (int k = 0; k < MAPITEMSYSTEM_nCount && s_Goal.nID >= 0; k++)
                    bThere |= ITEM_GetID(MAPITEMSYSTEM_pPool[k].pItem) == s_Goal.nID;
                if (s_Goal.nID < 0 && i > 10) {
                    BAD("%s does not begin by itself", s_Goal.szWhy);
                    EVTSYSTEM_DoCheckAllEvent(EVTWHEN_QUEST);
                    break;
                }
            }
            if (s_Goal.nID >= 0 && !bThere && IsQuiet()) {
                LOG("  item %d does not come on map %d\n", s_Goal.nID, MAP_nID);
                s_abNoItem[s_Goal.nID][MAP_nID] = 1;
            }
            break;
        }
        default:
            break;
        }
    }
    BAD("not at the end after %d steps", nMaxSteps);
    return 0;
}
