/* acttrans.h - ACTTRANS_*, ACTTRANSSYSTEM_*: what an action sends out (arrows, spells
 * falling on a target, rays in all directions). ACTDATABASE names the first
 * ACTTRANSMITBASE row and how many follow; each row makes one or more of these. */
#ifndef INOTIA_GAME_ITEM_ACTTRANS_H
#define INOTIA_GAME_ITEM_ACTTRANS_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ACTTRANSSYSTEM_POOL_SIZE   32
#define ACTTRANSSYSTEM_TARGET_SIZE 16

/* ACTTRANSMITBASE_Record.nMoveType */
enum {
    ACTTRANS_MOVE_EFFECT = 0, /* an animation at the target, acts at frame nHitFrame */
    ACTTRANS_MOVE_TRACE,      /* follows the target */
    ACTTRANS_MOVE_POSITION,   /* flies to a point given by the ADD row */
    ACTTRANS_MOVE_TARGETLIST  /* flies to where ACTTRANSSYSTEM_pTarget[] stood */
};

/* ACTTRANSMITBASE_Record.nFlags */
#define ACTTRANSMIT_FLAG_SPRITE 1 /* nEffectID is a sprite of pack 7, not an EFFECTINFOBASE id */
#define ACTTRANSMIT_FLAG_ROTATE 2 /* turned towards its destination */
#define ACTTRANSMIT_FLAG_SCREEN 4 /* sprite: drawn with the screen filter */

enum { ACTTRANS_STATE_NEW = 0, ACTTRANS_STATE_MOVE, ACTTRANS_STATE_DONE };

/* 0x28 bytes */
typedef struct ACTTRANS {
    struct CHAR *pChar;       /* +0 who acts */
    struct CHAR *pTarget;     /* +8 may be NULL for the types that fly to a point */
    int16_t      nX;          /* +0x10 pixels on the map */
    int16_t      nY;          /* +0x12 */
    uint16_t     nActID;      /* +0x14 */
    uint8_t      nActLevel;   /* +0x16 */
    uint8_t      nState;      /* +0x17 ACTTRANS_STATE_* */
    uint8_t      nFrame;      /* +0x18 */
    uint8_t      nFrameCount; /* +0x19 of the animation, 0 for a sprite */
    int16_t      nAngle;      /* +0x1a degrees */
    uint8_t      nTransmitID; /* +0x1c ACTTRANSMITBASE row */
    uint8_t      nHitFrame;   /* +0x1d acts at this frame (EFFECT) or at the latest then (POSITION) */
    uint8_t      nMoveType;   /* +0x1e ACTTRANS_MOVE_* */
    int16_t      nEffectID;   /* +0x20 see ACTTRANSMIT_FLAG_SPRITE */
    int16_t      nDestX;      /* +0x22 */
    int16_t      nDestY;      /* +0x24 */
} ACTTRANS;

extern ACTTRANS    *ACTTRANSSYSTEM_pPool;
extern uint32_t     ACTTRANSSYSTEM_nUsedInfo; /* a bit per pool entry */
/* Set by CHAR: whom an action aims at and where they stood when it began. */
extern int          ACTTRANSSYSTEM_nTargetCount;
extern struct CHAR *ACTTRANSSYSTEM_pTarget[ACTTRANSSYSTEM_TARGET_SIZE];
extern int32_t      ACTTRANSSYSTEM_nCoordX[ACTTRANSSYSTEM_TARGET_SIZE];
extern int32_t      ACTTRANSSYSTEM_nCoordY[ACTTRANSSYSTEM_TARGET_SIZE];

void ACTTRANS_Initialize(ACTTRANS *pTrans);
/* The ACTTRANS_Process* functions return 0 when the entry is finished. */
int  ACTTRANS_ProcessEffectDivineLighting(ACTTRANS *pTrans);
int  ACTTRANS_ProcessEffect(ACTTRANS *pTrans);
int  ACTTRANS_ProcessTrace(ACTTRANS *pTrans);
int  ACTTRANS_ProcessPosition(ACTTRANS *pTrans);
void ACTTRANS_ProcessAction(ACTTRANS *pTrans);
int  ACTTRANS_AddEffect(ACTTRANS *pTrans, int nEffectID);

void ACTTRANSSYSTEM_Initialize(void);
void ACTTRANSSYSTEM_Create(void);
void ACTTRANSSYSTEM_Destroy(void);
int  ACTTRANSSYSTEM_Allocate(void); /* pool index, -1 when full */
void ACTTRANSSYSTEM_Free(int nIndex);
void ACTTRANSSYSTEM_RemoveAll(void);
void ACTTRANSSYSTEM_Process(void);
void ACTTRANSSYSTEM_Draw(void);
/* Which of the sprites for 0, 22, 45 and 67 degrees shows (nDX, nDY); sets the quarter turn. */
int  ACTTRANSSYSTEM_GetSpriteOffset(ACTTRANS *pTrans, int nDX, int nDY);
void ACTTRANSSYSTEM_SetRotate(ACTTRANS *pTrans, int nDX, int nDY);
/* The first entry made, or NULL. When a needed pTarget is missing the entry is already
 * free again but still returned (as the original). */
ACTTRANS *ACTTRANSSYSTEM_Make(struct CHAR *pChar, struct CHAR *pTarget, int nActID, int nLevel);
/* Ray nIndex of nCount around the character. */
int  ACTTRANSSYSTEM_MakeRadiate(struct CHAR *pChar, struct CHAR *pTarget, int nActID, int nLevel,
                                int nIndex, int nCount);

#ifdef __cplusplus
}
#endif
#endif
