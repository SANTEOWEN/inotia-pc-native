/* KEY, KEYSET, KEYSYSTEM: the current key and the key tables. */
#include "game/sys/key.h"

#include <string.h>

#include "game/state/state.h" /* STATE_nState */
#include "game/sys/app.h"     /* APP_IsGooglePlayGamesPC */

#define KEY_HELD_MAX 8

int KEY_nCode;
unsigned char KEY_bActive;
unsigned char KEY_bPressed;
unsigned char KEY_bReleased;
unsigned char PLAYKEY_bPressed;
int PLAYKEY_nCode;
int KEY_usingInputCategory = 1;

int KEYSET_nType;
int KEYSET_nData[KEYSET_COUNT][4];
uint16_t KEYSET_nImage[13];

/* 0x2eb990, 0x2eb998: arrow keys held down, oldest first (names invented) */
static int s_nHeldCount;
static int64_t s_aHeld[KEY_HELD_MAX];

/* 0x1c020c size 48: '5' is OK, except while installing */
void KEY_SetCode(int nCode)
{
    if (nCode == '5' && STATE_nState != STATE_INIT)
        nCode = KEY_FIRE;
    KEY_nCode = nCode;
}

/* 0x1c04f4 size 160. The numbers are android.view.KeyEvent codes. */
intptr_t KEY_SwaptoAndroid(intptr_t nAndroidCode)
{
    switch (nAndroidCode) {
    case 4:   /* BACK */
    case 67:  /* DEL */
    case 84:  /* SEARCH */
    case 111: /* ESCAPE */
        return KEY_BACK;
    case 8:   /* 1 */
    case 145: /* NUMPAD_1 */
        return '1';
    case 9:
    case 146:
        return '2';
    case 10:
    case 147:
        return '3';
    case 12:
    case 149:
        return '5';
    case 14:
    case 151:
        return '7';
    case 15:
    case 152:
        return '8';
    case 16:
    case 153:
        return '9';
    case 19: /* DPAD_UP */
    case 51: /* W */
        return KEY_UP;
    case 20: /* DPAD_DOWN */
    case 47: /* S */
        return KEY_DOWN;
    case 21: /* DPAD_LEFT */
    case 29: /* A */
        return KEY_LEFT;
    case 22: /* DPAD_RIGHT */
    case 32: /* D */
        return KEY_RIGHT;
    case 61: /* TAB */
    case 82: /* MENU */
        return KEY_MENU;
    case 66: /* ENTER */
        return KEY_FIRE;
    default:
        return nAndroidCode;
    }
}

/* 0x1c0594 size 40 */
int64_t KEY_GetHeldDirection(void)
{
    return s_nHeldCount < 1 ? 0 : s_aHeld[s_nHeldCount - 1];
}

/* 0x1c05bc size 12 */
void KEY_ClearHeldDirection(void)
{
    s_nHeldCount = 0;
}

/* True for the Android codes of the arrow keys and W, A, S, D. */
static int KEY_IsAndroidDirection(int64_t nCode)
{
    return (nCode >= 19 && nCode <= 22) || nCode == 29 || nCode == 32 || nCode == 47 || nCode == 51;
}

/* 0x1c05c8 size 488: with a keyboard several arrows can be down. Releasing
 * the newest one re-presses the one below it; releasing an older one is
 * ignored. Only Play Games on PC did this originally. */
