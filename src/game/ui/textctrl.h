/* textctrl.h - multi-line text with colour codes.
 *
 * TEXTCTRL2: text wrapped into display units, scrolled by line or by page and
 * optionally typed out one character per frame. Codes in the text:
 *
 *   $X      colour X ('A'..'Y', TEXTCTRL2_GetColorFromCode); $B goes back to the
 *           control's own colour
 *   &N      new line        &P  new page (a new line in scrolling controls)
 *   &C..&C  a highlighted part: the first colour code inside holds for all of it
 *
 * X_TEXTCTRL: text rendered once into a string image, with coloured spans
 * drawn over it. Same codes ($B ends a span), no pages; colours are
 * 0xAABBGGRR, red in the low byte, as GRPX_SetFontColor takes them. */
#ifndef INOTIA_GAME_UI_TEXTCTRL_H
#define INOTIA_GAME_UI_TEXTCTRL_H

#include "game/sgl/grpx.h"
#include "game/ui/container.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- TEXTCTRL2 ------------------------------------------------------------ */

enum { /* TEXTCTRL2.nType */
    TEXTCTRL2_SCROLL    = 0, /* moves line by line */
    TEXTCTRL2_PAGE      = 1, /* moves page by page */
    TEXTCTRL2_UNLIMITED = 2  /* all lines at once, height 2560 */
};

enum { /* TEXTUNIT.nEnd and TEXTCTRL2_LineProcess: what ended a run of text */
    TEXTCTRL2_END_TEXT     = 0,
    TEXTCTRL2_END_LINE     = 1,
    TEXTCTRL2_END_PAGE     = 2,
    TEXTCTRL2_END_CONTINUE = 3 /* a colour change, the line goes on */
};

#define TEXTCTRL2_COLOR_NONE 0xabcabcdeLL
#define TEXTCTRL2_CARET_NONE 0xffff

/* A run of text in one colour on one line; the elements of TEXTCTRL2.units. */
typedef struct TEXTUNIT { /* 0x20 bytes in the original */
    uint16_t nStart;      /* 0x00 byte offset in the text */
    uint16_t nLength;     /* 0x02 bytes */
    int64_t  nColor;      /* 0x08 screen pixel value (COLOR_nValue) */
    uint16_t nWidth;      /* 0x10 pixels */
    uint16_t nLine;       /* 0x12 */
    int64_t  nEnd;        /* 0x18 TEXTCTRL2_END_* */
} TEXTUNIT;

/* State at the start of each line. */
typedef struct TEXTLINE { /* 0x20 bytes in the original */
    uint16_t nStart;      /* 0x00 byte offset in the text */
    int64_t  nColor;      /* 0x08 */
    int64_t  nSavedColor; /* 0x10 TEXTCTRL2.nSavedColor */
    uint8_t  bBox;        /* 0x18 TEXTCTRL2.bBox */
    uint16_t nFirstUnit;  /* 0x1a index in TEXTCTRL2.units */
} TEXTLINE;

typedef struct TEXTCTRL2 { /* 0x80 bytes in the original */
    const char *szText;    /* 0x00 not copied */
    FVECTOR     units;     /* 0x08 TEXTUNIT */
    int         nStepUnit; /* 0x20 typing: the unit being typed */
    int         nStepChar; /* 0x24 ... and the bytes of it already shown */
    uint16_t    nWidth;    /* 0x28 */
    uint16_t    nHeight;   /* 0x2a */
    uint8_t     nSpacing;  /* 0x2c pixels between lines */
    uint8_t     bInstant;  /* 0x2d nonzero: not typed out (2 = cut short by a touch) */
    uint8_t     bDone;     /* 0x2e typing finished */
    uint8_t     nType;     /* 0x2f TEXTCTRL2_SCROLL.. */
    int64_t     nColor;    /* 0x30 */
    uint16_t    nVisibleLines; /* 0x38 */
    uint16_t    nLength;   /* 0x3a strlen(szText) */
    TEXTLINE   *pLine;     /* 0x40 MEM */
    uint16_t    nLineCount;   /* 0x48 */
    uint16_t    nCurrentLine; /* 0x4a first visible line */
    uint8_t    *pPage;     /* 0x50 MEM: first line of each page */
    uint16_t    nPageCount;   /* 0x58 */
    uint16_t    nCurrentPage; /* 0x5a */
    uint16_t    nCaret;    /* 0x5c byte offset or CARET_NONE; written only, no caret is drawn */
    uint16_t    nTypeLine; /* 0x5e first line of the page being typed; never read */
    int         nTypeCount;   /* 0x60 used by the unused draw mode of LineProcess */
    uint8_t     bBox;      /* 0x64 between &C and &C */
    int64_t     nBoxColor; /* 0x68 colour of the &C part, or TEXTCTRL2_COLOR_NONE */
    int64_t     nSavedColor;  /* 0x70 colour before the first &C */
    int         nFont;     /* 0x78 GRPX_Font index */
} TEXTCTRL2;

