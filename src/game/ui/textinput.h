/* textinput.h - TEXTINPUT_* (an edit field) and TEXTINPUTSYSTEM_* (the pool of
 * fields, the one with the focus, and the input method that feeds it).
 *
 * Number fields work on their own. Text fields edit through the CS_uic text
 * component, which on Android (and here) accepts nothing: names are typed with
 * the platform's own dialog and handed over with TEXTINPUTSYSTEM_SetText. */
#ifndef INOTIA_GAME_UI_TEXTINPUT_H
#define INOTIA_GAME_UI_TEXTINPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TEXTINPUT_TEXT_SIZE 0x100
#define TEXTINPUT_COUNT     10

enum { /* TEXTINPUT.nFlags */
    TEXTINPUT_FLAG_USED      = 1,
    TEXTINPUT_FLAG_VISIBLE   = 2,
    TEXTINPUT_FLAG_MULTILINE = 4
};

enum { /* TEXTINPUT.nMode */
    TEXTINPUT_MODE_NUMBER = 0,
    TEXTINPUT_MODE_TEXT   = 1
};

enum { /* key codes with a meaning here */
    TEXTINPUT_KEY_LEFT   = -3,
    TEXTINPUT_KEY_RIGHT  = -4,
    TEXTINPUT_KEY_OK     = -5,
    TEXTINPUT_KEY_MODE   = -7,  /* next input method */
    TEXTINPUT_KEY_CLEAR  = -15,
    TEXTINPUT_KEY_DELETE = -16,
    TEXTINPUT_KEY_COMMIT = -99  /* ends the character being composed */
};

typedef void (*TEXTINPUT_DRAWBACKPROC)(int x, int y, int w, int h, int bFocus);

typedef struct TEXTINPUT {  /* 0x138 bytes in the original */
    uint8_t  bAlwaysEdit;   /* 0x00 takes keys without switching to edit mode */
    int16_t  nX;            /* 0x02 */
    int16_t  nY;            /* 0x04 */
    int16_t  nOffsetX;      /* 0x06 pixels scrolled out at the left */
    int16_t  nOffsetY;      /* 0x08 */
    int16_t  nW;            /* 0x0a */
    int16_t  nH;            /* 0x0c */
    int      nCursor;       /* 0x10 byte offset in szText */
    uint8_t  nFlags;        /* 0x14 TEXTINPUT_FLAG_* */
    uint8_t  nMode;         /* 0x15 TEXTINPUT_MODE_* */
    int16_t  nMaxLength;    /* 0x16 bytes */
    int      nNumber;       /* 0x18 number fields: the value */
    int      nMaxNumber;    /* 0x1c */
    int      nMinNumber;    /* 0x20 */
    int8_t   nTextCtrlID;   /* 0x24 TEXTCTRLSYSTEM2 index, or -1 */
    uint8_t  nLines;        /* 0x25 multi-line fields: visible lines */
    uint8_t  nSpacing;      /* 0x26 ... and the pixels between them */
    int16_t  nModeX;        /* 0x28 input method icon, both < 1: right of the field */
    int16_t  nModeY;        /* 0x2a */
    char     szText[TEXTINPUT_TEXT_SIZE + 4]; /* 0x2c */
    TEXTINPUT_DRAWBACKPROC fpDrawBack; /* 0x130 NULL = DrawDefaultBackground */
} TEXTINPUT;

void TEXTINPUT_SetText(TEXTINPUT *pInput, const char *szText, int nStart, int nLength);
void TEXTINPUT_Initialize(TEXTINPUT *pInput);
void TEXTINPUT_Destroy(TEXTINPUT *pInput);
void TEXTINPUT_DrawDefaultBackground(int x, int y, int w, int h, int bFocus);
void TEXTINPUT_DrawMode(int x, int y);
void TEXTINPUT_SetOffsetCX(TEXTINPUT *pInput); /* scrolls to the cursor */
void TEXTINPUT_SetTextCtrl(TEXTINPUT *pInput); /* lays out a multi-line field */
void TEXTINPUT_SetHeightMultiLine(TEXTINPUT *pInput, int nLines, int nSpacing);
void TEXTINPUT_SetWidthHanText(TEXTINPUT *pInput, int nChars);
void TEXTINPUT_SetNumber(TEXTINPUT *pInput, int nNumber);
void TEXTINPUT_SetDigitNumber(TEXTINPUT *pInput, int nDigits); /* size and maximum */
int  TEXTINPUT_PressKeyNumber(TEXTINPUT *pInput, int nKeyCode); /* 1 = key used */

