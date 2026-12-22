/* TEXTINPUT_*, TEXTINPUTSYSTEM_*: edit fields. */
#include <stdio.h>
#include <string.h>

#include "game/core/util.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/ui/textctrl.h"
#include "game/ui/textinput.h"
#include "game/ui/ui_extern.h"
#include "platform/cs/cs.h"

#define EVENT_KEYPRESS 2

intptr_t      TEXTINPUTSYSTEM_Component;
unsigned char TEXTINPUTSYSTEM_bComponent;
unsigned char TEXTINPUTSYSTEM_bEditMode;
unsigned char TEXTINPUTSYSTEM_bOn;
unsigned char TEXTINPUTSYSTEM_bOnOEMIME;
TEXTINPUT_CHANGEPROC TEXTINPUTSYSTEM_fpOnChange;
TEXTINPUT    *TEXTINPUTSYSTEM_pActiveTextInput;
TEXTINPUT     TEXTINPUTSYSTEM_POOL[TEXTINPUT_COUNT];
int           TEXTINPUTSYSTEM_nIM;
int           TEXTINPUTSYSTEM_nVKeyStartX;
int           TEXTINPUTSYSTEM_nVKeyStartY;
int           TEXTINPUTSYSTEM_nVKeyWidth;
int           TEXTINPUTSYSTEM_nVKeyHeight;

/* ---- TEXTINPUT ------------------------------------------------------------ */

/* 0x1f46a0 size 64 */
void TEXTINPUT_SetText(TEXTINPUT *pInput, const char *szText, int nStart, int nLength)
{
    if (nLength > TEXTINPUT_TEXT_SIZE - 1)
        nLength = TEXTINPUT_TEXT_SIZE - 1;
    memcpy(pInput->szText, szText + nStart, (size_t)nLength);
    pInput->szText[nLength] = '\0';
}

/* 0x1f46e0 size 84: keeps TEXTINPUT_FLAG_USED and the text control */
void TEXTINPUT_Initialize(TEXTINPUT *pInput)
{
    pInput->bAlwaysEdit = 0;
    pInput->nX = 0;
    pInput->nY = 0;
    pInput->nOffsetX = 0;
    pInput->nOffsetY = 0;
    pInput->nW = 0;
    pInput->nH = 0;
    pInput->nCursor = 0;
    pInput->nFlags &= (uint8_t)~(TEXTINPUT_FLAG_VISIBLE | TEXTINPUT_FLAG_MULTILINE);
    pInput->nMode = TEXTINPUT_MODE_TEXT;
    pInput->nMaxLength = TEXTINPUT_TEXT_SIZE;
    pInput->nNumber = 0;
    pInput->nMaxNumber = 0x7ff80000;
    pInput->nMinNumber = 0;
    pInput->nLines = 0;
    pInput->nSpacing = 0;
    pInput->nModeX = -1;
    pInput->nModeY = -1;
    pInput->szText[0] = '\0';
    pInput->fpDrawBack = NULL;
}

/* 0x1f4734 size 16 */
void TEXTINPUT_Destroy(TEXTINPUT *pInput)
{
    pInput->nFlags &= (uint8_t)~(TEXTINPUT_FLAG_USED | TEXTINPUT_FLAG_VISIBLE);
}

/* 0x1f4744 size 268 */
void TEXTINPUT_DrawDefaultBackground(int x, int y, int w, int h, int bFocus)
{
    if (bFocus) {
        GRP_nColor = GRP_procGetPixelFromRGB(0xcc, 0xc5, 0);
        GRP_DrawRect(x - 5, y - 5, w + 10, h + 10);
        GRP_nColor = GRP_procGetPixelFromRGB(0xff, 0xf6, 0);
        GRP_DrawRect(x - 4, y - 4, w + 8, h + 8);
    }
    GRP_nColor = GRP_procGetPixelFromRGB(0x58, 0x58, 0x58);
    GRP_DrawRect(x - 3, y - 3, w + 6, h + 6);
    GRP_nColor = (uint64_t)(int64_t)COLOR_nValue[UICOLOR_BACKGROUND];
    GRP_FillRect(x - 2, y - 2, w + 4, h + 4);
}

