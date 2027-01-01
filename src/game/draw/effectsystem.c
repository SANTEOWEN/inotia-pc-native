/* effectsystem.c - EFFECTSYSTEM_*: everything effect.c draws, together; see
 * effect.h. */
#include "game/draw/effect.h"

#include <stddef.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/draw/snasys_draw.h"
#include "game/sgl/grp.h"

#define DAMAGE_PACK           9
#define DAMAGE_ANI_NUMBER_1   0x1d /* three variants */
#define DAMAGE_ANI_NUMBER_2   0x20
#define DAMAGE_ANI_NUMBER_3   0x22
#define DAMAGE_ANI_NUMBER_4   0x23
#define DAMAGE_ANI_WORD       0x24
#define DAMAGE_PALETTE_A      0x26
#define DAMAGE_PALETTE_B      0x27
#define DAMAGE_PICTURE_WORD   10
#define DAMAGE_DIGIT_WIDTH    8

#define EFFECTINFO_FLAG_SCREEN 0x20 /* nFlags: played at the middle of the screen */

EFFECTDAMAGE   *EFFECTSYSTEM_pDamage;     /* 0x2eb1c8 */
uint8_t         EFFECTSYSTEM_bDamageOn;   /* 0x2eb1d0 */
EFFECT         *EFFECTSYSTEM_pGroundList; /* 0x2eb1d8 */
EFFECT         *EFFECTSYSTEM_pTopList;    /* 0x2eb1e0 */
uint8_t         EFFECTSYSTEM_bDropItemOn; /* 0x2eb1e8 */
EFFECTDROPITEM *EFFECTSYSTEM_pDropItem;   /* 0x2eb1f0 */

/* ---- damage numbers ------------------------------------------------------ */

/* 0x001a9124 size 64 */
void EFFECTSYSTEM_InitializeDamage(void)
{
    int i;

    EFFECTSYSTEM_bDamageOn = 0;
    if (EFFECTSYSTEM_pDamage == NULL)
        return;
    for (i = 0; i < EFFECTSYSTEM_DAMAGE_MAX; i++)
        EFFECTDAMAGE_Initialize(&EFFECTSYSTEM_pDamage[i]);
}

/* 0x001a9164 size 88 */
void EFFECTSYSTEM_CreateDamage(void)
{
    EFFECTSYSTEM_pDamage =
        (EFFECTDAMAGE *)MEM_Malloc(EFFECTSYSTEM_DAMAGE_MAX * sizeof(EFFECTDAMAGE));
    if (EFFECTSYSTEM_pDamage != NULL)
        EFFECTSYSTEM_InitializeDamage();
}

/* 0x001a91bc size 60 */
void EFFECTSYSTEM_DestroyDamage(void)
{
    EFFECTSYSTEM_bDamageOn = 0;
    if (EFFECTSYSTEM_pDamage != NULL) {
        MEM_Free(EFFECTSYSTEM_pDamage);
        EFFECTSYSTEM_pDamage = NULL;
    }
}

/* 0x001a91f8 size 100
 * A free digit, else the one that has played longest, else NULL. */
EFFECTDAMAGE *EFFECTSYSTEM_AllocateDamage(void)
{
    int nOldest = -1;
    int nMaxFrame = 0;
    int i;

    for (i = 0; i < EFFECTSYSTEM_DAMAGE_MAX; i++) {
        const EFFECTDAMAGE *pDamage = &EFFECTSYSTEM_pDamage[i];

        if (pDamage->nType == EFFECTDAMAGE_FREE)
            return &EFFECTSYSTEM_pDamage[i];
        if (pDamage->nFrame > nMaxFrame) {
            nMaxFrame = pDamage->nFrame;
            nOldest = i;
        }
    }
    if (nOldest < 0)
        return NULL;
    EFFECTDAMAGE_Initialize(&EFFECTSYSTEM_pDamage[nOldest]);
    return &EFFECTSYSTEM_pDamage[nOldest];
}

/* 0x001a925c size 696
 * Shows nValue centred on (x, y), its digits starting one after the other. */
