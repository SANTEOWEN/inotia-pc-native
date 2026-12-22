/* effect.h - EFFECT_*, EFFECTPOOL_*, EFFECTLIST_*, EFFECTDAMAGE_*,
 * EFFECTDROPITEM_*, EFFECTSYSTEM_*: animations that play once on the map,
 * damage numbers and items falling to the ground. Positions are map pixels. */
#ifndef INOTIA_GAME_DRAW_EFFECT_H
#define INOTIA_GAME_DRAW_EFFECT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EFFECTPOOL_SIZE         200
#define EFFECTSYSTEM_DAMAGE_MAX 32
#define EFFECTSYSTEM_DROP_MAX   32

/* EFFECTINFOBASE_Record.nLayer and the nLayer parameters */
#define EFFECT_LAYER_TOP    0
#define EFFECT_LAYER_GROUND 3

/* 0x18 bytes */
typedef struct EFFECT {
    int16_t        nPack;       /* +0 SNASYS pack */
    int16_t        nEffectID;   /* +2 EFFECTINFOBASE id (names the palette), -1 none */
    int16_t        nAnimation;  /* +4 */
    int8_t         nFrame;      /* +6 */
    int8_t         nFrameCount; /* +7 */
    int16_t        nX;          /* +8 */
    int16_t        nY;          /* +0xa */
    uint8_t        nFlags;      /* +0xc bit 0: mirrored */
    struct EFFECT *pNext;       /* +0x10 */
} EFFECT;

/* EFFECTDAMAGE.nType, nType of EFFECTSYSTEM_AddDamage. All but the last show
 * the number; they differ in animation and palette. */
enum {
    EFFECTDAMAGE_FREE = 0,
    EFFECTDAMAGE_NUMBER_1,
    EFFECTDAMAGE_NUMBER_2,
    EFFECTDAMAGE_NUMBER_3,
    EFFECTDAMAGE_NUMBER_4,
    EFFECTDAMAGE_WORD /* the eleventh picture of the digit costume */
};

/* One digit, 0x14 bytes */
typedef struct EFFECTDAMAGE {
    int8_t  nType;       /* +0 */
    int8_t  nHold;       /* +1 frames to wait at frame 4, so that all digits end together */
    int8_t  nFrame;      /* +2 negative: starts later */
    int8_t  nFrameCount; /* +3 */
    int32_t nDigit;      /* +4 */
    int16_t nX;          /* +8 */
    int16_t nY;          /* +0xa */
    int16_t nAnimation;  /* +0xc in pack 9, as palette and sprite */
    int16_t nPalette;    /* +0xe */
    int16_t nSprite;     /* +0x10 */
} EFFECTDAMAGE;

typedef void (*EFFECTDROPITEM_CALLBACK)(void *pItem, int nA, int nB);

/* 0x20 bytes */
typedef struct EFFECTDROPITEM {
    int8_t                  nType;       /* +0 0 = free */
    int8_t                  nFrame;      /* +1 */
    int8_t                  nFrameCount; /* +2 */
    int16_t                 nAnimation;  /* +4 */
    int16_t                 nSprite;     /* +6 in pack 1 */
    void                   *pItem;       /* +8 */
    int16_t                 nX;          /* +0x10 */
    int16_t                 nY;          /* +0x12 */
    EFFECTDROPITEM_CALLBACK pCallback;   /* +0x18 when it has landed */
} EFFECTDROPITEM;

extern EFFECT         *EFFECTPOOL_pPool;
extern EFFECT         *EFFECTPOOL_pListPool; /* free effects */
extern EFFECTDAMAGE   *EFFECTSYSTEM_pDamage;
extern uint8_t         EFFECTSYSTEM_bDamageOn;
extern EFFECT         *EFFECTSYSTEM_pGroundList;
extern EFFECT         *EFFECTSYSTEM_pTopList;
extern uint8_t         EFFECTSYSTEM_bDropItemOn;
extern EFFECTDROPITEM *EFFECTSYSTEM_pDropItem;

