/* popup.h - POPUPSTATE_* (the stack of popup screens) and UIPopupMsg_* (the one
 * message box: text with OK, or Yes and No). */
#ifndef INOTIA_GAME_UI_POPUP_H
#define INOTIA_GAME_UI_POPUP_H

#include "game/ui/control.h"
#include "game/ui/textctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- POPUPSTATE ----------------------------------------------------------- */

/* All popup screens, in the order of their IDs. */
#define POPUPSTATE_SCREENS(X)                                                                      \
    X(SAVESLOT) X(SELECT_CHARACTER) X(OPTION_MMENU) X(CHARACTER_INFO) X(EQUIP) X(SKILL)            \
    X(QUESTMENU) X(MERCENARY_MANAGER) X(SYSTEMMENU) X(SHORTCUT_MENU) X(INPUT_ITEMCOUNT) X(NPC)     \
    X(NPC_QUEST) X(NPC_REST) X(NPC_REVIVE) X(STORE) X(CHOICE) X(MIX) X(WIPEOUT) X(WORLDMAP)        \
    X(INAPP_HOT) X(INAPP_GEMSHOP) X(INAPP_GOODS) X(INAPP_WEAPON) X(INAPP_ARMOR) X(INAPP_PACKAGE)   \
    X(DAILY_REWARD) X(ACHIEVEMENTS) X(FAIRIES) X(TALENTS) X(ENHANCE) /* PORT: the last four */

#define POPUPSTATE_ENUM(name) POPUP_SC_##name,
enum { POPUPSTATE_SCREENS(POPUPSTATE_ENUM) POPUP_SC_COUNT };
#undef POPUPSTATE_ENUM

/* Each screen NAME provides these five, called Scene_Init_POPUP_SC_NAME etc.
 *
 * Process runs every frame and also draws. An event proc gets the CS event
 * type; nParam is a const TOUCHPOINT * for touches and the key code for keys;
 * a result >= 0 (all return 0 or 1) means the event is used up. */
typedef void (*POPUPSTATE_PROC)(void);
typedef int64_t (*POPUPSTATE_EVENTPROC)(int64_t nType, intptr_t nParam, int64_t nParam2);

#define POPUPSTATE_PROTOTYPES(name)                                                                \
    void    Scene_Init_POPUP_SC_##name(void);                                                      \
    void    Scene_Process_POPUP_SC_##name(void);                                                   \
    void    Scene_Terminate_POPUP_SC_##name(void);                                                 \
    void    Scene_Resume_POPUP_SC_##name(void);                                                    \
    int64_t Scene_Event_POPUP_SC_##name(int64_t nType, intptr_t nParam, int64_t nParam2);
POPUPSTATE_SCREENS(POPUPSTATE_PROTOTYPES)
#undef POPUPSTATE_PROTOTYPES

typedef struct POPUPSTATE {          /* 0x40 bytes in the original */
    int64_t              nID;        /* 0x00 POPUP_SC_* */
    uint8_t              unk_8;      /* 0x08 1 */
    uint8_t              bClearDraw; /* 0x09 draw what is below again when it closes */
    POPUPSTATE_PROC      fpInit;     /* 0x10 */
    POPUPSTATE_PROC      fpProcess;  /* 0x18 */
    void                *unk_20;     /* 0x20 NULL */
    POPUPSTATE_PROC      fpTerminate; /* 0x28 */
    POPUPSTATE_PROC      fpResume;   /* 0x30 becomes visible again */
    POPUPSTATE_EVENTPROC fpEvent;    /* 0x38 */
} POPUPSTATE;

extern const POPUPSTATE g_sPopupStateList[POPUP_SC_COUNT];
extern ARRAY g_arrPopupStack; /* POPUPSTATE */

void          POPUPSTATE_Create(int nMax);
void          POPUPSTATE_Destroy(void);
POPUPSTATE   *POPUPSTATE_PopInternal(int bDraw); /* the new top */
unsigned char POPUPSTATE_Exist(void);
int64_t       POPUPSTATE_GetCurrentID(void); /* or -1 */
void          POPUPSTATE_SetClearDrawFlag(POPUPSTATE *pState, int bClearDraw);
POPUPSTATE   *POPUPSTATE_Push(int64_t nID); /* NULL when the stack is full */
void          POPUPSTATE_SetEvent(POPUPSTATE *pState, POPUPSTATE_EVENTPROC fpEvent);
void          POPUPSTATE_Pop(void);
void          POPUPSTATE_Process(void);
unsigned char POPUPSTATE_Event(int64_t nType, intptr_t nParam, int64_t nParam2); /* 1 = used */
void          POPUPSTATE_Clear(void);
void          POPUPSTATE_DrawGameMenuBack(void); /* runs all, bottom to top */

/* ---- UIPopupMsg ----------------------------------------------------------- */

enum { /* UIPopupMsg_i32Type */
    UIPOPUPMSG_OK    = 0,
    UIPOPUPMSG_YESNO = 1,
    UIPOPUPMSG_NONE  = 2  /* no buttons: closed by code */
};