int KEY_FilterHeldDirection(int *pnType, intptr_t *pnCode)
{
    int64_t nCode, nNewest;
    int i;

    if (!APP_IsGooglePlayGamesPC() || pnType == NULL || pnCode == NULL)
        return 1;
    nCode = *pnCode;
    if (!KEY_IsAndroidDirection(nCode))
        return 1;

    for (i = 0; i < s_nHeldCount; i++)
        if (s_aHeld[i] == nCode)
            break;

    if (*pnType == 3) { /* release */
        if (s_nHeldCount < 1)
            return 1;
        nNewest = s_aHeld[s_nHeldCount - 1];
        if (i < s_nHeldCount) {
            s_nHeldCount--;
            memmove(&s_aHeld[i], &s_aHeld[i + 1], (size_t)(s_nHeldCount - i) * sizeof s_aHeld[0]);
        }
        if (nNewest != nCode)
            return 0;
        if (s_nHeldCount >= 1) {
            *pnType = 2;
            *pnCode = s_aHeld[s_nHeldCount - 1];
        }
        return 1;
    }
    if (*pnType != 2 || i < s_nHeldCount)
        return 1;
    if (s_nHeldCount >= KEY_HELD_MAX) {
        memmove(&s_aHeld[0], &s_aHeld[1], (KEY_HELD_MAX - 1) * sizeof s_aHeld[0]);
        s_nHeldCount = KEY_HELD_MAX - 1;
    }
    s_aHeld[s_nHeldCount++] = nCode;
    return 1;
}

/* 0x1c07b0 size 56 */
void KEY_SetActive(void)
{
    KEY_bActive = 1;
    KEY_bPressed = 0;
    KEY_bReleased = 0;
    PLAYKEY_bPressed = 0;
}

/* 0x1c07e8 size 52 */
void KEY_ResetActive(void)
{
    KEY_bActive = 0;
    KEY_bPressed = 0;
    KEY_bReleased = 0;
    PLAYKEY_bPressed = 0;
}

/* 0x1c081c size 320 */
int KEY_MoveCursor(int nCode, int nCols, int nRows, int *pnCursor, unsigned char *pbWrapped)
{
    int nCount = nRows * nCols;
    int nCursor = *pnCursor;

    *pbWrapped = 0;
    if (nCursor > nCount || nCursor < 0)
        nCursor = 0;
    if (nCode == 0)
        return 0;

    if (KEYSET_HasCodeImpl(nCode, KEYSET_LEFT)) {
        if (nCursor % nCols == 0)
            *pbWrapped = 1;
        nCursor += nCount - 1;
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT)) {
        if (nCursor % nCols == nCols - 1)
            *pbWrapped = 1;
        nCursor += 1;
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_UP)) {
        if (nCursor / nCols == 0)
            *pbWrapped = 1;
        nCursor += nCount - nCols;
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_DOWN)) {
        if (nCursor / nCols == nRows - 1)
            *pbWrapped = 1;
        nCursor += nCols;
    } else {
        return 0;
    }
    *pnCursor = nCursor % nCount;
    return 1;
}

/* 0x1c095c size 96 */
int KEYSET_HasCodeImpl(int64_t nCode, intptr_t nKey)
{
    const int *pRow = KEYSET_nData[nKey];

    return nCode != 0 &&
           (pRow[0] == nCode || pRow[1] == nCode || pRow[2] == nCode || pRow[3] == nCode);
}

/* 0x1c09bc size 128: the cell of a nCols x nRows grid entered when the cursor
 * leaves cell nIndex of a neighbour with nFromCols columns. nSide: 0 enters
 * at the top row, 1 at the right column, 2 at the bottom row, 3 at the left.
 * Other values of nSide are not passed (the original returns garbage). */
int KEY_MoveArea(int nIndex, int nSide, int nFromCols, int nUnused, int nCols, int nRows)
{
    int nCol = nFromCols != 0 ? nIndex % nFromCols : nIndex;
    int nRow = nFromCols != 0 ? nIndex / nFromCols : 0;

    (void)nUnused;
    if (nCol >= nCols)
        nCol = nCols - 1;
    if (nRow >= nRows)
        nRow = nRows - 1;
    switch (nSide) {
    case 0: return nCol;
    case 1: return nRow * nCols + nCols - 1;
    case 2: return (nRows - 1) * nCols + nCol;
    case 3: return nRow * nCols;
    default: return 0;
    }
}

/* 0x1c0a3c size 20 */
int KEYSET_GetAsciiCode(int nKey, int nColumn)
{
    return KEYSET_nData[nKey][nColumn];
}