/* 0x1f4850 size 140: the input method's icon in a frame; both are sprite 0
 * now, whatever the method */
void TEXTINPUT_DrawMode(int x, int y)
{
    const SPR *pFrame = SNASYS_GetSprite(0, 0);
    SPR       *pIcon;

    SPR_Draw(pFrame, x, y);
    x += pFrame->nWidth >> 1;
    y += pFrame->nHeight >> 1;
    pIcon = SNASYS_GetSprite(0, 0);
    pIcon->nOriginX = (int16_t)(pIcon->nWidth >> 1);
    pIcon->nOriginY = (int16_t)(pIcon->nHeight >> 1);
    SPR_Draw(pIcon, x, y);
    pIcon->nOriginX = 0;
    pIcon->nOriginY = 0;
}

/* 0x1f48dc size 60 */
void TEXTINPUT_SetOffsetCX(TEXTINPUT *pInput)
{
    int nCursorX = FONT_GetSubStringWidth(pInput->szText, 0, pInput->nCursor);

    pInput->nOffsetX = (int16_t)(nCursorX >= pInput->nW ? nCursorX - pInput->nW + 1 : 0);
}

static TEXTCTRL2 *TextInput_GetTextCtrl(const TEXTINPUT *pInput)
{
    if (pInput->nTextCtrlID < 0 || TEXTCTRLSYSTEM2_pPool == NULL) /* PORT: checks */
        return NULL;
    return &TEXTCTRLSYSTEM2_pPool[pInput->nTextCtrlID];
}

/* 0x1f4918 size 96 */
void TEXTINPUT_SetTextCtrl(TEXTINPUT *pInput)
{
    TEXTCTRL2 *pCtrl = TextInput_GetTextCtrl(pInput);

    if (pCtrl != NULL)
        TEXTCTRL2_Set(pCtrl, pInput->szText, pInput->nW, pInput->nH, pInput->nSpacing, 1,
                      TEXTCTRL2_SCROLL, COLOR_nValue[UICOLOR_TEXT], 1);
}

/* 0x1f4978 size 32 */
void TEXTINPUT_SetHeightMultiLine(TEXTINPUT *pInput, int nLines, int nSpacing)
{
    pInput->nLines = (uint8_t)nLines;
    pInput->nSpacing = (uint8_t)nSpacing;
    pInput->nH = (int16_t)(nLines * 12 + (nLines - 1) * nSpacing);
}

/* 0x1f4998 size 12 */
void TEXTINPUT_SetWidthHanText(TEXTINPUT *pInput, int nChars)
{
    pInput->nW = (int16_t)(nChars * 9);
}

static void TextInput_StoreNumber(TEXTINPUT *pInput, int nNumber)
{
    pInput->nNumber = nNumber;
    if (nNumber == 0)
        pInput->szText[0] = '\0';
    else
        UTIL_Itoa(nNumber, pInput->szText);
    pInput->nCursor = (int)strlen(pInput->szText);
}

/* 0x1f49a4 size 92 */
void TEXTINPUT_SetNumber(TEXTINPUT *pInput, int nNumber)
{
    if (pInput == NULL || (pInput->nNumber == nNumber && pInput->szText[0] != '\0'))
        return;
    TextInput_StoreNumber(pInput, nNumber);
}

/* 0x1f4a00 size 156 */
void TEXTINPUT_SetDigitNumber(TEXTINPUT *pInput, int nDigits)
{
    unsigned nMax = 1;
    int      i;

    pInput->nH = 10;
    pInput->nW = (int16_t)(nDigits * 6);
    for (i = 0; i < nDigits; i++)
        nMax *= 10;
    pInput->nMaxNumber = (int)(nMax - 1);
}

