/* patchnotes.c - see patchnotes.h. The frame, the title and the back button are those of the
 * settings. */
#include "game/menu/patchnotes.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/selectmode.h"
#include "game/sgl/sgl.h"
#include "game/sys/key.h"
#include "game/sys/soundsystem.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "patchnotes_text.h" /* made from patch-notes.txt by CMake */
#include "platform/platform.h"

/* Places on the screen */
#define SIDE_MIN     90 /* for the back button */
#define FRAME_W_MAX  860
#define FRAME_TOP    84
#define FRAME_END    26
#define TITLE_Y      46
#define VIEW_PAD_X   26
#define VIEW_PAD_Y   14
#define BAR_SPACE    26 /* right of the text */
#define BUTTON_SPACE 74 /* below the text, for the two buttons of an offer */
#define BUTTON_W     240
#define BUTTON_H     60

/* Places in the text */
#define LINE_HEIGHT 30
#define GAP_HEIGHT  12 /* an empty line, and between two points */
#define HEAD_HEIGHT 40
#define POINT_LEFT  26

/* Pictures */
#define LOC_TITLE   0x1e /* of IMGSYS_UI_TITLESLOT_01 */
#define LOC_BACK_ON 2    /* of IMGSYS_UI_TITLE_SETTINGS_01 */
#define LOC_BACK    3

/* RGB */
#define COLOR_GOLD 0xe2cb9e
#define COLOR_TEXT 0xffffff

#define TEXT_FONT 1
#define TEXT_MAX  20480 /* also PATCHNOTES_TEXT must fit */
#define NOTE_LINES  1024

typedef struct {
    int16_t nStart, nLen; /* in s_szText */
    int16_t nY;
    uint8_t bHead, bPoint; /* a version; the first line of a point */
} NOTELINE;

static ControlObject *s_pRoot;
static ControlObject *s_pBack;
static ControlObject *s_pScroll;
static ControlObject *s_pUpdate;
static ControlObject *s_pLater;
static int s_bOpen;
static int s_bOffer;
static int64_t s_nScreenW, s_nScreenH;
static char s_szTitle[48];
static char s_szText[TEXT_MAX];
static NOTELINE s_aLine[NOTE_LINES];
static int s_nLines;

/* ---- the text --------------------------------------------------------------------------------- */

/* The bytes of szText, no more than nLen, that fit into nWidth; whole words when there is a space */
static int patchnotes_Fit(const char *szText, int nLen, int nWidth)
{
    int nFit = 0, nWord = 0;

    for (int i = 0; i < nLen;) {
        do {
            i++;
        } while (i < nLen && ((unsigned char)szText[i] & 0xc0) == 0x80);
        if (GRPX_GetTextWidthWithFont(szText, i, TEXT_FONT) > nWidth) {
            return nWord > 0 ? nWord : nFit > 0 ? nFit : i;
        }
        nFit = i;
        if (i == nLen || szText[i] == ' ') {
            nWord = i;
        }
    }
    return nFit;
}

/* Breaks the text into lines; returns the height of all */
static int patchnotes_Break(int nWidth)
{
    const int nEnd = (int)strlen(s_szText);
    int y = 0;

    s_nLines = 0;
    for (int nAt = 0; nAt < nEnd;) {
        int nLen = (int)strcspn(s_szText + nAt, "\n");
        const int nNext = nAt + nLen + 1;
        const int bPoint = nLen > 1 && s_szText[nAt] == '-' && s_szText[nAt + 1] == ' ';
        const int bHead = nLen > 8 && memcmp(s_szText + nAt, "Version ", 8) == 0;
        int bFirst = 1;

        if (nLen == 0) {
            y += GAP_HEIGHT;
        }
        if (bPoint) {
            nAt += 2;
            nLen -= 2;
        }
        while (nLen > 0 && s_nLines < NOTE_LINES) {
            const int nFit = patchnotes_Fit(s_szText + nAt, nLen, nWidth - (bPoint ? POINT_LEFT : 0));
            NOTELINE *pLine = &s_aLine[s_nLines++];

            pLine->nStart = (int16_t)nAt;
            pLine->nLen = (int16_t)nFit;
            pLine->nY = (int16_t)y;
            pLine->bHead = (uint8_t)bHead;
            pLine->bPoint = (uint8_t)(bPoint && bFirst);
            y += bHead ? HEAD_HEIGHT : LINE_HEIGHT;
            nAt += nFit;
            nLen -= nFit;
            while (nLen > 0 && s_szText[nAt] == ' ') {
                nAt++;
                nLen--;
            }
            bFirst = 0;
        }
        if (bPoint) {
            y += GAP_HEIGHT;
        }
        nAt = nNext;
    }
    return y;
}

