/* selectmode.c - see selectmode.h. Two cards side by side, one for each mode, made of the
 * pieces of the save slots and class buttons. */
#include "game/menu/selectmode.h"

#include <stddef.h>

#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/soundsystem.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uimainmenu.h"

#define IMAGE IMGSYS_UI_TITLESLOT_01

enum { /* locs of the images */
    LOC_PLATE = 0,       /* of a save slot */
    LOC_PLATE_LEFT = 1,  /* the brackets at its ends */
    LOC_PLATE_RIGHT = 2,
    LOC_LINE = 0x13,
    LOC_GLOW = 0x1d,     /* around the chosen class */
    LOC_TITLE = 0x1e,
    LOC_RUNES = 0x15,    /* of IMGSYS_UI_002 */
    LOC_SHIELD = 0x23,   /* of IMGSYS_UI_ICONSKILL75_003 */
    LOC_DEMON = 0x1f,
    TITLEBUT_START_ON = 0x13,
    TITLEBUT_START = 0x14
};

#define MODE_COUNT  2
#define CARD_W      390 /* without the shadow */
#define CARD_H      398
#define CARD_GAP    34
#define SHADOW      17  /* around the frames of the images */
#define CORNER      40  /* of LOC_PLATE and LOC_GLOW, with the shadow */
#define CORNER_BAR  60  /* of the brackets */
#define RADIUS      16
#define OPEN_FRAMES 6
#define TEXT_LINES  3
#define ROW_COUNT   5
#define ROW_HEIGHT  23

typedef struct MODECARD {
    const char *szName;
    const char *aszValue[ROW_COUNT];
    const char *aszText[TEXT_LINES];
    unsigned    nNameColor;
    unsigned    anValueColor[ROW_COUNT];
    uint8_t     aTop[3], aBottom[3]; /* the background, RGB */
    int         nEmblem;
} MODECARD;

static const char *const s_aszRow[ROW_COUNT] = {"Enemy HP", "Enemy damage", "Kill XP", "Coin drops", "Item drops"};

/* RGB */
#define COLOR_TEXT   0xffffff
#define COLOR_LABEL  0xb4aea4
#define COLOR_DANGER 0xff7a5c
#define COLOR_REWARD 0xffd86b

static const MODECARD s_aCard[MODE_COUNT] = {
    {"NORMAL", {"x1", "x1", "x1", "x1", "x1"},
     {"The adventure as it was made.", "A good choice for the", "first time through."},
     0xd6e8f5, {COLOR_TEXT, COLOR_TEXT, COLOR_TEXT, COLOR_TEXT, COLOR_TEXT},
     {0x24, 0x3a, 0x58}, {0x08, 0x0c, 0x14}, LOC_SHIELD},
    {"MASTER", {"x2", "x2", "x2.5", "x3", "x1.5"},
     {"Faster bosses that may stun, burn", "or poison. Monsters see farther", "and hunt you for longer."},
     0xffb347, {COLOR_DANGER, COLOR_DANGER, COLOR_REWARD, COLOR_REWARD, COLOR_REWARD},
     {0x6a, 0x12, 0x10}, {0x14, 0x04, 0x06}, LOC_DEMON},
};

uint8_t MAINMENU_bMasterMode;

static ControlObject *s_pRoot;
static ControlObject *s_pBack;
static ControlObject *s_pStart;
static ControlObject *s_apCard[MODE_COUNT];
static void         (*s_pfnStart)(void);
static int            s_bOpen;
static int            s_nFrame; /* since it was opened */

/* ---- buttons ------------------------------------------------------------------------ */

static void selectmode_Select(int nMode)
{
    if (MAINMENU_bMasterMode != nMode) {
        MAINMENU_bMasterMode = (uint8_t)nMode;
        SOUNDSYSTEM_Play(2);
    }
}

static int64_t selectmode_CardExe(ControlObject *pControl)
{
    selectmode_Select(pControl == s_apCard[1]);
    return CONTROL_HANDLED;
}