/* 0x1f4a9c size 212 */
int TEXTINPUT_PressKeyNumber(TEXTINPUT *pInput, int nKeyCode)
{
    int nNew;

    if (pInput == NULL)
        return 1;
    if (nKeyCode == TEXTINPUT_KEY_DELETE) {
        nNew = pInput->nNumber / 10;
    } else if (nKeyCode >= '0' && nKeyCode <= '9') {
        /* an overflow leaves the number as it is */
        nNew = (int)((unsigned)pInput->nNumber * 10 + (unsigned)(nKeyCode - '0'));
        if (nNew <= pInput->nNumber)
            nNew = pInput->nNumber;
    } else {
        return 0;
    }
    if (nNew >= pInput->nMinNumber && nNew <= pInput->nMaxNumber && nNew != pInput->nNumber)
        TextInput_StoreNumber(pInput, nNew);
    return 1;
}

/* ---- TEXTINPUTSYSTEM ------------------------------------------------------ */

/* 0x1f4b70 size 152 */
int TEXTINPUTSYSTEM_Begin(void)
{
    if (!TEXTINPUTSYSTEM_bComponent) {
        CS_uicCreateApplicationContext();
        if (TEXTINPUTSYSTEM_Component < 0)
            return 0;
        TEXTINPUTSYSTEM_SetCPText("");
        CS_uicSetMaxTextSize(TEXTINPUTSYSTEM_Component, TEXTINPUT_TEXT_SIZE);
        TEXTINPUTSYSTEM_bComponent = 1;
    }
    TEXTINPUTSYSTEM_fpOnChange = NULL;
    TEXTINPUTSYSTEM_pActiveTextInput = NULL;
    return 1;
}

/* 0x1f4c08 size 84 */
void TEXTINPUTSYSTEM_SetCPText(const char *szText)
{
    CS_uicDeleteText(TEXTINPUTSYSTEM_Component, 0, -1);
    CS_uicInsertText(TEXTINPUTSYSTEM_Component, 0, szText, (intptr_t)strlen(szText));
}

/* 0x1f4c5c size 84 */
void TEXTINPUTSYSTEM_End(void)
{
    if (TEXTINPUTSYSTEM_bComponent) {
        CS_uicDestroy(TEXTINPUTSYSTEM_Component);
        TEXTINPUTSYSTEM_bComponent = 0;
    }
    TEXTINPUTSYSTEM_FocusOff();
}

/* 0x1f4cb0 size 20 */
void TEXTINPUTSYSTEM_SetOn(void)
{
    TEXTINPUTSYSTEM_bOn = 1;
}

/* 0x1f4cc4 size 16 */
void TEXTINPUTSYSTEM_SetOff(void)
{
    TEXTINPUTSYSTEM_bOn = 0;
}

/* 0x1f4cd4 size 16 */
int TEXTINPUTSYSTEM_IsEditMode(void)
{
    return TEXTINPUTSYSTEM_bEditMode;
}

/* 0x1f4ce4 size 244 */
void TEXTINPUTSYSTEM_SetEditModeOn(void)
{
    TEXTINPUT *pInput = TEXTINPUTSYSTEM_pActiveTextInput;
    size_t     nLength;

    if (pInput == NULL)
        return;
    CS_uicSetEnable(TEXTINPUTSYSTEM_Component, 1);
    TEXTINPUTSYSTEM_bEditMode = 1;
    if (pInput->nMode == TEXTINPUT_MODE_TEXT) {
        TEXTINPUTSYSTEM_SetCPText(pInput->szText);
        TEXTINPUTSYSTEM_ChangeMode(0);
        nLength = strlen(pInput->szText);
        if (nLength > 0) {
            /* moves right until that appends a blank, which goes again.
             * PORT: ends when the component takes no keys; the original hangs */
            do {
                if (!TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, TEXTINPUT_KEY_RIGHT))
                    break;
            } while (strlen(pInput->szText) == nLength);
            TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, TEXTINPUT_KEY_DELETE);
        }
    } else if (pInput->nMode == TEXTINPUT_MODE_NUMBER) {
        TEXTINPUTSYSTEM_ChangeMode(1);
    }
    pInput->nCursor = (int)strlen(pInput->szText);
}