static void patchnotes_DrawText(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    char szLine[256];
    int nLeft = 0;

    for (int i = 0; i < s_nLines; i++) {
        const NOTELINE *pLine = &s_aLine[i];
        const int y = (int)(rect.nY + nPosition) + pLine->nY;
        const int nMidY = y + (pLine->bHead ? HEAD_HEIGHT : LINE_HEIGHT) / 2;

        if (pLine->bPoint) {
            nLeft = POINT_LEFT;
        } else if (i == 0 || s_aLine[i - 1].bHead || pLine->bHead ||
                   pLine->nY - s_aLine[i - 1].nY > LINE_HEIGHT) {
            nLeft = 0;
        }
        if (y + HEAD_HEIGHT < rect.nY || y > rect.nY + rect.nH) {
            continue;
        }
        snprintf(szLine, sizeof szLine, "%.*s", (int)pLine->nLen, s_szText + pLine->nStart);
        if (pLine->bPoint) {
            GRPX_FillRectRGBAlpha((int)rect.nX + 8, nMidY - 3, 7, 7, COLOR_GOLD >> 16, COLOR_GOLD >> 8 & 0xff,
                                  COLOR_GOLD & 0xff, 100);
        }
        SELECTMODE_DrawText(szLine, (int)rect.nX + nLeft, GAMEMENU_GetTextTop(nMidY, TEXT_FONT), GRPX_ALIGN_LEFT,
                            TEXT_FONT, pLine->bHead ? COLOR_GOLD : COLOR_TEXT);
    }
}

/* ---- the window ------------------------------------------------------------------------------- */

static void patchnotes_DrawBack(ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl)) {
        MENU_DrawLoc(IMGSYS_UI_TITLE_SETTINGS_01, LOC_BACK_ON, x - 3, y - 3, GRPX_ALIGN_CENTER, 2);
    }
}

/* Again when the screen has another size */
static void patchnotes_Layout(void)
{
    int64_t nFrameW, nViewW, nViewH;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    nFrameW = s_nScreenW - 2 * SIDE_MIN < FRAME_W_MAX ? s_nScreenW - 2 * SIDE_MIN : FRAME_W_MAX;
    nViewW = nFrameW - 2 * VIEW_PAD_X - BAR_SPACE;
    nViewH = s_nScreenH - FRAME_TOP - FRAME_END - 2 * VIEW_PAD_Y - (s_bOffer ? BUTTON_SPACE : 0);
    ControlObject_SetRect(s_pRoot, 0, 0, s_nScreenW, s_nScreenH);
    ControlObject_SetRect(s_pScroll, (s_nScreenW - nFrameW) / 2 + VIEW_PAD_X, FRAME_TOP + VIEW_PAD_Y, nViewW, nViewH);
    ControlScroll_SetOption(s_pScroll, patchnotes_Break((int)nViewW), nViewH);
    ControlScroll_SetMinVariation(s_pScroll, 12);
    ControlScroll_SetKeyStepVariation(s_pScroll, 3 * LINE_HEIGHT);
    ControlScroll_SetBarData(s_pScroll, nViewW + 18, 8, nViewH - 16);
    ControlObject_SetRect(s_pLater, s_nScreenW / 2 - BUTTON_W - 10, s_nScreenH - FRAME_END - BUTTON_SPACE, BUTTON_W,
                          BUTTON_H);
    ControlObject_SetRect(s_pUpdate, s_nScreenW / 2 + 10, s_nScreenH - FRAME_END - BUTTON_SPACE, BUTTON_W, BUTTON_H);
    ControlObject_SetActive(s_pLater, s_bOffer);
    ControlObject_SetActive(s_pUpdate, s_bOffer);
}

static void patchnotes_Show(int bOffer)
{
    s_bOffer = bOffer;
    s_bOpen = 1;
    ControlObject_SetActive(s_pRoot, 1);
    ((CONTROLSCROLL *)ControlObject_GetData(s_pScroll))->nPos = 0;
    patchnotes_Layout();
}

