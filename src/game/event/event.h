/* event.h - EVTSYSTEM: the story scenes. An event (EVTINFOBASE) has
 * conditions (EVTCONDBASE) and a run of commands in eventdata.dat, which move
 * characters and the view, show dialogs, change maps and quests. While one
 * runs, the game is in GAMESTATE_EVENT and every character obeys the script.
 *
 * Also here: EVTUI (the black bars), SURFACE (the fade over everything when an
 * event is skipped) and the tip boxes nobody uses. */
#ifndef INOTIA_GAME_EVENT_EVENT_H
#define INOTIA_GAME_EVENT_EVENT_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/ui/textctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- EVTSYSTEM ---------------------------------------------------------------- */

enum { /* EVTSYSTEM_nState (names invented) */
    EVTSTATE_NONE      = 0,
    EVTSTATE_READY     = 1,
    EVTSTATE_BAR_OPEN  = 2, /* the black bars come in */
    EVTSTATE_RUN       = 3,
    EVTSTATE_BAR_CLOSE = 4,
    EVTSTATE_PARTY     = 5, /* the party appears again */
    EVTSTATE_END       = 6,
    EVTSTATE_SKIP      = 7, /* fades to black, then runs the rest at once */
    EVTSTATE_SKIP_END  = 8,
    EVTSTATE_SKIP_MAP  = 9  /* a skipped event goes on normally on a new map */
};

enum { /* nWhen: what just happened (names invented) */
    EVTWHEN_QUEST    = 1, /* a quest changed */
    EVTWHEN_TALK     = 2, /* to PLAYER_pNearNPC, or a quest was accepted or finished */
    EVTWHEN_LOCATION = 3, /* the player entered an event area */
    EVTWHEN_EVENT    = 4, /* another event ended */
    EVTWHEN_LIFE     = 5, /* EVTSYSTEM_pObject lost much life */
    EVTWHEN_NPC_MENU = 6, /* the menu of an NPC was left */
    EVTWHEN_ITEM     = 7, /* EVTSYSTEM_nObjectType and nObjectID */
    EVTWHEN_CHOICE   = 8  /* UICHOICE_nFocusIndex was picked in UICHOICE_nID */
};

enum { /* EVTCONDBASE nType (names invented) */
    EVTCOND_LOCATION = 0, /* on map nParam in the cells nValue */
    EVTCOND_EVENT    = 1, /* event nValue has (1) or has not (0) happened */
    EVTCOND_QUEST    = 2, /* the state of quest nValue is in the mask nParam */
    EVTCOND_TALK     = 3, /* talk to NPC nValue */
    EVTCOND_ITEM     = 4,
    EVTCOND_LIFE     = 6, /* of character type nParam, id nValue */
    EVTCOND_NPC_MENU = 7,
    EVTCOND_CHOICE   = 8  /* answer nParam of choice nValue */
};

enum { /* EVTINFOBASE nFlags (names invented) */
    EVTINFO_NOSKIP     = 1,
    EVTINFO_INPLAY     = 2, /* no bars; the interface stays and the party stays around */
    EVTINFO_REPEAT     = 4, /* does not count as having happened */
    EVTINFO_NOTALKMARK = 8
};

enum { /* EVTCMDBASE nFlags, for an event that is being skipped (names invented) */
    EVTCMD_FLAG_NEEDED = 1, /* of a command with FAST: not left out */
    EVTCMD_FLAG_FAST   = 2  /* goes to its end at once, and is left out if it has not begun */
};

/* The commands of eventdata.dat (names invented). p, q and v are the
 * arguments; "char" is the character of type p and id q, "cell" the map cell
 * x = v >> 8, y = v & 0xff. */