int EFFECTSYSTEM_AddDamage(int nType, int nValue, int16_t x, int16_t y)
{
    int nCostume = SNASYS_GetOffset(DAMAGE_PACK, SNASYS_TYPE_COSTUME);
    EFFECTDAMAGE *pDamage;
    char szValue[16];
    int nAnimation;
    int nPalette;
    int nFrameCount;
    int nLength;
    int i;

    switch (nType) {
    case EFFECTDAMAGE_NUMBER_1:
        nAnimation = DAMAGE_ANI_NUMBER_1 + MATH_GetRandom(0, 2);
        nPalette = DAMAGE_PALETTE_A;
        break;
    case EFFECTDAMAGE_NUMBER_2:
        nAnimation = DAMAGE_ANI_NUMBER_2;
        nPalette = DAMAGE_PALETTE_A;
        break;
    case EFFECTDAMAGE_NUMBER_3:
        nAnimation = DAMAGE_ANI_NUMBER_3;
        nPalette = DAMAGE_PALETTE_B;
        break;
    case EFFECTDAMAGE_NUMBER_4:
        nAnimation = DAMAGE_ANI_NUMBER_4;
        nPalette = DAMAGE_PALETTE_B;
        break;
    case EFFECTDAMAGE_WORD:
        pDamage = EFFECTSYSTEM_AllocateDamage();
        if (pDamage == NULL)
            return 0;
        pDamage->nFrameCount = (int8_t)SNASYS_GetFrameSize(DAMAGE_PACK, DAMAGE_ANI_WORD);
        pDamage->nType = EFFECTDAMAGE_WORD;
        pDamage->nX = x;
        pDamage->nY = y;
        pDamage->nAnimation = DAMAGE_ANI_WORD;
        pDamage->nPalette = DAMAGE_PALETTE_A;
        pDamage->nSprite = (int16_t)SNASYS_GetSpriteIDFromCostume(DAMAGE_PACK, nCostume,
                                                                  DAMAGE_PICTURE_WORD, 0);
        pDamage->nHold = 0;
        EFFECTSYSTEM_bDamageOn = 1;
        return 1;
    default:
        EFFECTSYSTEM_bDamageOn = 1;
        return 1;
    }

    UTIL_Itoa(nValue, szValue);
    nLength = (int)strlen(szValue);
    nFrameCount = SNASYS_GetFrameSize(DAMAGE_PACK, nAnimation);
    for (i = 0; i < nLength; i++) {
        int nDigit = szValue[i] - '0';

        pDamage = EFFECTSYSTEM_AllocateDamage();
        if (pDamage == NULL)
            return 0;
        pDamage->nType = (int8_t)nType;
        pDamage->nFrameCount = (int8_t)nFrameCount;
        pDamage->nX = (int16_t)(x - nLength * (DAMAGE_DIGIT_WIDTH / 2) + i * DAMAGE_DIGIT_WIDTH);
        pDamage->nY = (int16_t)(y + (i & 1) * 2);
        pDamage->nFrame = (int8_t)-i;
        pDamage->nHold = (int8_t)(nLength - 1 - i);
        pDamage->nAnimation = (int16_t)nAnimation;
        pDamage->nPalette = (int16_t)nPalette;
        pDamage->nDigit = nDigit;
        pDamage->nSprite = (int16_t)SNASYS_GetSpriteIDFromCostume(DAMAGE_PACK, nCostume, nDigit, 0);
    }
    EFFECTSYSTEM_bDamageOn = 1;
    return 1;
}

/* 0x001a9514 size 144 */
void EFFECTSYSTEM_ProcessDamage(void)
{
    int i;

    if (!EFFECTSYSTEM_bDamageOn)
        return;
    EFFECTSYSTEM_bDamageOn = 0;
    for (i = 0; i < EFFECTSYSTEM_DAMAGE_MAX; i++) {
        EFFECTDAMAGE *pDamage = &EFFECTSYSTEM_pDamage[i];

        if (pDamage->nType == EFFECTDAMAGE_FREE)
            continue;
        EFFECTDAMAGE_Process(pDamage);
        if (pDamage->nFrame < pDamage->nFrameCount)
            EFFECTSYSTEM_bDamageOn = 1;
        else
            EFFECTDAMAGE_Initialize(pDamage);
    }
}

/* 0x001a95a4 size 244 */
void EFFECTSYSTEM_DrawDamage(void)
{
    int i;

    if (!EFFECTSYSTEM_bDamageOn)
        return;
    for (i = 0; i < EFFECTSYSTEM_DAMAGE_MAX; i++) {
        if (EFFECTSYSTEM_pDamage[i].nType != EFFECTDAMAGE_FREE)
            EFFECTDAMAGE_Draw(&EFFECTSYSTEM_pDamage[i]);
    }
}

/* ---- effects ------------------------------------------------------------- */

