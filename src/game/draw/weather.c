/* weather.c - see weather.h. */
#include "game/draw/weather.h"

#include <stddef.h>

#include "game/core/appinfo.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/sgl/grp.h"
#include "game/state/clet.h"

#define PACK_WEATHER     13 /* names invented */
#define ANIMATION_FIRST  0x24
#define MARGIN_DRAW      100 /* pixels around the screen */
#define MARGIN_MOVE      50  /* pixels beside the map where they turn up again */

WEATHER *WEATHERSYSTEM_pPool;
int      WEATHERSYSTEM_nCount;

/* 0x001c877c size 128 */
void WEATHER_Draw(const WEATHER *pWeather)
{
    if (pWeather != NULL) {
        SNASYS_DrawAnimationAsPaletteID(PACK_WEATHER, pWeather->nAnimation, pWeather->nFrame,
                                        MAP_SCREEN_X(pWeather->nX), MAP_SCREEN_Y(pWeather->nY), 0, -1);
    }
}

/* 0x001c87fc size 32 : nothing calls it, so the animations stand still */
void WEATHER_Process(WEATHER *pWeather)
{
    if (pWeather != NULL) {
        const uint8_t nNext = (uint8_t)(pWeather->nFrame + 1);

        pWeather->nFrame = nNext < pWeather->nFrameCount ? nNext : 0;
    }
}

/* 0x001c881c size 52 */
void WEATHERSYSTEM_Create(void)
{
    WEATHERSYSTEM_pPool = MEM_Malloc(WEATHERSYSTEM_POOL_SIZE * sizeof(WEATHER));
    if (WEATHERSYSTEM_pPool != NULL) {
        WEATHERSYSTEM_nCount = 0;
    }
}

/* 0x001c8850 size 60 */
void WEATHERSYSTEM_Destroy(void)
{
    if (WEATHERSYSTEM_pPool != NULL) {
        MEM_Free(WEATHERSYSTEM_pPool);
        WEATHERSYSTEM_pPool = NULL;
    }
    WEATHERSYSTEM_nCount = 0;
}

/* 0x001c888c size 16 */
void WEATHERSYSTEM_Initialize(void)
{
    WEATHERSYSTEM_nCount = 0;
}

/* 0x001c889c size 148 */
int WEATHERSYSTEM_AddEx(int nID, int x, int y, int nMove)
{
    WEATHER *pWeather;

    if (WEATHERSYSTEM_pPool == NULL || /* PORT: check */
        WEATHERSYSTEM_nCount >= WEATHERSYSTEM_POOL_SIZE || (unsigned)nID >= WEATHERSYSTEM_KINDS) {
        return 0;
    }
    pWeather = &WEATHERSYSTEM_pPool[WEATHERSYSTEM_nCount];
    pWeather->nID = (uint8_t)nID;
    pWeather->nX = (int16_t)x;
    pWeather->nY = (int16_t)y;
    pWeather->nMove = (uint8_t)nMove;
    pWeather->nFrame = 0;
    pWeather->nAnimation = (int16_t)(ANIMATION_FIRST + nID);
    pWeather->nFrameCount = SNASYS_GetFrameSize(PACK_WEATHER, pWeather->nAnimation);
    WEATHERSYSTEM_nCount++;
    return 1;
}

/* 0x001c8930 size 200 : clouds move towards the other side of the map */
int WEATHERSYSTEM_Add(int nID, int x, int y)
{
    int nMove = WEATHER_MOVE_NONE;

    if (nID == 5 || nID == 0) {
        nMove = x < MAP_nW * 16 / 2 ? WEATHER_MOVE_RIGHT : WEATHER_MOVE_LEFT;
    }
    return WEATHERSYSTEM_AddEx(nID, x, y, nMove);
}

/* 0x001c89f8 size 364 */
void WEATHERSYSTEM_Draw(void)
{
    const int nBX = MAP_nDisplayBTX * 16 - MARGIN_DRAW;
    const int nBY = MAP_nDisplayBTY * 16 - MARGIN_DRAW;

    if (!APPINFO_GetWeather()) {
        return;
    }
    for (int i = 0; i < WEATHERSYSTEM_nCount; i++) {
        const WEATHER *pWeather = &WEATHERSYSTEM_pPool[i];

        if (pWeather->nX > nBX && pWeather->nX < nBX + GRP_nDisplayW + 2 * MARGIN_DRAW &&
            pWeather->nY > nBY && pWeather->nY < nBY + GRP_nDisplayH + 2 * MARGIN_DRAW) {
            WEATHER_Draw(pWeather);
        }
    }
}

/* 0x001c8b64 size 176 : one pixel every other frame */
void WEATHERSYSTEM_Process(void)
{
    const int nEnd = MAP_nW * 16 + MARGIN_MOVE;

    if (!APPINFO_GetWeather() || !(g_nGlobalFrame & 1)) {
        return;
    }
    for (int i = 0; i < WEATHERSYSTEM_nCount; i++) {
        WEATHER *pWeather = &WEATHERSYSTEM_pPool[i];

        if (pWeather->nMove == WEATHER_MOVE_RIGHT) {
            pWeather->nX = (int16_t)(pWeather->nX < nEnd ? pWeather->nX + 1 : -MARGIN_MOVE);
        } else if (pWeather->nMove == WEATHER_MOVE_LEFT) {
            pWeather->nX = (int16_t)(pWeather->nX > -MARGIN_MOVE ? pWeather->nX - 1 : nEnd);
        }
    }
}