enum {
    EVTCMD_PLACE          = 0x00, /* char fades in at cell */
    EVTCMD_DIRECTION      = 0x01, /* char looks to v */
    EVTCMD_TELL           = 0x02, /* char says a text */
    EVTCMD_WALK           = 0x03, /* char to cell */
    EVTCMD_FOCUS_CHAR     = 0x04, /* the view follows char */
    EVTCMD_FOCUS_CELL     = 0x05,
    EVTCMD_GLIDE_CELL     = 0x06, /* the view glides to cell */
    EVTCMD_FOCUS_TO       = 0x07, /* the view jumps to char */
    EVTCMD_GLIDE_CHAR     = 0x08,
    EVTCMD_QUEST          = 0x09, /* quest q gets state p */
    EVTCMD_MAP            = 0x0a, /* map q; p 1 = shows its name */
    EVTCMD_FILL           = 0x0b, /* colour v, p percent of the picture left */
    EVTCMD_FADE_IN        = 0x0c,
    EVTCMD_FADE_OUT       = 0x0d, /* to colour v */
    EVTCMD_WAIT           = 0x0e, /* v frames */
    EVTCMD_TIP            = 0x0f, /* TIPBASE row v */
    EVTCMD_BALLOON        = 0x10, /* text above char */
    EVTCMD_ITEM           = 0x11, /* p pieces of item q */
    EVTCMD_JOIN           = 0x12, /* char joins the party; v 1 = says so */
    EVTCMD_GROUP          = 0x13, /* the commands up to GROUP_END run together */
    EVTCMD_GROUP_END      = 0x14,
    EVTCMD_EFFECT         = 0x15, /* effect v on char */
    EVTCMD_EFFECT_OFF     = 0x16,
    EVTCMD_ACTION         = 0x17, /* char does action v; 5 = its default attack */
    EVTCMD_VANISH         = 0x18, /* char fades out */
    EVTCMD_HATE           = 0x19, /* who stands on cell hates char */
    EVTCMD_PRODUCE        = 0x1a, /* a new char fades in at cell */
    EVTCMD_WALK_AT        = 0x1b, /* who stands on pixel p, q walks to cell */
    EVTCMD_REPLACE_OBJECT = 0x1e, /* EVTSYSTEM_pObject dies, char takes its place */
    EVTCMD_QUEST_EVENT    = 0x1f, /* QUESTSYSTEM_OnEvent(2, q, v) */
    EVTCMD_LEAVE          = 0x20, /* char leaves the party */
    EVTCMD_OBJECT         = 0x21, /* names char for CHARLOC_ADD */
    EVTCMD_CHARLOC_ADD    = 0x22, /* it stays on map q, cell v, looking to p */
    EVTCMD_CHARLOC_REMOVE = 0x23,
    EVTCMD_SHAKE          = 0x24,
    EVTCMD_REMOVE_ID      = 0x25,
    EVTCMD_TRASH_ADD      = 0x26, /* char no longer appears on map v */
    EVTCMD_TRASH_REMOVE   = 0x27,
    EVTCMD_REMOVE         = 0x28,
    EVTCMD_PLACE_NOW      = 0x29,
    EVTCMD_PRODUCE_NOW    = 0x2a,
    EVTCMD_PLACE_2B       = 0x2b, /* like PLACE_NOW; not used */
    EVTCMD_JUMP           = 0x2c, /* goes on as event q */
    EVTCMD_TELL_CENTER    = 0x2d, /* text on the middle of the screen */
    EVTCMD_FLASH          = 0x2e, /* two frames of colour v */
    EVTCMD_DROP           = 0x2f, /* item q on cell */
    EVTCMD_WALK_FROM_HERO = 0x30, /* char walks from the hero to cell */
    EVTCMD_HERO           = 0x31, /* char becomes the hero */
    EVTCMD_MAPEFFECT_ON   = 0x32,
    EVTCMD_MAPEFFECT_OFF  = 0x33,
    EVTCMD_CHOICE         = 0x34, /* the choice p follows the event */
    EVTCMD_TEAM           = 0x35,
    EVTCMD_LOSE_LIFE      = 0x38,
    EVTCMD_EQUIP          = 0x39, /* char gets item v and wears it */
    EVTCMD_UNEQUIP        = 0x3a,
    EVTCMD_COLOR          = 0x3b, /* colour v, q percent, over the scene */
    EVTCMD_COLOR_OFF      = 0x3c,
    EVTCMD_SOUND          = 0x3d, /* SOUNDINFOBASE row q: music or effect */
    EVTCMD_SILENCE        = 0x3e,
    EVTCMD_NAMEHIDE_ADD   = 0x3f, /* char is called "???" */
    EVTCMD_NAMEHIDE_REMOVE = 0x40,
    EVTCMD_EVENT          = 0x41, /* event q has (p) or has not happened */
    EVTCMD_BUFF           = 0x42, /* buff q level p for the party */
    EVTCMD_LEVEL          = 0x43, /* char gets the level of the hero less 2 */
    EVTCMD_TAKE           = 0x44, /* v pieces of item q; q 0 = money */
    EVTCMD_PLACE_HERO     = 0x45,
    EVTCMD_RANDOM_BOSS    = 0x46,
    EVTCMD_WALK_FOCUS     = 0x47, /* char walks to cell and the view follows */
    EVTCMD_FIGHT          = 0x48, /* p: the hero stands armed */
    EVTCMD_SAVE           = 0x49, /* v: saving is allowed */
    EVTCMD_CLEAR_QUESTS   = 0x4a, /* gives up all side quests */
    EVTCMD_EFFECT_CELL    = 0x4b, /* effect q on cell */
    EVTCMD_TELL_ENDING    = 0x4c, /* like TELL_CENTER, for v frames */
    EVTCMD_MESSAGE        = 0x4d, /* text in a message box */
    EVTCMD_COUNT          = 0x4e
};

