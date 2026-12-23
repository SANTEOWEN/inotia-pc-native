/* worldmapbuilder.c - see worldmapbuilder.h. */
#include "game/worldmap/worldmapbuilder.h"

#include <stddef.h>
#include <string.h>

#include "game/core/mem.h"

#define LIST_GROWTH 32

WORLDMAPNODE **g_ppsWorldMapList;
WORLDMAPNODE  *g_psWorldMapHead;
int            g_nWorldMapCount;
int            g_nWorldMapMax;

/* 0x1f7620 size 216: room for nMore nodes. PORT: gives up when there is no memory;
 * the original tries for ever. */
void WORLDMAPBUILDER_CheckCapacity(int nMore)
{
    while (g_nWorldMapMax - nMore < g_nWorldMapCount) {
        const size_t   nMax = (size_t)g_nWorldMapMax + LIST_GROWTH;
        WORLDMAPNODE **ppList = MEM_Malloc(nMax * sizeof *ppList);

        if (ppList == NULL) {
            return;
        }
        /* PORT: the first list is cleared too */
        memset(ppList, 0, nMax * sizeof *ppList);
        if (g_ppsWorldMapList != NULL) {
            memcpy(ppList, g_ppsWorldMapList, (size_t)g_nWorldMapCount * sizeof *ppList);
            MEM_Free(g_ppsWorldMapList);
        }
        g_nWorldMapMax = (int)nMax;
        g_ppsWorldMapList = ppList;
    }
}

/* 0x1f76f8 size 16 */
void WORLDMAPBUILDER_Create(int nCapacity)
{
    WORLDMAPBUILDER_CheckCapacity(nCapacity != 0 ? nCapacity : LIST_GROWTH);
}

/* 0x1f7708 size 132 */
void WORLDMAPBUILDER_Destroy(void)
{
    for (int i = 0; i < g_nWorldMapCount; i++) {
        MEM_Free(g_ppsWorldMapList[i]);
    }
    MEM_Free(g_ppsWorldMapList);
    g_ppsWorldMapList = NULL;
    g_nWorldMapCount = 0;
    g_psWorldMapHead = NULL;
    g_nWorldMapMax = 0;
}

/* 0x1f778c size 96. PORT: a name that is too long is cut; the original aborts. */
WORLDMAPNODE *WORLDMAPBUILDER_CreateNode(int nSprite, int nMapID, const char *szName)
{
    WORLDMAPNODE *pNode = MEM_Malloc(sizeof *pNode);

    if (pNode != NULL) {
        memset(pNode, 0, sizeof *pNode);
        pNode->nSprite = nSprite;
        pNode->nMapID = nMapID;
        strncpy(pNode->szName, szName, sizeof pNode->szName - 1);
    }
    return pNode;
}

/* 0x1f77ec size 48 */
WORLDMAPNODE *WORLDMAPBUILDER_Find(uint64_t nIndex)
{
    return nIndex < (uint64_t)g_nWorldMapCount ? g_ppsWorldMapList[nIndex] : NULL;
}

/* 0x1f781c size 108 */
WORLDMAPNODE *WORLDMAPBUILDER_FindByName(const char *szName)
{
    for (int i = 0; i < g_nWorldMapCount && g_ppsWorldMapList[i] != NULL; i++) {
        if (strcmp(g_ppsWorldMapList[i]->szName, szName) == 0) {
            return g_ppsWorldMapList[i];
        }
    }
    return NULL;
}

/* 0x1f7888 size 72 */
WORLDMAPNODE *WORLDMAPBUILDER_FindByMapID(int nMapID)
{
    for (int i = 0; i < g_nWorldMapCount && g_ppsWorldMapList[i] != NULL; i++) {
        if (g_ppsWorldMapList[i]->nMapID == nMapID) {
            return g_ppsWorldMapList[i];
        }
    }
    return NULL;
}

/* 0x1f79c8 size 188 */
int64_t WORLDMAPBUILDER_AddNode(WORLDMAPNODE *pNode)
{
    if (pNode == NULL || WORLDMAPBUILDER_FindByMapID(pNode->nMapID) != NULL) {
        return 0;
    }
    WORLDMAPBUILDER_CheckCapacity(1);
    if (g_nWorldMapCount >= g_nWorldMapMax) { /* PORT: no memory */
        return 0;
    }
    if (g_nWorldMapCount == 0) {
        g_psWorldMapHead = pNode;
    }
    g_ppsWorldMapList[g_nWorldMapCount++] = pNode;
    if (g_nWorldMapCount < g_nWorldMapMax) {
        g_ppsWorldMapList[g_nWorldMapCount] = NULL;
    }
    return 1;
}

