/* entername.c - see entername.h. One card in the middle of the screen; it goes up while the
 * keyboard of a phone covers the lower half. The name that is there already goes with the first
 * letter that is typed, or stays with a tap on the button. */
#include "game/menu/entername.h"

#include <stddef.h>
#include <string.h>

#include "game/data/tables.h"
#include "game/menu/gamemenu.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/menu/selectmode.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/state/clet.h"
#include "game/sys/key.h"
#include "game/sys/math.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uimainmenu.h"
#include "platform/cs/cs.h"
#include "platform/cs/jni.h"

#define CARD_W        560
#define CARD_H        248
#define CARD_TOP      28 /* above the keyboard of a phone */
#define FIELD_W       440
#define FIELD_H       56
#define FIELD_Y       70 /* in the card */
#define BUTTON_W      230
#define BUTTON_H      60
#define BUTTON_Y      168
#define HINT_Y        140
#define BACK_Y        6 /* the back button in the running game, as in its menu */
#define BACK_W        78
#define BACK_H        86
#define OPEN_FRAMES   5
#define TYPED_SIZE    256 /* what the platform may hand over */
#define SYMBOL_HERO   0x82 /* SYMBOLBASE: the usual name */

/* CS_uicSetTextInputProperty */
#define INPUT_TEXT  0
#define INPUT_FOCUS 13

/* RGB */
#define COLOR_TEXT  0xffffff
#define COLOR_LABEL 0xa79c8a

enum { PENDING_NONE, PENDING_DONE, PENDING_BACK }; /* from the platform, for the next frame */

char MAINMENU_szHeroName[HERONAME_SIZE];

static ControlObject *s_pRoot;
static ControlObject *s_pBack;
static ControlObject *s_pField;
static ControlObject *s_pButton;
static void         (*s_pfnDone)(void);
static intptr_t       s_nInput; /* CS_uicCreateTextInput, 0: none */
static int            s_bOpen;
static int            s_bInGame;
static int            s_nFrame; /* since it was opened */
static int            s_nCardY;
static int            s_nPending;
static int            s_bOwnFocus;  /* the change of the focus is ours */
static int            s_bUntouched; /* the name is still the one from the start */
static char           s_szStart[HERONAME_SIZE];
static char           s_szName[HERONAME_SIZE]; /* in the field */

/* ---- the text ----------------------------------------------------------------------- */

static void entername_SetFocus(int bOn)
{
    s_bOwnFocus = 1;
    CS_uicSetTextInputProperty(s_nInput, INPUT_FOCUS, bOn);
    s_bOwnFocus = 0;
}

static void entername_SetText(const char *szName)
{
    strcpy(s_szName, szName);
    CS_uicSetTextInputProperty(s_nInput, INPUT_TEXT, (intptr_t)s_szName);
}

/* Runs outside of a frame of the game */
static void entername_OnInput(intptr_t nID, intptr_t nEvent, void *pParam)
{
    (void)nID;
    (void)pParam;
    if (nEvent == CS_TEXTINPUT_RETURN) {
        s_nPending = PENDING_DONE;
    } else if (nEvent == CS_TEXTINPUT_FOCUS_OUT && !s_bOwnFocus) { /* the key Back */
        s_nPending = PENDING_BACK;
    }
}

/* Without the letters that no font has */
static void entername_RemoveUnknown(char *szName)
{
    char *pOut = szName;

    for (const char *p = szName; *p != '\0';) {
        const uint8_t c = (uint8_t)*p;
        const int nBytes = c < 0x80 ? 1 : c < 0xe0 ? 2 : 3; /* HERONAME_Clean leaves no others */
        const uint32_t nCode = nBytes == 1   ? c
                               : nBytes == 2 ? (c & 0x1fu) << 6 | (p[1] & 0x3fu)
                                             : (c & 0xfu) << 12 | (p[1] & 0x3fu) << 6 | (p[2] & 0x3fu);

        if (cs_font_has_glyph(nCode)) {
            memmove(pOut, p, (size_t)nBytes);
            pOut += nBytes;
        }
        p += nBytes;
    }
    *pOut = '\0';
}