typedef struct EVTCMD { /* 0x10 bytes; name invented */
    uint8_t     nOp;    /* +0 EVTCMD_* */
    uint8_t     nP;     /* +1 */
    uint16_t    nQ;     /* +2 */
    uint32_t    nV;     /* +4 */
    const char *szText; /* +8 */
} EVTCMD;

#define EVTSYSTEM_DATABUF_SIZE 32

extern int       EVTSYSTEM_nState; /* EVTSTATE_* */
extern int       EVTSYSTEM_nID;    /* EVTINFOBASE row */
extern int       EVTSYSTEM_nIndex; /* the next command */
extern EVTCMD   *EVTSYSTEM_pData;
extern int       EVTSYSTEM_nDataCount;
extern uint8_t   EVTSYSTEM_nInfo;  /* bit 0: the event is being skipped */
extern CHAR     *EVTSYSTEM_pFocusChar; /* the view follows it */
extern int16_t   EVTSYSTEM_nFillTrans; /* percent of the picture seen through the fill colour */
extern int       EVTSYSTEM_nFillColor; /* screen pixel value, as the next */
extern int       EVTSYSTEM_nDisplayColor; /* -1 none */
extern int8_t    EVTSYSTEM_nDisplayAlpha;
extern CHAR     *EVTSYSTEM_pObject;     /* who an event of EVTWHEN_LIFE is about */
extern int8_t    EVTSYSTEM_nObjectType;
extern int16_t   EVTSYSTEM_nObjectID;
extern CHAR     *EVTSYSTEM_pTeller;
extern const char *EVTSYSTEM_pText;     /* the text on the screen, or NULL */
extern uint8_t   EVTSYSTEM_nTextDataBuf; /* the command that shows it */
extern TEXTCTRL2 EVTSYSTEM_TextCtrl;
extern const EVTCMD *EVTSYSTEM_pDataBuf[EVTSYSTEM_DATABUF_SIZE]; /* the commands running now */
extern int       EVTSYSTEM_nDataBufFrame[EVTSYSTEM_DATABUF_SIZE]; /* their frame; -1 = finish */
extern int       EVTSYSTEM_nDataBufSize;
/* [0] the percentage of a centred text, or the place of the view before a
 * shake with [1]; [1] the command that shows a text; [2] its duration */
extern int       EVTSYSTEM_nSaveParam[3];
extern uint8_t  *EVTSYSTEM_pEventState; /* a bit per event: it has happened */
extern uint8_t   EVTSYSTEM_nEventStateSize; /* bytes */

void  EVTSYSTEM_Initialize(void);
void  EVTSYSTEM_Create(void);
void  EVTSYSTEM_Destroy(void);
void  EVTSYSTEM_InitializeVariable(void); /* no event has happened */
void  EVTSYSTEM_CreateVariable(void);
void  EVTSYSTEM_DestroyVariable(void);
void  EVTSYSTEM_ClearDataBuf(void);
int   EVTSYSTEM_AddDataBuf(const EVTCMD *pCmd);
int   EVTSYSTEM_LoadEvent(int nEvent);
void  EVTSYSTEM_UnloadEvent(void);
void  EVTSYSTEM_SetEventState(int nEvent, int bOn);
int   EVTSYSTEM_GetEventState(int nEvent);
void  EVTSYSTEM_CheckOnMapLoad(void); /* marks the event areas of the map */
/* The cells where nEvent happens on nMapID; 0 when it has none there */
int   EVTSYSTEM_GetEventArea(int nEvent, int nMapID, int *pnBX, int *pnBY, int *pnEX, int *pnEY);
void  EVTSYSTEM_SetEventAreaOff(int nEvent, int nMapID);
int   EVTSYSTEM_CheckCondition(int nEvent, int nWhen);
/* These start the event they find and return it, or -1 */
int   EVTSYSTEM_DoCheckLocationEvent(int nWhen, int nCX, int nCY);
int   EVTSYSTEM_DoCheckAllEvent(int nWhen);
void  EVTSYSTEM_SetReady(int nEvent); /* starts it */
int   EVTSYSTEM_GetTalkEvent(int nNPCID); /* that a talk would start; -1 none */
int   EVTSYSTEM_GetEventAsMapLocation(int nMapID, int nCX, int nCY); /* -1 none */
void  EVTSYSTEM_SetState(int nState);
void  EVTSYSTEM_Process(void);
void  EVTSYSTEM_PressKey(int nCode);
/* Looks on the map, then among the mercenaries, else makes it */
CHAR *EVTSYSTEM_FindCharacter(int nType, int nID);
CHAR *EVTSYSTEM_FindCharacterSure(int nType, int nID); /* and brings it back to life */
CHAR *EVTSYSTEM_FindScenarioMercenary(int nType, int nID);