/* 0x1f78d0 size 248 */
int64_t WORLDMAPBUILDER_Add(int nSprite, int nMapID, const char *szName)
{
    WORLDMAPNODE *pNode = WORLDMAPBUILDER_CreateNode(nSprite, nMapID, szName);

    if (WORLDMAPBUILDER_AddNode(pNode) == 0) {
        MEM_Free(pNode);
        return 0;
    }
    return 1;
}

/* 0x1f7a84 size 132 */
int64_t WORLDMAPBUILDER_LinkByMapID(int nMapID, unsigned nLink, int nToMapID)
{
    WORLDMAPNODE *pFrom = WORLDMAPBUILDER_FindByMapID(nMapID);
    WORLDMAPNODE *pTo = WORLDMAPBUILDER_FindByMapID(nToMapID);

    if (nLink >= WORLDMAP_LINK_COUNT || pFrom == NULL || pTo == NULL) {
        return 0;
    }
    pFrom->pLink[nLink] = pTo;
    return 1;
}

/* 0x1f7b08 size 216. The original takes the last node of a name that it meets
 * before it has found both. */
int64_t WORLDMAPBUILDER_LinkByName(const char *szName, unsigned nLink, const char *szToName)
{
    WORLDMAPNODE *pFrom = NULL;
    WORLDMAPNODE *pTo = NULL;

    if (nLink >= WORLDMAP_LINK_COUNT) {
        return 0;
    }
    for (int i = 0; i < g_nWorldMapCount && (pFrom == NULL || pTo == NULL); i++) {
        WORLDMAPNODE *pNode = g_ppsWorldMapList[i];

        if (pNode == NULL) {
            break;
        }
        if (strcmp(pNode->szName, szName) == 0) {
            pFrom = pNode;
        }
        if (strcmp(pNode->szName, szToName) == 0) {
            pTo = pNode;
        }
    }
    if (pFrom == NULL || pTo == NULL) {
        return 0;
    }
    pFrom->pLink[nLink] = pTo;
    return 1;
}

/* 0x1f7be0 size 16 */
int WORLDMAPBUILDER_GetCount(void)
{
    return g_nWorldMapCount;
}

/* 0x1f7bf0 size 36 */
int WORLDMAPBUILDER_Exist(const WORLDMAPNODE *pNode, unsigned nLink)
{
    return WORLDMAPBUILDER_Get(pNode, nLink) != NULL;
}

/* 0x1f7c14 size 28 */
WORLDMAPNODE *WORLDMAPBUILDER_Get(const WORLDMAPNODE *pNode, unsigned nLink)
{
    return nLink < WORLDMAP_LINK_COUNT ? pNode->pLink[nLink] : NULL;
}

/* 0x1f7c30 size 8 */
WORLDMAPNODE *WORLDMAPBUILDER_GetLeft(const WORLDMAPNODE *pNode)
{
    return pNode->pLink[WORLDMAP_LEFT];
}

/* 0x1f7c38 size 8 */
WORLDMAPNODE *WORLDMAPBUILDER_GetRight(const WORLDMAPNODE *pNode)
{
    return pNode->pLink[WORLDMAP_RIGHT];
}

/* 0x1f7c40 size 8 */
WORLDMAPNODE *WORLDMAPBUILDER_GetUp(const WORLDMAPNODE *pNode)
{
    return pNode->pLink[WORLDMAP_UP];
}

/* 0x1f7c48 size 8 */
WORLDMAPNODE *WORLDMAPBUILDER_GetDown(const WORLDMAPNODE *pNode)
{
    return pNode->pLink[WORLDMAP_DOWN];
}

/* PORT: the original has no table but 328 calls of Add and then 1312 of
 * LinkByMapID, always all four links of a map. */
static const struct {
    int16_t     nMapID;
    int16_t     nSprite;
    const char *szName;
    int16_t     anLink[WORLDMAP_LINK_COUNT];
} s_aWorld[] = {
#include "game/worldmap/worldmap_table.inc"
};
#define WORLD_COUNT ((int)(sizeof s_aWorld / sizeof s_aWorld[0]))

/* 0x1f7c50 size 26744 */
void WORLDMAPBUILDER_Maker(void)
{
    WORLDMAPBUILDER_Create(100);
    for (int i = 0; i < WORLD_COUNT; i++) {
        WORLDMAPBUILDER_Add(s_aWorld[i].nSprite, s_aWorld[i].nMapID, s_aWorld[i].szName);
    }
    for (int i = 0; i < WORLD_COUNT; i++) {
        for (unsigned nLink = 0; nLink < WORLDMAP_LINK_COUNT; nLink++) {
            WORLDMAPBUILDER_LinkByMapID(s_aWorld[i].nMapID, nLink, s_aWorld[i].anLink[nLink]);
        }
    }
}