/* What was typed since the last frame */
static void entername_Update(void)
{
    char szTyped[TYPED_SIZE] = "", szClean[HERONAME_SIZE];
    const char *pText = szTyped;

    CS_uicGetTextInputProperty(s_nInput, INPUT_TEXT, szTyped, sizeof szTyped);
    if (strcmp(szTyped, s_szName) == 0) {
        return;
    }
    if (s_bUntouched) {
        const size_t nStart = strlen(s_szStart);

        pText = strncmp(szTyped, s_szStart, nStart) == 0 ? szTyped + nStart : "";
        s_bUntouched = 0;
    }
    HERONAME_Clean(szClean, pText, 0);
    entername_RemoveUnknown(szClean);
    entername_SetText(szClean);
}

/* ---- buttons ------------------------------------------------------------------------ */

static void entername_Close(void)
{
    s_bOpen = 0;
    s_nPending = PENDING_NONE;
    entername_SetFocus(0);
}

static int64_t entername_BackExe(ControlObject *pControl)
{
    (void)pControl;
    entername_Close();
    return CONTROL_HANDLED;
}

static int64_t entername_FieldExe(ControlObject *pControl)
{
    (void)pControl;
    /* off first: the player may have sent the keyboard away, which nobody tells us */
    entername_SetFocus(0);
    entername_SetFocus(1);
    return CONTROL_HANDLED;
}

static int64_t entername_DoneExe(ControlObject *pControl)
{
    const char *szUsual = MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_HERO)->nText);

    (void)pControl;
    entername_Update();
    HERONAME_Clean(MAINMENU_szHeroName, s_szName, 1);
    if (strcmp(MAINMENU_szHeroName, szUsual) == 0) {
        MAINMENU_szHeroName[0] = '\0';
    }
    SOUNDSYSTEM_Play(0);
    entername_Close();
    s_pfnDone();
    return CONTROL_HANDLED;
}

/* ---- the place of the card ------------------------------------------------------------ */

static void entername_PlaceCard(int bAtOnce)
{
    const int bKeyboard = CS_uicHasScreenKeyboard() && CS_uicIsScreenKeyboardShown();
    const int nWay = (bKeyboard ? CARD_TOP : (SGL_GetScreenHeight() - CARD_H) / 2) - s_nCardY;
    const int nX = SGL_GetScreenWidth() / 2;

    s_nCardY += bAtOnce || (nWay > -4 && nWay < 4) ? nWay : nWay / 2;
    ControlObject_SetRect(s_pField, nX - FIELD_W / 2, s_nCardY + FIELD_Y, FIELD_W, FIELD_H);
    ControlObject_SetRect(s_pButton, nX - BUTTON_W / 2, s_nCardY + BUTTON_Y, BUTTON_W, BUTTON_H);
}

/* ---- drawing ------------------------------------------------------------------------ */

static void entername_DrawField(void)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(s_pField);
    const int nFont = (int)GRPX_GetFontHeight(2);
    const int x = (int)rect.nX, y = (int)rect.nY;
    const int nMidX = x + FIELD_W / 2;
    const int w = s_szName[0] == '\0' ? 0 : SGL_grpGetStringWidthWithFont(GRPX_Font[2], s_szName, -1);

    UI_DrawTextBackground(x, y + (FIELD_H - 34) / 2, FIELD_W);
    if (s_bUntouched && s_szName[0] != '\0') { /* as a text that is selected */
        GRPX_FillRectRGBAlpha(nMidX - w / 2 - 6, y + (FIELD_H - 34) / 2, w + 12, 34, 0xb0, 0x84, 0x48, 100);
    }
    SELECTMODE_DrawText(s_szName, nMidX, GAMEMENU_GetTextTop(y + FIELD_H / 2, 2), GRPX_ALIGN_CENTER, 2, COLOR_TEXT);
    if (!s_bUntouched && g_nGlobalFrame % 16 < 9) {
        GRPX_FillRectRGBAlpha(nMidX + w / 2 + 3, y + (FIELD_H - nFont) / 2 + 2, 2, nFont - 4, 0xff, 0xff, 0xff, 90);
    }
}