/* 0x1f4dd8 size 248 */
void TEXTINPUTSYSTEM_ChangeMode(int nIM)
{
    static const char *const aszName[] = { "KO", "N123", "EN/S", "EN/L", "EN" };
    const char *const *ppMode;
    int nModes;
    int nTry;
    int i;

    /* a number field stays with the digits */
    if (TEXTINPUTSYSTEM_pActiveTextInput != NULL &&
        TEXTINPUTSYSTEM_pActiveTextInput->nMode == TEXTINPUT_MODE_NUMBER &&
        TEXTINPUTSYSTEM_nIM == 1)
        return;
    ppMode = CS_imGetSupportedModes();
    nModes = (int)CS_imGetSurpportModeCount();
    for (nTry = 0; nTry < nModes; nTry++) {
        if (nIM < 0 || nIM > 4) /* PORT: range check */
            nIM = 0;
        TEXTINPUTSYSTEM_nIM = nIM;
        for (i = 0; i < nModes; i++) {
            if (strcmp(ppMode[i], aszName[nIM]) == 0) {
                CS_imSetCurrentMode(i);
                return;
            }
        }
        nIM = nIM < 4 ? nIM + 1 : 0;
    }
}

/* Bytes of the character starting with c: Korean takes two (EUC-KR). */
static int TextInput_CharBytes(char c)
{
    return (unsigned char)c >= 0x80 ? 2 : 1;
}

/* Where the character before nCursor starts. */
static int TextInput_PrevChar(const char *szText, int nCursor)
{
    int nPrev = 0;
    int nNext = 0;

    if (nCursor < 1)
        return nCursor;
    do {
        nPrev = nNext;
        nNext += TextInput_CharBytes(szText[nPrev]);
    } while (nNext < nCursor);
    return nPrev;
}

static int TextInput_NextChar(const char *szText, int nCursor)
{
    return szText[nCursor] == '\0' ? nCursor : nCursor + TextInput_CharBytes(szText[nCursor]);
}

/* 0x1f4ed0 size 640: passes a key to the component and takes over its text */
int TEXTINPUTSYSTEM_PressKey(int nType, int nKeyCode)
{
    TEXTINPUT *pInput = TEXTINPUTSYSTEM_pActiveTextInput;
    TEXTCTRL2 *pCtrl;
    char       szOld[TEXTINPUT_TEXT_SIZE + 4];
    int        nResult;
    int        i;

    nResult = (int)CS_uicHandleEvent(TEXTINPUTSYSTEM_Component, nType, nKeyCode, 0);
    if (nResult == 0 || pInput == NULL)
        return nResult;

    memcpy(szOld, pInput->szText, sizeof(szOld));
    TEXTINPUTSYSTEM_GetCPText(pInput->szText);

    if (nKeyCode == TEXTINPUT_KEY_DELETE || nKeyCode == TEXTINPUT_KEY_CLEAR) {
        if (strlen(pInput->szText) != strlen(szOld))
            pInput->nCursor = TextInput_PrevChar(szOld, pInput->nCursor);
    } else if (nKeyCode == TEXTINPUT_KEY_LEFT) {
        pInput->nCursor = TextInput_PrevChar(pInput->szText, pInput->nCursor);
    } else if (nKeyCode == TEXTINPUT_KEY_RIGHT || strlen(pInput->szText) != strlen(szOld)) {
        pInput->nCursor = TextInput_NextChar(pInput->szText, pInput->nCursor);
    }

    if (!(pInput->nFlags & TEXTINPUT_FLAG_MULTILINE))
        TEXTINPUT_SetOffsetCX(pInput);
    TEXTINPUT_SetTextCtrl(pInput);
    pCtrl = TextInput_GetTextCtrl(pInput);
    if (pCtrl != NULL) {
        for (i = pCtrl->nLineCount - pInput->nLines; i > 0; i--)
            TEXTCTRL2_MoveNextLine(pCtrl);
    }
    return nResult;
}

