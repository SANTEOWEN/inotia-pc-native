/* tutorial.h - the hints for beginners. tutorialstate is the lesson that is
 * going on; the next ones wait in a queue of five. A lesson that is done is
 * remembered in a flag, and flags and queue are kept in a file per save slot. */
#ifndef INOTIA_GAME_EVENT_TUTORIAL_H
#define INOTIA_GAME_EVENT_TUTORIAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { /* tutorialstate (names invented) */
    TUTORIAL_MOVE        = 0,
    TUTORIAL_1           = 1,
    TUTORIAL_2           = 2, /* the shop; PORT: offline, never reached */
    TUTORIAL_3           = 3,
    TUTORIAL_4           = 4,
    TUTORIAL_5           = 5,
    TUTORIAL_POTION      = 6,
    TUTORIAL_LEVELUP     = 7,
    TUTORIAL_LEVELUP_8   = 8, /* in the menu */
    TUTORIAL_LEVELUP_9   = 9,
    TUTORIAL_INAPP_ITEM  = 10,
    TUTORIAL_INAPP_11    = 11, /* in the menu */
    TUTORIAL_INAPP_12    = 12,
    TUTORIAL_BARRICADE   = 13,
    TUTORIAL_DEALER      = 14,
    TUTORIAL_NONE        = 99
};

extern int64_t tutorialstate; /* TUTORIAL_* */
extern int64_t pretutorialstate[5]; /* the queue, the next one first */
extern uint8_t tutorialdraw;
extern uint8_t tutorialpotion;
extern uint8_t tutorialhpotioncheck;
extern int64_t tutorialsaveslot;
extern int64_t tutorial_tempX; /* what TutorialDrawFocusing points at, map pixels */
extern int64_t tutorial_tempY;
extern uint8_t t_hpsaveinfo; /* the lessons that are done */
extern uint8_t t_levelupsaveinfo;
extern uint8_t t_inappitemsaveinfo;
extern uint8_t t_barricadesaveinfo;
extern uint8_t t_dealersaveinfo;
extern uint8_t t_inappmarketinfo;
extern uint8_t t_inappitemcheck; /* what the lesson is about is on the screen */
extern uint8_t t_inappmarketcheck;
extern uint8_t t_barricadecheck;
extern uint8_t t_dealercheck;

void    TutorialInit(void);  /* a save slot was chosen */
void    TutorialStart(void); /* a new game */
void    Tutorialaddstate(int64_t nState); /* puts it before the others */
int64_t Tutorialgetstate(void);           /* takes the next one, NONE when empty */
int64_t TutorialGetStateAfterSave(void);
void    TutorialDelstate(int64_t nState);
int     Tutorialpotioncheck(void); /* a potion is among the shortcuts */
int     TutorialDescription(void); /* 1: it drew one */
void    TutorialMenuDescription(void);
void    TutorialSkillButtonDraw(int x, int y);
void    TutorialDrawFocusing(int64_t nTarget); /* 1 blinks */
int64_t Tutorialbufsize(void);
int     Tutorialchecksave(void);
int     Tutorialcheckload(void);
int     Tutorialdatasave(const char *szData);
int     Tutorialdataload(char **pszData); /* free() it */
void    TutorialAllfiledelete(void);

#ifdef __cplusplus
}
#endif
#endif