void    EFFECT_Draw(const EFFECT *pEffect);
void    EFFECT_Initialize(EFFECT *pEffect);

void    EFFECTLIST_AddHead(EFFECT **ppList, EFFECT *pEffect);
EFFECT *EFFECTLIST_PopHead(EFFECT **ppList);
EFFECT *EFFECTLIST_RemoveNode(EFFECT **ppList, EFFECT *pPrev, EFFECT *pEffect);

void    EFFECTPOOL_Free(EFFECT *pEffect);
void    EFFECTPOOL_Initialize(void);
void    EFFECTPOOL_Create(void);
void    EFFECTPOOL_Destroy(void);
EFFECT *EFFECTPOOL_Allocate(void);
void    EFFECTPOOL_FreeList(EFFECT *pList);

void    EFFECTDAMAGE_Initialize(EFFECTDAMAGE *pDamage);
void    EFFECTDAMAGE_Process(EFFECTDAMAGE *pDamage);
void    EFFECTDAMAGE_Draw(const EFFECTDAMAGE *pDamage);

void    EFFECTDROPITEM_Initialize(EFFECTDROPITEM *pDrop);
void    EFFECTDROPITEM_Process(EFFECTDROPITEM *pDrop);
void    EFFECTDROPITEM_Draw(const EFFECTDROPITEM *pDrop);

void          EFFECTSYSTEM_InitializeDamage(void);
void          EFFECTSYSTEM_CreateDamage(void);
void          EFFECTSYSTEM_DestroyDamage(void);
EFFECTDAMAGE *EFFECTSYSTEM_AllocateDamage(void);
int           EFFECTSYSTEM_AddDamage(int nType, int nValue, int16_t x, int16_t y);
void          EFFECTSYSTEM_ProcessDamage(void);
void          EFFECTSYSTEM_DrawDamage(void);

void EFFECTSYSTEM_initialize(void); /* (sic) */
void EFFECTSYSTEM_Create(void);
void EFFECTSYSTEM_Destroy(void);
/* nDirection is added to the animation of the effect's record. */
int  EFFECTSYSTEM_AddEffectEx(int nEffectID, int16_t x, int16_t y, int nDirection, int bMirror);
/* An animation of pack 7. */
int  EFFECTSYSTEM_AddEffect(int nAnimation, int16_t x, int16_t y, int nLayer, int bMirror);
EFFECT *EFFECTSYSTEM_AddEffectWithGroup(int nPack, int nAnimation, int16_t x, int16_t y,
                                        int nLayer, int bMirror);
int  EFFECTSYSTEM_AddEffectWithEffectID(int nEffectID, int16_t x, int16_t y, int nLayer,
                                        int bMirror);
void EFFECTSYSTEM_ProcessList(void);
void EFFECTSYSTEM_RemoveAll(void);
void EFFECTSYSTEM_DrawList(const EFFECT *pList);
void EFFECTSYSTEM_Process(void);
void EFFECTSYSTEM_DrawGround(void);
void EFFECTSYSTEM_DrawTop(void);
void EFFECTSYSTEM_DrawSunRay(int nFrame);

void            EFFECTSYSTEM_InitializeDropItem(void);
void            EFFECTSYSTEM_CreateDropItem(void);
void            EFFECTSYSTEM_DestroyDropItem(void);
EFFECTDROPITEM *EFFECTSYSTEM_AllocateDropItem(void);
int             EFFECTSYSTEM_AddDropItem(void *pItem, int16_t x, int16_t y,
                                         EFFECTDROPITEM_CALLBACK pCallback);
void            EFFECTSYSTEM_ProcessDropItem(void);
void            EFFECTSYSTEM_DrawDropItem(void);

#ifdef __cplusplus
}
#endif
#endif
