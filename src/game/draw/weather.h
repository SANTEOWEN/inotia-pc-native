/* weather.h - WEATHER, WEATHERSYSTEM: clouds, fog and rays of light over a
 * map. They come from the map file; the option "weather" shows them. */
#ifndef INOTIA_GAME_DRAW_WEATHER_H
#define INOTIA_GAME_DRAW_WEATHER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WEATHERSYSTEM_POOL_SIZE 32
#define WEATHERSYSTEM_KINDS     6

/* WEATHER.nMove (names invented) */
enum { WEATHER_MOVE_NONE = 0, WEATHER_MOVE_LEFT = 1, WEATHER_MOVE_RIGHT = 2 };

/* 0xc bytes */
typedef struct WEATHER {
    uint8_t nID;         /* +0 0 .. WEATHERSYSTEM_KINDS - 1; 0 and 5 move */
    int16_t nX;          /* +2 map pixels */
    int16_t nY;          /* +4 */
    uint8_t nMove;       /* +6 WEATHER_MOVE_* */
    uint8_t nFrame;      /* +7 */
    uint8_t nFrameCount; /* +8 */
    int16_t nAnimation;  /* +0xa */
} WEATHER;

extern WEATHER *WEATHERSYSTEM_pPool;
extern int      WEATHERSYSTEM_nCount;

void WEATHER_Draw(const WEATHER *pWeather);
void WEATHER_Process(WEATHER *pWeather);

void WEATHERSYSTEM_Create(void);
void WEATHERSYSTEM_Destroy(void);
void WEATHERSYSTEM_Initialize(void);
int  WEATHERSYSTEM_Add(int nID, int x, int y); /* map pixels */
int  WEATHERSYSTEM_AddEx(int nID, int x, int y, int nMove);
void WEATHERSYSTEM_Draw(void);
void WEATHERSYSTEM_Process(void);

#ifdef __cplusplus
}
#endif
#endif