extern int TEXTCTRL2_nProcessLine; /* line being laid out */

void TEXTCTRL2_Initialize(TEXTCTRL2 *pCtrl); /* frees the layout */
void TEXTCTRL2_Set(TEXTCTRL2 *pCtrl, const char *szText, int nWidth, int nHeight, int nSpacing,
                   int bInstant, int nType, int64_t nColor, int nFont);
void TEXTCTRL2_Process(TEXTCTRL2 *pCtrl); /* lays the text out again */
int  TEXTCTRL2_LineProcess(TEXTCTRL2 *pCtrl, int *pnPos, int64_t *pnColor);
void TEXTCTRL2_AddDisplayUnit(TEXTCTRL2 *pCtrl, int nStart, int nLength, int64_t nColor,
                              int64_t nEnd);
int  TEXTCTRL2_GetColorFromCode(char cCode);
int  TEXTCTRL2_DrawAsStep(const char *szText, int nFrom, int nTo, int x, int y, int nAlign,
                          int nFont);
void TEXTCTRL2_Draw(TEXTCTRL2 *pCtrl, int x, int y);
void TEXTCTRL2_DrawScrollBar(void); /* empty in the original */
int  TEXTCTRL2_KeyPressed(TEXTCTRL2 *pCtrl, int nKeyCode); /* 1 = key used */
void TEXTCTRL2_MoveNextLine(TEXTCTRL2 *pCtrl);
void TEXTCTRL2_MovePrevLine(TEXTCTRL2 *pCtrl);
void TEXTCTRL2_MoveNextPage(TEXTCTRL2 *pCtrl);
void TEXTCTRL2_MovePrevPage(TEXTCTRL2 *pCtrl);
void TEXTCTRL2_ResetPageIndex(TEXTCTRL2 *pCtrl);
int  TEXTCTRL2_GetCodeFromColorID(unsigned nColorID);
int  TEXTCTRL2_GetColorFromColorID(unsigned nColorID);

/* The eight shared text controls, by index. */
#define TEXTCTRLSYSTEM2_COUNT 8
extern TEXTCTRL2 *TEXTCTRLSYSTEM2_pPool;
extern uint8_t    TEXTCTRLSYSTEM2_nUsedInfo; /* one bit each */

int  TEXTCTRLSYSTEM2_Create(void);
void TEXTCTRLSYSTEM2_Initialize(void);
void TEXTCTRLSYSTEM2_Destroy(void);
int  TEXTCTRLSYSTEM2_Allocate(void); /* index, or -1 */
void TEXTCTRLSYSTEM2_Free(unsigned nIndex);

/* ---- X_TEXTCTRL ----------------------------------------------------------- */

#define X_TEXTCTRL_SPAN_MAX 100

typedef struct X_TEXTSPAN { /* 0x14 bytes in the original */
    int      nX;
    int      nY;            /* a line number while laying out, then pixels */
    int      nW;
    int      nH;
    uint32_t nColor;        /* 0xAABBGGRR */
} X_TEXTSPAN;

typedef struct X_TEXTCTRL {  /* 0x7f8 bytes in the original */
    uint8_t           bUsed;  /* 0x00 */
    int               nWidth; /* 0x04 */
    int               nHeight;   /* 0x08 pixels, from the image */
    int               nAlign; /* 0x0c GRPX_ALIGN_*: where x is */
    int               nFont;  /* 0x10 GRPX_Font index */
    uint32_t          nColor; /* 0x14 0xAABBGGRR */
    int               nLineCount;   /* 0x18 */
    int               nSpanCount;   /* 0x1c */
    SGL_Texture_Text *pImage; /* 0x20 */
    X_TEXTSPAN        aSpan[X_TEXTCTRL_SPAN_MAX]; /* 0x28 */
} X_TEXTCTRL;

void     X_TEXTCTRL_InitTextControl(X_TEXTCTRL *pCtrl);
void     X_TEXTCTRL_SetTextControl(X_TEXTCTRL *pCtrl, const char *szText, int nWidth, int nAlign,
                                   int nFont, unsigned nColor);
void     X_TEXTCTRL_DrawTextControl(X_TEXTCTRL *pCtrl, int x, int y);
void     X_TEXTCTRL_DestroyTextControl(X_TEXTCTRL *pCtrl);
void     X_TEXTCTRL_DestroyImgString(X_TEXTCTRL *pCtrl);
void     X_TEXTCTRL_CreateImgString(X_TEXTCTRL *pCtrl, const char *szText);
uint32_t X_TEXTCTRL_GetColorFromCode(char cCode);
int      X_TEXTCTRL_GetCharByte(unsigned c); /* bytes of the UTF-8 character starting with c */

#ifdef __cplusplus
}
#endif
#endif