static int64_t selectmode_BackExe(ControlObject *pControl)
{
    (void)pControl;
    s_bOpen = 0;
    return CONTROL_HANDLED;
}

static int64_t selectmode_StartExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(0);
    s_bOpen = 0;
    s_pfnStart();
    return CONTROL_HANDLED;
}

/* ---- drawing ------------------------------------------------------------------------ */

/* 0..12 and back */
static int selectmode_GetPulse(void)
{
    const int n = (int)(g_nGlobalFrame % 24);

    return n < 12 ? n : 24 - n;
}

/* An image with a frame, drawn in another size: the corners as they are, the edges and the
 * middle repeated. bMiddle: also what is inside. */
static void selectmode_DrawFrame(int nLoc, int x, int y, int w, int h, int nMode, int nTransparency, int bMiddle)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(IMAGE, nLoc);
    const int nInnerW = pPart->nWidth - 2 * CORNER;
    const int nInnerH = pPart->nHeight - 2 * CORNER;

    for (int ty = 0, nh; ty < h; ty += nh) {
        const int nRow = ty < CORNER ? 0 : ty < h - CORNER ? 1 : 2;
        const int nSrcY = nRow == 0 ? 0 : nRow == 1 ? CORNER : pPart->nHeight - CORNER;

        nh = nRow == 1 ? MATH_Min(nInnerH, h - CORNER - ty) : CORNER;
        for (int tx = 0, nw; tx < w; tx += nw) {
            const int nColumn = tx < CORNER ? 0 : tx < w - CORNER ? 1 : 2;
            const int nSrcX = nColumn == 0 ? 0 : nColumn == 1 ? CORNER : pPart->nWidth - CORNER;

            nw = nColumn == 1 ? MATH_Min(nInnerW, w - CORNER - tx) : CORNER;
            if (nRow == 1 && nColumn == 1 && !bMiddle) {
                continue;
            }
            GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE), x + tx, y + ty, pPart->nSrcX + nSrcX, pPart->nSrcY + nSrcY, nw,
                            nh, 0, 0, GRPX_ALIGN_LEFT, nMode, nTransparency);
        }
    }
}

/* A bracket of a save slot, as high as h */
static void selectmode_DrawBracket(int nLoc, int x, int y, int h)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(IMAGE, nLoc);
    const int nInner = pPart->nHeight - 2 * CORNER_BAR;

    for (int ty = 0, nh; ty < h; ty += nh) {
        const int nSrcY = ty < CORNER_BAR       ? 0
                          : ty < h - CORNER_BAR ? CORNER_BAR
                                                : pPart->nHeight - CORNER_BAR;

        nh = nSrcY == CORNER_BAR ? MATH_Min(nInner, h - CORNER_BAR - ty) : CORNER_BAR;
        GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE), x, y + ty, pPart->nSrcX, pPart->nSrcY + nSrcY, pPart->nWidth, nh, 0,
                        0, GRPX_ALIGN_LEFT, 1, 0);
    }
}

/* From aTop down to aBottom, with round corners */
static void selectmode_FillCard(int x, int y, int w, int h, const uint8_t *aTop, const uint8_t *aBottom, int nAlpha)
{
    const int nStep = 2;

    for (int i = 0; i < h; i += nStep) {
        const int nEdge = RADIUS - MATH_Min(RADIUS, MATH_Min(i, h - nStep - i));
        int nInset = 0;
        int c[3];

        while (nEdge > 0 && (RADIUS - nInset) * (RADIUS - nInset) + nEdge * nEdge > RADIUS * RADIUS) {
            nInset++;
        }
        for (int k = 0; k < 3; k++) {
            c[k] = aTop[k] + (aBottom[k] - aTop[k]) * i / h;
        }
        GRPX_FillRectRGBAlpha(x + nInset, y + i, w - 2 * nInset, nStep, (unsigned)c[0], (unsigned)c[1],
                              (unsigned)c[2], (unsigned)nAlpha);
    }
}

