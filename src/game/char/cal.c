/* cal.c - CAL_Calculate, the evaluator of the formulas in memorytext_e.
 * Reverse polish: digits are numbers, a letter is a variable, spaces separate,
 * + - * / % ^ work on the top two (- on a single one negates it). */
#include <string.h>

#include "game/char/act.h"

#define CAL_STACK_SIZE 64

static int CAL_nStack[CAL_STACK_SIZE];
static int CAL_nStackIndex;

/* name invented: the original has it inlined */
static void CAL_Push(int n)
{
    if (CAL_nStackIndex < CAL_STACK_SIZE) {
        CAL_nStack[CAL_nStackIndex++] = n;
    }
}

/* name invented */
static int CAL_Pop(void)
{
    return CAL_nStackIndex > 0 ? CAL_nStack[--CAL_nStackIndex] : 0;
}

/* 0x001850c0 size 768 : 0 on a division by zero or an unknown variable. The
 * original never returns from a ^ with a positive exponent; no formula of the
 * game has one. */
int CAL_Calculate(const char *szExpr, const int *aValue, int nCount)
{
    CAL_nStackIndex = 0;
    while (*szExpr != '\0') {
        char c = *szExpr++;
        int a, b;

        switch (c) {
        case ' ':
            break;
        case '+':
            b = CAL_Pop();
            a = CAL_Pop();
            CAL_Push(a + b);
            break;
        case '-':
            b = CAL_Pop();
            a = CAL_Pop();
            CAL_Push(a - b);
            break;
        case '*':
            b = CAL_Pop();
            a = CAL_Pop();
            CAL_Push(a * b);
            break;
        case '/':
        case '%':
            b = CAL_Pop();
            if (b == 0) {
                return 0;
            }
            a = CAL_Pop();
            CAL_Push(c == '/' ? a / b : a % b);
            break;
        case '^':
            b = CAL_Pop();
            a = CAL_Pop();
            {
                int nPower = 1;

                while (b-- > 0) {
                    nPower *= a;
                }
                CAL_Push(nPower);
            }
            break;
        default:
            if (c >= '0' && c <= '9') {
                int n = c - '0';

                while (*szExpr >= '0' && *szExpr <= '9') {
                    n = n * 10 + (*szExpr++ - '0');
                }
                CAL_Push(n);
            } else {
                if (c < 'a' || c - 'a' >= nCount) {
                    return 0;
                }
                CAL_Push(aValue[c - 'a']);
            }
            break;
        }
    }
    return CAL_Pop();
}