enum { /* UIPopupMsg_i32DisplayType */
    UIPOPUPMSG_BANNER       = 0, /* across the screen */
    UIPOPUPMSG_RECT         = 1, /* framed window 450 wide */
    UIPOPUPMSG_BANNER_MONEY = 2, /* banner showing the amount in i32Param */
    UIPOPUPMSG_FREE         = 3  /* fpDraw draws it all */
};


/* nParam is the value given at creation. The box is closed after an OK or
 * Cancel callback unless the callback opened another one. */
typedef void (*UIPOPUPMSG_PROC)(intptr_t nParam);

extern unsigned char   UIPopupMsg_bOn;
extern UIPOPUPMSG_PROC UIPopupMsg_fpOK;
extern UIPOPUPMSG_PROC UIPopupMsg_fpCancel;
extern UIPOPUPMSG_PROC UIPopupMsg_fpDraw;       /* instead of the normal drawing */
extern UIPOPUPMSG_PROC UIPopupMsg_fpDrawAdd;    /* after it */
extern void          (*UIPopupMsg_fpProcessAdd)(void);
extern intptr_t        UIPopupMsg_i32Param;     /* 8 bytes in spite of the names */
extern int64_t         UIPopupMsg_i32Type;
extern int64_t         UIPopupMsg_i32DisplayType;
extern int64_t         UIPopupMsg_i32EventWaitFrame; /* input is ignored so many frames */
extern int64_t         UIPopupMsg_i32YesNoType;
extern int64_t         UIPopupMsg_i32VAlignType;
extern char           *UIPopupMsg_pText;
extern uint8_t         UIPopupMsg_ui8TextPassType;
extern X_TEXTCTRL      UIPopupMsg_TextCtrl;

void UIPopupMsg_Init(void);
void UIPopupMsg_Free(void); /* closes it, without callbacks; bOn stays */

/* nTextPassType: UTIL_TEXT_* (core/util.h), whether the text is copied or freed */
void UIPopupMsg_Create(const char *szText, int nTextPassType, int64_t nType, int64_t nDisplayType);
void UIPopupMsg_CreateOK(const char *szText, int nTextPassType, int64_t nDisplayType,
                         UIPOPUPMSG_PROC fpOK, intptr_t nParam);
/* nUnused: overwritten in the original */
void UIPopupMsg_CreateYesNo(const char *szText, int nTextPassType, int64_t nUnused, int64_t nDisplayType,
                            UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel, intptr_t nParam);
void UIPopupMsg_CreateNone(const char *szText, int nTextPassType, int64_t nDisplayType, intptr_t nParam);
/* nText: a TEXTDATABASE row */
void UIPopupMsg_CreateFromTextData(int64_t nText, int64_t nType, int64_t nDisplayType);
void UIPopupMsg_CreateOKFromTextData(int64_t nText, int64_t nDisplayType, UIPOPUPMSG_PROC fpOK,
                                     intptr_t nParam);
void UIPopupMsg_CreateYesNoFromTextData(int64_t nText, int64_t nUnused, int64_t nDisplayType,
                                        UIPOPUPMSG_PROC fpOK, UIPOPUPMSG_PROC fpCancel,
                                        intptr_t nParam);
void UIPopupMsg_CreateNoneFromTextData(int64_t nText, int64_t nDisplayType, intptr_t nParam);
void UIPopupMsg_CreateDisplayFree(int64_t nType, UIPOPUPMSG_PROC fpDraw, intptr_t nParam);

/* the parts, for popups that build their own layout */
void UIPopupMsg_CreateMainControl(int64_t x, int64_t y, int64_t w, int64_t h);
void UIPopupMsg_CreateTextScrollControl(int64_t x, int64_t y, int64_t w, int64_t h,
                                        int nTextCtrlID);
void UIPopupMsg_CreateButtonControl(int64_t nType, int64_t nDisplayType);
void UIPopupMsg_SetLayout(int64_t nDisplayType, int64_t nTextHeight);
int64_t UIPopupMsg_SetText(const char *szText, int nTextPassType, int nWidth); /* the height */
int64_t UIPopupMsg_GetTextHeight(void);
ControlObject *UIPopupMsg_GetBaseControl(void);
ControlObject *UIPopupMsg_GetMainControl(void);
ControlObject *UIPopupMsg_GetOKButtonControl(void);
ControlObject *UIPopupMsg_GetCancelButtonControl(void);
void UIPopupMsg_RelayoutForScreenChange(void);

int64_t UIPopupMsg_ButtonOKExe(ControlObject *pControl);
int64_t UIPopupMsg_ButtonCancelExe(ControlObject *pControl);
void UIPopupMsg_Process(void);
void UIPopupMsg_Event(int64_t nType, intptr_t nParam, int64_t nParam2);
void UIPopupMsg_Draw(void);
void UIPopupMsg_TextScrollDraw(ControlObject *pControl, int64_t nPosition);
void UIPopupMsg_DrawButton(ControlObject *pControl);
void UIPopupMsg_DrawText(int x, int y);
void UIPopupMsg_DrawButtonGroup(void);
void UIPopupMsg_DrawDisplayTypeRectBackground(void);

#ifdef __cplusplus
}
#endif
#endif