/* 0x001a9698 size 172 */
void EFFECTSYSTEM_initialize(void)
{
    EFFECTSYSTEM_pGroundList = NULL;
    EFFECTSYSTEM_pTopList = NULL;
    EFFECTPOOL_Initialize();
    EFFECTSYSTEM_InitializeDamage();
}

/* 0x001a9744 size 284 */
void EFFECTSYSTEM_Create(void)
{
    EFFECTPOOL_Create();
    EFFECTSYSTEM_CreateDamage();
    EFFECTSYSTEM_CreateDropItem();
}

/* 0x001a9860 size 132 */
void EFFECTSYSTEM_Destroy(void)
{
    EFFECTSYSTEM_DestroyDamage();
    EFFECTSYSTEM_DestroyDropItem();
    EFFECTPOOL_Destroy();
}

/* Shared body of the four Add functions (inlined in each): an effect that is
 * on no list yet, or NULL when the animation is empty or the pool is. */
static EFFECT *effectsystem_New(int nPack, int nAnimation, int nPlay, int16_t x, int16_t y,
                                int bMirror)
{
    int nFrameCount = SNASYS_GetFrameSize(nPack, nAnimation);
    EFFECT *pEffect;

    if (nFrameCount < 1)
        return NULL;
    pEffect = EFFECTPOOL_Allocate();
    if (pEffect == NULL)
        return NULL;
    pEffect->nPack = (int16_t)nPack;
    pEffect->nAnimation = (int16_t)nPlay;
    pEffect->nFrameCount = (int8_t)nFrameCount;
    pEffect->nX = x;
    pEffect->nY = y;
    if (bMirror)
        pEffect->nFlags |= 1;
    return pEffect;
}

/* Puts pEffect on the list of nLayer; an unknown layer frees it (returns 0). */
static int effectsystem_Show(EFFECT *pEffect, int nLayer)
{
    if (nLayer == EFFECT_LAYER_TOP) {
        EFFECTLIST_AddHead(&EFFECTSYSTEM_pTopList, pEffect);
    } else if (nLayer == EFFECT_LAYER_GROUND) {
        EFFECTLIST_AddHead(&EFFECTSYSTEM_pGroundList, pEffect);
    } else {
        EFFECTPOOL_Free(pEffect);
        return 0;
    }
    return 1;
}

/* 0x001a98e4 size 504 */
int EFFECTSYSTEM_AddEffectEx(int nEffectID, int16_t x, int16_t y, int nDirection, int bMirror)
{
    const EFFECTINFOBASE_Record *pInfo;
    EFFECT *pEffect;
    int nAnimation;

    if (nEffectID < 0 || nEffectID >= EFFECTINFOBASE_nRecordCount)
        return 0;
    pInfo = EFFECTINFOBASE_GET(nEffectID);
    nAnimation = pInfo->nAnimation;
    /* these look the same from every side */
    if (nAnimation == 0x71d || nAnimation == 0x77d || nAnimation == 0x77e)
        nDirection = 0;
    if (pInfo->nFlags & EFFECTINFO_FLAG_SCREEN) {
        x = (int16_t)(MAP_nDisplayBTX * 16 + (GRP_nScreenWidth >> 1) - MAP_nDisplayBX);
        y = (int16_t)(MAP_nDisplayBTY * 16 + (GRP_nScreenHeight >> 1) - MAP_nDisplayBY);
    }
    /* the length is that of the record's own animation */
    pEffect = effectsystem_New(pInfo->nSprite, nAnimation, nAnimation + nDirection, x, y, bMirror);
    if (pEffect == NULL)
        return 0;
    pEffect->nEffectID = (int16_t)nEffectID;
    return effectsystem_Show(pEffect, pInfo->nLayer == EFFECT_LAYER_GROUND ? EFFECT_LAYER_GROUND
                                                                          : EFFECT_LAYER_TOP);
}

/* 0x001a9adc size 224 */
int EFFECTSYSTEM_AddEffect(int nAnimation, int16_t x, int16_t y, int nLayer, int bMirror)
{
    return EFFECTSYSTEM_AddEffectWithGroup(7, nAnimation, x, y, nLayer, bMirror) != NULL;
}

/* 0x001a9bbc size 224 */
EFFECT *EFFECTSYSTEM_AddEffectWithGroup(int nPack, int nAnimation, int16_t x, int16_t y,
                                        int nLayer, int bMirror)
{
    EFFECT *pEffect = effectsystem_New(nPack, nAnimation, nAnimation, x, y, bMirror);

    if (pEffect == NULL || !effectsystem_Show(pEffect, nLayer))
        return NULL;
    return pEffect;
}