void PATCHNOTES_Create(void)
{
    s_bOpen = s_bOffer = 0;
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight());
    s_pBack = ControlButton_Create(s_pRoot, PATCHNOTES_ButtonCloseExe);
    ControlObject_SetControlEventCallType(s_pBack, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(s_pBack, 0, 11, 74, 81);
    ControlButton_SetDrawType(s_pBack, 5);
    s_pScroll = ControlScroll_Create(s_pRoot, CONTROLSCROLL_VERTICAL, patchnotes_DrawText);
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    s_pLater = ControlButton_Create(s_pRoot, PATCHNOTES_ButtonCloseExe);
    ControlObject_SetControlEventCallType(s_pLater, CONTROL_CALL_ON_RELEASE);
    s_pUpdate = ControlButton_Create(s_pRoot, PATCHNOTES_ButtonUpdateExe);
    ControlObject_SetControlEventCallType(s_pUpdate, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetActive(s_pRoot, 0);
}

void PATCHNOTES_Destroy(void)
{
    s_bOpen = s_bOffer = 0;
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void PATCHNOTES_Open(void)
{
    if (s_pRoot == NULL) {
        return;
    }
    snprintf(s_szTitle, sizeof s_szTitle, "Patch Notes");
    snprintf(s_szText, sizeof s_szText, "%s", PATCHNOTES_TEXT);
    patchnotes_Show(0);
}

void PATCHNOTES_Process(void)
{
    if (s_pRoot != NULL && plat_take_update_offer(s_szTitle, sizeof s_szTitle, s_szText, sizeof s_szText)) {
        patchnotes_Show(1);
    }
    if (!s_bOpen) {
        return;
    }
    if (s_nScreenW != SGL_GetScreenWidth() || s_nScreenH != SGL_GetScreenHeight()) {
        patchnotes_Layout();
    }
    ControlScroll_Process(s_pScroll);
}

int PATCHNOTES_IsOpen(void)
{
    return s_bOpen;
}

int PATCHNOTES_IsOffer(void)
{
    return s_bOpen && s_bOffer;
}

void PATCHNOTES_Draw(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pScroll);
    const int nMidX = (int)(s_nScreenW / 2);
    const int x = (int)rect.nX - VIEW_PAD_X, y = (int)rect.nY - VIEW_PAD_Y;
    const int w = (int)(s_nScreenW - 2 * x), h = (int)s_nScreenH - FRAME_END - y;

    GRPX_FillRectRGBAlpha(x + 4, y + 4, w - 8, h - 8, 0, 0, 0, 50);
    ControlScroll_Draw(s_pScroll);
    UI_DrawBorderFrame(x, y, w, h);
    GAMEMENU_DrawCorners(x - 2, y - 2, x + w - 39, y + h - 39);
    GAMEMENU_DrawPicture(IMGSYS_UI_TITLESLOT_01, LOC_TITLE, nMidX, TITLE_Y, 100, 1, 0);
    SELECTMODE_DrawText(s_szTitle, nMidX, GAMEMENU_GetTextTop(TITLE_Y, 1), GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    patchnotes_DrawBack(s_pBack);
    if (s_bOffer) {
        GAMEMENU_DrawPlate(s_pLater, "Later", 100, MENU_IsPressed(s_pLater), COLOR_TEXT);
        GAMEMENU_DrawPlate(s_pUpdate, "Update", 100, MENU_IsPressed(s_pUpdate), COLOR_GOLD);
    }
}

/* ---- events ----------------------------------------------------------------------------------- */

int64_t PATCHNOTES_ButtonCloseExe(ControlObject *pControl)
{
    (void)pControl;
    SOUNDSYSTEM_Play(2);
    s_bOpen = s_bOffer = 0;
    ControlObject_SetActive(s_pRoot, 0);
    return CONTROL_HANDLED;
}

int64_t PATCHNOTES_ButtonUpdateExe(ControlObject *pControl)
{
    PATCHNOTES_ButtonCloseExe(pControl);
#ifdef __ANDROID__
    plat_android_install_update();
#endif
    return CONTROL_HANDLED;
}

void PATCHNOTES_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            PATCHNOTES_ButtonCloseExe(NULL);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_UP)) {
            ControlScroll_Scroll(s_pScroll, 0);
        } else if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_DOWN)) {
            ControlScroll_Scroll(s_pScroll, 1);
        }
        KEY_bPressed = 0;
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (s_bOffer && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
            PATCHNOTES_ButtonUpdateExe(NULL);
        }
        KEY_ResetReleased();
    }
}

const char *PATCHNOTES_GetVersion(void)
{
    static char szVersion[16];

    if (szVersion[0] == '\0') { /* the notes begin with "Version 1.27" */
        const char *szNumber = PATCHNOTES_TEXT + sizeof "Version " - 1;

        snprintf(szVersion, sizeof szVersion, "%.*s", (int)strcspn(szNumber, "\n"), szNumber);
    }
    return szVersion;
}