/* 0x1f5150 size 80 */
void TEXTINPUTSYSTEM_SetEditModeOff(void)
{
    CS_uicSetEnable(TEXTINPUTSYSTEM_Component, 0);
    TEXTINPUTSYSTEM_bEditMode = 0;
    if (TEXTINPUTSYSTEM_pActiveTextInput != NULL)
        TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, TEXTINPUT_KEY_COMMIT);
}

/* 0x1f51a0 size 32 */
void TEXTINPUTSYSTEM_FocusOn(TEXTINPUT *pInput)
{
    TEXTINPUTSYSTEM_pActiveTextInput = pInput;
    TEXTINPUTSYSTEM_bOn = 1;
}

/* 0x1f51c0 size 28 */
void TEXTINPUTSYSTEM_FocusOff(void)
{
    TEXTINPUTSYSTEM_pActiveTextInput = NULL;
    TEXTINPUTSYSTEM_bOn = 0;
}

/* 0x1f51dc size 96 */
void TEXTINPUTSYSTEM_GetCPText(char *szOut)
{
    intptr_t nSize = CS_uicGetTextSize(TEXTINPUTSYSTEM_Component);
    intptr_t nLength = 0;

    if (nSize > TEXTINPUT_TEXT_SIZE - 1) /* PORT: was unbounded */
        nSize = TEXTINPUT_TEXT_SIZE - 1;
    if (nSize > 0)
        nLength = CS_uicGetText(TEXTINPUTSYSTEM_Component, 0, szOut, nSize + 1);
    szOut[nLength < 0 ? 0 : nLength] = '\0';
}

/* 0x1f523c size 16 */
char *TEXTINPUTSYSTEM_GetText(TEXTINPUT *pInput)
{
    return pInput == NULL ? NULL : pInput->szText;
}

/* 0x1f524c size 168 */
void TEXTINPUTSYSTEM_SetText(TEXTINPUT *pInput, const char *szText)
{
    if (pInput == NULL)
        return;
    if (pInput == TEXTINPUTSYSTEM_pActiveTextInput)
        TEXTINPUTSYSTEM_SetCPText(szText);
    TEXTINPUT_SetText(pInput, szText, 0, (int)strlen(szText));
}

static void TextInput_NotifyChange(TEXTINPUT *pInput)
{
    if (TEXTINPUTSYSTEM_fpOnChange != NULL)
        TEXTINPUTSYSTEM_fpOnChange(pInput);
}

static void TextInput_TextKey(TEXTINPUT *pInput, int nKeyCode)
{
    switch (nKeyCode) {
    case TEXTINPUT_KEY_DELETE:
    case TEXTINPUT_KEY_CLEAR:
        if (CS_uicGetTextSize(TEXTINPUTSYSTEM_Component) > 0)
            TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, nKeyCode);
        break;
    case TEXTINPUT_KEY_LEFT:
        break;
    case TEXTINPUT_KEY_MODE:
        TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, TEXTINPUT_KEY_COMMIT);
        TEXTINPUTSYSTEM_ChangeMode((TEXTINPUTSYSTEM_nIM + 1) % 5);
        break;
    default:
        if (TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, nKeyCode))
            TextInput_NotifyChange(pInput);
        if (CS_uicGetTextSize(TEXTINPUTSYSTEM_Component) > pInput->nMaxLength)
            TEXTINPUTSYSTEM_PressKey(EVENT_KEYPRESS, TEXTINPUT_KEY_DELETE);
        break;
    }
}