void ENTERNAME_Draw(void)
{
    const int nMidX = SGL_GetScreenWidth() / 2;
    const int nLeft = MATH_Max(0, OPEN_FRAMES - s_nFrame);
    const int x = nMidX - CARD_W / 2;

    s_nFrame++;
    entername_Update();
    entername_PlaceCard(0);
    GRPX_FillRectRGBAlpha(0, 0, SGL_GetScreenWidth(), SGL_GetScreenHeight(), 0, 0, 0,
                          (unsigned)(70 - nLeft * 70 / (OPEN_FRAMES + 1)));
    ControlButton_Draw(s_pBack);
    UI_DrawBorderRect(x, s_nCardY, CARD_W, CARD_H);
    GAMEMENU_DrawCorners(x - 2, s_nCardY - 2, x + CARD_W - 39, s_nCardY + CARD_H - 39);
    SELECTMODE_DrawText(s_bInGame ? "What is your new name, hero?" : "What is your name, hero?", nMidX, s_nCardY + 24, GRPX_ALIGN_CENTER, 1, COLOR_TEXT);
    entername_DrawField();
    SELECTMODE_DrawText(CS_uicHasScreenKeyboard() ? "Tap the name to change it" : "Type to change it", nMidX,
                        s_nCardY + HINT_Y, GRPX_ALIGN_CENTER, 0, COLOR_LABEL);
    GAMEMENU_DrawPlate(s_pButton, s_bInGame ? "Done" : "Continue", 80, MENU_IsPressed(s_pButton), COLOR_TEXT);
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);

    /* last, because the scene goes on with another step */
    if (s_nPending == PENDING_DONE) {
        entername_DoneExe(NULL);
    } else if (s_nPending == PENDING_BACK) {
        entername_BackExe(NULL);
    }
}

/* ---- open and close ----------------------------------------------------------------- */

void ENTERNAME_Create(void (*pfnDone)(void))
{
    const int nWidth = SGL_GetScreenWidth();
    const int nX = nWidth / 2 - FIELD_W / 2;

    s_pfnDone = pfnDone;
    s_bOpen = 0;
    s_bInGame = 0;
    s_nPending = PENDING_NONE;
    MAINMENU_szHeroName[0] = '\0';
    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, nWidth, SGL_GetScreenHeight());
    s_pBack = ControlButton_Create(s_pRoot, entername_BackExe);
    UIMainMenu_InitBackButton(s_pBack);
    s_pField = ControlButton_Create(s_pRoot, entername_FieldExe);
    ControlObject_SetControlEventCallType(s_pField, CONTROL_CALL_ON_RELEASE);
    s_pButton = ControlButton_Create(s_pRoot, entername_DoneExe);
    ControlObject_SetControlEventCallType(s_pButton, CONTROL_CALL_ON_RELEASE);
    entername_PlaceCard(1);
    /* where the field is above the keyboard: Android would move the whole picture up for a lower one */
    if (CS_uicCreateTextInput(&s_nInput, nX, CARD_TOP + FIELD_Y, FIELD_W, FIELD_H, 0, entername_OnInput, NULL) != 0) {
        s_nInput = 0;
    }
}

void ENTERNAME_Destroy(void)
{
    s_bOpen = 0;
    if (s_nInput != 0) {
        entername_SetFocus(0);
        CS_uicDestroyTextInput(s_nInput);
        s_nInput = 0;
    }
    if (s_pRoot != NULL) {
        TouchHandle_DeleteControl(s_pRoot);
        s_pRoot = NULL;
    }
}

void ENTERNAME_Open(void)
{
    s_bOpen = 1;
    s_nFrame = 0;
    entername_PlaceCard(1);
    s_nPending = PENDING_NONE;
    s_bUntouched = 1;
    HERONAME_Clean(s_szStart,
                   MAINMENU_szHeroName[0] != '\0' ? MAINMENU_szHeroName
                                                  : MEMORYTEXT_GetText(SYMBOLBASE_GET(SYMBOL_HERO)->nText),
                   1);
    entername_SetText(s_szStart);
    if (!CS_uicHasScreenKeyboard()) {
        entername_SetFocus(1);
    }
}

void ENTERNAME_OpenInGame(void)
{
    strcpy(MAINMENU_szHeroName, HERONAME_Get());
    s_bInGame = 1;
    /* that of the menu: the pictures of the main menu are not there in the game */
    UIGameMenu_InitBackButton(s_pBack);
    ControlObject_SetRect(s_pBack, 0, BACK_Y, BACK_W, BACK_H);
    ENTERNAME_Open();
}

int ENTERNAME_IsOpen(void)
{
    return s_bOpen;
}

void ENTERNAME_Event(int64_t nType, intptr_t nParam)
{
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
            entername_BackExe(NULL);
            KEY_ResetReleased();
        }
    } else if (nType == CONTROL_INPUT_KEYPRESS && KEY_bPressed && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_OK)) {
        KEY_bPressed = 0;
        entername_DoneExe(NULL);
    }
}
