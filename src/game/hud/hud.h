/* hud.h - what lies over the map while playing: the buttons and their controls
 * (UIPlay_*), their drawing (UIPlayPorting_*), the shortcut buttons
 * (SHORTCUT*) and the small map. */
#ifndef INOTIA_GAME_HUD_HUD_H
#define INOTIA_GAME_HUD_HUD_H

#include <stdint.h>

#include "game/char/player.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

/* IDs of the controls in the UI layer (names invented) */
enum {
    UIPLAY_ID_SAVE      = 1,
    UIPLAY_ID_SHOP      = 2, /* PORT: offline, not made */
    UIPLAY_ID_MENU      = 3,
    UIPLAY_ID_TARGET    = 4, /* name and life of the target; takes no input */
    UIPLAY_ID_MINIMAP   = 5, /* takes no input */
    UIPLAY_ID_MAPNAME   = 6, /* the same place: shows the name of the map (PORT: opens the world map) */
    UIPLAY_ID_SWAP      = 7, /* the other six shortcuts */
    UIPLAY_ID_SKILL     = 8, /* and the next five */
    UIPLAY_ID_EXTRA     = 0x40, /* PORT: and the next five: the skill buttons that the player added */
    UIPLAY_ID_PARRY     = 0x50, /* PORT */
    UIPLAY_ID_PORTRAIT  = 0x65 /* and the next two */
};
#define UIPLAY_SKILL_COUNT 6
/* ... and in the virtual key layer */
enum {
    UIPLAY_ID_OK        = 0x14,
    UIPLAY_ID_DIRECTION = 0x15,
    UIPLAY_ID_PADAREA   = 0x16, /* the finger steers as long as it stays in here */
    UIPLAY_ID_RIGHT     = 0x1e, /* where the four arrows are drawn */
    UIPLAY_ID_DOWN      = 0x1f,
    UIPLAY_ID_LEFT      = 0x20,
    UIPLAY_ID_UP        = 0x21
};

enum { /* UIPlay_i8MapMode (names invented) */
    UIPLAY_MAP_OFF   = 0,
    UIPLAY_MAP_SMALL = 1,
    UIPLAY_MAP_WORLD = 2
};
extern int8_t UIPlay_i8MapMode;
extern int    UIPlay_nMiniMapRate; /* pixels per cell */

ControlObject *UIPlay_GetInstance(void);
void    UIPlay_Create(int bVirtualKey);
void    UIPlay_ApplyLayout(void); /* PORT: the controls go to their places (controllayout.h) */
void    UIPlay_Destroy(void);
void    UIPlay_Init(void);
void    UIPlay_Draw(void);
int64_t UIPlay_SkillEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                              void *pParam2);
int64_t UIPlay_VirtualEventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                                void *pParam2);
int64_t UIPlay_ButtonDirection(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                               void *pParam);
int64_t UIPlay_ButtonOK(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                        void *pParam);
int64_t UIPlay_ButtonSwap(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                          void *pParam);
int64_t UIPlay_ButtonSKill(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                           void *pParam);
#define KEY_PARRY 34 /* PORT: F, as Android counts */
int64_t UIPlay_ButtonParry(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint, void *pParam);
int64_t UIPlay_ButtonExtra(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                           void *pParam); /* PORT */
int64_t UIPlay_CallMenu(ControlObject *pControl);
int64_t UIPlay_CallSave(ControlObject *pControl);
int64_t UIPlay_CallMapName(ControlObject *pControl);
int64_t UIPlay_CallOpenWorldmap(ControlObject *pControl);
int64_t UIPlay_SelectPlayer(ControlObject *pControl);
void    UIPlay_NextMap(void); /* off, small map, world map */
/* PORT: the original has no way to the world map that a PC or a touch screen offers */
#define UIPLAY_KEY_WORLDMAP      42 /* Android's key code of N; no other key has it */
#define UIPLAY_KEY_WORLDMAP_NAME "N"
int64_t UIPlay_CallWorldMap(ControlObject *pControl);
/* 0xAABBGGRR as GRPX_SetFontColor takes it: how dangerous a monster is */
uint32_t UIPlay_GetMonNameColor(const CHAR *pPlayer, const CHAR *pMon);