/* The middle w pixels of the golden line */
static void selectmode_DrawLine(int nMidX, int y, int w)
{
    const GRPX_PART *pPart = IMGSYS_GetLoc(IMAGE, LOC_LINE);

    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE), nMidX - w / 2, y, pPart->nSrcX, pPart->nSrcY, w, pPart->nHeight, 0, 0,
                    GRPX_ALIGN_LEFT, 1, 0);
}

static void selectmode_DrawText(const char *szText, int x, int y, int nAlign, int nFont, unsigned nColor)
{
    GRPX_SetFontColorFromRGB(0, 0, 0);
    GRPX_DrawStringWithFont(szText, x + 2, y + 2, nAlign, nFont);
    GRPX_SetFontColorFromRGB(nColor >> 16 & 0xff, nColor >> 8 & 0xff, nColor & 0xff);
    GRPX_DrawStringWithFont(szText, x, y, nAlign, nFont);
}

/* The runes behind it breathe while the card is chosen. */
static void selectmode_DrawEmblem(const MODECARD *pCard, int nMidX, int nMidY, int bSelected)
{
    if (bSelected) {
        const GRPX_PART *pRunes = IMGSYS_GetLoc(IMGSYS_UI_002, LOC_RUNES);
        const intptr_t nScale = GRPX_Scale;

        GRPX_Scale = 58 + selectmode_GetPulse() / 4;
        GRPX_DrawPart(IMGSYS_GetGroup(IMGSYS_UI_002), nMidX - (int)(pRunes->nWidth * GRPX_Scale / 200),
                      nMidY - (int)(pRunes->nHeight * GRPX_Scale / 200), pRunes, GRPX_ALIGN_LEFT, 2, 0);
        GRPX_Scale = nScale;
    }
    MENU_DrawLoc(IMGSYS_UI_ICONSKILL75_003, pCard->nEmblem, nMidX, nMidY, GRPX_ALIGN_CENTER, 1);
}

static void selectmode_DrawCard(int nMode, int nDown)
{
    static const uint8_t aBlack[3] = {0, 0, 0};
    const MODECARD *pCard = &s_aCard[nMode];
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_apCard[nMode]);
    const int bSelected = MAINMENU_bMasterMode == nMode;
    const int x = (int)rect.nX, y = (int)rect.nY + nDown;
    const int nMidX = x + CARD_W / 2;
    const int nBracketW = IMGSYS_GetLoc(IMAGE, LOC_PLATE_LEFT)->nWidth;

    selectmode_DrawFrame(LOC_PLATE, x - SHADOW, y - SHADOW, CARD_W + 2 * SHADOW, CARD_H + 2 * SHADOW, 1, 0, 1);
    selectmode_FillCard(x + 4, y + 4, CARD_W - 8, CARD_H - 8, pCard->aTop, pCard->aBottom, 72);
    selectmode_DrawEmblem(pCard, nMidX, y + 68, bSelected);
    selectmode_DrawText(pCard->szName, nMidX, y + 130, GRPX_ALIGN_CENTER, 2, pCard->nNameColor);
    selectmode_DrawLine(nMidX, y + 171, CARD_W - 90);
    for (int i = 0; i < ROW_COUNT; i++) {
        selectmode_DrawText(s_aszRow[i], x + 46, y + 184 + i * ROW_HEIGHT, GRPX_ALIGN_LEFT, 1, COLOR_LABEL);
        selectmode_DrawText(pCard->aszValue[i], x + CARD_W - 46, y + 184 + i * ROW_HEIGHT, GRPX_ALIGN_RIGHT, 1,
                            pCard->anValueColor[i]);
    }
    selectmode_DrawLine(nMidX, y + 302, CARD_W - 90);
    for (int i = 0; i < TEXT_LINES; i++) {
        selectmode_DrawText(pCard->aszText[i], nMidX, y + 317 + i * 23, GRPX_ALIGN_CENTER, 0, COLOR_TEXT);
    }
    if (!bSelected) {
        selectmode_FillCard(x + 4, y + 4, CARD_W - 8, CARD_H - 8, aBlack, aBlack, 45);
    }
    selectmode_DrawBracket(LOC_PLATE_LEFT, x - SHADOW, y - SHADOW, CARD_H + 2 * SHADOW);
    selectmode_DrawBracket(LOC_PLATE_RIGHT, x + CARD_W + SHADOW - nBracketW, y - SHADOW, CARD_H + 2 * SHADOW);
    if (bSelected) {
        selectmode_DrawFrame(LOC_GLOW, x - SHADOW, y - SHADOW, CARD_W + 2 * SHADOW, CARD_H + 2 * SHADOW, 2,
                             selectmode_GetPulse() * 5, 0);
    }
}

