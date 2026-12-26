/* MATH: integer trigonometry, small helpers and the game's random numbers. */
#ifndef INOTIA_GAME_SYS_MATH_H
#define INOTIA_GAME_SYS_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int  MATH_Sin100(int nDegree); /* sin * 100 */
int  MATH_Cos100(int nDegree); /* cos * 100 */
int  MATH_Max(int a, int b);
int  MATH_Min(int a, int b);
int  MATH_Abs(int n);
int  MATH_Sign(int n);
int  MATH_GetDistance(int x1, int y1, int x2, int y2);
void MATH_SetRandom(int64_t nSeed);
int64_t MATH_GetRandomSeed(void); /* PORT: for MATH_SetRandom, to go on from here later */
int  MATH_GetRandomAsLinear(void);    /* 0..32767 */
int  MATH_GetRandom(int nMin, int nMax); /* both ends included */

#ifdef __cplusplus
}
#endif
#endif