typedef void (*TEXTINPUT_CHANGEPROC)(TEXTINPUT *pInput);

extern intptr_t      TEXTINPUTSYSTEM_Component; /* CS_uic handle */
extern unsigned char TEXTINPUTSYSTEM_bComponent;
extern unsigned char TEXTINPUTSYSTEM_bEditMode;
extern unsigned char TEXTINPUTSYSTEM_bOn;       /* keys go to TEXTINPUTSYSTEM_OnEvent */
extern unsigned char TEXTINPUTSYSTEM_bOnOEMIME;
extern TEXTINPUT_CHANGEPROC TEXTINPUTSYSTEM_fpOnChange;
extern TEXTINPUT    *TEXTINPUTSYSTEM_pActiveTextInput;
extern TEXTINPUT     TEXTINPUTSYSTEM_POOL[TEXTINPUT_COUNT];
extern int           TEXTINPUTSYSTEM_nIM;       /* 0 Korean, 1 digits, 2 a, 3 A, 4 English */
extern int           TEXTINPUTSYSTEM_nVKeyStartX;
extern int           TEXTINPUTSYSTEM_nVKeyStartY;
extern int           TEXTINPUTSYSTEM_nVKeyWidth;
extern int           TEXTINPUTSYSTEM_nVKeyHeight;

void TEXTINPUTSYSTEM_Create(void);
void TEXTINPUTSYSTEM_Destroy(void);
int  TEXTINPUTSYSTEM_Begin(void); /* 0 = no text component */
void TEXTINPUTSYSTEM_End(void);
void TEXTINPUTSYSTEM_SetOn(void);
void TEXTINPUTSYSTEM_SetOff(void);
TEXTINPUT *TEXTINPUTSYSTEM_Allocate(void); /* NULL when all are in use */
void TEXTINPUTSYSTEM_Free(TEXTINPUT *pInput);
void TEXTINPUTSYSTEM_FocusOn(TEXTINPUT *pInput);
void TEXTINPUTSYSTEM_FocusOff(void);
int  TEXTINPUTSYSTEM_IsEditMode(void);
void TEXTINPUTSYSTEM_SetEditModeOn(void);
void TEXTINPUTSYSTEM_SetEditModeOff(void);
void TEXTINPUTSYSTEM_ChangeMode(int nIM); /* or the next one the platform has */
int  TEXTINPUTSYSTEM_PressKey(int nType, int nKeyCode); /* 0 = not used */
int  TEXTINPUTSYSTEM_OnEvent(int nType, intptr_t nParam); /* 1 = used */
void TEXTINPUTSYSTEM_SetCPText(const char *szText); /* the component's text */
void TEXTINPUTSYSTEM_GetCPText(char *szOut);        /* TEXTINPUT_TEXT_SIZE bytes */
char *TEXTINPUTSYSTEM_GetText(TEXTINPUT *pInput);
void TEXTINPUTSYSTEM_SetText(TEXTINPUT *pInput, const char *szText);
void TEXTINPUTSYSTEM_Draw(TEXTINPUT *pInput);

/* The digit pad on the screen: 1..9, CLR, 0, OK. */
void TEXTINPUTSYSTEM_InitVirtualKeyPad(void);
void TEXTINPUTSYSTEM_DrawVirtualKeyPad(void);
int  TEXTINPUTSYSTEM_GetVirtualKeyPad(int x, int y); /* key code, or -1 */

#ifdef __cplusplus
}
#endif
#endif