/* 0x001a9c9c size 308 */
int EFFECTSYSTEM_AddEffectWithEffectID(int nEffectID, int16_t x, int16_t y, int nLayer,
                                       int bMirror)
{
    const EFFECTINFOBASE_Record *pInfo = EFFECTINFOBASE_GET(nEffectID);
    EFFECT *pEffect = EFFECTSYSTEM_AddEffectWithGroup(pInfo->nSprite, pInfo->nAnimation, x, y,
                                                      nLayer, bMirror);

    if (pEffect == NULL)
        return 0;
    pEffect->nEffectID = (int16_t)nEffectID;
    return 1;
}

/* One frame of a list (inlined twice in EFFECTSYSTEM_ProcessList). */
static void effectsystem_ProcessOne(EFFECT **ppList)
{
    EFFECT *pPrev = NULL;
    EFFECT *pEffect = *ppList;

    while (pEffect != NULL) {
        pEffect->nFrame++;
        if (pEffect->nFrame >= pEffect->nFrameCount) {
            pEffect = EFFECTLIST_RemoveNode(ppList, pPrev, pEffect);
        } else {
            pPrev = pEffect;
            pEffect = pEffect->pNext;
        }
    }
}

/* 0x001a9dd0 size 244 */
void EFFECTSYSTEM_ProcessList(void)
{
    effectsystem_ProcessOne(&EFFECTSYSTEM_pGroundList);
    effectsystem_ProcessOne(&EFFECTSYSTEM_pTopList);
}

/* 0x001a9ec4 size 104 */
void EFFECTSYSTEM_RemoveAll(void)
{
    EFFECTPOOL_FreeList(EFFECTSYSTEM_pGroundList);
    EFFECTSYSTEM_pGroundList = NULL;
    EFFECTPOOL_FreeList(EFFECTSYSTEM_pTopList);
    EFFECTSYSTEM_pTopList = NULL;
}

/* 0x001a9f2c size 48 */
void EFFECTSYSTEM_DrawList(const EFFECT *pList)
{
    for (; pList != NULL; pList = pList->pNext)
        EFFECT_Draw(pList);
}

/* 0x001a9f5c size 672 */
void EFFECTSYSTEM_Process(void)
{
    EFFECTSYSTEM_ProcessList();
    EFFECTSYSTEM_ProcessDamage();
    EFFECTSYSTEM_ProcessDropItem();
}

/* 0x001aa1fc size 56 */
void EFFECTSYSTEM_DrawGround(void)
{
    EFFECTSYSTEM_DrawList(EFFECTSYSTEM_pGroundList);
}

/* 0x001aa234 size 104 */
void EFFECTSYSTEM_DrawTop(void)
{
    EFFECTSYSTEM_DrawList(EFFECTSYSTEM_pTopList);
    EFFECTSYSTEM_DrawDamage();
    EFFECTSYSTEM_DrawDropItem();
}

/* 0x001aa29c size 108
 * A flash of colour 0 over the whole display in frames 8 to 12. */
void EFFECTSYSTEM_DrawSunRay(int nFrame)
{
    static const int aAlpha[5] = { 25, 25, 50, 75, 50 }; /* 0xb3a4c */

    if (nFrame < 8 || nFrame > 12)
        return;
    GRP_AddAlpha(aAlpha[nFrame - 8]);
    GRP_nColor = (uint64_t)(int64_t)COLOR_nValue[0];
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
}

/* ---- falling items ------------------------------------------------------- */

/* 0x001aa414 size 88 */
void EFFECTSYSTEM_InitializeDropItem(void)
{
    int i;

    EFFECTSYSTEM_bDropItemOn = 0;
    if (EFFECTSYSTEM_pDropItem == NULL)
        return;
    for (i = 0; i < EFFECTSYSTEM_DROP_MAX; i++)
        EFFECTDROPITEM_Initialize(&EFFECTSYSTEM_pDropItem[i]);
}

/* 0x001aa46c size 112 */
void EFFECTSYSTEM_CreateDropItem(void)
{
    EFFECTSYSTEM_pDropItem =
        (EFFECTDROPITEM *)MEM_Malloc(EFFECTSYSTEM_DROP_MAX * sizeof(EFFECTDROPITEM));
    if (EFFECTSYSTEM_pDropItem != NULL)
        EFFECTSYSTEM_InitializeDropItem();
}

