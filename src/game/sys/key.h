/* KEY, KEYSET, KEYSYSTEM, PLAYKEY: the current key and the key tables.
 *
 * A key code is a phone key ('0'..'9', or the negative KEY_* below), or an
 * Android key code >= 96 (game-pad buttons), or one of the codes 1000.. that
 * axis_input.c produces for sticks and triggers. */
#ifndef INOTIA_GAME_SYS_KEY_H
#define INOTIA_GAME_SYS_KEY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* phone key codes (names invented) */
enum {
    KEY_UP = -1,
    KEY_DOWN = -2,
    KEY_LEFT = -3,
    KEY_RIGHT = -4,
    KEY_FIRE = -5,    /* OK */
    KEY_SOFT1 = -6,
    KEY_SOFT2 = -7,
    KEY_MENU = -10,
    KEY_CANCEL = -11, /* sent after a popup consumed the key */
    KEY_BACK = -16
};

/* KEYSET_nData rows with a known meaning (names invented) */
enum {
    KEYSET_LEFT = 0,
    KEYSET_RIGHT = 1,
    KEYSET_UP = 2,
    KEYSET_DOWN = 3,
    KEYSET_OK = 4,
    KEYSET_SHORTCUT = 5, /* and the next five */
    KEYSET_NEXT_MEMBER = 12, /* of the party */
    KEYSET_PREV_MEMBER = 13,
    KEYSET_NEXT_MAP = 15, /* UIPlay_NextMap: the small map */
    KEYSET_BACK = 19,
    KEYSET_SCROLL_SHORTCUT = 20,
    KEYSET_SHOP = 28,
    KEYSET_MAP_NAME = 29,
    KEYSET_MENU = 32,
    KEYSET_COUNT = 33
};

extern int KEY_nCode;               /* 0x2eb988: the key being handled */
extern unsigned char KEY_bActive;   /* 0x2eb9d8: input is accepted */
extern unsigned char KEY_bPressed;  /* 0x2eb9d9: a key is held */
extern unsigned char KEY_bReleased; /* 0x2ebc06: a key was released */
extern unsigned char PLAYKEY_bPressed; /* 0x2eb9da */
extern int PLAYKEY_nCode;           /* 0x2ebc08 */
extern int KEY_usingInputCategory;  /* 0x2d72e8: 0 keys, 1 touch */
extern int KEYSET_nType;            /* 0x2eb98c */
extern int KEYSET_nData[KEYSET_COUNT][4];
extern uint16_t KEYSET_nImage[13];  /* 0x2ebbec: images of the key names */

void KEY_SetCode(int nCode);
intptr_t KEY_SwaptoAndroid(intptr_t nAndroidCode); /* Android key code -> phone key code */
int64_t KEY_GetHeldDirection(void);
void KEY_ClearHeldDirection(void);
/* Keeps the last held arrow active; returns 0 to drop the event. */
int  KEY_FilterHeldDirection(int *pnType, intptr_t *pnCode);
void KEY_SetActive(void);
void KEY_ResetActive(void);
/* Moves *pnCursor in a nCols x nRows grid; *pbWrapped is set at an edge. */
int  KEY_MoveCursor(int nCode, int nCols, int nRows, int *pnCursor, unsigned char *pbWrapped);
int  KEY_MoveArea(int nIndex, int nSide, int nFromCols, int nUnused, int nCols, int nRows);
void KEY_BlockReleaseEvent(void);
void KEY_ResetReleased(void);

int  KEYSET_HasCodeImpl(int64_t nCode, intptr_t nKey);
int  KEYSET_GetAsciiCode(int nKey, int nColumn);
void KEYSET_Update(int nType);

void KEYSYSTEM_Create(int nKeySetType);

#ifdef __cplusplus
}
#endif
#endif
