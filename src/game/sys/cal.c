/* cal.c - CAL_*: postfix calculator, see cal.h. */
#include "game/sys/cal.h"

#include <stddef.h>
#include <string.h>

int CAL_nStack[CAL_STACK_SIZE]; /* 0x2eab94 */
int CAL_nStackIndex;            /* 0x2eab90 */

/* 0x185054 size 16 */
void CAL_Initialize(void)
{
    CAL_nStackIndex = 0;
}

/* 0x185064 size 44 */
void CAL_Push(int nValue)
{
    if (CAL_nStackIndex < CAL_STACK_SIZE)
        CAL_nStack[CAL_nStackIndex++] = nValue;
}

/* 0x185090 size 48 */
int CAL_Pop(void)
{
    if (CAL_nStackIndex < 1)
        return 0;
    return CAL_nStack[--CAL_nStackIndex];
}

static int CAL_IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

/* 0x1850c0 size 768 */
int CAL_Calculate(const char *szExpr, const int *pnArg, int nArg)
{
    const char *p = szExpr;

    CAL_Initialize();
    if (szExpr == NULL) /* PORT: the original crashes */
        return 0;
    while (*p != '\0') {
        char c = *p++;
        int  nRight;

        switch (c) {
        case ' ':
            break;
        case '+':
            nRight = CAL_Pop();
            CAL_Push(CAL_Pop() + nRight);
            break;
        case '-':
            nRight = CAL_Pop();
            CAL_Push(CAL_Pop() - nRight);
            break;
        case '*':
            nRight = CAL_Pop();
            CAL_Push(CAL_Pop() * nRight);
            break;
        case '/':
            nRight = CAL_Pop();
            if (nRight == 0)
                return 0;
            CAL_Push(CAL_Pop() / nRight);
            break;
        case '%':
            nRight = CAL_Pop();
            if (nRight == 0)
                return 0;
            CAL_Push(CAL_Pop() % nRight);
            break;
        case '^': {
            /* PORT: the original never leaves its loop when the exponent is
             * above 0 (it counts nothing down); no formula uses '^'. */
            int nPower = 1;
            int nBase;

            nRight = CAL_Pop();
            nBase = CAL_Pop();
            while (nRight-- > 0)
                nPower *= nBase;
            CAL_Push(nPower);
            break;
        }
        default:
            if (CAL_IsDigit(c)) {
                int nValue = c - '0';

                while (CAL_IsDigit(*p))
                    nValue = nValue * 10 + (*p++ - '0');
                CAL_Push(nValue);
            } else {
                int nIndex = c - 'a';

                /* PORT: < 0 reads in front of the arguments in the original */
                if (nIndex < 0 || nIndex >= nArg)
                    return 0;
                CAL_Push(pnArg[nIndex]);
            }
            break;
        }
    }
    return CAL_Pop();
}

/* 0x1853c0 size 152: CAL_Calculate has this inlined; nothing else calls it. */
void CAL_GetType(const char *szExpr, int *pnType, int *pnValue)
{
    char c;

    while (*szExpr == ' ')
        szExpr++;
    c = *szExpr++;
    if (c != '\0' && strchr("%*+-/^", c) != NULL) {
        *pnType = c;
    } else if (CAL_IsDigit(c)) {
        *pnValue = c - '0';
        while (CAL_IsDigit(*szExpr))
            *pnValue = *pnValue * 10 + (*szExpr++ - '0');
        *pnType = CAL_NUMBER;
    } else {
        *pnType = CAL_ARGUMENT;
        *pnValue = c - 'a';
    }
}

/* 0x185458 size 72 */
const char *CAL_GetNumber(const char *szExpr, int *pnValue, int nLength)
{
    int i;

    *pnValue = 0;
    for (i = 0; i < nLength; i++) {
        if (CAL_IsDigit(szExpr[i]))
            *pnValue = *pnValue * 10 + (szExpr[i] - '0');
    }
    return nLength < 1 ? szExpr : szExpr + nLength;
}
