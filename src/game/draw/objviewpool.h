/* objviewpool.h - OBJVIEWPOOL_*: the list MAP_DrawLayer sorts everything that
 * stands on the map into, back to front. */
#ifndef INOTIA_GAME_DRAW_OBJVIEWPOOL_H
#define INOTIA_GAME_DRAW_OBJVIEWPOOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OBJVIEWPOOL_SIZE 512

/* OBJVIEW.nType */
enum {
    OBJVIEW_GOBJ         = 2, /* a game object, part behind characters */
    OBJVIEW_MAPFEATURE   = 3,
    OBJVIEW_CHAR         = 4,
    OBJVIEW_GOBJ_FRONT   = 5  /* the same object's part in front of them */
};

/* 0x20 bytes */
typedef struct OBJVIEW {
    uint64_t        nOrder; /* +0 y * 256 + rank among things at the same y */
    uint8_t         nType;  /* +8 */
    void           *pObj;   /* +0x10 */
    struct OBJVIEW *pNext;  /* +0x18 */
} OBJVIEW;

extern OBJVIEW *OBJVIEWPOOL_pPool;
extern OBJVIEW *OBJVIEWPOOL_pListUsed[2]; /* the game fills only the first */
extern OBJVIEW *OBJVIEWPOOL_pListPool;    /* free nodes */

void     OBJVIEWPOOL_AddHead(OBJVIEW **ppList, OBJVIEW *pView);
void     OBJVIEWPOOL_AddOrder(OBJVIEW **ppList, OBJVIEW *pView);
OBJVIEW *OBJVIEWPOOL_PopHead(OBJVIEW **ppList);
void     OBJVIEWPOOL_Create(void);
void     OBJVIEWPOOL_Destroy(void);
OBJVIEW *OBJVIEWPOOL_Allocate(void);
void     OBJVIEWPOOL_FreeAll(void);

#ifdef __cplusplus
}
#endif
#endif