/* Drawing on the screen textures; these are used */
void  EVTSYSTEMPorting_Draw(void);
void  EVTSYSTEMPorting_DrawDialog(void);
void  EVTSYSTEMPorting_DrawDialogName(CHAR *pChar, int y, int bRight);
void  EVTSYSTEMPorting_DrawPortraitDialog_Left(CHAR *pChar, int y, int nUnused, int nUnused2, int nBoxY);
void  EVTSYSTEMPorting_DrawPortraitDialog_Middle(int y);
void  EVTSYSTEMPorting_DrawPortraitDialog_Right(CHAR *pChar, int y, int nUnused, int nUnused2, int nBoxY);
void  EVTSYSTEMPorting_DrawTellCenter(void);

/* The same on the old frame buffer; nothing calls EVTSYSTEM_Draw any more */
void  EVTSYSTEM_Draw(void);
void  EVTSYSTEM_DrawDialog(void);
void  EVTSYSTEM_DrawDialogName(CHAR *pChar, int y, int bRight, int bFace);
void  EVTSYSTEM_DrawPortraitDialog_Left(int y, int nSprite, int nSprite2);
void  EVTSYSTEM_DrawPortraitDialog_Right(int y, int nSprite, int nSprite2);
void  EVTSYSTEM_DrawTellCenter(void);

/* ---- EVTUI: the black bars ------------------------------------------------------ */
extern int EVTUI_nFrameSize;      /* pixels */
extern int EVTUI_nFrameSizeLimit;
extern int EVTUI_nFrameUnitSize;  /* per frame */
void EVTUI_Initialize(void);
int  EVTUI_ProcessFrame(int bOpen); /* 0: that was the last step */

/* ---- the skip button (state_game.c) ------------------------------------------------ */
struct ControlObject;
struct ControlObject *EVENT_GetSkipControl(void);

/* ---- SURFACE: a fade over the whole screen --------------------------------------- */
enum { /* SURFACE_nType (names invented) */
    SURFACE_NONE  = 0,
    SURFACE_SHOW  = 1, /* the picture comes back */
    SURFACE_HIDE  = 2,
    SURFACE_BLACK = 3  /* nParam percent of the picture, until the next command */
};
extern int SURFACE_nType;
extern int SURFACE_nParam1; /* colour */
extern int SURFACE_nParam2; /* percent */
extern int SURFACE_nParam3; /* not used */
void SURFACE_Command(int nType, int nColor, int nParam);
void SURFACE_Process(void); /* on the old frame buffer; not used */
int  SURFACE_CheckPressKey(void);
int  SURFACE_CheckProcess(void);
int  SURFACE_CheckDraw(void);
void SURFACEPorting_Process(void);

/* ---- EVENTTIPBOX: not used -------------------------------------------------------- */
typedef struct EVENTTIPBOX { /* 0x88 bytes in the original */
    TEXTCTRL2 textCtrl; /* +0 */
    int       nTime;    /* +0x80 */
} EVENTTIPBOX;
#define EVENTTIPBOXSYSTEM_COUNT 8
extern EVENTTIPBOX *EVENTTIPBOX_pPool;
extern int8_t       EVENTTIPBOX_nUsedInfo;
void EVENTTIPBOX_Initialize(EVENTTIPBOX *pBox);
void EVENTTIPBOX_Set(EVENTTIPBOX *pBox, const char *szText, int nWidth, int nHeight, int nSpacing, int bInstant,
                     int nType, int64_t nColor, int nFont, int nTime);
void EVENTTIPBOX_SYSTEMFree(void);
int  EVENTTIPBOXSYSTEM_Create(void);
void EVENTTIPBOXSYSTEM_Initialize(void);
void EVENTTIPBOXSYSTEM_Destroy(void);
int  EVENTTIPBOXSYSTEM_Allocate(void); /* -1 none left */

#ifdef __cplusplus
}
#endif
#endif