void UIPlay_MakeMinimap(void);
void UIPlay_FillRectMinimap(int64_t x, int64_t y, int64_t w, int64_t h, int r, int g, int b,
                            int a);
void UIPlay_DrawMinimap(void);
void UIPlay_DrawMinimapFrame(int x, int y, int w, int h); /* PORT: around that place */

void UIPlayPorting_Draw(void);
/* PORT: a control (CONTROLLAYOUT_*) as it looks without a game, over a place; bLit: as if pressed */
void UIPlayPorting_DrawSample(int nControl, const UIRECT *pRect, int nPercent, int nOpacity, int bLit);
void UIPlayPorting_DrawKeyName(const char *szKey, int x, int y); /* x, y: the middle */
void UIPlayPorting_DrawBuffInfo(const CHAR *pChar, int x, int y); /* from x to the left */

/* ---- shortcut buttons ------------------------------------------------------- */
/* nIcon: ACTDATABASE nIcon. The image and the loc of the 75x75 sheets, or -1. */
int CONVERTSKILL_GetIconGroup(int nIcon);
int CONVERTSKILL_GetIconIndex(int nIcon);
void SHORTCUT_Draw(const CHAR *pChar, const PLAYERSHORTCUT *pShortcut, int x, int y, int w,
                   int h);
void SHORTCUT_DrawCoolTime(CHAR *pChar, PLAYERSHORTCUT *pShortcut, int x, int y);
/* x, y: the middle */
void SHORTCUTPorting_Draw(const CHAR *pChar, const PLAYERSHORTCUT *pShortcut, int x, int y, int w,
                          int h);
void SHORTCUTPorting_Draw_CoolPie(int x, int y, int nEnd, int nNow, int nDuration);

/* ---- places on the screen of the phone version ---------------------------------- */
extern int16_t PLAYUI_nPlayerBX;
extern int16_t PLAYUI_nTargetBX;
extern int16_t PLAYUI_nTopBY;
extern int16_t PLAYUI_nShortcutBX;
extern int16_t PLAYUI_nShortcutBY;
void PLAYUI_Create(void);
void PLAYUI_Destroy(void);

/* ---- walking and attacking by touching the game itself ---------------------------
 * Not used by the game: nothing calls the Add functions. */
struct MAPITEM;
void    TouchGameObject_SetActionWalk(CHAR *pChar, CHAR *pTarget);
void    TouchGameObject_ArrivedLocation(CHAR *pChar);
void    TouchGameObject_PickItem(CHAR *pChar);
int     TouchGameObject_AddMap(void);
void    TouchGameObject_DeleteMap(void);
int64_t TouchGameObject_EventMap(ControlObject *pControl, int64_t nInput, const void *pParam,
                                 void *pParam2);
int     TouchGameObject_AddItem(struct MAPITEM *pMapItem);
void    TouchGameObject_DeleteItem(struct MAPITEM *pMapItem);
int64_t TouchGameObject_EventItem(ControlObject *pControl, int64_t nInput, const void *pParam,
                                  void *pParam2);
int64_t TouchGameObject_ProcessItem(ControlObject *pControl, int64_t nEvent,
                                    const TOUCHPOINT *pPoint, void *pParam);
int     TouchGameObject_CompareItem(const ControlObject *pControl, const void *pKey);
int     TouchGameObject_AddCharacter(CHAR *pChar);
void    TouchGameObject_DeleteCharacter(CHAR *pChar);
int64_t TouchGameObject_EventCharacter(ControlObject *pControl, int64_t nInput, const void *pParam,
                                       void *pParam2);
int     TouchGameObject_ProcessCharacter(ControlObject *pControl, int64_t nInput,
                                         const TOUCHPOINT *pPoint, int bRelease);
int     TouchGameObject_CompareCharacter(const ControlObject *pControl, const void *pKey);

#ifdef __cplusplus
}
#endif
#endif
