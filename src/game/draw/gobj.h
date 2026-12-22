/* gobj.h - GOBJ: the splashes left behind by those who wade through water
 * (CHAR_CheckOnWater). MAP_DrawLayer draws GOBJPOOL_pListUsed. */
#ifndef INOTIA_GAME_DRAW_GOBJ_H
#define INOTIA_GAME_DRAW_GOBJ_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GOBJ {
    int16_t      nX;     /* +0 pixels */
    int16_t      nY;     /* +2 */
    uint8_t      nType;  /* +4 always 0; nothing else is drawn */
    uint8_t      nFrame; /* +5 gone after GOBJ_FRAMES */
    struct GOBJ *pNext;  /* +8 */
} GOBJ;

#define GOBJPOOL_COUNT 128
#define GOBJ_FRAMES    12

extern GOBJ *GOBJPOOL_pPool;
extern GOBJ *GOBJPOOL_pListPool;
extern GOBJ *GOBJPOOL_pListUsed;

void  GOBJ_Initialize(GOBJ *pObj);
void  GOBJ_Destroy(GOBJ *pObj);
void  GOBJ_Draw(const GOBJ *pObj, int x, int y, int bFront); /* the front half is the back one upside down */
void  GOBJLIST_AddHead(GOBJ **ppList, GOBJ *pObj);
GOBJ *GOBJLIST_PopHead(GOBJ **ppList);
GOBJ *GOBJLIST_RemoveNode(GOBJ **ppList, GOBJ *pPrev, GOBJ *pObj); /* the one after it */
void  GOBJPOOL_Free(GOBJ *pObj);
void  GOBJPOOL_Initialize(void);
void  GOBJPOOL_Create(void);
void  GOBJPOOL_Destroy(void);
GOBJ *GOBJPOOL_Allocate(void);
void  GOBJPOOL_FreeList(GOBJ *pList);
void  GOBJSYSTEM_Create(void);
void  GOBJSYSTEM_Destroy(void);
void  GOBJSYSTEM_Process(void);
void  GOBJSYSTEM_RemoveAll(void);

#ifdef __cplusplus
}
#endif
#endif
