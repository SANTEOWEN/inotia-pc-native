/* STATE: the top-level state machine. Every state has an Enter, Exit and
 * Process function and some have input handlers; MainProcess (clet.c) calls
 * STATE_NextStartProcess and then STATE_fpProcess once per frame. */
#ifndef INOTIA_GAME_STATE_STATE_H
#define INOTIA_GAME_STATE_STATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    STATE_INIT = 0,     /* installs and loads the data */
    STATE_GRADE = 1,    /* age rating screen; nothing enters it any more */
    STATE_LOGO = 2,     /* the first state */
    STATE_TITLE = 3,    /* the old title animation; nothing enters it */
    STATE_MAINMENU = 4, /* the title screen with its buttons */
    STATE_GAME = 5
};

extern int16_t STATE_nState;     /* 0x2ea920 */
extern int16_t STATE_nPrevState; /* 0x2ea922 */
extern int GAMESTATE_nState;     /* 0x306020: state inside STATE_GAME */

enum { /* GAMESTATE_nState (names invented) */
    GAMESTATE_PLAY = 0,
    GAMESTATE_EVENT = 1,     /* EVTSYSTEM runs the show */
    GAMESTATE_CHOICE = 2,    /* the popup CHOICE over the game */
    GAMESTATE_MAPCHANGE = 3, /* MAPCHANGE_Set: another map, or the saved game */
    GAMESTATE_EXIT = 4       /* back to the main menu */
};
void GAMESTATE_SetState(int nState);

extern void (*STATE_fpEnter)(void);
extern void (*STATE_fpExit)(void);
extern void (*STATE_fpProcess)(void);
extern void (*STATE_fpPressKey)(int nKey);
extern void (*STATE_fpReleaseKey)(int nKey);
extern void (*STATE_fpResume)(void);
extern void (*STATE_fpTouch)(void);

void STATE_Set(int nState); /* takes effect on the next frame */
void STATE_NextStartProcess(void);
unsigned char STATE_bNeedBGM(void);

/* state_init.c */
enum {
    INITSTATE_LOAD = 1,
    INITSTATE_DONE = 2,
    INITSTATE_ERROR = 3,
    INITSTATE_INSTALL = 4,
    INITSTATE_PRELOAD = 5
};
extern signed char INITSTATE_nState; /* 0x30602c */
extern int installcount;             /* 0x306030: step within Install or Load */
void STATE_EnterInit(void);
void STATE_ExitInit(void);
void STATE_ProcessInit(void);
void STATE_PressKeyInit(int nKey);

/* state_logo.c: the age rating and the company logo */
void STATE_EnterGrade(void);
void STATE_ExitGrade(void);
void STATE_ProcessGrade(void);
void STATE_PressKeyGrade(int nKey);
void STATE_EnterLogo(void);
void STATE_ExitLogo(void);
void STATE_ProcessLogo(void);
void STATE_PressKeyLogo(int nKey);

/* state_title.c */
void STATE_EnterTitle(void);
void STATE_ExitTitle(void);
void STATE_ProcessTitle(void);
void STATE_PressKeyTitle(int nKey);
void STATE_DrawTitle(void);

/* state_game.c */
extern uint8_t GAMESTATE_bNewGame; /* 0x305fe8: STATE_EnterGame starts a new game */
extern uint8_t GAMESTATE_wasEventSkipped;
extern uint8_t MAPCHANGE_bKeyLock;
void STATE_EnterGame(void);
void STATE_ExitGame(void);
void STATE_ProcessGame(void);
void STATE_PressKeyGame(int nKey);
void STATE_ReleaseKeyGame(int nKey);
void STATE_ResumeGame(void);
void GAMESTATE_PressKey(void);
void GAMESTATE_ExitByLoadFail(void);
void GAMESTATE_DrawPlay(void);
/* nMapID -1: load the slot GAMEINFO_nActiveSlot; followed by
 * GAMESTATE_SetState(GAMESTATE_MAPCHANGE) */
void MAPCHANGE_Set(int nMapID, int nX, int nY, int nDirection);

/* state_mainmenu.c */
extern unsigned char UIMainMenu_bDrawFull; /* 0x302e98: 0 = background only */
void STATE_EnterMainMenu(void);
void STATE_ExitMainMenu(void);
void STATE_ProcessMainMenu(void);
void STATE_PressKeyMainMenu(int nKey);
void STATE_ReleaseKeyMainMenu(int nKey);
void STATE_ResumeMainMenu(void);
void STATE_TouchMainMenu(void);
void STATE_DrawMainMenu(void);
void STATE_ShowModuleMainMenu(void);
void STATE_HideModuleMainMenu(void);
void MainMenu_HubLoginOK(intptr_t nParam);
void MainMenu_HubLoginCancel(intptr_t nParam);

/* the game itself: not decompiled yet (state_fallback.c) */

#ifdef __cplusplus
}
#endif
#endif
