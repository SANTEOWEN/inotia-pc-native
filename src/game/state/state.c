/* STATE: the top-level state machine. */
#include "game/state/state.h"

#include <stddef.h>

#include "game/sys/key.h"
#include "platform/cs/cs.h"

#define KEY_CODE_NONE 0x21 /* '!': no key set has it (name invented) */

int16_t STATE_nState;
int16_t STATE_nPrevState;
int GAMESTATE_nState; /* 0x306020: written by GAMESTATE_* and the main menu */
static int STATE_nNextEnterState = -1; /* 0x2d72d8 */

void (*STATE_fpEnter)(void);
void (*STATE_fpExit)(void);
void (*STATE_fpProcess)(void);
void (*STATE_fpPressKey)(int nKey);
void (*STATE_fpReleaseKey)(int nKey);
void (*STATE_fpResume)(void);
void (*STATE_fpTouch)(void);

/* 0x17ed9c size 16 */
void STATE_Set(int nState)
{
    STATE_nNextEnterState = nState;
}

/* 0x17edac size 604 */
void STATE_NextStartProcess(void)
{
    int nNext = STATE_nNextEnterState;

    if (nNext < 0)
        return;
    KEY_SetCode(KEY_CODE_NONE);
    STATE_nNextEnterState = -1;
    KEY_ResetActive();
    if (STATE_fpExit != NULL)
        STATE_fpExit();
    STATE_fpExit = NULL;
    STATE_fpEnter = NULL;
    STATE_fpProcess = NULL;
    STATE_fpPressKey = NULL;
    STATE_fpReleaseKey = NULL;
    STATE_fpResume = NULL;
    STATE_fpTouch = NULL;

    switch (nNext) {
    case STATE_INIT:
        STATE_fpEnter = STATE_EnterInit;
        STATE_fpExit = STATE_ExitInit;
        STATE_fpProcess = STATE_ProcessInit;
        STATE_fpPressKey = STATE_PressKeyInit;
        break;
    case STATE_GRADE:
        STATE_fpEnter = STATE_EnterGrade;
        STATE_fpExit = STATE_ExitGrade;
        STATE_fpProcess = STATE_ProcessGrade;
        STATE_fpPressKey = STATE_PressKeyGrade;
        break;
    case STATE_LOGO:
        STATE_fpEnter = STATE_EnterLogo;
        STATE_fpExit = STATE_ExitLogo;
        STATE_fpProcess = STATE_ProcessLogo;
        STATE_fpPressKey = STATE_PressKeyLogo;
        break;
    case STATE_TITLE:
        STATE_fpEnter = STATE_EnterTitle;
        STATE_fpExit = STATE_ExitTitle;
        STATE_fpProcess = STATE_ProcessTitle;
        STATE_fpPressKey = STATE_PressKeyTitle;
        break;
    case STATE_MAINMENU:
        STATE_fpEnter = STATE_EnterMainMenu;
        STATE_fpExit = STATE_ExitMainMenu;
        STATE_fpProcess = STATE_ProcessMainMenu;
        STATE_fpPressKey = STATE_PressKeyMainMenu;
        STATE_fpReleaseKey = STATE_ReleaseKeyMainMenu;
        STATE_fpResume = STATE_ResumeMainMenu;
        STATE_fpTouch = STATE_TouchMainMenu;
        break;
    case STATE_GAME:
        STATE_fpEnter = STATE_EnterGame;
        STATE_fpExit = STATE_ExitGame;
        STATE_fpProcess = STATE_ProcessGame;
        STATE_fpPressKey = STATE_PressKeyGame;
        STATE_fpReleaseKey = STATE_ReleaseKeyGame;
        STATE_fpResume = STATE_ResumeGame;
        break;
    default:
        break;
    }

    CS_knlPrintk("STATE %d -> %d", STATE_nState, nNext); /* not in the original */
    STATE_nPrevState = STATE_nState;
    STATE_nState = (int16_t)nNext;
    if (STATE_fpEnter != NULL)
        STATE_fpEnter();
    KEY_SetActive();
}

/* 0x17f008 size 44 */
unsigned char STATE_bNeedBGM(void)
{
    return STATE_nState >= STATE_TITLE && STATE_nState <= STATE_GAME && GAMESTATE_nState < 2;
}