void SELECTMODE_Draw(void)
{
    const int nTitle = GetGroupTitleImgType();
    const int nMidX = SGL_GetScreenWidth() / 2;
    const int nMidY = SGL_GetScreenHeight() / 2;
    const int nLeft = MATH_Max(0, OPEN_FRAMES - s_nFrame);
    UIRECT rect;
    int x, y;

    s_nFrame++;
    GRPX_FillRectRGBAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0, 0, 0,
                          (unsigned)(70 - nLeft * 70 / (OPEN_FRAMES + 1)));
    ControlButton_Draw(s_pBack);
    MENU_DrawLoc(IMAGE, LOC_TITLE, nMidX, nMidY - 278, GRPX_ALIGN_CENTER, 1);
    selectmode_DrawText("Choose the difficulty", nMidX, nMidY - 280 - (int)GRPX_GetFontHeight(1) / 2,
                        GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    for (int i = 0; i < MODE_COUNT; i++) {
        selectmode_DrawCard(i, nLeft * nLeft * 3);
    }
    rect = ControlObject_GetAbsoluteRect(s_pStart);
    x = (int)(rect.nX + rect.nW / 2);
    y = (int)(rect.nY + rect.nH / 2);
    MENU_DrawLoc(nTitle, TITLEBUT_START, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(s_pStart)) {
        MENU_DrawLoc(nTitle, TITLEBUT_START_ON, x, y, GRPX_ALIGN_CENTER, 2);
    }
    selectmode_DrawText("This cannot be changed later in the same game.", nMidX, nMidY + 278, GRPX_ALIGN_CENTER, 0,
                        COLOR_LABEL);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
}

/* ---- open and close ----------------------------------------------------------------- */

void SELECTMODE_Create(void (*pfnStart)(void))
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();

    s_pfnStart = pfnStart;
    s_bOpen = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, nHeight);
    s_pBack = ControlButton_Create(s_pRoot, selectmode_BackExe);
    UIMainMenu_InitBackButton(s_pBack);
    for (int i = 0; i < MODE_COUNT; i++) {
        s_apCard[i] = ControlButton_Create(s_pRoot, selectmode_CardExe);
        ControlObject_SetControlEventCallType(s_apCard[i], CONTROL_CALL_ON_PRESS);
        ControlObject_SetRect(s_apCard[i], nWidth / 2 + (i == 0 ? -CARD_W - CARD_GAP / 2 : CARD_GAP / 2),
                              nHeight / 2 - 234, CARD_W, CARD_H);
    }
    s_pStart = ControlButton_Create(s_pRoot, selectmode_StartExe);
    ControlObject_SetControlEventCallType(s_pStart, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pStart, nWidth / 2 - 146, nHeight / 2 + 198, 292, 64);
}

void SELECTMODE_Destroy(void)
{
    s_bOpen = 0;
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void SELECTMODE_Open(void)
{
    s_bOpen = 1;
    s_nFrame = 0;
    MAINMENU_bMasterMode = 0;
}

int SELECTMODE_IsOpen(void)
{
    return s_bOpen;
}

void SELECTMODE_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            selectmode_BackExe(NULL);
            KEY_ResetReleased();
        }
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_LEFT)) {
            selectmode_Select(0);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_RIGHT)) {
            selectmode_Select(1);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            selectmode_StartExe(NULL);
        } else {
            return;
        }
        KEY_bPressed = 0;
    }
}