/* 0x1c0a50 size 692: type 0 is the game-pad layout, type 1 the number-pad one */
void KEYSET_Update(int nType)
{
    static const int aType0[KEYSET_COUNT][4] = {
        [0] = { -3, 1012, 1007 }, /* left */
        [1] = { -4, 1013, 1008 }, /* right */
        [2] = { -1, 1011, 1006 }, /* up */
        [3] = { -2, 1010, 1005 }, /* down */
        [4] = { -5, 96 }, /* OK */
        [5] = { '1', 102 },
        [6] = { '2', 103 },
        [7] = { '3', 1015 },
        [8] = { '7', 1014 },
        [9] = { '8', 99 },
        [10] = { '9', 100 },
        [11] = { '0' },
        [12] = { 1000 },
        [13] = { 1001 },
        [14] = { 97 },
        [15] = { -7 },
        [16] = { -1 },
        [17] = { -2 },
        [18] = { '0' },
        [19] = { -16, 97 }, /* back */
        [20] = { '#', 1002, 1003 },
        [21] = { -6, 107 },
        [22] = { '*' },
        [23] = { '#' },
        [24] = { 103 },
        [25] = { 102 },
        [26] = { 1015 },
        [27] = { 1014 },
        [28] = { 108 },
        [29] = { 106 },
        [30] = { '1' },
        [31] = { '2' },
        [32] = { -10, 109 }, /* menu */
    };
    static const int aType1[KEYSET_COUNT][4] = {
        [0] = { '4', 29 }, /* left */
        [1] = { '6', 32 }, /* right */
        [2] = { '2', '3' }, /* up */
        [3] = { '8', 47 }, /* down */
        [4] = { '5' }, /* OK */
        [5] = { '1' },
        [6] = { '3' },
        [7] = { '7' },
        [8] = { '9' },
        [9] = { '*' },
        [11] = { '0' },
        [15] = { -7 },
        [16] = { -1 },
        [17] = { -2 },
        [18] = { '0' },
        [19] = { -16, 97 }, /* back */
        [20] = { '#' },
        [21] = { -6 },
        [22] = { '*' },
        [23] = { '#' },
        [30] = { '1' },
        [31] = { '2' },
        [32] = { 0, 109 }, /* menu */
    };
    /* rows both types share; all a type other than 0 and 1 gets */
    static const int aCommon[KEYSET_COUNT][4] = {
        [18] = { '0' }, [19] = { KEY_BACK, 97 }, [22] = { '*' }, [23] = { '#' },
        [30] = { '1' }, [31] = { '2' }, [32] = { 0, 109 },
    };

    KEYSET_nType = nType;
    if (nType == 1) {
        memcpy(KEYSET_nData, aType1, sizeof KEYSET_nData);
        KEYSET_nImage[0] = 0xa6;
        KEYSET_nImage[1] = 0xac;
        KEYSET_nImage[2] = 0xb0;
        KEYSET_nImage[3] = 0xa8;
        KEYSET_nImage[4] = 0xae;
        KEYSET_nImage[5] = 0xb1;
        KEYSET_nImage[11] = 0x267;
    } else if (nType == 0) {
        memcpy(KEYSET_nData, aType0, sizeof KEYSET_nData);
        KEYSET_nImage[0] = 0xa6;
        KEYSET_nImage[1] = 0xa7;
        KEYSET_nImage[2] = 0xa8;
        KEYSET_nImage[3] = 0xac;
        KEYSET_nImage[4] = 0xad;
        KEYSET_nImage[5] = 0xae;
        KEYSET_nImage[6] = 0xa6;
        KEYSET_nImage[10] = 0xf1;
        KEYSET_nImage[11] = 0x267;
        KEYSET_nImage[12] = 0x92;
    } else {
        memcpy(KEYSET_nData, aCommon, sizeof KEYSET_nData);
    }
}

/* 0x1c0d04 size 72 */
void KEYSYSTEM_Create(int nKeySetType)
{
    KEYSET_Update(nKeySetType);
    KEY_SetActive();
}

/* 0x1c0d4c size 20 */
void KEY_BlockReleaseEvent(void)
{
    KEY_nCode = -100;
}

/* 0x1c0d60 size 16 */
void KEY_ResetReleased(void)
{
    KEY_bReleased = 0;
}
