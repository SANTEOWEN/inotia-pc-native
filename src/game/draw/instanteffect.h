/* instanteffect.h - INSTANTEFFECT: sprites and animations that turn or grow
 * for a while. Nothing in v1.4.2 adds one, so the pool stays empty; it is
 * still asked by ACTTRANSSYSTEM_Draw and emptied by MAPSYSTEM_ChangeMap. */
#ifndef INOTIA_GAME_DRAW_INSTANTEFFECT_H
#define INOTIA_GAME_DRAW_INSTANTEFFECT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ACTTRANS;
struct INSTANTEFFECT;
typedef void (*INSTANTEFFECT_DRAWPROC)(struct INSTANTEFFECT *pEffect);

/* INSTANTEFFECT.nKind (names invented) */
enum { INSTANTEFFECT_KIND_SPRITE = 0, INSTANTEFFECT_KIND_ANIMATION = 1 };

/* 0x40 bytes; field names invented */
typedef struct INSTANTEFFECT {
    uint8_t                nKind;      /* +0 INSTANTEFFECT_KIND_* */
    int16_t                nPack;      /* +2 SNASYS pack, -1: slot not in use */
    int32_t                nEntry;     /* +4 sprite or animation of the pack */
    int16_t                nPalette;   /* +8 animations only */
    int16_t                nScale;     /* +0xa percent, sprites only */
    int16_t                nScaleStep; /* +0xc added each frame */
    int16_t                nAngle;     /* +0xe degrees */
    int16_t                nAngleStep; /* +0x10 added each frame */
    int16_t                nFrameCount; /* +0x12 how long it lasts */
    int64_t                nX;         /* +0x18 map pixels */
    int64_t                nY;         /* +0x20 */
    uint8_t                bFlipX;     /* +0x28 */
    uint8_t                bFlipY;     /* +0x29 */
    int16_t                nFrame;     /* +0x2a */
    INSTANTEFFECT_DRAWPROC pfnDraw;    /* +0x30 */
    uint8_t                bHidden;    /* +0x38 1: free, or made and not added yet */
} INSTANTEFFECT;

extern INSTANTEFFECT *g_pInstantEffectPool;
extern int            g_nInstantEffectPoolSize;    /* slots in use */
extern int            g_nInstantEffectPoolMaxSize; /* slots there are; grows by 16 */
extern int            g_nInstantEffectPoolIndex;   /* where the search for a free slot begins */

void           INSTANTEFFECT_CheckCapacity(int nCount); /* makes room for nCount more */
INSTANTEFFECT *INSTANTEFFECT_GetSlot(int nIndex);
INSTANTEFFECT *INSTANTEFFECT_GetNewSlot(void);
int            INSTANTEFFECT_AddTail(INSTANTEFFECT *pEffect); /* shows what _Create made */
void           INSTANTEFFECT_Remove(INSTANTEFFECT *pEffect);
void           INSTANTEFFECT_RemoveAll(void);
void           INSTANTEFFECT_Destroy(void);
int            INSTANTEFFECT_IsEmpty(void);
int            INSTANTEFFECT_ProcessAndDraw(void); /* how many there were */
void           INSTANTEFFECT_DrawSprite(INSTANTEFFECT *pEffect);
void           INSTANTEFFECT_DrawAnimation(INSTANTEFFECT *pEffect);
void           INSTANTEFFECT_SetFunc(INSTANTEFFECT *pEffect, INSTANTEFFECT_DRAWPROC pfnDraw);
/* nTime: 10 of it are 15 frames. nScaleStep is not used, see the .c file. */
INSTANTEFFECT *INSTANTEFFECT_Create(int nKind, int nPack, int nEntry, int nPalette, int nScale,
                                    int nScaleStep, int nAngle, int nAngleStep, int bFlipX, int bFlipY,
                                    int nTime, int x, int y);
INSTANTEFFECT *INSTANTEFFECT_AddSprite(int nPack, int nEntry, int nPalette, int x, int y, int nScale,
                                       int nScaleStep, int nAngle, int nAngleStep, int bFlipX, int bFlipY,
                                       int nTime);
/* the animation of a projectile */
INSTANTEFFECT *INSTANTEFFECT_AddTransmit(const struct ACTTRANS *pTrans, int x, int y, int nAngle,
                                         int nAngleStep, int nTime);

#ifdef __cplusplus
}
#endif
#endif
