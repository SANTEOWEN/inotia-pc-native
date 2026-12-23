/* gensystem.h - GENSYSTEM: the places of a map where monsters (and things
 * quests ask for) appear, and appear again after a while. */
#ifndef INOTIA_GAME_MONSTER_GENSYSTEM_H
#define INOTIA_GAME_MONSTER_GENSYSTEM_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GENSYSTEM_POOL_SIZE 50
#define GENSYSTEM_CHECK_GAP 150 /* frames between two GENSYSTEM_Process (name invented) */

/* GENSLOT_GetType */
enum {
    GENSLOT_TYPE_MONSTER       = 0, /* nID = MONDATABASE row */
    GENSLOT_TYPE_QUEST_MONSTER = 1, /* nID = QUESTGENBASE row, while its quest is in progress */
    GENSLOT_TYPE_QUEST_ITEM    = 2
};

/* GENSLOT.nFlags (type and field names invented) */
#define GENSLOT_FLAG_TYPE 0x0f
#define GENSLOT_FLAG_OUT  0x40 /* pObject is on the map */
#define GENSLOT_FLAG_USED 0x80

/* 0x20 bytes */
typedef struct GENSLOT {
    uint8_t  nFlags;    /* +0 GENSLOT_FLAG_* */
    uint16_t nID;       /* +2 */
    uint8_t  nX;        /* +4 cell */
    uint8_t  nY;        /* +5 */
    int64_t  nInterval; /* +8 frames until the next one, 0: only once */
    int64_t  nWait;     /* +0x10 frames left; appears at 0 or less */
    void    *pObject;   /* +0x18 CHAR or ITEM; only compared, never followed */
} GENSLOT;

extern GENSLOT *GENSYSTEM_pData; /* GENSYSTEM_POOL_SIZE entries */
extern int      GENSYSTEM_nCount;
extern int64_t  GENSYSTEM_nCheckTime; /* g_nGlobalCoolTimeCount of the next GENSYSTEM_Process */

void     GENSYSTEM_Create(void);
void     GENSYSTEM_Destroy(void);
void     GENSYSTEM_Initialize(void);
GENSLOT *GENSYSTEM_Allocate(void); /* NULL: all in use */
GENSLOT *GENSYSTEM_GetSlot(int nIndex);
void     GENSYSTEM_Free(GENSLOT *pSlot);
/* nInterval as in the table (MONDATABASE nGenID), 10 of it are 15 frames */
int      GENSYSTEM_Add(int nType, int nID, int x, int y, int nInterval);
CHAR    *GENSYSTEM_ProduceMonster(const GENSLOT *pSlot);
void     GENSYSTEM_Process(void);
void     GENSYSTEM_Reset(int nType, void *pObject); /* 0: a CHAR has died, 1: an ITEM was taken */

#ifdef __cplusplus
}
#endif
#endif
