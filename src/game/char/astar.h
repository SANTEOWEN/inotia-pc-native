/* astar.h - ASTAR, the A* search on the 8-pixel grid, and its node pools
 * (ASNODE in ASPOOL, ASSTACK in ASSTACKPOOL). A class in the original. */
#ifndef INOTIA_GAME_CHAR_ASTAR_H
#define INOTIA_GAME_CHAR_ASTAR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 0x48 bytes */
typedef struct ASNODE {
    int32_t        nF;         /* +0 nG + nH */
    int32_t        nG;         /* +4 cost from the start */
    int32_t        nH;         /* +8 distance to the goal */
    uint8_t        nX;         /* +0xc */
    uint8_t        nY;         /* +0xd */
    uint8_t        nChildCount; /* +0xe */
    int16_t        nID;        /* +0x10 nY + nRows * nX */
    struct ASNODE *pParent;    /* +0x18 */
    struct ASNODE *pNext;      /* +0x20 */
    struct ASNODE *apChild[4]; /* +0x28 */
} ASNODE;

typedef struct ASSTACK {
    ASNODE         *pNode;
    struct ASSTACK *pNext;
} ASSTACK;

#define ASPOOL_COUNT      500
#define ASSTACKPOOL_COUNT 100

typedef struct ASTAR {
    uint8_t  nX;      /* +0 start */
    uint8_t  nY;
    uint8_t  nTX;     /* +2 goal */
    uint8_t  nTY;
    uint16_t nTID;    /* +4 */
    ASNODE  *pOpen;   /* +8 by nF */
    ASNODE  *pClosed; /* +0x10 */
    ASNODE  *pBest;   /* +0x18 the end of the path: follow pParent */
    ASSTACK *pStack;  /* +0x20 */
    int (*pfnValid)(int nX, int nY, int nTX, int nTY);          /* +0x28 */
    int (*pfnCost)(const ASNODE *pFrom, const ASNODE *pTo);     /* +0x30 */
    uint8_t  nRows;   /* +0x38 */
    int32_t  nRange;  /* +0x3c how close to the goal is enough */
    int32_t  unk_40;
} ASTAR;

extern ASNODE  *ASPOOL_pPool;
extern ASNODE  *ASPOOL_pListPool;
extern ASSTACK *ASSTACKPOOL_pPool;
extern ASSTACK *ASSTACKPOOL_pListPool;

void    ASNODE_Initialize(ASNODE *pNode);
void    ASNODE_Destroy(ASNODE *pNode);
void    ASLIST_AddHead(ASNODE **ppList, ASNODE *pNode);
void    ASLIST_AddOrder(ASNODE **ppList, ASNODE *pNode);
ASNODE *ASLIST_PopHead(ASNODE **ppList);
ASNODE *ASLIST_RemoveNode(ASNODE **ppList, ASNODE *pPrev, ASNODE *pNode);
void    ASPOOL_Free(ASNODE *pNode);
void    ASPOOL_Initialize(void);
void    ASPOOL_Create(void);
void    ASPOOL_Destroy(void);
ASNODE *ASPOOL_Allocate(void);
void    ASPOOL_FreeList(ASNODE *pList);

void     ASSTACK_Initialize(ASSTACK *pStack);
void     ASSTACK_Destroy(ASSTACK *pStack);
void     ASSTACKLIST_AddHead(ASSTACK **ppList, ASSTACK *pStack);
ASSTACK *ASSTACKLIST_PopHead(ASSTACK **ppList);
void     ASSTACKPOOL_Initialize(void);
void     ASSTACKPOOL_Create(void);
void     ASSTACKPOOL_Destroy(void);
ASSTACK *ASSTACKPOOL_Allocate(void);
void     ASSTACKPOOL_Free(ASSTACK *pStack);
void     ASSTACKPOOL_FreeList(ASSTACK *pList);

void ASSYSTEM_Initialize(void);
void ASSYSTEM_Create(void);
void ASSYSTEM_Destroy(void);

void    ASTAR_ASTAR(ASTAR *pStar);  /* constructor */
void    ASTAR__ASTAR(ASTAR *pStar); /* destructor */
void    ASTAR_ClearNodes(ASTAR *pStar);
int     ASTAR_GeneratePath(ASTAR *pStar, int nX, int nY, int nTX, int nTY, int nRange, int nParam);
int     ASTAR_Step(ASTAR *pStar); /* 1 arrived, 0 go on, -1 no way */
ASNODE *ASTAR_GetBest(ASTAR *pStar);
int     ASTAR_CreateChildren(ASTAR *pStar, ASNODE *pNode);
int     ASTAR_LinkChild(ASTAR *pStar, ASNODE *pNode, const ASNODE *pChild);
ASNODE *ASTAR_CheckList(ASTAR *pStar, ASNODE *pList, int nID);
int     ASTAR_UpdateParents(ASTAR *pStar, ASNODE *pNode);
void    ASTAR_AddToOpen(ASTAR *pStar, ASNODE *pNode);
int     ASTAR_Push(ASTAR *pStar, ASNODE *pNode);
ASNODE *ASTAR_Pop(ASTAR *pStar);

#ifdef __cplusplus
}
#endif
#endif
