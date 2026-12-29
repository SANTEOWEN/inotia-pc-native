/* cal.h - CAL: the calculator behind the formulas in memorytext_e.dat.
 *
 * A formula is postfix: numbers, 'a'.. for the arguments, + - * / %. The tables
 * hold text ids of formulas (nPrice..Expr); EXPRESSBASE holds the global ones. */
#ifndef INOTIA_GAME_SYS_CAL_H
#define INOTIA_GAME_SYS_CAL_H

#include <stdint.h>

#include "game/data/tables.h"
#include "game/sys/memorytext.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAL_STACK_SIZE 64

extern int CAL_nStack[CAL_STACK_SIZE];
extern int CAL_nStackIndex;

void CAL_Initialize(void);
void CAL_Push(int nValue);
int  CAL_Pop(void); /* 0 when empty */
/* 0 on a division by zero or an argument that is not there */
int  CAL_Calculate(const char *szExpr, const int *pnArg, int nArg);
/* PORT: the same without rounding in between: nScale times the exact value, rounded down */
int  CAL_CalculateExact(const char *szExpr, const int *pnArg, int nArg, int nScale);
/* The next token: *pnType is the operator, CAL_NUMBER or CAL_ARGUMENT */
enum { CAL_NUMBER = 0, CAL_ARGUMENT = 1 };
void CAL_GetType(const char *szExpr, int *pnType, int *pnValue);
const char *CAL_GetNumber(const char *szExpr, int *pnValue, int nLength);

/* The two ways the game reaches a formula (names invented; inline in the original) */
static inline int CAL_CalculateText(int nTextID, const int *pnArg, int nArg)
{
    return CAL_Calculate(MEMORYTEXT_GetText_E(nTextID), pnArg, nArg);
}
static inline int CAL_CalculateExpress(int nExpress, const int *pnArg, int nArg)
{
    return CAL_CalculateText(EXPRESSBASE_GET(nExpress)->nExpr, pnArg, nArg);
}

#ifdef __cplusplus
}
#endif
#endif