/* 0x1f52f4 size 624 */
int TEXTINPUTSYSTEM_OnEvent(int nType, intptr_t nParam)
{
    TEXTINPUT *pInput = TEXTINPUTSYSTEM_pActiveTextInput;
    int        nOld;

    if (nType == 0x4001 || nType == 0x4002)
        return 0;
    if (nType != EVENT_KEYPRESS)
        return 1;
    if (pInput == NULL) /* PORT: the original reads through it */
        return 0;
    if (!pInput->bAlwaysEdit) {
        if (!TEXTINPUTSYSTEM_bEditMode) {
            if (!KEYSET_HasCodeImpl(nParam, UIKEY_OK))
                return 0;
            TEXTINPUTSYSTEM_SetEditModeOn();
            return 1;
        }
        if (nParam == TEXTINPUT_KEY_OK) {
            TEXTINPUTSYSTEM_SetEditModeOff();
            return 1;
        }
    }
    if (pInput->nMode != TEXTINPUT_MODE_NUMBER) {
        TextInput_TextKey(pInput, (int)nParam);
        return 1;
    }
    nOld = pInput->nNumber;
    TEXTINPUT_PressKeyNumber(pInput, (int)nParam);
    if (pInput->nNumber != nOld)
        TextInput_NotifyChange(pInput);
    return 1;
}

/* 0x1f5564 size 764 */
void TEXTINPUTSYSTEM_Draw(TEXTINPUT *pInput)
{
    TEXTINPUT_DRAWBACKPROC fpDrawBack;
    TEXTCTRL2 *pCtrl;
    int bFocus = pInput == TEXTINPUTSYSTEM_pActiveTextInput;
    int bEdit = bFocus && TEXTINPUTSYSTEM_bEditMode;
    int bBlink = (int)(g_nGlobalFrame >> 3 & 1);
    int x, y;

    if (pInput == NULL || !(pInput->nFlags & TEXTINPUT_FLAG_VISIBLE))
        return;
    x = pInput->nX;
    y = pInput->nY;
    fpDrawBack = pInput->fpDrawBack != NULL ? pInput->fpDrawBack : TEXTINPUT_DrawDefaultBackground;
    fpDrawBack(x, y, pInput->nW, pInput->nH, bFocus);
    if (pInput->nMode == TEXTINPUT_MODE_TEXT && bEdit) {
        if (pInput->nModeX < 1 && pInput->nModeY < 1)
            TEXTINPUT_DrawMode(x + pInput->nW + 6, y);
        else
            TEXTINPUT_DrawMode(pInput->nModeX, pInput->nModeY);
    }

    GRP_nColor = (uint64_t)(int64_t)COLOR_nValue[UICOLOR_TEXT];
    GRP_SetClip(x, y, x + pInput->nW - 1, y + pInput->nH - 1);
    if (!(pInput->nFlags & TEXTINPUT_FLAG_MULTILINE)) {
        x -= pInput->nOffsetX;
        y -= pInput->nOffsetY;
        GRP_DrawString(pInput->szText, x, y, GRP_ALIGN_LEFT);
        if (bEdit && !bBlink) {
            x += FONT_GetSubStringWidth(pInput->szText, 0, pInput->nCursor);
            GRP_DrawVLine(x, y, y + 12);
        }
    } else if ((pCtrl = TextInput_GetTextCtrl(pInput)) != NULL) {
        pCtrl->nCaret = TEXTCTRL2_CARET_NONE;
        if (bEdit && bBlink) {
            pCtrl->nCaret = (uint16_t)pInput->nCursor;
            if (pInput->nCursor == 0)
                GRP_DrawVLine(x, y, y + 12);
        }
        TEXTCTRL2_Draw(pCtrl, x, y);
    }
    GRP_ResetClip();
}