/* 0x001aa4dc size 60 */
void EFFECTSYSTEM_DestroyDropItem(void)
{
    EFFECTSYSTEM_bDropItemOn = 0;
    if (EFFECTSYSTEM_pDropItem != NULL) {
        MEM_Free(EFFECTSYSTEM_pDropItem);
        EFFECTSYSTEM_pDropItem = NULL;
    }
}

/* 0x001aa518 size 120
 * A free entry, else the one that has fallen longest, else NULL. */
EFFECTDROPITEM *EFFECTSYSTEM_AllocateDropItem(void)
{
    int nOldest = -1;
    int nMaxFrame = 0;
    int i;

    for (i = 0; i < EFFECTSYSTEM_DROP_MAX; i++) {
        const EFFECTDROPITEM *pDrop = &EFFECTSYSTEM_pDropItem[i];

        if (pDrop->nType == 0)
            return &EFFECTSYSTEM_pDropItem[i];
        if (pDrop->nFrame > nMaxFrame) {
            nMaxFrame = pDrop->nFrame;
            nOldest = i;
        }
    }
    if (nOldest < 0)
        return NULL;
    EFFECTDROPITEM_Initialize(&EFFECTSYSTEM_pDropItem[nOldest]);
    return &EFFECTSYSTEM_pDropItem[nOldest];
}

/* 0x001aa590 size 328
 * QUIRK: the type stays 0, which means free, so the item is never drawn, never
 * lands and its callback never runs. Only MAPITEMSYSTEM_DropItem calls this,
 * and nothing calls that. */
int EFFECTSYSTEM_AddDropItem(void *pItem, int16_t x, int16_t y, EFFECTDROPITEM_CALLBACK pCallback)
{
    EFFECTDROPITEM *pDrop = EFFECTSYSTEM_AllocateDropItem();
    uint16_t nInfo;
    int nAnimation;

    if (pDrop == NULL)
        return 0;
    nAnimation = MATH_GetRandom(1, 6);
    memcpy(&nInfo, (const uint8_t *)pItem + 8, sizeof nInfo); /* bits 6-15: ITEMDATABASE id */
    pDrop->nType = 0;
    /* QUIRK: the length comes from pack 9, the animation is drawn from pack 0 */
    pDrop->nFrameCount = (int8_t)SNASYS_GetFrameSize(9, nAnimation);
    pDrop->nAnimation = (int16_t)nAnimation;
    pDrop->nSprite = (int16_t)ITEMDATABASE_GET(UTIL_GetBitValue(nInfo, 15, 6) | (nInfo & 3) << 10)->nDropSprite;
    pDrop->nX = x;
    pDrop->nY = y;
    pDrop->pItem = pItem;
    pDrop->pCallback = pCallback;
    EFFECTSYSTEM_bDropItemOn = 1;
    return 1;
}

/* 0x001aa6d8 size 296 */
void EFFECTSYSTEM_ProcessDropItem(void)
{
    int i;

    if (!EFFECTSYSTEM_bDropItemOn)
        return;
    /* QUIRK: clears the flag of the damage numbers instead of its own, so
     * dropping an item would cut the numbers short. */
    EFFECTSYSTEM_bDamageOn = 0;
    for (i = 0; i < EFFECTSYSTEM_DROP_MAX; i++) {
        EFFECTDROPITEM *pDrop = &EFFECTSYSTEM_pDropItem[i];

        if (pDrop->nType == 0)
            continue;
        EFFECTDROPITEM_Process(pDrop);
        if (pDrop->nFrame < pDrop->nFrameCount) {
            EFFECTSYSTEM_bDropItemOn = 1;
        } else {
            /* the arguments come from two tables, by type, that are all 0 */
            if (pDrop->pCallback != NULL)
                pDrop->pCallback(pDrop->pItem, 0, 0);
            EFFECTDROPITEM_Initialize(pDrop);
        }
    }
}

/* 0x001aa800 size 284 */
void EFFECTSYSTEM_DrawDropItem(void)
{
    int i;

    if (!EFFECTSYSTEM_bDropItemOn)
        return;
    for (i = 0; i < EFFECTSYSTEM_DROP_MAX; i++) {
        if (EFFECTSYSTEM_pDropItem[i].nType != 0)
            EFFECTDROPITEM_Draw(&EFFECTSYSTEM_pDropItem[i]);
    }
}
