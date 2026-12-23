/* worldmapbuilder.h - WORLDMAPBUILDER_*: which area of the world map picture each
 * map belongs to, and which area lies to its left, right, up and down. */
#ifndef INOTIA_GAME_WORLDMAP_WORLDMAPBUILDER_H
#define INOTIA_GAME_WORLDMAP_WORLDMAPBUILDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WORLDMAP_SPRITE_COUNT 94 /* in i_worldmap.dat */
#define WORLDMAP_NAME_SIZE    64

enum { /* WORLDMAPNODE.pLink (names invented) */
    WORLDMAP_LEFT  = 0,
    WORLDMAP_RIGHT = 1,
    WORLDMAP_UP    = 2,
    WORLDMAP_DOWN  = 3,
    WORLDMAP_LINK_COUNT
};

typedef struct WORLDMAPNODE {                       /* 0x68 bytes; name invented */
    int                  nSprite;                   /* 0x00 of i_worldmap.dat */
    int                  nMapID;                    /* 0x04 */
    char                 szName[WORLDMAP_NAME_SIZE]; /* 0x08 the area, in Korean */
    struct WORLDMAPNODE *pLink[WORLDMAP_LINK_COUNT]; /* 0x48 */
} WORLDMAPNODE;

extern WORLDMAPNODE **g_ppsWorldMapList;
extern WORLDMAPNODE  *g_psWorldMapHead; /* the first one added */
extern int            g_nWorldMapCount;
extern int            g_nWorldMapMax;

void          WORLDMAPBUILDER_CheckCapacity(int nMore);
void          WORLDMAPBUILDER_Create(int nCapacity); /* 0: 32 */
void          WORLDMAPBUILDER_Destroy(void);
WORLDMAPNODE *WORLDMAPBUILDER_CreateNode(int nSprite, int nMapID, const char *szName);
WORLDMAPNODE *WORLDMAPBUILDER_Find(uint64_t nIndex);
WORLDMAPNODE *WORLDMAPBUILDER_FindByName(const char *szName); /* the first map of the area */
WORLDMAPNODE *WORLDMAPBUILDER_FindByMapID(int nMapID);
int64_t       WORLDMAPBUILDER_Add(int nSprite, int nMapID, const char *szName);
int64_t       WORLDMAPBUILDER_AddNode(WORLDMAPNODE *pNode); /* 0: the map is there already */
int64_t       WORLDMAPBUILDER_LinkByMapID(int nMapID, unsigned nLink, int nToMapID);
int64_t       WORLDMAPBUILDER_LinkByName(const char *szName, unsigned nLink, const char *szToName);
int           WORLDMAPBUILDER_GetCount(void);
int           WORLDMAPBUILDER_Exist(const WORLDMAPNODE *pNode, unsigned nLink);
WORLDMAPNODE *WORLDMAPBUILDER_Get(const WORLDMAPNODE *pNode, unsigned nLink);
WORLDMAPNODE *WORLDMAPBUILDER_GetLeft(const WORLDMAPNODE *pNode);
WORLDMAPNODE *WORLDMAPBUILDER_GetRight(const WORLDMAPNODE *pNode);
WORLDMAPNODE *WORLDMAPBUILDER_GetUp(const WORLDMAPNODE *pNode);
WORLDMAPNODE *WORLDMAPBUILDER_GetDown(const WORLDMAPNODE *pNode);
void          WORLDMAPBUILDER_Maker(void); /* the whole world */

#ifdef __cplusplus
}
#endif
#endif