/* 0x1f5860 size 740 */
void TEXTINPUTSYSTEM_Create(void)
{
    int i;

    for (i = 0; i < TEXTINPUT_COUNT; i++) {
        TEXTINPUTSYSTEM_POOL[i].nFlags &= (uint8_t)~TEXTINPUT_FLAG_USED;
        TEXTINPUT_Initialize(&TEXTINPUTSYSTEM_POOL[i]);
    }
    TEXTINPUTSYSTEM_bComponent = 0;
    TEXTINPUTSYSTEM_InitVirtualKeyPad();
}

/* 0x1f5b44 size 68 */
void TEXTINPUTSYSTEM_Destroy(void)
{
    if (!TEXTINPUTSYSTEM_bComponent)
        return;
    CS_uicSetEnable(TEXTINPUTSYSTEM_Component, 0);
    CS_uicDestroy(TEXTINPUTSYSTEM_Component);
}

/* 0x1f5b88 size 288 */
TEXTINPUT *TEXTINPUTSYSTEM_Allocate(void)
{
    int i;

    for (i = 0; i < TEXTINPUT_COUNT; i++) {
        TEXTINPUT *pInput = &TEXTINPUTSYSTEM_POOL[i];

        if (pInput->nFlags & TEXTINPUT_FLAG_USED)
            continue;
        TEXTINPUT_Initialize(pInput);
        pInput->nTextCtrlID = (int8_t)TEXTCTRLSYSTEM2_Allocate();
        pInput->nFlags |= TEXTINPUT_FLAG_USED;
        return pInput;
    }
    return NULL;
}

/* 0x1f5ca8 size 56 */
void TEXTINPUTSYSTEM_Free(TEXTINPUT *pInput)
{
    if (pInput == NULL)
        return;
    if (pInput->nTextCtrlID >= 0) /* PORT: check */
        TEXTCTRLSYSTEM2_Free((unsigned)pInput->nTextCtrlID);
    TEXTINPUT_Destroy(pInput);
}

/* 0x1f5ce0 size 64 */
void TEXTINPUTSYSTEM_InitVirtualKeyPad(void)
{
    TEXTINPUTSYSTEM_nVKeyStartX = 530;
    TEXTINPUTSYSTEM_nVKeyStartY = 100;
    TEXTINPUTSYSTEM_nVKeyWidth = 70;
    TEXTINPUTSYSTEM_nVKeyHeight = 70;
}

/* 0x1f5d20 size 432 */
void TEXTINPUTSYSTEM_DrawVirtualKeyPad(void)
{
    static const char *const aszKey[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9",
                                            "CLR", "0", "OK" };
    int w = TEXTINPUTSYSTEM_nVKeyWidth;
    int h = TEXTINPUTSYSTEM_nVKeyHeight;
    int i;

    for (i = 0; i < 12; i++) {
        int x = TEXTINPUTSYSTEM_nVKeyStartX + i % 3 * w;
        int y = TEXTINPUTSYSTEM_nVKeyStartY + i / 3 * h;

        GRPX_DrawRect(x, y, w, h, (int)0xffffffff);
        GRPX_DrawStringWithFont(aszKey[i], x + w / 2, y + h / 2 - (int)(GRPX_GetFontHeight(0) / 2),
                                GRPX_ALIGN_CENTER, 0);
    }
}

/* 0x1f5ed0 size 172 */
int TEXTINPUTSYSTEM_GetVirtualKeyPad(int x, int y)
{
    static const int aCode[12] = { '1', '2', '3', '4', '5', '6', '7', '8', '9',
                                   TEXTINPUT_KEY_DELETE, '0', TEXTINPUT_KEY_OK };
    int w = TEXTINPUTSYSTEM_nVKeyWidth;
    int h = TEXTINPUTSYSTEM_nVKeyHeight;
    int i;

    for (i = 0; i < 12; i++) {
        int nLeft = TEXTINPUTSYSTEM_nVKeyStartX + i % 3 * w;
        int nTop = TEXTINPUTSYSTEM_nVKeyStartY + i / 3 * h;

        if (x >= nLeft && x <= nLeft + w && y >= nTop && y <= nTop + h)
            return aCode[i];
    }
    return -1;
}
